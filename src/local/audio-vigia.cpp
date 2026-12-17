// (audio-vigia) KYTY_AUDIO_VIGIA: que tiene parado el sonido en cada corte (local/audio-vigia.h).

#include "local/audio-vigia.h"

#include "local/local-platform.h"

// (fork-weave-port) The full watcher needs the profiler (perfil.h) and cola-viva.h of our port; without them (this
// branch for now) the functions do nothing and KYTY_AUDIO_VIGIA=1 says so once. The always-on [audiogap] line is in
// libs/audio.cpp and does not depend on this.
#if defined(_WIN32) && __has_include("local/perfil.h") && __has_include("local/cola-viva.h")
#define KYTY_AUDIO_VIGIA_FULL 1
#include "local/cola-viva.h"
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#if defined(KYTY_AUDIO_VIGIA_FULL)
#include <x86intrin.h>
#include "local/perfil.h"
#endif

namespace AudioVigia {

#if defined(KYTY_AUDIO_VIGIA_FULL)

namespace {

constexpr uint32_t MaxThreads = 512;
constexpr uint64_t EbootBegin = 0x900000000ull, EbootEnd = 0x904000000ull; // (01.007.000)
constexpr uint64_t GapUs      = 40000;
constexpr uint64_t SampleAtUs[] = {40000, 100000, 250000, 600000, 1200000, 2000000};
constexpr uint32_t MaxReports = 12;
constexpr size_t   Words      = 24;

struct Thread {
	std::atomic<bool> ready {false};
	std::atomic<bool> alive {false};
	uint32_t          tid    = 0;
	uint64_t          handle = 0; // (escrito antes de ready; solo el vigia lo cierra)
	char              name[32] {};
};

Thread                g_threads[MaxThreads];
std::atomic<uint32_t> g_count {0};
std::atomic<uint64_t> g_last_us {0};
uint64_t              g_tsc0 = 0, g_us0 = 0; // (cola-viva) TSC y reloj al arrancar el vigia: ticks por us

uint64_t NowUs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// "hilo 12" -> "hilo": los trabajadores del mismo grupo juntos.
std::string Group(const char* name) {
	std::string g = name;
	while (!g.empty() && ((g.back() >= '0' && g.back() <= '9') || g.back() == '_' || g.back() == ' ' || g.back() == '#'))
		g.pop_back();
	return g.empty() ? std::string("?") : g;
}

std::string NameOf(uint64_t a) {
	if (a >= EbootBegin && a < EbootEnd) {
		char buf[32];
		std::snprintf(buf, sizeof(buf), "eboot+0x%llx", static_cast<unsigned long long>(a - EbootBegin));
		return buf;
	}
	return Perfil::Name(a);
}

// (estado) Lecturas de la memoria del juego a prueba de punteros malos o paginas vigiladas (sin faltas, sin efectos).
template <typename T>
bool Rd(uint64_t a, T* v) {
	SIZE_T got = 0;
	return a != 0 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), v, sizeof(T), &got) &&
	       got == sizeof(T);
}

// (estado) Lo que el juego tenia en marcha para el sonido en esta muestra (Ghidra, eboot 01.007.000):
// - mezcla: el sistema (objeto de ncaPumpThread +0x58; el argumento del hilo es {0x1ddbc00, objeto}, 0x1ddd5d0):
//   +0x5fe38 granos pedidos por la bomba (0x1de02c0), +0x5fe3c granos hechos (0x1ddffa0); pedidos > hechos = un trabajo
//   de mezcla encolado o corriendo (la bomba no pide otro hasta que acabe: solo encola si hechos == pedidos);
// - NCATaskQueue (puntero en 0x2f09ca8, QueueJob 0x8c3c40 / ProcessJobArray 0x8ce740): [0] = 1 un ProcessJobArray
//   entregado al sistema de trabajos BPE y sin acabar; trabajos esperando ((+0x20 - +0x18) / 0x18) y en proceso
//   ((+0x48 - +0x40) / 0x18);
// - el cerrojo global de Scream (mutex en 0x3362c48, 0x1da78d0 / 0x1dc0270; lo toman la mezcla y snd_* del juego): su dueno.
std::string Estado(uint64_t* owner_tid) {
	*owner_tid = 0;
	char        buf[384];
	std::string out;
	uint64_t    arg = g_pump_arg.load(std::memory_order_acquire), fn = 0, obj = 0, sys = 0;
	uint32_t    req = 0, done = 0, jobs = 0;
	if (Rd(arg, &fn) && fn == EbootBegin + 0x1ddbc00 && Rd(arg + 8, &obj) && Rd(obj + 0x58, &sys) &&
	    Rd(sys + 0x5fe38, &req) && Rd(sys + 0x5fe3c, &done) && Rd(sys + 0x6006c, &jobs)) {
		std::snprintf(buf, sizeof(buf), "mezcla: granos pedidos %u hechos %u (%s), trabajos de mezcla encolados %u", req, done,
		              req != done ? "UN TRABAJO DE MEZCLA SIN ACABAR" : "la bomba no ha pedido", jobs);
		out += buf;
	} else {
		std::snprintf(buf, sizeof(buf), "mezcla: ilegible (arg 0x%llx fn 0x%llx)", static_cast<unsigned long long>(arg),
		              static_cast<unsigned long long>(fn));
		out += buf;
	}
	uint64_t q = 0, b0 = 0, b1 = 0, p0 = 0, p1 = 0, spin = 0;
	uint8_t  run = 0;
	if (Rd(EbootBegin + 0x2f09ca8, &q) && Rd(q, &run) && Rd(q + 8, &spin) && Rd(q + 0x18, &b0) && Rd(q + 0x20, &b1) &&
	    Rd(q + 0x40, &p0) && Rd(q + 0x48, &p1)) {
		std::snprintf(buf, sizeof(buf), " | NCATaskQueue: ProcessJobArray %s, esperando %lld, en proceso %lld%s",
		              run != 0 ? "ENTREGADO SIN ACABAR" : "parado", static_cast<long long>((b1 - b0) / 0x18),
		              static_cast<long long>((p1 - p0) / 0x18), spin != 0 ? ", su cerrojo cogido" : "");
		out += buf;
	} else {
		out += " | NCATaskQueue: ilegible";
	}
	// (cola-viva) Los workers del sistema de trabajos (Ghidra: q[0x2ee6550] + 8 = planificador; +0xaa0 workers; por indice
	// +0xab0 + i*0x10 trabajo actual (funcion en +0x10, o +0x50 si +8 y +0x10 son 0), +0xe10 + i*8 TSC de su inicio
	// (0x83c1e0); +0xf08 grupos desde +0xf10 (0x9220 cada uno), +0x91e0 + i*4 = trabajos clavados a ese worker esperando
	// (fibras suspendidas con bandera 8, solo las reanuda el); +0xe90 + i*8 entrega directa).
	{
		uint64_t q = 0, sch = 0, nw = 0, ng = 0, grupos = 0;
		if (Rd(EbootBegin + 0x2ee6550, &q) && Rd(q + 8, &sch) && Rd(sch + 0xaa0, &nw) && Rd(sch + 0xf08, &ng) &&
		    Rd(sch + 0xf10, &grupos) && nw > 0 && nw <= 32) {
			const uint64_t tsc0 = g_tsc0, us0 = g_us0;
			const uint64_t tsc = __rdtsc(), us = NowUs();
			const double          tpus = us > us0 + 1000 ? static_cast<double>(tsc - tsc0) / static_cast<double>(us - us0) : 0;
			out += " | workers (idx: funcion del trabajo, ms en el, clavados esperando):";
			for (uint64_t i = 0; i < nw; ++i) {
				uint64_t job = 0, t = 0, fn = 0, a8 = 0, hand = 0;
				int32_t  pin = 0;
				(void)Rd(sch + 0xab0 + i * 0x10, &job);
				(void)Rd(sch + 0xe10 + i * 8, &t);
				(void)Rd(sch + 0xe90 + i * 8, &hand);
				for (uint64_t g = 0; g < ng && g < 8; ++g) {
					int32_t c = 0;
					if (Rd(grupos + g * 0x9220 + 0x91e0 + i * 4, &c) && c > 0) pin += c;
				}
				if (job != 0 && Rd(job + 0x10, &fn) && fn == 0 && Rd(job + 8, &a8) && a8 == 0) (void)Rd(job + 0x50, &fn);
				const double ms = job != 0 && tpus > 0 && tsc > t ? static_cast<double>(tsc - t) / tpus / 1000.0 : 0;
				const std::string fname = fn >= EbootBegin && fn < EbootEnd ? NameOf(fn).substr(6) : std::string("?");
				std::snprintf(buf, sizeof(buf), " %llu:%s", static_cast<unsigned long long>(i), job == 0 ? "-" : fname.c_str());
				out += buf;
				if (job != 0) {
					std::snprintf(buf, sizeof(buf), "@%.0f", ms);
					out += buf;
				}
				if (pin > 0) {
					std::snprintf(buf, sizeof(buf), "[%d CLAVADOS]", pin);
					out += buf;
				}
				if (hand != 0) out += "[entrega]";
			}
		} else {
			out += " | workers: ilegible";
		}
		if (ColaViva::On()) {
			std::snprintf(buf, sizeof(buf), " | cola-viva: trabajo visto antes de dormir %llu, girando %llu (giros %llu)",
			              static_cast<unsigned long long>(ColaViva::g_vistos.load(std::memory_order_relaxed)),
			              static_cast<unsigned long long>(ColaViva::g_al_girar.load(std::memory_order_relaxed)),
			              static_cast<unsigned long long>(ColaViva::g_giros.load(std::memory_order_relaxed)));
			out += buf;
		}
	}
	uint64_t m = 0;
	if (Rd(EbootBegin + 0x3362c48, &m) && g_mutex_owner_tid != nullptr) {
		*owner_tid = g_mutex_owner_tid(m);
		if (*owner_tid == 0) {
			out += " | cerrojo Scream: libre";
		} else {
			const char*    who = "no apuntado";
			const uint32_t n   = std::min(g_count.load(std::memory_order_acquire), MaxThreads);
			for (uint32_t i = 0; i < n; ++i)
				if (g_threads[i].ready.load(std::memory_order_acquire) && g_threads[i].tid == *owner_tid) who = g_threads[i].name;
			std::snprintf(buf, sizeof(buf), " | cerrojo Scream: COGIDO por %s (tid %llu, marcado DUENO-SCREAM abajo)", who,
			              static_cast<unsigned long long>(*owner_tid));
			out += buf;
		}
	} else {
		out += " | cerrojo Scream: ilegible";
	}
	return out;
}

bool InExe(uint64_t a) {
	const auto* m = Perfil::FindModule(a);
	return m != nullptr && m->name == "exe";
}

void Run() {
	LocalPlatform::SetThreadName("Kyty.AudioVigia");
	g_tsc0 = __rdtsc();
	g_us0  = NowUs();
	LocalPlatform::PrepareSampling();
	bool                       in_gap   = false;
	uint64_t                   gap_base = 0, gap_from = 0;
	uint32_t                   samples = 0, reports = 0;
	uint64_t                   r0 = 0, b0 = 0, us0 = 0, s0 = 0;
	std::map<std::string, int> groups;
	std::vector<std::string>   estados; // (estado: una linea por muestra)
	uint32_t                   threads_seen = 0;
	uint64_t                   words[Words];
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		// Cerrar las asas de los hilos que acabaron (solo este hilo las usa).
		const uint32_t n = std::min(g_count.load(std::memory_order_acquire), MaxThreads);
		for (uint32_t i = 0; i < n; ++i) {
			Thread& t = g_threads[i];
			if (t.ready.load(std::memory_order_acquire) && !t.alive.load(std::memory_order_acquire) && t.handle != 0) {
				LocalPlatform::CloseThreadForSampling(t.handle);
				t.handle = 0;
			}
		}
		const uint64_t last = g_last_us.load(std::memory_order_acquire);
		if (last == 0) continue;
		const uint64_t now = NowUs();
		if (in_gap && last != gap_base) {
			// El sonido volvio: el informe del hueco.
			in_gap             = false;
			const uint64_t gap = last > gap_base ? last - gap_base : 0;
			if (samples == 0 || reports >= MaxReports) continue;
			++reports;
			const uint64_t r = g_reads.load(std::memory_order_relaxed) - r0;
			const uint64_t b = g_read_bytes.load(std::memory_order_relaxed) - b0;
			const uint64_t u = g_read_us.load(std::memory_order_relaxed) - us0;
			const uint64_t s = g_reads_small.load(std::memory_order_relaxed) - s0;
			std::vector<std::pair<int, std::string>> sorted;
			for (auto& [k, c]: groups) sorted.emplace_back(c, k);
			std::sort(sorted.begin(), sorted.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
			std::printf("[audio-hueco] %.0f ms sin salida de audio a los %.1f s (desde el arranque del vigia): lecturas APR del "
			            "juego en el hueco %llu (%.1f MB, %.1f ms sumados, %llu de <= 64 KiB, hasta %u a la vez); %u muestras de "
			            "%u hilos del juego; donde estaban (veces, hilo, pc | primera funcion del emulador | eboot):\n",
			            static_cast<double>(gap) / 1000.0, static_cast<double>(gap_from) / 1e6, static_cast<unsigned long long>(r),
			            static_cast<double>(b) / 1e6, static_cast<double>(u) / 1000.0, static_cast<unsigned long long>(s),
			            g_reads_in_flight_max.load(std::memory_order_relaxed), samples, threads_seen);
			for (size_t i = 0; i < sorted.size() && i < 24; ++i)
				std::printf("[audio-hueco]   %d x %s\n", sorted[i].first, sorted[i].second.c_str());
			for (const auto& e: estados) std::printf("[audio-hueco]   estado %s\n", e.c_str());
			std::fflush(stdout);
			continue;
		}
		if (now < last || now - last < GapUs) continue;
		if (!in_gap) {
			in_gap   = true;
			gap_base = last;
			static const uint64_t start = now;
			gap_from = now - start;
			samples  = 0;
			groups.clear();
			estados.clear();
			threads_seen = 0;
			r0           = g_reads.load(std::memory_order_relaxed);
			b0           = g_read_bytes.load(std::memory_order_relaxed);
			us0          = g_read_us.load(std::memory_order_relaxed);
			s0           = g_reads_small.load(std::memory_order_relaxed);
			g_reads_in_flight_max.store(g_reads_in_flight.load(std::memory_order_relaxed), std::memory_order_relaxed);
		}
		if (reports >= MaxReports || samples >= std::size(SampleAtUs) || now - last < SampleAtUs[samples]) continue;
		++samples;
		threads_seen = 0;
		uint64_t owner_tid = 0;
		{
			char at[48];
			std::snprintf(at, sizeof(at), "a los %llu ms: ", static_cast<unsigned long long>((now - last) / 1000));
			estados.push_back(at + Estado(&owner_tid));
		}
		for (uint32_t i = 0; i < n; ++i) {
			Thread& t = g_threads[i];
			if (!t.ready.load(std::memory_order_acquire) || !t.alive.load(std::memory_order_acquire) || t.handle == 0) continue;
			std::memset(words, 0, sizeof(words));
			if (!LocalPlatform::SampleThread(t.handle, 0, 0, words, Words)) continue;
			++threads_seen;
			// (Tras ResumeThread: nombrar no asigna con el hilo parado. La cache de modulos de Perfil::Name, con su cerrojo.)
			AcquireSRWLockExclusive(&Perfil::g_write_lock);
			std::string key = (owner_tid != 0 && t.tid == owner_tid ? std::string("DUENO-SCREAM ") : std::string()) + Group(t.name) +
			                  " | " + NameOf(words[0]);
			for (size_t k = 0; k < Words && words[k] != 0; ++k) {
				if (words[k] < EbootBegin && InExe(words[k])) {
					if (k != 0) key += " | " + NameOf(words[k]);
					break;
				}
			}
			key += " |";
			int eboot = 0;
			for (size_t k = 0; k < Words && words[k] != 0 && eboot < 4; ++k) {
				if (words[k] >= EbootBegin && words[k] < EbootEnd) {
					key += " " + NameOf(words[k]);
					++eboot;
				}
			}
			ReleaseSRWLockExclusive(&Perfil::g_write_lock);
			++groups[key];
		}
	}
}

void Start() {
	static std::atomic<bool> started {false};
	if (started.exchange(true)) return;
	try {
		std::thread(Run).detach();
	} catch (...) {
	}
}

} // namespace

void RegisterSlow(const char* name) noexcept {
	const uint32_t i = g_count.fetch_add(1, std::memory_order_acq_rel);
	if (i >= MaxThreads) return;
	Thread& t = g_threads[i];
	t.tid     = LocalPlatform::ThreadId();
	t.handle  = LocalPlatform::OpenThreadForSampling(t.tid);
	std::snprintf(t.name, sizeof(t.name), "%s", name != nullptr ? name : "?");
	t.alive.store(true, std::memory_order_release);
	t.ready.store(true, std::memory_order_release);
}

void UnregisterSlow() noexcept {
	const uint32_t tid = LocalPlatform::ThreadId();
	const uint32_t n   = std::min(g_count.load(std::memory_order_acquire), MaxThreads);
	for (uint32_t i = 0; i < n; ++i) {
		Thread& t = g_threads[i];
		if (t.ready.load(std::memory_order_acquire) && t.tid == tid) t.alive.store(false, std::memory_order_release);
	}
}

void NoteOutputSlow() noexcept {
	if (g_last_us.exchange(NowUs(), std::memory_order_acq_rel) == 0) Start();
}

#else

void RegisterSlow(const char* /*name*/) noexcept {}
void UnregisterSlow() noexcept {}
void NoteOutputSlow() noexcept {
	static std::atomic<bool> said {false};
	if (!said.exchange(true)) {
		std::printf("[audio-vigia] KYTY_AUDIO_VIGIA=1 pedido, pero esta compilacion no trae el perfilador: vigia inactivo\n");
		std::fflush(stdout);
	}
}

#endif

} // namespace AudioVigia
