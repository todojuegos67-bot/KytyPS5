#pragma once
// (corte-anillo, 12-14) Destellos de KYTY_CORTE_PAR en zonas de luz / antorchas (logs 20261214-035313-982 y
// 20261214-033251-232). CAUSA: TableBlocks (table-xpr.inc) resuelve un V# cuyo rango pequeno escribio la CPU del juego
// COPIANDO sus bytes al anillo de subida en el momento de traducir (no al bufer de la cache): el bloque de tabla (lo que
// apunta el push del draw/dispatch) lleva la direccion de esa copia. En un trabajador esa copia se hace milisegundos
// antes de la entrega (trad->entrega 12.5 ms en los DIF), y la CPU del juego reescribe esos rangos (constantes por
// fotograma de luces/antorchas) entre medias. Ninguna comprobacion de la entrega lo veia:
//   - el registro de efectos solo lleva escrituras del emulador (etiquetas, GPU), no las de la CPU del juego;
//   - la subida H1 (par-h1) solo cubre buffer_ranges (lo que la GPU lee del bufer de la cache), no copias del anillo;
//   - par-verifica H3 solo hasheaba las lecturas de ReadJournaled (Spec::CleanValue), no estas copias.
// En orden (sin trabajadores) la copia se hace al traducir en el hilo de render, justo antes de enviar: bytes de AHORA.
// ARREGLO: cada copia de un trabajador se apunta (Spec::State::ring_copies: rango, hash y su sitio en el anillo) y la
// entrega, antes de verificar y de enviar el segmento, relee el rango y si cambio lo copia OTRA VEZ en el mismo sitio del
// anillo (Speculation::RefreshRingCopies): la GPU lee lo mismo que con la traduccion en orden. El sitio sigue siendo del
// trabajador (su anillo se cerca con el tick de la entrega), el bloque no cambia (misma direccion).
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "local/speculation-state.h"
#include "local/tej-repro.h"

namespace Libs::LibKernel::Memory {
bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size);
} // namespace Libs::LibKernel::Memory

namespace CorteAnillo {

// (corte-acb-m4, 12-14) KYTY_CORTE_ANILLO=0: sin el Refresh de la entrega (solo para medir su coste; log 20261214-051313-626:
// 1.4 ms/fot con 0 recopiadas). Encendido por defecto: sin el, una constante que la CPU reescribe tras traducir = destello.
[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_ANILLO");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}

// Para la linea [corte-anillo] (Speculation::Report): copias de trabajador apuntadas, revisadas en la entrega,
// recopiadas (la CPU las cambio entre la traduccion y la entrega) y sus bytes; tiempo del hilo de render.
inline std::atomic<uint64_t> g_noted {0}, g_checked {0}, g_refreshed {0}, g_refreshed_bytes {0}, g_ns {0}, g_segs {0};

// Una copia de la traduccion de una especulacion: los bytes de ahora a un temporal, de ahi al anillo mapeado; se apunta.
template <typename Ring>
[[nodiscard]] inline bool Copy(Libs::Graphics::Spec::State* spec, uint64_t address, void* mapped, uint64_t size, Ring& ring,
                               uint64_t offset) {
	static thread_local std::vector<uint8_t> tmp;
	if (tmp.size() < size) tmp.resize(size);
	if (!Libs::LibKernel::Memory::TryReadBackingToHost(address, tmp.data(), size)) return false;
	std::memcpy(mapped, tmp.data(), size);
	spec->NoteRingCopy(address, tmp.data(), size, mapped);
	g_noted.fetch_add(1, std::memory_order_relaxed);
	if (TejRepro::t_rec || TejRepro::t_note) // (par-verifica: el contenido de la copia, para el bloque que la apunta)
		TejRepro::ContentNoteDevice(ring.BufferDeviceAddress() + offset, tmp.data(), size);
	return true;
}

// (velo) Copias repetidas del MISMO rango (direccion, tamano y hash de lo copiado iguales) dentro de una entrega: los bytes
// de ahora se leen y se hashean una sola vez; si cambiaron, se copian a cada sitio del anillo igual que antes.
inline std::atomic<uint64_t> g_dups {0};

// La entrega (hilo de render), antes del segmento: las copias [from, to) con los bytes de ahora. Devuelve las recopiadas.
inline uint64_t Refresh(const std::vector<Libs::Graphics::Spec::RingCopy>& copies, size_t from, size_t to) {
	if (from >= to) return 0;
	static thread_local std::vector<uint8_t> tmp;
	// (velo) Tabla abierta por rango: indice de la copia ya leida + 1 (0 = libre), y si cambio (sus bytes nuevos en `seen`).
	struct Slot {
		uint64_t address = 0, hash = 0;
		uint32_t size = 0, idx = 0; // idx: posicion en `seen` + 1
	};
	static thread_local std::vector<Slot>    table(1024);
	static thread_local std::vector<uint32_t> used;
	struct Seen {
		bool     changed = false;
		uint32_t off     = 0; // en `fresh`
	};
	static thread_local std::vector<Seen>    seen;
	static thread_local std::vector<uint8_t> fresh; // bytes nuevos de los rangos que cambiaron
	seen.clear();
	fresh.clear();
	uint64_t n = 0, bytes = 0, dups = 0;
	for (size_t i = from; i < to && i < copies.size(); ++i) {
		const auto& c = copies[i];
		// (velo) Ya visto en esta entrega con los mismos bytes de origen: su resultado.
		const uint64_t key = (c.address * 0x9e3779b97f4a7c15ull) ^ (c.hash + c.size);
		size_t         at  = (key >> 22u) & (table.size() - 1);
		Slot*          hit = nullptr;
		for (size_t probe = 0; probe < 16; ++probe, at = (at + 1) & (table.size() - 1)) {
			auto& sl = table[at];
			if (sl.idx == 0) break;
			if (sl.address == c.address && sl.size == c.size && sl.hash == c.hash) {
				hit = &sl;
				break;
			}
		}
		if (hit != nullptr) {
			const auto& sn = seen[hit->idx - 1];
			++dups;
			if (sn.changed) {
				std::memcpy(c.host, fresh.data() + sn.off, c.size);
				++n, bytes += c.size;
			}
			continue;
		}
		if (tmp.size() < c.size) tmp.resize(c.size);
		if (!Libs::LibKernel::Memory::TryReadBackingToHost(c.address, tmp.data(), c.size)) continue;
		const bool changed = Libs::Graphics::Spec::RingHash(tmp.data(), c.size) != c.hash;
		Seen       sn {changed, 0};
		if (changed) {
			std::memcpy(c.host, tmp.data(), c.size);
			++n, bytes += c.size;
			sn.off = static_cast<uint32_t>(fresh.size());
			fresh.insert(fresh.end(), tmp.data(), tmp.data() + c.size);
		}
		seen.push_back(sn);
		// (velo) Apuntada si hay sitio cerca (si no, la siguiente igual se lee otra vez, como antes).
		at = (key >> 22u) & (table.size() - 1);
		for (size_t probe = 0; probe < 16; ++probe, at = (at + 1) & (table.size() - 1))
			if (table[at].idx == 0) {
				table[at] = {c.address, c.hash, static_cast<uint32_t>(c.size), static_cast<uint32_t>(seen.size())};
				used.push_back(static_cast<uint32_t>(at));
				break;
			}
	}
	for (const auto u: used) table[u].idx = 0;
	used.clear();
	g_checked.fetch_add(to - from, std::memory_order_relaxed);
	if (dups != 0) g_dups.fetch_add(dups, std::memory_order_relaxed);
	if (n != 0) {
		g_refreshed.fetch_add(n, std::memory_order_relaxed);
		g_refreshed_bytes.fetch_add(bytes, std::memory_order_relaxed);
		g_segs.fetch_add(1, std::memory_order_relaxed);
	}
	return n;
}

} // namespace CorteAnillo
