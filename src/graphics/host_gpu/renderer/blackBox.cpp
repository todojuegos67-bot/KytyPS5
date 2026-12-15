#include "graphics/host_gpu/renderer/blackBox.h"

#include "graphics/host_gpu/renderer/blackBoxCore.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace Libs::Graphics::BlackBox {

using namespace Kyty::BlackBoxCore;

namespace {

// 2^17 eventos de 56 B = 7 MB fijos; totales 2^16 filas (3,6 MB); 2^12 shaders marcados.
using RingT   = Ring<17>;
using TotalsT = Totals<16>;
using MarksT  = ShaderMarks<12>;

struct State {
	RingT      ring;
	TotalsT    totals;
	MarksT     marks;
	FrameClock clock;
	std::atomic<uint32_t> frame {0};
	std::atomic<uint32_t> dump_requests {0};
	std::atomic<uint32_t> dumps_done {0};
	std::mutex            names_mutex;
	std::unordered_map<uint64_t, std::string> names;
	std::mutex  dump_mutex;
	std::string last_dump;
	std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
};

State& S() {
	static State* s = new State(); // nunca se destruye: los hilos sueltos pueden seguir leyendo
	return *s;
}

uint64_t NowMs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
	                                 std::chrono::steady_clock::now() - S().start)
	                                 .count());
}

uint64_t HashName(const char* s, size_t n) {
	uint64_t h = 1469598103934665603ull;
	for (size_t i = 0; i < n && s[i] != 0; i++) h = (h ^ static_cast<uint8_t>(s[i])) * 1099511628211ull;
	return h | 1u;
}

// Pase abierto por hilo (los dibujos se graban en el hilo que interpreta el PM4 del marcador).
thread_local uint64_t t_marker_stack[32];
thread_local uint32_t t_marker_depth = 0;
thread_local uint16_t t_rect[4]      = {0, 0, 0, 0};

uint64_t CurrentPass() {
	return t_marker_depth == 0 ? 0 : t_marker_stack[std::min<uint32_t>(t_marker_depth, 32u) - 1u];
}

std::string NameOf(uint64_t pass) {
	if (pass == 0) return "-";
	std::lock_guard lock(S().names_mutex);
	const auto it = S().names.find(pass);
	return it != S().names.end() ? it->second : std::string("?");
}

void Record(uint32_t reason, uint8_t kind, uint64_t a, uint64_t b, uint32_t extra, bool rect) {
	State&         s     = S();
	const uint32_t frame = s.frame.load(std::memory_order_relaxed);
	const uint64_t pass  = CurrentPass();
	// Los dibujos normales (nivel 2) van directos al anillo, sin totales; los sospechosos se
	// cuentan y van al anillo una vez por fotograma y clave.
	if (reason != ReasonDraw && !s.totals.Note(reason, a, b, pass, extra, frame)) {
		return; // ya apuntado este fotograma: solo cuenta
	}
	Event e;
	e.a      = a;
	e.b      = b;
	e.pass   = pass;
	e.frame  = frame;
	e.extra  = extra;
	e.reason = static_cast<uint8_t>(reason);
	e.kind   = kind;
	if (rect) std::memcpy(e.rect, t_rect, sizeof(e.rect));
	s.ring.Push(e);
}

void WriteEvent(FILE* f, const Event& e) {
	std::fprintf(f, "flip=%u %-22s %s", e.frame, ReasonName(e.reason),
	             e.kind == 1 ? "cs" : e.kind == 0 ? "dibujo" : "recurso");
	if (e.reason == ReasonPlaceholderPending || e.reason == ReasonBindlessRejected) {
		std::fprintf(f, " clave=%" PRIu64 " binding=%u formato=%u %ux%u", e.a,
		             static_cast<uint32_t>(e.b & 0xffu), static_cast<uint32_t>((e.b >> 8u) & 0xffffu),
		             static_cast<uint32_t>(e.extra & 0xffffu), static_cast<uint32_t>(e.extra >> 16u));
	} else if (e.kind == 1) {
		std::fprintf(f, " cs=%016" PRIx64, e.a);
	} else {
		std::fprintf(f, " vs=%016" PRIx64 " ps=%016" PRIx64, e.a, e.b);
	}
	if (e.reason == ReasonSuspectShaderDraw) std::fprintf(f, " (%s)", ReasonName(e.extra));
	if (e.reason == ReasonRtSuspect) std::fprintf(f, " rt0_fmt=%u", e.extra);
	if (e.rect[2] != 0 || e.rect[3] != 0) {
		std::fprintf(f, " rect=%.3f,%.3f-%.3f,%.3f", e.rect[0] / 65535.0, e.rect[1] / 65535.0,
		             e.rect[2] / 65535.0, e.rect[3] / 65535.0);
	}
	std::fprintf(f, " pase=%s\n", NameOf(e.pass).c_str());
}

// Eventos de [from, to] del anillo, del mas viejo al mas nuevo. rect: solo los que lo cruzan (o
// sin rectangulo conocido). Devuelve cuantos escribio y cuantos huecos ya sobrescritos habia.
uint32_t WriteRange(FILE* f, uint32_t from, uint32_t to, const uint16_t* rect, uint64_t* lost) {
	State&         s    = S();
	const uint64_t head = s.ring.Head();
	const uint64_t low  = head > RingT::Capacity ? head - RingT::Capacity : 0;
	std::vector<Event> out;
	uint64_t           missing = 0;
	for (uint64_t i = head; i > low; i--) {
		Event e;
		if (!s.ring.Read(i - 1u, e)) {
			missing++;
			continue;
		}
		if (e.frame < from) {
			if (e.frame + 64u < from) break; // varios productores: margen y fin
			continue;
		}
		if (e.frame > to) continue;
		if (rect != nullptr && (e.rect[2] != 0 || e.rect[3] != 0) &&
		    (e.rect[2] < rect[0] || e.rect[0] > rect[2] || e.rect[3] < rect[1] || e.rect[1] > rect[3])) {
			continue;
		}
		out.push_back(e);
	}
	std::reverse(out.begin(), out.end());
	for (const auto& e: out) WriteEvent(f, e);
	if (lost != nullptr) *lost = missing;
	return static_cast<uint32_t>(out.size());
}

std::vector<TotalsT::Row> SortedTotals() {
	std::vector<TotalsT::Row> rows;
	S().totals.ForEach([&](const TotalsT::Row& r) { rows.push_back(r); });
	std::sort(rows.begin(), rows.end(), [](const auto& x, const auto& y) { return x.count > y.count; });
	return rows;
}

void PrintRow(FILE* f, const TotalsT::Row& r, uint64_t count) {
	if (r.reason == ReasonPlaceholderPending || r.reason == ReasonBindlessRejected) {
		std::fprintf(f, "  %-8" PRIu64 " %-20s clave=%" PRIu64 " binding=%u formato=%u\n", count,
		             ReasonName(r.reason), r.a, static_cast<uint32_t>(r.b & 0xffu),
		             static_cast<uint32_t>((r.b >> 8u) & 0xffffu));
		return;
	}
	std::fprintf(f, "  %-8" PRIu64 " %-20s %016" PRIx64 "/%016" PRIx64 "%s%s pase=%s\n", count,
	             ReasonName(r.reason), r.a, r.b, r.reason == ReasonSuspectShaderDraw ? " por " : "",
	             r.reason == ReasonSuspectShaderDraw ? ReasonName(r.extra) : "", NameOf(r.pass).c_str());
}

void AtExit() {
	const auto rows = SortedTotals();
	std::fprintf(stderr, "[caja-negra] final: %zu casos distintos (tabla llena: %" PRIu64 ")\n",
	             rows.size(), S().totals.Full());
	for (const auto& r: rows) PrintRow(stderr, r, r.count);
	std::fflush(stderr);
}

void DumpNow(uint32_t to_frame, std::string base) {
	State&         s    = S();
	const uint64_t now  = NowMs();
	const uint32_t from = s.clock.FirstSince(to_frame, now > 3000 ? now - 3000 : 0);
	const std::string path = base + ".txt";
	FILE*             f    = std::fopen(path.c_str(), "w");
	if (f == nullptr) {
		std::fprintf(stderr, "[caja-negra] F10: no se pudo escribir %s\n", path.c_str());
		return;
	}
	std::fprintf(f, "caja negra: flips %u..%u (ultimos ~3 s)\n", from, to_frame);
	uint64_t       lost    = 0;
	const uint32_t written = WriteRange(f, from, to_frame, nullptr, &lost);
	std::fprintf(f, "-- %u eventos; huecos del anillo ya sobrescritos %" PRIu64 "\n", written, lost);
	std::fprintf(f, "-- totales de la partida:\n");
	for (const auto& r: SortedTotals()) PrintRow(f, r, r.count);
	std::fclose(f);
	std::fprintf(stderr, "[caja-negra] F10: %s (%u eventos, flips %u..%u)\n", path.c_str(), written,
	             from, to_frame);
}


void Summary(uint32_t frame, std::unordered_map<uint64_t, uint64_t>& previous) {
	State& s = S();
	std::vector<std::pair<uint64_t, TotalsT::Row>> grown;
	s.totals.ForEach([&](const TotalsT::Row& r) {
		const uint64_t key  = TotalsT::Key(r.reason, r.a, r.b);
		uint64_t&      prev = previous[key];
		if (r.count > prev) grown.emplace_back(r.count - prev, r);
		prev = r.count;
	});
	std::sort(grown.begin(), grown.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
	uint64_t per_reason[ReasonCount] = {};
	for (const auto& g: grown) per_reason[g.second.reason] += g.first;
	std::string line;
	for (uint32_t r = 0; r < ReasonCount; r++) {
		if (per_reason[r] != 0) line += std::string(" ") + ReasonName(r) + "=" + std::to_string(per_reason[r]);
	}
	std::fprintf(stderr, "[caja-negra] 5 s flip=%u:%s%s\n", frame, line.empty() ? " nada sospechoso" : line.c_str(),
	             grown.empty() ? "" : " | top:");
	for (size_t i = 0; i < grown.size() && i < 6; i++) PrintRow(stderr, grown[i].second, grown[i].first);
}

// Hilo "caja-negra": resumen cada 5 s y volcados F10 (lee el anillo sin parar a nadie).
void Thread() {
	State&                                 s = S();
	std::unordered_map<uint64_t, uint64_t> previous;
	uint64_t                               last_summary = NowMs();
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		const uint32_t frame = s.frame.load(std::memory_order_acquire);
		const uint32_t req   = s.dump_requests.load(std::memory_order_acquire);
		if (req != s.dumps_done.load(std::memory_order_relaxed)) {
			std::error_code ec;
			std::filesystem::create_directories("caja-negra", ec);
			char       stamp[32];
			const auto t = std::time(nullptr);
			std::tm    tm_buf {};
#if defined(_WIN32)
			localtime_s(&tm_buf, &t);
#else
			localtime_r(&t, &tm_buf);
#endif
			std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tm_buf);
			const std::string base = std::string("caja-negra/cn-") + stamp + "-f" + std::to_string(frame);
			{
				std::lock_guard lock(s.dump_mutex);
				s.last_dump = base;
			}
			DumpNow(frame, base);
			s.dumps_done.store(req, std::memory_order_release); // la sonda de imagen guarda las suyas
		}
		const uint64_t now = NowMs();
		if (now - last_summary >= 5000) {
			last_summary = now;
			Summary(frame, previous);
		}
	}
}
} // namespace

namespace Detail {
int Level() {
	static const int level = [] {
		const char* v = std::getenv("KYTY_CAJA_NEGRA");
		const int   l = (v != nullptr && v[0] >= '1' && v[0] <= '2') ? v[0] - '0' : 0;
		if (l > 0) {
			S();
			std::atexit(AtExit);
			std::thread(Thread).detach();
			std::fprintf(stderr, "[caja-negra] activa (nivel %d): F10 vuelca los ultimos 3 s en caja-negra/\n", l);
		}
		return l;
	}();
	return level;
}
} // namespace Detail

void PushMarker(const char* name, uint32_t max_chars) {
	if (!On() || name == nullptr) return;
	const size_t   n = strnlen(name, max_chars);
	const uint64_t h = HashName(name, n);
	{
		std::lock_guard lock(S().names_mutex);
		if (S().names.find(h) == S().names.end()) S().names.emplace(h, std::string(name, n));
	}
	if (t_marker_depth < 32u) t_marker_stack[t_marker_depth] = h;
	t_marker_depth++;
}

void PopMarker() {
	if (!On()) return;
	if (t_marker_depth > 0) t_marker_depth--;
}

void NoteShader(const char* why, uint64_t hash) {
	if (!On()) return;
	uint32_t reason = ReasonShaderGaveUp;
	if (std::strcmp(why, "skip-list") == 0) reason = ReasonShaderSkipList;
	else if (std::strcmp(why, "first-use") == 0) reason = ReasonFirstUse;
	else if (std::strcmp(why, "refresh") == 0) reason = ReasonRefresh;
	else if (std::strcmp(why, "pipeline-pending") == 0) reason = ReasonPipelinePending;
	else if (std::strcmp(why, "fallback") == 0) reason = ReasonFallback;
	else if (std::strcmp(why, "cs-fallo") == 0) reason = ReasonCsFail;
	// El salto en si (este dibujo no se hizo) y la marca para los dibujos que si se hagan.
	static const bool salto_puntual = [] {
		const char* v = std::getenv("KYTY_CAJA_SALTO_PUNTUAL");
		return v != nullptr && v[0] == '1';
	}();
	if (reason != ReasonPipelinePending && MarkSticky(reason, salto_puntual)) S().marks.Mark(hash, reason);
	Record(reason, 2, hash, 0, 0, true);
}

void NoteBindless(bool rejected, uint32_t key, uint32_t binding, uint32_t format, uint32_t w,
                  uint32_t h) {
	if (!On()) return;
	Record(rejected ? ReasonBindlessRejected : ReasonPlaceholderPending, 2, key,
	       (binding & 0xffu) | ((format & 0xffffu) << 8u), (w & 0xffffu) | (h << 16u), false);
}

void NoteScissor(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t rt_w, uint32_t rt_h) {
	if (!On()) return;
	if (rt_w == 0 || rt_h == 0 || w == 0 || h == 0) {
		t_rect[0] = t_rect[1] = t_rect[2] = t_rect[3] = 0;
		return;
	}
	const auto fx = [&](int64_t v) {
		return static_cast<uint16_t>(std::clamp<int64_t>(v * 65535 / rt_w, 0, 65535));
	};
	const auto fy = [&](int64_t v) {
		return static_cast<uint16_t>(std::clamp<int64_t>(v * 65535 / rt_h, 0, 65535));
	};
	t_rect[0] = fx(x);
	t_rect[1] = fy(y);
	t_rect[2] = fx(static_cast<int64_t>(x) + w);
	t_rect[3] = fy(static_cast<int64_t>(y) + h);
}

void NoteDraw(uint64_t vs, uint64_t ps, uint32_t rt0_fmt, uint32_t rt0_w, uint32_t rt0_h,
              bool has_rt0) {
	if (!On()) return;
	State&         s  = S();
	const uint32_t mv = s.marks.Find(vs);
	const uint32_t mp = s.marks.Find(ps);
	if (mv != 0 || mp != 0) {
		Record(ReasonSuspectShaderDraw, 0, vs, ps, (mp != 0 ? mp : mv) - 1u, true);
	}
	if (has_rt0 && (rt0_fmt == 0 || rt0_w == 0 || rt0_h == 0 || rt0_w > 16384u || rt0_h > 16384u)) {
		Record(ReasonRtSuspect, 0, vs, ps, rt0_fmt, true);
	}
	if (Detail::Level() >= 2) {
		Record(ReasonDraw, 0, vs, ps, 0, true);
	}
}

void NoteDispatch(uint64_t cs) {
	if (!On()) return;
	const uint32_t m = S().marks.Find(cs);
	if (m != 0) {
		Record(ReasonSuspectShaderDraw, 1, cs, 0, m - 1u, false);
	}
	if (Detail::Level() >= 2) {
		Record(ReasonDraw, 1, cs, 0, 0, false);
	}
}

void AtFlip(uint64_t guest_flip) {
	if (!On()) return;
	// Solo dos escrituras: el resumen de 5 s y el volcado F10 los hace el hilo "caja-negra", asi el
	// hilo de render nunca ordena tablas ni escribe ficheros (sin tirones).
	State&         s     = S();
	const uint32_t frame = static_cast<uint32_t>(guest_flip);
	s.clock.Set(frame, NowMs());
	s.frame.store(frame, std::memory_order_release);
}

void RequestDump() {
	if (!On()) return;
	S().dump_requests.fetch_add(1, std::memory_order_acq_rel);
}

uint32_t DumpGeneration() {
	return On() ? S().dumps_done.load(std::memory_order_acquire) : 0;
}

const char* LastDumpBase() {
	static thread_local std::string copy;
	std::lock_guard lock(S().dump_mutex);
	copy = S().last_dump;
	return copy.c_str();
}

uint32_t DumpForGlitch(const char* path, uint64_t from_flip, uint64_t to_flip, uint16_t x0,
                       uint16_t y0, uint16_t x1, uint16_t y1) {
	if (!On()) return 0;
	FILE* f = std::fopen(path, "w");
	if (f == nullptr) return 0;
	const uint16_t rect[4] = {x0, y0, x1, y1};
	std::fprintf(f, "caja negra: flips %" PRIu64 "..%" PRIu64 ", rectangulo %.3f,%.3f-%.3f,%.3f\n",
	             from_flip, to_flip, x0 / 65535.0, y0 / 65535.0, x1 / 65535.0, y1 / 65535.0);
	std::fprintf(f, "== que cruzan el rectangulo (o sin rectangulo conocido):\n");
	const uint32_t n = WriteRange(f, static_cast<uint32_t>(from_flip), static_cast<uint32_t>(to_flip), rect, nullptr);
	std::fprintf(f, "== todos los de esos flips:\n");
	WriteRange(f, static_cast<uint32_t>(from_flip), static_cast<uint32_t>(to_flip), nullptr, nullptr);
	std::fclose(f);
	return n;
}

uint64_t CurrentFlip() {
	return On() ? S().frame.load(std::memory_order_relaxed) : 0;
}

} // namespace Libs::Graphics::BlackBox
