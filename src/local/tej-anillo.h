#pragma once
// (tej-anillo, KYTY_TEJ) Copias de rangos del juego al anillo de tabla hechas con Map + TryReadBackingToHost (TableBlocks,
// rangos pequenos escritos por la CPU: los bloques de constantes por fotograma del juego, CRenderBackend::
// PerFrameRenderContexts, Ghidra FUN_00903690/FUN_009035e0, doble bufer en +0x8e8 indice +0x918). No pasaban por
// StreamBuffer::Copy, asi que su direccion de anillo (otra en cada hilo: cada uno su anillo) quedaba sin apuntar en la tabla
// de contenido y, dentro del bloque de la tabla, sin sustituir por lo apuntado: el bloque (dw8-9/dw12-13 del push) era
// distinto entre render y trabajador aunque los bytes del juego fueran los mismos, y VERIFICA apagaba el cose.
// Solo cuando el hilo apunta subidas (t_rec/t_note): se lee a un temporal del host, se copia al anillo y se apunta el hash
// de ESOS bytes (los mismos que lee la GPU). Sin KYTY_TEJ el camino es el de siempre (lectura directa al anillo).
#include "local/tej-repro.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <type_traits>
#include <vector>

namespace TejAnillo {

// (tej-p3) las copias al anillo de TableBlocks llegan a CACHING_PAGESIZE (16 KiB): por encima de 4 KiB (kContentMax) no
// se apuntaban y el bloque que las nombra seguia distinto entre hilos (log 20261129-194937-447, dw12-13 288 B).
inline constexpr uint64_t kRingMax = 16 * 1024;
inline thread_local std::vector<uint8_t> t_tmp;
inline thread_local uint64_t             t_size = 0; // bytes leidos al temporal pendientes de apuntar (0: nada)

[[nodiscard]] inline bool Active() noexcept { return TejRepro::t_rec || TejRepro::t_note; }
// (tej-misma) KYTY_TEJ_MISMA=1: con el apunte activo, la misma regla copiar/buffer real en render y trabajador.
[[nodiscard]] inline bool Misma() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TEJ_MISMA");
		return v != nullptr && std::atoi(v) != 0;
	}();
	return on && Active();
}

// Como read(address, mapped, size); con el apunte activo, pasando por el temporal.
template <class R>
[[nodiscard]] inline bool Read(R&& read, uint64_t address, void* mapped, uint64_t size) {
	t_size = 0;
	if (!Active() || size == 0 || size > kRingMax) return read(address, mapped, size);
	if (t_tmp.size() < size) t_tmp.resize(size);
	if (!read(address, static_cast<void*>(t_tmp.data()), size)) return false;
	std::memcpy(mapped, t_tmp.data(), size);
	t_size = size;
	return true;
}

// Tras el Commit: apunta (anillo, offset) -> hash de lo copiado, como StreamBuffer::Copy.
template <class S>
inline void Note(S& ring, uint64_t offset) {
	if (t_size == 0) return;
	const uint64_t size = t_size;
	t_size              = 0;
	const auto handle   = ring.Handle(); // (vk::Buffer; su CType es VkBuffer, como en StreamBuffer::Copy)
	using C             = typename std::remove_cvref_t<decltype(handle)>::CType;
	TejRepro::ContentNote(reinterpret_cast<uint64_t>(static_cast<C>(handle)),
	                      ring.HasDeviceAddress() ? ring.BufferDeviceAddress() : 0, offset, t_tmp.data(), size, kRingMax, false);
}

// (tej-nulo) El bufer nulo de los V# vacios es la base del anillo de tabla de CADA hilo: otra direccion en render y
// trabajador. Se apunta con un hash fijo "nulo" para que dos bloques con V# vacios casen. Seguro: el bloque lleva junto
// a la direccion el tamano en dwords (0 en el nulo), asi que un nulo nunca casa con una copia real aunque una copia en
// el offset 0 del anillo la pise (entonces sale distinto: no se cose).
inline thread_local uint64_t t_null_seen = 0;
inline void NoteNull(uint64_t bda) noexcept {
	if (!Active() || bda == 0) return;
	constexpr uint64_t kNull = 0x6e756c6c62756631ull | 1;
	uint64_t h = 0;
	if (t_null_seen == bda && TejRepro::ContentGet(bda, h) && h == kNull) return;
	t_null_seen = bda;
	TejRepro::BdaRange(bda, 16), TejRepro::ContentPut(bda, kNull);
}

// (tej-dedup-nota) bloques-dedup reusa la copia de un bloque identico del mismo envio; si se hizo sin apuntar (t_note
// apagado entonces), su direccion no estaba en la tabla y el push del render (TableBlockDword, a menudo en dword impar:
// dw11-12) no casaba con el del trabajador. Con el apunte activo se apunta con los bytes del bloque (los mismos: dedup
// exige hash, tamano y cabecera iguales). Si ya estaba apuntada, nada.
template <class S>
inline void NoteReuse(S& ring, uint64_t offset, const void* data, uint64_t size) {
	if (!Active() || size == 0 || !ring.HasDeviceAddress()) return;
	uint64_t h = 0;
	if (TejRepro::ContentGet(ring.BufferDeviceAddress() + offset, h)) return;
	const auto handle = ring.Handle();
	using C           = typename std::remove_cvref_t<decltype(handle)>::CType;
	TejRepro::ContentNote(reinterpret_cast<uint64_t>(static_cast<C>(handle)), ring.BufferDeviceAddress(), offset,
	                      static_cast<const uint8_t*>(data), size);
}

// (tej-held) El render reusa la copia de anillo de un V# (su entrada held) de draws anteriores; si se hizo sin apuntar,
// su direccion no esta en la tabla y el bloque no casa con el del trabajador (log 20261129-201439-907: 0x3_0f5741c0 del
// anillo del render sin sustituir frente a la copia apuntada del trabajador). Con el apunte activo, una copia sin entrada
// no se reusa: se copia otra vez (apuntada). Sin KYTY_TEJ, siempre true.
[[nodiscard]] inline bool HeldOk(uint64_t device) noexcept {
	if (!Active()) return true;
	uint64_t h = 0;
	return TejRepro::ContentGet(device, h);
}

} // namespace TejAnillo
