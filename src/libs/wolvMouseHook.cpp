#include "libs/wolvMouseHook.h"

#include "common/abi.h"
#include "common/inputDevice.h"
#include "common/virtualMemory.h"
#include "kernel/memory.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

namespace Libs::WolvMouseHook {

namespace {

constexpr uint64_t kCallSite  = 0x03b0bcd6; // call FUN_03c4a3f0 for the right stick
constexpr uint64_t kArgsSite  = 0x03b0bcc1; // mov esi, 1 (stick = right)
constexpr uint64_t kStickConv = 0x03c4a3f0;
constexpr uint64_t kPadTable  = 0x0adf8030; // + pad*0xf0
constexpr uint8_t  kCallBytes[5] = {0xe8, 0x15, 0xe7, 0x13, 0x00};
constexpr uint8_t  kArgsBytes[5] = {0xbe, 0x01, 0x00, 0x00, 0x00};
constexpr uint8_t  kConvHead[8]  = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56};
constexpr uint64_t kPage = 0x4000;

using StickConv = void KYTY_SYSV_ABI (*)(int, int, int, int, int, float, float);

std::atomic<uint64_t> g_base {0};
std::atomic<uint64_t> g_size {0};
std::atomic<bool>     g_tried {false};
StickConv             g_orig = nullptr;
int                   g_pad  = 0;
float                 g_gain = 0.045f;
float                 g_max  = 1.0f;
int64_t               g_last_ns = 0;

// ---- CamBoost: the game's camera stick config while the mouse plays ----
// Ghidra (eboot PPSA03671): type "CameraStickConfig" (crc 0xb3806672, ConfigBase 0xe99a7793), descriptor 0x0c7bfbd8
// (built at 0x04e55abe: 18 fields, crc table 0x08e36ef0, kinds 0x08e36f40, offsets 0x08e36ff0), vtable 0x092e7818
// (slot 0x092e7868 = FUN_016c48c0). Fields / defaults (FUN_016c48c0 -> setters 0x016c4f80..0x016c5270):
//  +0x30 MaxHorizontalSpeed 210, +0x34 MaxHorizontalAccelSpeed 230, +0x38 MaxVerticalSpeed 70,
//  +0x3c MaxVerticalAccelSpeed 120, +0x40 AccelTime -1, +0x48/+0x60/+0x78 Horizontal/Vertical/DiagonalSpeedCurve
//  (asset refs, configs\FollowCameraStickConfig\DefaultCamera*Curve.config, FUN_016c4fd0/5090/5150),
//  +0x90 TurnAccel 600, +0x94 TurnDecel 9000, +0x98 TurnAccelAccel 6000, +0x9c TurnAccelMin 30, +0xa0 CardinalBias 0.16,
//  +0xa4 BaseFOV 84, +0xa8 RelativeToFOV. Instances are config assets (heap): FUN_016c48c0 (construct, ConfigBase ctor
//  0x00eaf080) and FUN_016c4990 (reset, 0x00eaf1e0) take the instance in rdi; both start 55 48 89 e5 53 50 48 89 fb.
// Both entries are hooked (jmp to a stub: record rdi, run the 5 copied bytes, jump back to +5). A thread then, while
// the keyboard/mouse drives the camera, multiplies the 4 Max*Speed by KYTY_WOLV_CAM_SPEEDMUL (default 4) and the
// TurnAccel/Decel/AccelAccel/AccelMin by 100 (no ramp: KYTY_WOLV_CAM_NOACCEL=0 keeps the game's); with a pad it puts
// the game's values back. Global per instance (the game has one config for every device), so it follows the device.
constexpr uint64_t kCscVtbl   = 0x092e7818;
constexpr uint64_t kCscCtor[] = {0x016c48c0, 0x016c4990};
constexpr uint8_t  kCscHead[9] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x89, 0xfb};
constexpr uint32_t kCscSpeedOff[] = {0x30, 0x34, 0x38, 0x3c};
constexpr uint32_t kCscAccelOff[] = {0x90, 0x94, 0x98, 0x9c};
constexpr int      kCscN = 8;

struct CscInst {
	uint64_t p;
	float    orig[kCscN];
	float    mine[kCscN];
	bool     boosted;
};
std::mutex           g_csc_mutex;
std::vector<uint64_t> g_csc_new;  // recorded by the ctor hooks
std::atomic<bool>    g_cam_boost_on {false};
float                g_cam_mul   = 4.0f;
float                g_cam_accel = 100.0f;
using CscCtor = uint8_t KYTY_SYSV_ABI (*)(uint64_t);
CscCtor              g_csc_tramp[2] = {nullptr, nullptr};

uint8_t KYTY_SYSV_ABI CscCtorHook0(uint64_t self) {
	{
		std::lock_guard<std::mutex> l(g_csc_mutex);
		if (g_csc_new.size() < 4096) g_csc_new.push_back(self);
	}
	return g_csc_tramp[0](self);
}
uint8_t KYTY_SYSV_ABI CscCtorHook1(uint64_t self) {
	{
		std::lock_guard<std::mutex> l(g_csc_mutex);
		if (g_csc_new.size() < 4096) g_csc_new.push_back(self);
	}
	return g_csc_tramp[1](self);
}

float EnvF(const char* name, float def) {
	const char* v = std::getenv(name);
	if (v == nullptr || v[0] == '\0') return def;
	const float f = std::strtof(v, nullptr);
	return std::isfinite(f) ? f : def;
}

void KYTY_SYSV_ABI Hook(int pad, int stick, int ax, int ay, int mag, float x, float y) {
	g_orig(pad, stick, ax, ay, mag, x, y);
	if (pad != g_pad || pad < 0 || pad >= 4 || ax < 0 || ay < 0 || mag < 0 || ax >= 0x30 || ay >= 0x30 || mag >= 0x30) {
		return;
	}
	InputDevice::g_post_calls.fetch_add(1, std::memory_order_relaxed);
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch())
	                        .count();
	const float dt_ms = g_last_ns == 0 ? 16.667f : std::clamp(static_cast<float>(now - g_last_ns) / 1e6f, 1.0f, 100.0f);
	g_last_ns         = now;
	float dx          = InputDevice::g_post_dx.exchange(0.0f, std::memory_order_relaxed);
	float dy          = InputDevice::g_post_dy.exchange(0.0f, std::memory_order_relaxed);
	if (!InputDevice::PostDzActive() || (dx == 0.0f && dy == 0.0f)) {
		return; // a pad / no motion: the game's own result stays
	}
	if (InputDevice::g_mouse_invert_y.load(std::memory_order_relaxed)) dy = -dy;
	const float sens = std::clamp(InputDevice::g_mouse_sens.load(std::memory_order_relaxed), 0.1f, 5.0f);
	// Same scale as the old path (counts per ms * gain * 10 * sens) but linear: no anti-dead-zone is needed here.
	float       sx = dx / dt_ms * g_gain * sens;
	float       sy = dy / dt_ms * g_gain * sens;
	// CameraStickConfig speeds raised xN while the mouse plays (CamBoost below): the stick value goes down /N, so slow
	// moves feel the same and the old ceiling (stick 1 = MaxHorizontalSpeed) is N times further away.
	const float boost = g_cam_boost_on.load(std::memory_order_relaxed) ? g_cam_mul : 1.0f;
	const float lim   = boost > 1.0f ? 1.0f : g_max;
	sx /= boost;
	sy /= boost;
	const float m  = std::hypot(sx, sy);
	if (m > lim) {
		sx = sx / m * lim;
		sy = sy / m * lim;
	}
	// The game's float is 1 - byte/127.5 (constants 0x077e5bd4 = 1.0, 0x077e7b24 = 1/127.5 at 0x03b0bbbd): byte 255
	// (right / down) -> -1. The old path maps mouse +dx / +dy to byte > 128, so the same direction here is negative.
	sx = -sx;
	sy = -sy;
	const uint64_t padp = g_base.load(std::memory_order_relaxed) + kPadTable + static_cast<uint64_t>(pad) * 0xf0;
	auto*          e    = reinterpret_cast<float*>(padp + 0x28);
	e[ax]               = sx;
	e[ay]               = sy;
	e[mag]              = std::min(m, lim);
	// The "axis moved" bits in pad+0x10, as FUN_03c4a3f0 sets them (0x03c4a53d..0x03c4a567: bit ax when x != 0, bit ay
	// when y != 0). The action evaluator FUN_03be2xxx tests them (0x03be2cf0: test [pad+0x10], 1<<idx) before it reads
	// the float at pad+0x28+idx*4 (0x03be2d1a); with a centred pad the game's dead zone left them clear, so the floats
	// written before (9ce318d) were never read: the camera did not move.
	auto* bits = reinterpret_cast<uint32_t*>(padp + 0x10);
	if (sx != 0.0f) *bits |= 1u << ax;
	if (sy != 0.0f) *bits |= 1u << ay;
	InputDevice::g_post_peak.store(std::max(InputDevice::g_post_peak.load(std::memory_order_relaxed), m), std::memory_order_relaxed);
	InputDevice::g_post_writes.fetch_add(1, std::memory_order_relaxed);
}

uint64_t AllocNear(uint64_t base, uint64_t site, const char* name) {
	for (uint64_t probe = (base + 0x10000000ull) & ~(kPage - 1); probe < base + 0x60000000ull; probe += 0x1000000ull) {
		const uint64_t a = Libs::LibKernel::Memory::AllocateRuntimeMemory(probe, kPage, Common::VirtualMemory::Mode::ExecuteReadWrite, name, false);
		if (a == 0) continue;
		const int64_t rel = static_cast<int64_t>(a) - static_cast<int64_t>(site + 5);
		if (rel > INT32_MIN / 2 && rel < INT32_MAX / 2) return a;
		Libs::LibKernel::Memory::FreeGuestMemory(a, kPage);
	}
	return 0;
}

bool SameF(float a, float b) { return std::fabs(a - b) <= 1e-3f * std::max(1.0f, std::fabs(b)); }

float* CscField(uint64_t p, int k) { return reinterpret_cast<float*>(p + (k < 4 ? kCscSpeedOff[k] : kCscAccelOff[k - 4])); }

void CamBoostLoop() {
	std::vector<CscInst> inst;
	bool                 was = false;
	uint32_t             logged = 0;
	const uint64_t       vt = g_base.load() + kCscVtbl;
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
		{
			std::lock_guard<std::mutex> l(g_csc_mutex);
			for (uint64_t p: g_csc_new) {
				bool dup = false;
				for (auto& i: inst) dup = dup || i.p == p;
				if (!dup) inst.push_back({p, {}, {}, false});
			}
			g_csc_new.clear();
		}
		const bool on = InputDevice::PostDzActive();
		for (size_t j = 0; j < inst.size();) {
			auto& i = inst[j];
			if (*reinterpret_cast<const uint64_t*>(i.p) != vt) { // freed / reused: forget it
				inst.erase(inst.begin() + static_cast<std::ptrdiff_t>(j));
				continue;
			}
			// The game (re)loaded its values (deserialize after construct, or a reset): they are the new originals.
			bool reloaded = !i.boosted;
			for (int k = 0; k < kCscN && i.boosted; k++) reloaded = reloaded || !SameF(*CscField(i.p, k), i.mine[k]);
			if (reloaded) {
				if (i.boosted) i.boosted = false;
				for (int k = 0; k < kCscN; k++) i.orig[k] = *CscField(i.p, k);
			}
			if (on && !i.boosted) {
				for (int k = 0; k < kCscN; k++) {
					const float o = i.orig[k];
					i.mine[k]     = k < 4 ? (o > 0.0f ? o * g_cam_mul : o) : (o > 0.0f ? o * g_cam_accel : o);
					*CscField(i.p, k) = i.mine[k];
				}
				i.boosted = true;
			} else if (!on && i.boosted) {
				for (int k = 0; k < kCscN; k++) *CscField(i.p, k) = i.orig[k];
				i.boosted = false;
			}
			j++;
		}
		bool any = false;
		for (auto& i: inst) any = any || i.boosted;
		g_cam_boost_on.store(any, std::memory_order_relaxed);
		if (on != was || (inst.size() != logged && logged < 64)) {
			std::printf("[cam-stick] %s: %zu configuraciones CameraStickConfig (x%.1f velocidad, aceleracion x%.0f)%s\n",
			            on ? "raton" : "mando", inst.size(), static_cast<double>(g_cam_mul), static_cast<double>(g_cam_accel),
			            inst.empty() ? " - ninguna registrada aun" : "");
			if (!inst.empty())
				std::printf("[cam-stick] 0x%llx: MaxH %.0f MaxHAcc %.0f MaxV %.0f MaxVAcc %.0f TurnAccel %.0f (juego %.0f/%.0f/%.0f/%.0f/%.0f)\n",
				            static_cast<unsigned long long>(inst[0].p), static_cast<double>(*CscField(inst[0].p, 0)),
				            static_cast<double>(*CscField(inst[0].p, 1)), static_cast<double>(*CscField(inst[0].p, 2)),
				            static_cast<double>(*CscField(inst[0].p, 3)), static_cast<double>(*CscField(inst[0].p, 4)),
				            static_cast<double>(inst[0].orig[0]), static_cast<double>(inst[0].orig[1]), static_cast<double>(inst[0].orig[2]),
				            static_cast<double>(inst[0].orig[3]), static_cast<double>(inst[0].orig[4]));
			was    = on;
			logged = static_cast<uint32_t>(inst.size());
		}
	}
}

void InstallCamBoost(uint64_t base) {
	const char* on = std::getenv("KYTY_WOLV_CAM_BOOST");
	if (on != nullptr && on[0] == '0') {
		std::printf("[cam-stick] apagado (KYTY_WOLV_CAM_BOOST=0): velocidades de camara del juego\n");
		return;
	}
	g_cam_mul   = std::clamp(EnvF("KYTY_WOLV_CAM_SPEEDMUL", 4.0f), 1.0f, 8.0f);
	const char* na = std::getenv("KYTY_WOLV_CAM_NOACCEL");
	g_cam_accel = (na != nullptr && na[0] == '0') ? 1.0f : 100.0f;
	for (uint64_t c: kCscCtor)
		if (std::memcmp(reinterpret_cast<const void*>(base + c), kCscHead, sizeof(kCscHead)) != 0) {
			std::printf("[cam-stick] bytes del juego distintos en 0x%llx: sin cambio de velocidades\n", static_cast<unsigned long long>(c));
			return;
		}
	const uint64_t stub = AllocNear(base, base + kCscCtor[0], "wolv_cam_stick");
	if (stub == 0) {
		std::printf("[cam-stick] sin pagina cercana: sin cambio de velocidades\n");
		return;
	}
	auto* s = reinterpret_cast<uint8_t*>(stub);
	for (int h = 0; h < 2; h++) {
		uint8_t*       e  = s + h * 0x40;
		const uint64_t fn = reinterpret_cast<uint64_t>(h == 0 ? &CscCtorHook0 : &CscCtorHook1);
		// +0x00: entry from the game: movabs rax, hook; jmp rax (rax is free at a function entry here: no varargs).
		e[0] = 0x48; e[1] = 0xb8;
		std::memcpy(e + 2, &fn, 8);
		e[10] = 0xff; e[11] = 0xe0;
		// +0x10: trampoline = the 5 replaced bytes (push rbp; mov rbp, rsp; push rbx) + jmp [rip] -> original + 5.
		std::memcpy(e + 0x10, kCscHead, 5);
		e[0x15] = 0xff; e[0x16] = 0x25; e[0x17] = 0; e[0x18] = 0; e[0x19] = 0; e[0x1a] = 0;
		const uint64_t back = base + kCscCtor[h] + 5;
		std::memcpy(e + 0x1b, &back, 8);
		g_csc_tramp[h] = reinterpret_cast<CscCtor>(stub + h * 0x40 + 0x10);
	}
	Common::VirtualMemory::FlushInstructionCache(stub, 0x80);
	for (int h = 0; h < 2; h++) {
		const uint64_t site = base + kCscCtor[h];
		const int32_t  rel  = static_cast<int32_t>(static_cast<int64_t>(stub + h * 0x40) - static_cast<int64_t>(site + 5));
		uint8_t        patch[5] = {0xe9, 0, 0, 0, 0};
		std::memcpy(patch + 1, &rel, 4);
		Common::VirtualMemory::Protect(site & ~0xfffull, 0x2000, Common::VirtualMemory::Mode::ExecuteReadWrite);
		std::memcpy(reinterpret_cast<void*>(site), patch, 5);
		Common::VirtualMemory::FlushInstructionCache(site, 5);
	}
	std::thread(CamBoostLoop).detach();
	std::printf("[cam-stick] ganchos en 0x016c48c0 / 0x016c4990 (CameraStickConfig): con raton velocidades x%.1f, aceleracion x%.0f\n",
	            static_cast<double>(g_cam_mul), static_cast<double>(g_cam_accel));
}

} // namespace

void OnModuleLoaded(const char* name, uint64_t base, uint64_t size) {
	if (name != nullptr && std::strcmp(name, "eboot.bin") == 0) {
		g_size.store(size);
		g_base.store(base);
	}
}

void InstallOnce() {
	if (g_tried.load(std::memory_order_relaxed) || g_tried.exchange(true)) return;
	const char* on = std::getenv("KYTY_WOLV_MOUSE_POSTDZ");
	// On by default: the mouse goes straight into the game's right-stick floats after its dead zone, linear and
	// without the stick's +-1 ceiling (KYTY_WOLV_MOUSE_POSTDZ_MAX); =0 goes back to the virtual stick.
	if (on != nullptr && on[0] == '0') {
		std::printf("[mouse-postdz] apagado (KYTY_WOLV_MOUSE_POSTDZ=0): raton como stick virtual\n");
		return;
	}
	const char* kbm = std::getenv("KYTY_WOLV_KBM");
	if (kbm != nullptr && kbm[0] == '0') return;
	const uint64_t base = g_base.load();
	if (base == 0 || g_size.load() < kPadTable + 4 * 0xf0) return; // another game: its eboot is smaller
	const auto* call = reinterpret_cast<const uint8_t*>(base + kCallSite);
	if (std::memcmp(call, kCallBytes, 5) != 0 || std::memcmp(reinterpret_cast<const void*>(base + kArgsSite), kArgsBytes, 5) != 0 ||
	    std::memcmp(reinterpret_cast<const void*>(base + kStickConv), kConvHead, 8) != 0) {
		std::printf("[mouse-postdz] bytes del juego distintos: sin gancho (raton como stick virtual)\n");
		return;
	}
	// A guest page within rel32 reach of the call site for the stub.
	uint64_t stub = 0;
	for (uint64_t probe = (base + 0x10000000ull) & ~(kPage - 1); probe < base + 0x60000000ull && stub == 0; probe += 0x1000000ull) {
		const uint64_t a = Libs::LibKernel::Memory::AllocateRuntimeMemory(probe, kPage, Common::VirtualMemory::Mode::ExecuteReadWrite,
		                                                                 "wolv_mouse_postdz", false);
		if (a == 0) continue;
		const int64_t rel = static_cast<int64_t>(a) - static_cast<int64_t>(base + kCallSite + 5);
		if (rel > INT32_MIN / 2 && rel < INT32_MAX / 2) {
			stub = a;
		} else {
			Libs::LibKernel::Memory::FreeGuestMemory(a, kPage);
		}
	}
	if (stub == 0) {
		std::printf("[mouse-postdz] sin pagina cercana para el gancho: raton como stick virtual\n");
		return;
	}
	g_orig = reinterpret_cast<StickConv>(base + kStickConv);
	g_pad  = static_cast<int>(EnvF("KYTY_WOLV_MOUSE_POSTDZ_PAD", 0.0f));
	g_gain = EnvF("KYTY_WOLV_MOUSE_GAIN", 0.0045f) * 10.0f;
	g_max  = std::clamp(EnvF("KYTY_WOLV_MOUSE_POSTDZ_MAX", 8.0f), 0.1f, 32.0f);
	auto*          s  = reinterpret_cast<uint8_t*>(stub);
	const uint64_t fn = reinterpret_cast<uint64_t>(&Hook);
	s[0] = 0x48; s[1] = 0xb8; // movabs rax, Hook
	std::memcpy(s + 2, &fn, 8);
	s[10] = 0xff; s[11] = 0xe0; // jmp rax
	Common::VirtualMemory::FlushInstructionCache(stub, 12);
	const int32_t rel = static_cast<int32_t>(static_cast<int64_t>(stub) - static_cast<int64_t>(base + kCallSite + 5));
	uint8_t       patch[5] = {0xe8, 0, 0, 0, 0};
	std::memcpy(patch + 1, &rel, 4);
	Common::VirtualMemory::Protect((base + kCallSite) & ~0xfffull, 0x2000, Common::VirtualMemory::Mode::ExecuteReadWrite);
	std::memcpy(reinterpret_cast<void*>(base + kCallSite), patch, 5);
	Common::VirtualMemory::FlushInstructionCache(base + kCallSite, 5);
	InputDevice::g_postdz_on.store(true);
	InstallCamBoost(base);
	std::printf("[mouse-postdz] gancho puesto: llamada 0x%llx -> stub 0x%llx (raton tras la zona muerta, pad %d, max %.2f)\n",
	            static_cast<unsigned long long>(kCallSite), static_cast<unsigned long long>(stub), g_pad, g_max);
}

} // namespace Libs::WolvMouseHook
