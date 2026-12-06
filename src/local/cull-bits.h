#pragma once
// (cull-bits) ENCENDIDO por defecto, KYTY_CULL_BITS=0 lo apaga ( A/B: KYTY_CULL_BITS_AB=1 en una ventana de KYTY_CONVAR_AB): la lectura
// de vuelta de los bits del cull del XPR (y de cualquier lectura del juego de datos que la GPU escribio) espera SOLO a la
// GPU que los escribio, no a todo lo que el hilo de render tradujo despues.
//
// Por que (Ghidra projelf_par1 + logs):
//   - 0xa0de50 graba "XPRPreRender" (0xa04ed0 flags 2 -> SubmitJob 0xa18840 -> 0x911c90 = sce::Agc::submitGraphics kNormal);
//     el job 0xa0a980 graba 0xa0ac90 (-> 0xa1f600 por objeto) y 0xa0b020 (-> 0xa0b120/0xa20750 cascadas, 0xa1f930 por
//     objeto): cada dispatch escribe 4 buffers RW NUEVOS del arena 0x2f64408 (0x7f9cf0, V# 0x909460 flags 0x805) y lee los
//     datos de objeto, una textura (param_2[7]+0xe8, la profundidad/HiZ) y una tabla global (0x2f0a5f8+0x678). Acaba con la
//     etiqueta 0x912bc0/0x912960 (FUN_01d18830 -> RELEASE_MEM). Los pases (0xab6080) esperan la etiqueta (0x8351b0) y
//     leen los bits en 0xa1f290 -> 0xad8bc0 / 0xad92f0 (parpadeo6: SettleChunkBitsFix -> RaizSettleRange -> ReadMemory).
//   - Log 20261203-065014-919 (B): [parpadeo6] ~4.000 lecturas de vuelta por 5 s (~15 por fotograma, ~4,8 culls) con
//     1,0-1,3 ms de media cada una (750-1.100 ms/s de hilos del juego); [paso-largo]: "bits 0xa1f290" es la mayor espera
//     en 56 de 150 tirones. Con KYTY_READBACK_QUEUE=1 (el del usuario) una lectura cuyo ultimo escritor (el cull) aun
//     corre en la GPU va a la cola grafica: copia grabada DETRAS de todo lo traducido hasta ese momento + Flush, y
//     CopyGuestReadback espera ese tick (MasterSemaphore::Wait de todo). Las lecturas que no son la primera del cull
//     (~10 por fotograma, ~0,8 ms cada una segun [serie1]/[prisa1]: etiqueta -> bits 2,4 ms la primera) esperan asi al
//     trabajo grafico del fotograma que el render ya tradujo despues del cull (profundidad, GBuffer...).
// Lo que hace (nativo, como la consola: la etiqueta del cull dice "estos bits estan"; nada mas):
//   - BeginGuestReadback: la ventana se estrecha a lo que es definitivo cuando acabe el ULTIMO ESCRITOR de las paginas
//     pedidas (antes solo si ese escritor ya habia acabado), y la copia va a la cola de transferencia esperando por
//     semaforo de linea de tiempo SOLO ese tick (el modo 2 de KYTY_READBACK_QUEUE, ya escrito y nunca usado), si ese
//     tick ya esta cerrado y entregado (menor que el tick abierto). Si el escritor esta en el buffer abierto: como antes.
//   - Mismo registro de escritores que ya usa el modo 1 (el del usuario): no anade ninguna suposicion nueva. Las paginas
//     cuyo escritor es posterior quedan de la GPU (una lectura posterior las lee de vuelta, como hace el modo 1).
// NO es serie1 (no mueve el cull a otra cola ni cambia el orden de traduccion), ni prisa1 (no adelanta el envio del cull),
// ni etiq-lote (no toca etiquetas ni esperas del juego), ni memo/precarga (no lee nada antes de que el juego lo pida), ni
// paralelo especulativo (nada se traduce antes ni en otro hilo).
// Linea "[cull-bits]" cada 5 s (hilo del juego): por lado A/B, lecturas de vuelta de los bits por fotograma, su espera
// media, la espera de bits por fotograma (lo que el paso del juego pierde) y por que camino fue cada lectura;
// "evitado" = (A - B) ms por fotograma.

#include "local/ab-interruptores.h"
#include "local/medir-fases.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace CullBits {

// (tirones-camara) ENCENDIDO por defecto; KYTY_CULL_BITS=0 lo apaga. Leido una vez.
// Log 20261205-072416-199 (mina, camara en movimiento): ventanas de tiron1 con carga/juego 21 y 25 (render 11 ms, idle
// 8-9 ms/fot); [rb-compartida] fase "tick grafico" max 19.8 / 28.2 ms (3-5 ms quieto), [parpadeo6] lecturas de vuelta
// 8646 / 10889 ms por 5 s (6668 quieto), ampr 3 comandos/s (sin disco). Ghidra: 0xab6080 (pase) espera la etiqueta en
// 0x8351b0 (bucle sobre 0x83a760) y lee los bits en 0xa1f290 -> 0xad92f0: en PS5 la etiqueta = el cull acabo; aqui la
// copia esperaba a TODO el trabajo grafico traducido despues del cull.
[[nodiscard]] inline bool Forced() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_BITS");
		return !(v != nullptr && v[0] == '0' && v[1] == '\0');
	}();
	return on;
}
// KYTY_CULL_BITS_AB en alguna ventana de KYTY_CONVAR_AB.
[[nodiscard]] inline bool AbOn() noexcept {
	static const bool on = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		const bool  r  = ab != nullptr && std::strstr(ab, "KYTY_CULL_BITS_AB") != nullptr;
		if (r || Forced()) {
			std::printf("[cull-bits] %s: la lectura de vuelta de lo que la GPU escribio espera solo a su ultimo escritor "
			            "(cola de transferencia, semaforo de su tick), no a todo lo traducido despues. Linea [cull-bits] cada 5 s.\n",
			            r ? "KYTY_CULL_BITS_AB (solo en sus ventanas)" : "encendido por defecto (KYTY_CULL_BITS=0 lo apaga)");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}
inline std::atomic<int>* g_slot = nullptr;
// Para esta lectura (hilo de la GPU, BeginGuestReadback).
[[nodiscard]] inline bool Now() noexcept {
	if (AbOn()) return AbInterruptores::Cached(g_slot, "KYTY_CULL_BITS_AB") != 0; // (A/B: solo en sus ventanas)
	return Forced();
}
[[nodiscard]] inline bool Measuring() noexcept { return Forced() || AbOn(); }

// (cull-envio) ENCENDIDO por defecto, KYTY_CULL_ENVIO=0 lo apaga. El command buffer del cull del XPR (forma de serie1:
// dispatches + etiqueta, sin draws; el CS f133d4a008c3259d) se envia a la GPU en cuanto acaba de traducirse, en vez del
// envio aplazable (DeferrableFlush deja el buffer abierto si la GPU lleva >= 2 envios y le anade lo grafico siguiente).
// Por que: log 20261205-074233-032 (a778d48, Boletaria): ~1.900 de ~2.600 lecturas de bits por 5 s salian "aun detras
// de la cola grafica" (el tick del cull seguia abierto al leer el juego) y esperaban todo lo traducido despues. Con el
// tick cerrado, cull-bits manda la copia a la cola de transferencia esperando solo ese tick. prisa1 (log
// 20261203-020655-469) midio esto mismo SIN cull-bits: neutro (+0,03 ms etiqueta->bits) porque entonces la copia iba
// igualmente por la cola grafica; por eso quedo apagado. Coste: <= 1 envio mas por cull (~5 por fotograma).
[[nodiscard]] inline bool Envio() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_ENVIO");
		const bool  r = Forced() && !(v != nullptr && v[0] == '0' && v[1] == '\0');
		std::printf("[cull-envio] %s\n", r ? "encendido por defecto (KYTY_CULL_ENVIO=0 lo apaga): el cull del XPR va a la GPU al traducirlo"
		                                   : "apagado (envio aplazable como antes)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
// (cull-envio, hilo de render) culls enviados al traducirlos; de ellos, los que el envio aplazable habria dejado abiertos.
inline std::atomic<uint64_t> g_envio_culls {0}, g_envio_extra {0};
// (rb-libre) Lecturas de vuelta por la segunda cola de transferencia (KYTY_RB_LIBRE) y su espera (WaitGuestReadbackGpu).
inline std::atomic<uint64_t> g_libre_n {0}, g_libre_ns {0};

// Camino de una lectura de vuelta del juego (BufferCache::ReadMemory, hilo del juego).
enum Path : uint32_t { PNone = 0, PGraphics = 1, PTransferDone = 2, PTransferInflight = 3, Paths = 4 };
struct Local {
	uint64_t ns    = 0;        // espera de las lecturas de vuelta (CopyGuestReadback) desde el ultimo Take
	uint32_t n     = 0;        // cuantas
	uint32_t paths[Paths] {};  // por camino
};
inline thread_local Local t_local;

// ReadMemory, tras CopyGuestReadback (o sin peticion).
inline void NoteReadback(uint32_t path, uint64_t ns) noexcept {
	if (!Measuring()) return;
	t_local.ns += ns;
	++t_local.n;
	++t_local.paths[path < Paths ? path : 0];
}

// La ventana de convar-ab en curso es una base (la pone ConvarAb::OnFlip al cambiar de ventana).
inline std::atomic<bool> g_base_window {false};
// Lado contado: 0 A (ventanas base), 1 B (las de KYTY_CULL_BITS_AB=1), -1 no se cuenta (asiento, u otra prueba del cmd).
[[nodiscard]] inline int Side() noexcept {
	if (!AbOn()) return Forced() ? 1 : 0;
	const int s = MedirFases::g_bda_side.load(std::memory_order_relaxed);
	if (s < 3 || s >= MedirFases::Asiento) return -1;
	if (Now()) return 1;
	return g_base_window.load(std::memory_order_relaxed) ? 0 : -1;
}

struct alignas(64) Acc {
	std::atomic<uint64_t> settles {0};      // asentados de bits con lectura de vuelta
	std::atomic<uint64_t> settle_us {0};    // su tiempo (todo el asentado)
	std::atomic<uint64_t> max_us {0};
	std::atomic<uint64_t> rb_n {0}, rb_ns {0};
	std::atomic<uint64_t> paths[Paths] {};
	std::atomic<uint64_t> frames {0};
};
inline Acc g_acc[2];

inline void AtomicMax(std::atomic<uint64_t>& a, uint64_t v) noexcept {
	uint64_t cur = a.load(std::memory_order_relaxed);
	while (v > cur && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {}
}

// SettleChunkBitsFix: antes del asentado (vacia lo de este hilo).
inline void SettleBegin() noexcept {
	if (Measuring()) t_local = {};
}
// SettleChunkBitsFix: tras el asentado; `readback` = el asentado leyo de vuelta.
inline void SettleEnd(bool readback, uint64_t us) noexcept {
	if (!Measuring()) return;
	const int side = Side();
	if (side >= 0 && readback) {
		auto& a = g_acc[side];
		a.settles.fetch_add(1, std::memory_order_relaxed);
		a.settle_us.fetch_add(us, std::memory_order_relaxed);
		AtomicMax(a.max_us, us);
		a.rb_n.fetch_add(t_local.n, std::memory_order_relaxed);
		a.rb_ns.fetch_add(t_local.ns, std::memory_order_relaxed);
		for (uint32_t p = 0; p < Paths; ++p) a.paths[p].fetch_add(t_local.paths[p], std::memory_order_relaxed);
	}
	t_local = {};
}
// convar-ab (hilo de render), cada fotograma contado de una ventana.
inline void NoteFrame() noexcept {
	if (!Measuring()) return;
	const int side = Side();
	if (side >= 0) g_acc[side].frames.fetch_add(1, std::memory_order_relaxed);
}

inline void MaybeReport() noexcept {
	if (!Measuring()) return;
	static std::atomic<int64_t> last {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now, std::memory_order_relaxed);
		return;
	}
	if (now - prev < 5'000'000'000LL || !last.compare_exchange_strong(prev, now, std::memory_order_relaxed)) return;
	if (!AbOn()) {
		// (tirones-camara) Sin A/B: lo de los ultimos 5 s (lado 1 = encendido).
		static uint64_t                last[6] {};
		const auto&                    a = g_acc[1];
		const uint64_t                 v[6] {a.settles.load(std::memory_order_relaxed), a.settle_us.load(std::memory_order_relaxed),
		                                     a.paths[PGraphics].load(std::memory_order_relaxed),
		                                     a.paths[PTransferDone].load(std::memory_order_relaxed),
		                                     a.paths[PTransferInflight].load(std::memory_order_relaxed),
		                                     a.rb_ns.load(std::memory_order_relaxed)};
		uint64_t d[6];
		for (int i = 0; i < 6; ++i) d[i] = v[i] - last[i], last[i] = v[i];
		const uint64_t rb = d[2] + d[3] + d[4];
		static uint64_t last_e[2] {};
		const uint64_t  ec = g_envio_culls.load(std::memory_order_relaxed), ex = g_envio_extra.load(std::memory_order_relaxed);
		const uint64_t  dc = ec - last_e[0], dx = ex - last_e[1];
		last_e[0] = ec, last_e[1] = ex;
		static uint64_t last_l[2] {};
		const uint64_t  ln = g_libre_n.load(std::memory_order_relaxed), lns = g_libre_ns.load(std::memory_order_relaxed);
		const uint64_t  dln = ln - last_l[0], dlns = lns - last_l[1];
		last_l[0] = ln, last_l[1] = lns;
		std::printf("[cull-bits] 5 s (KYTY_CULL_BITS=0 lo apaga): bits leidos de vuelta %llu, espera media %.3f ms (max acumulado "
		            "%.2f ms); copias: esperas EVITADAS (solo al cull, cola de transferencia) %llu (ya acabado %llu + cull en "
		            "curso %llu), aun detras de la cola grafica %llu; espera de copia media %.3f ms; rb-libre (KYTY_RB_LIBRE=0 lo apaga): libres %llu, espera media %.3f ms | cull-envio%s: culls enviados al traducir %llu, envios extra %llu (%.1f/s)\n",
		            static_cast<unsigned long long>(d[0]), d[0] != 0 ? static_cast<double>(d[1]) / 1000.0 / static_cast<double>(d[0]) : 0.0,
		            static_cast<double>(a.max_us.load(std::memory_order_relaxed)) / 1000.0,
		            static_cast<unsigned long long>(d[3] + d[4]), static_cast<unsigned long long>(d[3]),
		            static_cast<unsigned long long>(d[4]), static_cast<unsigned long long>(d[2]),
		            rb != 0 ? static_cast<double>(d[5]) / 1e6 / static_cast<double>(rb) : 0.0,
		            static_cast<unsigned long long>(dln), dln != 0 ? static_cast<double>(dlns) / 1e6 / static_cast<double>(dln) : 0.0, Envio() ? "" : " (APAGADO)",
		            static_cast<unsigned long long>(dc), static_cast<unsigned long long>(dx), static_cast<double>(dx) / 5.0);
		std::fflush(stdout);
		return;
	}
	double per_frame[2] {}, mean[2] {};
	for (int s = 0; s < 2; ++s) {
		const auto&    a  = g_acc[s];
		const uint64_t fr = a.frames.load(std::memory_order_relaxed), n = a.settles.load(std::memory_order_relaxed);
		const double   us = static_cast<double>(a.settle_us.load(std::memory_order_relaxed));
		// (Sin convar-ab no hay fotogramas contados: por segundo de partida en su lugar.)
		per_frame[s] = fr != 0 ? us / 1000.0 / static_cast<double>(fr) : 0.0;
		mean[s]      = n != 0 ? us / 1000.0 / static_cast<double>(n) : 0.0;
	}
	std::printf("[cull-bits] A/B acumulado (A = lectura de vuelta como antes, B = espera solo al ultimo escritor):");
	for (int s = 0; s < 2; ++s) {
		const auto&    a  = g_acc[s];
		const uint64_t fr = a.frames.load(std::memory_order_relaxed), n = a.settles.load(std::memory_order_relaxed);
		const uint64_t rn = a.rb_n.load(std::memory_order_relaxed);
		std::printf(" | %s: fotogramas %llu, asentados con lectura de vuelta %llu (%.1f/fot), espera media %.3f ms (max %.2f), "
		            "BITS %.3f ms/fot; lecturas %llu (espera de copia %.3f ms media): cola grafica %llu, transferencia hecha %llu, "
		            "transferencia esperando al escritor %llu, sin copia %llu",
		            s == 0 ? "A" : "B", static_cast<unsigned long long>(fr), static_cast<unsigned long long>(n),
		            fr != 0 ? static_cast<double>(n) / static_cast<double>(fr) : 0.0, mean[s],
		            static_cast<double>(a.max_us.load(std::memory_order_relaxed)) / 1000.0, per_frame[s],
		            static_cast<unsigned long long>(rn),
		            rn != 0 ? static_cast<double>(a.rb_ns.load(std::memory_order_relaxed)) / 1e6 / static_cast<double>(rn) : 0.0,
		            static_cast<unsigned long long>(a.paths[PGraphics].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(a.paths[PTransferDone].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(a.paths[PTransferInflight].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(a.paths[PNone].load(std::memory_order_relaxed)));
	}
	std::printf(" | EVITADO por paso (A - B): %+.3f ms/fot de espera de bits, %+.3f ms por asentado (veredicto: ver [convar-ab] RESUMEN)\n",
	            per_frame[0] - per_frame[1], mean[0] - mean[1]);
	std::fflush(stdout);
}

} // namespace CullBits
