#include "loader/demonsSoulsSuperResolution.h"
#include "loader/demonsSoulsRenderSize.h"

#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "loader/guestCode.h"
#include "loader/runtimeLinker.h"
#include "local/frame-gen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace Loader::DemonsSoulsSuperResolution {
namespace {

// The renderer's constructor: `if (IsTrinity()) mSuperResolution = new SuperResolution` (0x88 bytes; 01.007.000
// eboot+0x9e4b33): the call, its test, the allocation and the constructor's call.
constexpr std::string_view CreateCheck = "e8 ?? ?? ?? ?? 84 c0 74 ?? bf 88 00 00 00 e8 ?? ?? ?? ?? 48 89 c7 49 89 c7 e8";
// mov al, 1; nop dword [rax] (the call's five bytes).
constexpr uint8_t Taken[5] {0xb0, 0x01, 0x0f, 0x1f, 0x00};

// SuperResolution::IsEnabled (01.007.000 eboot+0xa53700): display mode 5 and the render target's height (a float at
// +4 of the render job's size) at least 1080.0 (vucomiss [rip + 1080.0f]; setae al): below it the renderer skips the
// upscaler for a plain copy. The compare (8 bytes) becomes cmp dword [rax+4], 720.0f (a positive float compares as an
// integer), setae kept: 720 and above in mode 5. (Any height: the menus' 480x270 background went through it too, the
// upscaler remade for every switch between it and the 3D view, a second a frame.)
constexpr std::string_view EnabledCheck =
    "83 78 3c 05 75 15 48 8b 46 50 c5 fa 10 40 04 c5 f8 2e 05 ?? ?? ?? ?? 0f 93 c0 c3";
constexpr uint8_t AnyHeightBytes[11] {0x81, 0x78, 0x04, 0x00, 0x00, 0x34, 0x44, 0x0f, 0x93, 0xc0, 0x90};
// FSR 4 (its output the display's size): cmp dword [rax+4], 360.0f (0x43b40000), still above the menus' 270.
constexpr uint8_t AnyHeight360Bytes[11] {0x81, 0x78, 0x04, 0x00, 0x00, 0xb4, 0x43, 0x0f, 0x93, 0xc0, 0x90};

bool g_active     = false;
bool g_any_height = false;
// (reescalado-vivo) The high byte of the least-height compare's immediate Install wrote (cmp dword [rax+4], imm32;
// setae al: an unsigned compare of the height's float bits), and its value (0x43 for 360.0f, 0x44 for 720.0f).
uint8_t* g_least_high = nullptr;
uint8_t  g_least_on   = 0;
bool     g_game_upscaler = true;

} // namespace

bool Active() {
	return g_active;
}

bool AnyHeight() {
	return g_any_height;
}

// (reescalado-vivo) Ghidra (01.007.000): SuperResolution::IsEnabled FUN_00a53700 is asked for every render job, every
// frame (FUN_009e8630: its upscaler FUN_00a52eb0, else the TAA FUN_009e8800; FUN_009eda80: the jitter's scale;
// FUN_009e4970: its mip bias), so the compare's value Install already patched decides it at the next job. Off: the
// high byte 0x7f (0x7fb40000 / 0x7f340000, above every finite float's bits: setae false for any height): the game's
// own TAA and its plain copy to the output, as with no upscaler from the launcher. One byte: a single store.
bool SetGameUpscaler(bool on) {
	if (g_least_high == nullptr) return false;
	const uint8_t value = on ? g_least_on : uint8_t {0x7f};
	if (*g_least_high != value) {
#if defined(_WIN32)
		DWORD old = 0;
		if (VirtualProtect(g_least_high, 1, PAGE_EXECUTE_READWRITE, &old) == 0) return false;
		*reinterpret_cast<volatile uint8_t*>(g_least_high) = value;
		DWORD ignored = 0;
		(void)VirtualProtect(g_least_high, 1, old, &ignored);
		(void)FlushInstructionCache(GetCurrentProcess(), g_least_high, 1);
#else
		*reinterpret_cast<volatile uint8_t*>(g_least_high) = value;
#endif
	}
	g_game_upscaler = on;
	return true;
}

bool GameUpscalerOn() {
	return g_game_upscaler;
}

void Install(Program* program) {
	const char* upscaler = std::getenv("KYTY_UPSCALER");
	const std::string_view kind = upscaler != nullptr ? std::string_view(upscaler) : std::string_view();
	if ((kind != "dlss" && kind != "xess" && kind != "fsr" && kind != "fsr4") || program == nullptr ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin")
		return;
	// (The device exists by now: without DLSS on it, the game's own TAA rather than a stretch without anti-aliasing.)
	if (!Libs::Graphics::FrameGen::UpscalerReady()) {
		if (kind == "dlss")
			std::printf("Demon's Souls super resolution: DLSS is not available here (an NVIDIA RTX GPU and NVIDIA's Streamline "
			            "runtime); the game's own TAA kept\n");
		else if (kind == "fsr4")
			std::printf("Demon's Souls super resolution: AMD FSR 4 is not available here (the INT8/DOT4 GPU features or "
			            "fsr4_shaders next to the emulator; see the FSR 4 lines above); the game's own TAA kept\n");
		else
			std::printf("Demon's Souls super resolution: %s is not available here (its DLL next to the emulator); the game's "
			            "own TAA kept\n", kind == "xess" ? "XeSS" : "FSR 3.1");
		return;
	}
	const auto site = GuestCode::FindUnique(*program, GuestCode::Pattern(CreateCheck));
	if (!site) {
		std::printf("Demon's Souls super resolution: this build has no PS5 Pro path (01.007.000 has); the game's own TAA kept\n");
		return;
	}
	// Installation occurs before module initializers or guest threads run; program memory is writable to the host.
	std::memcpy(reinterpret_cast<void*>(*site), Taken, sizeof(Taken));
	g_active = true;
	if (const auto enabled = GuestCode::FindUnique(*program, GuestCode::Pattern(EnabledCheck)); enabled) {
		// (KYTY_OUTPUT_HEIGHT below 2160: 360 for every upscaler, DemonsSoulsRenderSize::LeastRenderHeight.)
		const bool from360 = DemonsSoulsRenderSize::LeastRenderHeight() == 360;
		std::memcpy(reinterpret_cast<void*>(*enabled + 15), from360 ? AnyHeight360Bytes : AnyHeightBytes, sizeof(AnyHeightBytes));
		g_least_high = reinterpret_cast<uint8_t*>(*enabled + 15 + 6);
		g_least_on   = (from360 ? AnyHeight360Bytes : AnyHeightBytes)[6];
		if (kind == "fsr4") std::printf("Demon's Souls super resolution: FSR 4 takes a 3D of 360 lines and more (720 for the others)\n");
		else if (from360) std::printf("Demon's Souls super resolution: a 3D of 360 lines and more (KYTY_OUTPUT_HEIGHT below 2160)\n");
		g_any_height = true;
	} else {
		std::printf("Demon's Souls super resolution: its 1080 least render height check not found; 1080 at least\n");
	}
	std::printf("Demon's Souls super resolution: the PS5 Pro path (display mode 5, its upscaler in place of the TAA) is on\n");
	// (reescalado-vivo) KYTY_UPSCALER_INICIO=nativo (the launcher's "sin reescalador" with every upscaler ready,
	// ds-settings.cpp): the path stays installed, the game's TAA from the first frame; the menu turns an upscaler on live.
	if (const char* start = std::getenv("KYTY_UPSCALER_INICIO"); start != nullptr && std::strcmp(start, "nativo") == 0) {
		const bool off = SetGameUpscaler(false);
		std::printf("[reescalado-vivo] inicio sin reescalador: %s\n",
		            off ? "TAA del juego (ruta PS5 Pro instalada; el menu cambia el reescalador en vivo)"
		                : "no se pudo (sin la comparacion de altura): reescalador del juego");
	}
	std::fflush(stdout);
}

} // namespace Loader::DemonsSoulsSuperResolution
