#pragma once
// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// (ram-23) Que bloques libres del asignador del juego se devuelven a Windows, en que orden y por donde se iba: la cuenta de
// loader/demonsSoulsPageFree.cpp (Kyty.EngineFree), sin Windows ni memoria del juego (tests/BloquesLibresTests.cpp la simula).
//
// Por que. Log 20261222-200949-871, tras viajar al Nexo: "1571 free blocks, 2176 MiB ... given back 90 MiB in 30 s", igual en
// las 24 lineas siguientes (12 minutos), con el cerrojo del asignador cogido 850 ms de cada 30 s (hasta 13,9 ms seguidos) y la RAM
// del proceso sin volver a la de antes del viaje (10,8 -> 11,5 GB). Lo mismo en 20261221-212316-986 (2404 MiB, 185 cada 30 s). Causa,
// en el codigo: cada pasada tiene 50 ms de cerrojo y 128 MiB, empieza por el bloque mas grande y desde su principio, y solo lo da
// por devuelto si lo acaba en ESA pasada. Un bloque de mas de 128 MiB, o uno de ~6 MiB o mas cuyos trozos van por el camino lento
// (~0,6 ms cada 64 KiB: la vista del juego rechaza el descarte), no acaba nunca: cada 2 s se volvia a soltar su principio, ya
// soltado, y a los demas no les llegaba el turno en toda la sesion.
//
// Ahora (KYTY_ENGINE_FREE_SIGUE, encendido salvo 0):
//  1. Se sigue por donde se iba (Visto::hecho).
//  2. Los lentos (LentoNs o mas de media por trozo) van al final: primero lo que sale rapido.
// Y con poca RAM (KYTY_ENGINE_FREE_PRESION, encendido salvo 0): el pico al cargar una zona son sobre todo bloques recien soltados
// que esperan sus 28 s (en ese log, 1245 MiB libres con 23 devueltos en 30 s, proceso en 13,0 GB; 30 s despues, 894 devueltos).
// Mientras queden menos de PresionEntra de RAM, a los ~10 s; solo los que ninguna cache de la grafica vigila y por el camino
// rapido (nada se invalida antes que hoy: ni una resubida ni una imagen distinta). Si de lo devuelto antes de tiempo el juego
// vuelve a coger la cuarta parte antes de los 28 s, se deja de hacer en toda la sesion.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <span>
#include <utility>
#include <vector>

namespace BloquesLibres {

constexpr uint64_t MiB          = uint64_t {1} << 20u;
constexpr uint64_t EdadNormal   = 14; // pasadas (de 2 s) seguidas libre: ~28 s
constexpr uint64_t EdadPresion  = 5;  // ~10 s
constexpr uint64_t PresionEntra = 2560 * MiB, PresionSale = 3584 * MiB; // RAM que queda
constexpr uint64_t MuestraMin   = 256 * MiB; // devuelto antes de tiempo, para juzgar cuanto vuelve
constexpr uint64_t LentoNs      = 200'000;   // por trozo de 64 KiB (el rapido, ~20 us; el lento, ~590)
constexpr uint8_t  RepasosMax   = 2;

inline bool Interruptor(const char* nombre) {
	const char* v = std::getenv(nombre);
	return v == nullptr || v[0] != '0';
}

// Queda poca RAM, con histeresis. `queda` 0: no se sabe.
inline bool Aprieta(bool antes, uint64_t queda) {
	if (queda == 0) return false;
	return antes ? queda < PresionSale : queda < PresionEntra;
}

struct Bloque {
	uint64_t dir = 0, tam = 0;
};

struct Visto {
	uint64_t primera = 0; // la pasada que lo encontro libre
	uint64_t hecho   = 0; // bytes devueltos ya, desde su principio
	uint64_t otra    = 0; // no se mira hasta esa pasada (vigilado por una cache)
	bool     dado    = false;
	bool     lento   = false;
	bool     pronto  = false; // (algo de el) devuelto antes de los 28 s
	uint8_t  repasos = 0;
};

class Cuaderno {
public:
	Cuaderno(bool sigue, bool presion): m_sigue(sigue), m_presion(presion) {}

	// Una pasada (`numero`, creciente): los bloques libres de ahora (cada uno, una vez).
	void Pasada(std::span<const Bloque> libres, bool aprieta, uint64_t numero) {
		m_pasada = numero;
		m_ahora.clear();
		m_de.clear();
		m_libres.assign(libres.begin(), libres.end());
		for (const auto& b: libres) {
			const auto clave = std::make_pair(b.dir, b.tam);
			const auto antes = m_antes.find(clave);
			auto [it, nuevo] = m_ahora.try_emplace(clave, antes != m_antes.end() ? antes->second : Visto {m_pasada});
			(void)nuevo;
			m_de.push_back(&it->second); // (std::map: no se mueven)
		}
		// Lo devuelto antes de tiempo: ya cumplio los 28 s (bien hecho) o el juego lo ha cogido (volvio), salvo que siga libre
		// dentro de otro bloque (el asignador lo junto con su vecino).
		for (auto& [clave, v]: m_antes) {
			if (!v.pronto || v.hecho == 0) continue;
			const auto sigue = m_ahora.find(clave);
			if (sigue != m_ahora.end()) {
				if (m_pasada >= v.primera + EdadNormal) sigue->second.pronto = false;
				continue;
			}
			if (!Cubierto(clave.first, clave.second)) m_vuelto += v.hecho;
		}
		if (!m_pronto_no && m_pronto >= MuestraMin && m_vuelto * 4 >= m_pronto) m_pronto_no = true;
		m_aprieta = aprieta && m_presion && !m_pronto_no;
		m_antes.swap(m_ahora);
	}

	[[nodiscard]] Visto&   De(size_t i) { return *m_de[i]; }
	[[nodiscard]] uint64_t Numero() const { return m_pasada; }
	// Antes de tiempo: menos de 28 s libre.
	[[nodiscard]] bool Pronto(const Visto& v) const { return v.primera + EdadNormal > m_pasada; }
	[[nodiscard]] bool Toca(const Visto& v) const {
		return !v.dado && v.otra <= m_pasada && v.primera + (m_aprieta ? EdadPresion : EdadNormal) <= m_pasada;
	}
	// Los que tocan, por orden: de mayor a menor, los lentos al final.
	[[nodiscard]] std::vector<size_t> Candidatos() {
		std::vector<size_t> c;
		for (size_t i = 0; i < m_de.size(); ++i)
			if (Toca(*m_de[i])) c.push_back(i);
		std::sort(c.begin(), c.end(), [this](size_t a, size_t b) {
			if (m_sigue && m_de[a]->lento != m_de[b]->lento) return m_de[b]->lento;
			return m_libres[a].tam > m_libres[b].tam;
		});
		return c;
	}
	// Por donde empieza hoy el bloque.
	[[nodiscard]] uint64_t Desde(size_t i) const { return m_sigue ? m_de[i]->hecho : 0; }
	// Un trozo devuelto: hasta donde llega ya, y lo que ha dejado de estar.
	void Trozo(size_t i, uint64_t hasta) {
		auto& v = *m_de[i];
		if (hasta <= v.hecho) return;
		if (Pronto(v)) {
			m_pronto += hasta - v.hecho;
			v.pronto = true;
		}
		v.hecho = hasta;
	}
	// El final del bloque en esta pasada: lo que tardaron sus trozos.
	void Fin(size_t i, uint64_t ns, uint64_t trozos) {
		auto& v = *m_de[i];
		if (trozos != 0) v.lento = ns >= LentoNs * trozos;
		if (v.hecho >= m_libres[i].tam) v.dado = true;
	}
	// (Una muestra de las paginas de un bloque ya devuelto: en RAM otra vez, porque el juego lo cogio y lo solto entre dos pasadas.
	// Se vuelve a devolver, RepasosMax veces como mucho.)
	bool Repasa(size_t i, uint32_t en_ram, uint32_t miradas) {
		auto& v = *m_de[i];
		if (!m_sigue || !v.dado || miradas == 0 || en_ram * 4 < miradas || v.repasos >= RepasosMax) return false;
		v.dado    = false;
		v.pronto  = false;
		v.hecho   = 0;
		v.primera = m_pasada; // (otros 28 s)
		v.repasos++;
		return true;
	}
	[[nodiscard]] uint64_t Adelantado() const { return m_pronto; }
	[[nodiscard]] uint64_t Vuelto() const { return m_vuelto; }
	[[nodiscard]] bool     Apagado() const { return m_pronto_no; }
	[[nodiscard]] bool     Apretando() const { return m_aprieta; }

private:
	// [dir, dir + tam) entero dentro de los bloques libres de ahora (m_ahora, por direccion).
	[[nodiscard]] bool Cubierto(uint64_t dir, uint64_t tam) const {
		auto           it  = m_ahora.upper_bound(std::make_pair(dir, UINT64_MAX));
		const uint64_t fin = dir + tam;
		if (it != m_ahora.begin()) --it;
		for (; it != m_ahora.end() && it->first.first <= dir; ++it) {
			const uint64_t hasta = it->first.first + it->first.second;
			if (hasta > dir) dir = hasta;
			if (dir >= fin) return true;
		}
		return false;
	}

	std::map<std::pair<uint64_t, uint64_t>, Visto> m_antes, m_ahora;
	std::vector<Visto*>                            m_de;
	std::vector<Bloque>                            m_libres;
	uint64_t                                       m_pasada = 0, m_pronto = 0, m_vuelto = 0;
	bool                                           m_sigue, m_presion, m_aprieta = false, m_pronto_no = false;
};

} // namespace BloquesLibres
