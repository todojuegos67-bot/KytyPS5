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

#include <cstdio>
#include <cwchar>
#include <iterator>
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

} // namespace

int wmain(int argc, wchar_t* argv[]) {
	wchar_t module[MAX_PATH * 4] = {};
	GetModuleFileNameW(nullptr, module, static_cast<DWORD>(std::size(module)));
	const auto exe     = std::filesystem::path(module);
	const auto exe_dir = exe.parent_path();
	SetCurrentDirectoryW(exe_dir.c_str()); // caches and logs next to the exe

	Port::Runtime rt;
	rt.exe_dir     = WvUtf8(exe_dir.wstring()) + "\\";
	rt.ini_path    = rt.exe_dir + "settings.ini";
	rt.is_game     = WvIsGame;
	rt.pick_folder = WvPickFolder;
	rt.pc          = WvDetectPc();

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

	bool direct = settings.skip_launcher;
	for (int i = 1; i < argc; i++)
		if (std::wcscmp(argv[i], L"--directo") == 0) direct = true;
	if (!direct || !WvIsGame(settings.game)) {
		if (!Port::RunLauncher(rt, &settings)) return 0;
	}
	if (!WvIsGame(settings.game)) return 1;
	Port::SaveSettings(rt.ini_path, settings);

	const Port::LaunchPlan plan = Port::BuildLaunch(settings, rt.pc, rt.exe_dir);
	for (const auto& [k, v]: plan.env) WvSetEnv(k, v);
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

	// Everything the emulator prints (it has no console here) goes to wolverine.log next to the exe.
	{
		FILE* out = nullptr;
		_wfreopen_s(&out, (exe_dir / L"wolverine.log").c_str(), L"w", stdout);
		FILE* err = nullptr;
		_wfreopen_s(&err, (exe_dir / L"wolverine.log").c_str(), L"a", stderr);
		std::setvbuf(stdout, nullptr, _IONBF, 0);
		std::setvbuf(stderr, nullptr, _IONBF, 0);
		std::printf("Wolverine PC: arrancando el emulador\n");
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
	return code;
}
