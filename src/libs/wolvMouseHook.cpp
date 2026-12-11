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
	const float m  = std::hypot(sx, sy);
	if (m > g_max) {
		sx = sx / m * g_max;
		sy = sy / m * g_max;
	}
	// The game's float is 1 - byte/127.5 (constants 0x077e5bd4 = 1.0, 0x077e7b24 = 1/127.5 at 0x03b0bbbd): byte 255
	// (right / down) -> -1. The old path maps mouse +dx / +dy to byte > 128, so the same direction here is negative.
	sx = -sx;
	sy = -sy;
	auto* e = reinterpret_cast<float*>(g_base.load(std::memory_order_relaxed) + kPadTable + static_cast<uint64_t>(pad) * 0xf0 + 0x28);
	e[ax]   = sx;
	e[ay]   = sy;
	e[mag]  = std::min(m, g_max);
	InputDevice::g_post_writes.fetch_add(1, std::memory_order_relaxed);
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
	// Off by default since 5ccbb63: with it on the camera did not move with the mouse on the user's PC (no data
	// that the game reads these floats); KYTY_WOLV_MOUSE_POSTDZ=1 tries it again.
	if (on == nullptr || on[0] != '1') {
		std::printf("[mouse-postdz] apagado (por defecto; KYTY_WOLV_MOUSE_POSTDZ=1 lo prueba): raton como stick virtual\n");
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
	g_max  = std::clamp(EnvF("KYTY_WOLV_MOUSE_POSTDZ_MAX", 1.0f), 0.1f, 4.0f);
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
	std::printf("[mouse-postdz] gancho puesto: llamada 0x%llx -> stub 0x%llx (raton tras la zona muerta, pad %d, max %.2f)\n",
	            static_cast<unsigned long long>(kCallSite), static_cast<unsigned long long>(stub), g_pad, g_max);
}

} // namespace Libs::WolvMouseHook
