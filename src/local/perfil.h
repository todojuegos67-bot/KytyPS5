#pragma once
// (perfil) KYTY_PERFIL=1 (off by default; off = one static bool read once at the GPU thread's start): a sampling
// profiler of the render (GPU, PM4 translation) thread for a whole run, so one run says where that thread's time goes.
//   - A thread (Kyty.Perfil) wakes every KYTY_PERFIL_US (default 1000) microseconds (high-resolution waitable timer)
//     and takes one sample with LocalPlatform::SampleThread: SuspendThread, GetThreadContext, unwind with the images'
//     .pdata (RtlLookupFunctionEntry-style tables of PrepareSampling, frame pointers past them), ResumeThread. Nothing
//     is allocated or printed while the thread is suspended: the frames go into a preallocated buffer.
//   - The samples add up in fixed, preallocated open-addressing tables: per leaf address (self), per frame address
//     counted once per sample (inclusive, by call site), per whole stack (16 frames).
//   - Every 5 s and at the process's exit: logs/perfil-<the run's log stamp>.txt (beside KYTY_RUN_LOG, as the black
//     box), addresses as module+RVA (exe+RVA: symbolize with the same build's .map, tools/perfil-simbolos.py), and one
//     [perfil] line in the log.
// Cost when on: one suspension a millisecond of the render thread (~10-40 us, ~1-3%), the tables ~6 MB.
#include "local-platform.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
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

namespace Perfil {

constexpr size_t Frames = 16;

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PERFIL");
		return v != nullptr && v[0] != '\0' && v[0] != '0';
	}();
	return on;
}

#if defined(_WIN32)
struct Slot {
	uint64_t key;
	uint64_t count;
};
struct StackSlot {
	uint64_t hash;
	uint64_t count;
	uint64_t words[Frames];
};

constexpr size_t AddrSlots  = 1u << 16u;
constexpr size_t StackSlots = 1u << 14u;

struct Tables {
	Slot      self[AddrSlots];
	Slot      incl[AddrSlots];
	StackSlot stacks[StackSlots];
	uint64_t  samples;
	uint64_t  failed;
	uint64_t  dropped;
};

inline Tables*     g_t = nullptr;
inline SRWLOCK     g_lock = SRWLOCK_INIT; // (only between the sampler and the writer; never while the target is suspended)
inline std::string g_path;
inline uint64_t    g_period_us = 1000;

// (tirones) The last samples with their TSC, for the SLOW Frames over TironMs: which stacks the render thread was in during
// that frame ([tiron-pila]), asked by LiveControl::Flip (NoteTiron) and written by this sampler's thread, not the render
// thread. A torn entry (read while written) can only misplace one sample.
constexpr size_t RingSize = 8192; // (8 s at 1 ms)
constexpr size_t RingWords = 6;
struct RingSample {
	std::atomic<uint64_t> tsc {0};
	std::atomic<uint64_t> words[RingWords] {};
};
inline RingSample*           g_ring = nullptr;
inline std::atomic<uint64_t> g_ring_next {0};
struct TironRequest {
	std::atomic<uint64_t> begin {0}, end {0};
	std::atomic<uint32_t> tenths {0}; // (the frame, 0.1 ms)
	std::atomic<bool>     pending {false};
};
inline TironRequest g_tiron;
inline std::atomic<size_t> g_tiron_stacks {4}; // (bloques: KYTY_TIRON_PILAS, puesto por PerfilRender::NoteTironSlow)
// (bloques) El umbral (60 ms antes) lo pone ahora PerfilRender::TironMs, KYTY_TIRON_MS (perfil-juego.h).

inline uint64_t Mix(uint64_t x) {
	x ^= x >> 33u;
	x *= 0xff51afd7ed558ccdull;
	x ^= x >> 33u;
	return x;
}

inline void Add(Slot* table, uint64_t key) {
	if (key == 0) return;
	size_t i = Mix(key) & (AddrSlots - 1);
	for (size_t n = 0; n < AddrSlots; ++n, i = (i + 1) & (AddrSlots - 1)) {
		if (table[i].key == key) {
			++table[i].count;
			return;
		}
		if (table[i].key == 0) {
			table[i].key   = key;
			table[i].count = 1;
			return;
		}
	}
	++g_t->dropped;
}

inline void AddStack(const uint64_t* w) {
	uint64_t h = 0x9e3779b97f4a7c15ull;
	for (size_t k = 0; k < Frames; ++k) h = Mix(h ^ w[k]) + k;
	if (h == 0) h = 1;
	size_t i = h & (StackSlots - 1);
	for (size_t n = 0; n < 64; ++n, i = (i + 1) & (StackSlots - 1)) {
		StackSlot& s = g_t->stacks[i];
		if (s.hash == h && std::memcmp(s.words, w, sizeof(s.words)) == 0) {
			++s.count;
			return;
		}
		if (s.hash == 0) {
			s.hash  = h;
			s.count = 1;
			std::memcpy(s.words, w, sizeof(s.words));
			return;
		}
	}
	++g_t->dropped;
}

// Address -> "module+0xRVA" (module list cached; refreshed on a miss).
struct Module {
	uint64_t    base;
	uint64_t    end;
	std::string name;
};
inline std::vector<Module>& Modules() {
	static std::vector<Module> m;
	return m;
}
inline const Module* FindModule(uint64_t a) {
	for (const auto& m: Modules())
		if (a >= m.base && a < m.end) return &m;
	uint64_t base = 0;
	char     path[MAX_PATH] {};
	if (!LocalPlatform::ModuleOf(reinterpret_cast<const void*>(a), &base, path, sizeof(path))) return nullptr;
	const char* slash = std::strrchr(path, '\\');
	std::string name  = slash != nullptr ? slash + 1 : path;
	uint64_t                 end = base + 1;
	// The image's size from its PE header (SizeOfImage).
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
	if (dos->e_magic == IMAGE_DOS_SIGNATURE) {
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + static_cast<uint64_t>(dos->e_lfanew));
		if (nt->Signature == IMAGE_NT_SIGNATURE) end = base + nt->OptionalHeader.SizeOfImage;
	}
	if (base == reinterpret_cast<uint64_t>(GetModuleHandleA(nullptr))) name = "exe";
	Modules().push_back({base, end, std::move(name)});
	return &Modules().back();
}
// (perfil) The nearest export at or below `a` in a DLL (ntdll, KERNELBASE...: "NtWaitForAlertByThreadId+0x14"), from its
// export table; empty if none (the exe: use its .map).
inline std::string ExportOf(const Module& m, uint64_t a) {
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(m.base);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return {};
	const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(m.base + static_cast<uint64_t>(dos->e_lfanew));
	if (nt->Signature != IMAGE_NT_SIGNATURE) return {};
	const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
	if (dir.VirtualAddress == 0 || dir.Size == 0) return {};
	const auto* ex    = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(m.base + dir.VirtualAddress);
	const auto* funcs = reinterpret_cast<const DWORD*>(m.base + ex->AddressOfFunctions);
	const auto* names = reinterpret_cast<const DWORD*>(m.base + ex->AddressOfNames);
	const auto* ords  = reinterpret_cast<const WORD*>(m.base + ex->AddressOfNameOrdinals);
	const uint64_t rva = a - m.base;
	uint64_t       best = 0;
	const char*    name = nullptr;
	for (DWORD i = 0; i < ex->NumberOfNames; ++i) {
		const uint64_t f = funcs[ords[i]];
		if (f <= rva && f > best && (f < dir.VirtualAddress || f >= dir.VirtualAddress + dir.Size)) {
			best = f;
			name = reinterpret_cast<const char*>(m.base + names[i]);
		}
	}
	if (name == nullptr || rva - best > 0x10000) return {};
	char buf[160];
	std::snprintf(buf, sizeof(buf), "(%s+0x%llx)", name, static_cast<unsigned long long>(rva - best));
	return buf;
}
inline std::string Name(uint64_t a) {
	char buf[96];
	if (const Module* m = FindModule(a)) {
		std::snprintf(buf, sizeof(buf), "%s+0x%llx", m->name.c_str(), static_cast<unsigned long long>(a - m->base));
		if (m->name != "exe") return buf + ExportOf(*m, a);
	} else {
		std::snprintf(buf, sizeof(buf), "?0x%llx", static_cast<unsigned long long>(a));
	}
	return buf;
}

inline SRWLOCK g_write_lock = SRWLOCK_INIT; // (the module cache and the file: one writer at a time)
inline void     WriteLocked(bool at_exit);
inline void     Write(bool at_exit) {
	if (g_t == nullptr) return;
	AcquireSRWLockExclusive(&g_write_lock);
	WriteLocked(at_exit);
	ReleaseSRWLockExclusive(&g_write_lock);
}
inline void WriteLocked(bool at_exit) {
	std::vector<Slot>      self, incl;
	std::vector<StackSlot> stacks;
	uint64_t               samples = 0, failed = 0, dropped = 0;
	AcquireSRWLockExclusive(&g_lock);
	for (const auto& s: g_t->self)
		if (s.key != 0) self.push_back(s);
	for (const auto& s: g_t->incl)
		if (s.key != 0) incl.push_back(s);
	for (const auto& s: g_t->stacks)
		if (s.hash != 0) stacks.push_back(s);
	samples = g_t->samples;
	failed  = g_t->failed;
	dropped = g_t->dropped;
	ReleaseSRWLockExclusive(&g_lock);
	if (samples == 0) return;
	auto by = [](const auto& a, const auto& b) { return a.count > b.count; };
	std::sort(self.begin(), self.end(), by);
	std::sort(incl.begin(), incl.end(), by);
	std::sort(stacks.begin(), stacks.end(), by);
	// Modules (by the leaf).
	std::vector<std::pair<std::string, uint64_t>> mods;
	for (const auto& s: self) {
		const Module* m    = FindModule(s.key);
		std::string   name = m != nullptr ? m->name : "?";
		auto it = std::find_if(mods.begin(), mods.end(), [&](const auto& p) { return p.first == name; });
		if (it == mods.end()) mods.emplace_back(name, s.count);
		else it->second += s.count;
	}
	std::sort(mods.begin(), mods.end(), [](const auto& a, const auto& b) { return a.second > b.second; });

	FILE* f = std::fopen(g_path.c_str(), "w");
	if (f == nullptr) return;
	const double total = static_cast<double>(samples);
	const uint64_t exe = reinterpret_cast<uint64_t>(GetModuleHandleA(nullptr));
	std::fprintf(f, "# perfil KYTY_PERFIL: hilo de render (GPU), cada %llu us%s\n",
	             static_cast<unsigned long long>(g_period_us), at_exit ? " (final)" : "");
	std::fprintf(f, "samples %llu failed %llu dropped %llu exe_base 0x%llx\n", static_cast<unsigned long long>(samples),
	             static_cast<unsigned long long>(failed), static_cast<unsigned long long>(dropped),
	             static_cast<unsigned long long>(exe));
	std::fprintf(f, "\n[modules]\n");
	for (const auto& [n, c]: mods) std::fprintf(f, "%8llu %6.2f%% %s\n", static_cast<unsigned long long>(c), 100.0 * c / total, n.c_str());
	std::fprintf(f, "\n[self top 60]\n");
	for (size_t i = 0; i < self.size() && i < 60; ++i)
		std::fprintf(f, "%8llu %6.2f%% %s\n", static_cast<unsigned long long>(self[i].count), 100.0 * self[i].count / total,
		             Name(self[i].key).c_str());
	std::fprintf(f, "\n[inclusive top 40] (por direccion de retorno; perfil-simbolos.py agrupa por funcion)\n");
	for (size_t i = 0; i < incl.size() && i < 40; ++i)
		std::fprintf(f, "%8llu %6.2f%% %s\n", static_cast<unsigned long long>(incl[i].count), 100.0 * incl[i].count / total,
		             Name(incl[i].key).c_str());
	std::fprintf(f, "\n[stacks top 200] (hoja primero)\n");
	for (size_t i = 0; i < stacks.size() && i < 200; ++i) {
		std::fprintf(f, "%8llu %6.2f%%", static_cast<unsigned long long>(stacks[i].count), 100.0 * stacks[i].count / total);
		for (uint64_t w: stacks[i].words)
			if (w != 0) std::fprintf(f, " %s", Name(w).c_str());
		std::fprintf(f, "\n");
	}
	// Everything, for the script (per function totals).
	std::fprintf(f, "\n[raw self]\n");
	for (const auto& s: self) std::fprintf(f, "%llu %s\n", static_cast<unsigned long long>(s.count), Name(s.key).c_str());
	std::fprintf(f, "\n[raw inclusive]\n");
	for (const auto& s: incl) std::fprintf(f, "%llu %s\n", static_cast<unsigned long long>(s.count), Name(s.key).c_str());
	std::fclose(f);

	std::string line = "[perfil] " + std::to_string(samples) + " muestras -> " + g_path + " | top:";
	for (size_t i = 0; i < self.size() && i < 3; ++i) {
		char part[128];
		std::snprintf(part, sizeof(part), " %s %.1f%%", Name(self[i].key).c_str(), 100.0 * self[i].count / total);
		line += part;
	}
	std::printf("%s%s\n", line.c_str(), at_exit ? " (final)" : "");
	// (retardo-ab) Top 15 por FUNCION (inicio de la funcion por las tablas .pdata del modulo: RtlLookupFunctionEntry, fuera
	// de la suspension): propio (la hoja) e inclusivo (la funcion aparece en la pila). exe+RVA del inicio: nombre con el .map.
	auto by_function = [&](const std::vector<Slot>& in) {
		std::vector<Slot> out;
		for (const auto& s: in) {
			DWORD64 image = 0;
			const auto* fe = RtlLookupFunctionEntry(s.key, &image, nullptr);
			const uint64_t key = fe != nullptr ? image + fe->BeginAddress : s.key;
			auto it = std::find_if(out.begin(), out.end(), [&](const Slot& o) { return o.key == key; });
			if (it == out.end()) out.push_back({key, s.count});
			else it->count += s.count;
		}
		std::sort(out.begin(), out.end(), by);
		return out;
	};
	const auto fself = by_function(self);
	const auto fincl = by_function(incl);
	std::string fl = "[perfil] top 15 funciones (propio):";
	for (size_t i = 0; i < fself.size() && i < 15; ++i) {
		char part[128];
		std::snprintf(part, sizeof(part), " %s %.1f%%", Name(fself[i].key).c_str(), 100.0 * fself[i].count / total);
		fl += part;
	}
	fl += " | (inclusivo):";
	for (size_t i = 0; i < fincl.size() && i < 15; ++i) {
		char part[128];
		std::snprintf(part, sizeof(part), " %s %.1f%%", Name(fincl[i].key).c_str(), 100.0 * fincl[i].count / total);
		fl += part;
	}
	std::printf("%s\n", fl.c_str());
	std::fflush(stdout);
}

// (tirones) The sampler's thread: the samples of the frame asked for, their six first frames, the four most counted.
inline void ReportTiron() {
	const uint64_t begin = g_tiron.begin.load(std::memory_order_relaxed), end = g_tiron.end.load(std::memory_order_relaxed);
	const double   ms    = g_tiron.tenths.load(std::memory_order_relaxed) / 10.0;
	struct Seen {
		uint64_t words[RingWords];
		uint32_t count;
	};
	std::vector<Seen> seen;
	uint32_t          total = 0;
	const uint64_t    next  = g_ring_next.load(std::memory_order_acquire);
	for (uint64_t n = next > RingSize ? next - RingSize : 0; n < next; ++n) {
		const auto&    sample = g_ring[n % RingSize];
		const uint64_t tsc    = sample.tsc.load(std::memory_order_relaxed);
		if (tsc < begin || tsc > end) continue;
		uint64_t words[RingWords];
		for (size_t k = 0; k < RingWords; ++k) words[k] = sample.words[k].load(std::memory_order_relaxed);
		++total;
		auto it = std::find_if(seen.begin(), seen.end(),
		                       [&](const Seen& s) { return std::memcmp(s.words, words, sizeof(words)) == 0; });
		if (it == seen.end()) {
			Seen s {};
			std::memcpy(s.words, words, sizeof(words));
			s.count = 1;
			seen.push_back(s);
		} else {
			++it->count;
		}
	}
	std::sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.count > b.count; });
	std::string line;
	char        head[160];
	std::snprintf(head, sizeof(head), "[tiron-pila] SLOW Frame %.1f ms: %u muestras del hilo de render (1 cada %llu us)", ms,
	              total, static_cast<unsigned long long>(g_period_us));
	line = head;
	AcquireSRWLockExclusive(&g_write_lock); // (the module cache)
	const size_t stacks = g_tiron_stacks.load(std::memory_order_relaxed);
	for (size_t i = 0; i < seen.size() && i < stacks; ++i) {
		char share[32];
		std::snprintf(share, sizeof(share), " | %u x ", seen[i].count);
		line += share;
		for (size_t k = 0; k < RingWords && seen[i].words[k] != 0; ++k) {
			if (k != 0) line += " < ";
			line += Name(seen[i].words[k]);
		}
	}
	// (bloques) Con mas de 4 pilas: las direcciones mas repetidas en cualquier nivel (una vez por muestra), que juntan
	// las pilas que solo cambian en la hoja (un memcpy desde tres sitios, una espera con dos llamadores).
	if (stacks > 4 && total != 0) {
		struct Hot {
			uint64_t address;
			uint32_t count;
		};
		std::vector<Hot> hot;
		for (const auto& s: seen) {
			for (size_t k = 0; k < RingWords && s.words[k] != 0; ++k) {
				bool repeated = false; // (recursion: once a sample)
				for (size_t j = 0; j < k; ++j) repeated = repeated || s.words[j] == s.words[k];
				if (repeated) continue;
				auto it = std::find_if(hot.begin(), hot.end(), [&](const Hot& h) { return h.address == s.words[k]; });
				if (it == hot.end()) hot.push_back({s.words[k], s.count});
				else it->count += s.count;
			}
		}
		std::sort(hot.begin(), hot.end(), [](const Hot& a, const Hot& b) { return a.count > b.count; });
		line += " || en la pila (de " + std::to_string(total) + "):";
		for (size_t i = 0; i < hot.size() && i < 10; ++i) {
			char part[32];
			std::snprintf(part, sizeof(part), " %u x ", hot[i].count);
			line += part;
			line += Name(hot[i].address);
		}
	}
	ReleaseSRWLockExclusive(&g_write_lock);
	std::printf("%s\n", line.c_str());
	std::fflush(stdout);
}

// (tirones) LiveControl::Flip, a SLOW Frame of at least TironMs (TSC from the flip before to this one): the sampler's thread
// reports its samples of that frame. One at a time (another while one is pending is not reported).
inline void NoteTiron(uint64_t begin_tsc, uint64_t end_tsc, double ms) {
	(void)ms; // (el umbral: PerfilRender::NoteTiron, KYTY_TIRON_MS)
	if (g_ring == nullptr || g_tiron.pending.load(std::memory_order_acquire)) return;
	g_tiron.begin.store(begin_tsc, std::memory_order_relaxed);
	g_tiron.end.store(end_tsc, std::memory_order_relaxed);
	g_tiron.tenths.store(static_cast<uint32_t>(std::min(ms * 10.0, 4.0e9)), std::memory_order_relaxed);
	g_tiron.pending.store(true, std::memory_order_release);
}

inline void Run(uint32_t tid, uint64_t stack_low, uint64_t stack_high) {
	LocalPlatform::SetThreadName("Kyty.Perfil");
	const uint64_t handle = LocalPlatform::OpenThreadForSampling(tid);
	if (handle == 0) {
		std::printf("[perfil] no se pudo abrir el hilo de render %u: perfil apagado\n", tid);
		std::fflush(stdout);
		return;
	}
	LocalPlatform::PrepareSampling();
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
	HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	if (timer == nullptr) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
	std::printf("[perfil] KYTY_PERFIL=1: hilo de render %u cada %llu us -> %s (timer %s)\n", tid,
	            static_cast<unsigned long long>(g_period_us), g_path.c_str(), timer != nullptr ? "ok" : "sleep");
	std::fflush(stdout);
	uint64_t words[Frames];
	ULONGLONG next_write = GetTickCount64() + 5000;
	for (;;) {
		if (timer != nullptr) {
			LARGE_INTEGER due {};
			due.QuadPart = -static_cast<LONGLONG>(g_period_us * 10); // relative, 100 ns units
			if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(timer, 100);
			else Sleep(1);
		} else {
			Sleep(1);
		}
		std::memset(words, 0, sizeof(words));
		const bool ok = LocalPlatform::SampleThread(handle, stack_low, stack_high, words, Frames); // (suspended inside)
		if (ok && words[0] != 0 && g_ring != nullptr) {
			const uint64_t n      = g_ring_next.load(std::memory_order_relaxed);
			auto&          sample = g_ring[n % RingSize];
			sample.tsc.store(0, std::memory_order_relaxed);
			for (size_t k = 0; k < RingWords; ++k) sample.words[k].store(words[k], std::memory_order_relaxed);
			sample.tsc.store(__rdtsc(), std::memory_order_relaxed);
			g_ring_next.store(n + 1, std::memory_order_release);
		}
		if (g_tiron.pending.load(std::memory_order_acquire)) {
			ReportTiron();
			g_tiron.pending.store(false, std::memory_order_release);
		}
		AcquireSRWLockExclusive(&g_lock);
		if (ok && words[0] != 0) {
			++g_t->samples;
			Add(g_t->self, words[0]);
			for (size_t k = 0; k < Frames; ++k) {
				const uint64_t w = words[k];
				if (w == 0) break;
				bool seen = false;
				for (size_t j = 0; j < k; ++j) seen = seen || words[j] == w;
				if (!seen) Add(g_t->incl, w);
			}
			AddStack(words);
		} else {
			++g_t->failed;
		}
		ReleaseSRWLockExclusive(&g_lock);
		if (GetTickCount64() >= next_write) {
			next_write = GetTickCount64() + 5000;
			Write(false);
		}
	}
}

inline void AtExit() {
	Write(true);
}
#endif

// The GPU thread, at its start (GuestGpu::ThreadRun): once.
inline void Start() {
	if (!On()) return;
#if defined(_WIN32)
	static bool started = false;
	if (started) return;
	started = true;
	if (const char* v = std::getenv("KYTY_PERFIL_US"); v != nullptr) {
		const long us = std::strtol(v, nullptr, 10);
		if (us >= 200 && us <= 20000) g_period_us = static_cast<uint64_t>(us);
	}
	g_t = new (std::nothrow) Tables {};
	if (g_t == nullptr) return;
	g_ring = new (std::nothrow) RingSample[RingSize]; // (tirones: null, no [tiron-pila] lines)
	if (const char* log = std::getenv("KYTY_RUN_LOG"); log != nullptr && *log != '\0') {
		const std::string run   = log;
		const auto        slash = run.find_last_of("/\\");
		std::string       stamp = slash == std::string::npos ? run : run.substr(slash + 1);
		if (const auto dot = stamp.find(".out.log"); dot != std::string::npos) stamp.resize(dot);
		g_path = (slash == std::string::npos ? std::string() : run.substr(0, slash + 1)) + "perfil-" + stamp + ".txt";
	} else {
		const std::time_t t = std::time(nullptr);
		std::tm           tm {};
		(void)localtime_s(&tm, &t);
		char stamp[32];
		std::snprintf(stamp, sizeof(stamp), "%04d%02d%02d-%02d%02d%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
		              tm.tm_hour, tm.tm_min, tm.tm_sec);
		g_path = std::string("logs/perfil-") + stamp + ".txt";
	}
	uint64_t low = 0, high = 0;
	if (!LocalPlatform::CurrentThreadStack(&low, &high)) low = high = 0;
	std::printf("[perfil] ON: hilo de render %u muestreado cada %llu us -> %s (cada 5 s y al salir)\n", LocalPlatform::ThreadId(),
	            static_cast<unsigned long long>(g_period_us), g_path.c_str());
	std::fflush(stdout);
	std::atexit(AtExit);
	std::thread(Run, LocalPlatform::ThreadId(), low, high).detach();
#endif
}

} // namespace Perfil
