// Marvel's Wolverine PC port (-DKYTY_WOLV_PORT=ON): Wolverine.exe, a Windows program without a console. It reads
// settings.ini, shows the launcher, turns the settings into KytyPS5-Frank's command line (wv-settings.cpp BuildLaunch),
// installs the in-game F1 menu and runs the emulator's own main.
#if !defined(_WIN32)
#error "The Wolverine PC port is Windows only (KYTY_WOLV_PORT)"
#endif

// The emulator's main, renamed: Wolverine.exe's wmain below runs it.
#define wmain KytyEmulatorWMain
#include "../main.cpp"
#undef wmain

#include "port-wolv/wv-i18n.h"
#include "port-wolv/wv-port.h"
#include "port-wolv/wv-settings.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi.h>
#include <intrin.h>
#include <shobjidl.h>

#include <io.h>
#include <fcntl.h>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

namespace {

std::string WvUtf8(const std::wstring& w) {
	if (w.empty()) return {};
	const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
	std::string s(static_cast<size_t>(n), '\0');
	WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
	return s;
}

std::wstring WvWide(const std::string& s) {
	if (s.empty()) return {};
	const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
	std::wstring w(static_cast<size_t>(n), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
	return w;
}

bool WvIsGame(const std::string& path) {
	if (path.empty()) return false;
	std::error_code ec;
	const auto      p = std::filesystem::path(reinterpret_cast<const char8_t*>((path).c_str()));
	if (std::filesystem::is_directory(p, ec)) return std::filesystem::exists(p / "eboot.bin", ec);
	return std::filesystem::is_regular_file(p, ec) && p.extension() == ".zar";
}

std::string WvPickFolder() {
	std::string result;
	const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
	IFileOpenDialog* dialog = nullptr;
	if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
		DWORD options = 0;
		dialog->GetOptions(&options);
		dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
		dialog->SetTitle(WvWide(Port::I18n::T("Carpeta del juego (la que tiene eboot.bin)")).c_str());
		if (SUCCEEDED(dialog->Show(nullptr))) {
			IShellItem* item = nullptr;
			if (SUCCEEDED(dialog->GetResult(&item))) {
				PWSTR path = nullptr;
				if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
					result = WvUtf8(path);
					CoTaskMemFree(path);
				}
				item->Release();
			}
		}
		dialog->Release();
	}
	if (SUCCEEDED(init)) CoUninitialize();
	return result;
}

Port::PcInfo WvDetectPc() {
	Port::PcInfo pc;
	// CPU: vendor and name (cpuid).
	int regs[4] = {};
	__cpuid(regs, 0);
	char vendor[13] = {};
	std::memcpy(vendor + 0, &regs[1], 4);
	std::memcpy(vendor + 4, &regs[3], 4);
	std::memcpy(vendor + 8, &regs[2], 4);
	pc.amd_cpu = std::strcmp(vendor, "AuthenticAMD") == 0;
	char brand[49] = {};
	__cpuid(regs, static_cast<int>(0x80000000));
	if (static_cast<unsigned>(regs[0]) >= 0x80000004u) {
		for (int i = 0; i < 3; i++) {
			__cpuid(regs, static_cast<int>(0x80000002 + i));
			std::memcpy(brand + i * 16, regs, 16);
		}
	}
	pc.cpu     = brand[0] != '\0' ? std::string(brand) : std::string(vendor);
	const auto first = pc.cpu.find_first_not_of(' ');
	pc.cpu     = first == std::string::npos ? pc.cpu : pc.cpu.substr(first);
	pc.threads = static_cast<int>(std::thread::hardware_concurrency());
	MEMORYSTATUSEX mem {};
	mem.dwLength = sizeof(mem);
	if (GlobalMemoryStatusEx(&mem)) pc.ram_gb = static_cast<int>((mem.ullTotalPhys + (512ull << 20)) >> 30);
	// Graphics card: the hardware adapter with the most dedicated memory.
	IDXGIFactory1* factory = nullptr;
	if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory)))) {
		IDXGIAdapter1* adapter = nullptr;
		for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; i++) {
			DXGI_ADAPTER_DESC1 d {};
			if (SUCCEEDED(adapter->GetDesc1(&d)) && (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 && d.DedicatedVideoMemory > pc.vram) {
				pc.vram      = d.DedicatedVideoMemory;
				pc.gpu       = WvUtf8(d.Description);
				pc.nvidia    = d.VendorId == 0x10DE;
				pc.amd_gpu   = d.VendorId == 0x1002;
				pc.intel_gpu = d.VendorId == 0x8086;
			}
			adapter->Release();
		}
		factory->Release();
	}
	return pc;
}

void WvSetEnv(const std::string& key, const std::string& value) {
	_wputenv_s(WvWide(key).c_str(), WvWide(value).c_str());
}


// ---- Console + wolverine.log (nothing lost) -------------------------------------------------------------------------
HANDLE g_wv_log = INVALID_HANDLE_VALUE;
HANDLE g_wv_con = INVALID_HANDLE_VALUE;

void WvWriteBoth(const char* data, DWORD n) {
	DWORD w = 0;
	if (g_wv_log != INVALID_HANDLE_VALUE) WriteFile(g_wv_log, data, n, &w, nullptr);
	if (g_wv_con != INVALID_HANDLE_VALUE) WriteFile(g_wv_con, data, n, &w, nullptr);
}

LONG WINAPI WvCrashFilter(EXCEPTION_POINTERS* info) {
	char line[256];
	const int n = std::snprintf(line, sizeof(line), "\nWolverine PC: CIERRE INESPERADO codigo 0x%08lX en 0x%p\n",
	                            info->ExceptionRecord->ExceptionCode, info->ExceptionRecord->ExceptionAddress);
	std::fflush(stdout);
	std::fflush(stderr);
	Sleep(200); // let the pipe thread copy what was already printed
	if (n > 0) WvWriteBoth(line, static_cast<DWORD>(n));
	// The module that holds an address and the offset in it (no dbghelp: the loader's own lists).
	const auto where = [](DWORD64 address, char* out, size_t size) {
		HMODULE module = nullptr;
		char    path[MAX_PATH] {};
		if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		                       reinterpret_cast<LPCSTR>(address), &module) != 0 &&
		    module != nullptr && GetModuleFileNameA(module, path, MAX_PATH) != 0) {
			const char* name = std::strrchr(path, '\\');
			std::snprintf(out, size, "%s+0x%llX", name != nullptr ? name + 1 : path,
			              static_cast<unsigned long long>(address - reinterpret_cast<DWORD64>(module)));
		} else {
			std::snprintf(out, size, "(sin modulo)");
		}
	};
	char module_text[MAX_PATH + 32];
	const auto fault = reinterpret_cast<DWORD64>(info->ExceptionRecord->ExceptionAddress);
	where(fault, module_text, sizeof(module_text));
	int m = std::snprintf(line, sizeof(line), "Wolverine PC: modulo del cierre: %s\n", module_text);
	if (m > 0) WvWriteBoth(line, static_cast<DWORD>(m));
	if (info->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && info->ExceptionRecord->NumberParameters >= 2) {
		m = std::snprintf(line, sizeof(line), "Wolverine PC: acceso %s en 0x%llX\n",
		                  info->ExceptionRecord->ExceptionInformation[0] == 0   ? "de lectura"
		                  : info->ExceptionRecord->ExceptionInformation[0] == 1 ? "de escritura"
		                                                                        : "de ejecucion",
		                  static_cast<unsigned long long>(info->ExceptionRecord->ExceptionInformation[1]));
		if (m > 0) WvWriteBoth(line, static_cast<DWORD>(m));
	}
	// The faulting thread's stack, 16 frames, unwound from the exception's own context (x64 unwind tables).
	CONTEXT context = *info->ContextRecord;
	for (int frame = 0; frame < 16 && context.Rip != 0; frame++) {
		where(context.Rip, module_text, sizeof(module_text));
		m = std::snprintf(line, sizeof(line), "Wolverine PC: pila[%02d] 0x%016llX %s\n", frame,
		                  static_cast<unsigned long long>(context.Rip), module_text);
		if (m > 0) WvWriteBoth(line, static_cast<DWORD>(m));
		DWORD64 image_base = 0;
		PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(context.Rip, &image_base, nullptr);
		if (function == nullptr) {
			// A leaf function: the return address is on top of the stack.
			if (IsBadReadPtr(reinterpret_cast<const void*>(context.Rsp), sizeof(DWORD64)) != 0) break;
			context.Rip = *reinterpret_cast<const DWORD64*>(context.Rsp);
			context.Rsp += sizeof(DWORD64);
			continue;
		}
		PVOID   handler_data = nullptr;
		DWORD64 frame_base   = 0;
		RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, context.Rip, function, &context, &handler_data, &frame_base, nullptr);
	}
	if (g_wv_log != INVALID_HANDLE_VALUE) FlushFileBuffers(g_wv_log);
	return EXCEPTION_CONTINUE_SEARCH;
}

void WvStartConsoleAndLog(const std::filesystem::path& log_path, bool console = true) {
	g_wv_log = CreateFileW(log_path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (console && AllocConsole() != 0) {
		SetConsoleTitleW(L"Wolverine PC - consola");
		SetConsoleOutputCP(CP_UTF8);
		g_wv_con = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
	}
	HANDLE read_end = nullptr, write_end = nullptr;
	SECURITY_ATTRIBUTES sa {sizeof(sa), nullptr, TRUE};
	if (CreatePipe(&read_end, &write_end, &sa, 1 << 20) == 0) return;
	SetStdHandle(STD_OUTPUT_HANDLE, write_end);
	SetStdHandle(STD_ERROR_HANDLE, write_end);
	// A GUI exe starts with stdout/stderr not attached to any file (fd -2): give them a real one first, or the
	// redirection below fails and the first printf of the emulator crashes inside the C runtime.
	FILE* dummy = nullptr;
	freopen_s(&dummy, "NUL", "w", stdout);
	freopen_s(&dummy, "NUL", "w", stderr);
	const int fd = _open_osfhandle(reinterpret_cast<intptr_t>(write_end), _O_TEXT);
	if (fd >= 0) {
		_dup2(fd, _fileno(stdout));
		_dup2(fd, _fileno(stderr));
	}
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	std::setvbuf(stderr, nullptr, _IONBF, 0);
	std::thread([read_end] {
		char  buf[8192];
		DWORD n = 0;
		while (ReadFile(read_end, buf, sizeof(buf), &n, nullptr) != 0 && n > 0) WvWriteBoth(buf, n);
	}).detach();
	SetUnhandledExceptionFilter(WvCrashFilter);
	std::printf("Wolverine PC: arrancando el emulador\n");
}

// ---- The port's default settings (por-defecto\) --------------------------------------------------------------------
// What the release brings as its defaults, taken from the author's own setup (GUARDAR-AJUSTES-POR-DEFECTO.cmd):
// por-defecto\settings.ini (the launcher's) and por-defecto\_SaveData\PPSA03671\<folder> (the game's own options:
// i38-null-prefs\prefs.save and i38-slot1-settings-autosave\settings.save; options only, never a game's progress).
// Copied only where the player has none yet: a player's own settings are never overwritten.
void WvApplyDefaults(const std::filesystem::path& exe_dir) {
	namespace fs = std::filesystem;
	const fs::path  defaults = exe_dir / L"por-defecto";
	std::error_code ec;
	if (!fs::is_directory(defaults, ec)) return;
	if (fs::exists(defaults / L"settings.ini", ec) && !fs::exists(exe_dir / L"settings.ini", ec)) {
		fs::copy_file(defaults / L"settings.ini", exe_dir / L"settings.ini", ec);
		std::printf("Wolverine PC: settings.ini por defecto del port %s\n", ec ? "NO copiado" : "copiado");
	}
	const fs::path saves = defaults / L"_SaveData" / L"PPSA03671";
	if (!fs::is_directory(saves, ec)) return;
	for (const auto& entry: fs::directory_iterator(saves, ec)) {
		if (!entry.is_directory()) continue;
		const fs::path target = exe_dir / L"_SaveData" / L"PPSA03671" / entry.path().filename();
		if (fs::exists(target, ec)) continue; // the player already has these options
		fs::create_directories(target.parent_path(), ec);
		fs::copy(entry.path(), target, fs::copy_options::recursive, ec);
		std::printf("Wolverine PC: opciones del juego por defecto (%s) %s\n", entry.path().filename().string().c_str(),
		            ec ? "NO copiadas" : "copiadas");
	}
}

} // namespace

int wmain(int argc, wchar_t* argv[]) {
	wchar_t module[MAX_PATH * 4] = {};
	GetModuleFileNameW(nullptr, module, static_cast<DWORD>(std::size(module)));
	const auto exe     = std::filesystem::path(module);
	const auto exe_dir = exe.parent_path();
	SetCurrentDirectoryW(exe_dir.c_str()); // caches and logs next to the exe

	WvApplyDefaults(exe_dir); // before the launcher reads settings.ini

	Port::Runtime rt;
	rt.exe_dir     = WvUtf8(exe_dir.wstring()) + "\\";
	rt.ini_path    = rt.exe_dir + "settings.ini";
	rt.is_game     = WvIsGame;
	rt.pick_folder = WvPickFolder;
	rt.pc          = WvDetectPc();

	Port::SetAjustesLogDir(rt.exe_dir);
	Port::Settings settings;
	const bool     had_ini = Port::LoadSettings(rt.ini_path, &settings);
	if (!had_ini && !rt.pc.nvidia && settings.upscaler == "dlss") settings.upscaler = "fsr";
	Port::I18n::SetLanguage(settings.menu_language.empty() ? Port::I18n::DetectWindowsLanguage() : settings.menu_language);
	if (!WvIsGame(settings.game)) {
		for (const char* c: {"", "game", "PPSA03671", "PPSA03671-app"}) {
			std::string candidate = rt.exe_dir + c;
			if (!candidate.empty() && candidate.back() == '\\') candidate.pop_back();
			if (WvIsGame(candidate)) {
				settings.game = candidate;
				break;
			}
		}
	}

	// Wolverine.exe --precompilar: the launcher's shader precompile (wv-shaderprep.cpp) in a process of its own, under
	// this same exe (the driver keys its pipeline cache by the exe's name and path, so the game finds what it made): the
	// emulator with the game's settings, its window hidden, no sound, no commandline.txt change, the F1 menu not
	// installed; Frank prepares the shader list, replays the ledger, builds the recipes and libraries, writes the
	// progress to precompilar-estado.txt and quits once done or when precompilar-estado.txt.stop appears (graphicsRun.cpp
	// KYTY_PRECOMPILE_ONLY). Its log: logs\precompilar.log (wolverine.log and the last runs' logs are left alone).
	for (int i = 1; i < argc; i++) {
		if (std::wcscmp(argv[i], L"--precompilar") != 0) continue;
		if (!WvIsGame(settings.game)) return 2;
		const Port::LaunchPlan plan = Port::BuildLaunch(settings, rt.pc, rt.exe_dir);
		for (const auto& [k, v]: plan.env) WvSetEnv(k, v);
		WvSetEnv("KYTY_PRECOMPILE_ONLY", WvUtf8((exe_dir / L"precompilar-estado.txt").wstring()));
		WvSetEnv("KYTY_PRECOMPILE_WAIT", "1");
		WvSetEnv("SDL_AUDIO_DRIVER", "dummy"); // the game boots behind it: never heard
		std::error_code ec;
		std::filesystem::create_directories(exe_dir / L"logs", ec);
		WvStartConsoleAndLog(exe_dir / L"logs" / L"precompilar.log", false); // no console window either
		std::printf("Wolverine PC: precompilar (sin juego en pantalla):");
		for (const auto& a: plan.args) std::printf(" %s", a.c_str());
		std::printf("\n");
		std::vector<std::wstring> wide_args {exe.wstring()};
		for (const auto& a: plan.args) wide_args.push_back(WvWide(a));
		std::vector<wchar_t*> wide_argv;
		for (auto& a: wide_args) wide_argv.push_back(a.data());
		wide_argv.push_back(nullptr);
		const int code = KytyEmulatorWMain(static_cast<int>(wide_args.size()), wide_argv.data());
		std::fflush(stdout);
		Sleep(300);
		return code;
	}

	{
		// A block left in commandline.txt by a start that did not end cleanly: out first (the file as the original).
		std::string err;
		bool        had = false;
		if (!Port::RestoreGameCommandLine(settings.game, &err, &had)) Port::LogAjuste("commandline.txt: bloque viejo NO quitado: " + err);
	}

	bool direct      = settings.skip_launcher;
	bool sl_relaunch = false; // this process is the fresh one started for Streamline (below)
	bool no_dlss     = false; // [dlss] plan B: the device was refused under Streamline (vulkanWindow.cpp)
	for (int i = 1; i < argc; i++) {
		if (std::wcscmp(argv[i], L"--directo") == 0) direct = true;
		if (std::wcscmp(argv[i], L"--sl-relanzado") == 0) sl_relaunch = true;
		if (std::wcscmp(argv[i], L"--sin-dlss") == 0) no_dlss = true;
	}
	bool launcher_shown = false;
	if (!direct || !WvIsGame(settings.game)) {
		launcher_shown = true;
		if (!Port::RunLauncher(rt, &settings)) return 0;
	}
	if (!WvIsGame(settings.game)) return 1;
	Port::SaveSettings(rt.ini_path, settings);
	if (no_dlss) {
		// [dlss] plan B, this run only (settings.ini keeps DLSS): the previous process could not make the Vulkan device
		// under Streamline. Upscaler DLSS -> FSR 4 (BuildLaunch drops to PSSR lineal where FSR 4 is not available),
		// DLSS frame generation -> off. No Streamline in this process, the notice on screen (wv-menu.cpp).
		const std::string before_up = settings.upscaler, before_fg = settings.framegen;
		if (settings.upscaler == "dlss") settings.upscaler = "fsr4";
		if (settings.framegen == "dlss") settings.framegen = "no";
		WvSetEnv("KYTY_WOLV_SIN_DLSS", "1");
		std::ofstream log(exe_dir / L"wolverine-dlss.txt", std::ios::app);
		log << "[dlss] plan B (--sin-dlss): vkCreateDevice fallo con Streamline; reescalador " << before_up << " -> "
		    << settings.upscaler << ", generacion de fotogramas " << before_fg << " -> " << settings.framegen
		    << " (solo esta partida; settings.ini sin cambios)\n";
	}
	WvSetEnv("KYTY_WOLV_PORT_EXE", "1");
	{
		// [dlss] Demon's Souls' ds-main.cpp (ds-pc-port29/38): Streamline (sl.interposer as the Vulkan loader, its nvapi
		// redirect, Reflex, NGX) must be the FIRST graphics in its process. The launcher's SDL renderer (SDL_CreateRenderer:
		// D3D11/D3D12 + NVIDIA's driver + every overlay that hooks D3D, RivaTuner's we-graphics-hook64.dll included) has
		// already loaded here, and Streamline then closed the process (DS: a silent end; Wolverine: 0xC0000005 in
		// we-graphics-hook64.dll under sl.interposer). As DS does: the game in a fresh process, no launcher in it.
		// KYTY_WOLV_SL_RELAUNCH=0 keeps the game in this process (comparison only).
		const Port::LaunchPlan probe = Port::BuildLaunch(settings, rt.pc, rt.exe_dir);
		const char*            why   = nullptr;
		for (const auto& [k, v]: probe.env)
			if (k == "KYTY_FRAMEGEN_BACKEND" && v == "dlssg") why = "DLSS frame generation (Streamline)";
		for (size_t i = 0; why == nullptr && i + 1 < probe.args.size(); i++)
			if (probe.args[i] == "--pssr-upscaler" && probe.args[i + 1] == "DLSS") why = "DLSS (Streamline)";
		const char* sw = std::getenv("KYTY_WOLV_SL_RELAUNCH");
		const bool  relaunch_on = !(sw != nullptr && sw[0] == '0');
		{
			std::ofstream log(exe_dir / L"wolverine-dlss.txt", std::ios::app);
			log << "[dlss] " << (sl_relaunch ? "proceso nuevo (--sl-relanzado)" : "proceso inicial") << ": lanzador "
			    << (launcher_shown ? "mostrado" : "no mostrado") << ", Streamline " << (why != nullptr ? why : "no")
			    << ", KYTY_WOLV_SL_RELAUNCH=" << (relaunch_on ? "1" : "0") << "\n";
		}
		if (why != nullptr && launcher_shown && relaunch_on && !sl_relaunch) {
			std::wstring        command = L"\"" + exe.wstring() + L"\" --directo --sl-relanzado";
			STARTUPINFOW        si {};
			PROCESS_INFORMATION pi {};
			si.cb = sizeof(si);
			if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, exe_dir.c_str(), &si, &pi)) {
				CloseHandle(pi.hThread);
				CloseHandle(pi.hProcess);
				std::ofstream log(exe_dir / L"wolverine-dlss.txt", std::ios::app);
				log << "[dlss] " << why << ": el juego arranca en un proceso nuevo sin lanzador (como Demon's Souls)\n";
				return 0;
			}
			std::ofstream log(exe_dir / L"wolverine-dlss.txt", std::ios::app);
			log << "[dlss] FALLO CreateProcess (" << GetLastError() << "): el juego sigue en este proceso\n";
		}
	}
	{
		// Imagen: the game reads its commandline.txt at start; the block goes away again when the emulator ends.
		std::string err;
		if (!Port::ApplyGameCommandLine(settings, &err)) Port::LogAjuste("commandline.txt: NO se aplicaron los ajustes de Imagen: " + err);
		std::atexit(Port::RestoreAtExit);
		SetConsoleCtrlHandler(
		    [](DWORD) -> BOOL {
			    Port::RestoreAtExit();
			    return FALSE;
		    },
		    TRUE);
	}

	const Port::LaunchPlan plan = Port::BuildLaunch(settings, rt.pc, rt.exe_dir);
	for (const auto& [k, v]: plan.env) WvSetEnv(k, v);
	// Per-frame times for measuring (fps, 1 % low, hitches): wolverine-fps.txt next to the exe, one line a frame.
	if (std::getenv("KYTY_FPSLOG") == nullptr) WvSetEnv("KYTY_FPSLOG", WvUtf8((exe_dir / L"wolverine-fps.txt").wstring()));
	{
		// What this start passed to the emulator (for the player and for us).
		std::ofstream log(exe_dir / L"wolverine-arranque.txt", std::ios::trunc);
		log << "GPU: " << rt.pc.gpu << " (" << (rt.pc.vram >> 20) << " MB)\nCPU: " << rt.pc.cpu << " (" << rt.pc.threads << " hilos)\nRAM: " << rt.pc.ram_gb
		    << " GB\n\nVariables:\n";
		for (const auto& [k, v]: plan.env) log << "  " << k << "=" << v << "\n";
		log << "\nArgumentos:\n ";
		for (const auto& a: plan.args) log << " " << a;
		log << "\n";
		for (const auto& n: plan.notes) log << "Nota: " << n << "\n";
	}

	// The game's console: everything the emulator prints shows in a console window AND is saved, whole, in
	// wolverine.log next to the exe (nothing lost: the CRT and Win32 stdout/stderr go to one pipe, a thread copies
	// every byte to both). A crash also leaves its code and address in the log.
	// Keep the last runs' logs (a crash with one upscaler is not lost when the next run starts):
	// wolverine.log = this run, logs\wolverine-1.log = the one before ... logs\wolverine-9.log.
	{
		namespace fs = std::filesystem;
		std::error_code ec;
		const fs::path  dir = exe_dir / L"logs";
		fs::create_directories(dir, ec);
		fs::remove(dir / L"wolverine-9.log", ec);
		for (int i = 8; i >= 1; i--)
			fs::rename(dir / (L"wolverine-" + std::to_wstring(i) + L".log"), dir / (L"wolverine-" + std::to_wstring(i + 1) + L".log"), ec);
		fs::rename(exe_dir / L"wolverine.log", dir / L"wolverine-1.log", ec);
	}
	WvStartConsoleAndLog(exe_dir / L"wolverine.log");
	{
		// What this run uses, at the top of its own log.
		std::printf("Wolverine PC: argumentos:");
		for (const auto& a: plan.args) std::printf(" %s", a.c_str());
		std::printf("\nWolverine PC: variables:");
		for (const auto& [k, v]: plan.env) std::printf(" %s=%s", k.c_str(), v.c_str());
		std::printf("\n");
	}

	Port::InstallInGameMenu(rt, settings);

	std::vector<std::wstring> wide_args;
	wide_args.push_back(exe.wstring());
	for (const auto& a: plan.args) wide_args.push_back(WvWide(a));
	std::vector<wchar_t*> wide_argv;
	for (auto& a: wide_args) wide_argv.push_back(a.data());
	wide_argv.push_back(nullptr);
	const int code = KytyEmulatorWMain(static_cast<int>(wide_args.size()), wide_argv.data());
	std::printf("Wolverine PC: el emulador termino con codigo %d\n", code);
	Port::RestoreAtExit();
	std::fflush(stdout);
	Sleep(300); // the pipe thread copies the last lines before the process ends
	return code;
}
