// (perfil-juego) KYTY_PERFIL_JUEGO=1: muestreador de los hilos del juego (local/perfil-juego.h).

#include "local/perfil-juego.h"

#include "local/cadena.h"
#include "local/local-platform.h"
#include "local/perfil.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <intrin.h>
#endif

namespace PerfilJuego {

#if defined(_WIN32)
namespace {

constexpr uint64_t EbootBegin = 0x900000000ull, EbootEnd = 0x904000000ull; // (01.007.000)
constexpr size_t   Frames     = Perfil::Frames;
constexpr size_t   AddrSlots  = 1u << 14u;
constexpr size_t   StackSlots = 1u << 12u;
constexpr uint32_t MaxThreads = 256;
constexpr uint32_t MaxGroups  = 10;
// Grupos fijos: 0 el hilo del fotograma por reloj antes del primer envio (o todo, sin KYTY_CADENA), 1 despues del primer
// envio, 2 el hilo del fotograma por CPU; desde 3 por nombre; el ultimo "otros".
constexpr uint32_t GroupWallBefore = 0, GroupWallAfter = 1, GroupFrameCpu = 2, GroupFirstNamed = 3, GroupOthers = MaxGroups - 1;

struct Slot {
	uint64_t key;
	uint64_t us;
};
struct StackSlot {
	uint64_t hash;
	uint64_t us;
	uint64_t words[Frames];
};
struct Tables {
	Slot      self[AddrSlots];
	Slot      incl[AddrSlots];
	StackSlot stacks[StackSlots];
	uint64_t  total_us;
	uint64_t  samples;
	uint64_t  dropped;
	uint64_t  where_us[4]; // hoja: 0 juego (eboot), 1 emulador (exe), 2 nucleo (ntdll), 3 otro
};
struct Group {
	char     name[40] {};
	Tables*  t = nullptr;
	uint64_t cpu_ns = 0;       // CPU de sus hilos (QueryThreadCycleTime), en la ventana del informe
	uint64_t cpu_ns_total = 0; // desde el principio (lo medido)
	uint32_t threads = 0;
};
struct Thread {
	std::atomic<bool> ready {false};
	std::atomic<bool> alive {false};
	uint32_t          tid    = 0;
	uint64_t          handle = 0;
	uint32_t          group  = GroupOthers;
	std::atomic<bool> frame {false};
	uint64_t          last_cycles = 0;
	bool              have_cycles = false;
	char              name[40] {};
};

Thread                g_threads[MaxThreads];
std::atomic<uint32_t> g_thread_count {0};
std::atomic<uint32_t> g_frame_tid {0};
Group                 g_groups[MaxGroups];
std::mutex            g_group_mutex; // (nombres de grupo; registro, raro)
uint32_t              g_named = GroupFirstNamed;
SRWLOCK               g_table_lock = SRWLOCK_INIT; // (el muestreador y el escritor; nunca con un hilo suspendido)
std::string           g_prefix;                   // logs/perfil-juego-<sello>
uint64_t              g_period_us = 1000;
uint32_t              g_per_tick  = 3;
std::atomic<bool>     g_started {false};

void Normalize(const char* in, char* out, size_t n) {
	std::snprintf(out, n, "%s", in != nullptr && in[0] != '\0' ? in : "sin-nombre");
	size_t len = std::strlen(out);
	while (len > 1 && ((out[len - 1] >= '0' && out[len - 1] <= '9') || out[len - 1] == ' ' || out[len - 1] == '_' ||
	                   out[len - 1] == '#' || out[len - 1] == '-' || out[len - 1] == '[' || out[len - 1] == ']'))
		out[--len] = '\0';
}

uint32_t GroupOf(const char* name) {
	char key[40];
	Normalize(name, key, sizeof(key));
	std::lock_guard lock(g_group_mutex);
	for (uint32_t g = GroupFirstNamed; g < g_named; ++g)
		if (std::strcmp(g_groups[g].name, key) == 0) return g;
	if (g_named < GroupOthers) {
		std::snprintf(g_groups[g_named].name, sizeof(g_groups[g_named].name), "%s", key);
		return g_named++;
	}
	return GroupOthers;
}

void Add(Slot* table, uint64_t key, uint64_t us, Tables* t) {
	if (key == 0) return;
	size_t i = Perfil::Mix(key) & (AddrSlots - 1);
	for (size_t n = 0; n < 256; ++n, i = (i + 1) & (AddrSlots - 1)) {
		if (table[i].key == key) {
			table[i].us += us;
			return;
		}
		if (table[i].key == 0) {
			table[i].key = key;
			table[i].us  = us;
			return;
		}
	}
	++t->dropped;
}

void AddStack(Tables* t, const uint64_t* w, uint64_t us) {
	uint64_t h = 0x9e3779b97f4a7c15ull;
	for (size_t k = 0; k < Frames; ++k) h = Perfil::Mix(h ^ w[k]) + k;
	if (h == 0) h = 1;
	size_t i = h & (StackSlots - 1);
	for (size_t n = 0; n < 64; ++n, i = (i + 1) & (StackSlots - 1)) {
		StackSlot& s = t->stacks[i];
		if (s.hash == h && std::memcmp(s.words, w, sizeof(s.words)) == 0) {
			s.us += us;
			return;
		}
		if (s.hash == 0) {
			s.hash = h;
			s.us   = us;
			std::memcpy(s.words, w, sizeof(s.words));
			return;
		}
	}
	++t->dropped;
}

struct Ranges {
	uint64_t exe_begin = 0, exe_end = 0, ntdll_begin = 0, ntdll_end = 0;
};
Ranges g_ranges;

void ModuleRange(HMODULE m, uint64_t* b, uint64_t* e) {
	if (m == nullptr) return;
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(m);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
	const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(reinterpret_cast<uint64_t>(m) + static_cast<uint64_t>(dos->e_lfanew));
	if (nt->Signature != IMAGE_NT_SIGNATURE) return;
	*b = reinterpret_cast<uint64_t>(m);
	*e = *b + nt->OptionalHeader.SizeOfImage;
}

uint32_t WhereOf(uint64_t a) {
	if (a >= EbootBegin && a < EbootEnd) return 0;
	if (a >= g_ranges.exe_begin && a < g_ranges.exe_end) return 1;
	if (a >= g_ranges.ntdll_begin && a < g_ranges.ntdll_end) return 2;
	return 3;
}

void Record(uint32_t group, const uint64_t* words, uint64_t us) {
	if (us == 0 || group >= MaxGroups) return;
	Group& g = g_groups[group];
	if (g.t == nullptr) {
		g.t = new (std::nothrow) Tables {};
		if (g.t == nullptr) return;
	}
	Tables* t = g.t;
	t->total_us += us;
	++t->samples;
	t->where_us[WhereOf(words[0])] += us;
	Add(t->self, words[0], us, t);
	for (size_t k = 0; k < Frames; ++k) {
		const uint64_t w = words[k];
		if (w == 0) break;
		bool seen = false;
		for (size_t j = 0; j < k; ++j) seen = seen || words[j] == w;
		if (!seen) Add(t->incl, w, us, t);
	}
	AddStack(t, words, us);
}

// Direccion -> texto: el eboot como "eboot+0x..." (Ghidra), lo demas como KYTY_PERFIL (exe+RVA, dll+RVA(export)).
std::string NameOf(uint64_t a) {
	if (a >= EbootBegin && a < EbootEnd) {
		char buf[40];
		std::snprintf(buf, sizeof(buf), "eboot+0x%llx", static_cast<unsigned long long>(a - EbootBegin));
		return buf;
	}
	return Perfil::Name(a);
}

// Inicio de la funcion del emulador (exe) de una direccion por .pdata; 0 si no es del exe.
uint64_t ExeFunction(uint64_t a) {
	if (a < g_ranges.exe_begin || a >= g_ranges.exe_end) return 0;
	DWORD64     image = 0;
	const auto* fe    = RtlLookupFunctionEntry(a, &image, nullptr);
	return fe != nullptr ? image + fe->BeginAddress : a;
}

void WriteGroup(uint32_t gi, bool at_exit, double seconds) {
	Group& g = g_groups[gi];
	if (g.t == nullptr) return;
	std::vector<Slot>      self, incl;
	std::vector<StackSlot> stacks;
	uint64_t               total = 0, samples = 0, dropped = 0, where[4] {};
	AcquireSRWLockExclusive(&g_table_lock);
	for (const auto& s: g.t->self)
		if (s.key != 0) self.push_back(s);
	for (const auto& s: g.t->incl)
		if (s.key != 0) incl.push_back(s);
	for (const auto& s: g.t->stacks)
		if (s.hash != 0) stacks.push_back(s);
	total   = g.t->total_us;
	samples = g.t->samples;
	dropped = g.t->dropped;
	for (int i = 0; i < 4; ++i) where[i] = g.t->where_us[i];
	const uint64_t cpu_ns = g.cpu_ns_total;
	const uint32_t nthreads = g.threads;
	ReleaseSRWLockExclusive(&g_table_lock);
	if (total == 0) return;
	auto by = [](const auto& a, const auto& b) { return a.us > b.us; };
	std::sort(self.begin(), self.end(), by);
	std::sort(incl.begin(), incl.end(), by);
	std::sort(stacks.begin(), stacks.end(), by);

	std::string safe = g.name;
	for (char& c: safe)
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) c = '_';
	const std::string path = g_prefix + "-" + safe + ".txt";
	FILE*             f    = std::fopen(path.c_str(), "w");
	if (f == nullptr) return;
	const double tot = static_cast<double>(total);
	const bool   wall = gi == GroupWallBefore || gi == GroupWallAfter;
	std::fprintf(f, "# perfil KYTY_PERFIL_JUEGO: grupo \"%s\" (%u hilos), %s, cada %llu us%s; unidades: us de %s (no cuentas)\n",
	             g.name, nthreads, wall ? "hilo del fotograma por RELOJ" : "hilos del juego por CPU",
	             static_cast<unsigned long long>(g_period_us), at_exit ? " (final)" : "", wall ? "reloj" : "CPU");
	// (perfil-simbolos.py lee "samples N" como total: aqui son us.)
	std::fprintf(f, "samples %llu failed 0 dropped %llu exe_base 0x%llx muestras %llu segundos %.1f cpu_ms_s %.1f\n",
	             static_cast<unsigned long long>(total), static_cast<unsigned long long>(dropped),
	             static_cast<unsigned long long>(g_ranges.exe_begin), static_cast<unsigned long long>(samples), seconds,
	             seconds > 0 ? static_cast<double>(cpu_ns) / 1e6 / seconds : 0.0);
	std::fprintf(f, "\n[modules]\n");
	static const char* const where_name[4] = {"eboot", "exe", "ntdll.dll", "otros"};
	for (int i = 0; i < 4; ++i)
		std::fprintf(f, "%8llu %6.2f%% %s\n", static_cast<unsigned long long>(where[i]), 100.0 * static_cast<double>(where[i]) / tot,
		             where_name[i]);
	std::fprintf(f, "\n[self top 60]\n");
	for (size_t i = 0; i < self.size() && i < 60; ++i)
		std::fprintf(f, "%8llu %6.2f%% %s\n", static_cast<unsigned long long>(self[i].us), 100.0 * static_cast<double>(self[i].us) / tot,
		             NameOf(self[i].key).c_str());
	std::fprintf(f, "\n[inclusive top 40] (por direccion de retorno; perfil-simbolos.py agrupa por funcion)\n");
	for (size_t i = 0; i < incl.size() && i < 40; ++i)
		std::fprintf(f, "%8llu %6.2f%% %s\n", static_cast<unsigned long long>(incl[i].us), 100.0 * static_cast<double>(incl[i].us) / tot,
		             NameOf(incl[i].key).c_str());
	std::fprintf(f, "\n[stacks top 200] (hoja primero)\n");
	for (size_t i = 0; i < stacks.size() && i < 200; ++i) {
		std::fprintf(f, "%8llu %6.2f%%", static_cast<unsigned long long>(stacks[i].us), 100.0 * static_cast<double>(stacks[i].us) / tot);
		for (uint64_t w: stacks[i].words)
			if (w != 0) std::fprintf(f, " %s", NameOf(w).c_str());
		std::fprintf(f, "\n");
	}
	std::fprintf(f, "\n[raw self]\n");
	for (const auto& s: self) std::fprintf(f, "%llu %s\n", static_cast<unsigned long long>(s.us), NameOf(s.key).c_str());
	std::fprintf(f, "\n[raw inclusive]\n");
	for (const auto& s: incl) std::fprintf(f, "%llu %s\n", static_cast<unsigned long long>(s.us), NameOf(s.key).c_str());
	std::fclose(f);

	// La linea del log: CPU (o reloj), donde cae la hoja, las 3 funciones del emulador con mas tiempo inclusivo (una vez
	// por pila) y la direccion del juego mas caliente (hoja).
	std::vector<Slot> fn;
	for (const auto& st: stacks) {
		uint64_t seen[Frames] {};
		size_t   ns = 0;
		for (uint64_t w: st.words) {
			const uint64_t start = ExeFunction(w);
			if (start == 0) continue;
			bool dup = false;
			for (size_t j = 0; j < ns; ++j) dup = dup || seen[j] == start;
			if (dup) continue;
			seen[ns++] = start;
			auto it = std::find_if(fn.begin(), fn.end(), [&](const Slot& o) { return o.key == start; });
			if (it == fn.end()) fn.push_back({start, st.us});
			else it->us += st.us;
		}
	}
	std::sort(fn.begin(), fn.end(), by);
	uint64_t hot_guest = 0, hot_us = 0;
	for (const auto& s: self)
		if (s.key >= EbootBegin && s.key < EbootEnd) {
			hot_guest = s.key, hot_us = s.us;
			break;
		}
	const double per_s = seconds > 0 ? 1.0 / seconds : 0.0;
	std::printf("[perfil-juego] %s (%u hilos): %s %.0f ms/s; hoja: juego %.0f%% emulador %.0f%% nucleo %.0f%% otros %.0f%%; emulador "
	            "(inclusivo, de las 200 pilas mayores):",
	            g.name, nthreads, wall ? "reloj muestreado" : "CPU", wall ? tot / 1000.0 * per_s : static_cast<double>(cpu_ns) / 1e6 * per_s,
	            100.0 * static_cast<double>(where[0]) / tot, 100.0 * static_cast<double>(where[1]) / tot,
	            100.0 * static_cast<double>(where[2]) / tot, 100.0 * static_cast<double>(where[3]) / tot);
	for (size_t i = 0; i < fn.size() && i < 3; ++i)
		std::printf(" %s %.1f%%", NameOf(fn[i].key).c_str(), 100.0 * static_cast<double>(fn[i].us) / tot);
	if (hot_guest != 0)
		std::printf("; juego mas caliente %s %.1f%%", NameOf(hot_guest).c_str(), 100.0 * static_cast<double>(hot_us) / tot);
	std::printf(" -> %s%s\n", path.c_str(), at_exit ? " (final)" : "");
}

std::atomic<int64_t>                  g_measured_ns {0}; // tiempo que conto (ventanas medidas)

void WriteAll(bool at_exit) {
	if (!g_started.load(std::memory_order_relaxed)) return;
	AcquireSRWLockExclusive(&Perfil::g_write_lock); // (la cache de modulos de Perfil::Name; un escritor a la vez)
	const double seconds = static_cast<double>(g_measured_ns.load(std::memory_order_relaxed)) / 1e9;
	for (uint32_t g = 0; g < MaxGroups; ++g) WriteGroup(g, at_exit, seconds);
	std::fflush(stdout);
	ReleaseSRWLockExclusive(&Perfil::g_write_lock);
}

void AtExit() {
	WriteAll(true);
}

void Run() {
	LocalPlatform::SetThreadName("Kyty.PerfilJuego");
	LocalPlatform::PrepareSampling();
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
	ModuleRange(GetModuleHandleA(nullptr), &g_ranges.exe_begin, &g_ranges.exe_end);
	ModuleRange(GetModuleHandleA("ntdll.dll"), &g_ranges.ntdll_begin, &g_ranges.ntdll_end);
	HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	if (timer == nullptr) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
	// TSC por ns (QueryThreadCycleTime cuenta ciclos del TSC).
	double tpn = 0;
	{
		const auto     c0 = std::chrono::steady_clock::now();
		const uint64_t r0 = __rdtsc();
		Sleep(50);
		const uint64_t r1 = __rdtsc();
		const double   ns = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - c0).count());
		tpn               = ns > 0 ? static_cast<double>(r1 - r0) / ns : 0;
	}
	std::printf("[perfil-juego] ON: hilos del juego cada %llu us, hasta %u muestras de CPU por vuelta + el hilo del fotograma por "
	            "reloj cada 2 vueltas%s -> %s-<grupo>.txt (cada 30 s y al salir); TSC %.3f/ns\n",
	            static_cast<unsigned long long>(g_period_us), g_per_tick,
	            Cadena::g_on.load(std::memory_order_relaxed) ? " (antes / despues del primer envio: KYTY_CADENA=1)" : "",
	            g_prefix.c_str(), tpn);
	std::fflush(stdout);
	static const bool solo_ventanas = std::getenv("KYTY_CONVAR_AB") != nullptr;
	uint64_t          tick = 0, rotate = 0;
	auto              last = std::chrono::steady_clock::now();
	ULONGLONG         next_write = GetTickCount64() + 30000;
	struct Running {
		uint32_t index;
		uint64_t ns;
	};
	std::vector<Running> running;
	running.reserve(MaxThreads);
	uint64_t words[Frames];
	for (;;) {
		if (timer != nullptr) {
			LARGE_INTEGER due {};
			due.QuadPart = -static_cast<LONGLONG>(g_period_us * 10);
			if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(timer, 100);
			else Sleep(1);
		} else {
			Sleep(1);
		}
		const auto    now = std::chrono::steady_clock::now();
		const int64_t dt  = std::chrono::duration_cast<std::chrono::nanoseconds>(now - last).count();
		last              = now;
		++tick;
		bool counts = true;
		if (solo_ventanas) {
			const int side = MedirFases::g_bda_side.load(std::memory_order_relaxed);
			counts         = side >= 3 && side < MedirFases::Asiento;
		}
		// CPU de cada hilo en la vuelta (siempre se lee, para que la siguiente vuelta mida solo su intervalo).
		running.clear();
		const uint32_t n = std::min(g_thread_count.load(std::memory_order_acquire), MaxThreads);
		for (uint32_t i = 0; i < n; ++i) {
			Thread& th = g_threads[i];
			if (!th.ready.load(std::memory_order_acquire) || th.handle == 0) continue;
			if (!th.alive.load(std::memory_order_relaxed)) {
				LocalPlatform::CloseThreadForSampling(th.handle);
				th.handle = 0;
				continue;
			}
			ULONG64 c = 0;
			if (QueryThreadCycleTime(reinterpret_cast<HANDLE>(th.handle), &c) == 0) continue;
			const uint64_t d = th.have_cycles && c >= th.last_cycles ? c - th.last_cycles : 0;
			th.last_cycles   = c;
			th.have_cycles   = true;
			if (!counts || tpn <= 0 || d == 0) continue;
			const auto ns = static_cast<uint64_t>(std::min(static_cast<double>(d) / tpn, static_cast<double>(dt)));
			AcquireSRWLockExclusive(&g_table_lock);
			g_groups[th.frame.load(std::memory_order_relaxed) ? GroupFrameCpu : th.group].cpu_ns_total += ns;
			ReleaseSRWLockExclusive(&g_table_lock);
			if (ns * 10 >= static_cast<uint64_t>(dt)) running.push_back({i, ns}); // (corrio >= 10 % de la vuelta)
		}
		if (counts) g_measured_ns.fetch_add(dt, std::memory_order_relaxed);
		// Muestras de CPU: hasta g_per_tick de los que corrieron, en turno rotatorio; peso = su CPU x corriendo/muestreados.
		if (counts && !running.empty()) {
			const size_t k     = std::min<size_t>(g_per_tick, running.size());
			const double scale = static_cast<double>(running.size()) / static_cast<double>(k);
			for (size_t j = 0; j < k; ++j) {
				const Running& r  = running[(rotate + j) % running.size()];
				Thread&        th = g_threads[r.index];
				std::memset(words, 0, sizeof(words));
				if (!LocalPlatform::SampleThread(th.handle, 0, 0, words, Frames) || words[0] == 0) continue; // (suspendido dentro)
				AcquireSRWLockExclusive(&g_table_lock);
				Record(th.frame.load(std::memory_order_relaxed) ? GroupFrameCpu : th.group, words, static_cast<uint64_t>(static_cast<double>(r.ns) / 1000.0 * scale));
				ReleaseSRWLockExclusive(&g_table_lock);
			}
			rotate += k;
		}
		// El hilo del fotograma por reloj (corra o espere), cada 2 vueltas.
		if (counts && (tick & 1u) == 0) {
			const uint32_t ftid = g_frame_tid.load(std::memory_order_relaxed);
			for (uint32_t i = 0; i < n && ftid != 0; ++i) {
				Thread& th = g_threads[i];
				if (!th.ready.load(std::memory_order_acquire) || th.tid != ftid || th.handle == 0) continue;
				const bool before = Cadena::g_on.load(std::memory_order_relaxed) && Cadena::g_sub_first.load(std::memory_order_relaxed) == 0;
				std::memset(words, 0, sizeof(words));
				if (LocalPlatform::SampleThread(th.handle, 0, 0, words, Frames) && words[0] != 0) {
					AcquireSRWLockExclusive(&g_table_lock);
					Record(before || !Cadena::g_on.load(std::memory_order_relaxed) ? GroupWallBefore : GroupWallAfter, words,
					       static_cast<uint64_t>(2 * dt / 1000));
					ReleaseSRWLockExclusive(&g_table_lock);
				}
				break;
			}
		}
		if (GetTickCount64() >= next_write) {
			next_write = GetTickCount64() + 30000;
			WriteAll(false);
		}
	}
}

void StartOnce() {
	if (g_started.exchange(true)) return;
	(void)Cadena::Init(); // (KYTY_CADENA leido ya: los grupos del reloj se nombran con el)
	if (const char* v = std::getenv("KYTY_PERFIL_JUEGO_US"); v != nullptr) {
		const long us = std::strtol(v, nullptr, 10);
		if (us >= 200 && us <= 20000) g_period_us = static_cast<uint64_t>(us);
	}
	if (const char* v = std::getenv("KYTY_PERFIL_JUEGO_K"); v != nullptr) {
		const long k = std::strtol(v, nullptr, 10);
		if (k >= 1 && k <= 16) g_per_tick = static_cast<uint32_t>(k);
	}
	std::snprintf(g_groups[GroupWallBefore].name, sizeof(g_groups[0].name), "%s",
	              Cadena::g_on.load(std::memory_order_relaxed) ? "fotograma-reloj-antes-del-envio" : "fotograma-reloj");
	std::snprintf(g_groups[GroupWallAfter].name, sizeof(g_groups[0].name), "fotograma-reloj-despues-del-envio");
	std::snprintf(g_groups[GroupFrameCpu].name, sizeof(g_groups[0].name), "fotograma-cpu");
	std::snprintf(g_groups[GroupOthers].name, sizeof(g_groups[0].name), "otros");
	if (const char* log = std::getenv("KYTY_RUN_LOG"); log != nullptr && *log != '\0') {
		const std::string run   = log;
		const auto        slash = run.find_last_of("/\\");
		std::string       stamp = slash == std::string::npos ? run : run.substr(slash + 1);
		if (const auto dot = stamp.find(".out.log"); dot != std::string::npos) stamp.resize(dot);
		g_prefix = (slash == std::string::npos ? std::string() : run.substr(0, slash + 1)) + "perfil-juego-" + stamp;
	} else {
		const std::time_t t = std::time(nullptr);
		std::tm           tm {};
		(void)localtime_s(&tm, &t);
		char stamp[32];
		std::snprintf(stamp, sizeof(stamp), "%04d%02d%02d-%02d%02d%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour,
		              tm.tm_min, tm.tm_sec);
		g_prefix = std::string("logs/perfil-juego-") + stamp;
	}
	std::atexit(AtExit);
	try {
		std::thread(Run).detach();
	} catch (...) {
	}
}

void Add(const char* name, bool frame) {
	const uint32_t tid = LocalPlatform::ThreadId();
	const uint32_t n   = std::min(g_thread_count.load(std::memory_order_acquire), MaxThreads);
	for (uint32_t i = 0; i < n; ++i) {
		Thread& th = g_threads[i];
		if (th.ready.load(std::memory_order_acquire) && th.tid == tid && th.alive.load(std::memory_order_relaxed)) {
			if (frame) {
				th.frame.store(true, std::memory_order_relaxed);
				g_frame_tid.store(tid, std::memory_order_relaxed);
			}
			return;
		}
	}
	const uint32_t i = g_thread_count.fetch_add(1, std::memory_order_acq_rel);
	if (i >= MaxThreads) return;
	Thread& th = g_threads[i];
	th.tid     = tid;
	th.handle  = LocalPlatform::OpenThreadForSampling(tid);
	std::snprintf(th.name, sizeof(th.name), "%s", name != nullptr ? name : "");
	th.group = GroupOf(name);
	th.frame.store(frame, std::memory_order_relaxed);
	{
		AcquireSRWLockExclusive(&g_table_lock);
		++g_groups[frame ? GroupFrameCpu : th.group].threads;
		ReleaseSRWLockExclusive(&g_table_lock);
	}
	th.alive.store(true, std::memory_order_relaxed);
	th.ready.store(true, std::memory_order_release);
	if (frame) g_frame_tid.store(tid, std::memory_order_relaxed);
	StartOnce();
}

} // namespace

void RegisterSlow(const char* name) noexcept {
	try {
		Add(name, false);
	} catch (...) {
	}
}

void UnregisterSlow() noexcept {
	const uint32_t tid = LocalPlatform::ThreadId();
	const uint32_t n   = std::min(g_thread_count.load(std::memory_order_acquire), MaxThreads);
	for (uint32_t i = 0; i < n; ++i) {
		Thread& th = g_threads[i];
		if (th.ready.load(std::memory_order_acquire) && th.tid == tid) th.alive.store(false, std::memory_order_relaxed);
	}
}

void FrameThreadSlow() noexcept {
	try {
		Add("fotograma", true);
	} catch (...) {
	}
}

#else

void RegisterSlow(const char* /*name*/) noexcept {}
void UnregisterSlow() noexcept {}
void FrameThreadSlow() noexcept {}

#endif

} // namespace PerfilJuego
