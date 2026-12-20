// Marvel's Wolverine PC port: the launcher's shader precompile (wv-shaderprep.h).
#include "port-wolv/wv-shaderprep.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

namespace Port::ShaderPrep {

namespace {

namespace fs = std::filesystem;

fs::path              g_dir;
std::string           g_stamp;
HANDLE                g_process = nullptr;
View                  g_view;
std::chrono::steady_clock::time_point g_next_read {};

fs::path P(const std::string& utf8) { return fs::path(reinterpret_cast<const char8_t*>(utf8.c_str())); }
fs::path StatusFile() { return g_dir / L"precompilar-estado.txt"; }
fs::path StopFile() { return g_dir / L"precompilar-estado.txt.stop"; }
fs::path StampFile() {
	wchar_t local[32768] {};
	const auto n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, 32768);
	if (!n || n >= 32768) return g_dir / L"precompilar-local.txt";
	const auto dir = fs::path(local) / L"WolverinePC" / L"ShaderPrep";
	std::error_code ec;
	fs::create_directories(dir, ec);
	uint64_t hash = 14695981039346656037ull;
	for (unsigned char c: g_stamp) hash = (hash ^ c) * 1099511628211ull;
	return dir / (std::to_string(hash) + ".txt");
}

// What the driver's cache depends on, plus what the shader list depends on: the GPU and its driver version (DXGI's
// first adapter: the one the game uses on a normal PC), this exe (a new release), the game folder.
std::string Stamp(const std::string& game) {
	std::ostringstream s;
	IDXGIFactory1* factory = nullptr;
	if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory)))) {
		IDXGIAdapter1* adapter = nullptr;
		if (factory->EnumAdapters1(0, &adapter) == S_OK) {
			DXGI_ADAPTER_DESC1 d {};
			adapter->GetDesc1(&d);
			LARGE_INTEGER umd {};
			adapter->CheckInterfaceSupport(__uuidof(IDXGIDevice), &umd); // the user-mode driver's version
			s << std::hex << d.VendorId << ":" << d.DeviceId << ":" << umd.QuadPart << std::dec;
			adapter->Release();
		}
		factory->Release();
	}
	wchar_t module[MAX_PATH * 4] = {};
	GetModuleFileNameW(nullptr, module, MAX_PATH * 4);
	std::error_code ec;
	const auto      size = fs::file_size(module, ec);
	const auto      time = fs::last_write_time(module, ec).time_since_epoch().count();
	s << "|" << std::to_string(fs::hash_value(fs::path(module).parent_path())) << "|" << size << "|" << time << "|" << game;
	return s.str();
}

void Launch() {
	std::error_code ec;
	fs::remove(StampFile(), ec);
	fs::remove(StopFile(), ec);
	fs::remove(StatusFile(), ec);
	wchar_t module[MAX_PATH * 4] = {};
	GetModuleFileNameW(nullptr, module, MAX_PATH * 4);
	std::wstring        command = L"\"" + std::wstring(module) + L"\" --precompilar";
	STARTUPINFOW        si {sizeof(si)};
	PROCESS_INFORMATION pi {};
	if (CreateProcessW(module, command.data(), nullptr, nullptr, FALSE, BELOW_NORMAL_PRIORITY_CLASS | CREATE_NO_WINDOW, nullptr,
	                   g_dir.c_str(), &si, &pi) == 0) {
		g_view        = {};
		g_view.failed = true;
		return;
	}
	CloseHandle(pi.hThread);
	g_process      = pi.hProcess;
	g_view         = {};
	g_view.running = true;
}

void ReadStatus() {
	std::ifstream in(StatusFile());
	std::string   first;
	if (!(in >> first)) return;
	if (first == "terminado" || first == "detenido") return; // read at the process' end
	int      phase = 0;
	unsigned done = 0, total = 0;
	try {
		phase = std::stoi(first);
	} catch (...) {
		return;
	}
	if (!(in >> done >> total) || phase < 1 || phase > 4) return;
	g_view.phase    = phase;
	g_view.done     = done;
	g_view.total    = total;
	const float in_phase = total > 0 ? static_cast<float>(done) / static_cast<float>(total) : 0.0f;
	g_view.progress = (static_cast<float>(phase - 1) + (in_phase > 1.0f ? 1.0f : in_phase)) / 4.0f;
}

void Finished() {
	CloseHandle(g_process);
	g_process = nullptr;
	std::ifstream in(StatusFile());
	std::string   result;
	in >> result;
	g_view.running = false;
	if (result == "terminado") {
		std::ofstream(StampFile(), std::ios::trunc) << g_stamp;
		g_view.ready    = true;
		g_view.progress = 1.0f;
	} else if (result == "detenido") {
		g_view.stopped = true;
	} else {
		g_view.failed = true; // closed or crashed before the end: what finished is kept, the next one goes on
	}
}

} // namespace

void Init(const std::string& exe_dir, const std::string& game) {
	g_dir   = P(exe_dir);
	g_stamp = Stamp(game);
	std::ifstream in(StampFile());
	std::string   stored((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	g_view = {};
	std::error_code cache_error;
	if (stored == g_stamp && fs::is_directory(g_dir / L"_PipelineCache", cache_error) &&
	    !fs::is_empty(g_dir / L"_PipelineCache", cache_error) && !cache_error) {
		g_view.ready = true;
		return;
	}
	std::error_code ec;
	if (!game.empty() && fs::exists(P(game) / L"eboot.bin", ec)) Launch();
}

void Start(const std::string& game) {
	if (g_process != nullptr) return;
	g_stamp = Stamp(game);
	Launch();
}

void RequestStop() {
	if (g_process == nullptr) return;
	std::ofstream(StopFile()) << "stop\n";
}

void Stop(unsigned wait_ms) {
	if (g_process == nullptr) return;
	RequestStop();
	if (WaitForSingleObject(g_process, wait_ms) != WAIT_OBJECT_0) TerminateProcess(g_process, 1);
	WaitForSingleObject(g_process, 5000);
	Finished();
	std::error_code ec;
	fs::remove(StopFile(), ec);
}

View State() {
	if (g_process == nullptr) return g_view;
	const auto now = std::chrono::steady_clock::now();
	if (now >= g_next_read) {
		g_next_read = now + std::chrono::milliseconds(250);
		ReadStatus();
		if (WaitForSingleObject(g_process, 0) == WAIT_OBJECT_0) Finished();
	}
	return g_view;
}

} // namespace Port::ShaderPrep
