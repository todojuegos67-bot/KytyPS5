// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// "Demon's Souls.exe": the emulator as a PC port (-DKYTY_DS_PORT=ON). A Windows program without a console that
// starts the game itself: the game folder chosen once (a folder dialog, kept in settings.ini), every option of the
// launcher (Launcher-souls.ps1) and of run-windows.ps1 from settings.ini (ds-settings.cpp), applied in this process
// before the emulator starts; a splash screen with fondo-souls.jpg until the first frame; the in-game options menu
// (ds-menu.cpp). The emulator's own main (src/main.cpp) is compiled in here under another name and called with the
// command line the scripts made.

#define main KytyEmulatorMain
#include "main.cpp" // NOLINT(bugprone-suspicious-include)
#undef main

#include "port/ds-port.h"
#include "port/ds-online.h"
#include "port/ds-update.h"
#include "port/ds-precompile.h"
#include "port/ds-steam.h"
#include "port/ds-i18n.h"
#include "port/ds-resume.h"
#include "port/ds-bossrush.h" // (bossrush1)
#include "port/ds-telemetria.h" // (telemetria1)

#include <nlohmann/json.hpp>

#include <windows.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <psapi.h>
#include <tlhelp32.h>
#include "local/cpu5-hibrido.h" // (cpu5-hibrido)
#include "local/cpu-auto.h"     // (cpu-auto)
#include <dxgi.h>
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")

#include <atomic>
#include <cctype>
#include <cwctype>
#include <functional>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <io.h>
#include <iterator>
#include <map>
#include <algorithm>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "stb_image.h"
#include "local/sim-cpus.h" // (sim-cpus: KYTY_SIM_CPUS)
#include "local/tiron6-seeds.h" // (tiron6 v2: the compute pipelines' bar on this splash)

namespace fs = std::filesystem;

namespace {

std::wstring Wide(const std::string& s) {
	if (s.empty()) return {};
	const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
	std::wstring w(static_cast<size_t>(n), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
	return w;
}

std::string Utf8(const std::wstring& w) {
	if (w.empty()) return {};
	const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
	std::string s(static_cast<size_t>(n), '\0');
	WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
	return s;
}

fs::path ExePath() {
	std::wstring path(32768, L'\0');
	path.resize(GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
	return fs::path(path);
}

void Message(const std::string& text, UINT flags = MB_ICONWARNING) {
	MessageBoxW(nullptr, Wide(text).c_str(), L"Demon's Souls", MB_OK | MB_TOPMOST | flags);
}

std::string ReadText(const fs::path& path) {
	std::ifstream in(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// (10-23) Launcher-souls.ps1 Start-Game: with under 10 GB of free RAM, the five programs using the most (only read:
// nothing is closed or emptied). false: the player chose to go back.
bool RamWarning() {
	MEMORYSTATUSEX m {};
	m.dwLength = sizeof(m);
	if (!GlobalMemoryStatusEx(&m)) return true;
	const double free_gb = static_cast<double>(m.ullAvailPhys) / (1024.0 * 1024.0 * 1024.0);
	const double total   = static_cast<double>(m.ullTotalPhys) / (1024.0 * 1024.0 * 1024.0);
	if (free_gb >= 10.0) return true;
	static const char* const kSkip[] = {"system", "idle", "memory compression", "registry", "csrss.exe", "wininit.exe",
	                                    "winlogon.exe", "services.exe", "lsass.exe", "smss.exe", "svchost.exe", "dwm.exe",
	                                    "explorer.exe", "secure system"};
	using MemInfo = BOOL(WINAPI*)(HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD);
	const auto mem_info = reinterpret_cast<MemInfo>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32GetProcessMemoryInfo")));
	std::map<std::string, uint64_t> by_name;
	if (HANDLE snap = mem_info != nullptr ? CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0) : INVALID_HANDLE_VALUE; snap != INVALID_HANDLE_VALUE) {
		PROCESSENTRY32W e {};
		e.dwSize = sizeof(e);
		for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e)) {
			if (e.th32ProcessID == GetCurrentProcessId() || e.th32ProcessID == 0) continue;
			std::string name = Utf8(e.szExeFile);
			std::string lower = name;
			std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (std::any_of(std::begin(kSkip), std::end(kSkip), [&](const char* k) { return lower == k; })) continue;
			HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID);
			if (p == nullptr) continue;
			PROCESS_MEMORY_COUNTERS c {};
			if (mem_info(p, &c, sizeof(c))) by_name[name.size() > 4 && lower.substr(lower.size() - 4) == ".exe" ? name.substr(0, name.size() - 4) : name] += c.WorkingSetSize;
			CloseHandle(p);
		}
		CloseHandle(snap);
	}
	std::vector<std::pair<uint64_t, std::string>> top;
	for (const auto& [name, bytes]: by_name) top.emplace_back(bytes, name);
	std::sort(top.rbegin(), top.rend());
	char head[256];
	std::snprintf(head, sizeof(head), "Solo quedan %.1f GB de RAM libres (de %.0f GB). El juego necesita unos 12 GB y puede ir a tirones o cerrarse.\n\n",
	              free_gb, total);
	std::string text = std::string(head) + "Los programas que mas RAM usan ahora:\n";
	for (size_t i = 0; i < top.size() && i < 5; i++) {
		char line[200];
		std::snprintf(line, sizeof(line), "   - %s: %.1f GB\n", top[i].second.c_str(), static_cast<double>(top[i].first) / (1024.0 * 1024.0 * 1024.0));
		text += line;
	}
	text += "\nCierralos si puedes (navegador, Discord, etc.).\n\nAceptar: jugar igualmente    Cancelar: salir";
	std::printf("[port] RAM: %.1f GB free of %.0f GB (warned)\n", free_gb, total);
	return MessageBoxW(nullptr, Wide(text).c_str(), L"Memoria RAM", MB_OKCANCEL | MB_ICONWARNING | MB_TOPMOST) == IDOK;
}

// ---- (10-27) The PC: Launcher-souls.ps1's Select-BestGpu (the dedicated graphics card before the integrated one: NVIDIA,
// AMD Radeon RX / Pro or Intel Arc before Intel UHD / Iris or AMD "Radeon(TM) Graphics"; else the one with the most
// VRAM), the CPU's name and the RAM, for the menu's TU EQUIPO and BuildLaunch. ----

Port::PcInfo DetectPc() {
	Port::PcInfo pc;
	IDXGIFactory1* factory = nullptr;
	if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) && factory != nullptr) {
		int      best_tier = -1;
		uint64_t best_vram = 0;
		IDXGIAdapter1* adapter = nullptr;
		for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; i++) {
			DXGI_ADAPTER_DESC1 d {};
			if (SUCCEEDED(adapter->GetDesc1(&d)) && (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0) {
				std::string name = Utf8(d.Description);
				while (!name.empty() && name.back() == ' ') name.pop_back();
				std::string up = name;
				std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
				const auto has  = [&](const char* k) { return up.find(k) != std::string::npos; };
				int        tier = 1;
				if (d.VendorId == 0x1414 || has("BASIC") || has("REMOTE DISPLAY") || has("VIRTUAL") || has("PARSEC") || has("DISPLAYLINK")) tier = 0;
				else if (has("RADEON(TM)") && has("GRAPHICS") && !has(" RX")) tier = 1;
				else if (has("UHD") || has("IRIS") || has("HD GRAPHICS") || has("VEGA")) tier = 1;
				else if (d.VendorId == 0x10DE || has("RADEON RX") || has("RADEON PRO") || has("RX ") || has(" ARC")) tier = 2;
				const uint64_t vram = d.DedicatedVideoMemory;
				if (tier > best_tier || (tier == best_tier && vram > best_vram)) {
					best_tier = tier;
					best_vram = vram;
					pc.gpu    = name;
					pc.vram   = vram;
				}
			}
			adapter->Release();
		}
		factory->Release();
	}
	std::string up = pc.gpu;
	std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	pc.nvidia = pc.gpu.empty() || up.find("NVIDIA") != std::string::npos || up.find("GEFORCE") != std::string::npos ||
	            up.find("RTX") != std::string::npos || up.find("GTX") != std::string::npos || up.find("QUADRO") != std::string::npos;
	// (pascal-compat) DLSS needs tensor cores (RTX): a GeForce GTX / MX or a Quadro without RTX gets FSR instead
	// (ds-settings.cpp BuildLaunch's DLSS -> FSR fallback). Any name with RTX keeps DLSS as before.
	if (pc.nvidia && !pc.gpu.empty() && up.find("RTX") == std::string::npos &&
	    (up.find("GTX") != std::string::npos || up.find(" MX") != std::string::npos || up.find("QUADRO") != std::string::npos))
		pc.nvidia = false;
	pc.amd = up.find("AMD") != std::string::npos || up.find("RADEON") != std::string::npos;
	HKEY key = nullptr;
	if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &key) == ERROR_SUCCESS) {
		wchar_t name[256] = {};
		DWORD   size      = sizeof(name) - sizeof(wchar_t);
		if (RegQueryValueExW(key, L"ProcessorNameString", nullptr, nullptr, reinterpret_cast<LPBYTE>(name), &size) == ERROR_SUCCESS) {
			std::string cpu = Utf8(name), out;
			for (char c: cpu)
				if (!(c == ' ' && (out.empty() || out.back() == ' '))) out += c;
			while (!out.empty() && out.back() == ' ') out.pop_back();
			pc.cpu = out;
		}
		RegCloseKey(key);
	}
	MEMORYSTATUSEX m {};
	m.dwLength = sizeof(m);
	if (GlobalMemoryStatusEx(&m)) pc.ram_gb = static_cast<int>(std::llround(static_cast<double>(m.ullTotalPhys) / (1024.0 * 1024.0 * 1024.0)));
	DEVMODEW mode {};
	mode.dmSize = sizeof(mode);
	if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode)) {
		pc.screen_h   = static_cast<int>(mode.dmPelsHeight);
		pc.screen_w   = static_cast<int>(mode.dmPelsWidth);
		pc.refresh_hz = static_cast<int>(mode.dmDisplayFrequency);
	}
	// (10-28) Cores and threads (the Configurador).
	{
		DWORD len = 0;
		GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
		std::vector<char> buf(len);
		if (len > 0 && GetLogicalProcessorInformationEx(RelationProcessorCore, reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()), &len)) {
			for (DWORD at = 0; at < len;) {
				const auto* info = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buf.data() + at);
				pc.cpu_cores++;
				for (WORD g = 0; g < info->Processor.GroupCount; g++) {
					KAFFINITY m2 = info->Processor.GroupMask[g].Mask;
					while (m2 != 0) {
						pc.cpu_threads += static_cast<int>(m2 & 1);
						m2 >>= 1;
					}
				}
				at += info->Size;
			}
		}
	}
	Port::RecommendFor(&pc);
	return pc;
}

// ---- The splash screen: fondo-souls.jpg, a status line under it, until the game's first frame. ----

struct Splash {
	std::atomic<HWND>       window {nullptr};
	std::mutex              mutex;
	std::wstring            status = L"Cargando...";
	std::vector<uint8_t>    bgra;
	int                     w = 0, h = 0;
	std::wstring            hint;             // (10-27c) a second line under the status
	float                   progress = -1.0f; // (10-27c) the start-up precompile's bar (0..1; <0: none)
	std::atomic<bool>       skip {false};     // (10-27c) Esc during the precompile: play now
} g_splash;

LRESULT CALLBACK SplashProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
		case WM_DISPLAYCHANGE: {
			// (11-22) The game switched the display to its resolution: the loading picture follows it, whole, on the
			// new screen (it stayed at the old size, enlarged and cut).
			MONITORINFO mi {};
			mi.cbSize = sizeof(mi);
			if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
				const RECT& r = mi.rcMonitor;
				SetWindowPos(hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
			}
			InvalidateRect(hwnd, nullptr, TRUE);
			return 0;
		}
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC         dc = BeginPaint(hwnd, &ps);
			RECT        rc;
			GetClientRect(hwnd, &rc);
			if (!g_splash.bgra.empty()) {
				BITMAPINFO bi {};
				bi.bmiHeader.biSize        = sizeof(bi.bmiHeader);
				bi.bmiHeader.biWidth       = g_splash.w;
				bi.bmiHeader.biHeight      = -g_splash.h;
				bi.bmiHeader.biPlanes      = 1;
				bi.bmiHeader.biBitCount    = 32;
				bi.bmiHeader.biCompression = BI_RGB;
				SetStretchBltMode(dc, HALFTONE);
				SetBrushOrgEx(dc, 0, 0, nullptr);
				// Full screen: scale the image to cover the window, keeping its aspect (the excess is cropped).
				int sx = 0, sy = 0, sw = g_splash.w, sh = g_splash.h;
				if (static_cast<int64_t>(rc.right) * g_splash.h > static_cast<int64_t>(rc.bottom) * g_splash.w) {
					sh = static_cast<int>(static_cast<int64_t>(g_splash.w) * rc.bottom / std::max<LONG>(1, rc.right));
					sy = (g_splash.h - sh) / 2;
				} else {
					sw = static_cast<int>(static_cast<int64_t>(g_splash.h) * rc.right / std::max<LONG>(1, rc.bottom));
					sx = (g_splash.w - sw) / 2;
				}
				// StretchDIBits counts the source rows from the bottom for a top-down DIB's y: flip it.
				StretchDIBits(dc, 0, 0, rc.right, rc.bottom, sx, g_splash.h - sy - sh, sw, sh, g_splash.bgra.data(), &bi,
				              DIB_RGB_COLORS, SRCCOPY);
			} else {
				FillRect(dc, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
			}
			std::wstring status;
			{
				std::scoped_lock lock(g_splash.mutex);
				status = g_splash.status;
			}
			const int height = std::max<int>(16, rc.bottom * 18 / 1000); // ~1.8% of the screen's height
			HFONT     font   = CreateFontW(height, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
			                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
			HGDIOBJ   old    = SelectObject(dc, font);
			SetBkMode(dc, TRANSPARENT);
			// Bottom centre: the bar and the status line take the middle 60% of the width.
			const LONG side = (rc.right - rc.left) / 5;
			RECT text = {rc.left + side, rc.bottom - height * 4, rc.right - side, rc.bottom - height};
			RECT shade = text;
			OffsetRect(&shade, 2, 2);
			SetTextColor(dc, RGB(0, 0, 0));
			DrawTextW(dc, status.c_str(), -1, &shade, DT_CENTER | DT_WORDBREAK);
			SetTextColor(dc, RGB(222, 196, 140));
			DrawTextW(dc, status.c_str(), -1, &text, DT_CENTER | DT_WORDBREAK);
			float        progress;
			std::wstring hint;
			{
				std::scoped_lock lock(g_splash.mutex);
				progress = g_splash.progress;
				hint     = g_splash.hint;
			}
			if (!hint.empty()) {
				// (10-27c) The hint at the top right: bigger, light on a dark backing, with a shadow.
				HFONT hint_font = CreateFontW(height, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
				                          CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
				HGDIOBJ prev = SelectObject(dc, hint_font);
				const int pad   = height / 2;
				const int max_w = std::max<int>(height * 8, (rc.right - rc.left) * 11 / 20);
				RECT      size  = {0, 0, max_w, 0};
				DrawTextW(dc, hint.c_str(), -1, &size, DT_RIGHT | DT_WORDBREAK | DT_CALCRECT);
				RECT box = {rc.right - height - (size.right - size.left) - pad * 2, rc.top + height, rc.right - height,
				            rc.top + height + (size.bottom - size.top) + pad * 2};
				HBRUSH backing = CreateSolidBrush(RGB(12, 10, 8));
				FillRect(dc, &box, backing);
				DeleteObject(backing);
				RECT line = {box.left + pad, box.top + pad, box.right - pad, box.bottom - pad};
				RECT line_shade = line;
				OffsetRect(&line_shade, 2, 2);
				SetTextColor(dc, RGB(0, 0, 0));
				DrawTextW(dc, hint.c_str(), -1, &line_shade, DT_RIGHT | DT_WORDBREAK);
				SetTextColor(dc, RGB(245, 235, 210));
				DrawTextW(dc, hint.c_str(), -1, &line, DT_RIGHT | DT_WORDBREAK);
				SelectObject(dc, prev);
				DeleteObject(hint_font);
			}
			if (progress >= 0.0f) {
				// (10-27c) The precompile's progress bar above the status line.
				RECT bar = {rc.left + side, rc.bottom - height * 5 - height / 2, rc.right - side, rc.bottom - height * 5};
				HBRUSH back = CreateSolidBrush(RGB(30, 26, 20)), fill = CreateSolidBrush(RGB(222, 196, 140));
				FillRect(dc, &bar, back);
				RECT done = bar;
				done.right = bar.left + static_cast<LONG>((bar.right - bar.left) * std::min(1.0f, progress));
				FillRect(dc, &done, fill);
				DeleteObject(back);
				DeleteObject(fill);
			}
			SelectObject(dc, old);
			DeleteObject(font);
			EndPaint(hwnd, &ps);
			return 0;
		}
		case WM_ERASEBKGND: return 1;
		case WM_KEYDOWN:
			if (wp == VK_ESCAPE) g_splash.skip = true;
			return 0;
		case WM_CLOSE: DestroyWindow(hwnd); return 0;
		case WM_DESTROY: PostQuitMessage(0); return 0;
		default: return DefWindowProcW(hwnd, msg, wp, lp);
	}
}

void ShowSplash(const std::string& image) {
	int               channels = 0;
	const std::string bytes    = ReadText(fs::path(Wide(image)));
	auto*             pixels   = bytes.empty() ? nullptr
	                                           : stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()),
	                                                                   &g_splash.w, &g_splash.h, &channels, 4);
	if (pixels != nullptr) {
		g_splash.bgra.assign(pixels, pixels + static_cast<size_t>(g_splash.w) * g_splash.h * 4);
		for (size_t i = 0; i < g_splash.bgra.size(); i += 4) std::swap(g_splash.bgra[i], g_splash.bgra[i + 2]);
		stbi_image_free(pixels);
	}
	std::thread([] {
		WNDCLASSW wc {};
		wc.lpfnWndProc   = SplashProc;
		wc.hInstance     = GetModuleHandleW(nullptr);
		wc.lpszClassName = L"DemonsSoulsSplash";
		wc.hCursor       = LoadCursorW(nullptr, MAKEINTRESOURCEW(32650)); // IDC_APPSTARTING
		wc.hIcon         = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
		RegisterClassW(&wc);
		// (fix7) The process is not DPI-aware yet (SDL sets permonitorv2 later, for the launcher and the game's window):
		// at 150 % the monitor came back in logical units (2560x1440 -> 1707x960) and the splash was stretched short of
		// the screen. Per-monitor v2 for this thread only: real pixels here, nothing else in the process changes.
		using SetThreadDpiFn = DPI_AWARENESS_CONTEXT(WINAPI*)(DPI_AWARENESS_CONTEXT);
		if (auto set_dpi = reinterpret_cast<SetThreadDpiFn>(
		        reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext")));
		    set_dpi != nullptr) {
			set_dpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
		}
		// Full screen, borderless, on top of everything while it lasts: the whole primary monitor (where the game goes).
		MONITORINFO mi {};
		mi.cbSize = sizeof(mi);
		RECT mon = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
		if (GetMonitorInfoW(MonitorFromPoint(POINT {0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi)) mon = mi.rcMonitor;
		HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, wc.lpszClassName, L"Demon's Souls", WS_POPUP | WS_VISIBLE,
		                            mon.left, mon.top, mon.right - mon.left, mon.bottom - mon.top, nullptr, nullptr, wc.hInstance,
		                            nullptr);
		// (11-21) The window's own DPI mode decides its coordinates: if it did not get per-monitor v2 (a process whose DPI mode
		// was already set, or Windows ignoring the thread's), the monitor taken above is in the other units and the splash
		// came out cut and enlarged (only its top-left 2/3 at 150 %). The monitor again in the window's own mode, and the
		// window resized to it: it always covers the screen exactly.
		using GetWinCtxFn = DPI_AWARENESS_CONTEXT(WINAPI*)(HWND);
		using SetThreadDpiFn2 = DPI_AWARENESS_CONTEXT(WINAPI*)(DPI_AWARENESS_CONTEXT);
		HMODULE user32 = GetModuleHandleW(L"user32.dll");
		auto get_ctx = reinterpret_cast<GetWinCtxFn>(reinterpret_cast<void*>(GetProcAddress(user32, "GetWindowDpiAwarenessContext")));
		auto set_ctx = reinterpret_cast<SetThreadDpiFn2>(reinterpret_cast<void*>(GetProcAddress(user32, "SetThreadDpiAwarenessContext")));
		if (hwnd != nullptr && get_ctx != nullptr && set_ctx != nullptr) {
			const DPI_AWARENESS_CONTEXT old_ctx = set_ctx(get_ctx(hwnd));
			MONITORINFO wm {};
			wm.cbSize = sizeof(wm);
			if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &wm))
				SetWindowPos(hwnd, HWND_TOPMOST, wm.rcMonitor.left, wm.rcMonitor.top, wm.rcMonitor.right - wm.rcMonitor.left,
				             wm.rcMonitor.bottom - wm.rcMonitor.top, SWP_NOACTIVATE);
			if (old_ctx != nullptr) set_ctx(old_ctx);
		}
		g_splash.window = hwnd;
		MSG msg;
		while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		g_splash.window = nullptr;
	}).detach();
}

void SplashHint(const std::string& text) {
	{
		std::scoped_lock lock(g_splash.mutex);
		g_splash.hint = Wide(text);
	}
	if (HWND w = g_splash.window.load(); w != nullptr) InvalidateRect(w, nullptr, FALSE);
}

void SplashProgress(float f) {
	{
		std::scoped_lock lock(g_splash.mutex);
		g_splash.progress = f;
	}
	if (HWND w = g_splash.window.load(); w != nullptr) InvalidateRect(w, nullptr, FALSE);
}

void SplashStatus(const std::string& text) {
	{
		std::scoped_lock lock(g_splash.mutex);
		g_splash.status = Wide(text);
	}
	if (HWND w = g_splash.window.load(); w != nullptr) InvalidateRect(w, nullptr, FALSE);
}

// ---- The game folder. ----

// (carpeta-valida) What is wrong with a game folder, in Spanish for the player ("" = good): no eboot.bin, an eboot.bin
// that is no ELF / SELF (damaged, or still encrypted in a container), no sce_sys, no param.json / param.sfo, another
// game's title ID. Before, any folder with an eboot.bin passed and a bad one only failed at the game ("no genera el
// primer fotograma") or in the shader precompile. A Kyty .zar archive passes as before.
std::string TitleIdOf(const fs::path& sys); // below (param.json titleId, else param.sfo TITLE_ID)
std::string TitleIdOfData(const std::string& json, const std::string& sfo); // below

// (exfat) A file of the game: from its folder, or from inside its exFAT image (.exfat / .img) or .zar. false: not there.
bool ReadGameFile(const std::string& game, const wchar_t* rel, std::string* out) {
	out->clear();
	const fs::path g = fs::path(Wide(game));
	std::error_code ec;
	if (Common::IsSupportedArchive(g) && fs::is_regular_file(g, ec)) {
		Common::File f;
		if (!f.Open(Common::MakeArchivePath(g, rel), Common::File::Mode::Read) || f.Size() > (256u << 20u)) return false;
		out->resize(static_cast<size_t>(f.Size()));
		uint32_t got = 0;
		if (!out->empty()) f.Read(out->data(), static_cast<uint32_t>(out->size()), &got);
		out->resize(got);
		return true;
	}
	std::ifstream in(g / rel, std::ios::binary);
	if (!in) return false;
	out->assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	return true;
}

// (exfat) What is wrong with an exFAT image of the game ("" = good): not exFAT (the [exfat] line says why), no
// eboot.bin at its root, an eboot that is no ELF / SELF, no sce_sys/param.json (or param.sfo), another game.
std::string ImageProblem(const std::string& path, const fs::path& p) {
	std::error_code ec;
	if (!fs::is_regular_file(p, ec)) return "La imagen del juego no existe o no se puede abrir:\n" + path;
	const auto reader = Common::OpenArchive(p); // (kept while checking: the image's index is read once)
	if (reader == nullptr)
		return "La imagen no es un exFAT valido:\n" + path +
		       "\n\nHace falta la imagen exFAT del juego ya descifrado (con eboot.bin y sce_sys dentro). La causa exacta esta en la linea [exfat] del log.";
	std::string eboot;
	if (!ReadGameFile(path, L"eboot.bin", &eboot))
		return "La imagen exFAT no tiene eboot.bin en la raiz:\n" + path + "\n\nDebe ser la imagen de la carpeta del juego (eboot.bin y sce_sys en la raiz).";
	const auto m    = [&](size_t i) { return i < eboot.size() ? static_cast<uint8_t>(eboot[i]) : 0; };
	const bool elf  = m(0) == 0x7F && m(1) == 'E' && m(2) == 'L' && m(3) == 'F';
	const bool self = (m(0) == 0x4F && m(1) == 0x15 && m(2) == 0x3D && m(3) == 0x1D) || (m(0) == 0x54 && m(1) == 0x14 && m(2) == 0xF5 && m(3) == 0xEE);
	if (!elf && !self) return "eboot.bin de la imagen no es valido (danado o cifrado):\n" + path;
	std::string json, sfo;
	const bool  has_json = ReadGameFile(path, L"sce_sys/param.json", &json);
	const bool  has_sfo  = ReadGameFile(path, L"sce_sys/param.sfo", &sfo);
	if (!has_json && !has_sfo) return "Falta sce_sys/param.json (o param.sfo) en la imagen:\n" + path;
	const std::string id = TitleIdOfData(json, sfo);
	if (!id.empty() && id != "PPSA01340" && id != "PPSA01341" && id != "PPSA01342")
		return "Ese juego no es Demon's Souls (ID " + id + "):\n" + path +
		       "\n\nSe admite Demon's Souls de PS5: PPSA01341 (Europa), PPSA01340 o PPSA01342; probado con la version 01.007.000.";
	return {};
}

std::string Tr(const char* es) { return Port::I18n::T(es); } // (ruta-juego) the launcher's language

std::string LowerExt(const fs::path& p) {
	std::wstring ext = p.extension().wstring();
	for (auto& c: ext) c = static_cast<wchar_t>(towlower(c));
	return Utf8(ext);
}

// (primer-arranque) The drive of a path that is not there now: an external disk unplugged, a network drive not connected
// (or mapped in another session: an elevated launcher does not see the user's mapped drives), a share not reachable.
bool UnidadNoDisponible(const fs::path& p) {
	const std::wstring w = p.wstring();
	if (w.size() >= 2 && w[1] == L':') {
		const std::wstring root = w.substr(0, 2) + L"\\";
		const UINT         type = GetDriveTypeW(root.c_str());
		return type == DRIVE_NO_ROOT_DIR || type == DRIVE_UNKNOWN;
	}
	if (w.rfind(L"\\\\", 0) == 0 && w.rfind(L"\\\\?\\", 0) != 0 && w.rfind(L"\\\\.\\", 0) != 0) {
		std::error_code ec;
		return !fs::exists(p.root_path(), ec); // (\\server\share\: the share)
	}
	return false;
}

// (primer-arranque) A file that is only in the cloud (OneDrive and the like: "Liberar espacio", Files On-Demand) and could
// not be brought down: its bytes cannot be read offline.
bool NubeSinDescargar(const fs::path& file) {
	const DWORD a = GetFileAttributesW(file.c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & (0x00400000u /*RECALL_ON_DATA_ACCESS*/ | 0x00040000u /*RECALL_ON_OPEN*/ |
	                                              FILE_ATTRIBUTE_OFFLINE)) != 0;
}

// (primer-arranque) Windows' "Habilitar rutas de acceso largas" (LongPathsEnabled): with it (and the exe's manifest
// longPathAware) the game's deepest files open below any folder; without it, a path of 260 characters or more does not.
bool RutasLargasActivas() {
	DWORD value = 0, size = sizeof(value);
	return RegGetValueW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\FileSystem", L"LongPathsEnabled", RRF_RT_REG_DWORD,
	                    nullptr, &value, &size) == ERROR_SUCCESS &&
	       value != 0;
}

// (primer-arranque) A game path as the player typed, pasted or dragged it, or as an edited settings.ini holds it: spaces,
// line breaks and quotes around it dropped ("\"D:\\Juegos\\Demon's Souls\" " from Explorer's "Copiar como ruta"), a
// trailing separator dropped (but a drive's root, "E:\\", kept), "/" as "\\".
std::string NormalizarRutaJuego(std::string path) {
	const auto trim = [](std::string& t) {
		while (!t.empty() && (t.back() == ' ' || t.back() == '\t' || t.back() == '\r' || t.back() == '\n')) t.pop_back();
		size_t i = 0;
		while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) i++;
		t.erase(0, i);
	};
	trim(path);
	while (path.size() >= 2 && ((path.front() == '"' && path.back() == '"') || (path.front() == '\'' && path.back() == '\''))) {
		path = path.substr(1, path.size() - 2);
		trim(path);
	}
	if (path.size() >= 2 && path.front() == '"' && path.find('"', 1) == std::string::npos) path.erase(0, 1); // (one quote only)
	if (!path.empty() && path.back() == '"' && path.find('"') == path.size() - 1) path.pop_back();
	trim(path);
	if (path.rfind("file:///", 0) == 0) path.erase(0, 8);
	// (Windows: "/" as "\\"; the battery's Linux build the other way round, fs::path::preferred_separator.)
	const char sep = static_cast<char>(fs::path::preferred_separator), other = sep == '\\' ? '/' : '\\';
	for (auto& c: path)
		if (c == other) c = sep;
	while (path.size() > 3 && path.back() == sep) path.pop_back(); // ("E:\\", 3 characters, kept: a drive's root)
	if (path.size() == 2 && path[1] == ':') path += sep; // ("E:" alone is the drive's current folder: its root)
	return path;
}

std::string GameProblem(const std::string& path) {
	// (ruta-juego) In the launcher's language (ds-i18n), the path on its own line.
	const fs::path  p = fs::path(Wide(path));
	std::error_code ec;
	const std::string ext = path.empty() ? std::string() : LowerExt(p);
	if (ext == ".zar" && fs::is_regular_file(p, ec)) return {};
	if (!path.empty() && Port::IsGameImage(path)) return ImageProblem(path, p); // (exfat)
	if (!path.empty() && fs::is_regular_file(p, ec) && ext == ".pkg")
		return Tr("Los PKG no se pueden cargar: hace falta el juego volcado de tu consola (carpeta con eboot.bin).") + "\n" + path;
	if (!path.empty() && !fs::is_directory(p, ec) && UnidadNoDisponible(p)) // (primer-arranque)
		return Tr("La unidad de esa carpeta no está conectada (disco externo desconectado o unidad de red sin conectar). Conéctala o elige otra carpeta.") +
		       "\n" + path;
	if (path.empty() || !fs::is_directory(p, ec))
		return Tr("La carpeta del juego no existe:") + "\n" + (path.empty() ? std::string(Tr("(sin elegir)")) : path) + "\n\n" +
		       Tr("¿Has movido el juego o desconectado el disco?");
	const fs::path eboot = p / L"eboot.bin";
	if (!fs::is_regular_file(eboot, ec))
		return Tr("En esta carpeta no está el juego (falta eboot.bin). Elige la carpeta que contiene eboot.bin y sce_sys.") + "\n" + path;
	{
		unsigned char m[4] = {};
		std::ifstream in(eboot, std::ios::binary);
		in.read(reinterpret_cast<char*>(m), 4);
		const bool elf  = in && m[0] == 0x7F && m[1] == 'E' && m[2] == 'L' && m[3] == 'F';
		const bool self = in && m[0] == 0x4F && m[1] == 0x15 && m[2] == 0x3D && m[3] == 0x1D;
		const bool self5 = in && m[0] == 0x54 && m[1] == 0x14 && m[2] == 0xF5 && m[3] == 0xEE; // PS5 SELF
		if (!in && NubeSinDescargar(eboot)) // (primer-arranque) OneDrive's "only online" file, not brought down
			return Tr("El juego está en OneDrive (o en otra nube) sin descargar. En su carpeta, clic derecho > \"Mantener siempre en este dispositivo\", o mueve el juego fuera de OneDrive.") +
			       "\n" + path;
		if (!elf && !self && !self5)
			return Tr("eboot.bin no es válido (dañado, a medio copiar o cifrado): vuelve a copiar o volcar el juego.") + "\n" + path;
	}
	const fs::path sys = p / L"sce_sys";
	if (!fs::is_directory(sys, ec))
		return Tr("Falta la carpeta sce_sys: eboot.bin y sce_sys deben estar juntos en la misma carpeta.") + "\n" + path;
	// (ruta-juego) No param.json / param.sfo: only a warning now (GameWarning), the game may still start.
	const std::string id = TitleIdOf(sys);
	if (!id.empty() && id != "PPSA01340" && id != "PPSA01341" && id != "PPSA01342")
		return Tr("Ese juego no es Demon's Souls (se admite PPSA01341, PPSA01340 o PPSA01342; probado con la 01.007.000).") + "\nID " + id +
		       "\n" + path;
	return {};
}

// (ruta-juego) A good folder that still lacks sce_sys/param.json and param.sfo: warned, the player may go on.
std::string GameWarning(const std::string& path) {
	if (path.empty()) return {};
	const fs::path  sys = fs::path(Wide(path)) / L"sce_sys";
	std::error_code ec;
	if (!fs::is_directory(sys, ec)) return {};
	// (primer-arranque) The game's deepest file is 155 characters below its folder (files-PPSA01341_01.007.000.files): past
	// Windows' 259 without long paths turned on, some of the game's files do not open (a crash far into the game).
	if (constexpr size_t kDeepest = 156; Wide(path).size() + kDeepest > 259 && !RutasLargasActivas())
		return Tr("La ruta de la carpeta del juego es demasiado larga para Windows: algunos archivos del juego no se podrán abrir. Mueve la carpeta del juego más cerca de la raíz del disco (por ejemplo D:\\DemonsSouls).") +
		       "\n" + path;
	if (fs::is_regular_file(sys / L"param.json", ec) || fs::is_regular_file(sys / L"param.sfo", ec)) return {};
	return Tr("Volcado incompleto: falta sce_sys\\param.json (o param.sfo). Puedes continuar, pero el juego puede fallar.") + "\n" + path;
}

bool IsGame(const std::string& path) { return GameProblem(path).empty(); }

// (carpeta-valida) The real game folder from what the player picked: that folder, a subfolder up to 2 levels down
// (e.g. the zip's "PPSA01341-app" inside the chosen one; ruta-juego: with eboot.bin AND sce_sys) or the parent (sce_sys
// or a subfolder chosen). "" = none.
std::string FindGameRoot(const std::string& path) {
	if (path.empty()) return {};
	if (IsGame(path)) return path;
	if (Port::IsGameImage(path)) return {}; // (exfat) a bad image: never a folder near it instead
	const fs::path  p = fs::path(Wide(path));
	std::error_code ec;
	// (primer-arranque) A file of the game dragged or picked (eboot.bin, sce_sys\param.json, any file in its folder): the
	// folder it is in, and up from there. A .pkg / .zar / image stays itself (GameProblem says what it is).
	if (const std::string ext = LowerExt(p); fs::is_regular_file(p, ec) && ext != ".pkg" && ext != ".zar" && !p.parent_path().empty() &&
	                                         p.parent_path() != p)
		return FindGameRoot(Utf8(p.parent_path().wstring()));
	if (!fs::is_directory(p, ec)) return {}; // (ruta-juego) a .pkg / .exfat / missing path: nothing around it to offer
	if (fs::is_regular_file(p / L"eboot.bin", ec)) return path; // an eboot here: this folder (GameProblem says what is wrong)
	for (const fs::path& up: {p.parent_path(), p.parent_path().parent_path()})
		if (!up.empty() && up != p && fs::is_regular_file(up / L"eboot.bin", ec)) return Utf8(up.wstring());
	// (primer-arranque) 3 levels down (a whole drive chosen: "D:\\" > Juegos > PS5 > PPSA01341-app), at most 4000 folders
	// looked at (a drive's root is never walked whole).
	std::vector<fs::path> level {p};
	int                   seen = 0;
	for (int depth = 0; depth < 3 && seen < 4000; depth++) {
		std::vector<fs::path> next;
		for (const auto& dir: level) {
			int n = 0;
			for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end && n < 200 && seen < 4000;
			     it.increment(ec), n++) {
				if (!it->is_directory(ec)) continue;
				seen++;
				if (fs::is_regular_file(it->path() / L"eboot.bin", ec) && fs::is_directory(it->path() / L"sce_sys", ec))
					return Utf8(it->path().wstring());
				next.push_back(it->path());
			}
		}
		level.swap(next);
	}
	return {};
}

// (ruta-juego) The game path checked before the emulator starts (else it ends with exit code 1): the found subfolder /
// parent offered ("¿Usarla?"), each problem said in the launcher's language, the result in the log. true = good (maybe
// changed: the caller saves settings.ini). A missing param.json / param.sfo is a warning only.
bool CheckGamePath(std::string* game) {
	if (const std::string clean = NormalizarRutaJuego(*game); clean != *game) { // (primer-arranque)
		std::printf("[ruta-juego] \"%s\" -> \"%s\" (espacios, comillas o barra final quitados)\n", game->c_str(), clean.c_str());
		*game = clean;
	}
	std::string bad = GameProblem(*game);
	if (!bad.empty()) {
		const std::string found = FindGameRoot(*game);
		if (!found.empty() && found != *game && IsGame(found)) {
			const int answer = MessageBoxW(nullptr, Wide(Tr("Se ha encontrado el juego en:") + "\n" + found + "\n\n" + Tr("¿Usarla?")).c_str(),
			                               L"Demon's Souls", MB_YESNO | MB_ICONQUESTION | MB_TOPMOST);
			std::printf("[ruta-juego] %s -> found %s: %s\n", game->c_str(), found.c_str(), answer == IDYES ? "used" : "declined");
			if (answer == IDYES) {
				*game = found;
				bad.clear();
			}
		}
	}
	if (!bad.empty()) {
		std::string one = bad;
		for (auto& c: one) if (c == '\n') c = ' ';
		std::printf("[ruta-juego] %s: NO (%s)\n", game->c_str(), one.c_str());
		std::fflush(stdout);
		Message(bad);
		return false;
	}
	if (const std::string warn = GameWarning(*game); !warn.empty()) {
		std::printf("[ruta-juego] %s: ok, con aviso: %s\n", game->c_str(), warn.substr(0, warn.find('\n')).c_str());
		std::fflush(stdout);
		static std::string warned; // (once per folder and run: the picker and JUGAR both check it)
		if (warned != *game) Message(warn); // (said, then on: the player may go on)
		warned = *game;
		return true;
	}
	std::printf("[ruta-juego] %s: ok\n", game->c_str());
	std::fflush(stdout);
	return true;
}

// (ini-ruta) Where settings.ini lives: next to the exe when that folder can be written (as always); else (Archivos de
// programa, a read-only or OneDrive folder, Windows' controlled folder access) %APPDATA%\\Demon's Souls PC\\settings.ini,
// which also gets the exe folder's settings.ini the first time. Either one that exists and can be written is preferred.
bool CanWriteIn(const fs::path& dir) {
	const fs::path probe = dir / (L"settings-prueba-" + std::to_wstring(GetCurrentProcessId()) + L".tmp");
	HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (h == INVALID_HANDLE_VALUE) return false;
	CloseHandle(h);
	return true;
}

bool CanWriteFile(const fs::path& file) {
	HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (h == INVALID_HANDLE_VALUE) return false;
	CloseHandle(h);
	return true;
}

// (ini-ruta) A read-only settings.ini (the file's "Solo lectura" box): the player's own values, never written. Said in
// the launcher (its notice, in its language: set after this) with the file the launcher's changes go to ("" = none).
std::string g_ini_locked_target;

bool IsReadOnlyFile(const fs::path& file) {
	const DWORD a = GetFileAttributesW(file.c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0 && (a & FILE_ATTRIBUTE_READONLY) != 0;
}

// A copy the launcher writes: never with the read-only box of the file it came from (CopyFile keeps the attributes, so a
// read-only settings.ini copied to %APPDATA% could never be saved: "No se pudo guardar settings.ini" at every start).
void ClearReadOnly(const fs::path& file) {
	const DWORD a = GetFileAttributesW(file.c_str());
	if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY) != 0) SetFileAttributesW(file.c_str(), a & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY));
}

std::string SettingsIniPath(const fs::path& root) {
	std::error_code ec;
	const fs::path  local = root / L"settings.ini";
	fs::path        roaming;
	PWSTR           appdata = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_CREATE, nullptr, &appdata)) && appdata != nullptr)
		roaming = fs::path(appdata) / L"Demon's Souls PC" / L"settings.ini";
	if (appdata != nullptr) CoTaskMemFree(appdata);
	const auto u8 = [](const fs::path& p) { return Utf8(p.wstring()); };
	// (ini-ruta) A settings.ini next to the exe that the player made read-only: READ (its keys win, SetSettingsLock), the
	// launcher's changes to %APPDATA% (for the keys it does not hold). Before, that %APPDATA% copy alone was read once it
	// existed, and every later edit of the read-only file was ignored.
	if (!roaming.empty() && fs::is_regular_file(local, ec) && IsReadOnlyFile(local)) {
		fs::path target = roaming;
		fs::create_directories(target.parent_path(), ec);
		if (IsReadOnlyFile(target)) target = target.parent_path() / L"settings-lanzador.ini"; // (that one made read-only too)
		Port::SetSettingsLock(u8(target), u8(local));
		SetEnvironmentVariableW(L"KYTY_SETTINGS_INI", target.c_str());
		SetEnvironmentVariableW(L"KYTY_SETTINGS_INI_FIJO", local.c_str()); // (ds-telemetria's own read: the player's file wins)
		std::printf("[ini] leido: %s (de solo lectura: manda lo que pone); cambios del lanzador en %s (solo lo que no fija)\n",
		            u8(local).c_str(), u8(target).c_str());
		g_ini_locked_target = u8(target);
		return u8(target);
	}
	const bool local_ok = fs::exists(local, ec) ? CanWriteFile(local) && CanWriteIn(root) : CanWriteIn(root);
	if (local_ok || roaming.empty()) {
		// A settings.ini left in %APPDATA% by a run from a folder that could not be written: brought back here once.
		const bool back = !roaming.empty() && !fs::exists(local, ec) && fs::exists(roaming, ec);
		if (back && fs::copy_file(roaming, local, ec)) ClearReadOnly(local);
		std::printf("[ini] leido: %s (junto al exe%s)\n", u8(local).c_str(), back ? ", traido de %APPDATA%" : "");
		return u8(local);
	}
	fs::create_directories(roaming.parent_path(), ec);
	if (IsReadOnlyFile(roaming)) {
		// (ini-ruta) The %APPDATA% settings.ini made read-only by the player: read (its keys win), the launcher's changes
		// beside it in settings-lanzador.ini (before: never saved, "No se pudo guardar settings.ini" at every start).
		const fs::path target = roaming.parent_path() / L"settings-lanzador.ini";
		Port::SetSettingsLock(u8(target), u8(roaming));
		SetEnvironmentVariableW(L"KYTY_SETTINGS_INI", target.c_str());
		SetEnvironmentVariableW(L"KYTY_SETTINGS_INI_FIJO", roaming.c_str());
		std::printf("[ini] leido: %s (de solo lectura: manda lo que pone; la carpeta del exe no se puede escribir); cambios del lanzador en %s\n",
		            u8(roaming).c_str(), u8(target).c_str());
		g_ini_locked_target = u8(target);
		return u8(target);
	}
	const char* why = "copia de %APPDATA%";
	if (!fs::exists(roaming, ec) && fs::exists(local, ec)) { // (the shipped / old values)
		if (fs::copy_file(local, roaming, ec)) ClearReadOnly(roaming);
		why = "copiado de la carpeta del exe la primera vez";
	}
	std::printf("[port] settings.ini: %s cannot be written, using %s\n", u8(root).c_str(), u8(roaming).c_str());
	std::printf("[ini] leido: %s (la carpeta del exe no se puede escribir; %s)\n", u8(roaming).c_str(), why);
	SetEnvironmentVariableW(L"KYTY_SETTINGS_INI", roaming.c_str());
	return u8(roaming);
}

std::string PickFolderOnly() {
	std::string result;
	IFileOpenDialog* dialog = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return result;
	DWORD options = 0;
	dialog->GetOptions(&options);
	dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
	dialog->SetTitle(L"Demon's Souls: elige la carpeta del juego volcado (la que tiene eboot.bin y sce_sys)");
	if (SUCCEEDED(dialog->Show(nullptr))) {
		IShellItem* item = nullptr;
		if (SUCCEEDED(dialog->GetResult(&item))) {
			PWSTR path = nullptr;
			if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
				result = Utf8(path);
				CoTaskMemFree(path);
			}
			item->Release();
		}
	}
	dialog->Release();
	return result;
}

struct GameParam {
	std::string title_id, version, name;
};

GameParam ReadParam(const std::string& game) {
	GameParam param;
	std::string text; // (exfat: also from the game's image)
	if (!ReadGameFile(game, L"sce_sys/param.json", &text)) return param;
	try {
		const auto json = nlohmann::json::parse(text);
		param.title_id  = json.value("titleId", "");
		param.version   = json.value("contentVersion", "");
		if (json.contains("localizedParameters")) {
			const auto& lp   = json["localizedParameters"];
			const auto  lang = lp.value("defaultLanguage", "en-US");
			if (lp.contains(lang)) param.name = lp[lang].value("titleName", "");
		}
	} catch (...) {
	}
	return param;
}

// ---- (version-juego) The game's version for the launcher's warning and the log: sce_sys/param.json (contentVersion,
// else masterVersion / version), else sce_sys/param.sfo (VERSION / APP_VER, TITLE_ID / CONTENT_ID). The port's patches
// and hooks are made on the 01.007.000 eboot (released-PPSA01341_01.007.000.seeds). KYTY_VERSION_JUEGO_PRUEBA=01.004.000
// forces the version read (a test of the warning). ----
constexpr const char* kGameVersionExpected = "01.007.000";

struct GameVersion {
	std::string title, version, content_id, source; // source: param.json, param.sfo, prueba or empty
};

void ReadSfoData(const std::vector<uint8_t>& d, GameVersion* v);
void ReadSfo(const fs::path& file, GameVersion* v) {
	std::ifstream in(file, std::ios::binary);
	if (!in) return;
	ReadSfoData(std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()), v);
}
void ReadSfoData(const std::vector<uint8_t>& d, GameVersion* v) {
	const auto u16 = [&](size_t o) { return o + 2 <= d.size() ? static_cast<uint32_t>(d[o] | d[o + 1] << 8) : 0u; };
	const auto u32 = [&](size_t o) { return o + 4 <= d.size() ? static_cast<uint32_t>(d[o] | d[o + 1] << 8 | d[o + 2] << 16 | static_cast<uint32_t>(d[o + 3]) << 24) : 0u; };
	if (d.size() < 20 || d[0] != 0 || d[1] != 'P' || d[2] != 'S' || d[3] != 'F') return;
	const uint32_t keys = u32(8), data = u32(12), count = std::min<uint32_t>(u32(16), 4096);
	std::string ver, app;
	for (uint32_t i = 0; i < count; i++) {
		const size_t e = 20 + static_cast<size_t>(i) * 16;
		if (e + 16 > d.size()) break;
		const size_t ko = keys + u16(e), vo = data + static_cast<size_t>(u32(e + 12)), len = u32(e + 4);
		if (ko >= d.size() || vo >= d.size() || u16(e + 2) != 0x0204) continue; // only UTF-8 strings
		std::string key;
		for (size_t k = ko; k < d.size() && d[k] != 0; k++) key += static_cast<char>(d[k]);
		std::string val;
		for (size_t k = vo; k < d.size() && k < vo + len && d[k] != 0; k++) val += static_cast<char>(d[k]);
		if (key == "TITLE_ID" && v->title.empty()) v->title = val;
		else if (key == "CONTENT_ID" && v->content_id.empty()) v->content_id = val;
		else if (key == "VERSION") ver = val;
		else if (key == "APP_VER") app = val;
	}
	if (v->version.empty()) v->version = !ver.empty() ? ver : app;
	if (!v->version.empty()) v->source = "param.sfo";
}

GameVersion ReadGameVersion(const std::string& game) {
	GameVersion v;
	if (!game.empty()) {
		std::string text; // (exfat: also from the game's image)
		if (ReadGameFile(game, L"sce_sys/param.json", &text)) {
			try {
				const auto json = nlohmann::json::parse(text);
				v.title         = json.value("titleId", "");
				v.content_id    = json.value("contentId", "");
				for (const char* k: {"contentVersion", "masterVersion", "version"})
					if (v.version.empty() && json.contains(k) && json[k].is_string()) v.version = json[k].get<std::string>();
				if (!v.version.empty()) v.source = "param.json";
			} catch (...) {
			}
		}
		std::string sfo;
		if (v.version.empty() || v.title.empty())
			if (ReadGameFile(game, L"sce_sys/param.sfo", &sfo)) ReadSfoData(std::vector<uint8_t>(sfo.begin(), sfo.end()), &v);
	}
	if (const char* t = std::getenv("KYTY_VERSION_JUEGO_PRUEBA"); t != nullptr && *t != '\0') {
		v.version = t;
		v.source  = "prueba";
		if (v.title.empty()) v.title = "PPSA01341";
	}
	return v;
}

std::string TitleIdOf(const fs::path& sys) { // (carpeta-valida)
	{
		std::ifstream in(sys / L"param.json");
		if (in) {
			try {
				const auto json = nlohmann::json::parse(in);
				const std::string id = json.value("titleId", "");
				if (!id.empty()) return id;
			} catch (...) {
			}
		}
	}
	GameVersion v;
	ReadSfo(sys / L"param.sfo", &v);
	return v.title;
}

std::string TitleIdOfData(const std::string& json_text, const std::string& sfo) { // (exfat) TitleIdOf from the bytes
	if (!json_text.empty()) {
		try {
			const auto json = nlohmann::json::parse(json_text);
			const std::string id = json.value("titleId", "");
			if (!id.empty()) return id;
		} catch (...) {
		}
	}
	GameVersion v;
	ReadSfoData(std::vector<uint8_t>(sfo.begin(), sfo.end()), &v);
	return v.title;
}

// The region from the content id's service prefix (UP: America, EP: Europa, JP: Japon, HP: Asia).
std::string GameRegion(const GameVersion& v) {
	const std::string p = v.content_id.substr(0, std::min<size_t>(2, v.content_id.size()));
	if (p == "UP") return "America (UP)";
	if (p == "EP") return "Europa (EP)";
	if (p == "JP") return "Japon (JP)";
	if (p == "HP") return "Asia (HP)";
	return v.content_id.empty() ? "desconocida" : "desconocida (" + v.content_id + ")";
}

void LogGameVersion(const std::string& game, const char* when) {
	const GameVersion v = ReadGameVersion(game);
	const char* state = v.version.empty() ? "desconocida" : (v.version == kGameVersionExpected && (v.title.empty() || v.title == "PPSA01341")) ? "ok" : "DISTINTA";
	std::printf("[port] version del juego (%s): %s (esperada %s) %s; titulo %s, region %s%s%s\n", when,
	            v.version.empty() ? "?" : v.version.c_str(), kGameVersionExpected, state, v.title.empty() ? "?" : v.title.c_str(),
	            GameRegion(v).c_str(), v.source.empty() ? "" : ", de ", v.source.c_str());
	std::fflush(stdout);
}

// ---- (pkg1) The game from an archive: .zip / .7z / .rar extracted next to it (7-Zip if installed, else Windows' tar.exe),
// then checked (eboot.bin, sce_sys/param.json PPSA01341 01.007.000) and used as the game folder. A PS5 .pkg holds an
// encrypted PFS image (keys needed): not unpacked here, a clear message instead. ----

std::wstring ArchiveTool(bool* seven) {
	std::error_code ec;
	for (const wchar_t* var : {L"ProgramW6432", L"ProgramFiles", L"ProgramFiles(x86)"}) {
		wchar_t buf[MAX_PATH] = {};
		if (GetEnvironmentVariableW(var, buf, MAX_PATH) == 0) continue;
		const fs::path z = fs::path(buf) / L"7-Zip" / L"7z.exe";
		if (fs::exists(z, ec)) {
			*seven = true;
			return z.wstring();
		}
	}
	*seven = false;
	wchar_t sys[MAX_PATH] = {};
	GetSystemDirectoryW(sys, MAX_PATH);
	const fs::path t = fs::path(sys) / L"tar.exe";
	return fs::exists(t, ec) ? t.wstring() : std::wstring();
}

// Runs a command line hidden; its output in *out (when given). The exit code, or -1.
int RunHidden(const std::wstring& cmd, std::string* out, const std::function<void()>& pump) {
	SECURITY_ATTRIBUTES sa {sizeof(sa), nullptr, TRUE};
	HANDLE rd = nullptr, wr = nullptr;
	if (!CreatePipe(&rd, &wr, &sa, 0)) return -1;
	SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOW si {};
	si.cb         = sizeof(si);
	si.dwFlags    = STARTF_USESTDHANDLES;
	si.hStdOutput = wr;
	si.hStdError  = wr;
	si.hStdInput  = GetStdHandle(STD_INPUT_HANDLE);
	PROCESS_INFORMATION pi {};
	std::wstring line = cmd;
	if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
		CloseHandle(rd);
		CloseHandle(wr);
		return -1;
	}
	CloseHandle(wr);
	std::thread reader([&] {
		char  buf[4096];
		DWORD n = 0;
		while (ReadFile(rd, buf, sizeof(buf), &n, nullptr) && n > 0)
			if (out != nullptr) out->append(buf, n);
	});
	while (WaitForSingleObject(pi.hProcess, 50) == WAIT_TIMEOUT)
		if (pump) pump();
	reader.join();
	DWORD code = 0;
	GetExitCodeProcess(pi.hProcess, &code);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	CloseHandle(rd);
	return static_cast<int>(code);
}

// The uncompressed size from the tool's listing (7z l: the last summary line; tar -tv: the 5th column), 0 if unknown.
uint64_t ListedSize(const std::string& listing, bool seven) {
	uint64_t total = 0;
	std::vector<std::string> lines;
	size_t   start = 0;
	for (size_t k = 0; k <= listing.size(); k++)
		if (k == listing.size() || listing[k] == '\n') {
			lines.push_back(listing.substr(start, k - start));
			start = k + 1;
		}
	auto fields = [](const std::string& l) {
		std::vector<std::string> f;
		size_t                   k = 0;
		while (k < l.size()) {
			while (k < l.size() && std::isspace(static_cast<unsigned char>(l[k]))) k++;
			size_t b = k;
			while (k < l.size() && !std::isspace(static_cast<unsigned char>(l[k]))) k++;
			if (k > b) f.push_back(l.substr(b, k - b));
		}
		return f;
	};
	auto num = [](const std::string& t, uint64_t* v) {
		if (t.empty() || t.size() > 19) return false;
		for (char c : t)
			if (c < '0' || c > '9') return false;
		*v = std::stoull(t);
		return true;
	};
	if (seven) {
		// The last line after the final "-----" separator: "<date> <time> <size> <packed> N files[, M folders]".
		for (size_t k = lines.size(); k-- > 0;) {
			if (lines[k].rfind("-----", 0) == 0 || lines[k].find("-------------------") != std::string::npos) {
				for (size_t m = k + 1; m < lines.size(); m++) {
					const auto f = fields(lines[m]);
					for (const auto& t : f) {
						uint64_t v = 0;
						if (num(t, &v)) {
							total = v;
							break;
						}
					}
					if (total != 0) break;
				}
				break;
			}
		}
	} else {
		for (const auto& l : lines) {
			const auto f = fields(l);
			uint64_t   v = 0;
			if (f.size() >= 9 && !f[0].empty() && f[0][0] != 'd' && num(f[4], &v)) total += v;
		}
	}
	return total;
}

uint64_t FolderBytes(const fs::path& dir) {
	uint64_t        total = 0;
	std::error_code ec;
	for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
		if (it->is_regular_file(ec)) total += it->file_size(ec);
	return total;
}

// A small progress window (GDI only), pumped while the tool runs.
struct ExtractUi {
	HWND        hwnd = nullptr;
	std::wstring text;
	float       frac = 0;
};

LRESULT CALLBACK ExtractUiProc(HWND h, UINT m, WPARAM w, LPARAM l) {
	auto* ui = reinterpret_cast<ExtractUi*>(GetWindowLongPtrW(h, GWLP_USERDATA));
	if (m == WM_PAINT && ui != nullptr) {
		PAINTSTRUCT ps;
		HDC         dc = BeginPaint(h, &ps);
		RECT        rc;
		GetClientRect(h, &rc);
		FillRect(dc, &rc, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
		RECT tr {16, 12, rc.right - 16, 60};
		SetBkMode(dc, TRANSPARENT);
		DrawTextW(dc, ui->text.c_str(), -1, &tr, DT_LEFT | DT_WORDBREAK);
		RECT bar {16, 70, rc.right - 16, 92};
		FrameRect(dc, &bar, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
		RECT fill = bar;
		InflateRect(&fill, -2, -2);
		fill.right = fill.left + static_cast<LONG>((fill.right - fill.left) * std::clamp(ui->frac, 0.0f, 1.0f));
		HBRUSH b   = CreateSolidBrush(RGB(176, 140, 60));
		FillRect(dc, &fill, b);
		DeleteObject(b);
		EndPaint(h, &ps);
		return 0;
	}
	if (m == WM_CLOSE) return 0; // (not closable while extracting)
	return DefWindowProcW(h, m, w, l);
}

void ExtractUiOpen(ExtractUi* ui) {
	static bool registered = false;
	if (!registered) {
		WNDCLASSW wc {};
		wc.lpfnWndProc   = ExtractUiProc;
		wc.hInstance     = GetModuleHandleW(nullptr);
		wc.lpszClassName = L"DsExtractUi";
		wc.hCursor       = LoadCursor(nullptr, IDC_WAIT);
		RegisterClassW(&wc);
		registered = true;
	}
	const int w = 520, h = 140;
	ui->hwnd    = CreateWindowExW(WS_EX_TOPMOST, L"DsExtractUi", L"Demon's Souls: preparando el juego", WS_CAPTION | WS_POPUP | WS_VISIBLE,
	                              (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, nullptr, nullptr,
	                              GetModuleHandleW(nullptr), nullptr);
	if (ui->hwnd != nullptr) SetWindowLongPtrW(ui->hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ui));
}

void ExtractUiPump(ExtractUi* ui) {
	if (ui->hwnd != nullptr) InvalidateRect(ui->hwnd, nullptr, FALSE);
	MSG msg;
	while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
}

// The folder holding eboot.bin at or under dir (3 levels at most: "PPSA01341-app0\" inside the archive).
fs::path FindGameUnder(const fs::path& dir) {
	std::error_code ec;
	if (fs::exists(dir / L"eboot.bin", ec)) return dir;
	for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
		if (it.depth() > 3) {
			it.disable_recursion_pending();
			continue;
		}
		if (it->is_directory(ec) && fs::exists(it->path() / L"eboot.bin", ec)) return it->path();
	}
	return {};
}

GameParam ReadParam(const std::string& game);

// The checks for a game made from an archive: eboot.bin, sce_sys/param.json, PPSA01341 and (asked) 01.007.000.
bool CheckExtractedGame(const fs::path& game) {
	std::error_code ec;
	if (!fs::exists(game / L"eboot.bin", ec) || !fs::exists(game / L"sce_sys" / L"param.json", ec)) {
		Message("El archivo no contiene el juego volcado (falta eboot.bin o sce_sys\\param.json).");
		return false;
	}
	const GameParam p = ReadParam(Utf8(game.wstring()));
	if (p.title_id != "PPSA01341") {
		Message("Ese juego no es Demon's Souls PPSA01341 (titleId: " + (p.title_id.empty() ? std::string("ninguno") : p.title_id) + ").");
		return false;
	}
	if (p.version != "01.007.000")
		return MessageBoxW(nullptr,
		                   Wide("La version del juego es " + (p.version.empty() ? std::string("desconocida") : p.version) +
		                        "; el port esta hecho para 01.007.000 (con otra puede fallar).\n\n¿Usarla igualmente?")
		                       .c_str(),
		                   L"Demon's Souls", MB_YESNO | MB_ICONWARNING) == IDYES;
	return true;
}

// Extracts the archive into "<its folder>\<its name>\" and returns the game folder inside, or "" (a message shown).
std::string GameFromArchive(const fs::path& archive) {
	std::wstring ext = archive.extension().wstring();
	for (auto& c : ext) c = static_cast<wchar_t>(towlower(c));
	if (ext == L".pkg") {
		Message("Este .pkg esta cifrado (los .pkg de PS5 guardan el juego en una imagen PFS cifrada) y no se puede abrir aqui.\n\n"
		        "Hace falta la carpeta app0 ya extraida (la que tiene eboot.bin y sce_sys): eligela con \"Carpeta\".");
		return {};
	}
	bool               seven = false;
	const std::wstring tool  = ArchiveTool(&seven);
	if (tool.empty()) {
		Message("No se encontro ni 7-Zip ni tar.exe de Windows para abrir el archivo. Instala 7-Zip o extraelo tu y elige la carpeta.");
		return {};
	}
	const std::wstring q = L"\"" + archive.wstring() + L"\"";
	std::string        listing;
	const int          lc = RunHidden(seven ? L"\"" + tool + L"\" l " + q : L"\"" + tool + L"\" -tvf " + q, &listing, nullptr);
	if (lc != 0) {
		Message(seven ? "7-Zip no pudo leer el archivo (danado o con contrasena)."
		              : "tar.exe de Windows no pudo leer el archivo (los .rar/.7z necesitan Windows 11 reciente). Instala 7-Zip y vuelve a elegirlo.");
		return {};
	}
	std::error_code ec;
	const uint64_t  need = ListedSize(listing, seven);
	const fs::path  dest = archive.parent_path() / archive.stem();
	if (fs::exists(dest, ec) && !fs::is_empty(dest, ec)) {
		const fs::path found = FindGameUnder(dest);
		if (!found.empty() &&
		    MessageBoxW(nullptr, (L"Ya hay un juego extraido en:\n" + found.wstring() + L"\n\n\u00BFUsar ese (Si) o extraer de nuevo encima (No)?").c_str(),
		                L"Demon's Souls", MB_YESNO | MB_ICONQUESTION) == IDYES)
			return CheckExtractedGame(found) ? Utf8(found.wstring()) : std::string();
	}
	ULARGE_INTEGER free_bytes {};
	if (GetDiskFreeSpaceExW(archive.parent_path().wstring().c_str(), &free_bytes, nullptr, nullptr)) {
		const uint64_t want = (need != 0 ? need : fs::file_size(archive, ec)) + (512ull << 20);
		if (free_bytes.QuadPart < want) {
			Message("No hay espacio suficiente en el disco: hacen falta " + std::to_string(want >> 30) + " GB y quedan " +
			        std::to_string(free_bytes.QuadPart >> 30) + " GB.");
			return {};
		}
	}
	fs::create_directories(dest, ec);
	const uint64_t base = FolderBytes(dest);
	ExtractUi      ui;
	ui.text = L"Extrayendo el juego en:\n" + dest.wstring();
	ExtractUiOpen(&ui);
	auto last = std::chrono::steady_clock::now();
	auto pump = [&] {
		const auto now = std::chrono::steady_clock::now();
		if (need != 0 && now - last > std::chrono::milliseconds(700)) {
			last    = now;
			ui.frac = static_cast<float>(static_cast<double>(FolderBytes(dest) - std::min(base, FolderBytes(dest))) / static_cast<double>(need));
		}
		ExtractUiPump(&ui);
	};
	const std::wstring qd = L"\"" + dest.wstring() + L"\"";
	const int          xc = RunHidden(seven ? L"\"" + tool + L"\" x -y -o" + qd + L" " + q : L"\"" + tool + L"\" -xf " + q + L" -C " + qd, nullptr, pump);
	if (ui.hwnd != nullptr) DestroyWindow(ui.hwnd);
	ExtractUiPump(&ui);
	if (xc != 0) {
		Message("La extraccion fallo (codigo " + std::to_string(xc) + "). Revisa el archivo o el espacio libre.");
		return {};
	}
	const fs::path found = FindGameUnder(dest);
	if (found.empty()) {
		Message("El archivo no contiene el juego volcado (no hay eboot.bin).");
		return {};
	}
	return CheckExtractedGame(found) ? Utf8(found.wstring()) : std::string();
}

std::string PickArchive() {
	std::string      result;
	IFileOpenDialog* dialog = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return result;
	const COMDLG_FILTERSPEC types[] = {{L"Juego (.zip .7z .rar .pkg .zar .exfat .img)", L"*.zip;*.7z;*.rar;*.pkg;*.zar;*.exfat;*.img"}, {L"Todos", L"*.*"}};
	dialog->SetFileTypes(2, types);
	DWORD options = 0;
	dialog->GetOptions(&options);
	dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);
	dialog->SetTitle(L"Demon's Souls: elige el archivo del juego (.zip, .7z, .rar, .pkg, .zar o imagen exFAT .exfat/.img)");
	if (SUCCEEDED(dialog->Show(nullptr))) {
		IShellItem* item = nullptr;
		if (SUCCEEDED(dialog->GetResult(&item))) {
			PWSTR path = nullptr;
			if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
				result = Utf8(path);
				CoTaskMemFree(path);
			}
			item->Release();
		}
	}
	dialog->Release();
	return result;
}

// The game picker: a folder (as before) or an archive, extracted and checked. "" = cancelled or failed (message shown).
std::string PickFolder() {
	const int choice = MessageBoxW(nullptr,
	                               L"\u00BFComo tienes el juego?\n\nSi: una carpeta ya extraida (la que tiene eboot.bin y sce_sys).\n"
	                               L"No: un archivo (.zip, .7z, .rar, .pkg o .zar; se extrae al lado y se usa esa carpeta) o una imagen exFAT "
	                               L"(.exfat / .img, el volcado ya descifrado: se carga directamente, sin extraer).",
	                               L"Demon's Souls: carpeta del juego", MB_YESNOCANCEL | MB_ICONQUESTION);
	if (choice == IDYES) {
		// (carpeta-valida) The game folder from the one chosen (itself, a subfolder or the parent), checked: a clear message
		// of what is missing instead of a folder that fails at the shaders or the first frame.
		// (ruta-juego) A subfolder / parent with the game: offered ("¿Usarla?"), never taken without asking.
		std::string chosen = PickFolderOnly();
		if (chosen.empty()) return {};
		std::printf("[port] game folder chosen: %s\n", chosen.c_str());
		if (!CheckGamePath(&chosen)) return {};
		return chosen;
	}
	if (choice != IDNO) return {};
	const std::string picked = PickArchive();
	if (picked.empty()) return {};
	const fs::path p = fs::path(Wide(picked));
	std::wstring   ext = p.extension().wstring();
	for (auto& c : ext) c = static_cast<wchar_t>(towlower(c));
	if (ext == L".zar") return picked; // (Kyty's own archive: the emulator opens it as it is)
	if (ext == L".exfat" || ext == L".img") { // (exfat) the image is read as it is, never extracted: checked first
		const std::string bad = GameProblem(picked);
		std::printf("[port] game image chosen: %s (%s)\n", picked.c_str(), bad.empty() ? "ok" : bad.c_str());
		if (!bad.empty()) {
			Message(bad);
			return {};
		}
		return picked;
	}
	std::printf("[port] game archive: %s\n", picked.c_str());
	const std::string game = GameFromArchive(p);
	std::printf("[port] game archive -> %s\n", game.empty() ? "(none)" : game.c_str());
	return game;
}

// ---- The CPUs (run-windows.ps1): the largest L3 of a CPU with several, the performance cores of a hybrid one. ----

uint64_t g_x3d_widened = 0; // (x3d-todas) the narrower affinity the process was born with (0: none)

uint64_t LargestL3Mask() {
	DWORD length = 0;
	GetLogicalProcessorInformationEx(RelationCache, nullptr, &length);
	if (length == 0) return 0;
	std::vector<uint8_t> buffer(length);
	if (!GetLogicalProcessorInformationEx(RelationCache, reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data()),
	                                      &length))
		return 0;
	uint64_t best_mask = 0, best_size = 0, min_size = ~uint64_t(0);
	int      count     = 0;
	for (DWORD offset = 0; offset < length;) {
		const auto* info = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data() + offset);
		if (info->Relationship == RelationCache && info->Cache.Level == 3 && info->Cache.GroupMask.Group == 0) {
			count++;
			min_size = std::min<uint64_t>(min_size, info->Cache.CacheSize);
			if (info->Cache.CacheSize > best_size) {
				best_size = info->Cache.CacheSize;
				best_mask = info->Cache.GroupMask.Mask;
			}
		}
		offset += info->Size;
	}
	// (ds-pc-port47) Only a CPU whose L3 caches differ (an asymmetric V-Cache part: 7950X3D, 9950X3D): one CCD for the
	// game. One L3, or several of one size (7950X, Threadripper, Intel): 0, no affinity at all.
	return count >= 2 && best_size > min_size ? best_mask : 0;
}

std::string PerformanceCpus(uint64_t allowed) {
	ULONG length = 0;
	GetSystemCpuSetInformation(nullptr, 0, &length, GetCurrentProcess(), 0);
	if (length == 0) return {};
	std::vector<uint8_t> buffer(length);
	if (!GetSystemCpuSetInformation(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data()), length, &length,
	                                GetCurrentProcess(), 0))
		return {};
	struct Cpu {
		int cpu, core, cls;
	};
	std::vector<Cpu> cpus;
	for (ULONG offset = 0; offset < length;) {
		const auto* set = reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data() + offset);
		if (set->Type == CpuSetInformation && set->CpuSet.Group == 0)
			cpus.push_back({set->CpuSet.LogicalProcessorIndex, set->CpuSet.CoreIndex, set->CpuSet.EfficiencyClass});
		offset += set->Size;
	}
	int lo = 255, hi = 0, interrupts = -1;
	for (const auto& c: cpus) {
		lo = std::min(lo, c.cls);
		hi = std::max(hi, c.cls);
		if (c.cpu == 0) interrupts = c.core;
	}
	if (lo == hi) return {};
	std::string list;
	for (const auto& c: cpus) {
		if (c.cls != hi || c.core == interrupts || c.cpu >= 64 || (allowed & (1ull << c.cpu)) == 0) continue;
		if (!list.empty()) list += ",";
		list += std::to_string(c.cpu);
	}
	return list;
}

// ---- The precompile program (kyty_shader_precompile.exe), as run-windows.ps1 runs it before the game. ----

int RunHidden(const fs::path& exe, const std::wstring& args, const fs::path& dir, const fs::path& output, uint64_t affinity) {
	std::wstring        command = L"\"" + exe.wstring() + L"\" " + args;
	SECURITY_ATTRIBUTES sa {sizeof(sa), nullptr, TRUE};
	HANDLE              out = CreateFileW(output.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
	STARTUPINFOW        si {};
	si.cb         = sizeof(si);
	si.dwFlags    = STARTF_USESTDHANDLES;
	si.hStdOutput = out;
	si.hStdError  = out;
	PROCESS_INFORMATION pi {};
	const BOOL started = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr,
	                                    dir.c_str(), &si, &pi);
	if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
	if (!started) return -1;
	if (affinity != 0) SetProcessAffinityMask(pi.hProcess, static_cast<DWORD_PTR>(affinity));
	ResumeThread(pi.hThread);
	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD code = 1;
	GetExitCodeProcess(pi.hProcess, &code);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return static_cast<int>(code);
}


// (precomp-causa) A path as one argument of a command line: in quotes, its trailing backslashes doubled. A game at a
// drive's root ("E:\\") gave "E:\\" and \\" escaped the closing quote: kyty_shader_precompile.exe got a broken --game and
// every argument after it (as ds-precompile Quote).
std::wstring ComillasRuta(const std::wstring& w) {
	size_t n = 0;
	for (size_t i = w.size(); i > 0 && w[i - 1] == L'\\'; i--) n++;
	return L"\"" + w + std::wstring(n, L'\\') + L"\"";
}

void PrepareShaders(const fs::path& root, const std::string& game, const GameParam& param, uint64_t affinity, int cpus) {
	const fs::path tool   = root / L"kyty_shader_precompile.exe";
	const fs::path states = root / L"tools" / L"local" / L"static-precompile" / L"pass-states.json";
	std::error_code ec;
	// (precomp-causa) pass-states.json is inside kyty_shader_precompile.exe too: a zip without the tools folder (12/2026's
	// release) made no seed file here, and every shard of "Preparar shaders" failed ("shard0of512-seeds").
	if (!fs::exists(tool, ec)) return;
	const bool states_shipped = fs::is_regular_file(states, ec);
	if (!states_shipped) std::printf("[port] shaders: no %s; the seed file is made with the copy inside kyty_shader_precompile.exe\n", "tools\\local\\static-precompile\\pass-states.json");
	// (precomp-version) Another build's program (or one that does not start): none of its seeds, hints or inputs.
	if (!Port::Precompile::ToolProblem(root).empty()) return;
	const std::wstring wgame = ComillasRuta(Wide(game)); // (precomp-causa)
	const std::wstring name  = !param.title_id.empty() && !param.version.empty()
	                               ? Wide("seeds-" + param.title_id + "_" + param.version + ".seeds")
	                               : L"seeds.seeds";
	const fs::path seeds = root / name;
	const fs::path stamp_file = fs::path(seeds.wstring() + L".program");
	const auto     tool_time  = fs::last_write_time(tool, ec);
	const std::string stamp   = std::to_string(fs::file_size(tool, ec)) + " " +
	                          std::to_string(tool_time.time_since_epoch().count());
	const fs::path log = root / L"logs" / L"precompile.log";
	const bool     have  = fs::exists(seeds, ec);
	const bool     stale = have && ReadText(stamp_file).find(stamp) == std::string::npos;
	if (!have || stale) {
		SplashStatus("Preparando shaders 1/3: la lista de shaders del juego (solo la primera vez)...");
		const fs::path made = stale ? fs::path(seeds.wstring() + L".new") : seeds;
		if (RunHidden(tool, L"--game " + wgame + L" --make-seeds \"" + made.wstring() + L"\"" +
		                        (states_shipped ? L" --states \"" + states.wstring() + L"\"" : std::wstring()),
		              root, log, affinity) == 0 &&
		    fs::exists(made, ec)) {
			// (10-27c) A new exe that lists the same shaders keeps the seed file as it was (its time too): the prefetch
			// inputs stay current and the start-up precompile's shards done stay done.
			if (stale && ReadText(made) == ReadText(seeds)) {
				fs::remove(made, ec);
				std::printf("[port] shaders: new program, same shader list: the seed file is kept\n");
			} else if (stale) {
				fs::rename(made, seeds, ec);
			}
			std::ofstream(stamp_file, std::ios::binary) << stamp;
		} else if (!have) {
			std::printf("[port] shaders: listing failed: the game compiles its shaders when they first appear\n");
			return;
		}
	}
	// (10-27b) The release's specialization hints (tools/local/static-precompile/hints-<title>_<version>.hints, shipped:
	// recorded play without the game's code), completed with the seed file's code into released-<title>_<version>.seeds
	// next to the exe: the shader prefetch starts with them (PipelineCache::StartShaderPrefetch), what a PC without a
	// recording of its own compiled one by one in the first fights (precompile-windows.ps1 does the same).
	if (!param.title_id.empty() && !param.version.empty()) {
		const std::string id       = param.title_id + "_" + param.version;
		const fs::path    hints    = root / L"tools" / L"local" / L"static-precompile" / Wide("hints-" + id + ".hints");
		const fs::path    released = root / Wide("released-" + id + ".seeds");
		const auto        newer    = [&](const fs::path& a, const fs::path& b) {
            std::error_code e;
            return fs::last_write_time(a, e) > fs::last_write_time(b, e);
		};
		if (fs::exists(hints, ec) && (!fs::exists(released, ec) || newer(seeds, released) || newer(hints, released))) {
			SplashStatus("Preparando shaders 2/3: especializaciones de partidas grabadas (unos segundos)...");
			if (RunHidden(tool, L"--game " + wgame + L" --seeds \"" + seeds.wstring() + L"\" --apply-hints \"" + hints.wstring() +
			                        L"\" --out \"" + released.wstring() + L"\"",
			              root, root / L"logs" / L"apply-hints.log", affinity) != 0) {
				fs::remove(released, ec);
				std::printf("[port] shaders: the release's hints could not be applied: the seeds alone\n");
			} else {
				std::printf("[port] shaders: %s made from the release's hints\n", ("released-" + id + ".seeds").c_str());
			}
		}
	}
	const fs::path status_file = root / L"logs" / L"precompile-status.txt";
	const std::wstring base    = L"--game " + wgame + L" --seeds \"" + seeds.wstring() + L"\" ";
	if (RunHidden(tool, base + L"--status", root, status_file, affinity) != 0) return;
	const std::string status = ReadText(status_file);
	std::printf("[port] shaders: %s\n", status.find("inputs current") != std::string::npos ? "prefetch inputs ready" : "making the prefetch inputs");
	if (status.find("inputs current") == std::string::npos) {
		SplashStatus("Preparando shaders 3/3: para esta grafica (primera vez o driver nuevo: un minuto). Despues se compilan todos los pipelines con su barra de progreso.");
		if (RunHidden(tool, base + L"--no-pipelines --static-inputs --threads " + std::to_wstring(cpus), root, log, affinity) != 0)
			std::printf("[port] shaders: making the prefetch inputs failed\n");
	}
	std::fflush(stdout);
}

// (ds-pc-port37) "Metricas" as the emulator launcher's: its metricas.ps1 window (always on top: GPU, VRAM, CPU, RAM, FPS,
// the frametime graph, the upscaler, frame generation, Anti-Lag and the Souls mode), with the launcher.ini values it
// reads (scalelabel, fglabel, antilagon, soulsmodo, dlsspreset) written from settings.ini as the launcher writes them.
void StartMetricsWindow(const fs::path& root, const Port::Settings& s, const Port::PcInfo& pc) {
	std::error_code ec;
	const fs::path script = root / L"metricas.ps1";
	if (!fs::exists(script, ec)) {
		std::printf("[port] metrics: metricas.ps1 not found next to the exe\n");
		return;
	}
	const std::string souls = s.souls_mode;
	const std::string modo  = souls == "ligero" ? "Modo Souls ligero" : souls == "ligero-plus" ? "Modo Souls ligero +" : souls == "equilibrado" ? "Modo Souls equilibrado"
	                        : souls == "ultra" ? "Modo Souls ultra" : souls == "extremo" ? "Modo Souls extremo"
	                        : souls == "low" ? "Modo Souls PC low profile" : souls == "sin-tirones" ? "Optimizado 16 GB / 8 GB" : !Port::Ps5ModeLabel(s.ps5_mode).empty() ? Port::Ps5ModeLabel(s.ps5_mode).c_str() : "Personalizado";
	const bool  fixed = Port::FixedFg(s); // (11-22) the optimizado mode too: its x2 counted as generated
	std::string fg    = fixed ? modo : Port::FrameGenLabel(s.framegen);
	std::string al    = "No";
	if (fixed) al = "Ultra";
	else if (s.framegen.rfind("dlss", 0) == 0) al = s.antilag_dlssg == "ultra" ? "Ultra (Reflex apagado)" : s.antilag_dlssg == "normal" ? "Normal (Reflex apagado)" : "Reflex (DLSS-G)";
	else if (s.framegen.rfind("amd", 0) == 0) {
		const std::string m = s.antilag_mode.empty() || s.antilag_mode == "auto" ? (pc.amd ? "amd2" : "normal") : s.antilag_mode;
		al = m == "amd2" ? "Anti-Lag 2 (AMD)" : m == "ultra" ? "Ultra" : m == "no" ? "No" : "Normal";
	}
	const int preset = s.dlss_preset == "K" ? 1 : s.dlss_preset == "L" ? 2 : s.dlss_preset == "M" ? 3 : 0;
	{
		std::ofstream ini(root / L"launcher.ini", std::ios::binary | std::ios::trunc);
		const char* scale = Port::kResModes[0].label;
		for (int i = 0; i < Port::kResModeCount; i++)
			if (s.res == Port::kResModes[i].id) scale = Port::kResModes[i].label;
		ini << "scalelabel=" << scale << "\r\n"
		    << "fglabel=" << fg << "\r\n"
		    << "antilagon=" << al << "\r\n"
		    << "soulsmodo=" << modo << "\r\n"
		    << "dlsspreset=" << preset << "\r\n"
		    // (11-11) DLSS 5 for the metrics' Modelo row ("No" or its intensity and file)
		    << "dlss5=" << (s.dlss5.empty() || s.dlss5 == "0" ? std::string("No")
		                                                       : "Si (" + s.dlss5_strength + (s.dlss5_unsigned ? ", no oficial)" : ")"))
		    << "\r\n";
	}
	std::wstring command = L"\"" + std::wstring(_wgetenv(L"SystemRoot") != nullptr ? _wgetenv(L"SystemRoot") : L"C:\\Windows") +
	                       L"\\System32\\WindowsPowerShell\\v1.0\\powershell.exe\" -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"" +
	                       script.wstring() + L"\" -LogDir \"" + (root / L"logs").wstring() + L"\" -Proceso \"Demon's Souls\"";
	if (s.simulate_vram8) command += L" -VramMB 8192";
	else if (s.simulate_vram6) command += L" -VramMB 6144"; // (sim-vram6)
	if (s.simulate_ram16) command += L" -RamGB 16"; // (11-12) the RAM ballast held is left out
	STARTUPINFOW        si {};
	PROCESS_INFORMATION pi {};
	si.cb = sizeof(si);
	if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | DETACHED_PROCESS, nullptr, root.c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		std::printf("[port] metrics: metricas.ps1 started (as the emulator launcher's)\n");
	} else {
		std::printf("[port] metrics: metricas.ps1 did not start (%lu)\n", GetLastError());
	}
}

void BackupSaves(const fs::path& root) {
	std::error_code ec;
	const fs::path  src = root / L"_SaveData";
	if (!fs::exists(src, ec)) return;
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t stamp[32];
	swprintf(stamp, 32, L"%04u%02u%02u-%02u%02u%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	const fs::path dst = root / L"_SaveData-copias" / stamp;
	fs::create_directories(dst, ec);
	fs::copy(src, dst, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
	// (trucos-partida) the cheats' save too, in its own folder of the copy
	if (const fs::path cheats = root / L"_SaveData-trucos"; fs::is_directory(cheats, ec)) {
		ec.clear();
		fs::copy(cheats, dst / L"_SaveData-trucos", fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
	}
	// (rando-partida) and the randomizer's own playthrough
	if (const fs::path rando = root / L"_SaveData-randomizer"; fs::is_directory(rando, ec)) {
		ec.clear();
		fs::copy(rando, dst / L"_SaveData-randomizer", fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
	}
}

void SetEnv(const std::string& key, const std::string& value) {
	// (Both: the C runtime's copy, which the emulator reads, and the process', which DLLs and child processes read.)
	_putenv_s(key.c_str(), value.c_str());
	SetEnvironmentVariableA(key.c_str(), value.empty() ? nullptr : value.c_str());
}

std::atomic<bool> g_restart {false};
std::atomic<bool> g_restart_launcher {false}; // (ds-pc-port38) an update / restore: the new start opens the launcher
fs::path          g_exe;

std::atomic<bool> g_back_to_launcher {false}; // (11-09) the game was started from the launcher (JUGAR)

// (jugar-motivo) logs\last-game.txt: this game's pid, log, whether its first frame was presented and how it ended. The
// next launcher (the one ReopenLauncher starts, --prev-pid: it also reads the exit code; or any later start, after a
// crash that reopened nothing) reads it and says, in its window and its log, why a JUGAR came back with no game.
fs::path                 g_last_game_file;
std::string              g_game_log;
std::string              g_game_path; // (ruta-juego) the --game path, for exit code 1's report
std::atomic<bool>        g_game_started {false};
std::atomic<bool>        g_game_frame {false};
std::atomic<const char*> g_game_end_how {nullptr};

void WriteLastGame(const char* state) {
	if (g_last_game_file.empty()) return;
	const char* how = g_game_end_how.load();
	if (FILE* f = _wfopen(g_last_game_file.c_str(), L"wb"); f != nullptr) {
		std::fprintf(f, "pid=%lu\nlog=%s\nstate=%s\nframe=%d\nhow=%s\ngame=%s\n", GetCurrentProcessId(), g_game_log.c_str(), state,
		             g_game_frame.load() ? 1 : 0, how != nullptr ? how : "", g_game_path.c_str());
		std::fclose(f);
	}
}

void NoteGameEnd(const char* how) {
	if (!g_game_started.load()) return;
	const char* none = nullptr;
	g_game_end_how.compare_exchange_strong(none, how);
	WriteLastGame("ended");
	Port::Telemetria::NoteEnd(g_game_end_how.load()); // (telemetria1) the first "how" only, one small file write
}

std::atomic<bool> g_launcher_reopened {false}; // (telemetria1) this process already started the next launcher

// (11-09) The game ended (F1's "Cerrar el juego", the window's X, a normal exit): the launcher opens again in a new
// process (the emulator cannot go back to the launcher in this one). Not after a restart (that start is its own).
void ReopenLauncher() {
	NoteGameEnd("salida normal del proceso"); // (jugar-motivo; a more precise "how" was set by the caller)
	if (g_restart.load() || !g_back_to_launcher.exchange(false)) {
		// (telemetria1) No launcher reopens (and no restart): the hidden sender, which waits for this process to end. A
		// reopened launcher or a restart starts it itself (Telemetria::StartupCheck).
		if (!g_restart.load() && !g_launcher_reopened.load()) Port::Telemetria::SpawnAtEnd(g_exe);
		return;
	}
	g_launcher_reopened = true; // (telemetria1)
	std::wstring        command = L"\"" + g_exe.wstring() + L"\" --restarted --lanzador --prev-pid " + std::to_wstring(GetCurrentProcessId());
	STARTUPINFOW        si {};
	PROCESS_INFORMATION pi {};
	si.cb = sizeof(si);
	if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, g_exe.parent_path().c_str(), &si, &pi)) {
		AllowSetForegroundWindow(pi.dwProcessId);
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}
}

void RestartIfAsked() {
	if (g_restart.load()) NoteGameEnd("reinicio pedido (Reiniciar ahora, una actualización o una restauración)"); // (jugar-motivo)
	if (!g_restart.exchange(false)) return ReopenLauncher();
	// (ds-pc-port38) After an update or a restore the new version starts at the launcher (--lanzador), never the game by
	// itself; F1's "Reiniciar ahora" still goes straight back to the game (--restarted alone).
	std::wstring command = L"\"" + g_exe.wstring() + L"\" --restarted";
	if (g_restart_launcher.exchange(false)) command += L" --lanzador";
	STARTUPINFOW        si {};
	PROCESS_INFORMATION pi {};
	si.cb = sizeof(si);
	if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, g_exe.parent_path().c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}
}

// (ds-pc-port29) A crash leaves logs\crash-<time>.txt: the exception code, the faulting module and its offset.
// (ds-pc-port38) And always some evidence (the AMD multi frame generation run of 11-01 ended with no crash file: its last
// line was a title-screen stat, then nothing). Why a crash could leave nothing: a DLL loaded later (Streamline's
// sl.interposer / sl.common, a driver or overlay) replaced the unhandled-exception filter; a stack overflow, whose filter
// ran out of stack on the faulting thread; a heap corruption or a C runtime fast fail (invalid parameter, abort,
// std::terminate, a pure virtual call) that never reaches a filter. So: the writing is done by a thread of its own
// (its own stack, started at the beginning), fed by (1) the unhandled-exception filter, re-armed every half second
// (and chained to whatever replaced it), (2) a last vectored handler for the codes no one recovers from (stack overflow,
// heap corruption, fast fail; never access violations: the emulator's guest memory relies on those), (3) the C runtime's
// invalid parameter / pure call / abort / terminate handlers. Each writes crash-<time>.txt (code, module + offset,
// 32 frames) and crash-<time>.dmp (MiniDumpWriteDump, dbghelp.dll loaded by name: no Windows Error Reporting needed).
// A fast fail the kernel ends the process for (no user-mode code runs) is reported at the next start from Windows Error
// Reporting's archive (ReportPreviousWerCrash).
std::wstring g_crash_dir;

struct CrashJob {
	EXCEPTION_POINTERS* info      = nullptr;
	DWORD               thread_id = 0;
	char                what[160] = {};
};
CrashJob          g_crash_job;
HANDLE            g_crash_go   = nullptr;
HANDLE            g_crash_done = nullptr;
std::atomic<bool> g_crash_written {false};
DWORD             g_crash_thread_id = 0;
LPTOP_LEVEL_EXCEPTION_FILTER g_chained_filter = nullptr;
thread_local int  t_in_filter = 0;

std::wstring CrashStamp() {
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t text[64];
	swprintf(text, 64, L"%04u%02u%02u-%02u%02u%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	return text;
}

void ModuleOf(uintptr_t addr, wchar_t* name, unsigned long long* off) {
	HMODULE mod = nullptr;
	wcscpy_s(name, MAX_PATH, L"?");
	*off = addr;
	if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(addr), &mod) &&
	    mod != nullptr) {
		GetModuleFileNameW(mod, name, MAX_PATH);
		*off = addr - reinterpret_cast<uintptr_t>(mod);
	}
}

// On the crash thread (its own stack): the text file and the minidump.
void WriteCrashFiles(const CrashJob& job) {
	const std::wstring stamp = CrashStamp();
	const DWORD code = job.info != nullptr && job.info->ExceptionRecord != nullptr ? job.info->ExceptionRecord->ExceptionCode : 0;
	const uintptr_t addr =
	    job.info != nullptr && job.info->ExceptionRecord != nullptr ? reinterpret_cast<uintptr_t>(job.info->ExceptionRecord->ExceptionAddress) : 0;
	wchar_t            name[MAX_PATH];
	unsigned long long off = 0;
	ModuleOf(addr, name, &off);
	const std::wstring txt = g_crash_dir + L"\\crash-" + stamp + L".txt";
	if (FILE* f = _wfopen(txt.c_str(), L"w"); f != nullptr) {
		std::fprintf(f, "%s (thread %lu)\n", job.what, job.thread_id);
		std::fwprintf(f, L"exception 0x%08lx at %p\nmodule %ls + 0x%llx\n", code, reinterpret_cast<void*>(addr), name, off);
		if (job.info != nullptr && job.info->ExceptionRecord != nullptr && code == EXCEPTION_ACCESS_VIOLATION &&
		    job.info->ExceptionRecord->NumberParameters >= 2)
			std::fprintf(f, "access: %s 0x%llx\n", job.info->ExceptionRecord->ExceptionInformation[0] == 0 ? "read" : job.info->ExceptionRecord->ExceptionInformation[0] == 1 ? "write" : "execute",
			             static_cast<unsigned long long>(job.info->ExceptionRecord->ExceptionInformation[1]));
		std::fprintf(f, "stack:\n");
		// (ds-pc-port32) The faulting thread's stack from its context (x64 unwind data), up to 32 frames.
		if (job.info != nullptr && job.info->ContextRecord != nullptr) {
			CONTEXT ctx = *job.info->ContextRecord;
			for (int frame = 0; frame < 32 && ctx.Rip != 0; frame++) {
				wchar_t            fn[MAX_PATH];
				unsigned long long fo = 0;
				ModuleOf(static_cast<uintptr_t>(ctx.Rip), fn, &fo);
				std::fwprintf(f, L"  #%02d %ls + 0x%llx\n", frame, fn, fo);
				DWORD64           image = 0;
				RUNTIME_FUNCTION* fe    = RtlLookupFunctionEntry(ctx.Rip, &image, nullptr);
				if (fe == nullptr) {
					// A leaf function: the return address is at Rsp.
					if (ctx.Rsp == 0 || IsBadReadPtr(reinterpret_cast<void*>(ctx.Rsp), sizeof(DWORD64))) break;
					ctx.Rip = *reinterpret_cast<DWORD64*>(ctx.Rsp);
					ctx.Rsp += 8;
				} else {
					void*   handler_data = nullptr;
					DWORD64 establisher  = 0;
					RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, ctx.Rip, fe, &ctx, &handler_data, &establisher, nullptr);
				}
			}
		}
		std::fclose(f);
	}
	// The minidump: dbghelp.dll by name (System32's), no link dependency.
	bool dumped = false;
	if (HMODULE dbghelp = LoadLibraryW(L"dbghelp.dll"); dbghelp != nullptr) {
		struct ExceptionInfo {
			DWORD               ThreadId;
			EXCEPTION_POINTERS* ExceptionPointers;
			BOOL                ClientPointers;
		};
		using WriteDump = BOOL(WINAPI*)(HANDLE, DWORD, HANDLE, int, ExceptionInfo*, void*, void*);
		if (auto* write = reinterpret_cast<WriteDump>(reinterpret_cast<void*>(GetProcAddress(dbghelp, "MiniDumpWriteDump"))); write != nullptr) {
			const std::wstring dmp = g_crash_dir + L"\\crash-" + stamp + L".dmp";
			HANDLE file = CreateFileW(dmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file != INVALID_HANDLE_VALUE) {
				ExceptionInfo ei {job.thread_id, job.info, FALSE};
				// MiniDumpWithIndirectlyReferencedMemory | WithDataSegs | WithHandleData | WithUnloadedModules | WithThreadInfo |
				// WithProcessThreadData: the threads' stacks and what they point to, never the guest's gigabytes.
				const int type = 0x40 | 0x1 | 0x4 | 0x20 | 0x1000 | 0x100;
				dumped = write(GetCurrentProcess(), GetCurrentProcessId(), file, type, job.info != nullptr ? &ei : nullptr, nullptr, nullptr) != FALSE;
				CloseHandle(file);
				if (!dumped) DeleteFileW(dmp.c_str());
			}
		}
	}
	std::printf("[port] crash: %s: exception 0x%08lx in %ls + 0x%llx (thread %lu); logs\\crash-%ls.txt%s\n", job.what, code, name, off,
	            job.thread_id, stamp.c_str(), dumped ? " and .dmp" : " (no minidump)");
	std::fflush(stdout);
}

DWORD WINAPI CrashThread(LPVOID) {
	for (;;) {
		if (WaitForSingleObject(g_crash_go, INFINITE) != WAIT_OBJECT_0) return 0;
		WriteCrashFiles(g_crash_job);
		SetEvent(g_crash_done);
	}
}

// From any thread, however little stack it has left: hands the crash to the crash thread and waits for it (once).
void ReportCrash(EXCEPTION_POINTERS* info, const char* what) {
	if (g_crash_written.exchange(true)) return;
	g_crash_job.info      = info;
	g_crash_job.thread_id = GetCurrentThreadId();
	strncpy_s(g_crash_job.what, what, _TRUNCATE);
	if (g_crash_go != nullptr && g_crash_done != nullptr && g_crash_thread_id != 0 && g_crash_thread_id != GetCurrentThreadId()) {
		SetEvent(g_crash_go);
		WaitForSingleObject(g_crash_done, 30000);
	} else {
		WriteCrashFiles(g_crash_job);
	}
}

// No exception to hand on (abort, terminate, an invalid parameter, a pure call): this thread's context now.
[[noreturn]] void ReportFatalHere(const char* what) {
	static CONTEXT          context;
	static EXCEPTION_RECORD record;
	static EXCEPTION_POINTERS pointers;
	RtlCaptureContext(&context);
	record                  = {};
	record.ExceptionCode    = 0xC0000409; // (STATUS_STACK_BUFFER_OVERRUN: what the C runtime's fast fail reports)
	record.ExceptionAddress = reinterpret_cast<void*>(context.Rip);
	pointers                = {&record, &context};
	ReportCrash(&pointers, what);
	TerminateProcess(GetCurrentProcess(), 3);
	for (;;) Sleep(INFINITE);
}

LONG WINAPI PortCrashFilter(EXCEPTION_POINTERS* info) {
	if (t_in_filter > 0) return EXCEPTION_CONTINUE_SEARCH; // (a chained filter came back to this one)
	t_in_filter++;
	ReportCrash(info, "unhandled exception");
	LONG result = EXCEPTION_CONTINUE_SEARCH;
	if (LPTOP_LEVEL_EXCEPTION_FILTER next = g_chained_filter; next != nullptr && next != &PortCrashFilter) result = next(info);
	t_in_filter--;
	return result;
}

// Last in the vectored chain: only what nothing recovers from.
LONG CALLBACK PortFatalVectored(EXCEPTION_POINTERS* info) {
	const DWORD code = info != nullptr && info->ExceptionRecord != nullptr ? info->ExceptionRecord->ExceptionCode : 0;
	if (code == 0xC00000FD /* stack overflow */) ReportCrash(info, "stack overflow");
	else if (code == 0xC0000374 /* heap corruption */) ReportCrash(info, "heap corruption");
	else if (code == 0xC0000409 /* fast fail reaching user mode */) ReportCrash(info, "fast fail / stack buffer overrun");
	else if (code == 0xC0000420 /* assertion failure */) ReportCrash(info, "assertion failure");
	return EXCEPTION_CONTINUE_SEARCH;
}

void PortInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t) {
	ReportFatalHere("a C runtime function got an invalid parameter");
}
void PortPureCall() {
	ReportFatalHere("pure virtual function call");
}
void PortAbort(int) {
	ReportFatalHere("abort()");
}
void PortTerminate() {
	ReportFatalHere("std::terminate (an exception nothing caught, or noexcept broken)");
}

// The filter re-armed every half second: a DLL that set its own (Streamline, a driver, an overlay) is chained after ours.
// The C runtime's handlers too (the emulator sets its own reporting ones at start-up: they are chained, kept as well).
DWORD WINAPI CrashRearmThread(LPVOID) {
	bool told = false;
	for (;;) {
		Sleep(500);
		LPTOP_LEVEL_EXCEPTION_FILTER previous = SetUnhandledExceptionFilter(&PortCrashFilter);
		if (previous != &PortCrashFilter && previous != nullptr) {
			g_chained_filter = previous;
			if (!told) {
				wchar_t            name[MAX_PATH];
				unsigned long long off = 0;
				ModuleOf(reinterpret_cast<uintptr_t>(previous), name, &off);
				std::printf("[port] crash reports: the unhandled-exception filter was replaced (by %ls): ours re-armed first, that one chained\n",
				            name);
				std::fflush(stdout);
				told = true;
			}
		}
		if (_get_invalid_parameter_handler() != &PortInvalidParameter) _set_invalid_parameter_handler(&PortInvalidParameter);
		if (_get_purecall_handler() != &PortPureCall) _set_purecall_handler(&PortPureCall);
	}
}

void InstallCrashReports() {
	g_crash_go   = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	g_crash_done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	// (Its own 1 MiB stack, committed now: it must run when the process is out of everything else.)
	if (HANDLE t = CreateThread(nullptr, 1 << 20, &CrashThread, nullptr, 0, &g_crash_thread_id); t != nullptr) CloseHandle(t);
	g_chained_filter = SetUnhandledExceptionFilter(&PortCrashFilter);
	AddVectoredExceptionHandler(0, &PortFatalVectored);
	_set_invalid_parameter_handler(&PortInvalidParameter);
	_set_purecall_handler(&PortPureCall);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT); // (abort: our SIGABRT handler, not a silent fast fail)
	std::signal(SIGABRT, &PortAbort);
	std::set_terminate(&PortTerminate);
	ULONG guarantee = 64 * 1024; // (the main thread: room for the filter after a stack overflow)
	SetThreadStackGuarantee(&guarantee);
	if (HANDLE t = CreateThread(nullptr, 256 * 1024, &CrashRearmThread, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr); t != nullptr) {
		SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL);
		CloseHandle(t);
	}
}

// A run the kernel ended (a fast fail: no user-mode code ran, nothing above could write) is in Windows Error Reporting's
// archive or queue: its Report.wer copied to logs\ and its exception code, module and offset in this run's log, once.
void ReportPreviousWerCrash(const fs::path& logs) {
	std::error_code ec;
	const fs::path  seen_file = logs / L"wer-seen.txt";
	const std::string seen    = [&] {
		std::ifstream in(seen_file, std::ios::binary);
		return std::string {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
	}();
	std::string now_seen = seen;
	const auto  program_data = [] {
		wchar_t v[MAX_PATH] = {};
		return GetEnvironmentVariableW(L"ProgramData", v, MAX_PATH) > 0 ? fs::path(v) : fs::path(L"C:\\ProgramData");
	}();
	const auto local = [] {
		wchar_t v[MAX_PATH] = {};
		return GetEnvironmentVariableW(L"LOCALAPPDATA", v, MAX_PATH) > 0 ? fs::path(v) : fs::path();
	}();
	std::vector<fs::path> roots = {program_data / L"Microsoft\\Windows\\WER\\ReportArchive", program_data / L"Microsoft\\Windows\\WER\\ReportQueue"};
	if (!local.empty()) {
		roots.push_back(local / L"Microsoft\\Windows\\WER\\ReportArchive");
		roots.push_back(local / L"Microsoft\\Windows\\WER\\ReportQueue");
	}
	const auto cutoff = fs::file_time_type::clock::now() - std::chrono::hours(72);
	int        found  = 0;
	for (const auto& root: roots) {
		if (!fs::exists(root, ec)) continue;
		for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
			const std::wstring dir = it->path().filename().wstring();
			if (dir.find(L"Demon's Souls") == std::wstring::npos && dir.find(L"Demon") == std::wstring::npos) continue;
			if (it->last_write_time(ec) < cutoff) continue;
			const std::string key = Utf8(dir);
			if (seen.find(key) != std::string::npos) continue;
			const fs::path report = it->path() / L"Report.wer";
			if (!fs::exists(report, ec)) continue;
			// Report.wer is UTF-16: the Sig[n].Name / Sig[n].Value pairs (application, module, offset, exception code).
			std::ifstream in(report, std::ios::binary);
			const std::string bytes {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
			std::string text;
			for (size_t i = (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF) ? 2 : 0; i + 1 < bytes.size(); i += 2)
				if (bytes[i + 1] == 0 && bytes[i] != 0) text += bytes[i];
			std::string sigs;
			std::map<std::string, std::string> names;
			size_t at = 0;
			while (at < text.size()) {
				size_t eol = text.find_first_of("\r\n", at);
				if (eol == std::string::npos) eol = text.size();
				const std::string line = text.substr(at, eol - at);
				at                     = eol + 1;
				if (line.rfind("Sig[", 0) != 0) continue;
				const size_t close = line.find(']'), eq = line.find('=');
				if (close == std::string::npos || eq == std::string::npos) continue;
				const std::string idx = line.substr(4, close - 4), field = line.substr(close + 2, eq - close - 2), value = line.substr(eq + 1);
				if (field == "Name") names[idx] = value;
				else if (field == "Value") sigs += (sigs.empty() ? "" : ", ") + (names.count(idx) != 0 ? names[idx] : idx) + " " + value;
			}
			fs::copy_file(report, logs / (L"wer-" + dir + L".txt"), fs::copy_options::overwrite_existing, ec);
			std::printf("[port] previous crash (Windows Error Reporting %s): %s\n", key.c_str(), sigs.empty() ? "(no signature)" : sigs.c_str());
			now_seen += key + "\n";
			found++;
		}
	}
	if (found > 0) {
		std::ofstream(seen_file, std::ios::binary | std::ios::trunc) << now_seen;
		std::fflush(stdout);
	}
}

// (jugar-motivo) What an exit code means here (DbgExit: 321; the crash reports' TerminateProcess: 3).
std::string ExitCodeMeaning(DWORD code) {
	switch (code) {
		case 0: return "salida normal (0)";
		case 1: return Tr("el emulador no arrancó (código 1): la carpeta del juego no es válida; mira esta ruta en el lanzador (Carpeta del juego)");
		case 3: return "fallo capturado (código 3: mira logs\\crash-*.txt)";
		case 321: return "error fatal del emulador (código 321, EXIT: el log dice cuál)";
		case 0xC0000005: return "violación de acceso (0xC0000005)";
		case 0xC000001D: return "instrucción no soportada por la CPU (0xC000001D)";
		case 0xC00000FD: return "desbordamiento de pila (0xC00000FD)";
		case 0xC0000374: return "corrupción del heap (0xC0000374)";
		case 0xC0000409: return "fast fail / abort (0xC0000409)";
		case 0xC0000017:
		case 0xC000012D: return "sin memoria (0x" + [&] { char b[16]; std::snprintf(b, sizeof(b), "%08lX", code); return std::string(b); }() + ")";
		default: break;
	}
	char b[64];
	std::snprintf(b, sizeof(b), "código %lu (0x%08lX)", code, code);
	return b;
}

// (jugar-motivo) The previous game's logs\last-game.txt: when it ended without its first frame (or with a crash / fatal
// error in its log, or a non-zero exit code), the reason in a few lines: in this run's log ("[port] previous game:")
// and returned for the launcher's panel. Read once: the file is marked reported.
std::string PreviousGameReport(const fs::path& logs, DWORD prev_pid) {
	const fs::path file = logs / L"last-game.txt";
	std::map<std::string, std::string> kv;
	{
		std::ifstream in(file, std::ios::binary);
		if (!in) return {};
		std::string line;
		while (std::getline(in, line)) {
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (const auto eq = line.find('='); eq != std::string::npos) kv[line.substr(0, eq)] = line.substr(eq + 1);
		}
	}
	if (kv["state"] == "reported") return {};
	// Read once.
	{
		std::ofstream out(file, std::ios::binary | std::ios::trunc);
		for (const auto& [k, v]: kv) out << k << "=" << (k == "state" ? std::string("reported") : v) << "\n";
	}
	const bool frame = kv["frame"] == "1";
	std::string state = kv["state"]; // start / playing: no end was written (a crash, a kill, a fatal error)
	// The exit code: the reopened launcher has the game's pid (it has ended or is ending: the mutex wait above).
	bool  have_code = false;
	DWORD code      = 0;
	if (prev_pid != 0 && std::to_string(prev_pid) == kv["pid"]) {
		if (HANDLE p = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, prev_pid); p != nullptr) {
			if (WaitForSingleObject(p, 15000) == WAIT_OBJECT_0 && GetExitCodeProcess(p, &code) != 0) have_code = true;
			CloseHandle(p);
		}
	}
	// The game's log: its fatal / crash lines and its last line.
	std::string fatal, crash, last;
	if (const std::string& log = kv["log"]; !log.empty()) {
		std::ifstream in(fs::path(Wide(log)), std::ios::binary);
		if (in) {
			in.seekg(0, std::ios::end);
			const std::streamoff size = in.tellg();
			const std::streamoff from = size > (512 << 10) ? size - (512 << 10) : 0;
			in.seekg(from);
			std::string text {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
			size_t      at        = 0;
			bool        want_next = false;
			while (at < text.size()) {
				size_t eol = text.find('\n', at);
				if (eol == std::string::npos) eol = text.size();
				std::string line = text.substr(at, eol - at);
				at               = eol + 1;
				while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
				if (line.empty()) continue;
				if (line.size() > 300) line = line.substr(0, 300) + "...";
				if (want_next && line.rfind("---", 0) != 0) {
					fatal     = line;
					want_next = false;
				}
				if (line.find("--- Fatal Error ---") != std::string::npos || line.find("--- Error ---") != std::string::npos) want_next = true;
				if (line.find("[port] crash:") != std::string::npos || line.find("[port] previous crash") != std::string::npos) crash = line;
				if (line.find("vkCreateDevice failed") != std::string::npos && fatal.empty()) fatal = line;
				last = line;
			}
		}
	}
	const bool bad_code = have_code && code != 0;
	if (frame && crash.empty() && fatal.empty() && !bad_code && state == "ended") {
		std::printf("[port] previous game: played and closed normally (%s)\n", kv["how"].c_str());
		std::fflush(stdout);
		return {};
	}
	const std::string how = !kv["how"].empty() ? kv["how"] : (state == "ended" ? std::string("?") : std::string("el proceso terminó sin cerrarse (fallo, error fatal o cerrado desde fuera)"));
	std::printf("[port] previous game: %s; first frame %s; how: %s; exit %s; log %s\n",
	            frame ? "ended" : "ENDED BEFORE THE GAME (no first frame)", frame ? "yes" : "NO", how.c_str(),
	            have_code ? ExitCodeMeaning(code).c_str() : "unknown (not reopened by it)", kv["log"].c_str());
	if (!fatal.empty()) std::printf("[port] previous game: fatal: %s\n", fatal.c_str());
	if (!crash.empty()) std::printf("[port] previous game: crash: %s\n", crash.c_str());
	std::printf("[port] previous game: last line: %s\n", last.empty() ? "(log empty or missing)" : last.c_str());
	std::fflush(stdout);
	std::string text = frame ? "La partida anterior terminó con un error." : "La partida anterior se cerró antes de llegar al juego.";
	text += "\nCómo: " + how;
	if (have_code) text += "\nCódigo de salida: " + ExitCodeMeaning(code);
	if (have_code && code == 1) { // (ruta-juego) which path it was
		text += "\n" + Tr("Ruta del juego:") + " " + (kv["game"].empty() ? std::string("?") : kv["game"]);
		std::printf("[ruta-juego] previous game: exit code 1 with --game %s\n", kv["game"].empty() ? "?" : kv["game"].c_str());
	}
	if (!fatal.empty()) text += "\nError: " + fatal;
	if (!crash.empty()) text += "\nFallo: " + crash;
	text += "\nÚltima línea: " + (last.empty() ? std::string("(log vacío o no encontrado)") : last);
	std::string name = kv["log"];
	if (const auto slash = name.find_last_of("\\/"); slash != std::string::npos) name = name.substr(slash + 1);
	text += "\nLog: logs\\" + name + "  (mándanos ese archivo y el de esta ventana)";
	return text;
}

} // namespace

namespace Port {

void CloseSplash() {
	if (HWND w = g_splash.window.load(); w != nullptr) PostMessageW(w, WM_CLOSE, 0, 0);
}

void ReturnToLauncher() {
	NoteGameEnd("F1 > Cerrar el juego"); // (jugar-motivo)
	ReopenLauncher();
}

void NoteFirstFrame() {
	if (g_game_frame.exchange(true) || !g_game_started.load()) return;
	WriteLastGame("playing"); // (jugar-motivo) the game reached its first frame
}

void RequestRestart(bool to_launcher) {
	if (to_launcher) g_restart_launcher = true;
	g_restart = true;
	RequestQuit();
}

} // namespace Port

int main(int argc, char* argv[]) {
	// (10-27) The update's helper mode (run elevated when the folder cannot be written): only that, then out.
	if (const int helper = Port::Update::HelperMain(0, nullptr); helper >= 0) return helper;
	// (online5) "Demon's Souls.exe" --servidor: the online server only (TCP 31413 + 31415, UDP 3758; icon by the clock).
	if (Port::Online::IsServerCommand(argc, argv)) return Port::Online::ServerMain(argc, argv);
	// (telemetria1) "Demon's Souls.exe" --telemetria: the hidden sender of the performance summaries (no window, no log).
	if (Port::Telemetria::IsCommand(argc, argv)) return Port::Telemetria::Main(argc, argv);
	// (sim-cpus) KYTY_SIM_CPUS=<n>: this process and every child on the first n CPUs, before anything counts them.
	if (const int sim = SimCpus::N(); sim != 0) {
		DWORD_PTR own = 0, all = 0;
		if (GetProcessAffinityMask(GetCurrentProcess(), &own, &all) != 0) {
			const uint64_t m = SimCpus::Mask(static_cast<uint64_t>(all), sim);
			if (m != 0) (void)SetProcessAffinityMask(GetCurrentProcess(), static_cast<DWORD_PTR>(m));
		}
	}
	// (x3d-todas) Asymmetric L3 (7950X3D / 9950X3D) only: the process on EVERY CPU from the start. Logs 12-12 20:31
	// (0499f1a9c) were born on the V-Cache CCD only (cpu5 "16 hilos" before any line of ours, no "CPU sets:", [nucleo]
	// "afinidad del proceso 0xffff"; inherited from the launcher process / set from outside), so the shader work lost the
	// other CCD; with KYTY_GAME_CPUS (8e0949f, 20:37 and 20:50) the process had all 32 and ran better. The game's threads
	// still go to the largest L3 by KYTY_GAME_CPUS (below); todos_los_ccd=1: no pinning at all. Other CPUs: nothing.
	else if (LargestL3Mask() != 0) {
		DWORD_PTR own = 0, all = 0;
		if (GetProcessAffinityMask(GetCurrentProcess(), &own, &all) != 0 && own != all) {
			const BOOL ok = SetProcessAffinityMask(GetCurrentProcess(), all);
			g_x3d_widened = ok ? static_cast<uint64_t>(own) : 0;
		}
	}
	g_exe               = ExePath();
	const fs::path root = g_exe.parent_path();
	SetCurrentDirectoryW(root.c_str());
	std::error_code ec;
	// (10-27) What an update left: the exe and the DLLs that were running then, renamed to .old.
	const int olds = Port::Update::RemoveOldFiles(root);
	fs::create_directories(root / L"logs", ec);
	g_crash_dir = (root / L"logs").wstring();
	InstallCrashReports(); // (ds-pc-port38) filter + re-arm, last vectored handler, C runtime handlers, minidump
	// (ds-pc-port29) --fg-relaunch: the game in a fresh process after the launcher (DLSS frame generation, see below).
	bool fg_relaunch = false;
	for (int i = 1; i < argc; i++)
		if (std::string(argv[i]) == "--fg-relaunch") fg_relaunch = true;
	// (jugar-motivo) --prev-pid <n>: started by ReopenLauncher of the game process n (its exit code is read below).
	DWORD prev_pid = 0;
	for (int i = 1; i + 1 < argc; i++)
		if (std::string(argv[i]) == "--prev-pid") prev_pid = static_cast<DWORD>(std::strtoul(argv[i + 1], nullptr, 10));
	g_last_game_file = root / L"logs" / L"last-game.txt";
	const bool restarted = (argc > 1 && std::string(argv[1]) == "--restarted") || fg_relaunch;
	// (10-28b) The launcher: --sin-lanzador (or --no-launcher) skips it this time, --lanzador shows it this time.
	bool skip_launcher = false, force_launcher = false;
	for (int i = 1; i < argc; i++) {
		const std::string a = argv[i];
		if (a == "--sin-lanzador" || a == "--no-launcher") skip_launcher = true;
		if (a == "--lanzador" || a == "--launcher") force_launcher = true;
	}
	// (10-27c) --add-to-steam: the Steam shortcut (ds-steam.cpp), its result in a message, then out.
	for (int i = 1; i < argc; i++) {
		if (std::string(argv[i]) != "--add-to-steam") continue;
		std::string report;
		const bool  ok = Port::Steam::AddToSteam(g_exe, &report);
		Message(report, ok ? MB_ICONINFORMATION : MB_ICONWARNING);
		return ok ? 0 : 1;
	}

	// One game at a time (a restart waits for the one before to end).
	// (invocar2) KYTY_INVOCAR=1: one game per FOLDER (the mutex name carries a hash of the folder), so two installs on the
	// same PC (each with its settings.ini and its account) can run at once to test the F3 summon. Off: as before.
	const std::wstring single_name = [&root] {
		const char* v = std::getenv("KYTY_INVOCAR");
		if (v == nullptr || v[0] != '1') return std::wstring(L"Local\\DemonsSoulsPC");
		uint64_t h = 1469598103934665603ull;
		for (wchar_t c: root.wstring()) h = (h ^ static_cast<uint64_t>(std::towlower(c))) * 1099511628211ull;
		wchar_t buf[64];
		std::swprintf(buf, 64, L"Local\\DemonsSoulsPC-%016llx", static_cast<unsigned long long>(h));
		std::printf("[invocar] varias instancias permitidas: una por carpeta\n");
		return std::wstring(buf);
	}();
	HANDLE single = CreateMutexW(nullptr, TRUE, single_name.c_str());
	// (A game just closed may still be ending: saving its caches, its precompile stopping. Waited for, up to 30 s, instead
	// of quitting at once.)
	if (GetLastError() == ERROR_ALREADY_EXISTS && WaitForSingleObject(single, restarted ? 60000 : 30000) == WAIT_TIMEOUT) {
		Message("Demon's Souls ya se esta ejecutando.", MB_ICONINFORMATION);
		return 0;
	}

	// The run's log (run-windows.ps1's logs\<time>.out.log / .err.log; F9's debug snapshot names it).
	SYSTEMTIME t;
	GetLocalTime(&t);
	char stamp[40];
	std::snprintf(stamp, sizeof(stamp), "%04u%02u%02u-%02u%02u%02u-%03u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
	              t.wMilliseconds);
	const std::string log_out = Utf8((root / L"logs" / Wide(std::string(stamp) + ".out.log")).wstring());
	const std::string log_err = Utf8((root / L"logs" / Wide(std::string(stamp) + ".err.log")).wstring());
	if (_wfreopen(Wide(log_out).c_str(), L"w", stdout) != nullptr)
		SetStdHandle(STD_OUTPUT_HANDLE, reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stdout))));
	if (_wfreopen(Wide(log_err).c_str(), L"w", stderr) != nullptr)
		SetStdHandle(STD_ERROR_HANDLE, reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stderr))));
	SetEnv("KYTY_RUN_LOG", log_out);
	g_game_log = log_out; // (jugar-motivo)
	// (ds-pc-port29) Unbuffered: a crash no longer loses the last lines.
	// (agente2) stdout fully buffered (64 KiB) instead: with _IONBF and a file or pipe (not a console) the C runtime
	// writes every character with its own _write/WriteFile (its temporary buffering is for consoles only): the GPU
	// thread's 6 KB "[raiz]" + "Write watch" report every 5 s cost a 30-52 ms frame (12 a minute, 66-324 ms/min of
	// hitches, logs 11-22 05:08-05:34), and each ~1 KB SLOW Frame line ~0.5-1 ms of the render thread. The lines
	// still reach the file at once: LiveControl::Flip flushes stdout at every flip, the report lines flush
	// themselves, and the fatal paths (DbgExit, ReportFatal, DrainStdout) flush before the process ends.
	setvbuf(stdout, nullptr, _IOFBF, 64u << 10u);
	setvbuf(stderr, nullptr, _IONBF, 0);
	if (fg_relaunch) g_back_to_launcher = true; // (11-09) started by the launcher's JUGAR: its end opens it again
	if (fg_relaunch) std::printf("[port] DLSS / Streamline: the game in its own process (no launcher window or D3D before Streamline)\n");
	ReportPreviousWerCrash(root / L"logs"); // (ds-pc-port38) a fast fail of an earlier run, from Windows Error Reporting

	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	const std::string ini   = SettingsIniPath(root); // (ini-ruta) the port's folder, or %APPDATA% when it cannot be written
	const std::string image = Utf8((root / L"fondo-souls.jpg").wstring());
	Port::Settings settings;
	if (!Port::LoadSettings(ini, &settings)) {
		// A first run: the launcher's game-path.txt and ram16.txt when this folder has them.
		const std::string old = ReadText(root / L"game-path.txt");
		if (!old.empty()) {
			std::string path = old;
			if (path.size() >= 3 && static_cast<unsigned char>(path[0]) == 0xEF) path = path.substr(3);
			while (!path.empty() && (path.back() == '\r' || path.back() == '\n' || path.back() == ' ')) path.pop_back();
			settings.game = path;
		}
		settings.profile16 = fs::exists(root / L"ram16.txt", ec);
	}
	// (online-def) Which online server answers, found in the background from now on (the launch and the account box at
	// JUGAR take the answer without waiting).
	if (settings.multiplayer && !Port::CheatsBlockOnline()) Port::Online::PrefetchServer();
	// (10-27b) The menus' language: settings.ini's idioma_menu, else (a first start) the Windows UI language; the
	// game's follows it until chosen.
	// (ds-pc-port9) An empty idioma_interfaz: Windows' UI language (GetUserDefaultUILanguage) at every start, not stored.
	const std::string ui_language = settings.menu_language.empty() ? Port::I18n::DetectWindowsLanguage() : settings.menu_language;
	if (!settings.game_language_set) settings.language = Port::I18n::GameLanguageFor(ui_language);
	Port::I18n::SetLanguage(ui_language);
	std::printf("[port] language: %s (%s)\n", ui_language.c_str(), settings.menu_language.empty() ? "Windows" : "chosen");
	// (telemetria1) Sessions left pending (sent at their end with no server, a crash, a kill): the hidden sender, in its
	// own process (never this one's time). Off (the box or KYTY_TELEMETRIA=0): they are deleted, nothing is sent.
	Port::Telemetria::StartupCheck(g_exe, Port::Telemetria::Enabled(settings.telemetry), prev_pid);
	if (!restarted && !RamWarning()) return 0;
	ShowSplash(image);
	// (10-27b) With the start menu the game folder is chosen there (its "Carpeta del juego" row, or at JUGAR).
	// (10-27c) No start menu: the exe starts the game (the folder asked once, settings.ini keeps it; options in F1).
	// (10-28b) The launcher comes first (settings.ini menu_inicio=1, the default), and always at a first start (it holds
	// the Configurador, configurado=0); not after F1's "Reiniciar ahora", nor with --sin-lanzador.
	// (ds-pc-port8) The launcher always comes first now (the game has no options menu any more: F1 saves and quits);
	// --sin-lanzador skips it once.
	// (ds-pc-port38) --lanzador (the restart after an update or a restore) shows it even with --restarted: the new version
	// opens at the launcher, never the game by itself. --fg-relaunch (DLSS-G's fresh process after JUGAR) never.
	// (11-09) settings.ini menu_inicio=0 ("No mostrar al iniciar", F1 > Sistema) is honoured again: the game starts
	// directly. A first start (configurado=0) still shows the launcher; --lanzador shows it once.
	const bool start_menu = !fg_relaunch && (force_launcher || (!skip_launcher && !restarted && (settings.start_menu || !settings.configured)));
	if (force_launcher && restarted && !fg_relaunch) std::printf("[port] restarted after an update / restore: the launcher first\n");
	while (!start_menu && (settings.game.empty() || !CheckGamePath(&settings.game))) { // (ruta-juego) said in the launcher's language, then asked
		SplashStatus("Elige la carpeta del juego...");
		const std::string picked = PickFolder();
		if (picked.empty()) {
			Port::CloseSplash();
			return 0;
		}
		settings.game = picked;
	}
	if (!settings.game.empty() && !IsGame(settings.game)) { // (primer-arranque) a hand-edited settings.ini: quotes, spaces, "/"
		const std::string clean = NormalizarRutaJuego(settings.game);
		if (clean != settings.game && IsGame(clean)) {
			std::printf("[ruta-juego] settings.ini: \"%s\" -> \"%s\"\n", settings.game.c_str(), clean.c_str());
			settings.game = clean;
		}
	}
	if (!settings.game.empty() && !IsGame(settings.game)) {
		// (carpeta-valida) A folder saved one level off (the parent, sce_sys, the zip's folder): the real one.
		// (ruta-juego) Offered ("¿Usarla?"), no longer changed without asking; anything else is said at JUGAR.
		const std::string found = FindGameRoot(settings.game);
		if (!found.empty() && found != settings.game && IsGame(found)) CheckGamePath(&settings.game);
	}
	if (!Port::SaveSettings(ini, settings)) { // (ini-ruta) said, never silent: the folder would be asked again every time
		std::printf("[port] settings.ini: could not write %s\n", ini.c_str());
		Message("No se pudo guardar settings.ini en:\n" + ini +
		        "\n\nLa carpeta del juego y los ajustes no se recordaran. Mueve el port a una carpeta normal (p. ej. C:\\Juegos), "
		        "fuera de Archivos de programa y OneDrive, o permite el exe en Windows Defender > Acceso controlado a carpetas.");
	}

	GameParam param = ReadParam(settings.game);
	std::printf("[port] Demon's Souls PC %s: %s %s %s; settings %s\n", Port::Update::CurrentVersion(), param.name.c_str(),
	            param.title_id.c_str(), param.version.c_str(), ini.c_str());
	if (olds > 0) std::printf("[port] update: %d .old file(s) of the previous version deleted\n", olds);
	const Port::PcInfo pc = DetectPc();
	std::printf("[port] PC: %s (%llu MB), %s, %d GB RAM%s\n", pc.gpu.c_str(), static_cast<unsigned long long>(pc.vram >> 20), pc.cpu.c_str(),
	            pc.ram_gb, Port::LowRam(settings, pc) ? " (16 GB profile)" : "");
	std::string version = param.title_id + " " + param.version;
	if (!param.title_id.empty() && version != "PPSA01341 01.007.000" && version != "PPSA01341 01.005.000")
		std::printf("[port] untested game version %s (tested: PPSA01341 01.007.000 and 01.005.000)\n", version.c_str());
	LogGameVersion(settings.game, "arranque"); // (version-juego)

	const auto make_runtime = [&](const Port::LaunchPlan& plan) {
	Port::Runtime runtime;
	runtime.exe_dir    = Utf8(root.wstring()) + "\\";
	runtime.ini_path   = ini;
	runtime.image_path = image;
	runtime.game_info  = (param.name.empty() ? std::string("Demon's Souls") : param.name) +
	                    (param.title_id.empty() ? std::string() : "  " + version);
	runtime.launched   = settings;
	// (rando-online) the randomizer plays online too, in its own sala (ds-settings BuildLaunch); cheats stay off (CheatsBlocked)
	if (Port::CheatsBlockOnline()) runtime.launched.multiplayer = false; // (trucos-online) launched offline: cheats were used
	runtime.notes      = plan.notes;
	runtime.pc         = pc;
	runtime.exe_path   = g_exe;
	{
		// The game's folder, when it is inside the port's (the update never touches it).
		const fs::path game = fs::path(Wide(settings.game));
		const fs::path rel  = game.lexically_relative(root);
		if (!rel.empty() && rel.native()[0] != L'.') runtime.game_rel = rel;
	}
	return runtime;
	};
	// CPU affinity (run-windows.ps1): every CPU, or the one L3 cache's of a CPU with several (the 3D V-Cache CCD).
	DWORD_PTR process_mask = 0, system_mask = 0;
	GetProcessAffinityMask(GetCurrentProcess(), &process_mask, &system_mask);
	if (const int sim = SimCpus::N(); sim != 0) { // (sim-cpus: the simulated CPU is all the game sees)
		const uint64_t m = SimCpus::Mask(static_cast<uint64_t>(system_mask), sim);
		if (m != 0) {
			process_mask = system_mask = static_cast<DWORD_PTR>(m);
			(void)SetProcessAffinityMask(GetCurrentProcess(), system_mask); // (children inherit it)
		}
	}
	const auto cpu_mask = [&]() {
		uint64_t m = system_mask;
		if (!settings.all_ccds)
			if (const uint64_t ccd = LargestL3Mask() & system_mask; ccd != 0) m = ccd;
		return m;
	};
	uint64_t mask = cpu_mask();
	const auto count_cpus = [](uint64_t m) {
		int n = 0;
		for (int bit = 0; bit < 64; bit++) n += (m >> bit) & 1;
		return n;
	};
	int cpus = count_cpus(mask);
	// (10-27b) Shaders first (the seed file, the release's hints, the prefetch inputs: splash "Preparando shaders 1/3..3/3"),
	// then the start menu, which runs the static precompile (precompile-windows.ps1) when this GPU's cache is not current.
	// (Start-up time by phase in the log: "[port] tiempo de arranque: ...".)
	const auto phase_start = std::chrono::steady_clock::now();
	auto       phase_at    = phase_start;
	const auto phase_done  = [&](const char* what) {
		const auto now = std::chrono::steady_clock::now();
		std::printf("[port] tiempo de arranque: %s %.1f s (total %.1f s)\n", what,
		            std::chrono::duration<double>(now - phase_at).count(), std::chrono::duration<double>(now - phase_start).count());
		std::fflush(stdout);
		phase_at = now;
	};
	std::string tool_notice; // (precomp-version) why the shaders cannot be prepared, for the launcher's notice
	// (ds-pc-port47) Shader preparation on every CPU of the PC, without the game's V-Cache affinity.
	const int all_cpus = std::max(1, static_cast<int>(SimCpus::Logical(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)))); // (sim-cpus2)
	if (IsGame(settings.game)) PrepareShaders(root, settings.game, param, 0, all_cpus);
	phase_done("preparar shaders (1/3-3/3)");
	{
		Port::Precompile::Setup ps;
		ps.root     = root;
		ps.game     = settings.game;
		ps.id       = param.title_id.empty() ? std::string() : param.title_id + "_" + param.version;
		ps.seeds    = root / Wide(ps.id.empty() ? std::string("seeds.seeds") : "seeds-" + ps.id + ".seeds");
		ps.affinity = 0; // (ds-pc-port47: the precompile on every CPU)
		ps.cpus     = cpus;
		ps.cache_key     = Port::DriverCacheKey(settings);
		ps.shadow_filter = Port::ShadowFilterLevel(settings);
		{
			const uint64_t pa = ps.affinity;
			const int      pc = cpus;
			ps.refresh        = [root, ini, pa, pc](Port::Precompile::Setup& setup) {
				Port::Settings now;
				if (!Port::LoadSettings(ini, &now)) return; // (carpeta-valida) no file: setup.game stays (SetGame / start-up)
				if (now.game.empty() || !IsGame(now.game)) now.game = setup.game;
				if (now.game.empty() || !IsGame(now.game)) return;
				setup.cache_key     = Port::DriverCacheKey(now);
				setup.shadow_filter = Port::ShadowFilterLevel(now);
				const GameParam p   = ReadParam(now.game);
				const std::string id = p.title_id.empty() ? std::string() : p.title_id + "_" + p.version;
				// The seed file, hints and prefetch inputs of that folder's version: only for another folder or version (the
				// start-up one was prepared at the splash; doing it again here doubled the start-up's shader steps).
				if (now.game != setup.game || id != setup.id) PrepareShaders(root, now.game, p, pa, pc);
				if (now.game != setup.game || id != setup.id)
					std::printf("[port] precompile: game folder %s (%s), was %s (%s)\n", now.game.c_str(), id.c_str(), setup.game.c_str(),
					            setup.id.c_str());
				setup.game  = now.game;
				setup.id    = id;
				setup.seeds = root / Wide(id.empty() ? std::string("seeds.seeds") : "seeds-" + id + ".seeds");
				std::fflush(stdout);
			};
		}
		Port::Precompile::Configure(ps);
		std::error_code pe;
		if (const std::string problem = Port::Precompile::ToolProblem(root); !problem.empty()) {
			// (precomp-version) Said in the launcher (its notice and its shader panel), no precompile started: the game plays.
			std::printf("[port] precompile: not started (kyty_shader_precompile.exe missing, of another build or not starting)\n");
			std::fflush(stdout);
			tool_notice = problem;
		} else if (!ps.id.empty() && fs::exists(ps.seeds, pe)) {
			SplashStatus("Comprobando la cache de shaders...");
			const bool current = Port::Precompile::CacheCurrent();
			phase_done("comprobar la cache");
			std::printf("[port] driver pipeline cache: %s\n", current ? "every static recipe in it" : "to be made (start-up precompile)");
			std::fflush(stdout);
			if (!current && start_menu) {
				// (10-28b) The launcher shows first: the precompile runs beside it, with its bar (JUGAR stops it, what
				// is done is kept). (ds-pc-port13: all CPU threads or relaxed, asked the first time)
				Port::Precompile::Choose(ini, &settings);
				Port::Precompile::Start();
			} else if (!current && !fg_relaunch) {
				// (10-27c) Every pipeline of the game into this GPU's driver cache, before the game, with its bar; Esc plays
				// now (what is done is kept, the rest the next start or beside the game).
				g_splash.skip = false;
				Port::Precompile::Choose(ini, &settings); // (ds-pc-port13)
				if (HWND w = g_splash.window.load(); w != nullptr) SetForegroundWindow(w);
				Port::Precompile::Start();
				for (;;) {
					const auto v = Port::Precompile::State();
					if (!v.running) {
						if (v.failed) std::printf("[port] precompile: %s\n", v.text.c_str());
						break;
					}
					if (v.total > 0) SplashProgress(static_cast<float>(v.done) / static_cast<float>(v.total));
					SplashStatus(v.text);
					SplashHint("Esc: jugar ya (lo hecho se guarda, pero el juego tendrá tirones hasta que termine la precompilación)\n"
					           "Si cierras el juego, la precompilación seguirá donde la dejaste.");
					if (g_splash.skip) {
						SplashStatus("Guardando lo hecho...");
						Port::Precompile::Stop();
						break;
					}
					Sleep(200);
				}
				SplashProgress(-1.0f);
				SplashHint("");
				std::printf("[port] precompile: %s\n", Port::Precompile::State().text.c_str());
				phase_done("precompilacion antes del juego");
			}
		}
	}
	{
		// (jugar-motivo) Why the previous JUGAR came back with no game: this log and the launcher's panel.
		const std::string why = PreviousGameReport(root / L"logs", prev_pid);
		// (precomp-version, ini-ruta) The precompile program's problem and a read-only settings.ini's note with it.
		std::string notice = why;
		const std::string ini_notice =
		    g_ini_locked_target.empty() ? std::string()
		                                : std::string(Port::I18n::T("settings.ini es de solo lectura: el juego usa lo que pone ese archivo. Los "
		                                                            "cambios del lanzador en esas opciones no se guardan; el resto se guarda en:")) +
		                                      "\n" + g_ini_locked_target;
		for (const std::string* more: {static_cast<const std::string*>(&tool_notice), &ini_notice})
			if (!more->empty()) notice += (notice.empty() ? "" : "\n\n") + *more;
		if (start_menu && !notice.empty()) Port::SetLauncherNotice(notice);
	}
	if (start_menu) {
		const std::string game_before = settings.game;
		Port::Runtime     menu_rt     = make_runtime(Port::BuildLaunch(settings, param.title_id, pc));
		menu_rt.is_game               = [](const std::string& p) { return IsGame(p); };
		// (ds-pc-port8) The launcher's background: fondo-launcher.jpg (the key art with the logo), else the splash's.
		if (fs::exists(root / L"fondo-launcher.jpg", ec)) menu_rt.image_path = Utf8((root / L"fondo-launcher.jpg").wstring());
		// (17/12, el usuario: "que encienda siempre") El servidor online se enciende siempre al abrir el lanzador (si no
		// esta ya en marcha) y queda puesto para arrancar con Windows.
		std::thread([] {
			if (!Port::Online::Autostart()) Port::Online::SetAutostart(true, Port::Online::kDefaultPort);
			Port::Online::EnsureHost(Port::Online::kDefaultPort);
		}).detach();
		menu_rt.pick_folder           = [] { return PickFolder(); };
		menu_rt.game_version          = [](const std::string& g, std::string* title, std::string* version) { // (version-juego)
			const GameVersion v = ReadGameVersion(g);
			if (title != nullptr) *title = v.title;
			if (version != nullptr) *version = v.version;
			return !v.version.empty();
		};
		std::printf("[port] launcher: shown\n");
		const bool play = Port::RunStartMenu(menu_rt, &settings);
		// (ds-pc-port38) How the launcher ended, in the log: a log that stops at the cache line was the launcher closed.
		std::printf("[port] launcher: %s\n", play ? "JUGAR" : "closed (Salir, Esc, the window's X, an update or a restart)");
		Port::Precompile::Stop(/*save=*/play); // (closing: out at once, the shards merged at the next start)
		// (ruta-juego) The path checked before the emulator (else its exit code 1): the found folder offered and saved.
		const bool path_ok = play && CheckGamePath(&settings.game);
		if (play && path_ok && !Port::SaveSettings(ini, settings)) std::printf("[port] settings.ini: could not write %s\n", ini.c_str());
		if (!play || !path_ok) {
			// (An update or a "Reiniciar ahora" from the launcher: it closed asking for a restart.)
			if (single != nullptr) ReleaseMutex(single);
			RestartIfAsked();
			return 0;
		}
		settings.configured = true; // (10-28b) the Configurador is the launcher's Sistema tab
		g_back_to_launcher = true; // (11-09) the game's end opens the launcher again
		Port::SaveSettings(ini, settings);
		// (ds-pc-port29) DLSS frame generation (Streamline's sl.interposer, the nvapi redirect, Reflex) must be the first
		// graphics in its process, as in the emulator started from PowerShell: the launcher's SDL renderer has loaded
		// D3D and NVIDIA's driver here (the process closed with no error). The game in a fresh process, no launcher.
		{
			const Port::LaunchPlan fg_plan = Port::BuildLaunch(settings, param.title_id, pc);
			bool                   dlssg   = false;
			// (ds-pc-port38) Not only DLSS frame generation: Streamline (sl.interposer, its nvapi redirect and Reflex) also
			// loads for the DLSS upscaler (KYTY_UPSCALER=dlss, frame-gen.cpp Initialize), and NVIDIA's NGX for DLSS 5 (NR):
			// after the launcher's D3D renderer in the same process that is the same silent end port29 found (no crash
			// filter runs, the log just stops), here at the first 3D frame (the DLSS / NR evaluate) with any frame
			// generation, AMD's included (the 11-01 log: DLSS Rendimiento + AMD MFG dinamico, gone at the title screen).
			const char* why = nullptr;
			for (const auto& [key, value]: fg_plan.env) {
				if (key == "KYTY_FRAMEGEN" && !value.empty() && value != "0") { dlssg = true; why = "DLSS frame generation"; }
				if (why == nullptr && key == "KYTY_UPSCALER" && value == "dlss") { dlssg = true; why = "DLSS (Streamline)"; }
				if (why == nullptr && key == "KYTY_UPSCALER_DLSS_LIVE" && value == "1") { dlssg = true; why = "DLSS (Streamline, reescalador en vivo)"; }
				if (why == nullptr && key == "KYTY_FOVEATED" && value == "1") { dlssg = true; why = "DLSS 5 (NGX)"; }
			}
			if (dlssg) {
				std::printf("[port] %s: starting the game in a fresh process\n", why);
				std::fflush(stdout);
				ReleaseMutex(single);
				CloseHandle(single);
				std::wstring        command = L"\"" + g_exe.wstring() + L"\" --fg-relaunch --sin-lanzador";
				STARTUPINFOW        si {};
				PROCESS_INFORMATION pi {};
				si.cb = sizeof(si);
				if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, root.c_str(), &si, &pi)) {
					CloseHandle(pi.hThread);
					CloseHandle(pi.hProcess);
					Port::CloseSplash();
					return 0;
				}
				std::printf("[port] DLSS frame generation: CreateProcess failed (%lu): in this process\n", GetLastError());
				single = CreateMutexW(nullptr, TRUE, single_name.c_str()); // (invocar2: per folder with KYTY_INVOCAR=1)
			}
		}
		ShowSplash(image);
		SplashStatus("Iniciando...");
		mask = cpu_mask();
		cpus = count_cpus(mask);
		if (settings.game != game_before) {
			// (Another game folder: its version's seeds, hints and prefetch inputs.)
			param   = ReadParam(settings.game);
			version = param.title_id + " " + param.version;
			std::printf("[port] game folder: %s (%s)\n", settings.game.c_str(), version.c_str());
			PrepareShaders(root, settings.game, param, 0, all_cpus);
		}
	}
	LogGameVersion(settings.game, "juego"); // (version-juego) the folder the game starts with

	// (10-28) The Configurador at the first start (configurado=0 in settings.ini); later from F1 > Sistema.
	// (10-28b) Folded into the launcher's Sistema tab: shown only if the launcher could not be (no window).
	if (!settings.configured && !start_menu && !skip_launcher) {
		Port::Runtime cfg_rt = make_runtime(Port::BuildLaunch(settings, param.title_id, pc));
		Port::CloseSplash();
		Port::RunConfigurator(cfg_rt, &settings);
		settings.configured = true;
		Port::SaveSettings(ini, settings);
		ShowSplash(image);
		SplashStatus("Iniciando...");
	}

	Port::LaunchPlan plan = Port::BuildLaunch(settings, param.title_id, pc);
	// (10-28) "Calibrar cámara" runs once.
	if (settings.kbm_calibrate) {
		Port::Settings next = settings;
		next.kbm_calibrate  = false;
		Port::SaveSettings(ini, next);
	}
	for (const auto& note: plan.notes) std::printf("[port] %s\n", note.c_str());
	Cpu5::Log(); // (cpu5-hibrido) topologia P/E y decision "pocos hilos"
	CpuAuto::Log(settings); // (cpu-auto) categoria y lo aplicado

	for (auto& [key, value]: plan.env) {
		if ((key == "KYTY_RECORDING_CPUS" || key == "KYTY_RENDER_CPUS") && value == "auto") value = PerformanceCpus(mask);
		// (ds-pc-port38) "Carga de shaders al maximo": the shader prefetch and warmup threads as many as the CPUs the game
		// may run on (the V-Cache CCD: 16 on a 9950X3D), less the render and game threads, not every CPU of the PC
		// (hardware_concurrency: 32 threads squeezed onto 16 CPUs next to the render thread, the in-game hitches).
		// (ds-pc-port46) The warmup threads as the emulator launcher's fixed 16 (was the CCD's CPUs - 2: 14).
		// (ds-pc-port47) The prefetch threads left to the emulator's default (no override).
	}
	// (11-10) The frame generation and fps-cap switches the plan does not set are cleared (KYTY_FLIP_FPS=30 left by
	// a Souls ligero / low run held the next ultra run at 30 real fps): the process (and the DLSS fresh process,
	// which inherits it) could still hold an earlier mode's (AMD's KYTY_FSR3_FG after switching to DLSS: both frame
	// generations ran at once, the FSR 3 interpolation queue stalled and the GPU was lost).
	for (const char* stale: {"KYTY_FSR3_FG", "KYTY_FSR3_FG_FRAMES", "KYTY_FSR3_HUD_LAYER", "KYTY_FSR3_MFG", "KYTY_FSR3_DYNAMIC",
	                         "KYTY_FRAMEGEN", "KYTY_DLSSG_DYNAMIC", "KYTY_FLIP_DECOUPLE", "KYTY_FLIP_FPS",
	                         "KYTY_VRR_CAP_FPS", "KYTY_FRAMEGEN_BASE",
	                         "KYTY_PAD_LATE_MS", "KYTY_DISPLAYED_WAIT"}) { // (modo-60) the fixed / 60 FPS clasico pacing, left from an earlier mode
		bool set = false;
		for (const auto& kv: plan.env) set = set || kv.first == stale;
		if (!set && std::getenv(stale) != nullptr) {
			std::printf("[port] frame generation: %s left from an earlier mode, cleared\n", stale);
			SetEnv(stale, "");
		}
	}
	for (const auto& [key, value]: plan.env) SetEnv(key, value);
	std::printf("[port] switches: %zu, vblank %d Hz\n", plan.env.size(), plan.vblank);
	{
		// (fork-negras) [kyty-env]: the KYTY_* the fork's emulator really reads (outside src/port) and their value now.
		static const char* const kForkReads[] = {
#include "port/ds-kyty-env-list.inc"
		};
		std::string line;
		size_t      count = 0;
		for (const char* name: kForkReads) {
			const char* value = std::getenv(name);
			if (value == nullptr) continue;
			// (20/12) Contraseñas y claves nunca en el log (la gente comparte sus logs).
			const std::string n(name);
			const bool secret = n.find("PASSWORD") != std::string::npos || n.find("PASS") != std::string::npos || n.find("TOKEN") != std::string::npos ||
			                    n.find("SECRET") != std::string::npos || n.find("CLAVE") != std::string::npos;
			line += std::string(" ") + name + "=" + (secret && *value != '\0' ? "***" : value);
			++count;
		}
		std::printf("[kyty-env] %zu que lee el fork:%s\n", count, line.c_str());
	}
	std::fflush(stdout);

	// (bossrush1) A Boss Rush left open (crash, Alt+F4, the game's own quit): its save copy put back before anything reads it.
	Port::BossRushFiles::RecoverAtStart(root);
	// (trucos-partida) Which save this start plays, before the game mounts any: online (or the randomizer) always the clean
	// _SaveData; offline the cheats' _SaveData-trucos when the player has one in use (port-partida.ini).
	if (Port::CheatsOnlineAllowed()) {
		std::printf("[trucos-online] ENCENDIDO: trucos permitidos en online, partida _SaveData-trucos\n");
		std::fflush(stdout);
	}
	Port::SelectSaveAtStart(settings.multiplayer && !Port::CheatsBlockOnline(), settings.randomizer); // (rando-partida) randomizer: _SaveData-randomizer
	if (settings.backup_saves) BackupSaves(root);
	// (ds-pc-port41) Metricas is drawn in the game now (ds-menu.cpp MetricsPanel: metricas.ps1's rows, top-centre); the
	// separate metricas.ps1 window only with KYTY_PORT_METRICS_WINDOW=1.
	if ((settings.metrics == "1" || settings.metrics == "2") && std::getenv("KYTY_PORT_METRICS_WINDOW") != nullptr &&
	    std::string(std::getenv("KYTY_PORT_METRICS_WINDOW")) == "1")
		StartMetricsWindow(root, settings, pc);
	// (ds-pc-port47) The game's threads on its CPUs (the V-Cache CCD) by the process's default CPU sets, the process itself
	// on every CPU: the shader workers use them all (LocalPlatform::ApplyGameCpus, MakeShaderWorkerThread).
	// (x3d-todas) An explicit KYTY_GAME_CPUS (environment or extra=) wins.
	static std::string our_game_cpus; // (what this process set itself: a second JUGAR in it computes again)
	const char*        user_game_cpus = std::getenv("KYTY_GAME_CPUS");
	if (user_game_cpus != nullptr && *user_game_cpus != '\0' && our_game_cpus != user_game_cpus) {
		std::printf("[x3d] KYTY_GAME_CPUS=%s dado por el usuario: se respeta\n", user_game_cpus);
	} else if (mask != system_mask) {
		std::string list;
		for (int bit = 0; bit < 64; bit++)
			if ((mask >> bit) & 1u) list += (list.empty() ? "" : ",") + std::to_string(bit);
		SetEnv("KYTY_GAME_CPUS", list);
		our_game_cpus = list;
		if (LargestL3Mask() != 0)
			std::printf("[x3d] L3 asimetrica: proceso en todas las CPU (%d)%s, hilos del juego en el CCD de mas L3: KYTY_GAME_CPUS=%s\n",
			            count_cpus(system_mask), g_x3d_widened != 0 ? " (nacio solo en el CCD con V-Cache: ampliado)" : "", list.c_str());
	} else {
		if (!our_game_cpus.empty()) SetEnv("KYTY_GAME_CPUS", ""), our_game_cpus.clear();
		if (LargestL3Mask() != 0)
		std::printf("[x3d] L3 asimetrica, todos_los_ccd=1: sin fijar CPU, el proceso en todas (%d)%s\n", count_cpus(system_mask),
		            g_x3d_widened != 0 ? " (nacio solo en el CCD con V-Cache: ampliado)" : "");
	}
	std::fflush(stdout);
	SplashStatus("Iniciando...");
	// (tiron6 v2, KYTY_TIRON6=1) The emulator's start-up reports its compute pipelines here (bar and status line).
	Tiron6::g_splash.store(+[](const char* text, float bar) { SplashStatus(text); SplashProgress(bar); });

	{
		// (ds-pc-port43) No Windows power throttling (EcoQoS) for the game, normal priority (a relaxed precompile left
		// nothing behind: it runs in its own processes), 1 ms timers.
		PROCESS_POWER_THROTTLING_STATE pt {};
		pt.Version     = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
		pt.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED | 0x4 /* IGNORE_TIMER_RESOLUTION */;
		pt.StateMask   = SimCpus::Vieja() ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0; // (cpu-vieja: EcoQoS kept on)
		const BOOL off = SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &pt, sizeof(pt));
		SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS);
		timeBeginPeriod(1);
		std::printf("[port] CPU: power throttling %s, priority normal, timer 1 ms\n", off ? "off" : "unchanged (not supported)");
		std::fflush(stdout);
	}
	// (online5) Multijugador on with the server on this PC (127.0.0.1): its server is up before the game asks (started
	// in the background if it does not answer; it stays on after the game closes).
	// (trucos-online) Cheats used in this process: offline, no server started (BuildLaunch left KYTY_ONLINE out too).
	if (settings.multiplayer && Port::CheatsBlockOnline()) {
		std::printf("[port] online: desactivado porque hay trucos activos\n");
		std::fflush(stdout);
	} else if (settings.multiplayer) {
		std::string host = settings.online_server;
		if (const auto c = host.find(':'); c != std::string::npos) host = host.substr(0, c);
		std::string server; // (online-def) the server that answers; "" = none: this start plays offline
		if (host.empty() || host == "127.0.0.1" || host == "localhost") {
			const bool up = Port::Online::EnsureHost(Port::Online::kDefaultPort);
			std::printf("[port] multijugador: anfitrion, servidor %s; cuenta %s\n",
			            up ? "activo (TCP 31413 y 31415 responden; UDP 3758)" : "NO RESPONDE en 31413/31415 (mira servidor.log en %LOCALAPPDATA%\\Demon's Souls PC\\servidor-online)",
			            settings.online_name.empty() ? "VACIA (F2 > Multijugador: escribe cuenta y contrasena)" : settings.online_name.c_str());
			server = up ? std::string("127.0.0.1") : Port::Online::ReachableServer(60);
		} else {
			std::printf("[port] multijugador: servidor %s, cuenta %s\n", host.c_str(),
			            settings.online_name.empty() ? "VACIA (F2 > Multijugador: escribe cuenta y contrasena)" : settings.online_name.c_str());
			server = Port::Online::ReachableServer(60); // (probed in the background since the process started)
		}
		// (online-def) Online is on by default now: with no server answering, the game starts offline exactly as with
		// multijugador=0 (no KYTY_ONLINE: no logins, no 4 s timeouts in the game, no PSN error notices); the randomizer back
		// to its offline rotation. With one: that server (this PC's own, or the public one).
		if (server.empty()) {
			for (const char* k: {"KYTY_ONLINE", "KYTY_ONLINE_SERVER", "KYTY_ONLINE_NAME", "KYTY_ONLINE_PASSWORD", "KYTY_DS_SALA", "KYTY_DS_SALA_MUNDO", "KYTY_DS_RANDOMIZER_ROTAR"})
				SetEnv(k, "");
			std::printf("[port] multijugador: el servidor no responde: esta partida se juega offline\n");
		} else {
			SetEnv("KYTY_ONLINE_SERVER", server + ":" + std::to_string(Port::Online::kDefaultPort));
			std::printf("[port] multijugador: conectando a %s\n", server.c_str());
		}
		std::fflush(stdout);
	}
	Port::Runtime runtime = make_runtime(plan);
	Port::InstallMenu(runtime);
	// (ds-pc-port8) After F1 (save and quit): the title passed by itself and the character back where F1 left.
	Port::Resume::Prepare(root, param.title_id, false); // (ds-pc-port37) "continue where F1 left" removed
	// (jugar-motivo) The game's start in logs\last-game.txt; each way out says which it was.
	g_game_started = true;
	g_game_path    = settings.game; // (ruta-juego)
	WriteLastGame("start");
	// (telemetria1) This session's pending summary (its log and settings): made and sent after the game, by the sender.
	if (Port::Telemetria::Enabled(settings.telemetry))
		Port::Telemetria::NoteStart(root, g_game_log, Port::Update::CurrentVersion(), Port::Telemetria::SettingsJson(settings));
	std::atexit(+[] {
		NoteGameEnd("exit(): el juego o el emulador terminaron el proceso");
		RestartIfAsked();
	});
	std::at_quick_exit(+[] {
		NoteGameEnd("quick_exit: la ventana del juego se cerró (SDL_QUIT: X, Alt+F4, Salir del juego o un cierre pedido)");
		RestartIfAsked();
	});

	std::vector<std::string> args = {Utf8(g_exe.wstring())};
	args.insert(args.end(), plan.args.begin(), plan.args.end());
	std::vector<char*> argv2;
	for (auto& a: args) argv2.push_back(a.data());
	argv2.push_back(nullptr);
	const int code = KytyEmulatorMain(static_cast<int>(args.size()), argv2.data());
	std::printf("[port] the emulator returned %d%s\n", code, g_game_frame.load() ? "" : " before the game's first frame");
	std::fflush(stdout);
	NoteGameEnd(code == 0 ? "el emulador volvió (código 0)" : "el emulador volvió con error (argumentos no válidos: mira el log)");
	RestartIfAsked();
	return code;
}
