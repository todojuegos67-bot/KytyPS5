#pragma once
// (rb-compartida) Lecturas de vuelta COMPARTIDAS: un hilo del juego cuya lectura cae en una ventana que otro hilo ya
// esta copiando (BufferCache::CopyGuestReadback, rama "copying" ya cogido) espera a ESE OTRO hilo, sin limite.
//
// Por que (log 20261203-074434-701 + Ghidra projelf_par1 + mapa kyty_emulator-4a5ce5655):
//   - [audio-hueco] 613 ms a los 232,1 s: en las 4 muestras (43, 104, 256, 608 ms) un BPE JobWorkerThread en
//     "NtWaitForAlertByThreadId | exe+0xe7ab87 | eboot+0xad8c20". exe+0xe7ab87 = CopyGuestReadback+0x97, la vuelta de
//     WaitOnAddress del bucle `while (!request->copied) request->copied.wait(false)` (la rama de quien NO copia: el
//     `copying.exchange(true)` de la entrada ya era true). eboot+0xad8c20 = `MOV RSI,[R15]` de 0xad8bc0 (el dibujo por
//     chunks al que salta 0xa1f290): la lectura de la palabra de bits del cull (param_2), falta de lectura -> ReadMemory.
//   - Ningun otro de los 26 hilos del juego esta en CopyGuestReadback/MasterSemaphore en esas muestras: quien copia es un
//     hilo del emulador (no muestreado). En el mismo segundo la caja negra da fence <= 5 ms y 60 fps: la GPU no tarda
//     600 ms; lo que tarda es el otro hilo antes de poner `copied`.
// Medida (siempre que haya una espera compartida, coste: un reloj por lectura de vuelta): linea "[rb-compartida]" cada
// 5 s con esperas compartidas, su total y la mayor, y de la mayor: el hilo que copiaba (nombre), en que fase estaba al
// empezar la espera (cola de transferencia / tick grafico / operaciones prioritarias / escribiendo) y cuanto duro cada
// fase suya. Ademas las fases de TODAS las copias (la mas larga de cada una), para ver si la GPU o la escritura tardan.
// Arreglo KYTY_RB_COMPARTIDA=1 (apagado por defecto): quien comparte no espera al otro hilo: espera la MISMA GPU
// (el mismo valor de la cola de transferencia o el mismo tick, y las mismas operaciones prioritarias) y si la copia aun
// no ha empezado la hace el mismo (Pending -> Copying, el mismo CAS de siempre); si ya ha empezado, espera solo a que
// acabe. Mismos bytes, mismo momento minimo (lo que la GPU escribio, nada antes): la coherencia no cambia. `copied`
// solo lo pone quien hizo la copia (o quien vio la peticion desvinculada), asi CopyGuestReadback sigue volviendo solo
// con los bytes ya en la memoria del juego (E2/unificada-bits cuenta con ello).

#include "local/local-platform.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace RbCompartida {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RB_COMPARTIDA");
		const bool  r = v == nullptr || v[0] != '0'; // encendido por defecto (probado 03/12: quito el corte de audio de 613 ms); =0 como antes
		std::printf("[rb-compartida] KYTY_RB_COMPARTIDA=%d: %s. Linea [rb-compartida] cada 5 s si hubo esperas compartidas.\n",
		            r ? 1 : 0,
		            r ? "una lectura de vuelta compartida espera a la GPU ella misma y copia si nadie ha empezado (no espera a otro hilo)"
		              : "como antes (la lectura compartida espera al hilo que copia)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

// Fase de quien copia (GuestReadback::fase).
enum Fase : uint32_t { FNada = 0, FCola = 1, FTick = 2, FPrioridad = 3, FEscribe = 4, FHecha = 5, Fases = 6 };
inline const char* NombreFase(uint32_t f) noexcept {
	switch (f) {
	case FNada: return "sin empezar";
	case FCola: return "esperando la cola de transferencia";
	case FTick: return "esperando el tick grafico";
	case FPrioridad: return "esperando operaciones prioritarias";
	case FEscribe: return "escribiendo en la memoria del juego";
	case FHecha: return "hecha";
	default: return "?";
	}
}

inline int64_t AhoraNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

inline void Max(std::atomic<uint64_t>& a, uint64_t v) noexcept {
	uint64_t cur = a.load(std::memory_order_relaxed);
	while (v > cur && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {}
}

struct Contadores {
	std::atomic<uint64_t> copias {0};                 // copias hechas (todas)
	std::atomic<uint64_t> fase_max_us[Fases] {};      // la fase mas larga de una copia, por fase
	std::atomic<uint64_t> fase_us[Fases] {};          // suma por fase
	std::atomic<uint64_t> compartidas {0};            // esperas de quien no copiaba
	std::atomic<uint64_t> compartidas_us {0};
	std::atomic<uint64_t> robadas {0};                // (arreglo) copias hechas por quien compartia
	std::atomic<uint64_t> max_us {0};                 // la espera compartida mas larga
	// De la mayor (la escribe quien la bate; carrera benigna: es una muestra):
	std::atomic<uint32_t> max_tid {0};
	std::atomic<uint32_t> max_fase_ini {0};
	std::atomic<uint64_t> max_fases_us[Fases] {};
};
inline Contadores g_c;
inline std::atomic<int64_t> g_ultimo_ns {0};

// Quien copia: el tiempo de cada fase (llamada al pasar de fase).
inline void NotaFase(uint32_t fase, uint64_t us) noexcept {
	if (fase >= Fases) return;
	g_c.fase_us[fase].fetch_add(us, std::memory_order_relaxed);
	Max(g_c.fase_max_us[fase], us);
}

// Quien compartia: su espera, y de quien copiaba el tid, la fase al empezar y sus fases.
inline void NotaCompartida(uint64_t us, uint32_t tid, uint32_t fase_ini, const uint64_t* fases_us) noexcept {
	g_c.compartidas.fetch_add(1, std::memory_order_relaxed);
	g_c.compartidas_us.fetch_add(us, std::memory_order_relaxed);
	uint64_t cur = g_c.max_us.load(std::memory_order_relaxed);
	while (us > cur) {
		if (g_c.max_us.compare_exchange_weak(cur, us, std::memory_order_relaxed)) {
			g_c.max_tid.store(tid, std::memory_order_relaxed);
			g_c.max_fase_ini.store(fase_ini, std::memory_order_relaxed);
			for (uint32_t f = 0; f < Fases; ++f) g_c.max_fases_us[f].store(fases_us[f], std::memory_order_relaxed);
			break;
		}
	}
}

// Linea cada 5 s: la imprime el primer hilo que acaba una copia pasados los 5 s (un CAS); solo si hubo esperas
// compartidas (el nombre del hilo que copiaba se busca entonces, una vez).
inline void MaybeReport() noexcept {
	const int64_t now  = AhoraNs();
	int64_t       last = g_ultimo_ns.load(std::memory_order_relaxed);
	if (last == 0) {
		g_ultimo_ns.compare_exchange_strong(last, now, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5'000'000'000ll || !g_ultimo_ns.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	auto&      c    = g_c;
	const auto take = [](std::atomic<uint64_t>& a) { return static_cast<unsigned long long>(a.exchange(0, std::memory_order_relaxed)); };
	const auto copias = take(c.copias);
	unsigned long long fmax[Fases], fsum[Fases], mf[Fases];
	for (uint32_t f = 0; f < Fases; ++f) {
		fmax[f] = take(c.fase_max_us[f]);
		fsum[f] = take(c.fase_us[f]);
		mf[f]   = c.max_fases_us[f].exchange(0, std::memory_order_relaxed);
	}
	const auto     n       = take(c.compartidas);
	const auto     n_us    = take(c.compartidas_us);
	const auto     robadas = take(c.robadas);
	const auto     max_us  = take(c.max_us);
	const uint32_t tid     = c.max_tid.exchange(0, std::memory_order_relaxed);
	const uint32_t fini    = c.max_fase_ini.exchange(0, std::memory_order_relaxed);
	if (n == 0) return;
	std::string quien = "?";
	if (tid != 0 && max_us >= 20000) // (the thread list only for a wait worth naming: a snapshot of the process' threads)
		for (const auto& [t, name]: LocalPlatform::ProcessThreads())
			if (t == tid) {
				quien = name.empty() ? std::string("(sin nombre)") : name;
				break;
			}
	const double s = static_cast<double>(now - last) / 1e9;
	std::printf("[rb-compartida] %.1f s (KYTY_RB_COMPARTIDA=%d): lecturas de vuelta compartidas (esperando a otro hilo) %llu, "
	            "%.2f ms en total; copiadas por quien compartia %llu | LA MAYOR %.2f ms: copiaba el hilo %s (tid %u), que al "
	            "empezar la espera estaba %s; sus fases (ms): cola %.2f tick %.2f prioritarias %.2f escribir %.2f | todas las copias "
	            "(%llu), la fase mas larga / suma (ms): cola %.2f/%.1f tick %.2f/%.1f prioritarias %.2f/%.1f escribir %.2f/%.1f\n",
	            s, On() ? 1 : 0, n, static_cast<double>(n_us) / 1000.0, robadas, static_cast<double>(max_us) / 1000.0,
	            quien.c_str(), tid, NombreFase(fini), mf[FCola] / 1000.0, mf[FTick] / 1000.0, mf[FPrioridad] / 1000.0,
	            mf[FEscribe] / 1000.0, copias, fmax[FCola] / 1000.0, fsum[FCola] / 1000.0, fmax[FTick] / 1000.0,
	            fsum[FTick] / 1000.0, fmax[FPrioridad] / 1000.0, fsum[FPrioridad] / 1000.0, fmax[FEscribe] / 1000.0,
	            fsum[FEscribe] / 1000.0);
	std::fflush(stdout);
}

} // namespace RbCompartida
