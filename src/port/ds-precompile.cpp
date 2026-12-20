// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// "Demon's Souls" PC port: precompile-windows.ps1 in the exe (ds-precompile.h).
#include "port/ds-precompile.h"
#include "port/ds-i18n.h"
#include "port/ds-precompile-causa.h" // (precomp-causa) why a run failed, in plain words
#include "port/ds-settings.h"
#include "local/sim-cpus.h" // (sim-cpus2)
#include "local/juego-fs.h" // (exfat) the game from an image (.exfat / .img / .zar)

#if __has_include("kytyTranslatorHash.h")
#include "kytyTranslatorHash.h" // (cache-shaders) KYTY_SHADER_CACHE_ID, generate_translator_hash.cmake
#endif
#ifndef KYTY_SHADER_CACHE_ID
#define KYTY_SHADER_CACHE_ID ""
#endif
#include "kytyGitVersion.h" // (precomp-version) KYTY_GIT_REVISION: this exe's build, which kyty_shader_precompile.exe must share

#include <algorithm>
#include <cctype>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#include <dxgi.h>
#include <cwctype>
#endif

namespace Port::Precompile {

namespace fs = std::filesystem;

namespace {

Setup             g_setup;
std::mutex        g_mutex;
View              g_view;
std::atomic<bool> g_stop {false};
std::thread       g_worker;
std::atomic<bool> g_all_threads {false}; // (ds-pc-port13)
// Stop(false), the game closing: no merge at the stop. The merge loads, merges and writes the whole driver cache (GBs,
// minutes, not stoppable): with the window already closed the process lived on, and the next start found the
// "one game at a time" mutex taken and quit. The finished shard files stay on disk: the next start's merge-before
// takes them, and the precompile goes on from there.
std::atomic<bool> g_save_on_stop {true};

void SetText(const std::string& text) {
	std::scoped_lock lock(g_mutex);
	g_view.text = text;
}

std::string ReadAll(const fs::path& p) {
	std::ifstream in(p, std::ios::binary);
	return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::wstring Wide(const std::string& s) {
	return fs::u8path(s).wstring();
}

// (cache-shaders) The note an update leaves for the next start (RememberShaderCache, below, says more).
fs::path AfterUpdateFlag(const fs::path& root) {
	return root / L"_PipelineCache" / L"static" / L"precompilar-tras-actualizar.txt";
}

std::wstring Quote(const fs::path& p) {
	// (carpeta-valida) A trailing backslash (a game at a drive's root, "E:\\") doubled: else \\" escapes the closing quote
	// and the child gets a broken --game (and every following argument).
	std::wstring w = p.wstring();
	size_t       n = 0;
	for (size_t i = w.size(); i > 0 && w[i - 1] == L'\\'; i--) n++;
	w.append(n, L'\\');
	return L"\"" + w + L"\"";
}

#if defined(_WIN32)
struct Child {
	HANDLE   process = nullptr;
	fs::path nvidia_cache;
	fs::path log;
	DWORD    start_error = 0; // (precomp-causa) CreateProcess' error when it did not start
};

fs::path g_logs, g_nvidia;

// (Its comment: below, at kShards.) The game's (Setup::cache_key, DriverCacheKey: one per "Bordes sombras" level).
std::wstring DriverKey() {
	return g_setup.cache_key.empty() ? std::wstring(L"1f3c29b70e536c8f5a5e812e793b33ac2eb6858b4810ed98ca2a51b9fa5eed97")
	                                 : std::wstring(g_setup.cache_key.begin(), g_setup.cache_key.end());
}

// The precompile runs under the game's executable name. AMD's Windows driver keys its pipelines (its pipeline cache,
// VK_KHR_pipeline_binary keys) by the executable's name: what "kyty_shader_precompile.exe" compiled, "Demon's
// Souls.exe" never found, and the game compiled those pipelines again while playing (issue #28, which
// precompile-windows.ps1 fixed for kyty_emulator.exe, but the port's own precompile did not). A hard link (a copy where
// the drive has no hard links) in _PipelineCache\precompile-as-game, with the DLLs beside it. Not in %TEMP% (issue #47:
// Windows Defender took it for a dropper). Made once a session (an update replaces the files the links point to).
fs::path PrecompileExe() {
	static const fs::path exe = [] {
		const fs::path source = g_setup.root / L"kyty_shader_precompile.exe";
		const fs::path dir    = g_setup.root / L"_PipelineCache" / L"precompile-as-game";
		const fs::path target = dir / L"Demon's Souls.exe";
		std::error_code ec;
		fs::create_directories(dir, ec);
		const auto link = [&](const fs::path& from, const fs::path& to) {
			std::error_code e;
			fs::remove(to, e);
			if (fs::exists(to, e)) {
				// In use (a precompile left running) or locked: kept when it is the same file.
				return fs::file_size(to, e) == fs::file_size(from, e) && fs::last_write_time(to, e) == fs::last_write_time(from, e);
			}
			if (CreateHardLinkW(to.c_str(), from.c_str(), nullptr)) return true;
			return CopyFileW(from.c_str(), to.c_str(), FALSE) != 0;
		};
		bool ok = link(source, target);
		for (const auto& entry: fs::directory_iterator(g_setup.root, ec)) {
			if (!ok) break;
			if (!entry.is_regular_file(ec)) continue;
			auto ext = entry.path().extension().wstring();
			std::transform(ext.begin(), ext.end(), ext.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
			// (ds-pc-port46) Never NVIDIA's DLSS 5 DLL (the user's own nvngx_dlssnr.dll): the precompile does not use it, and it
			// is neither linked nor copied (it was hard-linked here with every DLL of the folder).
			auto name = entry.path().filename().wstring();
			std::transform(name.begin(), name.end(), name.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
			if (name.starts_with(L"nvngx")) {
				fs::remove(dir / entry.path().filename(), ec);
				continue;
			}
			if (ext == L".dll") ok = link(entry.path(), dir / entry.path().filename());
		}
		// Without it, the old behavior (the precompile still runs; AMD GPUs compile again in play).
		return ok ? target : source;
	}();
	return exe;
}

// The primary adapter is AMD's (DXGI: no Vulkan instance in the launcher).
bool PrimaryGpuIsAmd() {
	IDXGIFactory1* factory = nullptr;
	if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || factory == nullptr) return false;
	bool          amd     = false;
	IDXGIAdapter1* adapter = nullptr;
	if (SUCCEEDED(factory->EnumAdapters1(0, &adapter)) && adapter != nullptr) {
		DXGI_ADAPTER_DESC1 desc {};
		if (SUCCEEDED(adapter->GetDesc1(&desc))) amd = desc.VendorId == 0x1002u;
		adapter->Release();
	}
	factory->Release();
	return amd;
}

// Once: on an AMD GPU, a driver cache an earlier port warmed as "kyty_shader_precompile.exe" holds nothing the game
// finds (PrecompileExe). Its ".static-done" notes are dropped so every shard compiles again, now under the game's name.
void ForgetCachesWarmedUnderAnotherName() {
	static std::once_flag once;
	std::call_once(once, [] {
	std::error_code ec;
	const fs::path marker = g_setup.root / L"_PipelineCache" / L"precompile-as-game" / L"warmed-as-game-v1";
	if (fs::exists(marker, ec)) return;
	if (PrimaryGpuIsAmd()) {
		const fs::path local = g_setup.root / L"_PipelineCache" / L"local" / DriverKey();
		for (const auto& entry: fs::directory_iterator(local, ec)) {
			const auto name = entry.path().filename().wstring();
			if (name.size() > 12 && name.ends_with(L".static-done")) {
				std::error_code e;
				fs::remove(entry.path(), e);
			}
		}
	}
	fs::create_directories(marker.parent_path(), ec);
	std::ofstream(marker) << "precompile runs as \"Demon's Souls.exe\"\n";
	});
}

// A precompile process: below normal priority, the launch's CPUs, its own empty NVIDIA disk cache (precompile-windows.ps1).
Child Launch(const std::string& name, const std::wstring& args, bool claims) {
	Child c;
	c.nvidia_cache = g_nvidia / name;
	c.log          = g_logs / (name + ".out.log");
	std::error_code ec;
	fs::create_directories(c.nvidia_cache, ec);
	SetEnvironmentVariableW(L"__GL_SHADER_DISK_CACHE_PATH", c.nvidia_cache.c_str());
	SetEnvironmentVariableW(L"KYTY_PRECOMPILE_CLAIMS", claims ? (g_nvidia / L"claims").c_str() : nullptr);
	// (10-27c) Launched from Steam: its Vulkan layers (Fossilize recording every pipeline into steamapps\shadercache,
	// the overlay) stay out of the precompile's processes; their caches are the port's own, in _PipelineCache.
	SetEnvironmentVariableW(L"DISABLE_VK_LAYER_VALVE_steam_fossilize_1", L"1");
	SetEnvironmentVariableW(L"DISABLE_VK_LAYER_VALVE_steam_overlay_1", L"1");
	std::wstring        command = Quote(PrecompileExe()) + L" --game " + Quote(fs::path(Wide(g_setup.game))) + L" " + args; // (carpeta-valida)
	SECURITY_ATTRIBUTES sa {sizeof(sa), nullptr, TRUE};
	HANDLE              out = CreateFileW(c.log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
	STARTUPINFOW        si {};
	si.cb         = sizeof(si);
	si.dwFlags    = STARTF_USESTDHANDLES;
	si.hStdOutput = out;
	si.hStdError  = out;
	PROCESS_INFORMATION pi {};
	const BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS,
	                               nullptr, g_setup.root.c_str(), &si, &pi);
	SetEnvironmentVariableW(L"__GL_SHADER_DISK_CACHE_PATH", nullptr);
	SetEnvironmentVariableW(L"KYTY_PRECOMPILE_CLAIMS", nullptr);
	if (!ok) c.start_error = GetLastError();
	if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
	if (!ok) return c;
	// (10-27c) In a job that ends with the port: a closed or killed game leaves no precompile running on (the next
	// launch merges the shard files it finished and goes on from there).
	static HANDLE job = [] {
		HANDLE h = CreateJobObjectW(nullptr, nullptr);
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits {};
		limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		if (h != nullptr) SetInformationJobObject(h, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
		return h;
	}();
	if (job != nullptr) AssignProcessToJobObject(job, pi.hProcess);
	// (ds-pc-port13: every thread: any CPU)
	if (false && g_setup.affinity != 0) SetProcessAffinityMask(pi.hProcess, static_cast<DWORD_PTR>(g_setup.affinity));
	// (Windows 11: no power throttling for a windowless process, as precompile-windows.ps1's Qos.High.)
	PROCESS_POWER_THROTTLING_STATE state {PROCESS_POWER_THROTTLING_CURRENT_VERSION, PROCESS_POWER_THROTTLING_EXECUTION_SPEED, 0};
	SetProcessInformation(pi.hProcess, ProcessPowerThrottling, &state, sizeof(state));
	ResumeThread(pi.hThread);
	CloseHandle(pi.hThread);
	c.process = pi.hProcess;
	return c;
}

int Finish(Child& c) {
	DWORD code = 1;
	if (c.process != nullptr) {
		GetExitCodeProcess(c.process, &code);
		CloseHandle(c.process);
		c.process = nullptr;
	}
	std::error_code ec;
	fs::remove_all(c.nvidia_cache, ec);
	return static_cast<int>(code);
}

// Runs one to its end (or kills it on Stop, unless `stoppable` is false): its exit code, -1 when stopped.
int RunOne(const std::string& name, const std::wstring& args, bool claims = false, bool stoppable = true) {
	Child c = Launch(name, args, claims);
	if (c.process == nullptr) return -2;
	while (WaitForSingleObject(c.process, 250) == WAIT_TIMEOUT) {
		if (stoppable && g_stop) {
			TerminateProcess(c.process, 1);
			WaitForSingleObject(c.process, INFINITE);
			Finish(c);
			return -1;
		}
	}
	return Finish(c);
}

// (precomp-causa) Why the run `name` (its log in g_logs) failed with `code` (started: its process ran), said in the
// launcher's log ([precomp-causa]) in plain words; Causa::Ninguna for exit 0.
PrecompileCausa::Causa CausaDe(const std::string& name, int code, bool started, bool stopped = false) {
	const std::string log = started ? ReadAll(g_logs / (name + ".out.log")) : std::string();
	const auto        c   = PrecompileCausa::Clasificar(static_cast<uint32_t>(code), started, stopped, log);
	if (c != PrecompileCausa::Causa::Ninguna && c != PrecompileCausa::Causa::Detenido) {
		const char* text = PrecompileCausa::Texto(c);
		std::printf("[precomp-causa] %s: %s (salida 0x%08X): %s\n", name.c_str(), PrecompileCausa::Nombre(c),
		            static_cast<unsigned>(code), text != nullptr ? text : "");
		std::fflush(stdout);
	}
	return c;
}

// What the launcher shows for a failed preparation: the cause and what to do, in its language, and that the game plays.
std::string Explicar(PrecompileCausa::Causa c) {
	const char* text = PrecompileCausa::Texto(c);
	return std::string(I18n::T("No se pudieron preparar los shaders.")) + " " + (text != nullptr ? I18n::T(text) : "") + "\n" +
	       I18n::T("El juego se puede jugar igualmente: compilará los shaders mientras juegas (con tirones al principio).");
}

// (precomp-causa) The port's folder can be written (the store, the shards and the logs go there): a test file.
bool CarpetaEscribible(const fs::path& dir) {
	std::error_code ec;
	fs::create_directories(dir, ec);
	const fs::path probe = dir / (L"escritura-" + std::to_wstring(GetCurrentProcessId()) + L".tmp");
	HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (h == INVALID_HANDLE_VALUE) return false;
	CloseHandle(h);
	return true;
}

// (ds-pc-port37) The static store is "outdated" when the release's hints file is newer than it (StaticCacheCurrent): every
// update ships that file with the build's date, the same bytes or not, and every update precompiled everything again.
// The hints' content is remembered when a precompile ends (<store>.hints-sum); at the next check, the same content
// with a newer date gets the store's date back, so only new hints make a precompile.
fs::path HintsFile() {
	return g_setup.root / L"tools" / L"local" / L"static-precompile" / Wide("hints-" + g_setup.id + ".hints");
}
fs::path StoreFile() {
	fs::path best;
	fs::file_time_type at {};
	std::error_code ec;
	for (const wchar_t* ext: {L".binaries", L".blobs", L".bin"}) {
		const fs::path f = g_setup.root / L"_PipelineCache" / L"static" / (Wide(g_setup.id) + ext);
		if (!fs::exists(f, ec)) continue;
		const auto t = fs::last_write_time(f, ec);
		if (best.empty() || t > at) {
			best = f;
			at   = t;
		}
	}
	return best;
}
std::string HintsSum() {
	const std::string bytes = ReadAll(HintsFile());
	if (bytes.empty()) return {};
	uint64_t h = 1469598103934665603ull;
	for (const unsigned char c: bytes) h = (h ^ c) * 1099511628211ull;
	return std::to_string(bytes.size()) + ":" + std::to_string(h);
}
void RememberHints() {
	const fs::path store = StoreFile();
	if (store.empty()) return;
	std::ofstream(fs::path(store.wstring() + L".hints-sum"), std::ios::binary) << HintsSum();
}
// (ds-pc-port45) This PC's recorded play (warmup-v2's <id>.shaders, recorded-<id>.seeds) when the static store was last
// current: its bytes. The store's 63,849 pipelines against the emulator's 73,959 on the same PC (11-01): the port's
// precompile ran on a new install, before any play was recorded (the release's hints alone, no hinted seeds), and was
// never run again as play recorded the runtime variants (its specializations: the "not among the precompiled" ones).
uint64_t RecordedBytes() {
	uint64_t        total = 0;
	std::error_code ec;
	for (const auto& dir: fs::directory_iterator(g_setup.root / L"_PipelineCache" / L"warmup-v2", ec)) {
		const fs::path f = dir.path() / Wide(g_setup.id + ".shaders");
		if (fs::is_regular_file(f, ec)) total += fs::file_size(f, ec);
	}
	const fs::path manual = g_setup.root / Wide("recorded-" + g_setup.id + ".seeds");
	if (fs::is_regular_file(manual, ec)) total += fs::file_size(manual, ec);
	return total;
}
fs::path RecordedSumFile() {
	const fs::path store = StoreFile();
	return store.empty() ? fs::path {} : fs::path(store.wstring() + L".recorded-sum");
}
void RememberRecorded() {
	if (const auto f = RecordedSumFile(); !f.empty()) std::ofstream(f, std::ios::binary) << RecordedBytes();
}
// New recorded play since the store was made (2 % more and at least 256 KiB, or none noted while some exists): the
// precompile runs again, with it as hints (what the store holds is copied, not compiled again).
// (ds-pc-port48) The plan's options the store was made with (<store>.plan-options): a store of an older plan (without the
// native variants) is outdated once, its pipelines copied, the new ones compiled.
constexpr const char* kPlanOptions = "native-variants1";
bool PlanOptionsChanged() {
	const fs::path store = StoreFile();
	if (store.empty()) return false;
	const bool changed = ReadAll(fs::path(store.wstring() + L".plan-options")) != kPlanOptions;
	if (changed) std::printf("[port] precompile: the store's plan lacks the native variants: they are added\n");
	std::fflush(stdout);
	return changed;
}
void RememberPlanOptions() {
	if (const fs::path store = StoreFile(); !store.empty())
		std::ofstream(fs::path(store.wstring() + L".plan-options"), std::ios::binary) << kPlanOptions;
}

// (cache-shaders) The shader cache identity of the build whose precompile made the store (<store>.shader-cache, written
// when a precompile completes; none: a store of a build before this or never completed), and the note an update leaves
// when the release's identity differs from it (_PipelineCache/static/precompilar-tras-actualizar.txt): the next start's
// check is then "not current" (the launcher shows the shaders panel and precompiles, which compiles only what the store
// misses) until a precompile completes.
void RememberShaderCache() {
	if (const fs::path store = StoreFile(); !store.empty() && *KYTY_SHADER_CACHE_ID != 0)
		std::ofstream(fs::path(store.wstring() + L".shader-cache"), std::ios::binary) << KYTY_SHADER_CACHE_ID;
	std::error_code ec;
	if (!g_setup.root.empty()) fs::remove(AfterUpdateFlag(g_setup.root), ec);
}

[[maybe_unused]] bool RecordedPlayGrew() {
	const auto f = RecordedSumFile();
	if (f.empty()) return false;
	const uint64_t now = RecordedBytes();
	if (now == 0) return false;
	const std::string saved = ReadAll(f);
	const uint64_t    then  = saved.empty() ? 0 : std::strtoull(saved.c_str(), nullptr, 10);
	const bool        grew  = now > then && (then == 0 || (now - then >= (256u << 10u) && (now - then) * 50 >= then));
	if (grew)
		std::printf("[port] precompile: this PC's recorded play grew (%llu -> %llu bytes): its variants into the static store\n",
		            static_cast<unsigned long long>(then), static_cast<unsigned long long>(now));
	std::fflush(stdout);
	return grew;
}

void KeepStoreCurrentForSameHints() {
	const fs::path store = StoreFile(), hints = HintsFile();
	std::error_code ec;
	if (store.empty() || !fs::exists(hints, ec)) return;
	const std::string saved = ReadAll(fs::path(store.wstring() + L".hints-sum"));
	if (saved.empty() || saved != HintsSum()) return;
	const auto store_time = fs::last_write_time(store, ec);
	if (ec || fs::last_write_time(hints, ec) <= store_time) return;
	fs::last_write_time(hints, store_time - std::chrono::seconds(1), ec);
	std::printf("[port] precompile: the release's hints are the same as the store's: no precompile for the update\n");
	std::fflush(stdout);
}

// (11-22) A new folder with the shader folder copied in (_PipelineCache): the zip's seed file came out newer than the
// copied store, which made it "outdated" and asked for the whole precompile again. The seed file is made from the game's
// files (the same for every build of the port): a store of this GPU and driver whose hints are the same (.hints-sum, its
// precompile completed) keeps covering it, so the seed file gets the store's date back.
void KeepStoreCurrentForNewerSeeds() {
	const fs::path store = StoreFile();
	std::error_code ec;
	if (store.empty() || g_setup.seeds.empty() || !fs::exists(g_setup.seeds, ec)) return;
	const std::string saved = ReadAll(fs::path(store.wstring() + L".hints-sum"));
	if (saved.empty() || saved != HintsSum()) return;
	const auto store_time = fs::last_write_time(store, ec);
	if (ec || fs::last_write_time(g_setup.seeds, ec) <= store_time) return;
	fs::last_write_time(g_setup.seeds, store_time - std::chrono::seconds(1), ec);
	std::printf("[port] precompile: the shader folder was copied in (seed file newer than the store, same hints): no precompile\n");
	std::fflush(stdout);
}

// The old (10-27c) way's driver cache, warmed with every static recipe: one multi-GB file the game loaded whole at every
// start, saved whole during play. Gone once the static store is current (the launcher's way below holds those pipelines).
void RemoveOldWarmedCache() {
	std::error_code ec;
	const fs::path local = g_setup.root / L"_PipelineCache" / L"local" / DriverKey();
	bool           warmed = false;
	for (const auto& entry: fs::directory_iterator(local, ec))
		if (entry.path().filename().wstring().ends_with(L".static-done")) warmed = true;
	if (!warmed) return;
	uint64_t freed = 0;
	for (const auto& entry: fs::directory_iterator(local, ec)) {
		const auto name = entry.path().filename().wstring();
		// (<title>.bin, its .static-done note, shard files; the table cache and played binaries are the game's own: kept.)
		if (name.find(L".table.") != std::wstring::npos || name.find(L".played.") != std::wstring::npos) continue;
		std::error_code e;
		const auto size = entry.is_regular_file(e) ? entry.file_size(e) : 0;
		if (fs::remove(entry.path(), e)) freed += size;
	}
	std::printf("[port] precompile: the old warmed driver cache removed (%llu MiB): the static store holds its pipelines\n",
	            static_cast<unsigned long long>(freed >> 20u));
	std::fflush(stdout);
}

// (precomp-disco1) Leftovers of earlier runs, ours only: %TEMP%\kyty-precompile-* (before this build: stopped or killed
// runs never removed theirs), _PipelineCache\precompile-tmp\* (one run at a time: the port's single-instance mutex) and
// all but the 5 newest logs\*-precompile folders. Returns the bytes freed.
uint64_t RemoveStalePrecompileFolders(const fs::path& temp) {
	uint64_t        freed = 0;
	std::error_code ec;
	const auto      drop  = [&](const fs::path& dir) {
		std::error_code e;
		for (auto it = fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, e); !e && it != fs::recursive_directory_iterator();
		     it.increment(e))
			if (std::error_code f; it->is_regular_file(f)) freed += it->file_size(f);
		fs::remove_all(dir, e);
	};
	if (!temp.empty())
		for (const auto& entry: fs::directory_iterator(temp, ec))
			if (std::error_code e; entry.is_directory(e) && entry.path().filename().wstring().starts_with(L"kyty-precompile-") &&
			                       entry.path().filename().wstring() != L"kyty-precompile-as-emulator") {
				// (One the emulator's precompile-windows.ps1 may be using now: an hour without changes first.)
				const auto t = fs::last_write_time(entry.path(), e);
				if (!e && fs::file_time_type::clock::now() - t > std::chrono::hours(1)) drop(entry.path());
			}
	for (const auto& entry: fs::directory_iterator(g_setup.root / L"_PipelineCache" / L"precompile-tmp", ec)) drop(entry.path());
	std::vector<fs::path> logs;
	for (const auto& entry: fs::directory_iterator(g_setup.root / L"logs", ec))
		if (std::error_code e; entry.is_directory(e) && entry.path().filename().wstring().ends_with(L"-precompile")) logs.push_back(entry.path());
	std::sort(logs.begin(), logs.end()); // (named <system_clock stamp>-precompile: same digit count, so by name = by age)
	for (size_t i = 0; i + 5 < logs.size(); i++) drop(logs[i]);
	if (freed > 0) std::printf("[port] precompile: leftovers of earlier runs removed (%llu MiB)\n", static_cast<unsigned long long>(freed >> 20u));
	std::fflush(stdout);
	return freed;
}

// The pipelines a seed file's dry run planned as its own (precompile-windows.ps1 Get-PlannedPipelines), 0 without one.
long long PlannedPipelines(const fs::path& log) {
	const std::string text = ReadAll(log);
	const auto        at   = text.rfind("of them this seed file's");
	if (at == std::string::npos) return 0;
	const auto open = text.rfind('(', at);
	if (open == std::string::npos) return 0;
	std::smatch m;
	const std::string part = text.substr(open, at - open + 32);
	if (std::regex_search(part, m, std::regex(R"(\((\d+) pipelines, (\d+) of them)"))) return std::stoll(m[2].str());
	return 0;
}

// (ds-pc-port37) The emulator launcher's precompile (precompile-windows.ps1), the same steps: the static pipeline store
// (_PipelineCache/static/<title>_<version>.binaries or .blobs) the game reads one pipeline at a time as it needs it. The
// 10-27c way (every recipe warmed into one driver cache of several GB, loaded whole at each start and saved whole during
// play) is gone: the game started slowly, stalled while it was saved, and lost it all past 4 GiB.
//   1. recorded play: the release's hints, this PC's warmup recordings -> --make-hints, --apply-hints -> hinted seeds
//   2. --merge (what an interrupted run finished)
//   3. the plan: recorded first, then the seeds (--covered-by the recorded ones)
//   4. shards of ~100 planned pipelines: the recorded tier, --merge --keep-shards ("listo para jugar"), the seeds' tier
//   5. --merge --stamp --prune
void Work() {
	// (precomp-version) No kyty_shader_precompile.exe next to the exe, or another build's: said as it is (the release's
	// zip came without it, and another version's failed at its first shard: "Falló un trozo ... (shard0of512-seeds)").
	if (const std::string problem = ToolProblem(g_setup.root); !problem.empty()) {
		std::scoped_lock lock(g_mutex);
		g_view.failed  = true;
		g_view.running = false;
		g_view.text    = problem;
		return;
	}
	if (g_setup.refresh) {
		SetText("Preparando shaders: la carpeta del juego...");
		g_setup.refresh(g_setup);
	}
	{ // (precomp-fix) No game folder (a new install chooses it at JUGAR): every shard failed with exit 2 (--game "").
		std::error_code gec;
		if (g_setup.game.empty() || !JuegoFs::Exists(JuegoFs::Root(fs::u8path(g_setup.game)) / "eboot.bin", gec)) {
			std::printf("[port] precompile: no game folder (%s); not started\n", g_setup.game.c_str());
			std::fflush(stdout);
			std::scoped_lock lock(g_mutex);
			g_view.failed  = true;
			g_view.running = false;
			g_view.text    = I18n::T("Primero elige la carpeta del juego (botón \"Elegir carpeta del juego...\") y vuelve a pulsar Preparar shaders.");
			return;
		}
	}
	const fs::path& root  = g_setup.root;
	const fs::path& seeds = g_setup.seeds;
	const std::string& id = g_setup.id;
	const std::wstring variants = L" --native-variants"; // (ds-pc-port48: the plan and every shard, below)
	// (precomp-modo1) The mode is read live (the panel's "Hilos" button, Precompile::SetAllThreads): the next shards start
	// with it, no restart. ds-pc-port47 had fixed it to all threads, so the button changed nothing but restarted the run.
	// All CPU threads: one process of 3 threads per 3 CPUs (precompile-windows.ps1). Relaxed: the port's own bounds (10-27c,
	// a 32-thread PC rebooted with 11 processes): one process of 2 threads per 8 CPUs, at most 4.
	const int  logical    = std::max(1, static_cast<int>(SimCpus::Logical(std::thread::hardware_concurrency()))); // (sim-cpus2)
	const auto all_cpu_now = [] { return g_all_threads.load(); };
	const auto threads_of  = [](bool all) { return all ? 3 : 2; };
	const auto jobs_of     = [logical](bool all) { return all ? std::max(1, (logical + 2) / 3) : std::clamp(logical / 8, 1, 4); };
	// The plan's threads: the same in both modes (it is short, and the resume key holds it).
	const int  cpus       = logical;
	bool       all_cpu    = all_cpu_now();
	int        jobs       = jobs_of(all_cpu);
	int        jobs_cut   = 0;  // (precomp-jobs1) processes taken away after failed shards, given back after successes
	int        ok_streak  = 0;
	std::printf("[port] precompile (as the launcher's): %s, %d processes of %d threads\n", all_cpu ? "all CPU threads" : "relaxed", jobs,
	            threads_of(all_cpu));
	std::fflush(stdout);
	const auto memory_ok = [&all_cpu] {
		MEMORYSTATUSEX m {};
		m.dwLength = sizeof(m);
		if (!GlobalMemoryStatusEx(&m)) return true;
		// (A process takes several GB while it compiles: 3 GB let them run the PC out of memory and fail.)
		const DWORDLONG Need = (all_cpu ? DWORDLONG {6} : DWORDLONG {8}) << 30u;
		return m.ullAvailPhys >= Need && m.ullAvailPageFile >= Need;
	};
	wchar_t temp[MAX_PATH + 1] = {};
	GetTempPathW(MAX_PATH, temp);
	const auto stamp = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
	g_logs           = root / L"logs" / fs::u8path(stamp + "-precompile");
	// (precomp-disco1) The shards' own NVIDIA caches in the game's folder, not in %TEMP% (C:): a run that was stopped,
	// closed or killed (the job ends with the port) left kyty-precompile-<stamp> there with a cache of up to GBs per shard
	// in progress, one folder more each time, never removed (only a completed run removed its own).
	std::error_code ec;
	RemoveStalePrecompileFolders(fs::path(temp));
	g_nvidia         = root / L"_PipelineCache" / L"precompile-tmp" / fs::u8path(stamp);
	fs::create_directories(g_logs, ec);
	// (precomp-causa) A port's folder that cannot be written (Archivos de programa, OneDrive, Windows' controlled folder
	// access): every shard failed to save. Said now, with what to do, before anything runs.
	if (!CarpetaEscribible(root / L"_PipelineCache") || !CarpetaEscribible(g_logs)) {
		std::printf("[precomp-causa] la carpeta del port no se puede escribir (%s): no se preparan shaders\n", fs::path(root).u8string().c_str());
		std::fflush(stdout);
		std::scoped_lock lock(g_mutex);
		g_view.failed  = true;
		g_view.running = false;
		g_view.text    = Explicar(PrecompileCausa::Causa::SinEscritura);
		return;
	}
	ForgetCachesWarmedUnderAnotherName();
	SetEnvironmentVariableW(L"KYTY_WARM_DRIVER_CACHE_KEY", nullptr);
	// The game's translation switches: a pipeline translated otherwise is another pipeline, never found by the game.
	SetEnvironmentVariableW(L"KYTY_SHADOW_FILTER", g_setup.shadow_filter.empty() ? nullptr : std::wstring(g_setup.shadow_filter.begin(), g_setup.shadow_filter.end()).c_str());
	const auto fail = [&](const std::string& what) {
		std::scoped_lock lock(g_mutex);
		g_view.failed  = !g_stop;
		g_view.running = false;
		g_view.text    = g_stop ? "Preparacion de shaders detenida: lo hecho se guarda y sigue la proxima vez." : what;
	};
	const auto run = [&](const std::string& name, const std::wstring& args, bool stoppable = true) {
		return RunOne(name, args, false, stoppable) == 0;
	};

	// 0. (precomp-causa) The seed file (every shader the game ships), made here when the splash did not make it: the
	// release's zip of 12/2026 came without tools\local\static-precompile, the splash's PrepareShaders then made none, and
	// every shard failed with "Shader seeds: cannot read" ("Falló un trozo ... (shard0of512-seeds)" on players' PCs).
	// kyty_shader_precompile.exe carries pass-states.json inside it now; the shipped file wins when there is one.
	if (std::error_code se; !fs::is_regular_file(seeds, se) || fs::file_size(seeds, se) == 0) {
		SetText(I18n::T("Preparando shaders: la lista de shaders del juego (solo la primera vez)..."));
		const fs::path states = root / L"tools" / L"local" / L"static-precompile" / L"pass-states.json";
		std::wstring   args   = L"--make-seeds " + Quote(seeds);
		if (fs::is_regular_file(states, se)) args += L" --states " + Quote(states);
		const int code = RunOne("make-seeds", args);
		if (g_stop || code == -1) return fail("");
		if (code != 0 || !fs::is_regular_file(seeds, se) || fs::file_size(seeds, se) == 0) {
			fs::remove(seeds, se);
			auto c = CausaDe("make-seeds", code, code != -2);
			if (c == PrecompileCausa::Causa::Ninguna || c == PrecompileCausa::Causa::Desconocida) c = PrecompileCausa::Causa::EstadosPase;
			return fail(Explicar(c));
		}
		std::printf("[port] precompile: seed file made (%s)\n", seeds.filename().u8string().c_str());
		std::fflush(stdout);
	}

	// 1. Recorded play (precompile-windows.ps1: the release's hints and this PC's warmup recordings, together).
	SetText("Preparando shaders: partidas grabadas...");
	fs::path recorded;
	// (ds-pc-port51) An interrupted run (closed, updated, restarted) goes on with the hinted seeds its plan and shards were
	// made of, not new ones from play recorded since: made again, their bytes changed the resume key and every shard done
	// was thrown away (11-02: an update 47 s into a precompile planned it all again).
	const auto sum_of = [](const fs::path& f) {
		const std::string b = ReadAll(f);
		uint64_t          h = 1469598103934665603ull;
		for (const unsigned char c: b) h = (h ^ c) * 1099511628211ull;
		return std::to_string(b.size()) + ":" + std::to_string(h);
	};
	const fs::path    resume_key_file = root / L"_PipelineCache" / L"static" / L"precompile-resume" / L"key.txt";
	const fs::path    old_hinted      = root / Wide("hinted-" + id + ".seeds");
	const std::string old_key         = ReadAll(resume_key_file);
	if (!old_key.empty() && fs::exists(old_hinted, ec) && old_key.find("|" + sum_of(old_hinted) + "|") != std::string::npos) {
		recorded = old_hinted;
		std::printf("[port] precompile: an interrupted run's recorded play kept (its plan and shards go on)\n");
		std::fflush(stdout);
	}
	if (recorded.empty()) {
		std::vector<fs::path> sources;
		const fs::path released = root / Wide("released-" + id + ".seeds"); // (made at the splash, ds-main PrepareShaders)
		if (fs::exists(released, ec)) sources.push_back(released);
		for (const auto& dir: fs::directory_iterator(root / L"_PipelineCache" / L"warmup-v2", ec)) {
			const fs::path f = dir.path() / Wide(id + ".shaders");
			if (fs::exists(f, ec)) sources.push_back(f);
		}
		const fs::path manual = root / Wide("recorded-" + id + ".seeds");
		if (fs::exists(manual, ec)) sources.push_back(manual);
		if (sources.size() == 1 && sources[0] == released) {
			recorded = released;
		} else if (!sources.empty()) {
			const fs::path together = root / Wide("recorded-play-" + id + ".hints");
			const fs::path hinted   = root / Wide("hinted-" + id + ".seeds");
			std::wstring   args     = L"--seeds " + Quote(seeds) + L" --make-hints " + Quote(together);
			for (const auto& f: sources) args += L" --recorded " + Quote(f);
			if (run("make-hints", args) &&
			    run("apply-hints", L"--seeds " + Quote(seeds) + L" --apply-hints " + Quote(together) + L" --out " + Quote(hinted)))
				recorded = hinted;
			else if (fs::exists(released, ec))
				recorded = released;
		}
		if (g_stop) return fail("");
	}
	const bool has_recorded = !recorded.empty() && fs::exists(recorded, ec);

	// 2. What an interrupted run finished.
	SetText("Preparando shaders: lo que ya estaba hecho...");
	if (!run("merge-before", L"--merge", false)) {
		std::printf("[port] precompile: merge-before failed; going on\n");
		std::fflush(stdout);
	}

	// 3. The plan (every pipeline once, with the work item that makes it first). (ds-pc-port37) Kept with the shards done in
	// _PipelineCache/static/precompile-resume while the inputs are the same (the seed file's and the recorded play's
	// bytes, the translation switches): a run that stopped at 50 % goes on at 50 %, without planning again.
	const fs::path resume_dir = root / L"_PipelineCache" / L"static" / L"precompile-resume";
	const auto     content    = [&](const fs::path& f) {
		const std::string b = ReadAll(f);
		uint64_t          h = 1469598103934665603ull;
		for (const unsigned char c: b) h = (h ^ c) * 1099511628211ull;
		return std::to_string(b.size()) + ":" + std::to_string(h);
	};
	const std::string resume_key = "v1|" + content(seeds) + "|" + (has_recorded ? content(recorded) : std::string("-")) + "|" +
	                               g_setup.shadow_filter + "|" + std::to_string(cpus > 0);
	bool resumed_plan = false;
	bool recorded_planned = false; // (ds-pc-port51: the recorded play's plan step done in an interrupted planning)
	{
		std::error_code e;
		const std::string had = ReadAll(resume_dir / L"key.txt");
		if (had == resume_key) {
			resumed_plan = true;
		} else if (had == resume_key + "|planning" && fs::exists(resume_dir / L"plan-recorded.bin", e)) {
			recorded_planned = fs::copy_file(resume_dir / L"plan-recorded.bin", resume_dir / L"plan.bin",
			                                 fs::copy_options::overwrite_existing, e);
			if (fs::exists(resume_dir / L"plan-recorded.out.log", e))
				fs::copy_file(resume_dir / L"plan-recorded.out.log", g_logs / L"plan-recorded.out.log", fs::copy_options::overwrite_existing, e);
		} else {
			fs::remove_all(resume_dir, e);
			fs::create_directories(resume_dir, e);
		}
		// (Noted before planning: an interrupted plan keeps its key, so the run after it does not start over.)
		if (!resumed_plan) std::ofstream(resume_dir / L"key.txt", std::ios::binary) << resume_key << "|planning";
	}
	const fs::path plan_logs = resumed_plan ? resume_dir : g_logs;
	const fs::path plan = resume_dir / L"plan.bin";
	bool use_plan = true;
	if (!resumed_plan) {
	SetText("Preparando shaders: planificando (un minuto o dos)...");
	// (Not fatal: the first run's plan failed on players' PCs - every CPU thread translating every program at once, short of
	// memory - and only a second start went on. Tried again on 4 threads; without a plan the shards still make every
	// pipeline, some of them twice.)
	const auto plan_step = [&](const std::string& name, const std::wstring& args_no_threads) {
		if (run(name, args_no_threads + L" --threads " + std::to_wstring(cpus))) return true;
		if (g_stop) return false;
		std::error_code e;
		fs::remove(plan, e);
		return run(name + "-retry", args_no_threads + L" --threads " + std::to_wstring(std::min(cpus, 4)));
	};
	// (ds-pc-port48) The native XPR variants too (--native-variants; none by default): the 11-02 port47 log's runtime
	// misses ("not among the precompiled") were native and table variants while every shard of its precompile saved all it
	// planned (shards "N created from the store, 0 captured, 0 left out"): what the store lacks the plan never named. Same
	// flag in the plan and in every shard (a shard makes what the plan gives it).
	if (recorded_planned) {
		std::printf("[port] precompile: the recorded play's plan of the interrupted run kept\n");
		std::fflush(stdout);
	} else if (has_recorded) {
		if (!plan_step("plan-recorded", L"--seeds " + Quote(recorded) + L" --dry-run --plan " + Quote(plan) + variants)) {
			use_plan = false;
		} else {
			std::error_code e;
			fs::copy_file(plan, resume_dir / L"plan-recorded.bin", fs::copy_options::overwrite_existing, e);
			if (fs::exists(g_logs / L"plan-recorded.out.log", e))
				fs::copy_file(g_logs / L"plan-recorded.out.log", resume_dir / L"plan-recorded.out.log", fs::copy_options::overwrite_existing, e);
		}
	}
	if (use_plan) {
		std::wstring args = L"--seeds " + Quote(seeds) + L" --dry-run --plan " + Quote(plan) + L" --static-inputs" + variants;
		if (has_recorded) args += L" --covered-by " + Quote(recorded);
		if (!plan_step("plan-seeds", args)) use_plan = false;
	}
	if (g_stop) return fail("");
	if (!use_plan) {
		std::error_code e;
		fs::remove(plan, e);
		std::printf("[port] precompile: no plan (logs\\*-precompile\\plan-*.out.log); the shards go on without one\n");
		std::fflush(stdout);
		// (The prefetch inputs the seeds' plan writes: made apart.)
		(void)run("inputs", L"--seeds " + Quote(seeds) + L" --no-pipelines --threads " + std::to_wstring(std::min(cpus, 4)) + L" --static-inputs");
	}

	{
		// (Kept for a resumed run: the plan and its counts when there is one, the key either way: without a plan the
		// shard counts are the defaults, the same next time.)
		std::error_code e;
		if (use_plan)
			for (const wchar_t* f: {L"plan-recorded.out.log", L"plan-seeds.out.log"})
				if (fs::exists(g_logs / f, e)) fs::copy_file(g_logs / f, resume_dir / f, fs::copy_options::overwrite_existing, e);
		std::ofstream(resume_dir / L"key.txt", std::ios::binary) << resume_key;
	}
	} else {
		std::error_code e;
		use_plan = fs::exists(plan, e);
		std::printf("[port] precompile: resuming (%s and the shards done of the last run)\n", use_plan ? "its plan" : "no plan");
		std::fflush(stdout);
	}

	// 4. The shards: ~100 planned pipelines each, the recorded tier first.
	struct Item {
		fs::path    file;
		int         i = 0, n = 1;
		bool        first = false;
	};
	std::deque<Item> first, second;
	if (has_recorded) {
		const long long planned = PlannedPipelines(plan_logs / L"plan-recorded.out.log");
		const int       count   = static_cast<int>(std::max<long long>(1, (std::max<long long>(planned, 100) + 99) / 100));
		for (int i = 0; i < count; i++) first.push_back({recorded, i, count, true});
	}
	{
		const long long planned = PlannedPipelines(plan_logs / L"plan-seeds.out.log");
		const int       count   = static_cast<int>(std::max<long long>(512, (planned + 99) / 100));
		for (int i = 0; i < count; i++) second.push_back({seeds, i, count, false});
	}
	// (ds-pc-port37) The shards an earlier run finished (resume_dir/done.txt; a split shard is done when both halves are).
	std::set<std::string> done_set;
	{
		std::istringstream lines(ReadAll(resume_dir / L"done.txt"));
		for (std::string line; std::getline(lines, line);)
			if (!line.empty()) done_set.insert(line);
	}
	const auto done_name = [](const Item& it) { return std::string(it.first ? "r " : "s ") + std::to_string(it.i) + " " + std::to_string(it.n); };
	const std::function<bool(const Item&, int)> is_done = [&](const Item& it, int depth) -> bool {
		if (done_set.contains(done_name(it))) return true;
		if (depth >= 8 || it.n >= 65536) return false;
		return is_done({it.file, it.i, 2 * it.n, it.first}, depth + 1) && is_done({it.file, it.i + it.n, 2 * it.n, it.first}, depth + 1);
	};
	int total = static_cast<int>(first.size() + second.size()), done = 0;
	// (precomp-ui1) Each tier's shard counts as 1 / its first count of work; a half (split) as half of that.
	const int  base_first = static_cast<int>(first.size()), base_second = static_cast<int>(second.size());
	const auto WeightOf   = [&](const Item& it) {
		const int base = it.first ? base_first : base_second;
		return base > 0 ? static_cast<double>(base) / static_cast<double>(it.n) : 1.0;
	};
	const double work_total = static_cast<double>(total);
	double       work_done  = 0.0;
	for (auto* q: {&first, &second}) {
		std::deque<Item> left;
		for (const auto& it: *q)
			if (is_done(it, 0)) done++, work_done += WeightOf(it);
			else left.push_back(it);
		q->swap(left);
	}
	const double work_resumed = work_done;
	const bool resumed   = done > 0;
	const int  resumed_p = static_cast<int>(work_total > 0.0 ? work_done * 100.0 / work_total : 0.0);
	std::ofstream done_log(resume_dir / L"done.txt", std::ios::binary | std::ios::app);
	if (resumed) {
		std::printf("[port] precompile: %d of %d shards done before: going on at %d %%\n", done, total, resumed_p);
		std::fflush(stdout);
		SetText(std::string(I18n::T("Preparando shaders: continuando (")) + std::to_string(resumed_p) + I18n::T(" % ya hecho)...")); // (ds-pc-port51)
	}
	{
		std::scoped_lock lock(g_mutex);
		g_view.total       = total;
		g_view.done        = done;
		g_view.resumed_pct = resumed_p;
	}
	struct Running {
		Item        item;
		Child       c;
		std::string name;
	};
	std::vector<Running> running;
	std::map<std::string, int> retries;
	int                    failed_shards = 0, ok_shards = 0; // (precomp-causa) this run's shards left out / ended well
	PrecompileCausa::Causa last_cause    = PrecompileCausa::Causa::Ninguna;
	const auto kill_all = [&] {
		for (auto& r: running) {
			TerminateProcess(r.c.process, 1);
			WaitForSingleObject(r.c.process, INFINITE);
			Finish(r.c);
		}
		running.clear();
	};
	const auto begin      = std::chrono::steady_clock::now();
	auto       last_start = begin - std::chrono::seconds(60);
	bool       tier_merged = first.empty();
	while (!first.empty() || !second.empty() || !running.empty()) {
		if (g_stop) {
			kill_all();
			if (g_save_on_stop) {
				SetText("Preparando shaders: guardando lo hecho...");
				(void)run("merge-stopped", L"--merge", false);
			}
			return fail("");
		}
		// The recorded tier done: merged (shards kept for the final merge) so the game can use it now.
		if (!tier_merged && first.empty() && running.empty()) {
			tier_merged = true;
			SetText("Preparando shaders: guardando lo de las partidas grabadas...");
			(void)RunOne("merge-recorded", L"--merge --keep-shards", false, false);
			std::scoped_lock lock(g_mutex);
			g_view.playable = true;
		}
		if (const bool now = all_cpu_now(); now != all_cpu) {
			all_cpu = now;
			std::printf("[port] precompile: mode -> %s (%d processes of %d threads for the next shards; running ones finish)\n",
			            all_cpu ? "all CPU threads" : "relaxed", std::max(1, jobs_of(all_cpu) - jobs_cut), threads_of(all_cpu));
			std::fflush(stdout);
		}
		jobs = std::max(1, jobs_of(all_cpu) - jobs_cut);
		std::deque<Item>* pending = !first.empty() ? &first : tier_merged ? &second : nullptr;
		bool waiting_memory = false;
		while (pending != nullptr && !pending->empty() && static_cast<int>(running.size()) < jobs) {
			if (!memory_ok()) {
				waiting_memory = true;
				break;
			}
			// (One starting at a time: each creates its Vulkan device and translates its shaders first.)
			if (!running.empty() && std::chrono::steady_clock::now() - last_start < std::chrono::milliseconds(all_cpu ? 1000 : 3000)) break;
			last_start = std::chrono::steady_clock::now();
			const Item item = pending->front();
			pending->pop_front();
			const std::string name = "shard" + std::to_string(item.i) + "of" + std::to_string(item.n) + (item.first ? "-recorded" : "-seeds");
			Child c = Launch(name, L"--seeds " + Quote(item.file) + L" --shard " + std::to_wstring(item.i) + L"/" + std::to_wstring(item.n) +
			                           L" --threads " + std::to_wstring(threads_of(all_cpu)) + variants + (use_plan ? L" --plan " + Quote(plan) : std::wstring()),
			                 true);
			if (c.process == nullptr) {
				kill_all();
				std::printf("[precomp-causa] %s: no arranca (CreateProcess error %lu)\n", name.c_str(), c.start_error);
				std::fflush(stdout);
				return fail(Explicar(PrecompileCausa::Causa::NoArranca));
			}
			running.push_back({item, c, name});
		}
		Sleep(250);
		for (size_t k = 0; k < running.size();) {
			if (WaitForSingleObject(running[k].c.process, 0) == WAIT_TIMEOUT) {
				k++;
				continue;
			}
			Running r = running[k];
			running.erase(running.begin() + static_cast<std::ptrdiff_t>(k));
			const int code = Finish(r.c);
			// (precomp-dicc1) NVIDIA's dictionary from the shard's first pipeline on (precompile-windows.ps1, issue #107): it
			// comes from the driver's own shader cache (%LOCALAPPDATA%\NVIDIA\GLCache, DXCache), so every half fails the
			// same: split on and on down to 1/65536, the parts counter grew, the percent stood still and the run took hours.
			if (code == 3 && ReadAll(g_logs / (r.name + ".out.log")).find("dictionary from here on (after 0 captured") != std::string::npos) {
				kill_all();
				(void)run("merge-failed", L"--merge", false);
				return fail(I18n::T("La caché de shaders del driver de NVIDIA no deja guardar los pipelines. Cierra el juego, borra las carpetas "
				                    "GLCache y DXCache de %LOCALAPPDATA%\\NVIDIA (el driver las rehace) y vuelve a pulsar Preparar shaders: lo hecho se guarda."));
			}
			if (code == 3 && r.item.n < 65536) {
				// (Too many pipelines for one shard, NVIDIA's dictionary: split in two, as the launcher's.)
				auto& q = r.item.first ? first : second;
				q.push_back({r.item.file, r.item.i, 2 * r.item.n, r.item.first});
				q.push_back({r.item.file, r.item.i + r.item.n, 2 * r.item.n, r.item.first});
				total++;
				ok_streak = 0;
				continue;
			}
			if (code != 0) {
				// (precomp-causa) Why, from its exit code and log. A cause no shard gets past (no seed file, no Vulkan, a
				// folder that cannot be written, a missing DLL...): the run stops now with it, in plain words.
				const auto causa = CausaDe(r.name, code, true);
				const int  tries = ++retries[r.name];
				if (PrecompileCausa::ParaYa(causa, tries)) {
					kill_all();
					(void)run("merge-failed", L"--merge", false);
					// (A seed file that cannot be read is made again by the next run.)
					if (causa == PrecompileCausa::Causa::Semillas && r.item.file == seeds) fs::remove(seeds, ec);
					return fail(Explicar(causa));
				}
				// (port15, kept) A shard that dies (the driver under many compiling processes at once, a process short of memory)
				// is tried again with one process fewer each time, instead of failing the whole run; 4 failures of the same
				// shard: left out (precomp-causa), unless nothing works on this PC.
				std::printf("[port] precompile: %s failed (exit %d, try %d); again with %d processes\n", r.name.c_str(), code, tries,
				            std::max(1, jobs - 1));
				std::fflush(stdout);
				if (tries < 4) {
					// (precomp-jobs1) One process fewer for now; given back after 8 shards in a row end well. It was
					// for good: a few driver hiccups in a 5000-shard run left it on 1 process for hours (1 h -> 5 h).
					jobs_cut  = std::min(jobs_of(all_cpu) - 1, jobs_cut + 1);
					jobs      = std::max(1, jobs_of(all_cpu) - jobs_cut);
					ok_streak = 0;
					(r.item.first ? first : second).push_front(r.item);
					continue;
				}
				// (precomp-causa) Left out: what it makes the game compiles when it meets it; the other shards go on (a driver
				// that crashes on a few shaders cost the whole preparation: "Falló un trozo ... (shard0of512-seeds)").
				failed_shards++;
				last_cause = causa;
				if (PrecompileCausa::PararTrasTrozoFallido(causa, failed_shards, ok_shards)) {
					std::printf("[precomp-causa] %d trozos fallidos y %d bien en esta pasada: se para\n", failed_shards, ok_shards);
					std::fflush(stdout);
					kill_all();
					(void)run("merge-failed", L"--merge", false);
					return fail(Explicar(causa));
				}
				std::printf("[precomp-causa] %s se deja fuera tras %d intentos (%s): el juego compila esos shaders al jugar; sigue el resto\n",
				            r.name.c_str(), tries, PrecompileCausa::Nombre(causa));
				std::fflush(stdout);
				work_done += WeightOf(r.item); // (counted as gone through: the percent reaches 100)
				continue;
			}
			done++;
			ok_shards++;
			work_done += WeightOf(r.item);
			if (jobs_cut > 0 && ++ok_streak >= 8) {
				jobs_cut--;
				ok_streak = 0;
				std::printf("[port] precompile: 8 shards in a row ended well: back to %d processes\n", std::max(1, jobs_of(all_cpu) - jobs_cut));
				std::fflush(stdout);
			}
			done_log << done_name(r.item) << "\n";
			done_log.flush();
		}
		{
			std::scoped_lock lock(g_mutex);
			g_view.total       = total;
			g_view.done        = done;
			g_view.waiting_mem = waiting_memory;
			// (precomp-ui1) The percent and the time left from the work done (a split shard's halves weigh half each), not
			// from done / total, which both grow with every split: the parts went up and the percent stood still.
			const double frac  = work_total > 0.0 ? std::min(1.0, work_done / work_total) : 0.0;
			g_view.progress    = frac;
			const int pct      = static_cast<int>(frac * 100.0);
			std::string eta    = "calculando el tiempo restante";
			g_view.eta_s       = -1;
			if (work_done - work_resumed > 1e-9) {
				const auto      spent = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - begin).count();
				const long long left  = static_cast<long long>(static_cast<double>(spent) * (work_total - work_done) / (work_done - work_resumed));
				g_view.eta_s          = left;
				eta = "quedan unos " + (left >= 3600 ? std::to_string(left / 3600) + " h " + std::to_string(left % 3600 / 60) + " min"
				                                     : std::to_string(std::max<long long>(1, left / 60)) + " min");
			}
			g_view.text = "Ten paciencia: se estan precompilando los shaders del juego (solo la primera vez).\n" + std::to_string(pct) +
			              " %  (" + std::to_string(done) + " / " + std::to_string(total) + " partes, " + eta + ")" +
			              (resumed_p > 0 ? "  (retomada desde el " + std::to_string(resumed_p) + " %)" : std::string()) +
			              (waiting_memory ? "  [esperando memoria libre]" : "");
		}
	}

	// 5. The final merge: the store of this run's pipelines, stamped.
	SetText("Preparando shaders: guardando la cache...");
	// (Resumed: no --prune, which keeps only this run's pipelines: the earlier runs' shards were merged and are not made again.)
	// (precomp-causa) Shards left out: no --prune either (the store keeps what an earlier run made of them).
	if (!run("merge", resumed || failed_shards > 0 ? L"--merge --stamp" : L"--merge --stamp --prune", false)) {
		const auto c = CausaDe("merge", 1, true);
		return fail(c == PrecompileCausa::Causa::Desconocida || c == PrecompileCausa::Causa::Ninguna
		                ? std::string(I18n::T("No se pudo guardar la caché de shaders (merge). Mira logs\\*-precompile."))
		                : Explicar(c));
	}
	done_log.close();
	fs::remove_all(resume_dir, ec);
	fs::remove_all(g_nvidia, ec);
	fs::remove(g_nvidia.parent_path(), ec); // (precomp-disco1: precompile-tmp, empty now)
	RememberHints();
	RememberRecorded(); // (ds-pc-port45: the recorded play this store holds)
	RememberPlanOptions(); // (ds-pc-port48)
	RememberShaderCache(); // (cache-shaders)
	RemoveOldWarmedCache();
	std::scoped_lock lock(g_mutex);
	g_view.running  = false;
	g_view.finished = true;
	g_view.playable = true;
	g_view.done     = g_view.total;
	g_view.progress = 1.0;
	g_view.text     = "Shaders listos: todos los pipelines del juego estan en la cache de esta grafica.";
	if (failed_shards > 0) {
		// (precomp-causa) Ready but for the parts this GPU's driver could not compile: said, with the cause; the game plays.
		const char* why = PrecompileCausa::Texto(last_cause);
		g_view.text = std::string(I18n::T("Shaders listos salvo algunas partes que tu gráfica no pudo compilar: el juego las compilará mientras juegas.")) +
		              (why != nullptr ? std::string("\n") + I18n::T(why) : std::string());
		std::printf("[precomp-causa] terminado con %d trozos fuera (%s)\n", failed_shards, PrecompileCausa::Nombre(last_cause));
		std::fflush(stdout);
	}
}
#endif

} // namespace

// (precomp-version) Whether kyty_shader_precompile.exe can prepare the shaders for this exe: it is next to it and of the
// same build (its --build-id, "build <commit>", is this exe's KYTY_GIT_REVISION). Asked once per file (its size and
// time): a second ask costs nothing. "" = it can (and with no build id in this exe, "unknown": not checked, as before).
std::string ToolProblem(const fs::path& root) {
#if defined(_WIN32)
	static std::mutex  m;
	static std::string asked, answer;
	const fs::path     tool = root / L"kyty_shader_precompile.exe";
	std::error_code    ec;
	const std::string  tool_u8 = [&] {
		const std::u8string u = tool.u8string();
		return std::string(u.begin(), u.end());
	}();
	std::scoped_lock lock(m);
	if (!fs::is_regular_file(tool, ec)) {
		if (asked != "missing") {
			asked = "missing";
			std::printf("[precomp-version] %s: NO ESTA (falta junto al exe): no se preparan shaders; el juego se puede jugar igual\n",
			            tool_u8.c_str());
			std::fflush(stdout);
		}
		return std::string(I18n::T("Falta kyty_shader_precompile.exe junto a Demon's Souls.exe. Descarga otra vez el zip completo de la "
		                           "release; no uses el de otra versión.")) +
		       "\n" + I18n::T("El juego se puede jugar igualmente: compilará los shaders mientras juegas (con tirones al principio).");
	}
	const auto        time = fs::last_write_time(tool, ec);
	const std::string key  = tool_u8 + "|" + std::to_string(fs::file_size(tool, ec)) + "|" + std::to_string(time.time_since_epoch().count());
	if (key == asked) return answer;
	asked  = key;
	answer.clear();
	const std::string mine = KYTY_GIT_REVISION;
	if (mine.empty() || mine == "unknown") {
		std::printf("[precomp-version] este exe no lleva identificador de compilacion: kyty_shader_precompile.exe no se comprueba\n");
		std::fflush(stdout);
		return answer;
	}
	// --build-id: no Vulkan device, no game; its answer through a pipe (no file: the port's folder may not be writable).
	SECURITY_ATTRIBUTES sa {sizeof(sa), nullptr, TRUE};
	HANDLE              read_end = nullptr, write_end = nullptr;
	if (!CreatePipe(&read_end, &write_end, &sa, 1u << 16u)) {
		std::printf("[precomp-version] sin tuberia (%lu): kyty_shader_precompile.exe no se comprueba\n", GetLastError());
		std::fflush(stdout);
		return answer;
	}
	SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOW si {};
	si.cb         = sizeof(si);
	si.dwFlags    = STARTF_USESTDHANDLES;
	si.hStdOutput = write_end;
	si.hStdError  = write_end;
	PROCESS_INFORMATION pi {};
	std::wstring        command = Quote(tool) + L" --build-id";
	const BOOL started = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, root.c_str(), &si, &pi);
	const DWORD start_error = started ? 0 : GetLastError();
	CloseHandle(write_end);
	if (!started) {
		CloseHandle(read_end);
		std::printf("[precomp-version] %s no arranca (CreateProcess error %lu)\n", tool_u8.c_str(), start_error);
		std::fflush(stdout);
		answer = std::string(I18n::T("No se pudo arrancar kyty_shader_precompile.exe.")) + " (" + std::to_string(start_error) + ")\n" +
		         I18n::T("El juego se puede jugar igualmente: compilará los shaders mientras juegas (con tirones al principio).");
		return answer;
	}
	// (An antivirus' first scan can hold it a while; one that never answers is not blamed: the precompile goes on as before.)
	// Its few lines fit the pipe's buffer: read once it has ended.
	const bool ended = WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0;
	DWORD      code  = 1;
	if (!ended) TerminateProcess(pi.hProcess, 1);
	else GetExitCodeProcess(pi.hProcess, &code);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	std::string said;
	for (char buffer[4096];;) {
		DWORD got = 0;
		if (!ReadFile(read_end, buffer, sizeof(buffer), &got, nullptr) || got == 0) break;
		said.append(buffer, got);
	}
	CloseHandle(read_end);
	if (!ended) {
		std::printf("[precomp-version] %s --build-id no respondio en 30 s: no se comprueba\n", tool_u8.c_str());
		std::fflush(stdout);
		return answer;
	}
	std::string theirs;
	{
		std::istringstream lines(said);
		for (std::string line; std::getline(lines, line);) {
			while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
			if (line.rfind("build ", 0) == 0) theirs = line.substr(6);
		}
	}
	if (code == 0 && theirs.empty()) {
		std::printf("[precomp-version] kyty_shader_precompile.exe --build-id no dijo su compilacion: no se comprueba\n");
		std::fflush(stdout);
		return answer;
	}
	if (code == 0 && theirs == mine) {
		std::printf("[precomp-version] kyty_shader_precompile.exe: compilacion %s, la misma que este exe\n", mine.c_str());
		std::fflush(stdout);
		return answer;
	}
	if (code == 0 || code == 2) {
		// 0 with another commit; 2: a program older than --build-id (its usage: "usage: kyty_shader_precompile ...").
		std::printf("[precomp-version] kyty_shader_precompile.exe es de OTRA compilacion (%s; este exe %s): no se lanza\n",
		            theirs.empty() ? "anterior, sin --build-id" : theirs.c_str(), mine.c_str());
		std::fflush(stdout);
		answer = std::string(I18n::T("kyty_shader_precompile.exe es de otra versión del port (no coincide con este Demon's Souls.exe). "
		                             "Descarga otra vez el zip completo de la release y usa el que trae; no uses el de otra versión.")) +
		         "\n" + I18n::T("El juego se puede jugar igualmente: compilará los shaders mientras juegas (con tirones al principio).");
		return answer;
	}
	char hex[16];
	std::snprintf(hex, sizeof(hex), "0x%08lX", static_cast<unsigned long>(code));
	std::printf("[precomp-version] kyty_shader_precompile.exe --build-id termino con %s (falta una DLL junto al exe o no arranca)\n", hex);
	std::fflush(stdout);
	answer = std::string(I18n::T("kyty_shader_precompile.exe no arranca (código ")) + hex +
	         I18n::T("). Descarga otra vez el zip completo de la release: puede faltar algún archivo junto al exe.") + "\n" +
	         I18n::T("El juego se puede jugar igualmente: compilará los shaders mientras juegas (con tirones al principio).");
	return answer;
#else
	(void)root;
	return {};
#endif
}

void Configure(const Setup& setup) {
	g_setup = setup;
	// (precomp-version) The launcher's shader panel says it from the start (it said "la cache de esta grafica ya esta
	// preparada" with no precompile program at all).
	if (const std::string problem = ToolProblem(setup.root); !problem.empty()) {
		std::scoped_lock lock(g_mutex);
		if (!g_view.running) {
			g_view.failed = true;
			g_view.text   = problem;
		}
	}
}

void SetGame(const std::string& game) { // (carpeta-valida) the launcher's chosen folder, even if settings.ini could not be saved
	if (!game.empty() && !g_view.running) g_setup.game = game;
}

void SetAllThreads(bool all) {
	g_all_threads = all;
}
bool AllThreads() {
	return g_all_threads;
}

void Choose(const std::string& ini, Settings* settings) {
	if (settings == nullptr) return;
	if (settings->precompile_threads != "todos" && settings->precompile_threads != "relajado") {
		bool all = false;
#if defined(_WIN32)
		const std::string text = I18n::T("\xC2\xBFUsar todos los hilos de la CPU para precompilar m\xC3\xA1s r\xC3\xA1pido? (S\xC3\xAD = m\xC3\xA1xima "
		                                 "velocidad, el PC ir\xC3\xA1 cargado; No = modo relajado)");
		const std::string title = I18n::T("Preparar shaders");
		all = MessageBoxW(nullptr, Wide(text).c_str(), Wide(title).c_str(), MB_YESNO | MB_ICONQUESTION | MB_TOPMOST | MB_SETFOREGROUND) == IDYES;
#endif
		settings->precompile_threads = all ? "todos" : "relajado";
		// (only this key into the file: the menu's other edits stay unsaved until it saves them)
		Settings on_disk;
		if (!ini.empty() && LoadSettings(ini, &on_disk)) {
			on_disk.precompile_threads = settings->precompile_threads;
			(void)SaveSettings(ini, on_disk);
		} else if (!ini.empty()) {
			(void)SaveSettings(ini, *settings);
		}
	}
	SetAllThreads(settings->precompile_threads == "todos");
}

// (niebla2) The static store stamped without a translation feature this GPU uses (<id>.features: "made attempted"; the
// game writes <id>.features-device with those of its GPU; 0x40, TranslatorFeatureUnfusedMad, is on every GPU, so it
// counts before the game has run): out of date, the precompile makes the pipelines it changes. Only with a
// kyty_shader_precompile.exe that knows the features (its --status prints "translation features"): an older one would
// precompile without them, the store would stay without, and the precompile would be asked for at every start.
#if defined(_WIN32)
static bool TranslationFeaturesMissing(const std::string& status_text) {
	constexpr uint32_t kEveryDevice = 0x40u; // (Translate.h TranslatorFeatureUnfusedMad)
	if (StoreFile().empty()) return false;
	const fs::path dir = g_setup.root / L"_PipelineCache" / L"static";
	uint32_t made = 0, attempted = 0, device = 0;
	{
		std::ifstream stamp(dir / Wide(g_setup.id + ".features"));
		if (stamp >> made) {
			if (!(stamp >> attempted)) attempted = made;
		}
	}
	{
		std::ifstream wanted(dir / Wide(g_setup.id + ".features-device"));
		if (!(wanted >> device)) device = 0;
	}
	const uint32_t missing = (kEveryDevice | device) & ~attempted;
	if (missing == 0) return false;
	if (status_text.find("translation features") == std::string::npos) {
		std::printf("[port] precompile: the static store lacks translation features %#x, but kyty_shader_precompile.exe is "
		            "older than this exe and would not make them: build it again (build-windows.cmd kyty_shader_precompile)\n",
		            missing);
		std::fflush(stdout);
		return false;
	}
	std::printf("[port] precompile: the static store was made without translation features %#x (stamp %#x, this GPU %#x): "
	            "the pipelines they change are made\n",
	            missing, attempted, kEveryDevice | device);
	std::fflush(stdout);
	return true;
}
#endif

const char* ShaderCacheId() {
	return KYTY_SHADER_CACHE_ID;
}

std::string InstalledShaderCache() {
#if defined(_WIN32)
	// (No refresh: called from the launcher's frame; a running precompile is incomplete, and it changes g_setup.)
	if (State().running || g_setup.id.empty()) return {};
	const fs::path store = StoreFile();
	if (store.empty()) return {};
	std::string id = ReadAll(fs::path(store.wstring() + L".shader-cache"));
	while (!id.empty() && std::isspace(static_cast<unsigned char>(id.back())) != 0) id.pop_back();
	return id;
#else
	return {};
#endif
}

void MarkPrecompileAfterUpdate(const fs::path& root, const std::string& release_id) {
	std::error_code ec;
	fs::create_directories(AfterUpdateFlag(root).parent_path(), ec);
	std::ofstream(AfterUpdateFlag(root), std::ios::binary) << (release_id.empty() ? std::string("?") : release_id);
}

bool CacheCurrent() {
#if defined(_WIN32)
	if (!ToolProblem(g_setup.root).empty()) return false; // (precomp-version) never another build's --status
	if (g_setup.refresh) g_setup.refresh(g_setup);
	if (g_setup.id.empty()) return false;
	const fs::path out = g_setup.root / L"logs" / L"precompile-status.txt";
	std::error_code ec;
	fs::create_directories(out.parent_path(), ec);
	g_logs   = g_setup.root / L"logs";
	g_nvidia = g_setup.root / L"logs" / L"status-cache";
	ForgetCachesWarmedUnderAnotherName();
	SetEnvironmentVariableW(L"KYTY_WARM_DRIVER_CACHE_KEY", nullptr);
	SetEnvironmentVariableW(L"KYTY_SHADOW_FILTER", g_setup.shadow_filter.empty() ? nullptr : std::wstring(g_setup.shadow_filter.begin(), g_setup.shadow_filter.end()).c_str());
	KeepStoreCurrentForSameHints();
	KeepStoreCurrentForNewerSeeds(); // (11-22)
	// (ds-pc-port37) Current as the launcher's: the static store is this GPU's and driver's and not older than the seeds.
	const int code = RunOne("precompile-status", L"--seeds " + Quote(g_setup.seeds) + L" --status");
	const std::string text = ReadAll(g_logs / L"precompile-status.out.log");
	bool current = code == 0 && text.find("static cache current") != std::string::npos;
	// (ds-pc-port48) No automatic precompile when recorded play grows (port45's RecordedPlayGrew re-ran it after every
	// session): the warmup makes the recorded pipelines at start-up; a precompile the user starts takes the recordings in.
	if (current && PlanOptionsChanged()) current = false; // (ds-pc-port48)
	if (current && TranslationFeaturesMissing(text)) current = false; // (niebla2)
	if (current && fs::exists(AfterUpdateFlag(g_setup.root), ec)) { // (cache-shaders)
		std::printf("[port] precompile: updated to a release with another shader cache (%s): the store is completed now\n",
		            ReadAll(AfterUpdateFlag(g_setup.root)).c_str());
		std::fflush(stdout);
		current = false;
	}
	if (current) {
		RememberHints(); // (for the next update: its hints compared by content)
		RememberRecorded();
		RemoveOldWarmedCache();
	}
	return current;
#else
	return true;
#endif
}

void Start() {
#if defined(_WIN32)
	{
		std::scoped_lock lock(g_mutex);
		if (g_view.running) return;
		g_view          = {};
		g_view.running  = true;
		g_view.text     = "Preparando shaders...";
	}
	if (g_worker.joinable()) g_worker.join();
	g_stop   = false;
	g_worker = std::thread(Work);
#endif
}

void Stop(bool save) {
	g_save_on_stop = save;
	g_stop         = true;
	if (g_worker.joinable()) g_worker.join();
	std::scoped_lock lock(g_mutex);
	g_view.running = false;
}

View State() {
	std::scoped_lock lock(g_mutex);
	return g_view;
}

} // namespace Port::Precompile
