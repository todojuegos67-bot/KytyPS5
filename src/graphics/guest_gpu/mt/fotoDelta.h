#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTODELTA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTODELTA_H_
// (16/12, int-weave-c, docs §40) FOTO POR DELTA. Antes cada foto era una copia entera del Estado (6928 B en MSVC): log
// 20261216-061043-280, 11 913 fotos/fot = ~82 MB/fot escritos en memoria fria, pasada 10,77 ms/fot en su hilo.
// Ahora, por DCB:
//   - la foto 0 y cada Clave-esima son una CLAVE: el Estado entero (la "base" de la DCB y los puntos de salto);
//   - las demas guardan solo las palabras de 32 bits que cambiaron desde la foto anterior (indice, valor).
// La pasada escribe el estado vigente en Actual() (FotoMtToma, caliente en L1/L2) y llama a Apunta(i): compara con la
// foto anterior por bloques de 64 B y apunta lo distinto. Reconstruir la foto i = la clave de su grupo + los deltas
// desde ella hasta i: EXACTA BYTE A BYTE respecto a la foto completa que daria FotoMtToma (todo el objeto, relleno
// incluido: se comparan y guardan palabras del objeto entero). Lector: un cursor por hilo; seguir en orden cuesta solo
// los deltas de cada paso; un salto atras o a otro grupo empieza en la clave (como mucho Clave-1 deltas).
//
// Hilos: un escritor (el hilo de la pasada) y lectores (T, la serie con VERIFICA). Igual que las fotos de antes: el
// lector solo lee fotos ya publicadas (Pasada::publicadas, release/acquire), y todo lo de una foto (su clave, sus
// deltas, inicio[i + 1]) se escribe ANTES de publicarla; nada publicado se mueve ni se libera mientras dure la DCB
// (bloques de tamano fijo, punteros en un vector de capacidad fija). La DCB siguiente (Apunta(0)) reutiliza la memoria
// con el mismo protocolo que reutilizaba las fotos (la serie ya acabo la DCB y ningun T esta dentro: FotoMtTermina).
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <emmintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif
#include <memory>
#include <type_traits>
#include <vector>

namespace Libs::Graphics::Mt::Foto {

template <typename E, size_t Tope>
class DeltaDe {
	static_assert(std::is_trivially_copyable_v<E>, "la foto por delta copia y compara el objeto por palabras");
	static_assert(sizeof(E) % 4 == 0);

public:
	static constexpr uint32_t Palabras = static_cast<uint32_t>(sizeof(E) / 4);
	static constexpr uint32_t Clave    = 64;                  // una foto entera cada 64 (salto maximo: 63 deltas)
	static constexpr uint32_t BloqueE  = 1u << 16;            // entradas por bloque de deltas
	// Tope de entradas: Tope fotos x (Palabras - 1) cambios como mucho (ni la peor DCB lo pasa).
	static constexpr uint64_t MaxBloques = (uint64_t {Tope} * Palabras + BloqueE - 1) / BloqueE;
	struct Entrada {
		uint32_t i; // palabra
		uint32_t v; // valor
	};

	DeltaDe(): m_inicio(new uint64_t[Tope + 1]()), m_claves((Tope + Clave - 1) / Clave), m_bloques(MaxBloques) {
		std::memset(m_cur, 0, sizeof m_cur);
		std::memset(m_prev, 0, sizeof m_prev);
	}
	DeltaDe(const DeltaDe&)            = delete;
	DeltaDe& operator=(const DeltaDe&) = delete;

	// (escritor) Donde FotoMtToma escribe el estado de la foto que se va a apuntar.
	[[nodiscard]] E& Actual() noexcept { return *reinterpret_cast<E*>(m_cur); }

	// Un tramo del objeto (desplazamiento y bytes multiplos de 4) y de donde leerlo: `src` (p. ej. el registro del
	// procesador, sin copiarlo antes) o nulo = de Actual(). Los tramos de una llamada cubren el objeto entero.
	struct Tramo {
		uint32_t    desde, bytes;
		const void* src;
	};

	// (escritor) Apunta la foto i (0 = primera de la DCB: empieza otra DCB) con lo que hay en Actual(). Despues,
	// Vigente() es la foto i entera. Devuelve los bytes guardados para ella.
	uint64_t Apunta(uint32_t i) {
		const Tramo t {0, static_cast<uint32_t>(sizeof(E)), nullptr};
		return Apunta(i, &t, 1);
	}
	uint64_t Apunta(uint32_t i, const Tramo* tramos, size_t nt) {
		if (i == 0) m_gen.fetch_add(1, std::memory_order_relaxed), m_inicio[0] = 0, m_bytes_delta = m_bytes_clave = 0;
		uint64_t n = m_inicio[i];
		auto*    p = m_prev;
		if (i % Clave == 0) {
			for (size_t t = 0; t < nt; ++t)
				std::memcpy(reinterpret_cast<uint8_t*>(p) + tramos[t].desde,
				            tramos[t].src != nullptr ? tramos[t].src : reinterpret_cast<const uint8_t*>(m_cur) + tramos[t].desde, tramos[t].bytes);
			auto& k = m_claves[i / Clave];
			if (!k) k = std::make_unique<E>();
			std::memcpy(static_cast<void*>(k.get()), p, sizeof(E));
			m_inicio[i + 1] = n;
			m_bytes_clave += sizeof(E);
			return sizeof(E);
		}
		for (size_t t = 0; t < nt; ++t) {
			const uint32_t  w0 = tramos[t].desde / 4, nw = tramos[t].bytes / 4;
			const uint32_t* c  = tramos[t].src != nullptr ? static_cast<const uint32_t*>(tramos[t].src) : m_cur + w0;
			uint32_t*       q  = p + w0;
			// 1) Solo lectura: bloques de 64 B distintos, en una mascara (un bucle sin escrituras: el compilador lo
			//    vectoriza). 2) Solo en esos bloques, palabra a palabra: apuntar y poner al dia la anterior.
			const uint32_t nb = nw / 16;
			uint32_t       j  = 0;
			for (uint32_t b0 = 0; b0 < nb; b0 += 64) {
				const uint32_t be   = nb - b0 < 64 ? nb - b0 : 64;
				uint64_t       mask = 0;
				for (uint32_t b = 0; b < be; ++b) {
					const uint64_t* x = reinterpret_cast<const uint64_t*>(c + (b0 + b) * 16);
					const uint64_t* y = reinterpret_cast<const uint64_t*>(q + (b0 + b) * 16);
					uint64_t        r = 0;
					for (int k = 0; k < 8; ++k) r |= Carga(x + k) ^ Carga(y + k);
					mask |= uint64_t {r != 0} << b;
				}
				for (; mask != 0; mask &= mask - 1) {
					const uint32_t w = (b0 + Ctz(mask)) * 16;
					// Las palabras distintas del bloque, en una mascara de 16 bits (SSE2: 4 comparaciones de 4 palabras).
					uint32_t dif = 0;
					for (int k = 0; k < 4; ++k) {
						const __m128i x = _mm_loadu_si128(reinterpret_cast<const __m128i*>(c + w + k * 4));
						const __m128i y = _mm_loadu_si128(reinterpret_cast<const __m128i*>(q + w + k * 4));
						dif |= static_cast<uint32_t>(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(x, y)))) << (k * 4);
					}
					for (dif = ~dif & 0xffffu; dif != 0; dif &= dif - 1) {
						const uint32_t m = w + Ctz(dif);
						BloqueEscritor(n)[n & (BloqueE - 1)] = Entrada {w0 + m, c[m]}, ++n, q[m] = c[m];
					}
				}
			}
			j = nb * 16;
			for (; j < nw; ++j) // (cola de menos de 16 palabras)
				if (c[j] != q[j]) BloqueEscritor(n)[n & (BloqueE - 1)] = Entrada {w0 + j, c[j]}, ++n, q[j] = c[j];
		}
		const uint64_t b = (n - m_inicio[i]) * sizeof(Entrada);
		m_inicio[i + 1]  = n;
		m_bytes_delta += b;
		return b;
	}
	// (escritor) La ultima foto apuntada, entera (la que lee la pasada en su hilo: 3a, BINDT).
	[[nodiscard]] const E& Vigente() const noexcept { return *reinterpret_cast<const E*>(m_prev); }

	// Bytes de la DCB en curso: deltas y claves (para [mt-foto]).
	[[nodiscard]] uint64_t BytesDelta() const noexcept { return m_bytes_delta; }
	[[nodiscard]] uint64_t BytesClave() const noexcept { return m_bytes_clave; }
	[[nodiscard]] uint64_t Generacion() const noexcept { return m_gen.load(std::memory_order_relaxed); }

	// Cursor de lectura (uno por hilo lector). En(d, i): la foto i (ya publicada) reconstruida.
	class Lector {
	public:
		const E& En(const DeltaDe& d, uint32_t i) {
			const uint64_t g = d.Generacion();
			uint32_t*      s = m_s;
			if ((g != m_gen && !prueba_sin_generacion) || m_i == UINT32_MAX || i < m_i || i / Clave != m_i / Clave || d.EsClave(i)) {
				const uint32_t c = d.ClaveDe(i);
				std::memcpy(s, d.m_claves[c / Clave].get(), sizeof(E));
				m_i = c, m_gen = g;
			}
			for (uint32_t j = m_i + 1; j <= i; ++j)
				for (uint64_t n = d.m_inicio[j]; n < d.m_inicio[j + 1]; ++n) {
					const Entrada& e = d.Bloque(n)[n & (BloqueE - 1)];
					s[e.i]           = e.v;
				}
			m_i = i;
			return *reinterpret_cast<const E*>(m_s);
		}
		void Olvida() noexcept { m_i = UINT32_MAX; }
		bool prueba_sin_generacion = false; // (solo tests/FotoDeltaSim.cpp: control "base de otra DCB")

	private:
		alignas(64) uint32_t m_s[Palabras] {};
		uint32_t m_i   = UINT32_MAX;
		uint64_t m_gen = 0;
	};

private:
	// La clave del grupo de i.
	[[nodiscard]] uint32_t ClaveDe(uint32_t i) const noexcept { return i / Clave * Clave; }
	[[nodiscard]] bool     EsClave(uint32_t i) const noexcept { return i % Clave == 0; }
	[[nodiscard]] static uint32_t Ctz(uint64_t x) noexcept { // (x != 0)
#if defined(_MSC_VER) && !defined(__clang__)
		unsigned long i;
		_BitScanForward64(&i, x);
		return static_cast<uint32_t>(i);
#else
		return static_cast<uint32_t>(__builtin_ctzll(x));
#endif
	}
	[[nodiscard]] static uint64_t Carga(const uint64_t* p) noexcept {
		uint64_t v;
		std::memcpy(&v, p, 8); // (sin suponer alineacion de 8 del origen)
		return v;
	}
	// (lector: solo entradas de fotos publicadas, cuyo bloque ya existe)
	[[nodiscard]] const Entrada* Bloque(uint64_t n) const noexcept { return m_bloques[n >> 16].get(); }
	Entrada* BloqueEscritor(uint64_t n) {
		auto& b = m_bloques[n >> 16];
		if (!b) b = std::make_unique<Entrada[]>(BloqueE);
		return b.get();
	}

	alignas(64) uint32_t m_cur[Palabras];
	alignas(64) uint32_t m_prev[Palabras];
	std::unique_ptr<uint64_t[]>               m_inicio;  // [Tope + 1]: entradas de la foto i = [inicio[i], inicio[i+1])
	std::vector<std::unique_ptr<E>>           m_claves;  // una por grupo de Clave fotos (capacidad fija)
	std::vector<std::unique_ptr<Entrada[]>>   m_bloques; // capacidad fija: nunca se mueve
	std::atomic<uint64_t>                     m_gen {0};
	uint64_t                                  m_bytes_delta = 0, m_bytes_clave = 0;
};

} // namespace Libs::Graphics::Mt::Foto

#endif
