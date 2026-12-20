#include "common/archive.h"
#include "common/assert.h"
#include "local/mem-guard.h"
#include "local/frame-gen.h"
#include "common/common.h"
#include "common/dateTime.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/magicEnum.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "common/virtualMemory.h"
#include "emulator.h"
#include "kytyGitVersion.h"
#include "local-platform.h"
#include "speculation-ram-gate.h"
#include "weave.h"

#include <atomic>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <fmt/format.h>

#if defined(KYTY_MIMALLOC)
#include <malloc.h>
#include <mimalloc.h>
#include <new>

// The executable's operator new/delete (this translation unit only): mimalloc's under KYTY_SPECULATE=4, else the CRT
// heap's (KYTY_MIMALLOC=1 / 0 chooses either), chosen at the first allocation from the environment and kept for the
// process (a block is always freed by the heap that made it; a boot in mode 0 switched live to 4 keeps the CRT heap).
// Mode 4's eight threads allocate and free on the CRT heap's locks, and after the shader plan sweep frees its ~3.4K
// plans (a million small blocks) the CRT heap stays slow: the stone arch, mode 4, 12 x 20 s: CRT heap 36.1 fps after the
// sweep, 54.5 without it, mimalloc 58.1 through it (the Segment Heap 57.7). Plain pages, mimalloc's default options.
static std::atomic<int> g_kyty_mimalloc {-1}; // (-1: not chosen yet; then 0 / 1)
static bool KytyMimalloc() noexcept {
	if (const int chosen = g_kyty_mimalloc.load(std::memory_order_relaxed); chosen >= 0) return chosen != 0;
	const bool use = [] {
		const char* value = std::getenv("KYTY_MIMALLOC");
		if (value != nullptr && *value != '\0') return value[0] != '0';
		const char* mode = std::getenv("KYTY_SPECULATE");
		// (Not when mode 4 stands down for this PC's memory: speculation-ram-gate.h.)
		return mode != nullptr && mode[0] == '4' && mode[1] == '\0' && !SpeculationRamGate::StandsDown();
	}();
	g_kyty_mimalloc.store(use ? 1 : 0, std::memory_order_relaxed);
	return use;
}
static void* KytyAlloc(std::size_t size) noexcept {
	return KytyMimalloc() ? mi_malloc(size) : std::malloc(size == 0 ? 1 : size);
}
static void* KytyAllocAligned(std::size_t size, std::align_val_t align) noexcept {
	return KytyMimalloc() ? mi_malloc_aligned(size, static_cast<std::size_t>(align))
	                      : _aligned_malloc(size == 0 ? 1 : size, static_cast<std::size_t>(align));
}
static void KytyFree(void* p) noexcept {
	if (KytyMimalloc()) mi_free(p); else std::free(p);
}
static void KytyFreeAligned(void* p) noexcept {
	if (KytyMimalloc()) mi_free(p); else _aligned_free(p);
}
// (Built without exceptions: an allocation that fails ends the process, as an uncaught std::bad_alloc would.)
static void* KytyNew(std::size_t size) {
	if (void* p = KytyAlloc(size)) return p;
	std::abort();
}
static void* KytyNewAligned(std::size_t size, std::align_val_t align) {
	if (void* p = KytyAllocAligned(size, align)) return p;
	std::abort();
}

void* operator new(std::size_t size) { return KytyNew(size); }
void* operator new[](std::size_t size) { return KytyNew(size); }
void* operator new(std::size_t size, const std::nothrow_t&) noexcept { return KytyAlloc(size); }
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept { return KytyAlloc(size); }
void* operator new(std::size_t size, std::align_val_t align) { return KytyNewAligned(size, align); }
void* operator new[](std::size_t size, std::align_val_t align) { return KytyNewAligned(size, align); }
void* operator new(std::size_t size, std::align_val_t align, const std::nothrow_t&) noexcept {
	return KytyAllocAligned(size, align);
}
void* operator new[](std::size_t size, std::align_val_t align, const std::nothrow_t&) noexcept {
	return KytyAllocAligned(size, align);
}
void operator delete(void* p) noexcept { KytyFree(p); }
void operator delete[](void* p) noexcept { KytyFree(p); }
void operator delete(void* p, std::size_t) noexcept { KytyFree(p); }
void operator delete[](void* p, std::size_t) noexcept { KytyFree(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { KytyFree(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { KytyFree(p); }
void operator delete(void* p, std::align_val_t) noexcept { KytyFreeAligned(p); }
void operator delete[](void* p, std::align_val_t) noexcept { KytyFreeAligned(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { KytyFreeAligned(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { KytyFreeAligned(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { KytyFreeAligned(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { KytyFreeAligned(p); }
#endif

using namespace Common;
using namespace Emulator;

static std::string GetBuildString() {
	Date date = Date::FromMacros(std::string(__DATE__));

#if KYTY_BUILD == KYTY_BUILD_DEBUG
	std::string type = "Debug";
#elif KYTY_BUILD == KYTY_BUILD_RELEASE
	std::string type = "Release";
#else
	std::string type = "????";
#endif
#if defined(KYTY_STEAM_DECK)
	type += " (Steam Deck)";
#endif

	std::string compiler =
	    Debug::GetCompiler() + "-" + Debug::GetLinker() + "-" + Debug::GetBitness();

	std::string str =
	    fmt::format("{}, {}, ver = {}, git = {}, date = {}", type.c_str(), compiler.c_str(),
	                KYTY_VERSION, KYTY_GIT_VERSION, date.ToString().c_str());

	return str;
}

static void PrintUsage() {
	::printf("%s\n", GetBuildString().c_str());
	::printf("kyty_emulator --game <dir|elf|zar|exfat> [options]\n\n");
	::printf("Options:\n");
	::printf("  --game <dir|elf|zar|exfat>           Game directory, ELF, ZArchive (.zar) or exFAT image (.exfat/.img) to load.\n");
	::printf("                                       (KYTY_GAME_IMAGE=<image> replaces --game, for tests.)\n");
	::printf("  --game-patch <json>                  ETAHen cheat file.\n");
	::printf("  --screen-width <num>                 Window width. Default: 1280.\n");
	::printf("  --screen-height <num>                Window height. Default: 720.\n");
	::printf(
	    "  --user-name <name>                   Local user name (1-16 bytes). Default: Kyty.\n");
	::printf("  --user-id <num>                      Local user ID. Default: %d.\n",
	         Config::DEFAULT_USER_ID);
	::printf(
	    "  --present-mode <value>               Fifo, Mailbox, or Immediate. Default: Fifo.\n");
	::printf(
	    "  --gpu <index>                        Vulkan physical device index. Default: auto.\n");
	::printf("  --fullscreen                         Run in borderless desktop fullscreen.\n");
	::printf("  --hdr                                Enable HDR10 output when supported.\n");
	::printf("  --hdr-max-nits <num>                 HDR peak luminance the game is told.\n"
	         "                                       Default: the display's (Windows), else 1000.\n");
	::printf("  --hdr-full-frame-nits <num>          HDR full-frame peak luminance. Default: the\n"
	         "                                       display's (Windows), else 80.\n");
	::printf("  --hdr-min-nits <num>                 HDR black level. Default: the display's, else 0.\n");
	::printf("  --hdr-source-nits <num>              HDR highlights up to this peak are fitted to the\n"
	         "                                       display's (BT.2390); 0: shown as they are. Default: 10000.\n");
	::printf("  --vblank-frequency <num>             Virtual vblank frequency. Default: 60.\n");
	::printf("  --console-language <0-29>            Console language. Default: 1 (English US).\n");
	::printf("  --vulkan-validation <true|false>     Enable Vulkan validation.\n");
	::printf("  --gpu-assisted-validation <t|f>      Bounds-check shader accesses on the GPU.\n"
	         "                                       Implies --vulkan-validation; very slow.\n");
	::printf("  --shader-validation <true|false>     Enable shader validation.\n");
	::printf("  --shader-optimization-type <value>   None, Size, or Performance.\n");
	::printf("  --shader-log-direction <value>       Silent, Console, or File.\n");
	::printf("  --shader-log-folder <path>           Shader log output folder.\n");
	::printf("  --command-buffer-dump <true|false>   Enable command buffer dumps.\n");
	::printf("  --command-buffer-dump-folder <path>  Command buffer dump folder.\n");
	::printf("  --graphics-debug-dump <true|false>   Enable graphics debug dumps.\n");
	::printf("  --printf-direction <value>           Silent, Console, or File.\n");
	::printf("  --printf-output-file <path>          Guest printf output file.\n");
	::printf("  --profiler-direction <value>         None or Network.\n");
	::printf("  --spirv-debug-printf <true|false>    Enable SPIR-V debug printf.\n");
	::printf(
	    "  --readback-linear-images <true|false> Read back writable linear images on submit.\n");
	::printf("  --playgo-hack                       Use the supplied PlayGo stub fallback.\n");
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	::printf("  --redzone                            Protect the guest SysV red zone.\n");
#endif
	::printf("  --keymap <Control=Input>             DualSense mapping; may be repeated.\n");
	::printf("  --rd                                 Enable RenderDoc capture.\n");
}

static bool NextArg(int argc, char* argv[], int& index, std::string& out) {
	if (index + 1 >= argc) {
		return false;
	}

	index++;
	out = argv[index];
	return true;
}

static bool ParseBool(const std::string& value, bool& out) {
	if (Common::EqualNoCase(value, "true") || value == "1" || Common::EqualNoCase(value, "yes") ||
	    Common::EqualNoCase(value, "on")) {
		out = true;
		return true;
	}

	if (Common::EqualNoCase(value, "false") || value == "0" || Common::EqualNoCase(value, "no") ||
	    Common::EqualNoCase(value, "off")) {
		out = false;
		return true;
	}

	return false;
}

template <typename E>
static bool ParseEnum(const std::string& value, E& out) {
	auto enum_value = magic_enum::enum_cast<E>(value.c_str());
	if (!enum_value.has_value()) {
		return false;
	}

	out = enum_value.value();
	return true;
}

static bool ParseConsoleLanguage(const std::string& value, uint32_t& out) {
	uint32_t language = 0;
	auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), language);
	if (error != std::errc {} || end != value.data() + value.size() ||
	    language > Config::MAX_CONSOLE_LANGUAGE) {
		return false;
	}
	out = language;
	return true;
}

static bool ParseUserId(const std::string& value, int32_t& out) {
	int32_t user_id   = 0;
	auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), user_id);
	if (error != std::errc {} || end != value.data() + value.size() ||
	    !Config::IsConfiguredUserIdValid(user_id)) {
		return false;
	}
	out = user_id;
	return true;
}

static bool ParseArgs(int argc, char* argv[], RunOptions& options, bool& show_help) {
	show_help = false;

	for (int i = 1; i < argc; i++) {
		std::string arg = std::string(argv[i]);
		std::string value;

		if (arg == "--help" || arg == "-h") {
			show_help = true;
			continue;
		}

		if (arg == "--rd") {
			options.config.renderdoc_enabled = true;
			continue;
		}

		if (arg == "--fullscreen") {
			options.config.fullscreen_enabled = true;
			continue;
		}

		if (arg == "--hdr") {
			options.config.hdr_enabled = true;
			continue;
		}

		if (arg == "--playgo-hack") {
			options.config.playgo_hack_enabled = true;
			continue;
		}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (arg == "--redzone") {
			options.config.red_zone_protection_enabled = true;
			continue;
		}
#endif

		if (!Common::StartsWith(arg, "--")) {
			::printf("game input must be provided with --game\n");
			return false;
		}

		if (!NextArg(argc, argv, i, value)) {
			::printf("missing value for %s\n", arg.c_str());
			return false;
		}

		if (arg == "--game") {
			if (!options.app0_dir.empty()) {
				::printf("--game can only be specified once\n");
				return false;
			}

			// (exfat) KYTY_GAME_IMAGE=<.exfat/.img/.zar>: the game from that image instead (tests; settings.ini untouched).
			bool from_env = false;
			if (const char* image = std::getenv("KYTY_GAME_IMAGE"); image != nullptr && *image != '\0') {
				::printf("[exfat] KYTY_GAME_IMAGE=%s (en lugar de --game %s)\n", image, value.c_str());
				value    = image;
				from_env = true;
			}
			value = Common::FixFilenameSlash(value);
#if defined(KYTY_DS_PORT)
			// (ruta-juego) The port passes the game folder in UTF-8 (ds-main: Utf8 of the wide path). Made a path from a
			// std::string it went through the ANSI code page: a folder with an accent or any non-ASCII letter ("Demón",
			// "C:\\Users\\José\\...") did not exist here, the emulator returned 1 ("--game must point to an existing
			// directory") and the game never started, while the launcher had found it good (its checks read it in UTF-16).
			const std::filesystem::path game_path = from_env ? std::filesystem::path(value) : Common::PathFromUtf8(value);
#else
			(void)from_env;
			const std::filesystem::path game_path(value);
#endif
			if (Common::File::IsDirectoryExisting(game_path)) {
				options.app0_dir = game_path;
				options.elf      = "/app0/eboot.bin";
			} else if (Common::IsSupportedArchive(game_path) && Common::File::IsFileExisting(game_path)) {
				// A game folder packed into a ZArchive, or an exFAT image of it: mounted read-only, read without extracting it.
				// (The reader kept until the mount takes it: the image's index is read once.)
				static std::shared_ptr<Common::ArchiveReader> kept;
				kept            = Common::OpenArchive(game_path);
				const auto root = Common::MakeArchivePath(game_path);
				if (kept == nullptr || !Common::File::IsFileExisting(root / "eboot.bin")) {
					::printf("Not a game archive (no eboot.bin at its root, or not a valid ZArchive / exFAT image: see the [exfat] line): %s\n",
					         value.c_str());
					std::fflush(stdout);
					return false;
				}
				options.app0_dir = root;
				options.elf      = "/app0/eboot.bin";
			} else if (Common::File::IsFileExisting(game_path)) {
#if defined(KYTY_DS_PORT)
				options.app0_dir = game_path.parent_path(); // (ruta-juego: in its own encoding, as above)
#else
				options.app0_dir = Common::DirectoryWithoutFilename(value);
#endif
				if (options.app0_dir.empty()) {
					options.app0_dir = ".";
				}
				options.elf = "/app0/" + Common::FilenameWithoutDirectory(value);
			} else {
				::printf("--game must point to an existing directory, ELF, .zar or .exfat/.img: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--game-patch") {
			if (!options.game_patch.empty()) {
				::printf("--game-patch can only be specified once\n");
				return false;
			}
			value = Common::FixFilenameSlash(value);
			if (!Common::File::IsFileExisting(value)) {
				::printf("--game-patch must point to an existing file: %s\n", value.c_str());
				return false;
			}
			options.game_patch = value;
		} else if (arg == "--screen-width") {
			options.config.screen_width = static_cast<uint32_t>(Common::ToInt32(value));
		} else if (arg == "--screen-height") {
			options.config.screen_height = static_cast<uint32_t>(Common::ToInt32(value));
		} else if (arg == "--user-name") {
			if (value.empty() || value.size() > Config::MAX_USER_NAME_LENGTH) {
				::printf("invalid user name: must contain 1-%zu bytes\n",
				         Config::MAX_USER_NAME_LENGTH);
				return false;
			}
			options.config.user_name = value;
		} else if (arg == "--user-id") {
			if (!ParseUserId(value, options.config.user_id)) {
				::printf("invalid user ID: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--present-mode") {
			if (!ParseEnum(value, options.config.present_mode)) {
				::printf("invalid present mode: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--gpu") {
			options.config.gpu_index = Common::ToInt32(value);
		} else if (arg == "--hdr-max-nits" || arg == "--hdr-full-frame-nits" || arg == "--hdr-min-nits" ||
		           arg == "--hdr-source-nits") {
			char*       end  = nullptr;
			const float nits = std::strtof(value.c_str(), &end);
			// (Only the black level may be 0, and the source peak: 0 turns the tone mapping off.)
			const bool  zero = arg == "--hdr-min-nits" || arg == "--hdr-source-nits";
			if (end == value.c_str() || *end != '\0' || !((zero ? nits >= 0.0f : nits > 0.0f) && nits <= 10000.0f)) {
				::printf("invalid %s (nits, 0-10000): %s\n", arg.c_str(), value.c_str());
				return false;
			}
			(arg == "--hdr-max-nits"          ? options.config.hdr_max_nits
			 : arg == "--hdr-full-frame-nits" ? options.config.hdr_max_full_frame_nits
			 : arg == "--hdr-min-nits"        ? options.config.hdr_min_nits
			                                  : options.config.hdr_source_nits) = nits;
		} else if (arg == "--vblank-frequency") {
			const int32_t vblank_frequency = Common::ToInt32(value);
			options.config.vblank_frequency =
			    static_cast<uint32_t>(vblank_frequency < 0 ? 0 : vblank_frequency);
		} else if (arg == "--console-language") {
			if (!ParseConsoleLanguage(value, options.config.console_language)) {
				::printf("invalid console language: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--vulkan-validation") {
			if (!ParseBool(value, options.config.vulkan_validation_enabled)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--gpu-assisted-validation") {
			if (!ParseBool(value, options.config.gpu_assisted_validation_enabled)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--shader-validation") {
			if (!ParseBool(value, options.config.shader_validation_enabled)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--shader-optimization-type") {
			if (!ParseEnum(value, options.config.shader_optimization_type)) {
				::printf("invalid shader optimization type: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--shader-log-direction") {
			if (!ParseEnum(value, options.config.shader_log_direction)) {
				::printf("invalid shader log direction: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--shader-log-folder") {
			options.config.shader_log_folder = value;
		} else if (arg == "--command-buffer-dump") {
			if (!ParseBool(value, options.config.command_buffer_dump_enabled)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--command-buffer-dump-folder") {
			options.config.command_buffer_dump_folder = value;
		} else if (arg == "--graphics-debug-dump") {
			if (!ParseBool(value, options.config.graphics_debug_dump_enabled)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--printf-direction") {
			if (!ParseEnum(value, options.config.printf_direction)) {
				::printf("invalid printf direction: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--printf-output-file") {
			options.config.printf_output_file = value;
		} else if (arg == "--profiler-direction") {
			if (!ParseEnum(value, options.config.profiler_direction)) {
				::printf("invalid profiler direction: %s\n", value.c_str());
				return false;
			}
		} else if (arg == "--spirv-debug-printf") {
			if (!ParseBool(value, options.config.spirv_debug_printf_enabled)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--readback-linear-images") {
			if (!ParseBool(value, options.config.readback_linear_images)) {
				::printf("invalid boolean for %s: %s\n", arg.c_str(), value.c_str());
				return false;
			}
		} else if (arg == "--keymap") {
			const auto split = value.find('=');
			if (split == std::string::npos || split == 0 || split + 1 == value.size()) {
				// (Skipped as hostInput.cpp skips a mapping it cannot use: the game still starts.)
				::printf("Input mapping skipped: %s (not <control>=<key>)\n", value.c_str());
			} else {
				options.config.keymap.push_back(value);
			}
		} else {
			::printf("unknown option: %s\n", arg.c_str());
			return false;
		}
	}

	if (options.config.gpu_assisted_validation_enabled) {
		options.config.vulkan_validation_enabled = true;
	}

	return show_help || (!options.app0_dir.empty() && !options.elf.empty());
}

int main(int argc, char* argv[]) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	LocalPlatform::ReleaseRedirectedConsole();
	LocalPlatform::AsyncStdout();
	Common::SetExitDrain(LocalPlatform::DrainStdout);
	// (Registered first, run last: the game's window closes with quick_exit.)
	std::atexit(LocalPlatform::DrainStdout);
	std::at_quick_exit(LocalPlatform::DrainStdout);
#endif
#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX
	// AMD on Linux (RADV): the transfer-only queue family, which RADV shows only when asked to, carries the readbacks of
	// GPU work already done (KYTY_READBACK_QUEUE); without it each waited behind the whole graphics queue. Walking at 1-1
	// on an RX 9070 XT: 44.2 -> 56.3 fps and the 0.1% lows 20 -> 27-29 (dreamerk24m); an RX 9060 XT +19% at the lowest
	// preset (the2ndday; issue #80). Asked for before the driver loads (Mesa 26 reads RADV_EXPERIMENTAL, older Mesa
	// RADV_PERFTEST; other drivers neither), unless the variable is set already. KYTY_RADV_TRANSFER_QUEUE=0: not asked.
	if (const char* ask = std::getenv("KYTY_RADV_TRANSFER_QUEUE"); ask == nullptr || ask[0] != '0') {
		setenv("RADV_EXPERIMENTAL", "transfer_queue", 0);
		setenv("RADV_PERFTEST", "transfer_queue", 0);
	}
#endif
	// (Before the first Init: Linux's write watch takes its weave defaults from it.)
	VirtualMemory::SetWeaveAsked(Weave::Predicted());
	VirtualMemory::Init();
	InitializeThreads();
	// Traído de todojuegos67-bot/kytyps5 (GPL-2): out of memory without a crash, the release-and-retry guard's thread and
	// operator new's handler (local/mem-guard.h); the memory state in fatal messages and crash logs.
	MemGuard::Start();
	MemGuard::LogState("start");
	// KYTY_ALLOC_TRACE=<sizes> (diagnostics, e.g. "112,64,16-256" or "1048576-33554432;2888": ',' or ';' between, sizes
	// of 1 MiB and more as up to 16 ranges): the stacks of heap blocks of those sizes from the start (live `alloctrace
	// dump <path>` writes the live ones); the live `alloctrace start` misses what loading made.
	if (const char* sizes = std::getenv("KYTY_ALLOC_TRACE"); sizes != nullptr && *sizes != '\0')
		std::printf("Allocation trace from start-up (%s): %s\n", sizes,
		            LocalPlatform::StartAllocTrace(sizes) ? "on" : "unavailable");
#if defined(KYTY_MIMALLOC)
	// The heap this process's operator new/delete took (KytyMimalloc: fixed at the first allocation), so a log says
	// which one ran.
	if (KytyMimalloc())
		std::printf("Heap: mimalloc %d.%d.%d (vendored)\n", MI_MALLOC_VERSION / 10000, MI_MALLOC_VERSION / 100 % 100,
		            MI_MALLOC_VERSION % 100);
	else
		std::printf("Heap: CRT\n");
#endif

	RunOptions options;
	bool       show_help = false;

	if (argc < 2) {
		PrintUsage();
		return 0;
	}

	if (!ParseArgs(argc, argv, options, show_help)) {
		PrintUsage();
		return 1;
	}

	if (show_help) {
		PrintUsage();
		return 0;
	}

	LocalPlatform::StartHeapTrimmer();
	Run(options);

	return 0;
}
