#include "loader/demonsSoulsSuperResolution.h"
#include "loader/demonsSoulsHdOutput.h"

#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "loader/guestCode.h"
#include "loader/runtimeLinker.h"
#include "local/frame-gen.h"
#include "local/fsr-native.h"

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

bool g_active = false;
bool g_hd     = false; // with the HD output (KYTY_HD_OUTPUT): a 1920x1080 output

// (Traído de todojuegos67-bot/kytyps5, GPL-2: reescalado-vivo.) SuperResolution::IsEnabled's site, found once at Install
// (after its compare points at the padding the pattern no longer matches), its least height (1080 or SetLeastHeight's)
// and whether the game's upscaler runs. Off: the padding's float is 1e30 (vucomiss: no height reaches it), so the game
// takes its own TAA from its next render job; on: the least height again. The game asks IsEnabled for every render job
// (Ghidra 01.007.000: FUN_00a53700 from FUN_009e8630 / FUN_009eda80 / FUN_009e4970), a 4-byte store switches it.
uint64_t g_enabled_site = 0;
bool     g_redirected   = false;
float    g_least        = 1080.0f;
bool     g_game_on      = true;

bool WriteGuest(uint64_t address, const void* data, size_t size, bool live) {
#if defined(_WIN32)
	if (live) {
		DWORD old = 0;
		if (VirtualProtect(reinterpret_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &old) == 0) return false;
		std::memcpy(reinterpret_cast<void*>(address), data, size);
		DWORD ignored = 0;
		(void)VirtualProtect(reinterpret_cast<void*>(address), size, old, &ignored);
		(void)FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), size);
		return true;
	}
#else
	(void)live;
#endif
	std::memcpy(reinterpret_cast<void*>(address), data, size);
	return true;
}

// The compare pointed at the padding (once), the padding's float = `value`.
bool WriteLeast(float value, bool live) {
	if (g_enabled_site == 0) return false;
	if (!WriteGuest(g_enabled_site + EnabledPadding, &value, sizeof(value), live)) return false;
	if (!g_redirected) {
		const auto displacement = static_cast<int32_t>(EnabledPadding - EnabledCompareNext);
		if (!WriteGuest(g_enabled_site + EnabledCompareDisp, &displacement, sizeof(displacement), live)) return false;
		g_redirected = true;
	}
	return true;
}

} // namespace

bool Active() {
	return g_active;
}

bool HdOutput() {
	return g_hd;
}

bool SetLeastHeight(Program* program, uint32_t height) {
	if (g_enabled_site == 0) {
		const auto site = program != nullptr ? GuestCode::FindUnique(*program, GuestCode::Pattern(EnabledCheck)) : std::nullopt;
		if (!site) return false;
		g_enabled_site = *site;
	}
	// Installation occurs before module initializers or guest threads run; program memory is writable to the host.
	g_least = static_cast<float>(height);
	return WriteLeast(g_game_on ? g_least : 1e30f, false);
}

void Install(Program* program) {
	const char* upscaler = std::getenv("KYTY_UPSCALER");
	// (FSR 3 built in, Linux: any GPU, nothing to wait for on the device.)
	bool fsr = Libs::Graphics::FsrNative::UpscalerRequested();
	if (upscaler == nullptr || (std::string_view(upscaler) != "dlss" && !fsr) || program == nullptr ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin")
		return;
	// (The device exists by now: without DLSS on it, FSR 3 built in - issue #85: DLSS asked for with FSR 3 frame
	// generation on left an RTX 2060 the game's TAA from 540 lines -, else the game's own TAA rather than a stretch.)
	if (!fsr && !Libs::Graphics::FrameGen::UpscalerReady()) {
		const char* reason = Libs::Graphics::FrameGen::UsesFsr()
		                         ? "beside AMD FSR 3 frame generation it comes through NVIDIA's Streamline, which did not "
		                           "start it (or KYTY_FSR_FG_DLSS=0)"
		                         : "it needs an NVIDIA RTX GPU and NVIDIA's DLSS runtime: Streamline on Windows, "
		                           "libkyty_dlss.so on Linux";
		if (!Libs::Graphics::FsrNative::UpscaleInsteadOfDlss()) {
			std::printf("Demon's Souls super resolution: DLSS is not available here (%s); the game's own TAA kept\n", reason);
			return;
		}
		std::printf("Demon's Souls super resolution: DLSS is not available here (%s); FSR 3 upscaling instead\n", reason);
		fsr = true;
	}
	const auto site = GuestCode::FindUnique(*program, GuestCode::Pattern(CreateCheck));
	if (!site) {
		std::printf("Demon's Souls super resolution: this build has no PS5 Pro path (01.007.000 has); the game's own TAA kept\n");
		return;
	}
	// Installation occurs before module initializers or guest threads run; program memory is writable to the host.
	std::memcpy(reinterpret_cast<void*>(*site), Taken, sizeof(Taken));
	g_active = true;
	// (Traído de kytyps5, reescalado-vivo) IsEnabled's site kept for the live switch; KYTY_UPSCALER_INICIO=nativo (the
	// launcher's "sin reescalador", the path installed anyway): the game's TAA from the first frame, the menu turns an
	// upscaler on live (SetGameUpscaler).
	if (const auto enabled = GuestCode::FindUnique(*program, GuestCode::Pattern(EnabledCheck)); enabled) g_enabled_site = *enabled;
	if (const char* start = std::getenv("KYTY_UPSCALER_INICIO"); start != nullptr && std::strcmp(start, "nativo") == 0) {
		g_game_on = false;
		std::printf("[reescalado-vivo] inicio sin reescalador: %s\n",
		            WriteLeast(1e30f, false) ? "TAA del juego (ruta PS5 Pro instalada; el menu cambia el reescalador en vivo)"
		                                     : "no se pudo (sin la comparacion de altura): reescalador del juego");
	}
	// (Its 1920x1080 output: DemonsSoulsHdOutput::Install takes the interface's part, DemonsSoulsRenderSize the sizes.)
	g_hd = DemonsSoulsHdOutput::Requested();
	std::printf("Demon's Souls super resolution: the PS5 Pro path (display mode 5, %s in place of the TAA) is on", fsr ? "FSR 3" : "DLSS");
	if (g_hd)
		std::printf(", its output %ux%u (%s)", DemonsSoulsHdOutput::UpscaledWidth(), DemonsSoulsHdOutput::UpscaledHeight(),
		            DemonsSoulsHdOutput::CustomOutputHeight() != 0 ? "KYTY_OUTPUT_HEIGHT" : "KYTY_HD_OUTPUT");
	std::printf("\n");
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2)
bool SetGameUpscaler(bool on) {
	if (!g_active) return !on;
	if (on == g_game_on) return true;
	if (!WriteLeast(on ? g_least : 1e30f, true)) return false;
	g_game_on = on;
	if (!on) Libs::Graphics::FrameGen::NoteRealUpscaler("TAA del juego (sin reescalador)", {}, {}); // (fork) [reescalador]
	return true;
}

bool GameUpscalerOn() {
	return g_active && g_game_on;
}

} // namespace Loader::DemonsSoulsSuperResolution
