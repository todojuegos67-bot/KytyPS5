#pragma once
// (E2 "los datos antes que la etiqueta, como la PS5", 12-03) KYTY_UNIFICADA_BITS=1 (APAGADO por defecto;
// "KYTY_UNIFICADA_BITS_AB=1" en una ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana). SOLO con E1 activo en esa
// ventana (KYTY_UNIFICADA_ETIQ / _AB, local/unificada-etiq.h): sin E1 no hace nada.
//
// En la PS5 el cull del XPR escribe sus bits en la memoria del juego y el RELEASE_MEM de detras pone la etiqueta cuando
// esos bytes ya estan: el juego espera la etiqueta (0xab6080 -> 0x8351b0) y lee los bits (0xa1f290) sin mas. Con E1 la
// etiqueta ya llega cuando la GPU termina, pero los bits siguen en el buffer de la GPU: el asentado del juego
// (SettleChunkBitsFix, 0xa1f290) pide entonces una lectura de vuelta por seccion y la espera (56 tirones "bits 0xa1f290",
// 8,3 ms de media). Aqui los bits de esa etiqueta se copian a la memoria del juego DETRAS del cull y ANTES de la etiqueta:
//   - en la traduccion del RELEASE_MEM (valor 1) de una etiqueta XPR: los rangos que el juego leera (la tabla del
//     fotograma, aprendida en 0xa1f290: Parpadeo7::MatchLabel) se piden como una lectura asincrona justo detras del cull
//     (GpuResourceManager::PrefetchGuestReads, una orden entre envios) y el buffer se envia ya; un ayudante los copia a la
//     memoria del juego en cuanto la GPU acaba (nadie espera: ni el juego ni el hilo de render);
//   - E1 RETIENE la etiqueta hasta que esa copia esta hecha (una marca en la cola del ayudante, en orden), el hilo de
//     render retira las lecturas ya copiadas (las paginas pasan a la CPU) y entonces escribe la etiqueta;
//   - el asentado del juego queda como red: si algo no llego, lee de vuelta como hoy (se cuenta como "fallo").
// SALVAGUARDA: la de E1 (KYTY_UNIFICADA_ETIQ_MS, 50 ms): una etiqueta retenida mas tiempo se escribe como con E1 solo.
// KYTY_UNIFICADA_BITS_VERIFICAR=1: el ayudante guarda los bytes que copio; en el asentado del juego (lado B) los bytes que
// el juego va a leer se comparan con ellos (un cambio = error de coherencia: algo los piso despues), se cuentan y se
// imprimen los 20 primeros.
// Linea "[unificada-bits]" cada 5 s, lados: A = E1 solo, B = E1 + E2 (las ventanas sin E1 no cuentan).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>

#include "local/ab-interruptores.h"
#include "local/unificada-etiq.h"

namespace UnificadaBits {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 por ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;
inline bool              g_verificar = false;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_UNIFICADA_BITS");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	const char* ver  = std::getenv("KYTY_UNIFICADA_BITS_VERIFICAR");
	int         modo = 0;
	if (v == nullptr || v[0] != '0') modo = 1; // (05/12) ENCENDIDO por defecto; =0 lo apaga
	if (v == nullptr && ab != nullptr && std::strstr(ab, "KYTY_UNIFICADA_BITS_AB") != nullptr) modo = 2;
	g_verificar  = ver != nullptr && ver[0] == '1';
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		if (modo != 0) {
			std::printf("[unificada-bits] KYTY_UNIFICADA_BITS: %s (bits del cull copiados a la memoria del juego antes de la "
			            "etiqueta de E1; solo con E1 activo)%s\n",
			            modo == 1 ? "encendido" : "lo deciden las ventanas de KYTY_CONVAR_AB",
			            g_verificar ? " + VERIFICAR" : "");
			std::fflush(stdout);
		}
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? Leer() : m;
}
[[nodiscard]] inline bool Midiendo() { return Modo() != 0; }
// Encendido ahora: E2 pedido y E1 activo.
[[nodiscard]] inline bool On() {
	const int m = Modo();
	if (m == 0) return false;
	if (m == 2 && AbInterruptores::Cached(g_slot, "KYTY_UNIFICADA_BITS_AB") == 0) return false;
	return UnificadaEtiq::On();
}
// Lado: -1 sin E1 (no cuenta), 0 = E1 solo (A), 1 = E1 + E2 (B).
[[nodiscard]] inline int Lado() {
	if (!Midiendo() || !UnificadaEtiq::On()) return -1;
	return On() ? 1 : 0;
}
inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---- orden: marcas de etiqueta (hilo de render las pide, el ayudante las cumple en orden) ----
inline std::atomic<uint64_t> g_pedida {0}; // ultima marca pedida (hilo de render)
inline std::atomic<uint64_t> g_hecha {0};  // ultima marca cuyas copias anteriores estan en la memoria del juego
[[nodiscard]] inline uint64_t Pedir() { return g_pedida.fetch_add(1, std::memory_order_acq_rel) + 1; }
inline void Hecha(uint64_t marca) {
	uint64_t cur = g_hecha.load(std::memory_order_relaxed);
	while (marca > cur && !g_hecha.compare_exchange_weak(cur, marca, std::memory_order_acq_rel)) {}
}
[[nodiscard]] inline bool Lista(uint64_t marca) { return marca == 0 || g_hecha.load(std::memory_order_acquire) >= marca; }

// ---- medida ----
enum Cuenta : uint32_t {
	Etiquetas,      // etiquetas XPR con bits pedidos antes (B)
	Rangos,         // rangos pedidos
	SinRangos,      // etiqueta valor 1 sin rangos aprendidos (no XPR o aun sin aprender)
	Retenidas,      // etiquetas que esperaron a la copia tras acabar la GPU
	Salvaguardas,   // etiquetas escritas por la salvaguarda con la copia aun sin hacer
	Retiradas,      // lecturas copiadas retiradas por el hilo de render antes de la etiqueta
	Asentados,      // asentados del juego en 0xa1f290 (por lado)
	ConLectura,     // ... que aun leyeron de vuelta (A: todas las de hoy; B: fallos)
	Verificados,    // asentados B comparados con lo copiado
	Errores,        // ... distintos (coherencia)
	Cuentas
};
inline std::atomic<uint64_t> g_c[2][Cuentas] {};
inline std::atomic<uint64_t> g_asent_us[2] {}, g_ret_ns {0}, g_ret_max_ns {0}, g_copia_bytes {0};
inline std::atomic<uint64_t> g_fot[2] {};
inline uint64_t              g_last_flips = 0;
inline int64_t               g_last_report = 0;

inline void Nota(Cuenta c, int lado, uint64_t n = 1) {
	if (lado >= 0 && lado < 2) g_c[lado][c].fetch_add(n, std::memory_order_relaxed);
}
inline void NotaRetencion(int64_t ns) {
	if (ns < 0) return;
	g_ret_ns.fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
	auto prev = g_ret_max_ns.load(std::memory_order_relaxed);
	while (static_cast<uint64_t>(ns) > prev && !g_ret_max_ns.compare_exchange_weak(prev, static_cast<uint64_t>(ns), std::memory_order_relaxed)) {}
}
// (E1Land, hilo de render) lo que espero a la copia del ayudante (como mucho 0,3 ms por vez).
inline std::atomic<uint64_t> g_render_ns {0}, g_render_n {0};
inline void NotaEsperaRender(int64_t ns) {
	if (ns < 0) return;
	g_render_ns.fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
	g_render_n.fetch_add(1, std::memory_order_relaxed);
}
// (SettleChunkBitsFix, hilo del juego) un asentado de los bits: `lectura` = leyo de vuelta; `us` su tiempo.
inline void NotaAsentado(bool lectura, uint64_t us) {
	if (!Midiendo()) return;
	const int l = Lado();
	if (l < 0) return;
	Nota(Asentados, l);
	if (lectura) Nota(ConLectura, l);
	g_asent_us[l].fetch_add(us, std::memory_order_relaxed);
}

// ---- VERIFICAR: lo que el ayudante copio (los ultimos 256 tramos) ----
struct Tramo {
	uint64_t             at = 0;
	int64_t              t_ns = 0;
	std::vector<uint8_t> bytes;
};
inline std::mutex          g_ver_mutex;
inline std::vector<Tramo>  g_ver;
inline size_t              g_ver_next = 0;
inline std::atomic<uint32_t> g_ver_impresos {0};
// (ayudante, tras copiar) `data`: los bytes del juego en [at, at + size) tal como quedaron.
inline void GuardarCopia(uint64_t at, const uint8_t* data, uint64_t size) {
	if (!g_verificar || size == 0 || size > 512u * 1024u) return;
	g_copia_bytes.fetch_add(size, std::memory_order_relaxed);
	std::lock_guard lock(g_ver_mutex);
	if (g_ver.size() < 256) g_ver.emplace_back();
	auto& t = g_ver[g_ver_next];
	g_ver_next = (g_ver_next + 1) % 256;
	t.at   = at;
	t.t_ns = NowNs();
	t.bytes.assign(data, data + size);
}
// (hilo del juego, lado B, antes del asentado) `now`: los bytes que el juego va a leer. Compara con la copia mas reciente
// (de menos de 100 ms) que los contiene.
inline void Verificar(uint64_t at, const uint8_t* now, uint64_t size) {
	if (!g_verificar || size == 0) return;
	const int64_t t = NowNs();
	std::lock_guard lock(g_ver_mutex);
	const Tramo*    best = nullptr;
	for (const auto& tr: g_ver)
		if (at >= tr.at && at + size <= tr.at + tr.bytes.size() && t - tr.t_ns < 100'000'000 && (best == nullptr || tr.t_ns > best->t_ns))
			best = &tr;
	if (best == nullptr) return;
	Nota(Verificados, 1);
	const uint8_t* ref = best->bytes.data() + (at - best->at);
	if (std::memcmp(ref, now, size) == 0) return;
	Nota(Errores, 1);
	if (g_ver_impresos.fetch_add(1, std::memory_order_relaxed) < 20) {
		uint64_t first = 0, diff = 0;
		while (first < size && ref[first] == now[first]) ++first;
		for (uint64_t i = 0; i < size; ++i) diff += ref[i] != now[i];
		std::printf("[unificada-bits] ERROR DE COHERENCIA: bits 0x%llx+0x%llx, %llu bytes distintos (primero +0x%llx) entre "
		            "la copia de hace %.2f ms y lo que el juego lee\n",
		            static_cast<unsigned long long>(at), static_cast<unsigned long long>(size), static_cast<unsigned long long>(diff),
		            static_cast<unsigned long long>(first), static_cast<double>(t - best->t_ns) / 1e6);
		std::fflush(stdout);
	}
}

// (Hilo de render, E1Land) fotogramas por lado y la linea cada 5 s.
inline void Vuelta(uint64_t flips, int64_t now) {
	if (!Midiendo()) return;
	if (flips > g_last_flips) {
		const int l = Lado();
		if (l >= 0) g_fot[l].fetch_add(flips - g_last_flips, std::memory_order_relaxed);
		g_last_flips = flips;
	}
	if (g_last_report == 0) g_last_report = now;
	if (now - g_last_report < 5'000'000'000) return;
	g_last_report = now;
	const auto c = [](int l, Cuenta k) { return static_cast<double>(g_c[l][k].load(std::memory_order_relaxed)); };
	double     fot[2], lec[2], ms[2];
	for (int l = 0; l < 2; ++l) {
		fot[l] = std::max(1.0, static_cast<double>(g_fot[l].load(std::memory_order_relaxed)));
		lec[l] = c(l, ConLectura) / fot[l];
		ms[l]  = static_cast<double>(g_asent_us[l].load(std::memory_order_relaxed)) / 1000.0 / fot[l];
	}
	const double ret_n = std::max(1.0, c(1, Retenidas));
	std::printf("[unificada-bits] acumulado (A = E1 solo, B = E1 + E2): A: fot %.0f | asentados 0xa1f290 %.1f/fot, lecturas de "
	            "vuelta %.2f/fot, espera del juego en los bits %.3f ms/fot | B: fot %.0f | asentados %.1f/fot, lecturas de vuelta "
	            "(fallos) %.2f/fot, espera %.3f ms/fot | EVITADO: %.2f lecturas/fot, %.3f ms/fot de espera del juego | B: "
	            "etiquetas XPR con bits antes %.0f (%.1f/fot, rangos %.0f, sin rangos %.0f), retiradas por el render %.0f | "
	            "COSTE: etiqueta retenida tras la GPU %.0f veces, media %.3f ms max %.3f ms (lo que la etiqueta llega mas tarde), "
	            "hilo de render esperando la copia %.3f ms/fot (%.0f veces) | escritas SIN la copia (salvaguarda u orden) %.0f | VERIFICAR: %.0f comparados, ERRORES DE COHERENCIA %.0f\n",
	            static_cast<double>(g_fot[0].load(std::memory_order_relaxed)), c(0, Asentados) / fot[0], lec[0], ms[0],
	            static_cast<double>(g_fot[1].load(std::memory_order_relaxed)), c(1, Asentados) / fot[1], lec[1], ms[1],
	            lec[0] - lec[1], ms[0] - ms[1], c(1, Etiquetas), c(1, Etiquetas) / fot[1], c(1, Rangos), c(1, SinRangos),
	            c(1, Retiradas), c(1, Retenidas), static_cast<double>(g_ret_ns.load(std::memory_order_relaxed)) / 1e6 / ret_n,
	            static_cast<double>(g_ret_max_ns.load(std::memory_order_relaxed)) / 1e6,
	            static_cast<double>(g_render_ns.load(std::memory_order_relaxed)) / 1e6 / fot[1],
	            static_cast<double>(g_render_n.load(std::memory_order_relaxed)), c(1, Salvaguardas), c(1, Verificados),
	            c(1, Errores));
	std::fflush(stdout);
}

} // namespace UnificadaBits
