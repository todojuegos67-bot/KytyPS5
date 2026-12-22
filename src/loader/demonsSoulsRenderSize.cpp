#include "loader/demonsSoulsRenderSize.h"
#include "loader/demonsSoulsHdOutput.h"
#include "loader/demonsSoulsSuperResolution.h"
#include "loader/gameArgs.h" // (cine-auto) RenderConfig_PS5_High a display mode 5

#include "graphics/host_gpu/hostMemory.h"
#include "graphics/host_gpu/renderer/cache/samplerCache.h"
#include "graphics/presentation/window.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "loader/elf.h"
#include "loader/guestCode.h"
#include "loader/runtimeLinker.h"
#include "kernel/memory.h" // (Traído de todojuegos67-bot/kytyps5, GPL-2: SetRenderHeightLive)
#include "common/virtualMemory.h" // (pantalla-vivo: SetOutputSizeLive)
#include "local/local-platform.h" // (pantalla-vivo: VRAM en el log)
#include "local/ajuste-vivo.h"    // (menu-22)
#include "local/tamano-vivo.h"
#if defined(_WIN32) && (defined(__clang__) || defined(__GNUC__))
#include "local/rando-msb.h" // (menu-22: InstallStubBytes, el gancho de FUN_0090a600)
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <chrono>
#include <thread>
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

// The one address of a mode's render size the mode cases (`pattern`) load (both cases load the same constant), after
// their output (`output_width` x `output_height`: the 4K modes' unless given).
std::optional<uint64_t> FindRenderConstant(const Program& program, std::string_view pattern, uint32_t width,
                                           uint32_t height, uint32_t output_width = OutputWidth,
                                           uint32_t output_height = OutputHeight) {
	std::vector<uint64_t> constants;
	for (const auto site: GuestCode::Find(program, GuestCode::Pattern(pattern), 64)) {
		int32_t output_displacement = 0, render_displacement = 0;
		std::memcpy(&output_displacement, reinterpret_cast<const void*>(site + 4), sizeof(int32_t));
		std::memcpy(&render_displacement, reinterpret_cast<const void*>(site + 12), sizeof(int32_t));
		const uint64_t output = site + 8 + static_cast<int64_t>(output_displacement);
		const uint64_t render = site + 16 + static_cast<int64_t>(render_displacement);
		if (HoldsPair(output, output_width, output_height) && HoldsPair(render, width, height) &&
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

// Traído de todojuegos67-bot/kytyps5 (GPL-2): the sizes Install made (0 x 0: the game's own), for the PC port's menu.
std::atomic<Size> g_now_render {Size {}}; // (menu-22: atomic; the present thread asks, the game's render thread takes it)
std::atomic<Size> g_now_output {Size {}};
// (Traído de todojuegos67-bot/kytyps5, GPL-2.) What SetRenderHeightLive writes (KYTY_PANTALLA_VIVO=1): the render pair
// the mode's case loads, and the mode's entries of the width / height tables. Found by Install; 0: not available.
struct LiveSites {
	uint64_t constant = 0, widths = 0, heights = 0;
	int      mode     = 0;
	uint32_t least    = 0; // the lowest 3D height the game's super resolution takes (as installed)
};
LiveSites g_live {};
// (pantalla-vivo, traído de todojuegos67-bot/kytyps5, GPL-2.) SetOutputSizeLive: the code of the three record builders'
// fixed pair (SetterFixedPair / ConstructorFixedPair / QueryFixedPair: mov r64, height << 32 | width, 10 bytes each).
// `code`: the instruction's start; InstallWideOutput turned them into register moves (from_xmm1 / from_query) and keeps
// their starts here, so that with KYTY_PANTALLA_VIVO=1 Install can put the mov back with the boot output. 0: none.
struct OutputSites {
	uint64_t setter = 0, builder = 0, query = 0; // the mov's start (48 b9 / 48 b9 / 48 ba, then the imm64)
	bool     rewritten = false;                  // InstallWideOutput made them register moves
};
OutputSites g_out_sites {};
// (menu-22, LiveSize) What InstallWideOutput wrote for display mode 5: its output pair, the mode's entries of the output
// tables and the upscaler context's two immediates.
struct OutputData {
	uint64_t pair = 0, width = 0, height = 0, context = 0;
};
OutputData g_out_data {};
void       InstallLiveSize(Program* program);
uint32_t    g_boot_output_height = 0; // the game's output height at start (the live maximum)
double   g_wide_aspect = 0.0; // the aspect KYTY_RENDER_ASPECT installed (0: 16:9)
uint32_t g_wide_output = 0;   // the output's width InstallWideOutput set (0: the game's 3840)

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
// - the mode's entries of the output width and height tables.
// (`height`: 2160, or the HD output's 1080 with the same places: DemonsSoulsSuperResolution::HdOutput.)
bool InstallWideOutput(const Program& program, int mode, uint32_t width, uint32_t height = OutputHeight) {
	std::vector<uint64_t> outputs; // (the setter's and the constructor's mode 5 cases load the same pair)
	for (const auto pattern: {TrinityCase, TrinityCaseDuplicated}) {
		for (const auto site: GuestCode::Find(program, GuestCode::Pattern(pattern), 8)) {
			const uint64_t output = RipTarget(site, 4, 8);
			if (HoldsPair(output, OutputWidth, OutputHeight) && std::find(outputs.begin(), outputs.end(), output) == outputs.end())
				outputs.push_back(output);
		}
	}
	if (outputs.size() != 1) return false;
	// The other modes' loads of that pair kept at 3840x2160: Cinematic's, and 01.005.000's mode 3 output loads.
	std::vector<uint64_t> cinematic, performance;
	for (const auto pattern: {CinematicCase, CinematicCaseDuplicated})
		for (const auto site: GuestCode::Find(program, GuestCode::Pattern(pattern), 8))
			if (RipTarget(site, 4, 8) == outputs[0]) cinematic.push_back(site);
	for (const auto site: GuestCode::Find(program, GuestCode::Pattern(ModeCaseDuplicated), 8))
		if (RipTarget(site, 4, 8) == outputs[0]) performance.push_back(site);
	const auto preset   = FindUniqueData(program, std::span(reinterpret_cast<const uint8_t*>(CinematicSource), sizeof(CinematicSource)));
	const auto contexts = GuestCode::Find(program, GuestCode::Pattern(UpscalerContext), 2);
	auto       setter   = GuestCode::Find(program, GuestCode::Pattern(SetterFixedPair), 2);
	if (setter.empty()) setter = GuestCode::Find(program, GuestCode::Pattern(SetterFixedPairAfterFlag), 2);
	const auto builder  = GuestCode::Find(program, GuestCode::Pattern(ConstructorFixedPair), 2);
	const auto query    = GuestCode::Find(program, GuestCode::Pattern(QueryFixedPair), 2);
	const auto widths   = FindUniqueData(program, std::span(reinterpret_cast<const uint8_t*>(OutputWidths), sizeof(OutputWidths)));
	const auto heights  = FindUniqueData(program, std::span(reinterpret_cast<const uint8_t*>(OutputHeights), sizeof(OutputHeights)));
	if (cinematic.size() != 2 || (performance.size() != 0 && performance.size() != 2) || !preset || contexts.size() != 1 ||
	    setter.size() != 1 || builder.size() != 1 || query.size() != 1 || !widths || !heights)
		return false;
	// (The 3840x2160 after the preset's 0x80ffffff and 2560x1440; nothing writes the preset.)
	const uint64_t source = *preset + 12;
	cinematic.insert(cinematic.end(), performance.begin(), performance.end());
	for (const auto site: cinematic) {
		const auto displacement = static_cast<int32_t>(static_cast<int64_t>(source) - static_cast<int64_t>(site + 8));
		std::memcpy(reinterpret_cast<void*>(site + 4), &displacement, sizeof(displacement));
	}
	const uint32_t pair[2] {width, height};
	std::memcpy(reinterpret_cast<void*>(outputs[0]), pair, sizeof(pair));
	std::memcpy(reinterpret_cast<void*>(contexts[0] + 1), &width, sizeof(width));
	std::memcpy(reinterpret_cast<void*>(contexts[0] + 6), &height, sizeof(height));
	// vmovq rcx, xmm1; nop dword [rax + rax] (10 bytes, as the mov rcx, imm64 they replace).
	constexpr uint8_t from_xmm1[10] {0xc4, 0xe1, 0xf9, 0x7e, 0xc9, 0x0f, 0x1f, 0x44, 0x00, 0x00};
	std::memcpy(reinterpret_cast<void*>(setter[0] + 4), from_xmm1, sizeof(from_xmm1));
	std::memcpy(reinterpret_cast<void*>(builder[0] + 7), from_xmm1, sizeof(from_xmm1));
	// mov edx, r10d; shl rdx, 32; or rdx, r9 (10 bytes, as the mov rdx, imm64).
	constexpr uint8_t from_query[10] {0x44, 0x89, 0xd2, 0x48, 0xc1, 0xe2, 0x20, 0x4c, 0x09, 0xca};
	std::memcpy(reinterpret_cast<void*>(query[0] + 3), from_query, sizeof(from_query));
	g_out_sites = {setter[0] + 4, builder[0] + 7, query[0] + 3, true}; // (pantalla-vivo)
	std::memcpy(reinterpret_cast<void*>(*widths + mode * sizeof(uint32_t)), &width, sizeof(width));
	std::memcpy(reinterpret_cast<void*>(*heights + mode * sizeof(uint32_t)), &height, sizeof(height));
	g_out_data = {outputs[0], *widths + mode * sizeof(uint32_t), *heights + mode * sizeof(uint32_t), contexts[0]}; // (menu-22)
	return true;
}

} // namespace

double WideAspect() {
	return g_wide_aspect;
}

uint32_t WideOutputWidth() {
	return g_wide_output;
}

// The upscaler's texture LOD bias for its 3D at `render` lines of an `output`-line image (issue #224): log2(render /
// output), as DLSS's guide gives it; KYTY_UPSCALE_LOD_BIAS=0 none, a number that bias instead (with an upscaler only).
static void SetLodBias(uint32_t render, uint32_t output) {
	const char* value = std::getenv("KYTY_UPSCALE_LOD_BIAS");
	float       bias  = render != 0 && render < output ? static_cast<float>(std::log2(static_cast<double>(render) / output)) : 0.0f;
	if (value != nullptr && *value != 0 && std::strcmp(value, "auto") != 0) bias = std::clamp(std::strtof(value, nullptr), -4.0f, 4.0f);
	Libs::Graphics::SetUpscaleLodBias(bias);
}

uint32_t AutoHeight(bool upscaler) {
	const char* setting = std::getenv("KYTY_RENDER_HEIGHT");
	if (setting != nullptr && *setting != 0 && std::strcmp(setting, "auto") != 0) return 0;
	uint32_t width = 0, height = 0;
	Libs::Graphics::WindowOutputSize(&width, &height);
	if (height == 0) return 0;
	if (upscaler) height = std::max(SuperResolutionLeastHeight, static_cast<uint32_t>(std::lround(height / 1.5)));
	// Without an upscaler at most the game's own 1440: a 4K window would render 2.25 times the default's pixels, a GPU
	// cost nobody chose. 2160 stays a choice (KYTY_RENDER_HEIGHT=2160).
	return std::clamp(height, 720u, upscaler ? OutputHeight : RenderHeight);
}

// (pantalla-vivo, traído de todojuegos67-bot/kytyps5, GPL-2.) KYTY_PANTALLA_VIVO=1 at boot, the PS5 Pro path, 16:9: the
// places SetOutputSizeLive writes. [Ghidra 01.007.000] FUN_0090a600 (setter, 0x90090a6ab), FUN_0090b1xx (constructor,
// 0x90090b217) and FUN_0090ab90 (size query, 0x90090ac3f) give the record its fixed pair: the size of the upscaler's
// image and of the processing after it (desc[3..4]); the record's output (desc[5..6]: the interface layer and the flip
// image) is the mode's own pair and is not touched, so a smaller frame is composited into it by the game itself (as the
// PS5's own 1440 3D into 2160). The 4K output keeps the game's mov imm64 (3840x2160). The output InstallWideOutput made
// (KYTY_OUTPUT_HEIGHT / the HD output) turned them into register moves of the mode's output: the mov is put back here,
// with the same boot pair (the renderer runs display mode 5 only there, DemonsSoulsHdOutput::SetMode, so the value is
// the one the register held). Boot: no guest thread runs yet.
static void PrepareOutputLive(const Program& program, bool hd_pro, uint32_t width, uint32_t height) {
	if (const char* on = std::getenv("KYTY_PANTALLA_VIVO"); on == nullptr || std::strcmp(on, "1") != 0) return;
	if (g_wide_output != 0 || g_wide_aspect != 0.0) {
		std::printf("[pantalla-vivo] salida en vivo: no (aspecto mas ancho que 16:9: la salida del juego es la suya)\n");
		return;
	}
	const uint64_t pair = static_cast<uint64_t>(height) << 32u | width;
	if (hd_pro) {
		if (!g_out_sites.rewritten) {
			std::printf("[pantalla-vivo] salida en vivo: no (sitios de la salida no encontrados)\n");
			return;
		}
		const auto put = [&](uint64_t at, uint8_t reg) {
			uint8_t code[10] {0x48, reg};
			std::memcpy(code + 2, &pair, sizeof(pair));
			std::memcpy(reinterpret_cast<void*>(at), code, sizeof(code));
		};
		put(g_out_sites.setter, 0xb9), put(g_out_sites.builder, 0xb9), put(g_out_sites.query, 0xba);
	} else {
		auto setter = GuestCode::Find(program, GuestCode::Pattern(SetterFixedPair), 2);
		if (setter.empty()) setter = GuestCode::Find(program, GuestCode::Pattern(SetterFixedPairAfterFlag), 2);
		const auto builder = GuestCode::Find(program, GuestCode::Pattern(ConstructorFixedPair), 2);
		const auto query   = GuestCode::Find(program, GuestCode::Pattern(QueryFixedPair), 2);
		if (setter.size() != 1 || builder.size() != 1 || query.size() != 1) {
			std::printf("[pantalla-vivo] salida en vivo: no (sitios de otra version)\n");
			return;
		}
		g_out_sites = {setter[0] + 4, builder[0] + 7, query[0] + 3, false};
	}
	// The query runs every frame on the game's thread: its immediate is rewritten with one 8-byte store, atomic on x86 only
	// within a cache line (a torn size there would make one frame's targets of a wrong size).
	const uint64_t imm = g_out_sites.query + 2;
	if ((imm & 63u) > 56u) {
		std::printf("[pantalla-vivo] salida en vivo: no (el inmediato de FUN_0090ab90 cruza una linea de cache)\n");
		g_out_sites = {};
		return;
	}
	std::printf("[pantalla-vivo] salida en vivo disponible: maximo %ux%u (la del arranque: el contexto PSML y los RT que el juego "
	            "hace una vez son de ese tamano); sitios 0x%llx 0x%llx 0x%llx%s\n",
	            width, height, static_cast<unsigned long long>(g_out_sites.setter), static_cast<unsigned long long>(g_out_sites.builder),
	            static_cast<unsigned long long>(g_out_sites.query), hd_pro ? " (mov imm64 repuesto con la salida del arranque)" : "");
	std::fflush(stdout);
}

void Install(Program* program) {
	// (Until a render height is made below: the PS5 Pro path's own 1512 lines of its 4K output; none for the HD output's.)
	if (DemonsSoulsSuperResolution::Active() && Libs::Graphics::DemonsSouls::IsSupportedGame())
		SetLodBias(DemonsSoulsSuperResolution::HdOutput() ? DemonsSoulsHdOutput::UpscaledHeight() : TrinityHeight,
		           DemonsSoulsSuperResolution::HdOutput() ? DemonsSoulsHdOutput::UpscaledHeight() : OutputHeight);
	const char* setting = std::getenv("KYTY_RENDER_HEIGHT");
	const char* wide    = std::getenv("KYTY_RENDER_ASPECT");
	const bool  numeric   = setting != nullptr && *setting != 0 && std::strcmp(setting, "auto") != 0;
	const auto  automatic = AutoHeight(DemonsSoulsSuperResolution::Active());
	// (The PS5 Pro path with the HD output always: its 1080p output is made here. The HD output alone always too: its
	// display mode 1 is, below.)
	const bool  hd_pro    = DemonsSoulsSuperResolution::Active() && DemonsSoulsSuperResolution::HdOutput();
	const bool  hd        = DemonsSoulsHdOutput::Active() && !hd_pro;
	if ((!numeric && automatic == 0 && !hd_pro && !hd && (wide == nullptr || *wide == 0)) || program == nullptr ||
	    !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin")
		return;
	// (The game's super resolution path: display mode 5 is the performance mode, loader/demonsSoulsSuperResolution.h.
	// Its HD path, loader/demonsSoulsHdOutput.h: display mode 1, whose 1600x900 3D the game upscales to the 1080p
	// output, made the render height's (1920x1080 by default). Both: display mode 5 with a 1920x1080 output, hd_pro.)
	const bool     trinity     = DemonsSoulsSuperResolution::Active();
	const uint32_t game_width  = hd ? DemonsSoulsHdOutput::HdWidth : trinity ? TrinityWidth : RenderWidth;
	const uint32_t game_height = hd ? DemonsSoulsHdOutput::HdHeight : trinity ? TrinityHeight : RenderHeight;
	const int      mode        = hd ? HdUpscaledMode : trinity ? TrinityMode : PerformanceMode;
	// (hd_pro's output: 1920x1080, or KYTY_OUTPUT_HEIGHT's, DemonsSoulsHdOutput::UpscaledWidth/Height.)
	const uint32_t pro_width   = DemonsSoulsHdOutput::UpscaledWidth();
	const uint32_t pro_height  = DemonsSoulsHdOutput::UpscaledHeight();
	const uint32_t out_width   = hd ? DemonsSoulsHdOutput::HdWidth : hd_pro ? pro_width : OutputWidth;
	const uint32_t out_height  = hd ? DemonsSoulsHdOutput::HdHeight : hd_pro ? pro_height : OutputHeight;
	auto requested = automatic != 0 ? automatic
	                 : numeric      ? static_cast<uint32_t>(std::strtoul(setting, nullptr, 10))
	                 : hd_pro       ? pro_height
	                                : game_height;
	if (hd_pro && requested > pro_height) {
		std::printf("Demon's Souls render size: %u is above the %ux%u output (the upscaler's, KYTY_HD_OUTPUT or "
		            "KYTY_OUTPUT_HEIGHT); %u instead\n",
		            requested, pro_width, pro_height, pro_height);
		requested = pro_height;
	}
	if (automatic != 0) {
		uint32_t window_width = 0, window_height = 0;
		Libs::Graphics::WindowOutputSize(&window_width, &window_height);
		std::printf("Demon's Souls render size: automatic for the %ux%u window: %s 3D at height %u%s\n", window_width,
		            window_height, hd ? "HD output (1920x1080)," : trinity ? "PS5 Pro output (3840x2160)," : "4K output,",
		            std::min(requested, hd ? DemonsSoulsHdOutput::HdHeight : requested),
		            hd && window_height == DemonsSoulsHdOutput::HdHeight ? " (pixel-exact)"
		            : !hd && !trinity && window_height == OutputHeight ? " (pixel-exact)"
		                                                               : "");
		if (hd && requested > DemonsSoulsHdOutput::HdHeight) requested = DemonsSoulsHdOutput::HdHeight;
	}
	if (hd && requested > DemonsSoulsHdOutput::HdHeight && requested <= OutputHeight) {
		std::printf("Demon's Souls render size: KYTY_RENDER_HEIGHT=%u is above the HD output's 1080; 1080 instead\n",
		            requested);
		requested = DemonsSoulsHdOutput::HdHeight;
	}
	auto aspect = wide != nullptr && *wide != 0 ? ParseAspect(wide) : 0.0;
	if (wide != nullptr && *wide != 0 && aspect == 0.0)
		std::printf("Demon's Souls render size: KYTY_RENDER_ASPECT=%s is not wider than 16:9 and at most 32:9; 16:9 kept\n",
		            wide);
	// The PS5 Pro path with a smaller output (KYTY_HD_OUTPUT or KYTY_OUTPUT_HEIGHT) takes a wider aspect squeezed into its
	// 16:9 output (KYTY_WIDE_OUTPUT=0, as the 4K output's), the 3D as wide as the output and as high as the aspect
	// makes it: 2560x1072 into 2560x1440 was right, 1912x800 and 1872x784 into 1920x1080 showed the 3D deep green.
	// Its own wide output is not made (InstallWideOutput sizes that output already).
	const char* wide_output = std::getenv("KYTY_WIDE_OUTPUT");
	uint32_t    squeezed_width = 0;
	// KYTY_OUTPUT_HEIGHT's output above 1080 with the interface in its 4K layout: the wide output at that height instead
	// (DemonsSoulsHdOutput::WideOutputWidth, issue #199: 3416x1440 at 21:9 for a 1440p ultrawide screen, not 5120x2160
	// scaled down).
	const uint32_t wide_at_height = hd_pro && aspect != 0.0 ? DemonsSoulsHdOutput::WideOutputWidth() : 0;
	if (wide_at_height == 0 && hd_pro && aspect != 0.0 && wide_output != nullptr && std::strcmp(wide_output, "0") == 0) {
		const auto fitted = static_cast<uint32_t>(std::lround(pro_width / aspect / 8.0)) * 8u;
		if (fitted != requested)
			std::printf("Demon's Souls render size: %u at the wider aspect squeezed into the %ux%u output: %ux%u instead\n",
			            requested, pro_width, pro_height, pro_width, fitted);
		requested      = fitted;
		squeezed_width = pro_width;
	} else if (wide_at_height == 0 && hd_pro && aspect != 0.0) {
		std::printf("Demon's Souls render size: a wider aspect with the %ux%u output (the upscaler's, KYTY_HD_OUTPUT or "
		            "KYTY_OUTPUT_HEIGHT) only squeezed (KYTY_WIDE_OUTPUT=0); 16:9\n",
		            pro_width, pro_height);
		aspect = 0.0;
	}
	// The super resolution path: a third of the output's height (DLSS's ultra performance, which takes only that) or half
	// of it and more (its other modes); a height between the two goes up to the half, one below the third up to it
	// (issue #129: 720 with the 4K output, 360 with the 1080p one).
	if (trinity && requested >= LeastRenderHeight) {
		const uint32_t output = hd_pro ? pro_height : OutputHeight;
		const uint32_t third  = output / 3;
		const uint32_t fitted = FitSuperResolution(requested, output);
		if (fitted != requested) {
			std::printf("Demon's Souls render size: KYTY_RENDER_HEIGHT=%u: the super resolution takes a third of the %u "
			            "output (%u) or half of it and more; %u instead\n",
			            requested, output, third, fitted);
			requested = fitted;
		}
	}
	// (The HD output's display mode 2, its own 1920x1080 3D, leaves the menus' 3D black - the equipment menu's character,
	// the character creator, issue #138 - where mode 1 draws it at 900 and 1000 alike: mode 1 makes 1080 too.)
	if (!hd && requested == game_height && aspect == 0.0 && !(hd_pro && LiveSizeWanted())) return;
	auto size = RenderSizeFor(requested, aspect != 0.0 ? aspect : GameAspect);
	if (const auto most = MaxRenderHeight(aspect != 0.0 ? aspect : GameAspect); size.height > most) {
		const auto lower = RenderSizeFor(most, aspect != 0.0 ? aspect : GameAspect);
		std::printf("Demon's Souls render size: %ux%u does not fit the game's render target memory (made for 3840x2160: "
		            "a red or broken picture, or a crash); %ux%u instead\n",
		            size.width, size.height, lower.width, lower.height);
		size = lower;
	}
	if (squeezed_width != 0 && size.height != 0) size.width = squeezed_width;
	if (size.height == 0) {
		std::printf("Demon's Souls render size: KYTY_RENDER_HEIGHT=%s is not %u-2160; the game's %ux%u kept\n", setting,
		            LeastRenderHeight, game_width, game_height);
		return;
	}
	auto constant = hd ? FindRenderConstant(*program, ModeCase, ModeWidths[mode], ModeHeights[mode], out_width, out_height)
	                   : FindRenderConstant(*program, trinity ? TrinityCase : ModeCase, game_width, game_height);
	// (01.005.000: its cases load the pairs with vmovddup.)
	if (!constant && hd)
		constant = FindRenderConstant(*program, ModeCaseDuplicated, ModeWidths[mode], ModeHeights[mode], out_width, out_height);
	else if (!constant)
		constant = FindRenderConstant(*program, trinity ? TrinityCaseDuplicated : ModeCaseDuplicated, game_width, game_height);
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
	if (hd) DemonsSoulsHdOutput::SetMode(HdUpscaledMode + 1);
	if (aspect_store) {
		// The projection's aspect: the render size's own, as the game's 2560x1440 has 16/9.
		const float value = static_cast<float>(static_cast<double>(size.width) / size.height);
		std::memcpy(reinterpret_cast<void*>(*aspect_store + 3), &value, sizeof(value));
		g_wide_aspect = value;
	}
	// The super resolution path with a wider aspect: the upscaler makes the wide output (WideOutputWidth).
	if (!trinity && aspect != 0.0 && wide_output != nullptr && std::strcmp(wide_output, "1") == 0) {
		std::printf("Demon's Souls render size: the wide output (KYTY_WIDE_OUTPUT=1) is the PS5 Pro path's only (KYTY_UPSCALER)%s; "
		            "the 3D squeezed into the %ux%u output\n",
		            hd ? ", not the HD output's" : "", out_width, out_height);
	}
	if (trinity && !hd_pro && aspect != 0.0 && (wide_output == nullptr || std::strcmp(wide_output, "0") != 0)) {
		const auto output = RenderSizeFor(OutputHeight, aspect);
		if (InstallWideOutput(*program, mode, output.width)) {
			g_wide_output = output.width;
			// The display buffers as wide (as the HD output makes them its size): the game copies its output into them for
			// the frames without the 3D, which their 3840x2160 squeezed - the movies by 16:9 over the output's aspect
			// (issue #198, found by Psychowarden).
			const auto buffers = GuestCode::Find(*program, GuestCode::Pattern(DemonsSoulsHdOutput::DisplayBuffer), 3);
			if (buffers.size() == 2) {
				const uint32_t size[2] {output.width, OutputHeight};
				for (const auto site: buffers) {
					std::memcpy(reinterpret_cast<void*>(site + 1), &size[0], sizeof(uint32_t));
					std::memcpy(reinterpret_cast<void*>(site + 6), &size[1], sizeof(uint32_t));
				}
			} else {
				std::printf("Demon's Souls render size: the display buffers' size of a known build not found; the movies "
				            "squeezed into 3840x2160\n");
			}
		} else {
			std::printf("Demon's Souls render size: the wide output's settings of a known build not found; the 3D squeezed "
			            "into the 3840x2160 output\n");
		}
	}
	if (hd_pro) {
		// The PS5 Pro path's 1080p output (the wide output's places at 1920x1080), or KYTY_OUTPUT_HEIGHT's (as wide as the
		// aspect at that height: wide_at_height).
		if (!InstallWideOutput(*program, mode, wide_at_height != 0 ? wide_at_height : pro_width, pro_height))
			std::printf("Demon's Souls render size: the PS5 Pro path's output settings of a known build not found; its "
			            "4K output kept\n");
		else if (wide_at_height != 0)
			g_wide_output = wide_at_height;
	}
	// Its super resolution from this render height on (the game's own 1080 at least otherwise): the 1080p output's, and
	// the 4K output's 720 (DLSS's ultra performance).
	if (trinity && (hd_pro || size.height < SuperResolutionLeastHeight) &&
	    !DemonsSoulsSuperResolution::SetLeastHeight(program, size.height))
		std::printf("Demon's Souls render size: the super resolution's least height of a known build not found; it "
		            "runs from 1080 only\n");
	if (trinity) SetLodBias(size.height, out_height);
	if (!hd) // (Traído de todojuegos67-bot/kytyps5, GPL-2: the 3D in vivo, SetRenderHeightLive)
		g_live = {*constant, *widths, *heights, mode,
		          trinity ? std::min(size.height, SuperResolutionLeastHeight) : LeastRenderHeight};
	g_now_render = size, g_now_output = Size {g_wide_output != 0 ? g_wide_output : out_width, out_height}; // Traído de todojuegos67-bot/kytyps5 (GPL-2)
	g_boot_output_height = out_height;
	// (texturas nitidas, traído del fork viejo) The 3D and the output the texture LOD bias reads (SamplerCache::
	// TextureLodBias: auto log2(render / output)), as the old fork's Install set them with an upscaler; kept by the live
	// changes below. Nothing else reads them for the size.
	if (trinity && !hd) g_lod_render_height = size.height, g_lod_display_height = out_height;
	if (!hd && trinity) PrepareOutputLive(*program, hd_pro, out_width, out_height); // (pantalla-vivo)
	if (hd_pro && LiveSizeWanted()) InstallLiveSize(program); // (menu-22)
	// (The HD output: display mode 1's own 1600x900.)
	std::printf("Demon's Souls render size: %s mode renders %ux%u instead of %ux%u (output %ux%u)%s\n",
	            hd ? "HD" : "performance", size.width, size.height, hd ? ModeWidths[mode] : game_width,
	            hd ? ModeHeights[mode] : game_height,
	            g_wide_output != 0 ? g_wide_output : out_width, out_height,
	            g_wide_output != 0 ? ", its projection and the output as wide" : aspect_store ? ", its projection as wide" : "");
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2): the PC port's menu reads the sizes; it does not change them while playing in this fork (the launcher's
// settings apply at the next start): the Set*Live calls refuse and say so.
// ---------------------------------------------------------------------------------------------------------------------
// (menu-22) The output and the 3D changed from the menu while playing, up and down, any number of times (LiveSize).
//
// [Ghidra, eboot 01.007.000] FUN_0090a600(renderer, display mode), called once a frame by FUN_009fe5b0 (its only caller),
// rebuilds everything of a size when renderer+0x3c is not the mode asked for: it waits for the pending flips (FUN_0090a730
// KillFlip), resizes the render targets in place (FUN_0090c430, the same pool), registers the flip buffers again
// (FUN_0090a8b0) and bumps the generation (renderer+0xa8) that every view compares (+0xcc) to resize itself. The hook is at
// its entry, on the game's own render thread, where nothing of a frame is half made: a size asked for is written whole -
// the mode's render and output pairs and tables, the code's fixed pair (three imm64), the interface's screen size - and
// renderer+0x3c made stale, so that the same call rebuilds at it.
//
// What the game makes once is of the largest size from the start: the upscaler's context (SuperResolution::InitContext:
// 3840x2160, the packets carry the size in use, g_output_live) and the two display buffers (renderer+0x18 / +0x20, 3840 x
// 2160). A smaller output uses CTexture::CreateLowerResolutionAlias (FUN_008ff080) over them, what the game's constructor
// does for its 1080p modes (+0x08 / +0x10): the same memory, another size. One pair for each size used, kept: 0x288 bytes
// each.
//
// (parpadeo-23) Log 20261222-200949-871: "tamano NO aplicado: el juego no admitio una escritura", 2 of 2 sessions, so no size was
// ever applied. The first write failed, always: TryWriteCpuBacking only writes ranges of the backing store's map, and the
// eboot is private memory (AllocateProgramMemory -> GuestAddressSpace::Commit, MappingType::Private), never in it. The game's own
// data is written here as the game writes it: a store of its own thread, at its address (GPU-watched pages fault and are let
// go as with any store of the game's). What already holds its value is not written: the start's size only needs the pair of
// display buffers. And the alias gets what CTexture::Create gives a texture and CreateLowerResolutionAlias does not, its T#
// (FUN_01d1ca60 from its render target) and its memory's addresses: it is then, byte for byte, the texture the game made when
// its display buffers were made at the output's size (tools/local/tamano-real: the game's own code run on Linux).
namespace {
using CreateAlias = uint64_t(__attribute__((sysv_abi)) *)(uint64_t texture, uint32_t aa, uint32_t width, uint32_t height, uint64_t depth);
// sce::Agc::Core::translate(T#, render target, component, compression): the T# of a render target's data.
using TextureOfTarget = int(__attribute__((sysv_abi)) *)(uint64_t texture, uint64_t target, uint32_t component, uint32_t compression);
constexpr uint64_t VivoBase = 0x900000000ull, AliasRva = 0x8ff080, DisplayModeRva = 0x90a600, TextureOfTargetRva = 0x1d1ca60;

struct {
	bool on = false;
} g_vivo;
TamanoVivo::Maquina  g_tamano; // (local/tamano-vivo.h)
uint64_t             g_game_buffers[2] {}; // the display buffers the game made, 3840x2160 (its render thread)
std::atomic<int64_t> g_vivo_asked_at {0};

void AskLiveSize() {
	g_vivo_asked_at.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
	(void)g_tamano.Pedir({g_now_output.load().height, g_now_render.load().width, g_now_render.load().height});
}

bool CodeWrite64(uint64_t at, uint64_t value);

// Bytes of the game's data stored at their address, as a store of the game's (never through the backing view: the eboot's data is
// not in it). Read first (false: not readable), nothing stored when they are already there.
bool GuestStore(uint64_t at, const void* data, uint64_t size) {
	uint8_t now[16] {};
	if (size > sizeof(now) || !Libs::LibKernel::Memory::NativeGuardedRead(now, reinterpret_cast<const void*>(at), size)) return false;
	if (std::memcmp(now, data, size) == 0) return true;
	if (size == 8 && (at & 7u) == 0) { // (a pair another thread of the game may read: whole)
		uint64_t value = 0;
		std::memcpy(&value, data, sizeof(value));
		std::atomic_ref<uint64_t>(*reinterpret_cast<uint64_t*>(at)).store(value, std::memory_order_seq_cst);
	} else {
		std::memcpy(reinterpret_cast<void*>(at), data, size);
		std::atomic_thread_fence(std::memory_order_seq_cst);
	}
	return Libs::LibKernel::Memory::NativeGuardedRead(now, reinterpret_cast<const void*>(at), size) && std::memcmp(now, data, size) == 0;
}

#if defined(_WIN32) && (defined(__clang__) || defined(__GNUC__))
// What a size is in the game (TamanoVivo::Maquina gives the order, and the way back when a write is refused).
struct SizeOps {
	uint64_t    renderer;
	const char* failed = nullptr; // the step that did not enter

	bool Buferes(uint64_t (&two)[2]) {
		if (Libs::LibKernel::Memory::NativeGuardedRead(two, reinterpret_cast<const void*>(renderer + 0x18), sizeof(two)) &&
		    two[0] >= 0x10000 && two[1] >= 0x10000)
			return true;
		failed = "los buferes de pantalla (renderer+0x18 / +0x20) aun no estan";
		return false;
	}
	bool Alias(uint32_t width, uint32_t height, uint64_t (&two)[2]) {
		if (g_game_buffers[0] == 0) return failed = "los buferes de pantalla aun no estan", false;
		for (int i = 0; i < 2; ++i) {
			const uint64_t alias = reinterpret_cast<CreateAlias>(VivoBase + AliasRva)(g_game_buffers[i], 0, width, height, 1);
			if (alias < 0x10000) return failed = "CreateLowerResolutionAlias (FUN_008ff080) no dio textura", false;
			std::memcpy(reinterpret_cast<void*>(alias + 0x98), reinterpret_cast<const void*>(g_game_buffers[i] + 0x98), 0x20);
			if (reinterpret_cast<TextureOfTarget>(VivoBase + TextureOfTargetRva)(alias + 0xbc, alias + 0xdc, 0, 0) != 0)
				return failed = "el T# del alias (FUN_01d1ca60)", false;
			two[i] = alias;
		}
		return true;
	}
	bool Data(const char* what, uint64_t at, const void* data, uint64_t size) {
		if (GuestStore(at, data, size)) return true;
		failed = what;
		return false;
	}
	bool Code(const char* what, uint64_t at, uint64_t value) {
		uint64_t now = 0;
		std::memcpy(&now, reinterpret_cast<const void*>(at), sizeof(now));
		if (now == value || CodeWrite64(at, value)) return true;
		failed = what;
		return false;
	}
	bool Escribir(const TamanoVivo::Tamano& size, const uint64_t (&textures)[2]) {
		const uint32_t output[2] {TamanoVivo::AnchoDe(size.salida), size.salida}, render[2] {size.ancho, size.alto};
		const float    screen[2] {static_cast<float>(output[0]), static_cast<float>(output[1])};
		uint64_t       pair = 0, floats = 0;
		std::memcpy(&pair, output, sizeof(pair));
		std::memcpy(&floats, screen, sizeof(floats));
		const int32_t stale = 0; // (a mode no table has: this same call rebuilds)
		return Data("la 3D del modo", g_live.constant, render, sizeof(render)) &&
		       Data("la tabla de anchos de la 3D", g_live.widths + g_live.mode * sizeof(uint32_t), &render[0], 4) &&
		       Data("la tabla de altos de la 3D", g_live.heights + g_live.mode * sizeof(uint32_t), &render[1], 4) &&
		       Data("la salida del modo", g_out_data.pair, output, sizeof(output)) &&
		       Data("la tabla de anchos de la salida", g_out_data.width, &output[0], 4) &&
		       Data("la tabla de altos de la salida", g_out_data.height, &output[1], 4) &&
		       Code("el codigo de FUN_0090a600", g_out_sites.setter + 2, pair) &&
		       Code("el codigo del constructor", g_out_sites.builder + 2, pair) && Code("el codigo de FUN_0090ab90", g_out_sites.query + 2, pair) &&
		       Code("el tamano de la interfaz", DemonsSoulsHdOutput::ScreenSizeSite(), floats) &&
		       Data("los buferes de pantalla (renderer+0x18)", renderer + 0x18, textures, sizeof(textures)) &&
		       Data("el modo en uso (renderer+0x3c)", renderer + 0x3c, &stale, sizeof(stale));
	}
};

// The game's render thread, at the entry of FUN_0090a600 (a stub that keeps its registers: RandoMsb::InstallStubBytes).
__attribute__((sysv_abi, noinline)) void OnDisplayMode(uint64_t renderer, uint64_t /*mode*/, uint64_t, uint64_t, uint64_t) {
	if (!g_tamano.Pendiente()) return;
	SizeOps ops {renderer};
	if (g_game_buffers[0] == 0 && !ops.Buferes(g_game_buffers)) g_game_buffers[0] = g_game_buffers[1] = 0;
	const auto         start = std::chrono::steady_clock::now();
	TamanoVivo::Tamano before;
	const auto         step  = g_tamano.Fotograma(ops, &before);
	const auto         now   = g_tamano.Aplicado();
	if (step == TamanoVivo::Paso::Reintento) {
		static const char* said = nullptr; // (each step once)
		if (ops.failed != said) {
			said = ops.failed;
			std::printf("[ajuste] tamano del arranque: aun no: %s; se repite en el fotograma siguiente\n", said != nullptr ? said : "?");
			std::fflush(stdout);
		}
		return;
	}
	if (step == TamanoVivo::Paso::Rechazado || step == TamanoVivo::Paso::RechazadoSinVuelta) {
		if (now.salida != 0 && !g_tamano.Pendiente()) {
			g_now_output = Size {TamanoVivo::AnchoDe(now.salida), now.salida};
			g_now_render = Size {now.ancho, now.alto};
		}
		std::printf("[ajuste] tamano NO aplicado: no entro %s%s; sigue a %u, 3D %ux%u\n", ops.failed != nullptr ? ops.failed : "?",
		            step == TamanoVivo::Paso::Rechazado ? "" : " (ni lo de antes al volver)", now.salida, now.ancho, now.alto);
		std::fflush(stdout);
		return;
	}
	if (step != TamanoVivo::Paso::Hecho) return;
	if (!g_tamano.Pendiente()) {
		g_now_output = Size {TamanoVivo::AnchoDe(now.salida), now.salida};
		g_now_render = Size {now.ancho, now.alto};
	}
	g_output_live.store(static_cast<uint64_t>(TamanoVivo::AnchoDe(now.salida)) << 32u | now.salida, std::memory_order_relaxed);
	g_lod_render_height = now.alto, g_lod_display_height = now.salida;
	SetLodBias(now.alto, now.salida);
	if (before.salida == 0) { // (the start's own)
		std::printf("[ajuste] tamano del arranque aplicado: salida %ux%u, 3D %ux%u, buferes de pantalla de %ux%u\n", TamanoVivo::AnchoDe(now.salida),
		            now.salida, now.ancho, now.alto, TamanoVivo::AnchoDe(now.salida), now.salida);
		std::fflush(stdout);
		return;
	}
	if (before == now) return;
	// (KillFlip y RegisterFlip mandan un flip en blanco cada uno: el presentador deja lo ultimo en pantalla.)
	g_hide_blank_until.store((start + std::chrono::milliseconds(1500)).time_since_epoch().count(), std::memory_order_relaxed);
	// (Y la cache suelta despues las imagenes de los tamanos que ya no existen.)
	g_old_sizes.store(static_cast<uint64_t>(before.salida) << 32u | before.alto, std::memory_order_relaxed);
	g_old_sizes_seq.fetch_add(1, std::memory_order_release);
	const auto asked = std::chrono::steady_clock::time_point(std::chrono::steady_clock::duration(g_vivo_asked_at.load(std::memory_order_relaxed)));
	std::printf("[ajuste] tamano: salida %u -> %u, 3D %ux%u -> %ux%u; el juego lo rehace en este fotograma (%.1f ms despues de pedirlo; "
	            "%.2f ms aqui; %zu tamanos de bufer)\n",
	            before.salida, now.salida, before.ancho, before.alto, now.ancho, now.alto, std::chrono::duration<double, std::milli>(start - asked).count(),
	            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count(), g_tamano.Alias() + 1);
	std::fflush(stdout);
}
#endif

// After PrepareOutputLive (its sites found and written as movs) and InstallWideOutput. No guest thread runs yet.
void InstallLiveSize(Program* program) {
	const char* why = nullptr;
#if defined(_WIN32) && (defined(__clang__) || defined(__GNUC__))
	const uint64_t screen = DemonsSoulsHdOutput::ScreenSizeSite();
	static const uint8_t prologue[13] {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x53, 0x48, 0x83, 0xec, 0x38};
	// FUN_008ff080's own first bytes: the same build.
	static const uint8_t alias[16] {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec};
	static const uint8_t translate[16] {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec};
	const auto within_line = [](uint64_t at) { return (at & 63u) <= 56u; };
	if (screen == 0) why = "sin el tamano de la interfaz (otra version)";
	else if (g_out_sites.setter == 0 || g_out_data.pair == 0 || g_live.constant == 0) why = "sin los sitios del tamano de salida";
	else if (g_wide_output != 0 || g_wide_aspect != 0.0) why = "aspecto mas ancho que 16:9";
	else if (program->base_vaddr != VivoBase) why = "el eboot no esta en 0x900000000";
	else if (!within_line(screen)) why = "el tamano de la interfaz cruza una linea de cache";
	else if (std::memcmp(reinterpret_cast<const void*>(VivoBase + AliasRva), alias, sizeof(alias)) != 0) why = "FUN_008ff080 no es la de 01.007.000";
	else if (std::memcmp(reinterpret_cast<const void*>(VivoBase + TextureOfTargetRva), translate, sizeof(translate)) != 0) why = "FUN_01d1ca60 no es la de 01.007.000";
	else if (!RandoMsb::InstallStubBytes(DisplayModeRva, reinterpret_cast<uint64_t>(&OnDisplayMode), "[ajuste] resolucion en vivo (FUN_0090a600)",
	                                     prologue, sizeof(prologue)))
		why = "no se pudo poner el gancho de FUN_0090a600";
	if (why == nullptr) {
		const uint32_t most[2] {OutputWidth, OutputHeight};
		std::memcpy(reinterpret_cast<void*>(g_out_data.context + 1), &most[0], sizeof(uint32_t));
		std::memcpy(reinterpret_cast<void*>(g_out_data.context + 6), &most[1], sizeof(uint32_t));
		(void)DemonsSoulsSuperResolution::SetLeastHeight(program, LeastRenderHeight);
		g_live.least = LeastRenderHeight;
		g_vivo.on    = true;
		g_output_live.store(static_cast<uint64_t>(g_now_output.load().width) << 32u | g_now_output.load().height, std::memory_order_relaxed);
		AskLiveSize(); // (the start's own size: the first frame gives a smaller output its part of the display buffers)
		std::printf("[ajuste] resolucion en vivo lista: salida de 1080 a 2160 y 3D desde %u, subir y bajar (gancho en FUN_0090a600; contexto del "
		            "reescalador y buferes de pantalla de 3840x2160)\n",
		            LeastRenderHeight);
		std::fflush(stdout);
		return;
	}
#else
	why = "solo en Windows";
#endif
	// (The display buffers were left at 3840x2160 for it: as before, the output's size.)
	const auto buffers = GuestCode::Find(*program, GuestCode::Pattern(DemonsSoulsHdOutput::DisplayBuffer), 3);
	for (const auto site: buffers) {
		const Size size = g_now_output.load();
		std::memcpy(reinterpret_cast<void*>(site + 1), &size.width, sizeof(uint32_t));
		std::memcpy(reinterpret_cast<void*>(site + 6), &size.height, sizeof(uint32_t));
	}
	std::printf("[ajuste] resolucion en vivo como antes (hasta la del arranque): %s\n", why);
	std::fflush(stdout);
}
} // namespace

bool LiveSizeWanted() {
#if defined(_WIN32)
	static const bool wanted = [] {
		const auto is = [](const char* name, const char* value) {
			const char* v = std::getenv(name);
			return v != nullptr && std::strcmp(v, value) == 0;
		};
		const char* aspect = std::getenv("KYTY_RENDER_ASPECT");
		return AjusteVivo::Vivo() && is("KYTY_PANTALLA_VIVO", "1") && !is("KYTY_OUTPUT_LAYOUT", "hd") && (aspect == nullptr || *aspect == 0);
	}();
	return wanted;
#else
	return false;
#endif
}

bool LiveSize() {
	return g_vivo.on;
}

const char* SetSizeLive(uint32_t output, uint32_t render_height, uint32_t render_width) {
	if (!g_vivo.on) return "la resolucion no se puede cambiar en vivo en esta partida";
	if (output == 0 || render_height == 0) return "altura desconocida";
	const uint32_t h    = std::clamp(output, DemonsSoulsHdOutput::HdHeight, OutputHeight);
	Size           size = RenderSizeFor(std::clamp(render_height, LeastRenderHeight, h));
	if (render_width != 0 && size.height == render_height && FitsRenderTargets(Size {render_width, render_height})) size.width = render_width;
	g_now_output = Size {TamanoVivo::AnchoDe(h), h};
	g_now_render = size;
	if (!g_tamano.Pendiente() && g_tamano.Aplicado() == TamanoVivo::Tamano {h, size.width, size.height}) return nullptr; // (ya es el del juego)
	AskLiveSize(); // (the output and the 3D at once: the game rebuilds one time)
	return nullptr;
}

bool LiveSizePending() {
	return g_vivo.on && g_tamano.Pendiente();
}

bool LiveSizeAsAsked() {
	return g_tamano.Cumplido();
}

uint32_t LiveOutputApplied() {
	return static_cast<uint32_t>(g_output_live.load(std::memory_order_relaxed));
}

uint32_t GameOutputWidth() {
	return g_now_output.load().width != 0 ? g_now_output.load().width : (g_wide_output != 0 ? g_wide_output : OutputWidth);
}

uint32_t GameOutputHeight() {
	return g_now_output.load().height != 0 ? g_now_output.load().height : OutputHeight;
}

uint32_t BootOutputHeight() {
	if (g_vivo.on) return OutputHeight; // (menu-22: the display buffers and the upscaler's context are 3840x2160)
	return g_boot_output_height != 0 ? g_boot_output_height : GameOutputHeight(); // (pantalla-vivo: the live maximum)
}

uint32_t RenderHeightNow() {
	if (g_now_render.load().height != 0) return g_now_render.load().height;
	return DemonsSoulsSuperResolution::Active() ? TrinityHeight : RenderHeight;
}

uint32_t RenderWidthNow() {
	if (g_now_render.load().width != 0) return g_now_render.load().width;
	return DemonsSoulsSuperResolution::Active() ? TrinityWidth : RenderWidth;
}

// (cine-auto) The [modo-vivo] watcher's last reading (StartModeWatch).
static std::atomic<int> g_display_mode {0};

int DisplayModeNow() {
	return g_display_mode.load(std::memory_order_relaxed);
}

uint32_t RenderHeightReal() {
	return DisplayModeNow() == 4 ? ModeHeights[3] : RenderHeightNow();
}

// (pantalla-vivo, traído de todojuegos67-bot/kytyps5, GPL-2.) Video memory now (MiB; 0: unknown), for the log.
static unsigned long long VramMiB() {
	uint64_t usage = 0, budget = 0;
	return LocalPlatform::QueryVideoMemory(&usage, &budget) ? static_cast<unsigned long long>(usage >> 20u) : 0ull;
}

// (Traído de todojuegos67-bot/kytyps5, GPL-2.) KYTY_PANTALLA_VIVO=1: the 3D size changed while playing. Only the game's
// own data is written (its render pair and the mode's table entries, where Install wrote them at boot) and the
// renderer's mode in use made stale: [Ghidra 01.007.000] FUN_009fe5b0 calls FUN_0090a600(q[eboot+0x2f0a988], mode)
// every frame and rebuilds its render targets (FUN_0090c430) when renderer+0x3c differs from the mode, as on a mode change
// in the game's own menu. The emulator sees new render targets as on any area load (the weave and the caches untouched).
// Without the variable: false, as before (the launcher's size at the next start).
bool SetRenderHeightLive(uint32_t height, uint32_t width) {
	if (const char* on = std::getenv("KYTY_PANTALLA_VIVO"); on == nullptr || std::strcmp(on, "1") != 0) return false;
	if (g_live.constant == 0 || g_wide_output != 0) return false;
	const double aspect = g_wide_aspect != 0.0 ? g_wide_aspect : GameAspect;
	auto         size   = RenderSizeFor(height, aspect);
	if (size.height == 0 || size.height < g_live.least) return false;
	if (const auto most = MaxRenderHeight(aspect); size.height > most) size = RenderSizeFor(most, aspect);
	if (width != 0 && size.height == height && FitsRenderTargets(Size {width, height})) size.width = width;
	if (!FitsRenderTargets(size)) return false;
	const Size before = {RenderWidthNow(), RenderHeightNow()};
	if (before.width == size.width && before.height == size.height) return true;
	if (g_vivo.on) { // (menu-22: the game's own thread takes it, whole, at its next frame)
		if (size.height > GameOutputHeight()) return false;
		g_now_render = size;
		AskLiveSize();
		return true;
	}
	namespace Mem = Libs::LibKernel::Memory;
	const uint32_t pair[2] {size.width, size.height};
	bool ok = GuestStore(g_live.constant, pair, sizeof(pair)) && // (parpadeo-23: the eboot's data is not in the backing store)
	          GuestStore(g_live.widths + g_live.mode * sizeof(uint32_t), &size.width, 4) &&
	          GuestStore(g_live.heights + g_live.mode * sizeof(uint32_t), &size.height, 4);
	uint64_t renderer = 0;
	if (ok && Mem::NativeGuardedRead(&renderer, reinterpret_cast<const void*>(0x900000000ull + 0x2f0a988ull), 8) &&
	    renderer >= 0x10000) {
		const int32_t stale = 0; // (a mode no table has: the next frame rebuilds at the mode in use)
		ok = GuestStore(renderer + 0x3c, &stale, sizeof(stale));
	} else {
		ok = false;
	}
	if (ok) {
		g_now_render = size;
		if (g_lod_render_height != 0) g_lod_render_height = size.height; // (texturas nitidas, as the old fork)
		// (revision 17/12) The upscaler's texture LOD bias follows the 3D (Install sets it at boot from the same pair): left
		// at the boot's, a lower 3D read its materials too sharp (shimmer), a higher one too blurred.
		if (DemonsSoulsSuperResolution::Active()) SetLodBias(size.height, GameOutputHeight());
	}
	std::printf("[pantalla-vivo] 3D %ux%u -> %ux%u, salida %ux%u; %s; VRAM %llu MiB\n", before.width, before.height, size.width,
	            size.height, GameOutputWidth(), GameOutputHeight(),
	            ok ? "el juego rehace sus render targets en el proximo fotograma" : "NO aplicada (escritura rechazada)", VramMiB());
	std::fflush(stdout);
	return ok;
}

// One 8-byte store of an imm64 of the game's code (PrepareOutputLive checked it is within a cache line).
namespace {
bool CodeWrite64(uint64_t at, uint64_t value) {
	namespace VM = Common::VirtualMemory;
	VM::Mode old = VM::Mode::ExecuteRead;
	if (!VM::Protect(at, 8, VM::Mode::ExecuteReadWrite, &old)) return false;
	*reinterpret_cast<volatile uint64_t*>(at) = value;
	(void)VM::Protect(at, 8, old);
	(void)VM::FlushInstructionCache(at, 8);
	return true;
}
} // namespace

// (pantalla-vivo, traído de todojuegos67-bot/kytyps5, GPL-2.) KYTY_PANTALLA_VIVO=1: the game's frame after its upscaler
// at `height` (16:9) while playing, up to the boot's output. Written: the record builders' fixed pair (PrepareOutputLive's
// places, one 8-byte store each; the setter and the constructor run only on a rebuild, the query every frame) and the
// renderer's mode made stale (renderer+0x3c), so that the game's own mode change path rebuilds its targets on its thread
// at its next frame (FUN_009fe5b0 -> FUN_0090a600 -> FUN_0090c430), as SetRenderHeightLive. The PSML context (made once
// at the boot size: the largest) is kept; the packets and the mip bias take the size in use (g_output_live, libPsml.cpp).
// The emulator sees new targets as on an area load: nothing of the weave or of the GPU command reader changes (the
// packets are written by the game's thread into its own command buffer, the weave reads those bytes as before). The old
// targets' images: the texture cache deletes an image another one overlaps once unused NumFramesBeforeRemoval frames (the
// game remakes them in its same pool), the rest by its collector. Above the boot's output: refused (what the game made
// once - the PSML context, FUN_00bd0eb0's and FUN_00dedb80's targets - is of that size and would be written past).
const char* SetOutputSizeLive(uint32_t height) {
	if (const char* on = std::getenv("KYTY_PANTALLA_VIVO"); on == nullptr || std::strcmp(on, "1") != 0) return "apagado (KYTY_PANTALLA_VIVO)";
	if (g_out_sites.setter == 0 || g_live.constant == 0) return "sin los sitios del tamano de salida (otra version, aspecto ancho o sin la ruta del reescalador)";
	if (g_vivo.on) { // (menu-22) any height, up and down
		const uint32_t h = std::clamp(height, DemonsSoulsHdOutput::HdHeight, OutputHeight);
		if (height == 0) return "altura desconocida";
		if (h == GameOutputHeight()) return nullptr;
		const uint32_t ow = GameOutputWidth(), oh = GameOutputHeight();
		g_now_output = Size {static_cast<uint32_t>(std::lround(h * 16.0 / 9.0 / 2.0)) * 2u, h};
		if (g_now_render.load().height > h) g_now_render = RenderSizeFor(h); // (la 3D nunca por encima de su salida; el menu la pone despues)
		AskLiveSize();
		std::printf("[pantalla-vivo] salida %ux%u -> %ux%u pedida\n", ow, oh, g_now_output.load().width, g_now_output.load().height);
		std::fflush(stdout);
		return nullptr;
	}
	const uint32_t boot = BootOutputHeight();
	if (height == 0 || height > boot) return "mayor que la salida del arranque (lo que el juego hizo una vez es de ese tamano)";
	if (height < LeastRenderHeight) return "menor de 360";
	const uint32_t width = static_cast<uint32_t>(std::lround(height * 16.0 / 9.0 / 2.0)) * 2u;
	const uint32_t ow = GameOutputWidth(), oh = GameOutputHeight();
	if (width == ow && height == oh) return nullptr;
	// The 3D must stay within the output: the caller keeps its ratio (SetRenderHeightLive), which the super resolution's
	// least height may refuse.
	const uint32_t r3d = RenderHeightNow();
	if (r3d > height && static_cast<uint32_t>(std::lround(static_cast<double>(r3d) * height / oh)) < g_live.least)
		return "la 3D quedaria por encima de la salida (por debajo del minimo del reescalador)";
	const unsigned long long vram0 = VramMiB();
	const uint64_t           pair  = static_cast<uint64_t>(height) << 32u | width;
	if (!CodeWrite64(g_out_sites.setter + 2, pair) || !CodeWrite64(g_out_sites.builder + 2, pair) ||
	    !CodeWrite64(g_out_sites.query + 2, pair))
		return "no se pudo escribir el codigo del juego (VirtualProtect)";
	g_now_output = Size {width, height};
	if (g_lod_display_height != 0) g_lod_display_height = height; // (texturas nitidas, as the old fork)
	g_output_live.store(static_cast<uint64_t>(width) << 32u | height, std::memory_order_relaxed);
	if (DemonsSoulsSuperResolution::Active()) SetLodBias(r3d, height);
	namespace Mem = Libs::LibKernel::Memory;
	uint64_t renderer = 0;
	bool     stale    = false;
	if (Mem::NativeGuardedRead(&renderer, reinterpret_cast<const void*>(0x900000000ull + 0x2f0a988ull), 8) && renderer >= 0x10000) {
		const int32_t zero = 0;
		stale              = GuestStore(renderer + 0x3c, &zero, sizeof(zero));
	}
	std::printf("[pantalla-vivo] salida %ux%u -> %ux%u, 3D %ux%u (la ajusta el menu despues); %s; VRAM antes %llu MiB\n", ow, oh, width,
	            height, RenderWidthNow(), r3d,
	            stale ? "el juego rehace sus render targets en el proximo fotograma" : "se rehace con el siguiente cambio de 3D",
	            vram0);
	std::fflush(stdout);
	// VRAM after: once the game rebuilt and the cache let the old targets go (NumFramesBeforeRemoval frames and more).
	std::thread([w = width, h = height, vram0] {
		std::this_thread::sleep_for(std::chrono::seconds(5));
		std::printf("[pantalla-vivo] salida %ux%u, 3D %ux%u: VRAM despues (5 s) %llu MiB (antes %llu)\n", w, h, RenderWidthNow(),
		            RenderHeightNow(), VramMiB(), vram0);
		std::fflush(stdout);
	}).detach();
	return nullptr;
}

// Traído de todojuegos67-bot/kytyps5 (GPL-2): InstallForcedMode (KYTY_DS_FORCE_MODE) e InstallSixtyStep (KYTY_DS_SIXTY_STEP).
namespace {

// The save's graphics mode read: call (read int); mov r13d, [rbp - 0x218]; mov rdi, r12; call; xor eax, eax;
// cmp r13d, 1; mov edi, 4; mov [r15 + 0x64], r13d.
constexpr std::string_view SavedModeRead =
    "e8 ?? ?? ?? ?? 44 8b ad e8 fd ff ff 4c 89 e7 e8 ?? ?? ?? ?? 31 c0 41 83 fd 01 bf 04 00 00 00 45 89 6f 64";
// The default from the system's game preset: mov r12d, 2; call IsTrinity; test al, al; jne store; mov eax, [rbp-0x54];
// test; je; xor r12d, r12d; cmp eax, 1; setne r12b; store: mov [r14 + 0x64], r12d.
constexpr std::string_view PresetMode =
    "41 bc 02 00 00 00 e8 ?? ?? ?? ?? 84 c0 75 11 8b 45 ac 85 c0 74 1a 45 31 e4 83 f8 01 41 0f 95 c4 45 89 66 64";
// The per-mode render setter's step and flip rate tables (InstallSixtyStep).
constexpr std::string_view SixtyStepSite = "48 8d 0d ?? ?? ?? ?? c5 fa 10 04 81 48 8d 0d ?? ?? ?? ?? 8b 34 81 c5 fa 11 47 28";

// The step / flip rate tables InstallSixtyStep makes 59.94 / 0 (false: KYTY_DS_SIXTY_STEP=0, or not a known build).
bool SixtyTables(const Program& program, uint64_t* rates_at, uint64_t* flips_at, const char** why) {
	const char* setting = std::getenv("KYTY_DS_SIXTY_STEP");
	if (setting != nullptr && std::strcmp(setting, "0") == 0) return *why = "KYTY_DS_SIXTY_STEP=0", false;
	const auto site = GuestCode::FindUnique(program, GuestCode::Pattern(SixtyStepSite));
	if (!site) return *why = "the render setter of a known build not found", false;
	*rates_at = RipTarget(*site, 3, 7);
	*flips_at = RipTarget(*site, 15, 19);
	if (!Readable(*rates_at, 16) || !Readable(*flips_at, 16)) return *why = "the mode tables are not readable", false;
	float   rates[4] {};
	int32_t flips[4] {};
	std::memcpy(rates, reinterpret_cast<const void*>(*rates_at), sizeof(rates));
	std::memcpy(flips, reinterpret_cast<const void*>(*flips_at), sizeof(flips));
	// (Already 59.94 / 0 everywhere: InstallSixtyStep ran. Else the game's own tables, as 01.007.000 has them.)
	const bool done = rates[3] == rates[0] && flips[2] == 0 && flips[3] == 0;
	if (rates[0] < 59.0f || rates[0] > 60.5f || flips[0] != 0 || (!done && flips[2] != 1)) {
		static thread_local char text[96];
		std::snprintf(text, sizeof(text), "unexpected mode tables (%.2f, flip %d/%d)", static_cast<double>(rates[0]), flips[0], flips[2]);
		return *why = text, false;
	}
	return true;
}

// (cine-auto, 20/12) [Ghidra 01.007.000] The game's graphics presets: FUN_0003d610 loads six of them (0x2850 bytes each,
// the array at obj+0x73e8; obj = q[eboot+0x2ee5228]): 1 RenderConfig_PS5_Perf, 2 RenderConfig_PS5_High, 3
// RenderConfig_PS5_CharacterCreator, 4 RenderConfig_PS5_Trinity (PS5 Pro; otherwise Perf again), 5
// RenderConfig_PS5_LowEnergy. FUN_000b43a0 maps the options' mode ([r15+0x64]: 0 performance, 1 cinematic, 2 PS5 Pro)
// to preset 1 / 2 / 4 and FUN_00041db0 applies it (obj+0x73e0 = the preset in use). The display mode: FUN_009fe5b0 every
// frame takes r_Wants4K (DAT_02f14870) if set, else r_Wants4K_Game (DAT_02f14878), else 3, and FUN_0090a600 rebuilds the
// render targets when it differs from renderer+0x3c (renderer = q[eboot+0x2f0a988]). Log 20261220-224253-683: Cinematic
// chosen in the game's menu went from display mode 5 (DLSS 2560x1440 -> 3840x2160) to 4 (3840x2160 native, no
// upscaler): VRAM 12.0 -> 14.3 GB (over the 13 GB total) and 47 fps; RenderConfig_PS5_High now asks for mode 5 too
// (gameArgs.cpp). This watcher logs every change: [modo-vivo].
constexpr uint64_t GuestBase = 0x900000000ull, RendererPtr = 0x2f0a988ull, PresetsPtr = 0x2ee5228ull, PresetInUse = 0x73e0;

const char* PresetName(int preset) {
	switch (preset) {
		case 1: return "rendimiento (RenderConfig_PS5_Perf)";
		case 2: return "cinematico (RenderConfig_PS5_High)";
		case 3: return "creador de personaje (RenderConfig_PS5_CharacterCreator)";
		case 4: return "PS5 Pro (RenderConfig_PS5_Trinity)";
		case 5: return "bajo consumo (RenderConfig_PS5_LowEnergy)";
		default: return "desconocido";
	}
}

bool ReadGuest(uint64_t address, void* out, size_t size) {
	return Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(address), size);
}

// The game's preset (1-5) and display mode (1-5) now; 0 where not readable yet.
void ReadGameMode(int* preset, int* mode) {
	*preset = *mode = 0;
	uint64_t obj = 0, renderer = 0;
	int32_t  v   = 0;
	if (ReadGuest(GuestBase + PresetsPtr, &obj, 8) && obj >= 0x10000 && ReadGuest(obj + PresetInUse, &v, 4) && v >= 1 && v <= 5) *preset = v;
	if (ReadGuest(GuestBase + RendererPtr, &renderer, 8) && renderer >= 0x10000 && ReadGuest(renderer + 0x3c, &v, 4) && v >= 1 && v <= 5)
		*mode = v;
}

void VideoMemory(unsigned long long* used, unsigned long long* budget) {
	uint64_t u = 0, b = 0;
	if (!LocalPlatform::QueryVideoMemory(&u, &b)) u = b = 0;
	*used = u >> 20u, *budget = b >> 20u;
}

std::string ModeText(int preset, int mode) {
	char line[256];
	const uint32_t w = mode == 4 ? ModeWidths[3] : RenderWidthNow(), h = mode == 4 ? ModeHeights[3] : RenderHeightNow();
	std::snprintf(line, sizeof(line), "modo del juego %s, display mode %d, 3D %ux%u%s, salida %ux%u", PresetName(preset), mode, w, h,
	              mode == 4 ? " NATIVA (sin reescalador)" : mode == 5 && DemonsSoulsSuperResolution::GameUpscalerOn() ? " (reescalador)" : "",
	              GameOutputWidth(), GameOutputHeight());
	return line;
}

void StartModeWatch() {
	static std::atomic<bool> started {false};
	if (started.exchange(true)) return;
	if (const char* v = std::getenv("KYTY_MODO_VIVO"); v != nullptr && v[0] == '0') return;
	std::thread([] {
		int                preset = 0, mode = 0;
		unsigned long long used = 0, budget = 0;
		for (unsigned tick = 0;; tick++) {
			std::this_thread::sleep_for(std::chrono::milliseconds(250));
			int p = 0, m = 0;
			ReadGameMode(&p, &m);
			if (p == 0 || m == 0) continue; // (not running yet, or renderer+0x3c stale while a live 3D change rebuilds)
			g_display_mode.store(m, std::memory_order_relaxed);
			if (p == preset && m == mode) {
				if (tick % 4 == 0) VideoMemory(&used, &budget); // (the "before" of the next change, once a second)
				continue;
			}
			if (preset == 0) {
				VideoMemory(&used, &budget);
				std::printf("[modo-vivo] inicio: %s | VRAM %llu / %llu MiB\n", ModeText(p, m).c_str(), used, budget);
			} else {
				std::printf("[modo-vivo] cambio en el menu del juego: %s -> %s, display mode %d -> %d | %s | VRAM antes %llu / %llu MiB%s\n",
				            PresetName(preset), PresetName(p), mode, m, ModeText(p, m).c_str(), used, budget,
				            m == 4 ? " | AVISO: display mode 4 = 3D 3840x2160 nativa sin reescalador (RenderConfig_PS5_High sin "
				                     "redirigir: KYTY_CINE_SR=0 o sin la ruta del reescalador)"
				                   : "");
				const unsigned long long before = used;
				std::thread([p, m, before] {
					std::this_thread::sleep_for(std::chrono::seconds(5));
					unsigned long long u = 0, b = 0;
					VideoMemory(&u, &b);
					std::printf("[modo-vivo] 5 s despues: %s | VRAM %llu / %llu MiB (antes %llu, %+lld MiB)\n", ModeText(p, m).c_str(), u, b,
					            before, static_cast<long long>(u) - static_cast<long long>(before));
					std::fflush(stdout);
				}).detach();
			}
			std::fflush(stdout);
			preset = p, mode = m;
		}
	}).detach();
}

} // namespace

void InstallForcedMode(Program* program) {
	if (program == nullptr || !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin") return;
	StartModeWatch(); // (cine-auto) [modo-vivo]: the game's preset / display mode, also without KYTY_DS_FORCE_MODE
	const char* setting = std::getenv("KYTY_DS_FORCE_MODE");
	if (setting == nullptr || *setting == 0) return;
	const std::string_view name(setting);
	uint32_t               value = 0;
	if (name == "cinematic") {
		value = 1;
	} else if (name != "performance") {
		std::printf("Demon's Souls mode: KYTY_DS_FORCE_MODE=%s is not cinematic or performance; the game's choice kept\n",
		            setting);
		return;
	}
	// (cine-auto, 20/12) The launcher's automatic cinematic (KYTY_DS_FORCE_MODE_AUTO=1, ds-settings.cpp CineAutoReason)
	// only where it keeps its promises: no 30 cap (the 59.94 step, InstallSixtyStep after this) and the upscaler's 3D (the
	// PS5 Pro path with RenderConfig_PS5_High at display mode 5). Else the performance mode, as before.
	const bool high_sr = GameArgs::HighConfigToTrinity();
	if (const char* a = std::getenv("KYTY_DS_FORCE_MODE_AUTO"); value == 1 && a != nullptr && a[0] == '1') {
		uint64_t    rates_at = 0, flips_at = 0;
		const char* why      = nullptr;
		if (!SixtyTables(*program, &rates_at, &flips_at, &why)) {
		} else if (!DemonsSoulsSuperResolution::Active()) {
			why = "sin la ruta del reescalador (PS5 Pro): el cinematico seria 3840x2160 nativo (display mode 4)";
		} else if (!high_sr) {
			why = "KYTY_CINE_SR=0: el cinematico seria 3840x2160 nativo (display mode 4)";
		}
		if (why != nullptr) {
			std::printf("[modo-arranque] cinematico automatico NO aplicado (%s): el juego arranca en su modo rendimiento\n", why);
			value = 0;
		}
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
	if (value == 1 && high_sr) {
		std::printf("Demon's Souls mode: the game starts in its cinematic mode (KYTY_DS_FORCE_MODE; still changeable in its options): "
		            "its RenderConfig_PS5_High at display mode 5, the 3D %ux%u %s (no 30 cap: KYTY_DS_SIXTY_STEP)\n",
		            RenderWidthNow(), RenderHeightNow(),
		            DemonsSoulsSuperResolution::GameUpscalerOn() ? "from the upscaler" : "with the game's TAA (no upscaler chosen)");
		return;
	}
	const char* ratio = std::getenv("KYTY_UPSCALE_RATIO");
	std::printf("Demon's Souls mode: the game starts in its %s mode (KYTY_DS_FORCE_MODE; still changeable in its options)%s\n",
	            value == 1 ? "cinematic" : "performance",
	            value == 1 && (ratio == nullptr || *ratio == 0 || !high_sr) ? ", native 3840x2160" : "");
}

// KYTY_DS_SIXTY_STEP (default on, =0 the game's): the per-mode render setter (01.007.000 eboot 0x90090b3a0) reads a
// frame rate {59.94, 59.94, 29.97, 19.98} (render setup +0x28: the time step 1/rate, eboot 0x900b280e0, that the logo,
// menus, movies and cutscene sequencers advance by each frame) and a flip rate {0, 0, 1, 2} (sceVideoOutSetFlipRate)
// by mode. On the emulator's virtual vblank the flips stay at 60, so Cinematic's 1/30 step ran them twice too fast:
// every mode gets the performance mode's 59.94 and flip rate 0 (Cinematic keeps its 4K picture).
void InstallSixtyStep(Program* program) {
	if (program == nullptr || !Libs::Graphics::DemonsSouls::IsSupportedGame() || program->file_name.filename() != "eboot.bin") return;
	uint64_t    rates_at = 0, flips_at = 0;
	const char* why      = nullptr;
	if (!SixtyTables(*program, &rates_at, &flips_at, &why)) {
		if (std::strcmp(why, "KYTY_DS_SIXTY_STEP=0") != 0) std::printf("Demon's Souls step: %s; the game's step kept\n", why);
		return;
	}
	float   rates[4] {};
	int32_t flips[4] {};
	std::memcpy(rates, reinterpret_cast<const void*>(rates_at), sizeof(rates));
	std::memcpy(flips, reinterpret_cast<const void*>(flips_at), sizeof(flips));
	for (int i = 1; i < 4; i++) {
		rates[i] = rates[0];
		flips[i] = 0;
	}
	std::memcpy(reinterpret_cast<void*>(rates_at), rates, sizeof(rates));
	std::memcpy(reinterpret_cast<void*>(flips_at), flips, sizeof(flips));
	std::printf("Demon's Souls step: every graphics mode at the 59.94 fps step and flip rate 0 (Cinematic's 1/30 step "
	            "and 30 fps flips off; KYTY_DS_SIXTY_STEP=0: the game's)\n");
}

} // namespace Loader::DemonsSoulsRenderSize
