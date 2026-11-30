#pragma once
// (ccd-ayuda) KYTY_CCD_AYUDA=1 (apagado por defecto): con dos L3 (Ryzen de dos CCD; X3D: el juego va en el CCD con
// V-Cache), los hilos de trabajo del emulador que mueven mucha memoria y no son el render - la grabacion Vulkan
// (Kyty.Record: todas las llamadas al driver) y las subidas (Kyty.Upload, Kyty.Upload2, Kyty.UploadProt: ~12 MB por
// fotograma de copias de memoria del juego a staging) - pasan al OTRO CCD, que el juego deja casi parado.
// Por que (log 20261130-065137-405, NUCLEO-ALTERNA): el CCD del juego lo comparten el render, 14 hilos del juego y esos
// trabajadores; el render es latencia de memoria y vive de su L3 (96 MiB): quitarle a su hermano SMT ~15 % de ocupacion
// ya le dio -0.8 ms de cpu (15.7 -> 14.9). Las copias y el driver ensucian esa L3 y sus nucleos; en el otro CCD no.
// Nada cambia en lo que se graba ni en su orden: solo en que CPU corren esos hilos (afinidad por hilo; al apagar,
// vuelven a la del proceso y al conjunto de CPU por defecto, el de siempre).
// KYTY_CCD_AYUDA_ALTERNA=1: 10 s encendido / 10 s apagado ("[ccd-ayuda] ALTERNA: ..."), para comparar las lineas [fps]
// en el mismo sitio. Linea [ccd-ayuda] cada ~1 s: ms de CPU por segundo de cada hilo movido.
// Con KYTY_RECORDING_CPUS (afinidad dada a mano) no hace nada.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/local-platform.h"
#include "local/vp-render.h"

namespace CcdAyuda {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_CCD_AYUDA");
		const char* r  = std::getenv("KYTY_RECORDING_CPUS");
		const bool  is = v != nullptr && v[0] == '1' && !(r != nullptr && *r != '\0');
		const char* a  = std::getenv("KYTY_CCD_AYUDA_ALTERNA");
		std::printf("[ccd-ayuda] KYTY_CCD_AYUDA=%d (%s)%s\n", is ? 1 : 0,
		            is ? "encendido: grabacion Vulkan y subidas en el otro CCD"
		               : (r != nullptr && *r != '\0' ? "apagado: KYTY_RECORDING_CPUS dado" : "apagado"),
		            is && a != nullptr && a[0] == '1' ? ", KYTY_CCD_AYUDA_ALTERNA=1: 10 s encendido / 10 s apagado" : "");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

constexpr uint32_t Slots = 8;
struct Worker {
	std::atomic<uint64_t>    handle {0};
	std::atomic<const char*> name {nullptr};
	double                   cpu_last = 0; // (hilo de render solo)
};
inline Worker                g_workers[Slots];
inline std::atomic<uint32_t> g_count {0};
inline std::atomic<uint64_t> g_mask {0}; // las CPU del otro CCD mientras esta encendido; 0: apagado

// Al empezar cada hilo de trabajo (en ese hilo). Apagado: una carga.
inline void Register(const char* name) {
	if (!On()) return;
	const uint32_t i = g_count.fetch_add(1, std::memory_order_acq_rel);
	if (i >= Slots) return;
	g_workers[i].name.store(name, std::memory_order_relaxed);
	g_workers[i].handle.store(LocalPlatform::CurrentThreadHandle(), std::memory_order_release);
	if (const uint64_t m = g_mask.load(std::memory_order_acquire); m != 0) (void)LocalPlatform::SetCurrentThreadMask(m);
}

[[nodiscard]] inline int CountOf(uint64_t m) {
	int n = 0;
	for (; m != 0; m &= m - 1) ++n;
	return n;
}

// Una lista "a,b,c" de las CPU de la mascara.
inline void ListOf(uint64_t m, char* out, size_t size) {
	size_t at = 0;
	out[0]    = '\0';
	for (int cpu = 0; cpu < 64 && at + 4 < size; ++cpu)
		if (((m >> cpu) & 1u) != 0) at += static_cast<size_t>(std::snprintf(out + at, size - at, at == 0 ? "%d" : ",%d", cpu));
}

struct State {
	bool     ready = false, usable = false, applied = false;
	uint64_t other = 0, process = 0;
	std::chrono::steady_clock::time_point start {}, second {};
};
inline State g_state; // (hilo de render solo)

inline void Apply(State& s, bool on) {
	char list[256];
	ListOf(on ? s.other : s.process, list, sizeof(list));
	g_mask.store(on ? s.other : 0, std::memory_order_release);
	const uint32_t n  = std::min<uint32_t>(g_count.load(std::memory_order_acquire), Slots);
	uint32_t       ok = 0;
	for (uint32_t i = 0; i < n; ++i)
		if (const uint64_t h = g_workers[i].handle.load(std::memory_order_acquire); h != 0)
			ok += LocalPlatform::PinThreadHandleToCpuList(h, list) ? 1u : 0u;
	s.applied       = on;
	const auto secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - s.start).count();
	std::printf("[ccd-ayuda] ALTERNA: %s (segundo %lld): %u de %u hilos en 0x%llx\n", on ? "ENCENDIDO" : "APAGADO",
	            static_cast<long long>(secs), ok, n, static_cast<unsigned long long>(on ? s.other : s.process));
	std::fflush(stdout);
}

// Cada flip, hilo de render (LiveControl::Flip). Apagado: una carga.
inline void OnFlip() {
	if (!On()) return;
	auto&      s   = g_state;
	const auto now = std::chrono::steady_clock::now();
	if (!s.ready) {
		s.ready        = true;
		s.start        = now;
		s.second       = now;
		const int ideal = VpRender::g_ideal_cpu.load(std::memory_order_relaxed);
		const auto cpu  = ideal >= 0 ? static_cast<uint32_t>(ideal) : LocalPlatform::CurrentCpu();
		const uint64_t own = cpu < 64 ? LocalPlatform::L3MaskOfCpu(cpu) : 0;
		s.process          = LocalPlatform::ProcessAffinityCpuMask();
		s.other            = s.process & ~own;
		s.usable           = own != 0 && s.process != 0 && CountOf(s.other) >= 4;
		std::printf("[ccd-ayuda] render en CPU %u, su L3 0x%llx, otro CCD 0x%llx: %s\n", cpu, static_cast<unsigned long long>(own),
		            static_cast<unsigned long long>(s.other),
		            s.usable ? "en marcha" : "no se puede (una sola L3 o pocas CPU fuera): no hago nada");
		std::fflush(stdout);
	}
	if (!s.usable) return;
	static const bool alterna = [] {
		const char* a = std::getenv("KYTY_CCD_AYUDA_ALTERNA");
		return a != nullptr && a[0] == '1';
	}();
	bool want = true;
	if (alterna) want = ((std::chrono::duration_cast<std::chrono::seconds>(now - s.start).count() / 10) % 2) == 0;
	if (want != s.applied) Apply(s, want);
	const double wall = std::chrono::duration<double>(now - s.second).count();
	if (wall < 1.0) return;
	s.second       = now;
	const uint32_t n = std::min<uint32_t>(g_count.load(std::memory_order_acquire), Slots);
	std::printf("[ccd-ayuda] 1 s %s:", s.applied ? "ENCENDIDO" : "APAGADO");
	for (uint32_t i = 0; i < n; ++i) {
		const uint64_t h = g_workers[i].handle.load(std::memory_order_acquire);
		if (h == 0) continue;
		const double cpu_s = LocalPlatform::ThreadCpuSeconds(h);
		const char*  name  = g_workers[i].name.load(std::memory_order_relaxed);
		if (g_workers[i].cpu_last == 0) std::printf(" %s (empieza)", name != nullptr ? name : "?");
		else std::printf(" %s %.0f ms/s", name != nullptr ? name : "?", (cpu_s - g_workers[i].cpu_last) * 1e3 / wall);
		g_workers[i].cpu_last = cpu_s;
	}
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace CcdAyuda
