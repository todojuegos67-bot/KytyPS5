#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SALTO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SALTO_H_
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): src/local/weave-parcel.h (Weave::RegisterLog, LogBlockBytes),
// src/local/weave-reader.inc (WeaveLogDelta / WeaveLogFixed: bloques de 64 B que cambiaron, con su valor al final de cada
// draw, y las sumas packets_sum/draws_sum), src/local/weave-order.inc (WeaveLogPut / WeaveLogApply / WeaveSkip: solo la
// ULTIMA escritura de cada bloque de la parte, block_next, y las cuentas de una vez) y src/local/weave-worker.inc
// (block_next). Licencia: GPL-2 (LICENSE del repositorio).
//
// (int-weave2-a, docs §42.2) La ejecucion final de una parte empalmada en el hilo de render, como en su weave: la parte
// [i, L] (fotos de draws de un segmento de T ya ejecutado en el primario) se SALTA: el cursor de la DCB va al paquete
// siguiente al ultimo draw de la parte, los registros quedan con la ultima escritura de cada bloque de 64 B dentro de la
// parte (el registro de registros), las cuentas se suman de una vez (sumas prefijas) y ningun draw de la parte se
// traduce ni se anota.
//
// Diferencias con su RegisterLog: (1) la imagen es Mt::Foto::Estado entero (contexto, contexto guardado, uconfig, shader
// y escalares, seguidos; la escriben las fotos por delta, mt/fotoDelta.h), (2) capacidad FIJA y block_next atomico: la
// pasada escribe mientras la serie lee lo ya publicado (release de `publicadas`; ver Aplica), (3) la entrada de la foto
// i es lo cambiado desde la foto i-1 (estado ANTES de cada draw); el draw mismo solo fija el SGPR de start-instance y
// pone draw_run_skip a 0 (lo hace la serie al saltar, como su WeaveSkip).
//
// Generico (sin tipos de Kyty): lo usan tal cual tests/SaltoSim.cpp y graphicsRun.cpp.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

namespace Libs::Graphics::Mt::Salto {

inline constexpr uint32_t Bloque  = 64;       // bytes por bloque (su LogBlockBytes)
inline constexpr uint32_t Ninguno = UINT32_MAX;

// El registro de registros de UNA DCB. Imagen de `Bytes` bytes (multiplo de 4). Hilo de la pasada: Empieza, Apunta*;
// hilo de render: Aplica / Cuentas de fotos ya publicadas por la pasada (acquire de su contador).
template <uint32_t Bytes, uint32_t TopeFotos, uint32_t TopeBloques>
class Registro {
public:
	static constexpr uint32_t NBloques = (Bytes + Bloque - 1) / Bloque;
	static_assert(NBloques < 0xffffu);

	struct Draw {
		uint32_t bloques_fin = 0; // sus bloques: [bloques_fin de la anterior, este)
		uint32_t paquetes_sum = 0; // paquetes que la pasada recorrio hasta este draw (incluido), desde el principio de la DCB
		uint32_t draws_sum = 0;    // draws hasta este (incluido)
		bool     ok = false;       // el registro cubre esta foto (sin desbordar)
	};

	Registro(): m_ids(new uint16_t[TopeBloques]), m_bytes(new uint8_t[size_t {TopeBloques} * Bloque]), m_next(new std::atomic<uint32_t>[TopeBloques]),
	            m_draws(new Draw[TopeFotos]) {}
	Registro(const Registro&)            = delete;
	Registro& operator=(const Registro&) = delete;

	// (pasada) Nueva DCB: `inicial` = imagen del estado al empezar (la de la serie en ese punto).
	void Empieza(const void* inicial) noexcept {
		std::memcpy(m_ultimo, inicial, Bytes);
		m_n = 0, m_nd = 0, m_desborde = false;
		for (auto& u: m_ult_de) u = Ninguno;
	}
	// (pasada) La foto `i` (= m_nd: en orden) con la imagen `actual` (su estado ANTES del draw). `tocados`: mascara de
	// bloques que pueden haber cambiado desde la foto anterior (nullptr: todos; se compara cada uno, como su WeaveLogDelta).
	// `paquetes` = paquetes recorridos por la pasada en la DCB hasta este draw incluido.
	void Apunta(uint32_t i, const void* actual, const uint64_t* tocados, uint32_t paquetes) noexcept {
		if (i != m_nd || i >= TopeFotos) return void(m_desborde = true);
		const auto* src = static_cast<const uint8_t*>(actual);
		for (uint32_t b = 0; b < NBloques && !m_desborde; ++b) {
			if (tocados != nullptr && ((tocados[b / 64] >> (b % 64)) & 1u) == 0) continue;
			const uint32_t off = b * Bloque, n = Bytes - off < Bloque ? Bytes - off : Bloque;
			if (std::memcmp(m_ultimo + off, src + off, n) == 0) continue;
			std::memcpy(m_ultimo + off, src + off, n);
			if (m_n >= TopeBloques) { m_desborde = true; break; }
			m_ids[m_n] = static_cast<uint16_t>(b);
			std::memcpy(m_bytes.get() + size_t {m_n} * Bloque, m_ultimo + off, Bloque);
			m_next[m_n].store(Ninguno, std::memory_order_relaxed);
			if (m_ult_de[b] != Ninguno) m_next[m_ult_de[b]].store(m_n, std::memory_order_relaxed); // (block_next de la anterior)
			m_ult_de[b] = m_n, ++m_n;
		}
		auto& d        = m_draws[i];
		d.bloques_fin  = m_n;
		d.paquetes_sum = paquetes;
		d.draws_sum    = i + 1;
		d.ok           = !m_desborde;
		++m_nd;
	}
	// (render) Los bloques de las fotos (i, L] -- la parte empieza con el estado de la foto i, que la serie ya tiene --
	// escritos con `pon(desplazamiento, bytes, n)`, solo la ULTIMA escritura de cada bloque (block_next >= fin). Las fotos
	// <= L deben estar publicadas (acquire) por la pasada: lo escrito antes de publicarlas (block_next incluido) se ve.
	// false: el registro no cubre la parte (desborde): no se salta.
	template <typename Pon>
	[[nodiscard]] bool Aplica(uint32_t i, uint32_t L, Pon&& pon, uint32_t* aplicados = nullptr) const noexcept {
		if (L < i || L >= TopeFotos || !m_draws[L].ok) return false;
		const uint32_t ini = m_draws[i].bloques_fin, fin = m_draws[L].bloques_fin;
		uint32_t       n   = 0;
		for (uint32_t k = ini; k < fin; ++k) {
			if (m_next[k].load(std::memory_order_relaxed) < fin) continue; // (otra escritura del mismo bloque despues, dentro)
			const uint32_t off = uint32_t {m_ids[k]} * Bloque;
			pon(off, m_bytes.get() + size_t {k} * Bloque, Bytes - off < Bloque ? Bytes - off : Bloque), ++n;
		}
		if (aplicados != nullptr) *aplicados = n;
		return true;
	}
	// (render) Paquetes y draws de las fotos (i, L], de una vez (sus sumas prefijas).
	void Cuentas(uint32_t i, uint32_t L, uint32_t& paquetes, uint32_t& draws) const noexcept {
		paquetes = m_draws[L].paquetes_sum - m_draws[i].paquetes_sum;
		draws    = m_draws[L].draws_sum - m_draws[i].draws_sum;
	}
	[[nodiscard]] uint32_t Bloques() const noexcept { return m_n; }
	[[nodiscard]] bool     Desborde() const noexcept { return m_desborde; }

private:
	alignas(64) uint8_t m_ultimo[(Bytes + Bloque - 1) / Bloque * Bloque] {}; // (su at_last)
	uint32_t m_ult_de[NBloques] {};
	std::unique_ptr<uint16_t[]>              m_ids;
	std::unique_ptr<uint8_t[]>               m_bytes;
	std::unique_ptr<std::atomic<uint32_t>[]> m_next;
	std::unique_ptr<Draw[]>                  m_draws;
	uint32_t m_n = 0, m_nd = 0;
	bool     m_desborde = false;
};

// El indice compacto por foto que el hilo de render lee en cada draw (16 B, seguido: sin tocar la foto de 7 KB). La pasada
// escribe paquete/tramo antes de publicar la foto; el hilo T escribe grabada/seg antes de Termina (release).
struct Ind {
	const uint32_t* paquete = nullptr; // (direccion ORIGINAL del draw, la que recorre la serie)
	uint32_t        tramo   = UINT32_MAX;
	uint16_t        len     = 0;       // palabras del paquete del draw (salto hasta despues del ultimo: paquete + len)
	uint16_t        grabada = 0;       // (hilo T, antes de Termina) la draw va en un segmento de T
};

// (render) La foto de la draw `paquete`: la esperada `k` o, si la serie se desvio (otra ruta, lista nativa), la siguiente
// con esa direccion en las <= Ventana publicadas por delante. Ninguno: sin foto (la ruta es la de MT=0).
inline constexpr uint32_t Ventana = 256;
[[nodiscard]] inline uint32_t Busca(const Ind* ind, uint32_t pub, uint32_t k, const uint32_t* paquete) noexcept {
	if (k >= pub) return Ninguno; // (nada publicado por delante: sin leer lo que la pasada aun escribe)
	for (uint32_t j = k, fin = pub - k > Ventana ? k + Ventana : pub; j < fin; ++j)
		if (ind[j].paquete == paquete) return j;
	return Ninguno;
}

} // namespace Libs::Graphics::Mt::Salto

#endif
