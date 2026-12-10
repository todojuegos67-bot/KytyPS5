#include "loader/demonsSoulsRenderSize.h"
#include "loader/demonsSoulsSuperResolution.h"

#include "graphics/host_gpu/hostMemory.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "loader/elf.h"
#include "loader/guestCode.h"
#include "loader/runtimeLinker.h"
#include "local/local-platform.h"
#include "kernel/memory.h" // (menu-nativo-ui) SetRenderHeightLive
#include "local/res-vivo-gc.h" // (reescalado-vivo 3) los RT del tamano viejo, liberados tras el cambio

namespace RnSombras {
void CambioResolucion(); // (sombras19) native/rn-sombras.cpp: las sombras nativas revalidan y vacian sus caches
} // namespace RnSombras
#include "graphics/guest_gpu/superResolution.h" // (pantalla-vivo) el tamano de salida del contexto PSML

#include "common/virtualMemory.h" // (pantalla-vivo) Protect / FlushInstructionCache

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Loader::DemonsSoulsRenderSize {
namespace {

bool Readable(uint64_t address, uint64_t size) {
	return Libs::Graphics::HostMemoryRangeIsReadable(address, size);
}

bool HoldsPair(uint64_t address, uint32_t width, uint32_t height) {
	uint32_t pair[2] {};
	if (!Readable(address, sizeof(pair))) return false;
	std::memcpy(pair, reinterpret_cast<const void*>(address), sizeof(pair));
	return pair[0] == width && pair[1] == height;
}

// The one address of a mode's render size the mode cases (`pattern`) load (both cases load the same constant).
std::optional<uint64_t> FindRenderConstant(const Program& program, std::string_view pattern, uint32_t width,
                                           uint32_t height) {
	std::vector<uint64_t> constants;
	for (const auto site: GuestCode::Find(program, GuestCode::Pattern(pattern), 64)) {
		int32_t output_displacement = 0, render_displacement = 0;
		std::memcpy(&output_displacement, reinterpret_cast<const void*>(site + 4), sizeof(int32_t));
		std::memcpy(&render_displacement, reinterpret_cast<const void*>(site + 12), sizeof(int32_t));
		const uint64_t output = site + 8 + static_cast<int64_t>(output_displacement);
		const uint64_t render = site + 16 + static_cast<int64_t>(render_displacement);
		if (HoldsPair(output, OutputWidth, OutputHeight) && HoldsPair(render, width, height) &&
		    std::find(constants.begin(), constants.end(), render) == constants.end())
			constants.push_back(render);
	}
	return constants.size() == 1 ? std::optional(constants[0]) : std::nullopt;
}

// The one place `bytes` is in the program's loaded segments.
std::optional<uint64_t> FindUniqueData(const Program& program, std::span<const uint8_t> bytes) {
	const auto* elf = program.elf.get();
	if (elf == nullptr || elf->GetEhdr() == nullptr || elf->GetPhdr() == nullptr) return std::nullopt;
	std::vector<uint64_t> found;
	const auto*           phdr = elf->GetPhdr();
	for (size_t i = 0; i < elf->GetEhdr()->e_phnum && found.size() < 2; i++) {
		if (phdr[i].p_type != PT_LOAD || phdr[i].p_filesz < bytes.size()) continue;
		const auto address = program.base_vaddr + phdr[i].p_vaddr;
		if (!Readable(address, phdr[i].p_filesz)) continue;
		const auto* begin = reinterpret_cast<const uint8_t*>(address);
		const auto* end   = begin + phdr[i].p_filesz;
		for (const auto* at = std::search(begin, end, bytes.begin(), bytes.end()); at != end && found.size() < 2;
		     at             = std::search(at + 1, end, bytes.begin(), bytes.end()))
			found.push_back(reinterpret_cast<uint64_t>(at));
	}
	return found.size() == 1 ? std::optional(found[0]) : std::nullopt;
}

double   g_wide_aspect = 0.0; // the aspect KYTY_RENDER_ASPECT installed (0: 16:9)
uint32_t g_wide_output = 0;   // the output's width InstallWideOutput set (0: the game's 3840)
uint32_t g_game_output_width = 0, g_game_output_height = 0; // InstallOutputSize's (0: the game's 3840x2160)
Size     g_render {};         // the 3D's size InstallRenderSize left (for the "Resolution:" line)

// The RIP-relative target of the disp32 at `site` + `at`, the instruction `length` bytes long.
uint64_t RipTarget(uint64_t site, uint32_t at, uint32_t length) {
	int32_t displacement = 0;
	std::memcpy(&displacement, reinterpret_cast<const void*>(site + at), sizeof(displacement));
	return site + length + static_cast<int64_t>(displacement);
}

// The wide output (WideOutputWidth) for display mode 5 (`mode`), where 01.007.000 has its places (false, nothing
// changed, when one is not found):
// - the output pair its cases load, `width` x 2160. Display mode 4's (Cinematic: its 3D and output, natively) is the same
//   constant: its two loads are moved to the same 3840x2160 in the mode 3 preset (CinematicSource), Cinematic kept as
//   it is (rendered at 5120x2160 natively the game ran out of its memory pools and stopped);
// - the upscaler's context (SuperResolution::InitContext's 3840, 2160);
// - the fixed 3840x2160 the video settings' three record builders store, which sizes the upscaler's image and the
//   processing after it: each mode's own output instead (rcx = xmm1 in the setter and the constructor, rdx = r10 << 32
//   | r9 in the size query);
// - the mode's entry of the output width table.
bool InstallWideOutput(const Program& program, int mode, uint32_t width) {
	std::vector<uint64_t> outputs; // (the setter's and the constructor's mode 5 cases load the same pair)
	for (const auto site: GuestCode::Find(program, GuestCode::Pattern(TrinityCase), 8)) {
		const uint64_t output = RipTarget(site, 4, 8);
		if (HoldsPair(output, OutputWidth, OutputHeight) && std::find(outputs.begin(), outputs.end(), output) == outputs.end())
			outputs.push_back(output);
	}
	if (outputs.size() != 1) return false;
	std::vector<uint64_t> cinematic;
	for (const auto site: GuestCode::Find(program, GuestCode::Pattern(CinematicCase), 8))
		if (RipTarget(site, 4, 8) == outputs[0]) cinematic.push_back(site);
	const auto preset   = FindUniqueData(program, std::span(reinterpret_cast<const uint8_t*>(CinematicSource), sizeof(CinematicSource)));
	const auto contexts = GuestCode::Find(program, GuestCode::Pattern(UpscalerContext), 2);
	const auto setter   = GuestCode::Find(program, GuestCode::Pattern(SetterFixedPair), 2);
	const auto builder  = GuestCode::Find(program, GuestCode::Pattern(ConstructorFixedPair), 2);
	const auto query    = GuestCode::Find(program, GuestCode::Pattern(QueryFixedPair), 2);
	const auto widths   = FindUniqueData(program, std::span(reinterpret_cast<const uint8_t*>(OutputWidths), sizeof(OutputWidths)));
	if (cinematic.size() != 2 || !preset || contexts.size() != 1 || setter.size() != 1 || builder.size() != 1 ||
	    query.size() != 1 || !widths)
		return false;
	// (The 3840x2160 after the preset's 0x80ffffff and 2560x1440; nothing writes the preset.)
	const uint64_t source = *preset + 12;
	for (const auto site: cinematic) {
		const auto displacement = static_cast<int32_t>(static_cast<int64_t>(source) - static_cast<int64_t>(site + 8));
		std::memcpy(reinterpret_cast<void*>(site + 4), &displacement, sizeof(displacement));
	}
	const uint32_t pair[2] {width, OutputHeight};
	std::memcpy(reinterpret_cast<void*>(outputs[0]), pair, sizeof(pair));
	std::memcpy(reinterpret_cast<void*>(contexts[0] + 1), &width, sizeof(width));
	// vmovq rcx, xmm1; nop dword [rax + rax] (10 bytes, as the mov rcx, imm64 they replace).
	constexpr uint8_t from_xmm1[10] {0xc4, 0xe1, 0xf9, 0x7e, 0xc9, 0x0f, 0x1f, 0x44, 0x00, 0x00};
	std::memcpy(reinterpret_cast<void*>(setter[0] + 4), from_xmm1, sizeof(from_xmm1));
	std::memcpy(reinterpret_cast<void*>(builder[0] + 7), from_xmm1, sizeof(from_xmm1));
	// mov edx, r10d; shl rdx, 32; or rdx, r9 (10 bytes, as the mov rdx, imm64).
	constexpr uint8_t from_query[10] {0x44, 0x89, 0xd2, 0x48, 0xc1, 0xe2, 0x20, 0x4c, 0x09, 0xca};
	std::memcpy(reinterpret_cast<void*>(query[0] + 3), from_query, sizeof(from_query));
	std::memcpy(reinterpret_cast<void*>(*widths + mode * sizeof(uint32_t)), &width, sizeof(width));
	return true;
}

// The save's graphics mode read: call (read int); mov r13d, [rbp - 0x218]; mov rdi, r12; call; xor eax, eax;
// cmp r13d, 1; mov edi, 4; mov [r15 + 0x64], r13d.
constexpr std::string_view SavedModeRead =
    "e8 ?? ?? ?? ?? 44 8b ad e8 fd ff ff 4c 89 e7 e8 ?? ?? ?? ?? 31 c0 41 83 fd 01 bf 04 00 00 00 45 89 6f 64";
// The default from the system's game preset: mov r12d, 2; call IsTrinity; test al, al; jne store; mov eax, [rbp-0x54];
// test; je; xor r12d, r12d; cmp eax, 1; setne r12b; store: mov [r14 + 0x64], r12d.
constexpr std::string_view PresetMode =
    "41 bc 02 00 00 00 e8 ?? ?? ?? ?? 84 c0 75 11 8b 45 ac 85 c0 74 1a 45 31 e4 83 f8 01 41 0f 95 c4 45 89 66 64";

} // namespace

void InstallForcedMode(Program* program) {
	const char* setting = std::getenv("KYTY_DS_FORCE_MODE");
	if (setting == nullptr || *setting == 0 || program == nullptr || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    program->file_name.filename() != "eboot.bin")
		return;
	const std::string_view name(setting);
	uint32_t               value = 0;
	if (name == "cinematic") {
		value = 1;
	} else if (name != "performance") {
		std::printf("Demon's Souls mode: KYTY_DS_FORCE_MODE=%s is not cinematic or performance; the game's choice kept\n",
		            setting);
		return;
	}
	const auto saved  = GuestCode::FindUnique(*program, GuestCode::Pattern(SavedModeRead));
	const auto preset = GuestCode::FindUnique(*program, GuestCode::Pattern(PresetMode));
	if (!saved || !preset) {
		std::printf("Demon's Souls mode: the graphics mode's boot reads of a known build not found; the game's choice kept\n");
		return;
	}
	// mov r13d, value; nop (the 7-byte load from the save).
	uint8_t from_save[7] {0x41, 0xbd, 0, 0, 0, 0, 0x90};
	std::memcpy(from_save + 2, &value, sizeof(value));
	std::memcpy(reinterpret_cast<void*>(*saved + 5), from_save, sizeof(from_save));
	// mov r12d, value; jmp store (over the preset's mapping).
	uint8_t from_preset[8] {0x41, 0xbc, 0, 0, 0, 0, 0xeb, 0x18};
	std::memcpy(from_preset + 2, &value, sizeof(value));
	std::memcpy(reinterpret_cast<void*>(*preset), from_preset, sizeof(from_preset));
	const char* ratio = std::getenv("KYTY_UPSCALE_RATIO");
	std::printf("Demon's Souls mode: the game starts in its %s mode (KYTY_DS_FORCE_MODE; still changeable in its options)%s\n",
	            value == 1 ? "cinematic" : "performance",
	            value == 1 && (ratio == nullptr || *ratio == 0) ? ", native 3840x2160" : "");
}

// KYTY_DS_SIXTY_STEP (default on, =0 the game's): the per-mode render setter (01.007.000 eboot 0x90090b3a0) reads a
// frame rate {59.94, 59.94, 29.97, 19.98} (render setup +0x28: the time step 1/rate, eboot 0x900b280e0, that the logo,
// menus, movies and cutscene sequencers advance by each frame) and a flip rate {0, 0, 1, 2} (sceVideoOutSetFlipRate)
// by mode. On the emulator's virtual vblank the flips stay at 60, so Cinematic's 1/30 step ran them twice too fast:
// every mode gets the performance mode's 59.94 and flip rate 0 (Cinematic keeps its 4K picture).
void InstallSixtyStep(Program* program) {
	const char* setting = std::getenv("KYTY_DS_SIXTY_STEP");
	if ((setting != nullptr && std::strcmp(setting, "0") == 0) || program == nullptr ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin")
		return;
	const auto site = GuestCode::FindUnique(
	    *program, GuestCode::Pattern("48 8d 0d ?? ?? ?? ?? c5 fa 10 04 81 48 8d 0d ?? ?? ?? ?? 8b 34 81 c5 fa 11 47 28"));
	if (!site) {
		std::printf("Demon's Souls step: the render setter of a known build not found; the game's step kept\n");
		return;
	}
	const uint64_t rates_at = RipTarget(*site, 3, 7);
	const uint64_t flips_at = RipTarget(*site, 15, 19);
	float          rates[4] {};
	int32_t        flips[4] {};
	if (!Readable(rates_at, sizeof(rates)) || !Readable(flips_at, sizeof(flips))) {
		std::printf("Demon's Souls step: the mode tables are not readable; the game's step kept\n");
		return;
	}
	std::memcpy(rates, reinterpret_cast<const void*>(rates_at), sizeof(rates));
	std::memcpy(flips, reinterpret_cast<const void*>(flips_at), sizeof(flips));
	if (rates[0] < 59.0f || rates[0] > 60.5f || flips[0] != 0 || flips[2] != 1) {
		std::printf("Demon's Souls step: unexpected mode tables (%.2f, flip %d/%d); the game's step kept\n",
		            static_cast<double>(rates[0]), flips[0], flips[2]);
		return;
	}
	for (int i = 1; i < 4; i++) {
		rates[i] = rates[0];
		flips[i] = 0;
	}
	std::memcpy(reinterpret_cast<void*>(rates_at), rates, sizeof(rates));
	std::memcpy(reinterpret_cast<void*>(flips_at), flips, sizeof(flips));
	std::printf("Demon's Souls step: every graphics mode at the 59.94 fps step and flip rate 0 (Cinematic's 1/30 step "
	            "and 30 fps flips off; KYTY_DS_SIXTY_STEP=0: the game's)\n");
}

double WideAspect() {
	return g_wide_aspect;
}

uint32_t WideOutputWidth() {
	return g_wide_output;
}

uint32_t GameOutputWidth() {
	return g_game_output_width;
}

uint32_t GameOutputHeight() {
	return g_game_output_height;
}

static void InstallRenderSize(Program* program) {
	const char* setting = std::getenv("KYTY_RENDER_HEIGHT");
	const char* wide    = std::getenv("KYTY_RENDER_ASPECT");
	const char* ratio_s = std::getenv("KYTY_UPSCALE_RATIO");
	const bool  by_ratio = (setting == nullptr || *setting == 0) && ratio_s != nullptr && *ratio_s != 0;
	if (((setting == nullptr || *setting == 0) && !by_ratio && (wide == nullptr || *wide == 0)) || program == nullptr ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin")
		return;
	// (The game's super resolution path: display mode 5 is the performance mode, loader/demonsSoulsSuperResolution.h.)
	const bool     trinity     = DemonsSoulsSuperResolution::Active();
	const uint32_t game_width  = trinity ? TrinityWidth : RenderWidth;
	const uint32_t game_height = trinity ? TrinityHeight : RenderHeight;
	const int      mode        = trinity ? TrinityMode : PerformanceMode;
	g_render                   = {game_width, game_height};
	auto requested = setting != nullptr && *setting != 0 ? static_cast<uint32_t>(std::strtoul(setting, nullptr, 10))
	                                                     : game_height;
	// KYTY_UPSCALE_RATIO=<1..4> (the launcher's DLSS/FSR/XeSS presets: DLAA 1.0, Quality 1.5, Balanced 1.72,
	// Performance 2.0, Ultra Performance 3.0) with no KYTY_RENDER_HEIGHT: the render height is the monitor's own height
	// (the primary display's current mode; KYTY_DISPLAY_HEIGHT=<n> overrides it) over the ratio, so the 3D renders at
	// what the preset means for that monitor. The game's upscaler output stays 3840x2160 (its frame after it, the HUD
	// and the composite are made for it), the presenter scales that to the window; within 720-2160.
	if (by_ratio) {
		const double ratio   = std::strtod(ratio_s, nullptr);
		const char*  forced  = std::getenv("KYTY_DISPLAY_HEIGHT");
		uint32_t     display = forced != nullptr && *forced != 0 ? static_cast<uint32_t>(std::strtoul(forced, nullptr, 10))
		                                                         : LocalPlatform::DisplayHeight(nullptr);
		// (KYTY_OUTPUT_HEIGHT: the 3D at the chosen output's height over the ratio, whatever the monitor.)
		if (RequestedOutputHeight() != 0) display = RequestedOutputHeight();
		if (display == 0) display = OutputHeight;
		if (ratio >= 1.0 && ratio <= 4.0) {
			const auto height = static_cast<uint32_t>(std::lround(display / ratio));
			requested         = std::clamp<uint32_t>(height, LeastRenderHeight(), OutputHeight);
			g_lod_render_height  = requested;
			g_lod_display_height = display;
			std::printf("Demon's Souls render size: KYTY_UPSCALE_RATIO=%s on a %u high display: %u%s\n", ratio_s, display,
			            requested, requested != height ? (LeastRenderHeight() == 360 ? " (360-2160)" : " (720-2160)") : "");
		} else {
			std::printf("Demon's Souls render size: KYTY_UPSCALE_RATIO=%s is not 1-4; ignored\n", ratio_s);
		}
	}
	// KYTY_RENDER_ASPECT=auto: the primary display's own aspect (its current mode's width over its height); within 2% of
	// 16:9 (or the display not known) as with no aspect at all, wider than 48:9 at 48:9.
	const bool by_display = wide != nullptr && std::strcmp(wide, "auto") == 0;
	double     detected   = 0.0;
	if (by_display) {
		const uint32_t display_w = LocalPlatform::DisplayWidth(nullptr), display_h = LocalPlatform::DisplayHeight(nullptr);
		const double   display_a = display_h != 0 ? static_cast<double>(display_w) / display_h : 0.0;
		if (display_w == 0 || display_h == 0 || std::fabs(display_a / GameAspect - 1.0) < 0.02 || display_a < GameAspect) {
			std::printf("Demon's Souls render size: KYTY_RENDER_ASPECT=auto on a %ux%u display: 16:9 kept\n", display_w,
			            display_h);
		} else {
			detected = std::min(display_a, WidestAspect);
			std::printf("Demon's Souls render size: KYTY_RENDER_ASPECT=auto on a %ux%u display: aspect %.3f%s\n", display_w,
			            display_h, detected, display_a > WidestAspect ? " (at most 48:9)" : "");
		}
		if (detected == 0.0 && (setting == nullptr || *setting == 0) && !by_ratio) return;
	}
	const auto aspect    = by_display ? detected : wide != nullptr && *wide != 0 ? ParseAspect(wide) : 0.0;
	if (!by_display && wide != nullptr && *wide != 0 && aspect == 0.0)
		std::printf("Demon's Souls render size: KYTY_RENDER_ASPECT=%s is not wider than 16:9 and at most 48:9; 16:9 kept\n",
		            wide);
	if (trinity && !DemonsSoulsSuperResolution::AnyHeight() && requested >= 720 && requested < SuperResolutionLeastHeight) {
		std::printf("Demon's Souls render size: KYTY_RENDER_HEIGHT=%u is below the game's super resolution (1080 at "
		            "least); 1080 instead\n",
		            requested);
		requested = SuperResolutionLeastHeight;
	}
	// The Cinematic mode (display mode 4: 3840x2160 natively, no upscaler) with KYTY_UPSCALE_RATIO: its config asks for
	// display mode 5 as the performance mode's does (loader/gameArgs.cpp), so it renders at this same size (within
	// the same 1080 least / 720 and render target memory limits) and goes through the upscaler.
	const auto cinematic_note = [&](uint32_t width, uint32_t height) {
		if (trinity && by_ratio)
			std::printf("Demon's Souls render size: cinematic mode renders %ux%u instead of %ux%u (output %ux%u, through the "
			            "upscaler)\n",
			            width, height, OutputWidth, OutputHeight, g_wide_output != 0 ? g_wide_output : OutputWidth,
			            OutputHeight);
	};
	if (requested == game_height && aspect == 0.0) {
		cinematic_note(game_width, game_height);
		return;
	}
	auto size = RenderSizeFor(requested, aspect != 0.0 ? aspect : GameAspect);
	if (const auto most = MaxRenderHeight(aspect != 0.0 ? aspect : GameAspect); size.height > most) {
		const auto lower = RenderSizeFor(most, aspect != 0.0 ? aspect : GameAspect);
		std::printf("Demon's Souls render size: %ux%u does not fit the game's render target memory (made for 3840x2160: "
		            "a red or broken picture, or a crash); %ux%u instead\n",
		            size.width, size.height, lower.width, lower.height);
		size = lower;
	}
	// The super resolution path with a wider aspect: the upscaler makes the wide output (WideOutputWidth), at most
	// MaxWideOutputWidth wide (32:9's 7680x2160 is no size the game's memory was made for: 5120x2160 at 21:9 is the
	// widest seen working); a wider aspect is squeezed into it and widened by the presenter. The 3D is then no wider
	// than that output (an upscaler's input wider than its output: 32:9's 5376x1512).
	const char* wide_output   = std::getenv("KYTY_WIDE_OUTPUT");
	const bool  wants_wide    = trinity && aspect != 0.0 && (wide_output == nullptr || std::strcmp(wide_output, "0") != 0);
	const auto  natural_width = wants_wide ? RenderSizeFor(OutputHeight, aspect).width : 0u;
	const auto  output_width  = std::min(natural_width, MaxWideOutputWidth);
	if (wants_wide && natural_width > output_width) {
		std::printf("Demon's Souls render size: the wide output %ux%u is wider than %u; %ux%u instead (the presenter widens "
		            "it to the aspect)\n",
		            natural_width, OutputHeight, MaxWideOutputWidth, output_width, OutputHeight);
		if (size.width > output_width) {
			auto narrower = size;
			while (narrower.height > LeastRenderHeight() && narrower.width > output_width)
				narrower = RenderSizeFor(narrower.height - 8, aspect);
			std::printf("Demon's Souls render size: %ux%u is wider than the %u wide output; %ux%u instead\n", size.width,
			            size.height, output_width, narrower.width, narrower.height);
			size = narrower;
			if (g_lod_render_height != 0) g_lod_render_height = size.height;
		}
	}
	if (size.height == 0) {
		std::printf("Demon's Souls render size: KYTY_RENDER_HEIGHT=%s is not 720-2160; the game's %ux%u kept\n", setting,
		            game_width, game_height);
		return;
	}
	auto constant = FindRenderConstant(*program, trinity ? TrinityCase : ModeCase, game_width, game_height);
	if (!constant && !trinity) constant = FindRenderConstant(*program, ModeCaseDuplicated, game_width, game_height);
	const auto widths   = FindUniqueData(*program, std::span(reinterpret_cast<const uint8_t*>(ModeWidths), sizeof(ModeWidths)));
	const auto heights  = FindUniqueData(*program, std::span(reinterpret_cast<const uint8_t*>(ModeHeights), sizeof(ModeHeights)));
	// (The render setup's 16:9: the one such store in the code.)
	std::optional<uint64_t> aspect_store;
	if (aspect != 0.0) {
		const auto sites = GuestCode::Find(*program, GuestCode::Pattern(AspectStore), 2);
		if (sites.size() == 1) aspect_store = sites[0];
	}
	if (!constant || !widths || !heights || (aspect != 0.0 && !aspect_store)) {
		std::printf("Demon's Souls render size: the video settings of a known build not found; the game's %ux%u kept\n",
		            game_width, game_height);
		return;
	}
	// Installation occurs before module initializers or guest threads run; program memory is writable to the host.
	const uint32_t pair[2] {size.width, size.height};
	std::memcpy(reinterpret_cast<void*>(*constant), pair, sizeof(pair));
	std::memcpy(reinterpret_cast<void*>(*widths + mode * sizeof(uint32_t)), &size.width, sizeof(uint32_t));
	std::memcpy(reinterpret_cast<void*>(*heights + mode * sizeof(uint32_t)), &size.height, sizeof(uint32_t));
	if (aspect_store) {
		// The projection's aspect: the render size's own, as the game's 2560x1440 has 16/9.
		const float value = static_cast<float>(static_cast<double>(size.width) / size.height);
		std::memcpy(reinterpret_cast<void*>(*aspect_store + 3), &value, sizeof(value));
		g_wide_aspect = value;
	}
	if (wants_wide) {
		if (InstallWideOutput(*program, mode, output_width)) {
			g_wide_output = output_width;
		} else {
			std::printf("Demon's Souls render size: the wide output's settings of a known build not found; the 3D squeezed "
			            "into the 3840x2160 output\n");
		}
	}
	g_render = size;
	std::printf("Demon's Souls render size: performance mode renders %ux%u instead of %ux%u (output %ux%u)%s\n", size.width,
	            size.height, game_width, game_height, g_wide_output != 0 ? g_wide_output : OutputWidth, OutputHeight,
	            g_wide_output != 0 ? ", its projection and the output as wide" : aspect_store ? ", its projection as wide" : "");
	cinematic_note(size.width, size.height);
}

// KYTY_OUTPUT_HEIGHT below 2160 with the PS5 Pro path: the game's frame after its upscaler at that size (16:9), in the
// places 01.007.000 sizes it (DemonsSoulsRenderSize.h): SuperResolution::InitContext's 3840, 2160 and the fixed
// 3840x2160 the video settings' setter, constructor and size query store in every mode's record (the size of the
// upscaler's image and of the processing after it). The record's output - the interface layer and the flip image,
// laid out for 3840x2160 - is kept: the game's composite scales the smaller frame into it (as the PS5's own 1440 3D).
// (pantalla-vivo 3) KYTY_PANTALLA_VIVO=1: what the game makes ONCE is made at the largest output the live menu offers
// (the display's height, at most 2160), the size in use stays the launcher's. [Ghidra 01.007.000]
// - SuperResolution::InitContext FUN_00a528c0(ctx, 3840, 2160) from FUN_00a521a0 <- FUN_009e49c0 (once): its immediates
//   at the maximum; the PSML packets and the mip bias take the size in use from g_output_live (libPsml.cpp).
// - FUN_0090ab90(renderer, desc) fills the render target descriptor: desc[1..2] the 3D, desc[3..4] the fixed pair (the
//   query's immediate), desc[5..6] the mode's output. Its callers: FUN_009fe5b0 and FUN_0097cdb0 (every frame / every
//   mode change) and the two constructors that keep what they make: FUN_00bd0eb0 (call at 0xbd0f9f; desc[1..4] / 4 ->
//   FUN_0091d370 + FUN_0091d090 in the pool _DAT_02f0acf8 -> this[0x48], this[0x49]) and FUN_00dedb80 (call at
//   0xdedc59; FUN_0091d090 -> this[0x498]). Only those two calls see the maximum in desc[3..4] (hook on FUN_0090ab90 by
//   its return address); the per-frame callers see the size in use, as the four renderer targets FUN_0090c430 remakes.
static uint32_t g_max_output_width = 0, g_max_output_height = 0;
namespace PantallaMax {
#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif
constexpr uint64_t kEb = 0x900000000ull, kQuery = 0x90ab90, kRetBloom = 0xbd0f9f + 5, kRetFull = 0xdedc59 + 5;
using Fn = void(KYTY_SYSV_ABI*)(uint64_t, uint32_t*);
static Fn                    g_original = nullptr;
static std::atomic<uint32_t> g_hits {0};
// The prologue's first 12 bytes (mov r8d,[rdi+0x3c]; mov edx,[rdi+0x40]; xor eax,eax; dec r8d): no RIP-relative, no
// jump; the trampoline returns to 0x90ab9c through r11 (rax already holds the function's 0 there).
constexpr uint8_t kPrologue[12] {0x44, 0x8b, 0x47, 0x3c, 0x8b, 0x57, 0x40, 0x31, 0xc0, 0x41, 0xff, 0xc8};
static KYTY_SYSV_ABI void Hook(uint64_t renderer, uint32_t* desc) {
	g_original(renderer, desc);
	const auto ret = reinterpret_cast<uint64_t>(__builtin_return_address(0));
	if ((ret == kEb + kRetBloom || ret == kEb + kRetFull) && desc != nullptr && g_max_output_height != 0) {
		desc[3] = g_max_output_width, desc[4] = g_max_output_height;
		g_hits.fetch_add(1, std::memory_order_relaxed);
		std::printf("[pantalla-vivo] %s crea sus render targets a la salida maxima %ux%u (una vez)\n",
		            ret == kEb + kRetBloom ? "FUN_00bd0eb0 (1/4, this[0x48]/[0x49])" : "FUN_00dedb80 (this[0x498])",
		            g_max_output_width, g_max_output_height);
		std::fflush(stdout);
	}
}
static bool Install() {
	namespace VM = Common::VirtualMemory;
	auto* site = reinterpret_cast<uint8_t*>(kEb + kQuery);
	const auto* b = reinterpret_cast<const uint8_t*>(kEb + 0xbd0f9f);
	const auto* f = reinterpret_cast<const uint8_t*>(kEb + 0xdedc59);
	const auto  target = [](const uint8_t* call) {
		int32_t rel = 0;
		std::memcpy(&rel, call + 1, 4);
		return reinterpret_cast<uint64_t>(call) + 5 + static_cast<int64_t>(rel);
	};
	if (std::memcmp(site, kPrologue, sizeof(kPrologue)) != 0 || b[0] != 0xe8 || f[0] != 0xe8 || target(b) != kEb + kQuery ||
	    target(f) != kEb + kQuery)
		return false;
	const uint64_t t = VM::Alloc(0, 64, VM::Mode::ExecuteReadWrite);
	if (t == 0) return false;
	auto*          tr   = reinterpret_cast<uint8_t*>(t);
	const uint64_t back = kEb + kQuery + sizeof(kPrologue);
	std::memcpy(tr, kPrologue, sizeof(kPrologue));
	tr[12] = 0x49, tr[13] = 0xbb; // movabs r11, back; jmp r11
	std::memcpy(tr + 14, &back, 8);
	tr[22] = 0x41, tr[23] = 0xff, tr[24] = 0xe3;
	(void)VM::FlushInstructionCache(t, 64);
	g_original = reinterpret_cast<Fn>(t);
	uint8_t        patch[12];
	const uint64_t dest = reinterpret_cast<uint64_t>(&Hook);
	patch[0] = 0x48, patch[1] = 0xb8; // movabs rax, Hook; jmp rax
	std::memcpy(patch + 2, &dest, 8);
	patch[10] = 0xff, patch[11] = 0xe0;
	VM::Mode old = VM::Mode::ExecuteRead;
	if (!VM::Protect(kEb + kQuery, sizeof(patch), VM::Mode::ExecuteReadWrite, &old)) return false;
	std::memcpy(site, patch, sizeof(patch));
	(void)VM::Protect(kEb + kQuery, sizeof(patch), old);
	(void)VM::FlushInstructionCache(kEb + kQuery, sizeof(patch));
	return true;
}
} // namespace PantallaMax

static bool PantallaVivoOn() {
	const char* on = std::getenv("KYTY_PANTALLA_VIVO");
	return on != nullptr && std::strcmp(on, "1") == 0;
}

static void InstallOutputSize(Program* program) {
	const uint32_t height = RequestedOutputHeight();
	const uint32_t width  = RequestedOutputWidth();
	if (height == 0 || height >= OutputHeight || !DemonsSoulsSuperResolution::Active()) return;
	const char* setting = std::getenv("KYTY_DS_GAME_OUTPUT");
	if (setting != nullptr && std::strcmp(setting, "0") == 0) {
		std::printf("Demon's Souls output: KYTY_DS_GAME_OUTPUT=0: the game's frame stays 3840x2160 (the upscaler makes "
		            "the %u lines and it is blitted up)\n",
		            height);
		return;
	}
	if (g_wide_output != 0 || g_wide_aspect != 0.0) {
		std::printf("Demon's Souls output: a wider aspect (KYTY_RENDER_ASPECT) keeps the game's own output; %ux%u not "
		            "applied\n",
		            width, height);
		return;
	}
	const auto contexts = GuestCode::Find(*program, GuestCode::Pattern(UpscalerContext), 2);
	const auto setter   = GuestCode::Find(*program, GuestCode::Pattern(SetterFixedPair), 2);
	const auto builder  = GuestCode::Find(*program, GuestCode::Pattern(ConstructorFixedPair), 2);
	const auto query    = GuestCode::Find(*program, GuestCode::Pattern(QueryFixedPair), 2);
	if (contexts.size() != 1 || setter.size() != 1 || builder.size() != 1 || query.size() != 1) {
		std::printf("Demon's Souls output: the output size's places of a known build not found; the game's frame stays "
		            "3840x2160\n");
		return;
	}
	// mov esi, width; mov edx, height (InitContext's arguments).
	// (pantalla-vivo 3) the largest the live menu offers: the display's height (its 16:9 width), at most 2160.
	uint32_t max_h = height, max_w = width;
	if (PantallaVivoOn()) {
		// (modo-grafico, 09/12) KYTY_OUTPUT_MAX_HEIGHT (the launcher with a graphics mode: 2160): the live maximum at least
		// that, so a mode chosen in game can take the upscaler's output up to 4K.
		uint32_t want_max = LocalPlatform::DisplayHeight(nullptr);
		if (const char* mx = std::getenv("KYTY_OUTPUT_MAX_HEIGHT"); mx != nullptr) want_max = std::max(want_max, static_cast<uint32_t>(std::strtoul(mx, nullptr, 10)));
		const uint32_t display_h = std::min(want_max, OutputHeight);
		if (display_h > height) {
			const uint32_t w = static_cast<uint32_t>(std::lround(display_h * 16.0 / 9.0 / 2.0)) * 2u;
			if (PantallaMax::Install()) {
				max_h = display_h, max_w = w;
				g_max_output_width = w, g_max_output_height = display_h;
				Libs::Graphics::SuperResolution::g_output_live.store(static_cast<uint64_t>(width) << 32u | height,
				                                                     std::memory_order_relaxed);
				std::printf("[pantalla-vivo] maximo en vivo %ux%u (pantalla): contexto del reescalador (FUN_00a528c0) y los RT "
				            "de FUN_00bd0eb0 / FUN_00dedb80 a ese tamano; en uso %ux%u\n",
				            w, display_h, width, height);
			} else {
				std::printf("[pantalla-vivo] FUN_0090ab90 / sus llamadas con otros bytes: maximo en vivo = la del arranque\n");
			}
		}
	}
	std::memcpy(reinterpret_cast<void*>(contexts[0] + 1), &max_w, sizeof(max_w));
	std::memcpy(reinterpret_cast<void*>(contexts[0] + 6), &max_h, sizeof(max_h));
	// The three mov r64, height << 32 | width.
	const uint64_t pair = static_cast<uint64_t>(height) << 32u | width;
	std::memcpy(reinterpret_cast<void*>(setter[0] + 6), &pair, sizeof(pair));
	std::memcpy(reinterpret_cast<void*>(builder[0] + 9), &pair, sizeof(pair));
	std::memcpy(reinterpret_cast<void*>(query[0] + 5), &pair, sizeof(pair));
	g_game_output_width  = width;
	g_game_output_height = height;
	std::printf("Demon's Souls output: the game's frame after its upscaler at %ux%u instead of 3840x2160 (its interface "
	            "and flip image stay 3840x2160; KYTY_DS_GAME_OUTPUT=0: as before)\n",
	            width, height);
}

// (menu-nativo-ui) The addresses SetRenderHeightLive writes: found before InstallRenderSize changes them.
struct Live {
	uint64_t constant = 0, widths = 0, heights = 0;
	int      mode     = 0;
	bool     found    = false;
	// (pantalla-vivo) The immediates of the game's frame-after-the-upscaler size (InstallOutputSize's places), found
	// before Install patches them: the setter's (FUN_0090a600, the record every mode change builds), the constructor's
	// and the size query's (FUN_0090ab90). 0: not found.
	uint64_t setter_imm = 0, builder_imm = 0, query_imm = 0;
};
static Live& LiveState() {
	static Live l;
	return l;
}
static void FindLive(Program* program) {
	const char* menu = std::getenv("KYTY_MENU_NATIVO");
	if (menu == nullptr || std::strcmp(menu, "1") != 0) return;
	const bool trinity = DemonsSoulsSuperResolution::Active();
	const auto w = trinity ? TrinityWidth : RenderWidth, h = trinity ? TrinityHeight : RenderHeight;
	auto       constant = FindRenderConstant(*program, trinity ? TrinityCase : ModeCase, w, h);
	if (!constant && !trinity) constant = FindRenderConstant(*program, ModeCaseDuplicated, w, h);
	const auto widths  = FindUniqueData(*program, std::span(reinterpret_cast<const uint8_t*>(ModeWidths), sizeof(ModeWidths)));
	const auto heights = FindUniqueData(*program, std::span(reinterpret_cast<const uint8_t*>(ModeHeights), sizeof(ModeHeights)));
	auto&      l       = LiveState();
	if (constant && widths && heights) l = {*constant, *widths, *heights, trinity ? TrinityMode : PerformanceMode, true};
	if (trinity) { // (pantalla-vivo)
		const auto setter  = GuestCode::Find(*program, GuestCode::Pattern(SetterFixedPair), 2);
		const auto builder = GuestCode::Find(*program, GuestCode::Pattern(ConstructorFixedPair), 2);
		const auto query   = GuestCode::Find(*program, GuestCode::Pattern(QueryFixedPair), 2);
		if (setter.size() == 1 && builder.size() == 1 && query.size() == 1)
			l.setter_imm = setter[0] + 6, l.builder_imm = builder[0] + 9, l.query_imm = query[0] + 5;
	}
	std::printf("[menu-nativo] resolucion 3D en vivo: %s; resolucion de pantalla en vivo: %s\n", l.found ? "disponible" : "no (ajustes de video de otra version)",
	            l.setter_imm != 0 ? "disponible (tamano del fotograma del juego en FUN_0090a600 / FUN_0090ab90)"
	                              : trinity ? "no (sitios de otra version)" : "no (sin la ruta del reescalador del juego)");
	std::fflush(stdout);
}

static bool LiveWrite(uint64_t at, const void* data, uint64_t size) {
	return Libs::LibKernel::Memory::NativeMemoryEnabled() ? Libs::LibKernel::Memory::NativeOffloadWrite(at, data, size)
	                                                      : Libs::LibKernel::Memory::TryWriteCpuBacking(at, data, size);
}

uint32_t RenderHeightNow() {
	if (g_render.height != 0) return g_render.height;
	return DemonsSoulsSuperResolution::Active() ? TrinityHeight : RenderHeight;
}

uint32_t RenderWidthNow() {
	if (g_render.width != 0) return g_render.width;
	return DemonsSoulsSuperResolution::Active() ? TrinityWidth : RenderWidth;
}

bool SetRenderHeightLive(uint32_t height, uint32_t width) {
	const auto& l = LiveState();
	if (!l.found) return false;
	const double aspect = g_wide_aspect != 0.0 ? g_wide_aspect : GameAspect;
	auto         size   = RenderSizeFor(height, aspect);
	if (size.height == 0) return false;
	if (const auto most = MaxRenderHeight(aspect); size.height > most) size = RenderSizeFor(most, aspect);
	if (width != 0 && size.height == height && FitsRenderTargets(Size {width, height})) size.width = width;
	const Size     before = {g_render.width != 0 ? g_render.width : (DemonsSoulsSuperResolution::Active() ? TrinityWidth : RenderWidth),
	                         RenderHeightNow()};
	const uint32_t pair[2] {size.width, size.height};
	bool ok = LiveWrite(l.constant, pair, sizeof(pair)) && LiveWrite(l.widths + l.mode * sizeof(uint32_t), &size.width, 4) &&
	          LiveWrite(l.heights + l.mode * sizeof(uint32_t), &size.height, 4);
	// [Ghidra] FUN_009fe5b0 calls FUN_0090a600(q[eboot+0x2f0a988], mode) every frame; it rebuilds when renderer+0x3c
	// differs from the mode: a mode no table has (0) makes the next frame rebuild at the current mode.
	uint64_t renderer = 0;
	if (ok && Libs::LibKernel::Memory::NativeGuardedRead(&renderer, reinterpret_cast<const void*>(0x900000000ull + 0x2f0a988ull), 8) &&
	    renderer >= 0x10000) {
		const int32_t stale = 0;
		ok = LiveWrite(renderer + 0x3c, &stale, sizeof(stale));
	} else {
		ok = false;
	}
	if (ok) {
		g_render = size;
		if (g_lod_render_height != 0) g_lod_render_height = size.height;
		ResVivoGc::Pedir(before.width, before.height, size.width, size.height); // (reescalado-vivo 3)
		// (sombras19 + sombras-ajustes) [Ghidra FUN_0090a600 -> FUN_0090c430 -> FUN_00917c30] el juego rehace sus render
		// targets en el proximo fotograma, kRTT_CascadedShadow incluido: RnSombras::CambioResolucion -> Evento(EvResolucion).
		if (before.width != size.width || before.height != size.height) ::RnSombras::CambioResolucion(); // (sombras19)
	}
	std::printf("[menu-nativo] resolucion 3D: %ux%u -> %ux%u %s\n", before.width, before.height, size.width, size.height,
	            ok ? "(el juego rehace sus render targets en el proximo fotograma)" : "NO aplicada (escritura rechazada)");
	std::fflush(stdout);
	return ok;
}

// (pantalla-vivo) Code bytes of the eboot written while the game runs (the immediates InstallOutputSize writes at boot).
static bool CodeWrite(uint64_t at, const void* data, uint64_t size) {
	namespace VM = Common::VirtualMemory;
	VM::Mode old = VM::Mode::ExecuteRead;
	if (!VM::Protect(at, size, VM::Mode::ExecuteReadWrite, &old)) return false;
	std::memcpy(reinterpret_cast<void*>(at), data, size);
	(void)VM::Protect(at, size, old);
	(void)VM::FlushInstructionCache(at, size);
	return true;
}

static uint32_t g_boot_output_height = 0; // (pantalla-vivo) the game's frame height at start (Install)
uint32_t BootOutputHeight() {
	return g_boot_output_height != 0 ? g_boot_output_height : OutputHeight;
}

const char* SetOutputSizeLive(uint32_t height) {
	// (menu-simple, 11-30, el usuario) Apagado: el menu ya no cambia la resolucion de pantalla (se cambia en el lanzador).
	// KYTY_PANTALLA_VIVO=1 solo para una prueba; sin el no se escribe nada del juego.
	if (const char* on = std::getenv("KYTY_PANTALLA_VIVO"); on == nullptr || std::strcmp(on, "1") != 0) return "apagado (KYTY_PANTALLA_VIVO)";
	const auto& l = LiveState();
	if (l.setter_imm == 0 || !l.found) return "sin los sitios del tamano de salida (otra version del juego o sin la ruta del reescalador)";
	if (g_wide_output != 0 || g_wide_aspect != 0.0) return "con un aspecto mas ancho que 16:9 la salida del juego es la suya";
	const char* off = std::getenv("KYTY_DS_GAME_OUTPUT");
	if (off != nullptr && std::strcmp(off, "0") == 0) return "KYTY_DS_GAME_OUTPUT=0: la salida del juego es 3840x2160 fija";
	// [Ghidra] What is made ONCE at start from this size and never again: SuperResolution::InitContext (FUN_00a528c0, its
	// direct memory sized by the output; only FUN_00a521a0 <- FUN_009e49c0 <- the renderer's constructor FUN_009fecc0),
	// and the objects FUN_00b93c50's constructor builds from the size query (FUN_00bd0eb0's quarter-size targets,
	// FUN_00dedb80). Below the size they were made for they still hold it; above it they would be written past: a bigger
	// frame than the one the game started with waits for the next start.
	if (height == 0 || height > BootOutputHeight()) return "mayor que el maximo (lo que el juego hizo una vez al arrancar es de ese tamano: la pantalla, o la del arranque)";
	if (height < 360) return "menor de 360";
	const uint32_t width = static_cast<uint32_t>(std::lround(height * 16.0 / 9.0 / 2.0)) * 2u;
	const uint32_t ow = g_game_output_width != 0 ? g_game_output_width : OutputWidth;
	const uint32_t oh = g_game_output_height != 0 ? g_game_output_height : OutputHeight;
	if (width == ow && height == oh) return nullptr;
	// The three mov r64, height << 32 | width (as InstallOutputSize at boot). FUN_0090a600 runs its switch only when the
	// mode changed (renderer+0x3c), which the caller's SetRenderHeightLive makes stale AFTER this: no thread runs these
	// bytes while they are written.
	const uint64_t pair = static_cast<uint64_t>(height) << 32u | width;
	if (!CodeWrite(l.setter_imm, &pair, sizeof(pair)) || !CodeWrite(l.builder_imm, &pair, sizeof(pair)) ||
	    !CodeWrite(l.query_imm, &pair, sizeof(pair)))
		return "no se pudo escribir el codigo del juego (VirtualProtect)";
	g_game_output_width  = width;
	g_game_output_height = height;
	if (g_lod_display_height != 0) g_lod_display_height = height;
	Libs::Graphics::SuperResolution::g_output_live.store(static_cast<uint64_t>(width) << 32u | height, std::memory_order_relaxed);
	ResVivoGc::Pedir(ow, oh, width, height, 1);
	std::printf("[reescalado-vivo] PANTALLA: fotograma del juego tras el reescalador %ux%u -> %ux%u (FUN_0090a600 y FUN_0090ab90; el "
	            "juego lo rehace con sus render targets en el proximo fotograma; contexto PSML a %ux%u)\n",
	            ow, oh, width, height, width, height);
	std::fflush(stdout);
	return nullptr;
}

void Install(Program* program) {
	if (program == nullptr || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    program->file_name.filename() != "eboot.bin")
		return;
	FindLive(program); // (menu-nativo-ui; nothing without KYTY_MENU_NATIVO=1)
	InstallRenderSize(program);
	InstallOutputSize(program);
	g_boot_output_height = g_max_output_height != 0 ? g_max_output_height // (pantalla-vivo 3) the hook's maximum
	                       : g_game_output_height != 0 ? g_game_output_height : OutputHeight; // (pantalla-vivo)
	// The start-up summary: what the launcher asked for and what the game, the upscaler and the swapchain make.
	const bool  trinity = DemonsSoulsSuperResolution::Active();
	const auto  render  = g_render.height != 0 ? g_render
	                                           : Size {trinity ? TrinityWidth : RenderWidth, trinity ? TrinityHeight : RenderHeight};
	const char* label   = std::getenv("KYTY_RES_UPSCALER");
	const char* kind    = std::getenv("KYTY_UPSCALER");
	std::string upscaler =
	    !trinity ? std::string("none (the game's TAA)")
	    : label != nullptr && *label != 0 ? std::string(label)
	    : kind != nullptr                 ? std::string(kind)
	                                      : std::string("the PS5 Pro path");
	const uint32_t out_w = RequestedOutputHeight() != 0 ? RequestedOutputWidth() : OutputWidth;
	const uint32_t out_h = RequestedOutputHeight() != 0 ? RequestedOutputHeight() : OutputHeight;
	const uint32_t game_w = g_game_output_width != 0 ? g_game_output_width : trinity ? OutputWidth : render.width;
	const uint32_t game_h = g_game_output_height != 0 ? g_game_output_height : trinity ? OutputHeight : render.height;
	std::printf("Resolution: output %ux%u (%s), 3D %ux%u, upscaler %s, swapchain %ux%u; the game's frame %ux%u%s\n", out_w,
	            out_h, RequestedOutputHeight() != 0 ? "launcher" : "the game's", render.width, render.height,
	            upscaler.c_str(), g_swapchain_width.load(), g_swapchain_height.load(), game_w, game_h,
	            trinity ? (g_game_output_height != 0 ? " (upscaler output)" : " (upscaler output, the game's 4K)")
	                    : " (its 3D, composited by the game)");
	std::fflush(stdout);
}

} // namespace Loader::DemonsSoulsRenderSize
