// wolv-weave-c (18/12): censo de los dispatches de computo, para decidir el weave de dispatches (opcion B) con datos.
// Solo mide: no cambia nada de lo que hace el hilo GPU. Solo con Weave::Active() (sin weave, Scope no hace nada:
// apagado = identico). Cada dispatch del hilo GPU se clasifica (una sola clase, por prioridad):
//   rt        cadena RT/BVH (pipeline de trazado o compute con BVH, MIMG 0xE5): la hace siempre el hilo GPU;
//   srt-espera su SRT/descriptor lee bytes que la GPU aun no ha bajado: se suspende (WaitSrtDownload);
//   srt-gpu   (muestra 1 de cada 8) alguna lectura del SRT cae en bytes escritos por la GPU o bajando: un worker
//             no la puede leer limpia (TryReadGpuCleanBackingWeave da false) -> "necesita SRT de GPU";
//   indirecto DISPATCH_INDIRECT (argumentos en memoria de la GPU) sin lo anterior;
//   limpio    nada de lo anterior (en la muestra): un worker podria prepararlo;
//   saltado   no llego a grabar (lista de salto, programa nulo, grupos 0).
// Ademas: ms del hilo GPU por clase y la espera al SRT (WaitSrtDownload) en ms. Texto compartido con la simulacion
// (tools/weave-c/sim-censo): sin dependencias del emulador.
#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace Weave::DispatchCensus {

enum Kind : uint32_t { KRt, KSrtWait, KSrtGpu, KIndirect, KClean, KSkipped, KCount };
inline constexpr const char* KindName[KCount] = {"rt", "srt-espera", "srt-gpu", "indirecto", "limpio", "saltado"};
inline constexpr uint32_t    SampleEvery      = 8; // la sonda de bytes de la GPU, 1 de cada 8 dispatches

struct Counters {
	// [0] cola grafica (la del weave), [1] colas de computo.
	std::atomic<uint64_t> n[2][KCount] {};
	std::atomic<uint64_t> ns[2][KCount] {};
	std::atomic<uint64_t> sampled[2] {}; // dispatches con la sonda puesta
	std::atomic<uint64_t> sampled_gpu[2] {};
	std::atomic<uint64_t> srt_reads {}, srt_reads_gpu {};
	std::atomic<uint64_t> wait_ns {}, waits {};
};
inline Counters g_counters;

struct State {
	uint32_t depth = 0; // DispatchIndirect -> DispatchDirect (KYTY_INDIRECT_THREADS_ON_CPU): solo el de fuera
	bool     probe = false, rt = false, srt_gpu = false, deferred = false, ran = false, indirect = false, compute = false;
	uint64_t seq   = 0;
	std::chrono::steady_clock::time_point begin {};
};
inline thread_local State t_state;

// La sonda del SRT esta puesta en este hilo (leer antes de mirar los bytes: la mirada cuesta).
[[nodiscard]] inline bool Probing() noexcept {
	return t_state.depth != 0 && t_state.probe;
}
// Una lectura del SRT del dispatch en curso; `gpu`: cae en bytes escritos por la GPU o bajando.
inline void NoteSrtRead(bool gpu) noexcept {
	g_counters.srt_reads.fetch_add(1, std::memory_order_relaxed);
	if (gpu) {
		g_counters.srt_reads_gpu.fetch_add(1, std::memory_order_relaxed);
		t_state.srt_gpu = true;
	}
}
inline void NoteRt() noexcept {
	if (t_state.depth != 0) t_state.rt = true;
}
inline void NoteDeferred() noexcept {
	if (t_state.depth != 0) t_state.deferred = true;
}
inline void NoteRan() noexcept {
	if (t_state.depth != 0) t_state.ran = true;
}
inline void NoteSrtWait(uint64_t ns) noexcept {
	g_counters.wait_ns.fetch_add(ns, std::memory_order_relaxed);
	g_counters.waits.fetch_add(1, std::memory_order_relaxed);
}

// La clase de un dispatch terminado (texto unico: lo usa la simulacion).
[[nodiscard]] inline Kind Classify(const State& s) noexcept {
	if (s.rt) return KRt;
	if (s.deferred) return KSrtWait;
	if (!s.ran) return KSkipped;
	if (s.srt_gpu) return KSrtGpu;
	if (s.indirect) return KIndirect;
	return KClean;
}

// Alrededor de CommandProcessor::DispatchDirect/DispatchIndirect (hilo que ejecuta la cola).
class Scope {
public:
	Scope(bool active, bool indirect, bool compute_queue) noexcept {
		if (!active) return;
		auto& s  = t_state;
		counted_ = true;
		if (s.depth++ != 0) return;
		on_       = true;
		s.probe   = (s.seq++ % SampleEvery) == 0;
		s.rt = s.srt_gpu = s.deferred = s.ran = false;
		s.indirect = indirect;
		s.compute  = compute_queue;
		s.begin    = std::chrono::steady_clock::now();
	}
	~Scope() {
		if (!on_) {
			if (counted_) t_state.depth--;
			return;
		}
		auto&       s   = t_state;
		const auto  ns  = static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - s.begin).count());
		const Kind  k   = Classify(s);
		const auto  q   = s.compute ? 1 : 0;
		g_counters.n[q][k].fetch_add(1, std::memory_order_relaxed);
		g_counters.ns[q][k].fetch_add(ns, std::memory_order_relaxed);
		if (s.probe && k != KRt && k != KSrtWait && k != KSkipped) {
			g_counters.sampled[q].fetch_add(1, std::memory_order_relaxed);
			if (s.srt_gpu) g_counters.sampled_gpu[q].fetch_add(1, std::memory_order_relaxed);
		}
		s.depth = 0;
		s.probe = false;
	}
	Scope(const Scope&)            = delete;
	Scope& operator=(const Scope&) = delete;

private:
	bool on_ = false, counted_ = false;
};

// Una linea cada 5 s (el informe [weave] del hilo GPU). `frames`: flips del juego en el periodo (>= 1).
inline void Report(double frames, FILE* out = stdout) {
	if (frames < 1.0) frames = 1.0;
	auto&    c = g_counters;
	uint64_t n[2][KCount], ns[2][KCount], total[2] = {0, 0};
	for (int q = 0; q < 2; q++)
		for (uint32_t k = 0; k < KCount; k++) {
			n[q][k]  = c.n[q][k].exchange(0, std::memory_order_relaxed);
			ns[q][k] = c.ns[q][k].exchange(0, std::memory_order_relaxed);
			total[q] += n[q][k];
		}
	const uint64_t sampled = c.sampled[0].exchange(0, std::memory_order_relaxed);
	const uint64_t sgpu    = c.sampled_gpu[0].exchange(0, std::memory_order_relaxed);
	const uint64_t csamp   = c.sampled[1].exchange(0, std::memory_order_relaxed);
	const uint64_t cgpu    = c.sampled_gpu[1].exchange(0, std::memory_order_relaxed);
	const uint64_t reads   = c.srt_reads.exchange(0, std::memory_order_relaxed);
	const uint64_t rgpu    = c.srt_reads_gpu.exchange(0, std::memory_order_relaxed);
	const uint64_t wns     = c.wait_ns.exchange(0, std::memory_order_relaxed);
	const uint64_t waits   = c.waits.exchange(0, std::memory_order_relaxed);
	const auto pct = [](uint64_t a, uint64_t b) { return b != 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
	char list[2][512];
	for (int q = 0; q < 2; q++) {
		int at = 0;
		list[q][0] = '\0';
		for (uint32_t k = 0; k < KCount && at >= 0 && at < static_cast<int>(sizeof(list[q])); k++) {
			at += std::snprintf(list[q] + at, sizeof(list[q]) - static_cast<size_t>(at), "%s%s %.1f/f (%.0f %%, %.2f ms/f)",
			                    k == 0 ? "" : ", ", KindName[k], static_cast<double>(n[q][k]) / frames, pct(n[q][k], total[q]),
			                    static_cast<double>(ns[q][k]) / 1e6 / frames);
		}
	}
	// La fraccion "necesita SRT de GPU" de lo que un worker podria tomar (sin rt ni saltados): espera + muestra.
	const uint64_t cand    = n[0][KSrtWait] + n[0][KSrtGpu] + n[0][KIndirect] + n[0][KClean];
	const double   wait_f  = pct(n[0][KSrtWait], cand);
	const double   gpu_f   = (100.0 - wait_f) * (sampled != 0 ? static_cast<double>(sgpu) / static_cast<double>(sampled) : 0.0);
	std::fprintf(out,
	             "[weave] dispatches cola grafica: %.1f/f: %s | necesita SRT de GPU %.1f %% (espera %.1f %% + leidos de la GPU "
	             "%.1f %%, muestra %llu), sin SRT de GPU %.1f %%\n",
	             static_cast<double>(total[0]) / frames, list[0], wait_f + gpu_f, wait_f, gpu_f,
	             static_cast<unsigned long long>(sampled), cand != 0 ? 100.0 - wait_f - gpu_f : 0.0);
	std::fprintf(out,
	             "[weave] dispatches colas de computo: %.1f/f: %s | muestra %llu, leidos de la GPU %.1f %% | lecturas SRT "
	             "(muestra) %llu, de la GPU %.1f %% | espera SRT %.2f ms/f (%llu esperas, %.2f ms cada una)\n",
	             static_cast<double>(total[1]) / frames, list[1], static_cast<unsigned long long>(csamp), pct(cgpu, csamp),
	             static_cast<unsigned long long>(reads), pct(rgpu, reads), static_cast<double>(wns) / 1e6 / frames,
	             static_cast<unsigned long long>(waits), waits != 0 ? static_cast<double>(wns) / 1e6 / static_cast<double>(waits) : 0.0);
}

} // namespace Weave::DispatchCensus
