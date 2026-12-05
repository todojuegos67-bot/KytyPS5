#pragma once
// (E1 "etiquetas como la PS5", 12-03) KYTY_UNIFICADA_ETIQ=1 (APAGADO por defecto; "KYTY_UNIFICADA_ETIQ_AB=1" en una
// ventana de KYTY_CONVAR_AB lo enciende solo en esa ventana): las etiquetas de fin de pipe (RELEASE_MEM / EVENT_WRITE_EOP
// con dato, sin interrupcion) se escriben en la memoria del juego cuando la GPU ha terminado el trabajo de delante, como
// el CP de la PS5, y no al traducirlas. El traductor no las espera: una SOMBRA (direccion -> ultimo valor traducido) le
// da el valor en orden de traduccion (WAIT_REG_MEM, COND_EXEC, lecturas del procesador), como hoy.
//
// Por que: hoy la etiqueta se escribe al traducir; el juego (CPU) la ve antes de que la GPU haya hecho el trabajo y lee
// mascaras / bits que aun no estan (0xab6080 espera *etiqueta == 1 con 0x8351b0 y luego 0xa1f290 lee los bits del cull;
// 0xadac62 la mascara): de ahi la vigilancia y la lectura de vuelta. La via P7 C5 (DeferLabelWrite) ya las escribia al
// completar pero costaba ~+52 ms/fot: CommandProcessor::WaitRegMem leia la memoria, la etiqueta aun no estaba y
// SuspendPm4 dejaba el render esperando a la GPU (ocioso 26-34 ms). Con la sombra esa espera no existe.
//
// Seguridad (lo que congelo etiq-lote, 2b0ded4b8/2cd33af1d, log 20261203-053747-582: STALL a los 0,3 s de la primera
// ventana B, render ocioso, hilo principal del juego en KernelWaitEventFlag desde 0xb2761f (GameCoreLoop) y los
// trabajadores de trabajos 0x83b520 sin nada: una etiqueta escrita en otro hilo, que no llego):
//   - la etiqueta la escribe SIEMPRE el hilo de render (el mismo que hoy, con los mismos fallos de pagina): la operacion
//     diferida del tick (CommandScheduler::DeferOperation, en PopPendingOperations) o, si otro hilo la ejecuta, la
//     marca lista y el hilo de render la escribe en su siguiente vuelta; nunca el hilo de prioridad ni otro;
//   - orden: en orden de traduccion (una cola FIFO), y una escritura inmediata a una direccion con etiqueta pendiente
//     va detras (como en C5);
//   - avance: el buffer con una etiqueta se envia al acabar su envio (como la PS5, el CP no lo retiene), el hilo de render
//     ocioso con etiquetas pendientes vuelve cada 0,2 ms (envia lo abierto y las escribe);
//   - SALVAGUARDA: una etiqueta pendiente mas de KYTY_UNIFICADA_ETIQ_MS (50 ms por defecto) la escribe el hilo de render
//     como hoy (con las de delante) y se cuenta en [unificada-etiq];
//   - con interrupcion, especulacion, KYTY_PAR_QUEUES, par-render armado, otro hilo o grabadora: como hoy (inmediata).
// Medida: linea "[unificada-etiq]" cada 5 s por lado (A = apagado, B = encendido): espera del juego en sus etiquetas
// (usleep de 0x8351b0, ms/fot), esperas del traductor que resolvio la sombra, latencia etiqueta -> GPU -> memoria,
// salvaguardas, envios por etiqueta. El veredicto de ms/fot y picos: [convar-ab] RESUMEN y [paso-largo].
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace UnificadaEtiq {

inline std::atomic<int>  g_modo {-1}; // -1 sin leer; 0 apagado; 1 encendido; 2 lo deciden las ventanas de KYTY_CONVAR_AB
inline std::atomic<int>* g_slot = nullptr;
inline int64_t           g_max_ns = 50'000'000;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_UNIFICADA_ETIQ");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0; // (apagado por defecto hasta medirlo)
	if (v == nullptr || v[0] != '0') modo = 1; // (05/12) ENCENDIDO por defecto; =0 lo apaga
	if (v == nullptr && ab != nullptr && std::strstr(ab, "KYTY_UNIFICADA_ETIQ_AB") != nullptr) modo = 2;
	if (const char* ms = std::getenv("KYTY_UNIFICADA_ETIQ_MS"); ms != nullptr && *ms != '\0') {
		const long k = std::strtol(ms, nullptr, 10);
		if (k >= 5 && k <= 1000) g_max_ns = static_cast<int64_t>(k) * 1'000'000;
	}
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[unificada-etiq] KYTY_UNIFICADA_ETIQ: %s (etiquetas de fin de pipe escritas cuando la GPU termina, "
		            "como la PS5; el traductor usa su sombra; salvaguarda %lld ms)\n",
		            modo == 1 ? "encendido" : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB" : "apagado (como antes)",
		            static_cast<long long>(g_max_ns / 1'000'000));
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? Leer() : m;
}
[[nodiscard]] inline bool On() {
	const int m = Modo();
	if (m != 2) return m == 1;
	return AbInterruptores::Cached(g_slot, "KYTY_UNIFICADA_ETIQ_AB") != 0;
}
[[nodiscard]] inline int Lado() { return On() ? 1 : 0; }

inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---- medida (solo con modo != 0), [lado] 1 = encendido en ese momento ----
enum Cuenta : uint32_t {
	Aplazadas,      // etiquetas escritas al terminar la GPU
	Inmediatas,     // encendido, pero escritas al traducir (interrupcion, especulacion, hilo, ...)
	Escritas,       // aplazadas ya escritas (por la GPU terminada)
	Salvaguardas,   // escritas por la salvaguarda (pendientes > KYTY_UNIFICADA_ETIQ_MS)
	ForzadasOrden,  // escritas antes de tiempo por orden (lectura parcial, escritura grande, cambio a par-render armado)
	EsperasSombra,  // WAIT_REG_MEM cumplidos por la sombra (la memoria aun no tenia la etiqueta): espera evitada
	LecturasSombra, // lecturas del procesador servidas por la sombra
	SuspTraductor,  // WAIT_REG_MEM no cumplidos (el render espera) mientras este lado
	EnviosEtiqueta, // buffers enviados al acabar su envio por llevar una etiqueta (la PS5 no los retiene)
	EnviosOcioso,   // buffer abierto enviado por el hilo ocioso para que llegue la etiqueta
	LatN,           // etiquetas con latencia medida
	Cuentas
};
inline std::atomic<uint64_t> g_c[2][Cuentas] {};
inline std::atomic<uint64_t> g_lat_ns[2] {}, g_lat_max_ns[2] {};
inline std::atomic<uint64_t> g_juego_ns[2] {}, g_juego_n[2] {}; // usleep de 0x8351b0 (el juego esperando una etiqueta)
inline std::atomic<uint64_t> g_fot[2] {};
inline uint64_t              g_last_flips = 0;
inline int64_t               g_last_report = 0;

inline void Nota(Cuenta c, int lado) {
	if (Modo() != 0) g_c[lado][c].fetch_add(1, std::memory_order_relaxed);
}
inline void Nota(Cuenta c) {
	if (Modo() != 0) g_c[Lado()][c].fetch_add(1, std::memory_order_relaxed);
}
inline void NotaLatencia(int lado, int64_t ns) {
	if (Modo() == 0 || ns < 0) return;
	g_c[lado][LatN].fetch_add(1, std::memory_order_relaxed);
	g_lat_ns[lado].fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
	auto prev = g_lat_max_ns[lado].load(std::memory_order_relaxed);
	while (static_cast<uint64_t>(ns) > prev &&
	       !g_lat_max_ns[lado].compare_exchange_weak(prev, static_cast<uint64_t>(ns), std::memory_order_relaxed)) {
	}
}
// (KernelUsleep, hilo del juego) `ret`: la direccion de vuelta de la llamada. FUN_008351b0 (eboot 01.007.000) es la espera
// del juego sobre una etiqueta (*etiqueta op valor con 0x83a760); tras 1000 vueltas llama a sceKernelUsleep(1). El eboot
// esta en 0x900000000.
inline void NotaUsleep(const void* ret, uint64_t ns) {
	if (Modo() == 0) return;
	const auto rva = reinterpret_cast<uint64_t>(ret) - 0x900000000ull;
	if (rva < 0x8351b0ull || rva >= 0x835380ull) return;
	const int l = Lado();
	g_juego_ns[l].fetch_add(ns, std::memory_order_relaxed);
	g_juego_n[l].fetch_add(1, std::memory_order_relaxed);
}

// (Hilo de render) Fotogramas por lado (los flips desde la ultima vez van al lado de ahora) y la linea cada 5 s.
inline void Vuelta(uint64_t flips, int64_t now) {
	if (Modo() == 0) return;
	if (flips > g_last_flips) {
		g_fot[Lado()].fetch_add(flips - g_last_flips, std::memory_order_relaxed);
		g_last_flips = flips;
	}
	if (g_last_report == 0) g_last_report = now;
	if (now - g_last_report < 5'000'000'000) return;
	g_last_report = now;
	std::printf("[unificada-etiq] acumulado por lado (A = como hoy, B = etiquetas al terminar la GPU):");
	for (int l = 0; l < 2; ++l) {
		const auto   c   = [&](Cuenta k) { return static_cast<unsigned long long>(g_c[l][k].load(std::memory_order_relaxed)); };
		const double fot = std::max<double>(1.0, static_cast<double>(g_fot[l].load(std::memory_order_relaxed)));
		const double jms = static_cast<double>(g_juego_ns[l].load(std::memory_order_relaxed)) / 1e6;
		const auto   ln  = g_c[l][LatN].load(std::memory_order_relaxed);
		std::printf(" %s: fot %.0f | juego esperando etiqueta (0x8351b0) %.3f ms/fot (%llu usleep) | aplazadas %llu (%.1f/fot), "
		            "escritas %llu, inmediatas %llu | latencia etiqueta->GPU->memoria media %.2f ms max %.2f ms | esperas del "
		            "traductor evitadas por la sombra %llu (%.1f/fot), lecturas por la sombra %llu, render esperando "
		            "WAIT_REG_MEM %llu (%.1f/fot) | SALVAGUARDAS %llu, forzadas por orden %llu | envios por etiqueta %llu, "
		            "por ocioso %llu;",
		            l == 0 ? "A" : "B", static_cast<double>(g_fot[l].load(std::memory_order_relaxed)), jms / fot,
		            static_cast<unsigned long long>(g_juego_n[l].load(std::memory_order_relaxed)), c(Aplazadas),
		            static_cast<double>(c(Aplazadas)) / fot, c(Escritas), c(Inmediatas),
		            ln != 0 ? static_cast<double>(g_lat_ns[l].load(std::memory_order_relaxed)) / 1e6 / static_cast<double>(ln) : 0.0,
		            static_cast<double>(g_lat_max_ns[l].load(std::memory_order_relaxed)) / 1e6, c(EsperasSombra),
		            static_cast<double>(c(EsperasSombra)) / fot, c(LecturasSombra), c(SuspTraductor),
		            static_cast<double>(c(SuspTraductor)) / fot, c(Salvaguardas), c(ForzadasOrden), c(EnviosEtiqueta),
		            c(EnviosOcioso));
	}
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace UnificadaEtiq
