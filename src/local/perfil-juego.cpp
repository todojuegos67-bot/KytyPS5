// (perfil-juego) KYTY_PERFIL_JUEGO=1: muestreador de los hilos del juego (local/perfil-juego.h).

#include "local/perfil-juego.h"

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
constexpr uint32_t MaxGroups  = 11;
// Grupos fijos: 0 el hilo del fotograma por reloj antes de su primer envio, 1 despues, 2 el hilo del fotograma por CPU,
// 3 la CPU de hilos que al muestrear ya dormian (perfil-juego2); desde 4 por nombre; el ultimo "otros".
constexpr uint32_t GroupWallBefore = 0, GroupWallAfter = 1, GroupFrameCpu = 2, GroupAsleep = 3, GroupFirstNamed = 4,
                   GroupOthers = MaxGroups - 1;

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
	uint64_t asleep_ns = 0; // (perfil-juego2) de su CPU muestreada, la que se aparto a "cpu-acabo-durmiendo"
	uint64_t sampled_ns = 0; // (perfil-juego2) su CPU muestreada (dormida o no)
};
struct Thread {
	std::atomic<bool> ready {false};
	std::atomic<bool> alive {false};
	uint32_t          tid    = 0;
	uint64_t          handle = 0;
	uint32_t          group  = GroupOthers;
	bool              ever_frame = false; // (perfil-juego2) fue alguna vez el hilo del fotograma (para contar hilos)
	uint64_t          last_cycles = 0;
	bool              have_cycles = false;
	char              name[40] {};
};

Thread                g_threads[MaxThreads];
std::atomic<uint32_t> g_thread_count {0};
std::atomic<uint32_t> g_frame_tid {0};
// (perfil-juego2) Epoca del flip (render) y el primer envio grafico de cada epoca: (epoca << 32) | hilo.
std::atomic<uint32_t> g_flip_seq {1};
std::atomic<uint64_t> g_first {0};
uint64_t              g_before_kept = 0, g_before_dropped = 0, g_before_nosubmit = 0, g_frame_changes = 0;
uint32_t              g_frame_threads = 0;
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

// (perfil-juego2) Los stubs de espera del nucleo: si la hoja de la pila cae dentro (los 0x20 bytes del stub), el hilo
// esta dormido (o entrando / saliendo de dormir) al muestrear.
constexpr int WaitStubs = 16;
uint64_t      g_wait_stub[WaitStubs] {};
int           g_wait_stubs = 0;
void ResolveWaitStubs() {
	static const char* const ntdll[] = {"NtWaitForSingleObject", "NtWaitForMultipleObjects", "NtWaitForMultipleObjects32",
	                                    "NtWaitForAlertByThreadId", "NtDelayExecution", "NtRemoveIoCompletion",
	                                    "NtRemoveIoCompletionEx", "NtSignalAndWaitForSingleObject", "NtWaitForKeyedEvent",
	                                    "NtWaitForWorkViaWorkerFactory", "NtYieldExecution"};
	static const char* const win32u[] = {"NtUserMsgWaitForMultipleObjectsEx", "NtGdiDdDDIWaitForSynchronizationObjectFromCpu",
	                                     "NtUserWaitMessage"};
	if (HMODULE m = GetModuleHandleA("ntdll.dll"); m != nullptr)
		for (const char* n: ntdll)
			if (auto* a = GetProcAddress(m, n); a != nullptr && g_wait_stubs < WaitStubs) g_wait_stub[g_wait_stubs++] = reinterpret_cast<uint64_t>(a);
	HMODULE w = GetModuleHandleA("win32u.dll");
	if (w != nullptr)
		for (const char* n: win32u)
			if (auto* a = GetProcAddress(w, n); a != nullptr && g_wait_stubs < WaitStubs) g_wait_stub[g_wait_stubs++] = reinterpret_cast<uint64_t>(a);
}
bool Asleep(uint64_t leaf) {
	for (int i = 0; i < g_wait_stubs; ++i)
		if (leaf >= g_wait_stub[i] && leaf < g_wait_stub[i] + 0x20) return true;
	return false;
}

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
	const uint32_t nthreads = gi == GroupFrameCpu ? g_frame_threads : g.threads;
	const uint64_t asleep_ns = g.asleep_ns, sampled_ns = g.sampled_ns;
	const uint64_t bk = g_before_kept, bd = g_before_dropped, bn = g_before_nosubmit, fchg = g_frame_changes;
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
	// (perfil-juego2) Lo que se aparto por dormido y el acierto del hilo adivinado antes del envio.
	char extra[200] {};
	if (gi == GroupWallBefore)
		std::snprintf(extra, sizeof(extra), "; acierto del hilo antes del envio %.0f%% (%llu buenas, %llu de otro hilo, %llu sin envio)",
		              bk + bd > 0 ? 100.0 * static_cast<double>(bk) / static_cast<double>(bk + bd) : 0.0,
		              static_cast<unsigned long long>(bk), static_cast<unsigned long long>(bd), static_cast<unsigned long long>(bn));
	else if (gi == GroupAsleep)
		std::snprintf(extra, sizeof(extra), "; CPU de hilos que al muestrear ya dormian: la pila es la de la espera, no la del trabajo");
	else if (!wall)
		std::snprintf(extra, sizeof(extra), "; %.0f%% de su CPU muestreada era de hilos ya dormidos (a cpu-acabo-durmiendo)",
		              sampled_ns > 0 ? 100.0 * static_cast<double>(asleep_ns) / static_cast<double>(sampled_ns) : 0.0);
	if (gi == GroupFrameCpu) {
		const size_t len = std::strlen(extra);
		std::snprintf(extra + len, sizeof(extra) - len, "; el hilo del fotograma cambio %llu veces",
		              static_cast<unsigned long long>(fchg));
	}
	std::fprintf(f, "# perfil KYTY_PERFIL_JUEGO: grupo \"%s\" (%u hilos), %s, cada %llu us%s; unidades: us de %s (no cuentas)%s\n",
	             g.name, nthreads, wall ? "hilo del fotograma por RELOJ" : "hilos del juego por CPU",
	             static_cast<unsigned long long>(g_period_us), at_exit ? " (final)" : "", wall ? "reloj" : "CPU", extra);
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
	            g.name, nthreads, wall ? "reloj muestreado" : gi == GroupAsleep ? "CPU muestreada" : "CPU",
	            wall || gi == GroupAsleep ? tot / 1000.0 * per_s : static_cast<double>(cpu_ns) / 1e6 * per_s,
	            100.0 * static_cast<double>(where[0]) / tot, 100.0 * static_cast<double>(where[1]) / tot,
	            100.0 * static_cast<double>(where[2]) / tot, 100.0 * static_cast<double>(where[3]) / tot);
	for (size_t i = 0; i < fn.size() && i < 3; ++i)
		std::printf(" %s %.1f%%", NameOf(fn[i].key).c_str(), 100.0 * static_cast<double>(fn[i].us) / tot);
	if (hot_guest != 0)
		std::printf("; juego mas caliente %s %.1f%%", NameOf(hot_guest).c_str(), 100.0 * static_cast<double>(hot_us) / tot);
	std::printf("%s -> %s%s\n", extra, path.c_str(), at_exit ? " (final)" : "");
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
	ResolveWaitStubs(); // (perfil-juego2)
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
	std::printf("[perfil-juego] ON: hilos del juego cada %llu us, hasta %u muestras de CPU por vuelta + el hilo del fotograma (el "
	            "del primer envio grafico de cada fotograma) por reloj cada 2 vueltas, antes / despues de ese envio; CPU de hilos ya "
	            "dormidos aparte (%d esperas del nucleo) -> %s-<grupo>.txt (cada 5 s y al salir); TSC %.3f/ns\n",
	            static_cast<unsigned long long>(g_period_us), g_per_tick, g_wait_stubs, g_prefix.c_str(), tpn);
	std::fflush(stdout);
	constexpr bool solo_ventanas = false; // (fork: sin KYTY_CONVAR_AB/MedirFases)
	uint64_t          tick = 0, rotate = 0;
	auto              last = std::chrono::steady_clock::now();
	ULONGLONG         next_write = GetTickCount64() + 5000;
	struct Running {
		uint32_t index;
		uint64_t ns;
	};
	std::vector<Running> running;
	running.reserve(MaxThreads);
	uint64_t words[Frames];
	// (perfil-juego2) Muestras del reloj antes del envio, pendientes de saber que hilo envia en su fotograma.
	struct Pending {
		uint32_t seq, tid;
		uint64_t us;
		uint64_t words[Frames];
	};
	std::vector<Pending> pending;
	pending.reserve(64);
	uint32_t last_frame_tid = 0;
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
			counts = true;
		}
		// (perfil-juego2) El hilo del fotograma en esta vuelta: el del primer envio grafico del fotograma en curso (o del
		// anterior, hasta que el de este envie).
		const uint32_t frame_tid = g_frame_tid.load(std::memory_order_relaxed);
		if (frame_tid != 0 && frame_tid != last_frame_tid) {
			AcquireSRWLockExclusive(&g_table_lock);
			if (last_frame_tid != 0) ++g_frame_changes;
			ReleaseSRWLockExclusive(&g_table_lock);
			last_frame_tid = frame_tid;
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
			g_groups[th.tid == frame_tid ? GroupFrameCpu : th.group].cpu_ns_total += ns;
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
				// (perfil-juego2) Dormido al muestrear: su CPU de la vuelta fue antes y en otro sitio -> "cpu-acabo-durmiendo".
				const uint32_t gi     = th.tid == frame_tid ? GroupFrameCpu : th.group;
				const bool     asleep = Asleep(words[0]);
				const auto     us     = static_cast<uint64_t>(static_cast<double>(r.ns) / 1000.0 * scale);
				AcquireSRWLockExclusive(&g_table_lock);
				g_groups[gi].sampled_ns += us * 1000;
				if (asleep) g_groups[gi].asleep_ns += us * 1000;
				Record(asleep ? GroupAsleep : gi, words, us);
				ReleaseSRWLockExclusive(&g_table_lock);
			}
			rotate += k;
		}
		// (perfil-juego2) Las muestras pendientes de antes del envio: cuentan si el primer envio de su fotograma lo hizo el
		// hilo muestreado; si el fotograma acabo sin envio (o ya no se sabe), se tiran.
		if (!pending.empty()) {
			const uint64_t first = g_first.load(std::memory_order_acquire);
			const auto     fseq  = static_cast<uint32_t>(first >> 32u);
			const auto     ftid  = static_cast<uint32_t>(first);
			const uint32_t cur   = g_flip_seq.load(std::memory_order_relaxed);
			size_t         keep  = 0;
			AcquireSRWLockExclusive(&g_table_lock);
			for (auto& p: pending) {
				if (fseq == p.seq) {
					if (ftid == p.tid) {
						Record(GroupWallBefore, p.words, p.us);
						++g_before_kept;
					} else {
						++g_before_dropped;
					}
				} else if (p.seq != cur) {
					++g_before_nosubmit;
				} else {
					pending[keep++] = p;
				}
			}
			ReleaseSRWLockExclusive(&g_table_lock);
			pending.resize(keep);
		}
		// El hilo del fotograma por reloj (corra o espere), cada 2 vueltas: despues de su primer envio, el que envio; antes,
		// el del fotograma anterior (pendiente hasta saber si es el que envia).
		if (counts && (tick & 1u) == 0 && frame_tid != 0) {
			const uint32_t seq    = g_flip_seq.load(std::memory_order_acquire);
			const bool     before = static_cast<uint32_t>(g_first.load(std::memory_order_acquire) >> 32u) != seq;
			for (uint32_t i = 0; i < n; ++i) {
				Thread& th = g_threads[i];
				if (!th.ready.load(std::memory_order_acquire) || th.tid != frame_tid || th.handle == 0) continue;
				std::memset(words, 0, sizeof(words));
				if (LocalPlatform::SampleThread(th.handle, 0, 0, words, Frames) && words[0] != 0) {
					const auto us = static_cast<uint64_t>(2 * dt / 1000);
					if (!before) {
						AcquireSRWLockExclusive(&g_table_lock);
						Record(GroupWallAfter, words, us);
						ReleaseSRWLockExclusive(&g_table_lock);
					} else if (pending.size() < 64) {
						Pending p {seq, frame_tid, us, {}};
						std::memcpy(p.words, words, sizeof(words));
						pending.push_back(p);
					}
				}
				break;
			}
		}
		if (GetTickCount64() >= next_write) {
			next_write = GetTickCount64() + 5000;
			WriteAll(false);
		}
	}
}

void StartOnce() {
	if (g_started.exchange(true)) return;
	if (const char* v = std::getenv("KYTY_PERFIL_JUEGO_US"); v != nullptr) {
		const long us = std::strtol(v, nullptr, 10);
		if (us >= 200 && us <= 20000) g_period_us = static_cast<uint64_t>(us);
	}
	if (const char* v = std::getenv("KYTY_PERFIL_JUEGO_K"); v != nullptr) {
		const long k = std::strtol(v, nullptr, 10);
		if (k >= 1 && k <= 16) g_per_tick = static_cast<uint32_t>(k);
	}
	std::snprintf(g_groups[GroupWallBefore].name, sizeof(g_groups[0].name), "fotograma-reloj-antes-del-envio");
	std::snprintf(g_groups[GroupWallAfter].name, sizeof(g_groups[0].name), "fotograma-reloj-despues-del-envio");
	std::snprintf(g_groups[GroupFrameCpu].name, sizeof(g_groups[0].name), "fotograma-cpu");
	std::snprintf(g_groups[GroupAsleep].name, sizeof(g_groups[0].name), "cpu-acabo-durmiendo");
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

// Registra el hilo que llama (una vez); devuelve su indice o MaxThreads.
uint32_t Add(const char* name) {
	const uint32_t tid = LocalPlatform::ThreadId();
	const uint32_t n   = std::min(g_thread_count.load(std::memory_order_acquire), MaxThreads);
	for (uint32_t i = 0; i < n; ++i) {
		Thread& th = g_threads[i];
		if (th.ready.load(std::memory_order_acquire) && th.tid == tid && th.alive.load(std::memory_order_relaxed)) return i;
	}
	const uint32_t i = g_thread_count.fetch_add(1, std::memory_order_acq_rel);
	if (i >= MaxThreads) return MaxThreads;
	Thread& th = g_threads[i];
	th.tid     = tid;
	th.handle  = LocalPlatform::OpenThreadForSampling(tid);
	std::snprintf(th.name, sizeof(th.name), "%s", name != nullptr ? name : "");
	th.group = GroupOf(name);
	{
		AcquireSRWLockExclusive(&g_table_lock);
		++g_groups[th.group].threads;
		ReleaseSRWLockExclusive(&g_table_lock);
	}
	th.alive.store(true, std::memory_order_relaxed);
	th.ready.store(true, std::memory_order_release);
	StartOnce();
	return i;
}

} // namespace

void RegisterSlow(const char* name) noexcept {
	try {
		(void)Add(name);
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
		(void)Add("fotograma");
	} catch (...) {
	}
}

// (perfil-juego2) Envio grafico (hilo del juego): el primero de cada epoca de flip marca el hilo del fotograma.
void OnSubmitSlow() noexcept {
	const uint32_t seq   = g_flip_seq.load(std::memory_order_acquire);
	uint64_t       first = g_first.load(std::memory_order_relaxed);
	if (static_cast<uint32_t>(first >> 32u) == seq) return; // (no es el primero)
	const uint32_t tid = LocalPlatform::ThreadId();
	if (!g_first.compare_exchange_strong(first, static_cast<uint64_t>(seq) << 32u | tid, std::memory_order_acq_rel)) return;
	g_frame_tid.store(tid, std::memory_order_relaxed);
	thread_local bool seen = false; // (una vez por hilo: registrarlo si no lo estaba y contarlo)
	if (seen) return;
	seen = true;
	try {
		const uint32_t i = Add("fotograma");
		if (i < MaxThreads && !g_threads[i].ever_frame) {
			AcquireSRWLockExclusive(&g_table_lock);
			g_threads[i].ever_frame = true;
			++g_frame_threads;
			ReleaseSRWLockExclusive(&g_table_lock);
		}
	} catch (...) {
	}
}

void OnFlipSlow() noexcept {
	g_flip_seq.fetch_add(1, std::memory_order_acq_rel);
}

#else

void RegisterSlow(const char* /*name*/) noexcept {}
void UnregisterSlow() noexcept {}
void FrameThreadSlow() noexcept {}
void OnSubmitSlow() noexcept {}
void OnFlipSlow() noexcept {}

#endif

} // namespace PerfilJuego

void PerfilRender::StartSlow() noexcept {
	Perfil::Start();
}
void PerfilRender::NoteTironSlow(uint64_t begin_tsc, uint64_t end_tsc, double ms) noexcept {
#if defined(_WIN32)
	Perfil::g_tiron_stacks.store(TironPilas(), std::memory_order_relaxed); // (bloques)
	Perfil::NoteTiron(begin_tsc, end_tsc, ms);
#else
	(void)begin_tsc, (void)end_tsc, (void)ms;
#endif
}
