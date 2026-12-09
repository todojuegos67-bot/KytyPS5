#include "kernel/res3dGuard.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace Kernel::Res3dGuard {

namespace {

// eboot addresses (see res3dGuard.h)
constexpr uint64_t kLevelTable = 0x0beab038; // stride 0x14: int w, int h, float budget[3]
constexpr uint64_t kLevelCount = 0x0beab128; // int
constexpr uint64_t kModeA      = 0x0beaaff0; // int: 0 -> range 0
constexpr uint64_t kModeB      = 0x0beab14c; // u8: range 1 / 2
constexpr uint64_t kCount0 = 0x0beab12c, kCount1 = 0x0beab130, kCount2 = 0x0beab134;
constexpr uint64_t kOffset1 = 0x0beab138, kOffset2 = 0x0beab13c;
constexpr uint64_t kDef0 = 0x0beab140, kDef1 = 0x0beab144, kDef2 = 0x0beab148;
constexpr uint64_t kFixed    = 0x0beab728; // u8
constexpr uint64_t kBias     = 0x0beab72c; // int
constexpr uint64_t kSetsBase = 0x0be9f520; // u64: level render-target sets, 0x1c6f0 each
constexpr uint64_t kSetsOn   = 0x0be9f540; // u8
constexpr uint64_t kLevel    = 0x09b7ba54; // int: current level
constexpr uint64_t kSetSize  = 0x1c6f0;
constexpr uint64_t kSetWH    = 0x1c608; // short w, short h (FUN_03f3e2f0)

uint64_t          g_base = 0;
std::atomic<bool> g_started {false};
int               g_w = 0, g_h = 0;

bool Read(uint64_t a, void* out, size_t n) {
#if defined(_WIN32)
	SIZE_T got = 0;
	return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), out, n, &got) != 0 && got == n;
#else
	std::memcpy(out, reinterpret_cast<const void*>(a), n);
	return true;
#endif
}
bool Write(uint64_t a, const void* in, size_t n) {
#if defined(_WIN32)
	SIZE_T put = 0;
	return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(a), in, n, &put) != 0 && put == n;
#else
	std::memcpy(reinterpret_cast<void*>(a), in, n);
	return true;
#endif
}
template <class T> T Get(uint64_t eboot_addr) {
	T v {};
	Read(g_base + eboot_addr, &v, sizeof(T));
	return v;
}
template <class T> void Set(uint64_t eboot_addr, T v) {
	if (Get<T>(eboot_addr) != v) Write(g_base + eboot_addr, &v, sizeof(T));
}

void SetSize(int level, int* w, int* h) {
	*w = Get<int>(kLevelTable + level * 0x14ull);
	*h = Get<int>(kLevelTable + level * 0x14ull + 4);
	const uint64_t sets = Get<uint64_t>(kSetsBase);
	int16_t        wh[2] {};
	if (sets != 0 && Read(sets + level * kSetSize + kSetWH, wh, sizeof(wh)) && wh[0] > 0 && wh[1] > 0) {
		*w = wh[0];
		*h = wh[1];
	}
}

void Loop() {
	const auto start = std::chrono::steady_clock::now();
	auto       secs  = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
	int        count = 0;
	// Wait for the renderer to allocate its per-level render targets (FUN_03f02760).
	for (;;) {
		count = Get<int>(kLevelCount);
		if (count >= 2 && count <= 12 && Get<uint8_t>(kSetsOn) == 1 && Get<uint64_t>(kSetsBase) != 0) break;
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
	// The table, and the level of the asked size (or the nearest in pixel count).
	int  want = 0;
	long best = -1;
	std::string list;
	for (int i = 0; i < count; i++) {
		int w = 0, h = 0;
		SetSize(i, &w, &h);
		char b[32];
		std::snprintf(b, sizeof(b), "%s%d=%dx%d", i ? " " : "", i, w, h);
		list += b;
		const long d = std::labs(static_cast<long>(w) * h - static_cast<long>(g_w) * g_h) + (w == g_w && h == g_h ? 0 : 1);
		if (best < 0 || d < best) {
			best = d;
			want = i;
		}
	}
	int ww = 0, wh = 0;
	SetSize(want, &ww, &wh);
	std::fprintf(stderr, "[res3d] t=%.1f niveles de resolucion dinamica del juego: %s; pedido %dx%d -> nivel %d (%dx%d)%s\n", secs(),
	             list.c_str(), g_w, g_h, want, ww, wh, (ww == g_w && wh == g_h) ? "" : " (el mas cercano: el juego no tiene ese tamano)");
	int    last_level = -2;
	int    fixes      = 0;
	for (;;) {
		// The mode's level range, as FUN_03f02f10 reads it; widened so it holds the wanted level.
		const int  a    = Get<int>(kModeA);
		const int  b    = Get<uint8_t>(kModeB);
		uint64_t   cnt  = a == 0 ? kCount0 : (b == 0 ? kCount1 : kCount2);
		uint64_t   def  = a == 0 ? kDef0 : (b == 0 ? kDef1 : kDef2);
		int        off  = 0;
		if (a != 0) {
			const uint64_t offa = b == 0 ? kOffset1 : kOffset2;
			off                 = Get<int>(offa);
			if (want < off) {
				Set<int>(cnt, Get<int>(cnt) + (off - want));
				off = want;
				Set<int>(offa, off);
			}
		}
		if (want > off + Get<int>(cnt) - 1) Set<int>(cnt, want - off + 1);
		Set<int>(kBias, want - off - Get<int>(def));
		Set<uint8_t>(kFixed, 1);
		const int level = Get<int>(kLevel);
		if (level != last_level) {
			int w = 0, h = 0;
			if (level >= 0 && level < count) SetSize(level, &w, &h);
			if (level == want)
				std::fprintf(stderr, "[res3d] t=%.1f impuesto %dx%d (nivel %d de %d; resolucion dinamica anulada; modo %d/%d)\n", secs(), w,
				             h, level, count, a, b);
			else if (fixes++ < 20)
				std::fprintf(stderr, "[res3d] t=%.1f el juego esta en el nivel %d (%dx%d), se pide el %d\n", secs(), level, w, h, want);
			last_level = level;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
}

} // namespace

void OnModuleLoaded(const char* name, uint64_t base) {
	if (name == nullptr || std::strcmp(name, "eboot.bin") != 0) return;
	const char* wh = std::getenv("KYTY_WOLV_RES3D_WH");
	if (wh == nullptr || std::sscanf(wh, "%dx%d", &g_w, &g_h) != 2 || g_w <= 0 || g_h <= 0) return;
	if (g_started.exchange(true)) return;
	g_base = base;
	std::thread(Loop).detach();
}

} // namespace Kernel::Res3dGuard
