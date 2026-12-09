#include "kernel/gameSettingsGuard.h"

#include "common/gameStarted.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace Kernel::GameSettingsGuard {

namespace {

constexpr uint64_t kRegCount  = 0x0addbf20; // u32 sections
constexpr uint64_t kRegArray  = 0x0addbf28; // u64 -> 16-byte entries sorted by crc
constexpr uint64_t kRegClosed = 0x0adcbf18; // u8 = 1 once every section is registered (INFORME-AJUSTES.md)
constexpr uint64_t kCrcTable  = 0x07e1e0d0; // 256 x u32

struct Target {
	std::string name;  // Seccion.Campo
	std::string value; // as written
	uint64_t    addr = 0;
	uint8_t     kind = 0;
	bool        resolved = false, failed = false, logged_fail = false;
	uint32_t    corrections = 0;
};

std::mutex          g_mutex;
std::vector<Target> g_targets;
std::atomic<bool>   g_started {false};
uint64_t            g_base = 0;

bool Read(uint64_t a, void* out, size_t n) {
#if defined(_WIN32)
	SIZE_T got = 0;
	return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), out, n, &got) != 0 && got == n;
#else
	std::memcpy(out, reinterpret_cast<const void*>(a), n);
	return true;
#endif
}
bool Write(uint64_t a, const void* in, size_t n) {
#if defined(_WIN32)
	SIZE_T put = 0;
	return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(a), in, n, &put) != 0 && put == n;
#else
	std::memcpy(reinterpret_cast<void*>(a), in, n);
	return true;
#endif
}
template <class T> bool Get(uint64_t a, T* v) { return Read(a, v, sizeof(T)); }

uint32_t g_crc[256];
bool     g_crc_ok = false;
uint32_t Crc(const std::string& s) {
	uint32_t c = 0xedb88320u; // FUN_03a147b0: uVar14 = 0xedb88320; c = c >> 8 ^ T[(c ^ b) & 0xff]
	for (unsigned char b: s) c = (c >> 8) ^ g_crc[(c ^ b) & 0xffu];
	return c;
}

std::vector<Target> Parse(const std::string& spec) {
	std::vector<Target> v;
	size_t              i = 0;
	while (i < spec.size()) {
		size_t j = spec.find(';', i);
		if (j == std::string::npos) j = spec.size();
		std::string item = spec.substr(i, j - i);
		size_t      eq   = item.find('=');
		if (eq != std::string::npos && eq > 0) {
			Target t;
			t.name  = item.substr(0, eq);
			t.value = item.substr(eq + 1);
			v.push_back(t);
		}
		i = j + 1;
	}
	return v;
}

// Section and field through the game's own tables (as FUN_03a147b0 does).
bool Resolve(Target* t) {
	const size_t dot = t->name.find('.');
	if (dot == std::string::npos) return false;
	uint32_t count = 0;
	uint64_t arr   = 0;
	if (!Get(g_base + kRegCount, &count) || !Get(g_base + kRegArray, &arr) || count == 0 || arr == 0) return false;
	const uint32_t sc    = Crc(t->name.substr(0, dot));
	const uint32_t fc    = Crc(t->name.substr(dot + 1));
	uint64_t       entry = 0;
	for (uint32_t k = 0; k < count && k < 4096; k++) {
		uint32_t c = 0;
		if (!Get(arr + k * 16ull, &c)) return false;
		if (c == sc) {
			Get(arr + k * 16ull + 8, &entry);
			break;
		}
	}
	uint64_t inst = 0, type = 0, crcs = 0, kinds = 0, offs = 0;
	uint16_t n = 0;
	if (entry == 0 || !Get(entry + 8, &inst) || !Get(entry + 0x10, &type) || inst == 0 || type == 0) return false;
	if (!Get(type + 0x18, &n) || !Get(type + 0x58, &crcs) || !Get(type + 0x68, &kinds) || !Get(type + 0x88, &offs)) return false;
	for (uint16_t k = 0; k < n; k++) {
		uint32_t c = 0;
		if (!Get(crcs + k * 4ull, &c)) return false;
		if (c != fc) continue;
		uint32_t off = 0;
		if (!Get(offs + k * 4ull, &off) || !Get(kinds + k, &t->kind)) return false;
		t->addr = inst + off;
		return true;
	}
	return false;
}

bool IsFloat(const Target& t) { return t.kind == 0x08 || (t.kind != 0x06 && t.kind != 0x02 && t.value.find('.') != std::string::npos); }

std::string Now(const Target& t) {
	char b[64] = "?";
	if (IsFloat(t)) {
		float f = 0;
		if (Get(t.addr, &f)) std::snprintf(b, sizeof(b), "%g", static_cast<double>(f));
	} else {
		uint32_t u = 0;
		if (Get(t.addr, &u)) std::snprintf(b, sizeof(b), t.kind == 0x06 ? "%d" : "%u", t.kind == 0x06 ? static_cast<int>(u) : u);
	}
	return b;
}

bool Matches(const Target& t) {
	if (IsFloat(t)) {
		float f = 0;
		return Get(t.addr, &f) && std::fabs(f - std::strtof(t.value.c_str(), nullptr)) < 1e-4f;
	}
	uint32_t u = 0;
	return Get(t.addr, &u) && u == static_cast<uint32_t>(std::strtoll(t.value.c_str(), nullptr, 10));
}

bool Impose(const Target& t) {
	if (IsFloat(t)) {
		const float f = std::strtof(t.value.c_str(), nullptr);
		return Write(t.addr, &f, 4);
	}
	const auto u = static_cast<uint32_t>(std::strtoll(t.value.c_str(), nullptr, 10));
	return Write(t.addr, &u, 4);
}

void Loop() {
	const bool enforce = []() {
		const char* e = std::getenv("KYTY_GAME_SETTINGS_GUARD");
		return e == nullptr || std::strcmp(e, "0") != 0;
	}();
	const auto start = std::chrono::steady_clock::now();
	auto       secs  = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
	// Wait for the registry to close (the commandline.txt blocks are applied right after), then 2 s more.
	for (;;) {
		uint8_t  closed = 0;
		uint32_t count  = 0;
		if (Get(g_base + kRegClosed, &closed) && Get(g_base + kRegCount, &count) && closed == 1 && count > 0) break;
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
	std::this_thread::sleep_for(std::chrono::seconds(2));
	g_crc_ok = Read(g_base + kCrcTable, g_crc, sizeof(g_crc));
	std::fprintf(stderr, "[ajustes-juego] t=%.1f tabla de secciones lista (crc %s); %s\n", secs(), g_crc_ok ? "ok" : "NO",
	             enforce ? "el lanzador manda: se imponen sus valores" : "solo comprobar (KYTY_GAME_SETTINGS_GUARD=0)");
	bool   first = true, was_started = false;
	double next_report[] = {20.0, 60.0};
	int    report        = 0;
	double started_at    = -1;
	for (;;) {
		const double t = secs();
		bool         snapshot = first;
		if (report < 2 && t >= next_report[report]) {
			snapshot = true;
			report++;
		}
		const bool st = Common::GameStarted::Started();
		if (st && !was_started) started_at = t;
		was_started = st;
		if (started_at >= 0 && t >= started_at + 5) {
			snapshot   = true;
			started_at = -1;
		}
		{
			std::lock_guard lock(g_mutex);
			for (auto& x: g_targets) {
				if (!x.resolved && !x.failed) {
					x.resolved = g_crc_ok && Resolve(&x);
					x.failed   = !x.resolved;
				}
				if (x.failed) {
					if (!x.logged_fail) std::fprintf(stderr, "[ajustes-juego] %s: NO encontrado en las tablas del juego\n", x.name.c_str());
					x.logged_fail = true;
					continue;
				}
				const bool ok = Matches(x);
				if (snapshot)
					std::fprintf(stderr, "[ajustes-juego] t=%.0f%s %s = %s (pedido %s)%s\n", t, first ? " inicial (tras commandline.txt)" : "", x.name.c_str(),
					             Now(x).c_str(), x.value.c_str(), ok ? "" : " NO COINCIDE");
				if (!ok && enforce) {
					const std::string was = Now(x);
					const bool        w   = Impose(x);
					if (x.corrections++ < 20 || (x.corrections & 1023) == 0)
						std::fprintf(stderr, "[ajustes-juego] t=%.1f %s: el juego tenía %s, impuesto %s%s (vez %u)\n", t, x.name.c_str(), was.c_str(),
						             x.value.c_str(), w && Matches(x) ? "" : " FALLO", x.corrections);
				}
			}
		}
		first = false;
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
}

} // namespace

void SetTargets(const std::string& spec) {
	auto            v = Parse(spec);
	std::lock_guard lock(g_mutex);
	g_targets = std::move(v);
	std::fprintf(stderr, "[ajustes-juego] valores nuevos del menú: %s\n", spec.c_str());
}

void OnModuleLoaded(const char* name, uint64_t base) {
	if (name == nullptr || std::strcmp(name, "eboot.bin") != 0) return;
	const char* spec = std::getenv("KYTY_GAME_SETTINGS");
	if (spec == nullptr || *spec == 0 || g_started.exchange(true)) return;
	{
		std::lock_guard lock(g_mutex);
		g_targets = Parse(spec);
	}
	g_base = base;
	std::thread(Loop).detach();
}

} // namespace Kernel::GameSettingsGuard
