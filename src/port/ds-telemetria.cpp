// (telemetria1) See ds-telemetria.h.
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "port/ds-telemetria.h"

#if defined(KYTY_DS_PORT)
#include "port/ds-online.h"
#include "port/ds-settings.h"
#endif

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace Port::Telemetria {

namespace fs = std::filesystem;

namespace {

// ---- a tiny JSON writer (the summary is flat: numbers, strings, a few arrays) --------------------------------------
std::string Esc(const std::string& in, size_t max = 160) {
	std::string s = in.size() > max ? in.substr(0, max) : in;
	std::string out;
	out.reserve(s.size() + 2);
	out += '"';
	for (unsigned char c: s) {
		if (c == '"') out += "\\\"";
		else if (c == '\\') out += "\\\\";
		else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); out += b; }
		else out += static_cast<char>(c);
	}
	out += '"';
	return out;
}
struct Obj {
	std::string body;
	void Key(const char* k) { body += body.empty() ? "" : ","; body += Esc(k); body += ':'; }
	void Str(const char* k, const std::string& v) { Key(k); body += Esc(v); }
	void Int(const char* k, long long v) { Key(k); body += std::to_string(v); }
	void Num(const char* k, double v, int dec = 2) {
		Key(k);
		if (!std::isfinite(v)) { body += "null"; return; }
		char b[64];
		std::snprintf(b, sizeof(b), "%.*f", dec, v);
		body += b;
	}
	void Bool(const char* k, bool v) { Key(k); body += v ? "true" : "false"; }
	void Null(const char* k) { Key(k); body += "null"; }
	void Raw(const char* k, const std::string& json) { Key(k); body += json.empty() ? "null" : json; }
	[[nodiscard]] std::string Done() const { return "{" + body + "}"; }
};

// The number right after `key` in `line` (NaN: not there).
double After(const std::string& line, const char* key, size_t from = 0) {
	const auto at = line.find(key, from);
	if (at == std::string::npos) return NAN;
	const char* p = line.c_str() + at + std::strlen(key);
	while (*p == ' ') p++;
	char*        e = nullptr;
	const double v = std::strtod(p, &e);
	return e == p ? NAN : v;
}
// The number right before `key` ("... 300 fotogramas": Before(line, " fotogramas")).
double Before(const std::string& line, const char* key) {
	const auto at = line.find(key);
	if (at == std::string::npos || at == 0) return NAN;
	size_t b = at;
	while (b > 0 && (std::isdigit(static_cast<unsigned char>(line[b - 1])) || line[b - 1] == '.')) b--;
	if (b == at) return NAN;
	return std::strtod(line.c_str() + b, nullptr);
}
bool Starts(const std::string& line, const char* p) { return line.compare(0, std::strlen(p), p) == 0; }
std::string Quoted(const std::string& line, size_t* at) { // the next "..." from *at
	const auto a = line.find('"', *at);
	if (a == std::string::npos) { *at = std::string::npos; return {}; }
	const auto b = line.find('"', a + 1);
	if (b == std::string::npos) { *at = std::string::npos; return {}; }
	*at = b + 1;
	return line.substr(a + 1, b - a - 1);
}

// How the game ended -> a short reason.
std::string Reason(const std::string& how, bool crash_in_log, bool frames) {
	std::string r;
	if (crash_in_log || how.empty() || how.find("con error") != std::string::npos) r = "fallo";
	else if (how.find("F1 > Cerrar") != std::string::npos) r = "vuelta_lanzador";
	else if (how.find("reinicio") != std::string::npos) r = "reinicio";
	else r = "normal";
	if (r == "fallo" && !frames) r = "fallo_arranque";
	return r;
}

// (telemetria2) The same figures for a part of the session: a phase (the load, the first seconds in the world, the
// play), a zone, the multiplayer time. Fed by the lines read while that part was the current one.
constexpr int      kTironN          = 8;
const char* const  kTiron[kTironN]  = {"tablas", "pipelines", "programas", "subidas", "esperas_gpu", "imagenes", "carga/juego", "otros"};
struct Part {
	long long          fps_lines = 0, frames = 0, over17 = 0, over25 = 0;
	double             ms = 0, max = 0;
	std::vector<float> slow;
	long long          tiron_lines = 0, tiron_cat[kTironN] = {};
	long long          page_reads = 0, page_windows = 0, ram_lines = 0;
};
// slow_min: the log's hitch threshold (the shortest SLOW Frame of the session; NaN: none).
std::string PartJson(Part p, double slow_min, bool full) {
	Obj f;
	f.Num("segundos", p.ms / 1000.0, 0);
	f.Int("fotogramas", p.frames);
	const double mean = p.frames > 0 ? p.ms / static_cast<double>(p.frames) : NAN;
	f.Num("fps_medio", std::isfinite(mean) ? 1000.0 / mean : NAN, 1);
	if (full) f.Num("frametime_medio_ms", mean, 2);
	f.Num("frametime_max_ms", p.max, 1);
	std::sort(p.slow.begin(), p.slow.end(), std::greater<>());
	long long n33 = 0, n50 = 0, n100 = 0;
	for (float s: p.slow) { n33 += s > 33.4f; n50 += s > 50.0f; n100 += s > 100.0f; }
	const bool has33 = std::isfinite(slow_min) && slow_min <= 33.4;
	if (full) {
		const auto tail = [&](double frac) -> double {
			if (p.frames <= 0) return NAN;
			const auto k = static_cast<size_t>(std::max<long long>(1, static_cast<long long>(std::ceil(static_cast<double>(p.frames) * frac))));
			return k <= p.slow.size() ? static_cast<double>(p.slow[k - 1]) : NAN;
		};
		const double p99 = tail(0.01);
		f.Num("frametime_p99_ms", p99, 1);
		f.Num("fps_p1", std::isfinite(p99) ? 1000.0 / p99 : NAN, 1);
		f.Num("pct_mas_17ms", p.frames > 0 ? 100.0 * static_cast<double>(p.over17) / static_cast<double>(p.frames) : NAN, 3);
	}
	f.Num("pct_mas_25ms", p.frames > 0 ? 100.0 * static_cast<double>(p.over25) / static_cast<double>(p.frames) : NAN, 3);
	f.Num("pct_mas_33ms", p.frames > 0 && has33 ? 100.0 * static_cast<double>(n33) / static_cast<double>(p.frames) : NAN, 3);
	f.Int("tirones", static_cast<long long>(p.slow.size())); // every SLOW Frame (over the threshold, 25 ms)
	f.Int("mas_33ms", n33);
	f.Int("mas_50ms", n50);
	f.Int("mas_100ms", n100);
	if (full) {
		Obj t;
		t.Int("ventanas_5s", p.tiron_lines);
		for (int k = 0; k < kTironN; k++) t.Int(kTiron[k], p.tiron_cat[k]);
		f.Raw("tirones_por_tipo", t.Done());
	}
	f.Int("lecturas_paginacion", p.page_reads);
	if (full) {
		f.Int("ventanas_10s_con_paginacion", p.page_windows);
		f.Int("ventanas_10s", p.ram_lines);
	}
	return f.Done();
}

// "Bol11" (the game's activity: Boletaria, 1-1) -> "1-1"; the world's name from its prefix where the logs showed it
// (Bol: the m02 map, Ltra: the m04 map). Empty: not an area's activity (Bol111: one of its steps).
bool AreaActivity(const std::string& id, std::string* stage, std::string* name) {
	size_t a = 0;
	while (a < id.size() && std::isalpha(static_cast<unsigned char>(id[a]))) a++;
	if (a == 0 || a > 8 || id.size() != a + 2 || !std::isdigit(static_cast<unsigned char>(id[a])) || !std::isdigit(static_cast<unsigned char>(id[a + 1])))
		return false;
	*stage = std::string(1, id[a]) + "-" + id[a + 1];
	const std::string prefix = id.substr(0, a);
	const std::string world  = prefix == "Bol" ? "Boletaria" : prefix == "Ltra" ? "Latria" : prefix;
	*name = world + " " + *stage;
	return true;
}

} // namespace

std::string SummaryFromLog(std::istream& in, const SessionInfo& info) {
	// [fps]
	long long fps_lines = 0, frames = 0, over17 = 0, over25 = 0;
	double    frame_ms_sum = 0, frame_max = 0;
	// SLOW Frame (every frame over the hitch threshold, exact)
	std::vector<float> slow;
	long long          slow_compile = 0;
	double             slow_compile_ms = 0;
	// [pace] on screen
	std::vector<double> pace_p99;
	// [tiron1]
	long long          tiron_frames = 0, tiron_over25 = 0, tiron_lines = 0;
	long long          tiron_cat[kTironN] = {};
	// [ram]
	double    ram_avail_min = NAN, ram_total = NAN, ram_compress_max = 0, ram_emu_max = 0;
	long long ram_lines = 0, page_reads = 0, page_windows = 0;
	// VRAM
	double    vram_proc_max = 0, vram_budget_min = NAN, vram_used_max = 0, vram_emu_max = 0, vram_evicted_mib = 0, vram_budget_vram = NAN;
	long long vram_evicted = 0;
	// PC / GPU / settings from the log
	std::string gpu_name, gpu_vendor, gpu_device, gpu_driver, vulkan, pc_line_gpu, pc_line_cpu;
	double      vram_total_mb = NAN;
	int         game_threads = 0;
	bool        low_ram_profile = false;
	std::string out_res, res3d, upscaler, swapchain;
	// pipelines
	long long warm_done = -1, warm_total = -1, warm_game_first = -1, async_skipped = 0, cache_g = -1, cache_c = -1;
	double    bind_wait_max = 0, bind_ready = NAN;
	// (gpu-salud) the game's real version ("[port] version del juego (juego): ..."), the driver's allocation failures
	// ("[gpu-salud] ... en total N fallos (M en VRAM, K MiB pedidos)") and a lost device ("Device fault", DEVICE_LOST).
	std::string game_version, game_version_state, game_region;
	long long   gpu_alloc_fail = 0, gpu_alloc_fail_vram = 0, gpu_alloc_fail_mib = 0;
	bool        gpu_lost = false;
	// zones and the end
	std::vector<std::string> zones;
	bool                     crash = false, world = false;
	// (telemetria2) The phases: 0 the load (up to the first world), 1 the start in the world (its first 30 s of frames,
	// longer while the background shader compilation still takes over a core, at most 3 min), 2 the play.
	Part   phase[3];
	int    cur_phase    = 0;
	double world_ms     = 0;
	double bg_shaders   = 0; // [cpu-hilos] "shaders de fondo", ms of CPU per second (the last line)
	const auto advance_phase = [&] {
		if (cur_phase == 1 && ((world_ms >= 30000.0 && bg_shaders < 1000.0) || world_ms >= 180000.0)) cur_phase = 2;
	};
	// Zones: the map ("Scene: m02_00_00_00", printed when the game loads another map) and its area (the game's activity,
	// "UDS: event DsActivityStart {activityId="Bol11" ...}": Boletaria 1-1; the world one plays in, a host's too).
	struct Zone {
		std::string map, stage, name;
		long long   visits = 0;
		Part        part;
	};
	std::vector<Zone>                  zone_list;
	std::map<std::string, std::string> map_stage, map_name; // a map's last area (a map entered again: no new activity)
	std::vector<std::string>           route;               // the zones in order (consecutive repeats once)
	std::string                        cur_map;
	int                                cur_zone = -1;
	std::string crash_what, crash_code, crash_module, crash_offset, crash_thread, crash_map, crash_zone; // (fallo-tele)
	const auto enter_zone = [&](const std::string& map, const std::string& stage, const std::string& name) {
		int found = -1;
		for (size_t k = 0; k < zone_list.size(); k++)
			if (zone_list[k].map == map && zone_list[k].stage == stage) found = static_cast<int>(k);
		if (found < 0) {
			if (zone_list.size() >= 32) { cur_zone = -1; return; }
			zone_list.push_back({map, stage, name, 0, {}});
			found = static_cast<int>(zone_list.size()) - 1;
		}
		if (found != cur_zone) {
			zone_list[found].visits++;
			const std::string key = stage.empty() ? map : map + " " + stage;
			if ((route.empty() || route.back() != key) && route.size() < 48) route.push_back(key);
		}
		cur_zone = found;
	};
	// Multiplayer (the port's own online: co-op and duels): a session from its first connection with another player
	// ("Online: signaling: conexion N con ...") to the end of the game's P2P sockets or of the connections. Nothing of the
	// other players (names, accounts) is kept: only how many sessions, how long, the role and the kind.
	std::set<long long> conns, p2p;
	bool                mp_on = false, pending_duel = false, pending_guest = false, last_invite_duel = false;
	long long           mp_coop = 0, mp_duel = 0, mp_guest = 0, mp_host = 0;
	// (ping1) "[online] ping con <name>: N ms (variacion J ms, perdida L %, ...)" every 30 s per session player: the
	// figures only (no name)
	long long ping_n = 0, ping_direct = 0;
	double    ping_sum = 0, ping_max = 0, ping_jit_sum = 0, ping_loss_sum = 0, ping_loss_max = 0;
	double              mp_ms_coop = 0, mp_ms_duel = 0;
	bool                mp_cur_duel = false;
	Part                mp;
	const auto mp_update = [&] {
		const bool on = !conns.empty();
		if (on && !mp_on) {
			mp_cur_duel = pending_duel;
			(mp_cur_duel ? mp_duel : mp_coop)++;
			(pending_guest ? mp_guest : mp_host)++;
		}
		mp_on = on;
	};
	// Every part a line counts for: the total's own figures stay as they were (v1).
	const auto each = [&](auto&& fn) {
		fn(phase[cur_phase]);
		if (cur_zone >= 0) fn(zone_list[static_cast<size_t>(cur_zone)].part);
		if (mp_on) fn(mp);
	};
	std::string              line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty()) continue;
		// "[tsc N] SLOW Frame 46.4 ms ..."
		if (line[0] == '[' && line.compare(0, 5, "[tsc ") == 0) {
			const auto sf = line.find("] SLOW Frame ");
			if (sf != std::string::npos) {
				const double ms = std::strtod(line.c_str() + sf + 13, nullptr);
				if (ms > 0) {
					slow.push_back(static_cast<float>(ms));
					each([&](Part& p) { p.slow.push_back(static_cast<float>(ms)); });
				}
				const double c = After(line, " compile=");
				if (c > 0) { slow_compile++; slow_compile_ms += c; }
			}
			continue;
		}
		if (Starts(line, "[fps] ")) {
			const double n = After(line, "[fps] "), mean = After(line, "mean "), mx = After(line, ", max ");
			if (std::isfinite(n) && std::isfinite(mean) && n > 0) {
				fps_lines++;
				frames += static_cast<long long>(n);
				frame_ms_sum += n * mean;
				if (std::isfinite(mx)) frame_max = std::max(frame_max, mx);
				const double a = After(line, "over 17 ms: "), b = After(line, "over 25 ms: ");
				if (std::isfinite(a)) over17 += static_cast<long long>(a);
				if (std::isfinite(b)) over25 += static_cast<long long>(b);
				each([&](Part& p) {
					p.fps_lines++;
					p.frames += static_cast<long long>(n);
					p.ms += n * mean;
					if (std::isfinite(mx)) p.max = std::max(p.max, mx);
					if (std::isfinite(a)) p.over17 += static_cast<long long>(a);
					if (std::isfinite(b)) p.over25 += static_cast<long long>(b);
				});
				if (mp_on) (mp_cur_duel ? mp_ms_duel : mp_ms_coop) += n * mean;
				if (cur_phase == 1) {
					world_ms += n * mean;
					advance_phase();
				}
			}
		} else if (Starts(line, "[pace] on screen:")) {
			const double v = After(line, " p99 ");
			if (std::isfinite(v) && pace_p99.size() < 100000) pace_p99.push_back(v);
		} else if (Starts(line, "[tiron1] ") && line.find(" fotogramas") != std::string::npos) {
			tiron_lines++;
			const double f = Before(line, " fotogramas"), o = After(line, "fotogramas, ");
			if (std::isfinite(f)) tiron_frames += static_cast<long long>(f);
			if (std::isfinite(o)) tiron_over25 += static_cast<long long>(o);
			const auto from = line.find("%):");
			const auto to   = line.find('|');
			if (from != std::string::npos) {
				const std::string part = line.substr(from, to == std::string::npos ? std::string::npos : to - from);
				for (int k = 0; k < kTironN; k++) {
					const double v = After(part, (std::string(" ") + kTiron[k] + " ").c_str());
					if (std::isfinite(v)) {
						tiron_cat[k] += static_cast<long long>(v);
						each([&](Part& p) { p.tiron_cat[k] += static_cast<long long>(v); });
					}
				}
			}
			each([&](Part& p) { p.tiron_lines++; });
		} else if (Starts(line, "[ram] ") && line.find("disponible ") != std::string::npos) {
			ram_lines++;
			const double a = After(line, "disponible "), t = After(line, " de ", line.find("disponible "));
			if (std::isfinite(a)) ram_avail_min = std::isfinite(ram_avail_min) ? std::min(ram_avail_min, a) : a;
			if (std::isfinite(t)) ram_total = t;
			const double pr = After(line, "lecturas de disco por paginacion ");
			if (std::isfinite(pr)) { page_reads += static_cast<long long>(pr); if (pr > 0) page_windows++; }
			each([&](Part& p) {
				p.ram_lines++;
				if (std::isfinite(pr)) { p.page_reads += static_cast<long long>(pr); if (pr > 0) p.page_windows++; }
			});
			const double cm = After(line, "compresion de memoria de Windows ");
			if (std::isfinite(cm)) ram_compress_max = std::max(ram_compress_max, cm);
			const double em = After(line, "emulador en RAM ");
			if (std::isfinite(em)) ram_emu_max = std::max(ram_emu_max, em);
		} else if (Starts(line, "[vram-drv] ") && line.find("proceso ") != std::string::npos) {
			const double p = After(line, "proceso "), b = After(line, "presupuesto driver ");
			if (std::isfinite(p)) vram_proc_max = std::max(vram_proc_max, p);
			if (std::isfinite(b)) vram_budget_min = std::isfinite(vram_budget_min) ? std::min(vram_budget_min, b) : b;
		} else if (Starts(line, "[vram] used ")) {
			const double u = After(line, "[vram] used "), b = After(line, "/ budget "), e = After(line, "evicted ");
			if (std::isfinite(u)) vram_used_max = std::max(vram_used_max, u);
			if (std::isfinite(b)) vram_budget_vram = b;
			if (std::isfinite(e)) {
				vram_evicted = static_cast<long long>(e);
				const double m = After(line, "(", line.find("evicted "));
				if (std::isfinite(m)) vram_evicted_mib = m;
			}
		} else if (Starts(line, "[vram-emu] ")) {
			const double v = After(line, "imagenes y otros de VRAM ");
			if (std::isfinite(v)) vram_emu_max = std::max(vram_emu_max, v);
		} else if (Starts(line, "[port] PC: ")) { // "[port] PC: <gpu> (15977 MB), <cpu>, 64 GB RAM (16 GB profile)"
			const auto mb = line.find(" MB), ");
			const auto op = mb == std::string::npos ? std::string::npos : line.rfind('(', mb);
			if (op != std::string::npos) {
				pc_line_gpu   = line.substr(11, op > 11 ? op - 11 - 1 : 0);
				vram_total_mb = std::strtod(line.c_str() + op + 1, nullptr);
				const auto cpu_end = line.rfind(", ");
				if (cpu_end != std::string::npos && cpu_end > mb + 6) pc_line_cpu = line.substr(mb + 6, cpu_end - mb - 6);
			}
			if (line.find("profile)") != std::string::npos) low_ram_profile = true;
		} else if (Starts(line, "[p7] GPU: ")) { // [p7] GPU: NVIDIA (vendor 0x10de, device 0x2c02) "NAME", driver "NVIDIA" "617.42" (...), Vulkan 1.4.351
			const auto v = line.find("vendor ");
			if (v != std::string::npos) gpu_vendor = line.substr(v + 7, line.find_first_of(",) ", v + 7) - v - 7);
			const auto d = line.find("device ");
			if (d != std::string::npos) gpu_device = line.substr(d + 7, line.find_first_of(",) ", d + 7) - d - 7);
			size_t at = line.find(')');
			if (at != std::string::npos) gpu_name = Quoted(line, &at);
			if (const auto dr = line.find("driver ", at == std::string::npos ? 0 : at); dr != std::string::npos) {
				size_t q = dr;
				const std::string a = Quoted(line, &q);
				const std::string b = q != std::string::npos ? Quoted(line, &q) : std::string();
				gpu_driver = b.empty() ? a : a + " " + b;
			}
			if (const auto vk = line.find("Vulkan "); vk != std::string::npos) vulkan = line.substr(vk + 7, 16);
		} else if (Starts(line, "[cpu5] topologia: ")) {
			const double h = After(line, "[cpu5] topologia: ");
			if (std::isfinite(h)) game_threads = static_cast<int>(h);
		} else if (Starts(line, "Resolution: output ")) { // Resolution: output 1920x1080 (launcher), 3D 1280x720, upscaler fsr4-calidad, swapchain 2560x1440; ...
			const auto word = [&](const char* key) {
				const auto at = line.find(key);
				if (at == std::string::npos) return std::string();
				const auto b = at + std::strlen(key);
				return line.substr(b, std::min<size_t>(line.find_first_of(" ,;(", b) - b, 40));
			};
			out_res   = word("output ");
			res3d     = word("3D ");
			upscaler  = word("upscaler ");
			swapchain = word("swapchain ");
		} else if (Starts(line, "Scene: ")) {
			std::string z = line.substr(7, 24);
			z.erase(std::remove_if(z.begin(), z.end(), [](char c) { return !(std::isalnum(static_cast<unsigned char>(c)) || c == '_'); }), z.end());
			if (!z.empty() && std::find(zones.begin(), zones.end(), z) == zones.end() && zones.size() < 24) zones.push_back(z);
			if (!z.empty()) {
				cur_map = z;
				enter_zone(z, map_stage[z], map_name[z]);
			}
		} else if (Starts(line, "UDS: event DsActivityStart ")) {
			size_t      at = line.find("activityId=");
			const std::string id = at == std::string::npos ? std::string() : Quoted(line, &at);
			size_t      zt = line.find("zoneId=");
			std::string zm = zt == std::string::npos ? std::string() : Quoted(line, &zt);
			std::string stage, name;
			if (AreaActivity(id, &stage, &name)) {
				zm.erase(std::remove_if(zm.begin(), zm.end(), [](char c) { return !(std::isalnum(static_cast<unsigned char>(c)) || c == '_'); }), zm.end());
				const std::string map = !zm.empty() ? zm.substr(0, 24) : cur_map;
				if (!map.empty()) {
					map_stage[map] = stage;
					map_name[map]  = name;
					if (map == cur_map) {
						// The map's zone entered before its activity came (a few seconds): it is this area's.
						if (cur_zone >= 0 && zone_list[static_cast<size_t>(cur_zone)].stage.empty() && zone_list[static_cast<size_t>(cur_zone)].map == map &&
						    std::none_of(zone_list.begin(), zone_list.end(), [&](const Zone& zz) { return zz.map == map && zz.stage == stage; })) {
							auto& zz = zone_list[static_cast<size_t>(cur_zone)];
							zz.stage = stage;
							zz.name  = name;
							if (!route.empty() && route.back() == map) route.back() = map + " " + stage;
						} else {
							enter_zone(map, stage, name);
						}
					}
				}
			}
		} else if (Starts(line, "Online: signaling: conexion ")) {
			const double c = After(line, "Online: signaling: conexion ");
			if (std::isfinite(c)) {
				if (line.find(" cerrada") != std::string::npos) conns.erase(static_cast<long long>(c));
				else if (line.find(" con ") != std::string::npos && conns.size() < 64) conns.insert(static_cast<long long>(c));
				mp_update();
			}
		} else if (Starts(line, "[invocar] socket P2P del juego ")) {
			const double fd = After(line, " fd ");
			if (std::isfinite(fd)) {
				if (line.find(" abierto") != std::string::npos) p2p.insert(static_cast<long long>(fd));
				else if (line.find(" cerrado") != std::string::npos) {
					p2p.erase(static_cast<long long>(fd));
					if (p2p.empty()) conns.clear(); // the game closed its P2P sockets: the session is over
				}
				mp_update();
			}
		} else if (Starts(line, "[invocar] ")) {
			// The kind and the role of the next session (no name kept).
			if (line.find(" te pide ayuda") != std::string::npos) {
				last_invite_duel = false;
			} else if (line.find("] respondes SI") != std::string::npos) {
				// Yes to a help request: to its world (a guest, co-op); to a duel: the challenger comes here (the host).
				pending_duel  = last_invite_duel;
				pending_guest = !last_invite_duel;
			} else if (line.find("cuenta atras terminada: entrando en el mundo") != std::string::npos) {
				pending_guest = true;
			} else if (line.find("] invocando a ") != std::string::npos || line.find("] tus invitados apareceran") != std::string::npos ||
			           line.find(" acepta tu invocacion") != std::string::npos || line.find("] esperando la senal invisible de") != std::string::npos) {
				pending_guest = false;
				pending_duel  = false;
			} else if (line.find("] volver a tu mundo") != std::string::npos || line.find("] despedir a los invitados") != std::string::npos) {
				conns.clear();
				mp_update();
			}
		} else if (Starts(line, "[online] ping con ") && line.find(" ms (variacion ") != std::string::npos) { // (ping1)
			const double ms = After(line, ": "), j = After(line, "(variacion "), l = After(line, "perdida ");
			if (std::isfinite(ms)) {
				ping_n++;
				ping_sum += ms;
				ping_max = std::max(ping_max, ms);
				if (std::isfinite(j)) ping_jit_sum += j;
				if (std::isfinite(l)) ping_loss_sum += l, ping_loss_max = std::max(ping_loss_max, l);
				if (line.find("directo por el relay") != std::string::npos) ping_direct++;
			}
		} else if (Starts(line, "[duelo] ")) {
			if (line.find("] entrando en el mundo de") != std::string::npos) { pending_duel = true; pending_guest = true; }
			else if (line.find("] esperando la senal roja de") != std::string::npos) { pending_duel = true; pending_guest = false; }
			else if (line.find(" acepta tu duelo") != std::string::npos) pending_duel = true;
			else if (line.find(" te desafia a un duelo") != std::string::npos) last_invite_duel = true;
		} else if (Starts(line, "[cpu-hilos] ")) {
			const double b = After(line, "shaders de fondo ");
			if (std::isfinite(b)) {
				bg_shaders = b;
				advance_phase();
			}
		} else if (Starts(line, "World: the first world loaded")) {
			world = true;
			if (cur_phase == 0) cur_phase = 1;
		} else if (Starts(line, "Pipeline warmup: compiled ")) {
			warm_done       = static_cast<long long>(After(line, "compiled "));
			warm_total      = static_cast<long long>(After(line, " of "));
			const double gf = Before(line, " the game made first");
			if (std::isfinite(gf)) warm_game_first = static_cast<long long>(gf);
		} else if (Starts(line, "Async draw pipelines: ") && line.find(" draws skipped") != std::string::npos) {
			const double n = After(line, "Async draw pipelines: ");
			if (std::isfinite(n)) async_skipped = std::max(async_skipped, static_cast<long long>(n));
		} else if (Starts(line, "[drv-pipe] ")) {
			const double g = After(line, "pipelines en la cache "), c = After(line, "graficos + ");
			if (std::isfinite(g)) cache_g = static_cast<long long>(g);
			if (std::isfinite(c)) cache_c = static_cast<long long>(c);
		} else if (Starts(line, "[bind] normal: ")) {
			const double w = After(line, "espera de pipelines "), r = After(line, "pipeline listo ");
			if (std::isfinite(w)) bind_wait_max = std::max(bind_wait_max, w);
			if (std::isfinite(r)) bind_ready = r;
		} else if (Starts(line, "[port] version del juego (")) { // (gpu-salud) "... (juego): 01.007.000 (esperada 01.007.000) ok; titulo PPSA01341, region Europa (EP), de ..."
			const auto c = line.find("): ");
			if (c != std::string::npos) {
				const auto sp = line.find(' ', c + 3);
				game_version  = line.substr(c + 3, sp == std::string::npos ? 24 : std::min<size_t>(sp - c - 3, 24));
				const auto pe = line.find(") ", sp == std::string::npos ? c : sp);
				if (pe != std::string::npos) game_version_state = line.substr(pe + 2, std::min<size_t>(line.find(';', pe) - pe - 2, 16));
				const auto rg = line.find("region ");
				if (rg != std::string::npos) game_region = line.substr(rg + 7, std::min<size_t>(line.find_first_of(",", rg + 7) - rg - 7, 24));
			}
		} else if (Starts(line, "[gpu-salud] vkAllocateMemory FALLO")) {
			const double n = After(line, "en total "), v = After(line, "fallos ("), m = After(line, "en VRAM, ");
			if (std::isfinite(n)) gpu_alloc_fail = std::max(gpu_alloc_fail, static_cast<long long>(n));
			if (std::isfinite(v)) gpu_alloc_fail_vram = std::max(gpu_alloc_fail_vram, static_cast<long long>(v));
			if (std::isfinite(m)) gpu_alloc_fail_mib = std::max(gpu_alloc_fail_mib, static_cast<long long>(m));
		} else if (Starts(line, "Device fault") || line.find("VK_ERROR_DEVICE_LOST") != std::string::npos) {
			gpu_lost = true;
		} else if (line.find("[port] crash:") != std::string::npos || line.find("--- Fatal Error ---") != std::string::npos) {
			if (!crash) { // (fallo-tele) the first one: where the game was then
				crash_map  = cur_map;
				crash_zone = cur_zone >= 0 ? zone_list[static_cast<size_t>(cur_zone)].name : std::string();
				if (const size_t c = line.find("[port] crash: "); c != std::string::npos) {
					const size_t b = c + 14, e = line.find(": exception", b);
					crash_what     = line.substr(b, std::min<size_t>(e == std::string::npos ? 60 : e - b, 60));
				} else {
					crash_what = "Fatal Error";
				}
			}
			crash = true;
		} else if (const size_t ft = line.find("[fallo-tele] "); ft != std::string::npos && crash_code.empty()) {
			const auto field = [&](const char* k) {
				const size_t b = line.find(k, ft);
				if (b == std::string::npos) return std::string();
				const size_t s0 = b + std::strlen(k), e = line.find_first_of(" ;", s0);
				return line.substr(s0, std::min<size_t>(e == std::string::npos ? line.size() - s0 : e - s0, 64));
			};
			crash_code   = field("codigo=");
			if (const size_t mb = line.find("modulo=", ft), me = line.find(" offset=", ft); mb != std::string::npos && me != std::string::npos && me > mb + 7)
				crash_module = line.substr(mb + 7, std::min<size_t>(me - mb - 7, 64)); // (a file name can have spaces)
			crash_offset = field("offset=");
			const size_t h = line.find("hilo=", ft);
			if (h != std::string::npos) crash_thread = line.substr(h + 5, std::min<size_t>(line.find(';', h) == std::string::npos ? 64 : line.find(';', h) - h - 5, 64));
		}
	}

	Obj o;
	o.Int("v", 2);
	o.Str("id", info.id);
	o.Str("version", info.version);
	o.Str("juego", "PPSA01341 " + (game_version.empty() ? std::string("01.007.000") : game_version)); // (gpu-salud) la real si el log la dice
	o.Str("juego_version_estado", game_version_state.empty() ? std::string("sin dato") : game_version_state);
	o.Str("juego_region", game_region);
	o.Str("motivo", Reason(info.how, crash, frames > 0));
	o.Str("motivo_texto", info.how.empty() ? std::string("el proceso termino sin cerrarse (fallo, error fatal o cerrado desde fuera)") : info.how);
	o.Bool("llego_al_mundo", world);
	o.Int("duracion_s", info.end_epoch > info.start_epoch && info.start_epoch > 0 ? info.end_epoch - info.start_epoch : 0);
	o.Num("segundos_con_fotogramas", frame_ms_sum / 1000.0, 0);
	{
		Obj c;
		c.Str("modelo", !info.cpu_model.empty() ? info.cpu_model : pc_line_cpu);
		c.Int("hilos", info.cpu_threads);
		c.Int("hilos_del_juego", game_threads);
		o.Raw("cpu", c.Done());
	}
	{
		Obj g;
		g.Str("nombre", !gpu_name.empty() ? gpu_name : pc_line_gpu);
		g.Str("vendor", gpu_vendor);
		g.Str("device", gpu_device);
		g.Str("driver", gpu_driver);
		g.Str("vulkan", vulkan);
		if (std::isfinite(vram_total_mb)) g.Num("vram_total_mib", vram_total_mb, 0); else g.Null("vram_total_mib");
		{ // (gpu-salud) memoria que el driver no dio y dispositivo perdido
			Obj h;
			h.Int("fallos_asignacion", gpu_alloc_fail);
			h.Int("fallos_asignacion_vram", gpu_alloc_fail_vram);
			h.Int("fallos_asignacion_mib", gpu_alloc_fail_mib);
			h.Bool("dispositivo_perdido", gpu_lost);
			g.Raw("salud", h.Done());
		}
		o.Raw("gpu", g.Done());
	}
	{
		Obj r;
		r.Int("total_mib", info.ram_total_mib);
		if (std::isfinite(ram_total)) r.Num("total_visto_por_el_juego_mib", ram_total, 0); else r.Null("total_visto_por_el_juego_mib");
		if (std::isfinite(ram_avail_min)) r.Num("disponible_min_mib", ram_avail_min, 0); else r.Null("disponible_min_mib");
		r.Num("emulador_max_mib", ram_emu_max, 0);
		r.Num("compresion_windows_max_mib", ram_compress_max, 0);
		r.Int("lecturas_paginacion", page_reads);
		r.Int("ventanas_10s_con_paginacion", page_windows);
		r.Int("ventanas_10s", ram_lines);
		r.Bool("pagino", phase[2].page_reads > 0); // (v2) only the play: the load's and the start's reads are in "fases"
		r.Bool("pagino_en_total", page_reads > 0);
		r.Bool("perfil_poca_ram", low_ram_profile);
		o.Raw("ram", r.Done());
	}
	{
		Obj v;
		v.Num("proceso_pico_mib", vram_proc_max, 0);
		if (std::isfinite(vram_budget_min)) v.Num("presupuesto_driver_min_mib", vram_budget_min, 0); else v.Null("presupuesto_driver_min_mib");
		v.Num("usada_pico_mib", vram_used_max, 0);
		if (std::isfinite(vram_budget_vram)) v.Num("presupuesto_mib", vram_budget_vram, 0); else v.Null("presupuesto_mib");
		v.Int("expulsiones", vram_evicted);
		v.Num("expulsado_mib", vram_evicted_mib, 0);
		v.Num("emulador_pico_mib", vram_emu_max, 0);
		o.Raw("vram", v.Done());
	}
	{
		Obj p;
		p.Str("salida", out_res);
		p.Str("render_3d", res3d);
		p.Str("reescalador", upscaler);
		p.Str("swapchain", swapchain);
		o.Raw("pantalla", p.Done());
	}
	o.Raw("ajustes", info.settings_json);
	{
		Obj f;
		f.Int("fotogramas", frames);
		f.Int("segundos_medidos", fps_lines);
		const double mean_ms = frames > 0 ? frame_ms_sum / static_cast<double>(frames) : NAN;
		if (frames > 0) f.Num("fps_medio", 1000.0 / mean_ms, 1); else f.Null("fps_medio");
		f.Num("frametime_medio_ms", mean_ms, 2);
		f.Num("frametime_max_ms", frame_max, 1);
		// The exact slow tail: every frame over the hitch threshold is a SLOW Frame line.
		std::sort(slow.begin(), slow.end(), std::greater<>());
		const double slow_min = slow.empty() ? NAN : slow.back();
		const auto   tail     = [&](double frac) -> double {
            if (frames <= 0) return NAN;
            const auto k = static_cast<size_t>(std::max<long long>(1, static_cast<long long>(std::ceil(static_cast<double>(frames) * frac))));
            return k <= slow.size() ? static_cast<double>(slow[k - 1]) : NAN; // NaN: under the threshold (not in the log)
		};
		const double p99 = tail(0.01), p999 = tail(0.001);
		f.Num("frametime_p99_ms", p99, 1);
		f.Num("frametime_p999_ms", p999, 1);
		f.Num("fps_p1", std::isfinite(p99) ? 1000.0 / p99 : NAN, 1);   // "1% low" = 1000 / p99 frame time (null: p99 under the threshold)
		f.Num("fps_p01", std::isfinite(p999) ? 1000.0 / p999 : NAN, 1); // "0.1% low"
		f.Num("umbral_tirones_ms", slow_min, 1);
		f.Int("tirones_registrados", static_cast<long long>(slow.size()));
		long long n33 = 0, n50 = 0, n100 = 0;
		for (float s: slow) { n33 += s > 33.4f; n50 += s > 50.0f; n100 += s > 100.0f; }
		f.Num("pct_mas_25ms", frames > 0 ? 100.0 * static_cast<double>(over25) / static_cast<double>(frames) : NAN, 3);
		f.Num("pct_mas_17ms", frames > 0 ? 100.0 * static_cast<double>(over17) / static_cast<double>(frames) : NAN, 3);
		f.Num("pct_mas_33ms", frames > 0 && std::isfinite(slow_min) && slow_min <= 33.4 ? 100.0 * static_cast<double>(n33) / static_cast<double>(frames) : NAN, 3);
		f.Int("mas_50ms", n50);
		f.Int("mas_100ms", n100);
		if (!pace_p99.empty()) {
			std::vector<double> s = pace_p99;
			std::nth_element(s.begin(), s.begin() + static_cast<long>(s.size() / 2), s.end());
			f.Num("pace_p99_mediana_ms", s[s.size() / 2], 2);
			f.Num("pace_p99_max_ms", *std::max_element(pace_p99.begin(), pace_p99.end()), 2);
		}
		o.Raw("fps", f.Done());
	}
	{
		Obj t;
		t.Int("ventanas_5s", tiron_lines);
		t.Int("fotogramas", tiron_frames);
		t.Int("mas_25ms", tiron_over25);
		for (int k = 0; k < kTironN; k++) t.Int(kTiron[k], tiron_cat[k]);
		o.Raw("tiron1", t.Done());
	}
	{
		Obj p;
		p.Int("warmup_compilados", warm_done);
		p.Int("warmup_total", warm_total);
		p.Int("warmup_hechos_antes_por_el_juego", warm_game_first);
		p.Int("draws_saltados_compilando_max", async_skipped);
		p.Int("cache_graficos", cache_g);
		p.Int("cache_compute", cache_c);
		p.Int("tirones_con_compilacion", slow_compile);
		p.Num("tirones_con_compilacion_ms", slow_compile_ms, 1);
		p.Num("espera_pipelines_max_ms_frame", bind_wait_max, 2);
		p.Num("pipeline_listo_pct", bind_ready, 1);
		o.Raw("pipelines", p.Done());
	}
	const double slow_threshold = slow.empty() ? NAN : static_cast<double>(*std::min_element(slow.begin(), slow.end()));
	{
		// (v2) The load (up to the first world), the start in the world (its first 30 s, longer while the background
		// shader compilation takes over a core) and the play (the rest): each with its own frames, hitches and paging.
		Obj f;
		f.Raw("carga", PartJson(phase[0], slow_threshold, true));
		f.Raw("arranque", PartJson(phase[1], slow_threshold, true));
		f.Raw("partida", PartJson(phase[2], slow_threshold, true));
		o.Raw("fases", f.Done());
	}
	{
		std::string arr = "[";
		for (size_t k = 0; k < zones.size(); k++) arr += (k ? "," : "") + Esc(zones[k]);
		arr += "]";
		o.Raw("mapas", arr); // (v1's "zonas": the maps loaded, each once)
		o.Str("ultima_zona", route.empty() ? (zones.empty() ? std::string() : zones.back()) : route.back());
		// (v2) Each zone: the map and its area (the game's activity: Boletaria 1-1...), time, frames and hitches there.
		std::string za = "[";
		for (size_t k = 0; k < zone_list.size(); k++) {
			const Zone& z = zone_list[k];
			Obj zo;
			zo.Str("mapa", z.map);
			zo.Str("tramo", z.stage);
			zo.Str("nombre", z.name);
			zo.Int("visitas", z.visits);
			std::string body = PartJson(z.part, slow_threshold, false);
			body = body.substr(1, body.size() - 2);
			za += (k ? "," : "") + zo.Done().substr(0, zo.Done().size() - 1) + "," + body + "}";
		}
		za += "]";
		o.Raw("zonas", za);
		std::string ra = "[";
		for (size_t k = 0; k < route.size(); k++) ra += (k ? "," : "") + Esc(route[k]);
		ra += "]";
		o.Raw("recorrido", ra);
	}
	{
		// (v2) Multiplayer with the port's online: sessions with another player (co-op or duel), how long, the role.
		Obj m;
		m.Bool("hubo", mp_coop + mp_duel > 0);
		m.Int("sesiones_cooperativo", mp_coop);
		m.Int("sesiones_duelo", mp_duel);
		m.Num("segundos", (mp_ms_coop + mp_ms_duel) / 1000.0, 0);
		m.Num("segundos_cooperativo", mp_ms_coop / 1000.0, 0);
		m.Num("segundos_duelo", mp_ms_duel / 1000.0, 0);
		m.Int("como_invitado", mp_guest);
		m.Int("como_anfitrion", mp_host);
		m.Bool("seguia_al_cerrar", mp_on);
		m.Raw("rendimiento", mp.frames > 0 ? PartJson(mp, slow_threshold, false) : std::string());
		if (ping_n > 0) { // (ping1) the ping with the session's players (every 30 s each; figures only)
			Obj pg;
			pg.Int("muestras", ping_n);
			pg.Int("directas", ping_direct);
			pg.Num("medio_ms", ping_sum / ping_n, 0);
			pg.Num("max_ms", ping_max, 0);
			pg.Num("variacion_media_ms", ping_jit_sum / ping_n, 1);
			pg.Num("perdida_media", ping_loss_sum / ping_n, 1);
			pg.Num("perdida_max", ping_loss_max, 0);
			m.Raw("ping", pg.Done());
		}
		o.Raw("multijugador", m.Done());
	}
	o.Bool("fallo_en_log", crash);
	if (crash) { // (fallo-tele) what failed and where: no path, no name, only the module's file name
		Obj f;
		f.Str("tipo", crash_what);
		f.Str("codigo", crash_code.empty() ? std::string("sin dato") : crash_code);
		f.Str("modulo", crash_module.empty() ? std::string("sin dato") : crash_module);
		f.Str("offset", crash_offset.empty() ? std::string("sin dato") : crash_offset);
		f.Str("hilo", crash_thread.empty() ? std::string("sin dato") : crash_thread);
		f.Str("mapa", crash_map.empty() ? std::string("sin dato") : crash_map);
		f.Str("zona", crash_zone);
		o.Raw("fallo_info", f.Done());
	}
	return o.Done();
}

bool Enabled(bool setting) {
	if (!setting) return false;
	const char* v = std::getenv("KYTY_TELEMETRIA");
	return v == nullptr || std::strcmp(v, "0") != 0;
}

#if defined(_WIN32) && defined(KYTY_DS_PORT)

namespace {

std::string Utf8(const std::wstring& w) {
	if (w.empty()) return {};
	const int   n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
	std::string s(static_cast<size_t>(n), '\0');
	WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
	return s;
}
std::wstring Wide(const std::string& s) {
	if (s.empty()) return {};
	const int    n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
	std::wstring w(static_cast<size_t>(n), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
	return w;
}
fs::path ExeFile() {
	wchar_t     buf[MAX_PATH * 4];
	const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
	return fs::path(std::wstring(buf, n));
}
fs::path Folder(const fs::path& root) { return root / L"logs" / L"telemetria"; }
unsigned long long CreationTime(HANDLE process) {
	FILETIME c {}, e {}, k {}, u {};
	if (GetProcessTimes(process, &c, &e, &k, &u) == 0) return 0;
	return (static_cast<unsigned long long>(c.dwHighDateTime) << 32) | c.dwLowDateTime;
}
long long FileTimeToEpoch(unsigned long long ft) { return ft == 0 ? 0 : static_cast<long long>(ft / 10000000ull) - 11644473600LL; }

std::map<std::string, std::string> ReadKv(const fs::path& file) {
	std::map<std::string, std::string> kv;
	std::ifstream                      in(file, std::ios::binary);
	std::string                        line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (const auto eq = line.find('='); eq != std::string::npos) kv[line.substr(0, eq)] = line.substr(eq + 1);
	}
	return kv;
}
bool WriteKv(const fs::path& file, const std::map<std::string, std::string>& kv) {
	const fs::path tmp = fs::path(file).concat(L".tmp");
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		if (!out) return false;
		for (const auto& [k, v]: kv) out << k << "=" << v << "\n";
	}
	std::error_code ec;
	fs::rename(tmp, file, ec);
	return !ec;
}

// The game process' own pending file.
std::mutex                         g_m;
fs::path                           g_file;
std::map<std::string, std::string> g_kv;
bool                               g_end_written = false;
std::atomic<bool>                  g_spawned {false};

void Spawn(const fs::path& exe, unsigned long wait_pid) {
	std::wstring command = L"\"" + exe.wstring() + L"\" --telemetria";
	if (wait_pid != 0) command += L" --esperar " + std::to_wstring(wait_pid);
	STARTUPINFOW        si {};
	PROCESS_INFORMATION pi {};
	si.cb = sizeof(si);
	if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr,
	                   exe.parent_path().c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}
}

std::vector<fs::path> Pending(const fs::path& root) {
	std::vector<fs::path> out;
	std::error_code       ec;
	for (fs::directory_iterator it(Folder(root), ec), end; !ec && it != end; it.increment(ec)) {
		const std::wstring name = it->path().filename().wstring();
		if (name.rfind(L"pendiente-", 0) == 0 && it->path().extension() == L".txt") out.push_back(it->path());
	}
	std::sort(out.begin(), out.end());
	return out;
}
void DropPending(const fs::path& root) {
	std::error_code ec;
	for (const auto& f: Pending(root)) fs::remove(f, ec);
}

// settings.ini's telemetria_rendimiento (default 1), read without LoadSettings (its side effects are the game's).
bool IniSwitch(const fs::path& root) {
	std::ifstream in(root / L"settings.ini", std::ios::binary);
	std::string   line;
	bool          on = true;
	while (std::getline(in, line)) {
		while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
		if (line.rfind("telemetria_rendimiento=", 0) == 0) {
			const std::string v = line.substr(23);
			on = !(v == "0" || v == "no" || v == "false");
		}
	}
	return on;
}

// A random id per installation (logs\telemetria\id.txt): it only groups the sessions of one PC.
std::string InstallId(const fs::path& root) {
	const fs::path file = Folder(root) / L"id.txt";
	{
		std::ifstream in(file, std::ios::binary);
		std::string   id;
		if (in && std::getline(in, id)) {
			while (!id.empty() && (id.back() == '\r' || id.back() == ' ')) id.pop_back();
			if (id.size() == 16 && std::all_of(id.begin(), id.end(), [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; })) return id;
		}
	}
	std::random_device rd;
	const unsigned long long v = (static_cast<unsigned long long>(rd()) << 32) ^ rd() ^ (static_cast<unsigned long long>(GetTickCount64()) << 20);
	char buf[32];
	std::snprintf(buf, sizeof(buf), "%016llx", v);
	std::ofstream out(file, std::ios::binary | std::ios::trunc);
	out << buf << "\n";
	return buf;
}

std::string CpuModel() {
	HKEY key = nullptr;
	if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &key) != ERROR_SUCCESS) return {};
	wchar_t buf[256] = {};
	DWORD   size = sizeof(buf) - sizeof(wchar_t), type = 0;
	std::string out;
	if (RegQueryValueExW(key, L"ProcessorNameString", nullptr, &type, reinterpret_cast<BYTE*>(buf), &size) == ERROR_SUCCESS && type == REG_SZ) {
		out = Utf8(buf);
		while (!out.empty() && out.back() == ' ') out.pop_back();
		while (!out.empty() && out.front() == ' ') out.erase(out.begin());
	}
	RegCloseKey(key);
	return out;
}

// "20261202-011758-271.out.log" -> its start time.
long long StampEpoch(const std::string& log) {
	std::string name = log;
	if (const auto s = name.find_last_of("\\/"); s != std::string::npos) name = name.substr(s + 1);
	std::tm t {};
	if (std::sscanf(name.c_str(), "%4d%2d%2d-%2d%2d%2d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min, &t.tm_sec) != 6) return 0;
	t.tm_year -= 1900;
	t.tm_mon -= 1;
	t.tm_isdst = -1;
	return static_cast<long long>(std::mktime(&t));
}
long long FileEpoch(const fs::path& file) {
	WIN32_FILE_ATTRIBUTE_DATA d {};
	if (GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &d) == 0) return 0;
	return FileTimeToEpoch((static_cast<unsigned long long>(d.ftLastWriteTime.dwHighDateTime) << 32) | d.ftLastWriteTime.dwLowDateTime);
}

} // namespace

bool IsCommand(int argc, char* argv[]) {
	for (int i = 1; i < argc; i++)
		if (std::strcmp(argv[i], "--telemetria") == 0) return true;
	return false;
}

int Main(int argc, char* argv[]) {
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
	try {
		const fs::path root = ExeFile().parent_path();
		if (!Enabled(IniSwitch(root))) {
			DropPending(root);
			return 0;
		}
		// One sender at a time (the one started at the game's end and the reopened launcher's).
		HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\DemonsSoulsPC_Telemetria");
		if (mutex == nullptr || GetLastError() == ERROR_ALREADY_EXISTS) {
			if (mutex != nullptr) CloseHandle(mutex);
			return 0;
		}
		DWORD wait_pid = 0;
		for (int i = 1; i + 1 < argc; i++)
			if (std::strcmp(argv[i], "--esperar") == 0) wait_pid = static_cast<DWORD>(std::strtoul(argv[i + 1], nullptr, 10));
		if (wait_pid != 0) {
			if (HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, wait_pid); p != nullptr) {
				WaitForSingleObject(p, 30000);
				CloseHandle(p);
			}
		}
		std::string id;
		std::string cpu_model;
		int         threads = 0;
		long long   ram_mib = 0;
		int         sent = 0;
		for (const auto& file: Pending(root)) {
			if (sent >= 8) break;
			auto kv = ReadKv(file);
			const DWORD pid = static_cast<DWORD>(std::strtoul(kv["pid"].c_str(), nullptr, 10));
			const unsigned long long ct = std::strtoull(kv["ct"].c_str(), nullptr, 10);
			// Still running (the same process: its creation time)? Ending: waited for; playing: left for later.
			if (HANDLE p = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); p != nullptr) {
				const bool same = CreationTime(p) == ct && ct != 0;
				bool       alive = same && WaitForSingleObject(p, 0) == WAIT_TIMEOUT;
				if (alive && !kv["how"].empty()) alive = WaitForSingleObject(p, 20000) == WAIT_TIMEOUT;
				CloseHandle(p);
				if (alive) continue;
			}
			std::error_code ec;
			const long long start = std::strtoll(kv["start"].c_str(), nullptr, 10);
			if (start > 0 && static_cast<long long>(std::time(nullptr)) - start > 14LL * 86400) { fs::remove(file, ec); continue; } // too old
			if (id.empty()) {
				id        = InstallId(root);
				cpu_model = CpuModel();
				SYSTEM_INFO si {};
				GetNativeSystemInfo(&si);
				threads = static_cast<int>(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
				if (threads <= 0) threads = static_cast<int>(si.dwNumberOfProcessors);
				MEMORYSTATUSEX ms {};
				ms.dwLength = sizeof(ms);
				if (GlobalMemoryStatusEx(&ms) != 0) ram_mib = static_cast<long long>(ms.ullTotalPhys >> 20);
			}
			SessionInfo info;
			info.id            = id;
			info.version       = kv["version"];
			info.how           = kv["how"];
			info.settings_json = kv["ajustes"];
			info.cpu_model     = cpu_model;
			info.cpu_threads   = threads;
			info.ram_total_mib = ram_mib;
			info.start_epoch   = start > 0 ? start : StampEpoch(kv["log"]);
			const fs::path log = fs::path(Wide(kv["log"]));
			info.end_epoch     = FileEpoch(log);
			std::string json;
			{
				std::ifstream in(log, std::ios::binary);
				std::istringstream empty;
				json = in ? SummaryFromLog(in, info) : SummaryFromLog(empty, info);
			}
			int status = 0;
			if (Port::Online::SendTelemetry(json, &status) && status == 200) {
				fs::remove(file, ec);
				sent++;
				continue;
			}
			// Not sent (no server, an error): tried again at a later start, at most 5 times.
			const int tries = std::atoi(kv["intentos"].c_str()) + 1;
			if (status == 400 || status == 413 || tries >= 5) {
				fs::remove(file, ec);
			} else {
				kv["intentos"] = std::to_string(tries);
				WriteKv(file, kv);
			}
			if (status == 0) break; // the server does not answer: the rest wait too
		}
		ReleaseMutex(mutex);
		CloseHandle(mutex);
	} catch (...) {
	}
	return 0;
}

std::string SettingsJson(const Settings& s) {
	Obj o;
	o.Str("resolucion", s.resolution);
	o.Str("reescalado", s.res);
	o.Str("dlss_preset", s.dlss_preset);
	o.Str("frame_gen", s.framegen);
	o.Str("calidad_general", s.calidad);
	o.Str("modo_souls", s.souls_mode);
	o.Num("limite_fps", s.fps_cap, 1);
	o.Bool("fps_desbloqueados", s.unlock_fps);
	o.Bool("vsync", s.vsync);
	o.Bool("gsync", s.gsync);
	o.Bool("hdr", s.hdr);
	o.Bool("pantalla_completa", s.fullscreen);
	o.Str("antilag", s.antilag_mode);
	o.Str("antilag_dlssg", s.antilag_dlssg);
	o.Bool("juego_original", s.pure_game);
	o.Bool("multijugador", s.multiplayer);
	o.Bool("randomizer", s.randomizer);
	o.Bool("cpu_auto", s.cpu_auto);
	o.Bool("simulacion", s.SimActive() || s.simulate_vram8 || s.simulate_ram16);
	o.Str("sim_cpu", s.sim_cpu);
	o.Str("sim_ram", s.sim_ram);
	o.Bool("sim_vram8", s.simulate_vram8);
	o.Bool("sim_vram6", s.simulate_vram6);
	o.Bool("sim_cpu_vieja", s.sim_cpu_vieja);
	o.Bool("extra_kyty", !s.extra.empty()); // only whether there are test switches, not which
	return o.Done();
}

void NoteStart(const fs::path& root, const std::string& log, const std::string& version, const std::string& settings_json) {
	std::lock_guard lock(g_m);
	std::error_code ec;
	fs::create_directories(Folder(root), ec);
	const DWORD pid = GetCurrentProcessId();
	g_file          = Folder(root) / (L"pendiente-" + std::to_wstring(pid) + L".txt");
	g_kv.clear();
	g_kv["pid"]     = std::to_string(pid);
	g_kv["ct"]      = std::to_string(CreationTime(GetCurrentProcess()));
	g_kv["log"]     = log;
	g_kv["version"] = version;
	g_kv["start"]   = std::to_string(static_cast<long long>(std::time(nullptr)));
	g_kv["ajustes"] = settings_json; // one line (no newlines in it)
	if (!WriteKv(g_file, g_kv)) g_file.clear();
}

void NoteEnd(const char* how) {
	std::lock_guard lock(g_m);
	if (g_file.empty() || g_end_written || how == nullptr) return;
	g_end_written = true;
	std::string h = how;
	std::replace(h.begin(), h.end(), '\n', ' ');
	g_kv["how"] = h;
	WriteKv(g_file, g_kv);
}

void StartupCheck(const fs::path& exe, bool enabled, unsigned long wait_pid) {
	const fs::path root = exe.parent_path();
	if (!enabled) { DropPending(root); return; }
	if (!Pending(root).empty()) Spawn(exe, wait_pid);
}

void SpawnAtEnd(const fs::path& exe) {
	{
		std::lock_guard lock(g_m);
		if (g_file.empty()) return;
	}
	if (g_spawned.exchange(true)) return;
	Spawn(exe, GetCurrentProcessId());
}

#else // not the Windows port: only the pure summary (tests)

bool        IsCommand(int, char*[]) { return false; }
int         Main(int, char*[]) { return 0; }
void        NoteStart(const fs::path&, const std::string&, const std::string&, const std::string&) {}
void        NoteEnd(const char*) {}
void        StartupCheck(const fs::path&, bool, unsigned long) {}
void        SpawnAtEnd(const fs::path&) {}

#endif

} // namespace Port::Telemetria
