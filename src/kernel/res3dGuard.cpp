#include "kernel/res3dGuard.h"

#include "loader/systemContent.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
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

bool ExactOn() {
	const char* e = std::getenv("KYTY_WOLV_RES3D_EXACT");
	return e == nullptr || std::strcmp(e, "0") != 0;
}

// Exact size: every level of the DRS table [0x0beab038] gets the asked WxH (budgets kept), so whatever level the
// game is on renders at that size. Ghidra: FUN_03f02760 (init, view 0) and FUN_03f03e60 (each later view) build the
// level sets from this table; FUN_03f042a0 clamps each level to its parent (level 0 -> full target 0x0be82e30,
// level n -> level n-1: vpminsd on +0x1c608) and aligns to 8 ((x+7)&~7, consts 0x077e5c44 / 0x077e782c), so all
// levels equal is the only layout the clamp keeps intact. FUN_0469cc90 / FUN_04a57540 read the fixed level's w,h
// as an upper bound: same value. Must land before the sets are built (DAT_0be9f540 == 0).
bool RewriteTable(int count) {
	bool changed = false;
	for (int i = 0; i < count; i++) {
		const uint64_t e = kLevelTable + i * 0x14ull;
		if (Get<int>(e) != g_w || Get<int>(e + 4) != g_h) {
			Set<int>(e, g_w);
			Set<int>(e + 4, g_h);
			changed = true;
		}
	}
	return changed;
}

void Loop() {
	const auto start = std::chrono::steady_clock::now();
	auto       secs  = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
	int        count = 0;
	const bool exact = ExactOn();
	if (exact) {
		// Wait for the game to fill the table (from its config), then overwrite it before the renderer reads it.
		for (;;) {
			count = Get<int>(kLevelCount);
			bool full = count >= 2 && count <= 12;
			for (int i = 0; full && i < count; i++)
				full = Get<int>(kLevelTable + i * 0x14ull) > 0 && Get<int>(kLevelTable + i * 0x14ull + 4) > 0;
			if (full) break;
			std::this_thread::sleep_for(std::chrono::microseconds(500));
		}
		std::string list;
		for (int i = 0; i < count; i++) {
			char b[32];
			std::snprintf(b, sizeof(b), "%s%d=%dx%d", i ? " " : "", i, Get<int>(kLevelTable + i * 0x14ull),
			              Get<int>(kLevelTable + i * 0x14ull + 4));
			list += b;
		}
		const bool late = Get<uint8_t>(kSetsOn) == 1;
		RewriteTable(count);
		std::fprintf(stderr, "[res3d] t=%.1f exacta %dx%d (tabla nivel 0-%d reescrita; original: %s)%s\n", secs(), g_w, g_h, count - 1,
		             list.c_str(),
		             late ? " AVISO: el juego ya habia creado los destinos de la vista 0; solo las vistas nuevas usaran el tamano exacto"
		                  : "");
		// Keep it written (a config reload could restore it) until the renderer has built its level sets.
		while (!(Get<uint8_t>(kSetsOn) == 1 && Get<uint64_t>(kSetsBase) != 0)) {
			if (RewriteTable(count)) std::fprintf(stderr, "[res3d] t=%.1f el juego reescribio la tabla; repuesta %dx%d\n", secs(), g_w, g_h);
			std::this_thread::sleep_for(std::chrono::microseconds(500));
		}
	}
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
	const char* note = (ww == g_w && wh == g_h) ? ""
	                   : exact ? " (el juego alinea los destinos a multiplos de 8 o lo limita a la salida: pide WxH multiplo de 8)"
	                           : " (el mas cercano: el juego no tiene ese tamano)";
	std::fprintf(stderr, "[res3d] t=%.1f niveles de resolucion dinamica del juego: %s; pedido %dx%d -> nivel %d (%dx%d)%s\n", secs(),
	             list.c_str(), g_w, g_h, want, ww, wh, note);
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
		if (exact) RewriteTable(count); // later views (FUN_03f03e60) read it again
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

std::atomic<uint64_t> g_eboot_base {0};

int SetDisplaySize(uint32_t w, uint32_t h) {
	const uint64_t base = g_eboot_base.load();
	if (base == 0 || w == 0 || h == 0) return 0;
	constexpr uint64_t kStates = 0x0bea3d50, kStride = 0xe50, kVtable = 0x092610c0;
	int done = 0;
	for (uint64_t k = 0; k < 8; k++) {
		const uint64_t e  = base + kStates + k * kStride;
		uint64_t       vt = 0;
		uint32_t       wh[2] {};
		if (!Read(e, &vt, sizeof(vt)) || vt != base + kVtable) continue;
		if (!Read(e + 0x14, wh, sizeof(wh))) continue;
		if (wh[0] == w && wh[1] == h) { done++; continue; } // already rewritten (a later SetBufferAttribute2)
		if (wh[0] != 3840 || wh[1] != 2160) continue;
		const uint32_t nw[2] = {w, h};
		if (Write(e + 0x14, nw, sizeof(nw))) done++;
	}
	return done;
}

std::atomic<uint64_t> g_eboot_base_any {0};

uint64_t EbootBase() {
	return g_base;
}
bool ReadGuest(uint64_t addr, void* out, size_t n) {
	return addr != 0 && Read(addr, out, n);
}

bool ProMinimal() {
	static const bool on = [] {
		const char* e = std::getenv("KYTY_WOLV_PRO_MINIMAL");
		return Loader::SystemContentIsTrinityMode() && e != nullptr && e[0] == '1'; // off by default: with DLSS the base-size heap RenderGpuWcLarge (0xbeb0830) runs out when Mfsr2 is created (ud2 at 0x3f77f3c)
	}();
	return on;
}

void SetProFlag(uint8_t v, const char* phase) {
	if (!ProMinimal()) return;
	const uint64_t base = g_eboot_base_any.load();
	if (base == 0) return;
	constexpr uint64_t kProFlag = 0x0ad13be5; // escrita en 0x39dc5d5 si GetOperationMode == 3
	uint8_t cur = 0xff;
	Read(base + kProFlag, &cur, 1);
	if (cur == v) return;
	const bool ok = Write(base + kProFlag, &v, 1);
	std::fprintf(stderr, "[pro-min] marca Pro 0xad13be5 %u -> %u (%s)%s\n", cur, v, phase, ok ? "" : " ERROR escritura");
}

// Ghidra: el heap RenderGpuWcLarge (0xbeb0830) se crea en 0x3f76f19 (FUN_03f76ef0 <- 0x3f0b061 <- 0x3f28e09
// <- 0x3cc5929, DESPUES de HideSplashScreen 0x3cc57f0) con el presupuesto de la tabla 0xaddf468 (entradas de
// 0x20: +0xc crc del nombre, +0x10 bytes; FUN_039ff960 0x39ffceb). La tabla se carga con las etiquetas de
// config de 0xaddbf40; "trinity" (crc 0x67a1cde1) solo se anade si 0xad13be5==1 en 0x39dc5df, y con
// GetOperationMode=2 no se anade: el heap sale con el presupuesto base y los buffers Pro (marca=1) no caben
// (0x3f77eb7 -> NULL -> ud2 0x3f77f3c). Aqui se agranda solo esa entrada, justo antes de crear el heap.
void GrowWcLargeBudget(const char* phase) {
	if (!ProMinimal()) return;
	const uint64_t base = g_eboot_base_any.load();
	if (base == 0) return;
	constexpr uint64_t kTable = 0x0addf468, kCount = 0x0addf470;
	constexpr uint32_t kCrcWcLarge = 0x45905c5eu; // crc("RenderGpuWcLarge"), semilla 0xedb88320, tabla 0x7e1e0d0
	uint64_t mb = 512;
	if (const char* e = std::getenv("KYTY_WOLV_PRO_WC_EXTRA_MB"); e != nullptr) mb = std::strtoull(e, nullptr, 10);
	int64_t q = 0;
	int32_t n = 0;
	if (!Read(base + kTable, &q, 8) || !Read(base + kCount, &n, 4) || n <= 0 || n > 100000) {
		std::fprintf(stderr, "[pro-min] presupuestos 0xaddf468 no legibles (%s)\n", phase);
		return;
	}
	const uint64_t arr = q >= 0 ? static_cast<uint64_t>(q) : base + kTable + static_cast<int64_t>(static_cast<int32_t>(q));
	for (int32_t i = 0; i < n; i++) {
		uint32_t crc = 0;
		if (!Read(arr + i * 0x20ull + 0xc, &crc, 4)) break;
		if (crc != kCrcWcLarge) continue;
		uint64_t cur = 0;
		Read(arr + i * 0x20ull + 0x10, &cur, 8);
		const uint64_t nv = cur + (mb << 20);
		const bool ok = mb == 0 || Write(arr + i * 0x20ull + 0x10, &nv, 8);
		std::fprintf(stderr, "[pro-min] presupuesto RenderGpuWcLarge (entrada %d) %llu MB -> %llu MB (+%llu MB, %s)%s\n", i,
		             (unsigned long long)(cur >> 20), (unsigned long long)((mb == 0 ? cur : nv) >> 20), (unsigned long long)mb, phase,
		             ok ? "" : " ERROR escritura");
		return;
	}
	std::fprintf(stderr, "[pro-min] RenderGpuWcLarge no esta en la tabla de presupuestos (%d entradas)\n", n);
}

void OnModuleLoaded(const char* name, uint64_t base) {
	if (name == nullptr || std::strcmp(name, "eboot.bin") != 0) return;
	g_eboot_base_any.store(base);
	if (std::getenv("KYTY_WOLV_TARGET_WH") != nullptr) g_eboot_base.store(base);
	const char* wh = std::getenv("KYTY_WOLV_RES3D_WH");
	if (wh == nullptr || std::sscanf(wh, "%dx%d", &g_w, &g_h) != 2 || g_w <= 0 || g_h <= 0) return;
	if (g_started.exchange(true)) return;
	g_base = base;
	std::thread(Loop).detach();
}

} // namespace Kernel::Res3dGuard
