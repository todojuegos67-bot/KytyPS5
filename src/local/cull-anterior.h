#pragma once
// (cull-anterior v3, 12-11) KYTY_CULL_ANTERIOR=1 (APAGADO por defecto; se lee una vez). KYTY_CULL_ANTERIOR_AB=1: ventanas de 5 s
// A (como hoy) / B (servir copias) en la misma partida; linea "[cull-anterior]" cada 30 s. KYTY_CULL_ANTERIOR_VERIFICA=1: en
// 1 de cada 16 servidos tambien espera a la GPU y compara la copia servida con los bits reales (solo estadistica de pops).
//
// GHIDRA (proyecto pjs25, eboot 1.07):
//   - 0xa1f290 (seccion, vista, pase): fila = *(vista+0x58) + seccion[0x198]*0x2d0; bits = fila[slot(pase+0x20, pase+0x24)]
//     leido UNA vez y pasado por valor: RUTA A (config+0x4c == 0 y (tipo 0/6 o flags+0xcac != 1)) -> 0xad8bc0(malla, bits,
//     pase, vista). RUTA B -> 0xad92f0(malla, fila[f(config+0x44)], bits): indexa por rango de bit un bufer de la GPU.
//   - 0xad8bc0: por bit c < malla+100: material = (malla+0x50)[2][rango_material(c) - 1] (0xa84de0) y DRAW_INDEX_INDIRECT
//     c*0x14 sobre los args estaticos de malla+0x40. Con bits REALES de esta malla (de N o de N-1) todo indice es valido.
//     Con bits BASURA (bits que la GPU nunca pone) rango_material puede quedar en 0 -> lee (malla+0x50)[2][-1] -> material
//     falso -> manejador con contador de referencias falso.
//   - CRASH de v2 (log 20261211-031927-148): eboot+0x7f4b99 = FUN_007f4b90 "DEC LOCK [RAX]" con RAX = obj[3] = -1: la
//     liberacion de un manejador con contador de referencias (4096 llamantes), llamada desde FUN_00ab6f90+0x1e (0xab6fae,
//     asignacion por copia del manejador: suelta el viejo y copia el nuevo). El objeto destino tenia basura (-1 en +0x18).
//     En esa partida la v2 sirvio bits BASURA: capturaba en N+1 el bufer de bits de N del arena del juego (0x2f64408), que
//     el arena ya habia dado a otros datos (no a otros bits: el sello por pagina no lo ve): trozos distintos entre N y N-1
//     26452/fot en B (38 en A), draws por fotograma 44716 (12594 en v1) y +7.4 ms de render. Bits basura -> 0xad8bc0 por
//     trozos y materiales que el juego nunca dibuja ahi (incluido el indice -1) -> memoria del juego pisada/leida mal.
//     Ademas la fila de la tabla quedaba apuntando a la copia TODO el fotograma: cualquier otro lector de esa fila (ruta B
//     de otro pase con el mismo slot: 0xad92f0, que indexa por rango) leia bits de otro fotograma.
//   - CONTADORES BASURA de v2: el printf del informe pasaba 4 dobles de mas (alternancias A/B, objetos y trozos) que el
//     formato no tenia: cada %llu siguiente leyo el argumento de 4 posiciones antes (4613220057050460979 = 0x4005...: el
//     doble ~2.6 visto como entero). Los valores reales eran: llamadas 39027, servidos 30982, camino de hoy 8045 (sin copia
//     7871), reutilizadas 7532, capturas 23097, fallidas 0.
//
// DISENO v3 (sin direcciones del arena como identidad, sin leer memoria del juego "vieja"):
//   - Clave: seccion + malla + n.o de seccion + objeto de vista (+0x68) + tipo/extra del pase + slot.
//   - Copia: SOLO la que deja el camino de hoy justo despues de su asentado (los mismos bytes que el juego lee en ese
//     momento, con la GPU de N terminada). Nunca se lee un bufer de bits de un fotograma anterior.
//   - Servir (solo ruta A, solo en epoca impar, solo si la ultima llamada de la clave fue por el camino de hoy, copia de la
//     epoca anterior o la de antes, misma malla y mismos trozos, clave vista una sola vez por epoca): la fila se cambia con
//     CAS (de los bits del juego a la copia) en la ENTRADA de 0xa1f290 y se DEVUELVE en su SALIDA (gancho de entrada y
//     retorno): ningun otro lector de la fila ve la copia. Dos hilos sobre la misma fila: el segundo se une al primero.
//   - Nunca dos servidos seguidos de una clave: lo que ve el juego es N, N, N+2, N+2... (sin alternancias 1->0->1 nuevas).
//   - Salvaguardas por ventana de 5 s: DESCUADRES > 0, capturas fallidas > 5 %, alternancias de B > 2x las de A (+2 %),
//     devoluciones de fila fallidas > 0, valores imposibles, verificacion con > 50 % de trozos distintos -> se APAGA solo.

#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace CullAnterior {

[[nodiscard]] inline bool Env1(const char* name) noexcept {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] == '1' && v[1] == '\0';
}
[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const bool r = false; // (12-11) quitado del todo: el usuario no quiere nada del culling (antes Env1("KYTY_CULL_ANTERIOR"))
		if (r) {
			std::printf("[cull-anterior] v3 KYTY_CULL_ANTERIOR=1: ruta A de 0xa1f290, en fotogramas alternos, con la copia de los "
			            "bits del fotograma anterior (sin esperar a la GPU). A/B=%d, verifica=%d. Linea [cull-anterior] cada 30 s.\n",
			            Env1("KYTY_CULL_ANTERIOR_AB") ? 1 : 0, Env1("KYTY_CULL_ANTERIOR_VERIFICA") ? 1 : 0);
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}
[[nodiscard]] inline bool AbOn() noexcept {
	static const bool on = On() && Env1("KYTY_CULL_ANTERIOR_AB");
	return on;
}
[[nodiscard]] inline bool VerificaOn() noexcept {
	static const bool on = On() && Env1("KYTY_CULL_ANTERIOR_VERIFICA");
	return on;
}
[[nodiscard]] inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---- Lado GPU (graphicsRun.cpp): tick del ultimo cull traducido (solo informativo en v3) ----
using IsFreeFn = bool (*)(const void* master, uint64_t tick);
inline std::atomic<uint64_t>    g_tick {0};
inline std::atomic<IsFreeFn>    g_is_free {nullptr};
inline std::atomic<const void*> g_master {nullptr};
inline void NoteCullLabel(const void* master, IsFreeFn fn, uint64_t tick) noexcept {
	g_master.store(master, std::memory_order_relaxed);
	g_is_free.store(fn, std::memory_order_relaxed);
	g_tick.store(tick, std::memory_order_release);
}

// ---- Estado global ----
inline std::atomic<int>      g_cur {0};       // lado A/B: 0 = A (como hoy), 1 = B (servir)
inline std::atomic<bool>     g_off {false};   // salvaguarda: apagado para el resto de la partida
inline std::atomic<uint64_t> g_parp_us {0};   // espera de [parpadeo6] (la suma parpadeo6.h)
inline std::atomic<uint64_t> g_epoch {1};     // fronteras de fotograma del hilo de render (monotono)

struct alignas(64) Cnt {
	std::atomic<uint64_t> calls {0}, path_b {0}, served {0}, joined {0}, fallback {0}, no_copy {0}, consecutive {0}, stale {0},
	    parity {0}, mismatch {0}, ambiguous {0}, row_raced {0}, captured {0}, cap_fail {0}, compared {0}, diff_keys {0},
	    diff_chunks {0}, shown_n {0}, alt_keys {0}, alt_chunks {0}, descuadres {0}, restore_fail {0}, inflight_full {0},
	    ver_n {0}, ver_keys_diff {0}, ver_diff_chunks {0}, ver_bits {0};
};
inline Cnt g_cnt[2];
[[nodiscard]] inline int Side() noexcept { return AbOn() ? (g_cur.load(std::memory_order_relaxed) == 1 ? 1 : 0) : 1; }
[[nodiscard]] inline bool ServeNow() noexcept { return On() && !g_off.load(std::memory_order_relaxed) && Side() == 1; }
[[nodiscard]] inline Cnt& C() noexcept { return g_cnt[Side()]; }

// ---- Copias por clave (memoria propia; nunca se liberan) ----
inline constexpr uint32_t MaxWords = 1024, Ring = 3;
struct Entry {
	std::mutex m;
	uint64_t   mesh = 0;
	uint32_t   words = 0;
	bool       have = false;        // copy[cur] = bits que el juego leyo tras el asentado en copy_epoch
	bool       last_served = false; // la ultima llamada de la clave se sirvio (nunca dos seguidas)
	bool       ambiguous = false;   // la clave se vio dos veces en una epoca: nunca se sirve
	uint32_t   cur = 0;
	uint64_t   copy_epoch = 0, call_epoch = 0;
	std::unique_ptr<uint64_t[]> copy[Ring];
	std::unique_ptr<uint64_t[]> shown[2];
	uint32_t   shown_n = 0, shown_words = 0;
};
inline std::mutex                                             g_map_m;
inline std::unordered_map<uint64_t, std::unique_ptr<Entry>>* g_map = new std::unordered_map<uint64_t, std::unique_ptr<Entry>>;
inline std::atomic<uint64_t>                                  g_full {0};
[[nodiscard]] inline Entry* Find(uint64_t key) {
	std::lock_guard lk(g_map_m);
	auto it = g_map->find(key);
	if (it != g_map->end()) return it->second.get();
	if (g_map->size() >= 200000) {
		g_full.fetch_add(1, std::memory_order_relaxed);
		return nullptr;
	}
	auto e = std::make_unique<Entry>();
	for (auto& c: e->copy) c = std::make_unique<uint64_t[]>(MaxWords);
	Entry* r = e.get();
	g_map->emplace(key, std::move(e));
	return r;
}
[[nodiscard]] inline uint64_t Key(uint64_t section, uint64_t mesh, uint32_t sec_index, uint64_t view_obj, uint32_t pkind, int32_t pextra,
                                  uint32_t slot) noexcept {
	uint64_t k = section * 0x9e3779b97f4a7c15ull;
	k ^= (mesh + 0x632be59bd9b4e019ull) * 0xc2b2ae3d27d4eb4full;
	k ^= (view_obj + 0x165667b19e3779f9ull) * 0xff51afd7ed558ccdull;
	k ^= (uint64_t {sec_index} << 32) ^ (uint64_t {slot} << 24) ^ (uint64_t {pkind} << 16) ^ static_cast<uint16_t>(pextra);
	return k;
}
// Llamada de la clave en esta epoca: la segunda (otra vista/pase con la misma clave o dos hilos) la marca ambigua.
inline void NoteCall(Entry& e, Cnt& c, uint64_t ep) {
	if (e.call_epoch == ep) {
		if (!e.ambiguous) c.ambiguous.fetch_add(1, std::memory_order_relaxed);
		e.ambiguous = true;
	}
	e.call_epoch = ep;
}
// Nueva copia en el anillo (no pisa la servida) + pops contra la anterior.
inline void Store(Entry& e, Cnt& c, const uint64_t* bits, uint32_t words, uint64_t mesh, uint64_t epoch) {
	if (e.have && e.words == words && e.mesh == mesh) {
		uint64_t d = 0;
		const uint64_t* o = e.copy[e.cur].get();
		for (uint32_t w = 0; w < words; ++w) d += static_cast<uint64_t>(std::popcount(o[w] ^ bits[w]));
		c.compared.fetch_add(1, std::memory_order_relaxed);
		if (d != 0) c.diff_keys.fetch_add(1, std::memory_order_relaxed), c.diff_chunks.fetch_add(d, std::memory_order_relaxed);
	}
	const uint32_t n = (e.cur + 1) % Ring;
	std::memcpy(e.copy[n].get(), bits, words * 8u);
	e.cur = n, e.words = words, e.mesh = mesh, e.copy_epoch = epoch, e.have = true;
}
// (alternancias) trozo que va 1->0->1 o 0->1->0 en tres llamadas seguidas de la clave = parpadeo.
inline void NoteShown(Entry& e, Cnt& c, const uint64_t* bits, uint32_t words) {
	if (!e.shown[0]) e.shown[0] = std::make_unique<uint64_t[]>(MaxWords), e.shown[1] = std::make_unique<uint64_t[]>(MaxWords);
	if (e.shown_words != words) e.shown_n = 0, e.shown_words = words;
	c.shown_n.fetch_add(1, std::memory_order_relaxed);
	if (e.shown_n >= 2) {
		const uint64_t* s2 = e.shown[1].get();
		const uint64_t* s1 = e.shown[0].get();
		uint64_t        alt = 0;
		for (uint32_t w = 0; w < words; ++w) alt += static_cast<uint64_t>(std::popcount(~(s2[w] ^ bits[w]) & (s1[w] ^ bits[w])));
		if (alt != 0) c.alt_keys.fetch_add(1, std::memory_order_relaxed), c.alt_chunks.fetch_add(alt, std::memory_order_relaxed);
	}
	std::swap(e.shown[0], e.shown[1]);
	std::memcpy(e.shown[0].get(), bits, words * 8u);
	if (e.shown_n < 2) ++e.shown_n;
}

// ---- Filas cambiadas en curso (entre la entrada y la salida de 0xa1f290) ----
struct Inflight {
	uint64_t row_slot = 0, orig = 0, ours = 0;
	uint32_t refs = 0;
};
inline constexpr uint32_t InflightN = 64;
inline std::mutex         g_serve_m; // orden: g_serve_m -> Entry::m
inline Inflight           g_inflight[InflightN];
[[nodiscard]] inline Inflight* InflightFind(uint64_t row_slot) noexcept {
	for (auto& f: g_inflight)
		if (f.refs != 0 && f.row_slot == row_slot) return &f;
	return nullptr;
}
[[nodiscard]] inline Inflight* InflightFree() noexcept {
	for (auto& f: g_inflight)
		if (f.refs == 0) return &f;
	return nullptr;
}

// ---- A/B (hilo de render, frontera de fotograma) ----
constexpr uint32_t HistN = 1000; // 0.1 ms por cubo
struct SideStat {
	uint64_t frames = 0;
	double   frame_ms = 0, render_ms = 0, parp_ms = 0;
	uint32_t hist[HistN] {};
};
struct WinSnap {
	uint64_t calls = 0, served = 0, captured = 0, cap_fail = 0, descuadres = 0, restore_fail = 0, shown = 0, alt = 0, a_shown = 0,
	         a_alt = 0, ver_bits = 0, ver_diff = 0, ver_n = 0, inflight_full = 0;
};
struct State {
	SideStat side[2];
	int64_t  t0 = 0, last = 0, last_report = 0, last_idle = 0, last_check = 0;
	uint64_t last_parp_us = 0;
	bool     skip = true;
	WinSnap  snap;
};
inline State& S() {
	static State* s = new State;
	return *s;
}
inline unsigned long long L(const std::atomic<uint64_t>& a) noexcept { return static_cast<unsigned long long>(a.load(std::memory_order_relaxed)); }

inline void TurnOff(const char* why, unsigned long long a, unsigned long long b) {
	if (g_off.exchange(true)) return;
	std::printf("[cull-anterior] SALVAGUARDA: APAGADO para el resto de la partida (%s: %llu / %llu). Todo va por el camino de hoy.\n", why,
	            a, b);
	std::fflush(stdout);
}
// Ventana de 5 s: cualquier anomalia apaga.
inline void CheckWindow() {
	auto&      w = S().snap;
	const Cnt& b = g_cnt[1];
	const Cnt& a = g_cnt[0];
	WinSnap    n;
	n.calls = L(b.calls), n.served = L(b.served), n.captured = L(b.captured), n.cap_fail = L(b.cap_fail);
	n.descuadres = L(a.descuadres) + L(b.descuadres), n.restore_fail = L(a.restore_fail) + L(b.restore_fail);
	n.shown = L(b.shown_n), n.alt = L(b.alt_keys), n.a_shown = L(a.shown_n), n.a_alt = L(a.alt_keys);
	n.ver_bits = L(b.ver_bits), n.ver_diff = L(b.ver_diff_chunks), n.ver_n = L(b.ver_n);
	n.inflight_full = L(a.inflight_full) + L(b.inflight_full);
	const uint64_t d_calls = n.calls - w.calls, d_served = n.served - w.served, d_cap = n.captured - w.captured, d_fail = n.cap_fail - w.cap_fail;
	const uint64_t d_shown = n.shown - w.shown, d_alt = n.alt - w.alt, d_ashown = n.a_shown - w.a_shown, d_aalt = n.a_alt - w.a_alt;
	const uint64_t d_vbits = n.ver_bits - w.ver_bits, d_vdiff = n.ver_diff - w.ver_diff, d_vn = n.ver_n - w.ver_n;
	if (n.descuadres != w.descuadres) TurnOff("DESCUADRES", n.descuadres - w.descuadres, 0);
	else if (n.restore_fail != w.restore_fail) TurnOff("fila no devuelta", n.restore_fail - w.restore_fail, 0);
	else if (n.inflight_full != w.inflight_full) TurnOff("filas en curso llenas", n.inflight_full - w.inflight_full, InflightN);
	else if (d_served > d_calls) TurnOff("valor imposible: servidos > llamadas", d_served, d_calls);
	else if (d_cap + d_fail >= 100 && d_fail * 20 > d_cap + d_fail) TurnOff("capturas fallidas > 5 %", d_fail, d_cap + d_fail);
	else if (d_shown >= 2000) {
		const double rb = static_cast<double>(d_alt) / static_cast<double>(d_shown);
		const double ra = d_ashown >= 2000 ? static_cast<double>(d_aalt) / static_cast<double>(d_ashown) : 0.0;
		if (rb > 2.0 * ra + 0.02)
			TurnOff("alternancias por objeto, por mil, B vs A", static_cast<unsigned long long>(rb * 1000), static_cast<unsigned long long>(ra * 1000));
	}
	if (!g_off.load() && d_vn >= 32 && d_vbits >= 64 && d_vdiff * 2 > d_vbits)
		TurnOff("verificacion: trozos distintos > 50 % de los puestos", d_vdiff, d_vbits);
	w = n;
}

inline void Report(int64_t now);
inline void OnFrame(int64_t idle_ns) {
	if (!On()) return;
	auto&          s   = S();
	const int64_t  now = NowNs();
	const uint64_t pu  = g_parp_us.load(std::memory_order_relaxed);
	if (s.t0 == 0) {
		s.t0 = s.last = s.last_report = s.last_check = now, s.last_idle = idle_ns, s.last_parp_us = pu;
		g_cur.store(AbOn() ? 0 : 1, std::memory_order_relaxed);
		return;
	}
	const double frame = static_cast<double>(now - s.last) / 1e6;
	const double idle  = static_cast<double>(idle_ns - s.last_idle) / 1e6;
	const double parp  = static_cast<double>(pu - s.last_parp_us) / 1000.0;
	s.last = now, s.last_idle = idle_ns, s.last_parp_us = pu;
	g_epoch.fetch_add(1, std::memory_order_relaxed);
	const int cur = g_cur.load(std::memory_order_relaxed);
	if (!s.skip && frame > 0 && frame < 1000) {
		SideStat& x = s.side[cur];
		++x.frames, x.frame_ms += frame, x.render_ms += frame - (idle > 0 ? idle : 0), x.parp_ms += parp;
		const auto i = static_cast<uint32_t>(frame * 10.0);
		++x.hist[i < HistN ? i : HistN - 1];
	}
	s.skip       = false;
	const int nc = AbOn() ? static_cast<int>(((now - s.t0) / 5'000'000'000ll) & 1) : 1;
	if (nc != cur) g_cur.store(nc, std::memory_order_relaxed), s.skip = true;
	if (now - s.last_check >= 5'000'000'000ll) CheckWindow(), s.last_check = now;
	if (now - s.last_report >= 30'000'000'000ll) Report(now);
}

inline void Report(int64_t now) {
	auto&      s   = S();
	const auto p99 = [](const SideStat& x) {
		if (x.frames == 0) return 0.0;
		const uint64_t lim = x.frames - x.frames / 100;
		uint64_t       acc = 0;
		for (uint32_t i = 0; i < HistN; ++i)
			if ((acc += x.hist[i]) >= lim) return (i + 1) * 0.1;
		return 100.0;
	};
	const auto      avg = [](double v, uint64_t n) { return n ? v / static_cast<double>(n) : 0.0; };
	const SideStat& a   = s.side[0];
	const SideStat& b   = s.side[1];
	const Cnt&      ca  = g_cnt[0];
	const Cnt&      cb  = g_cnt[1];
	const auto      pf  = [&](const std::atomic<uint64_t>& v, const SideStat& x) { return avg(static_cast<double>(v.load(std::memory_order_relaxed)), x.frames); };
	const double    fa = avg(a.frame_ms, a.frames), fb = avg(b.frame_ms, b.frames);
	// (v3) Varias lineas cortas: cada formato con sus argumentos contados (la v2 pasaba 4 dobles de mas).
	std::printf("[cull-anterior] v3 A/B (A = como hoy, B = copia de N-1 en fotogramas alternos)%s: fotograma A %.2f | B %.2f ms (B-A %+.2f; "
	            "%llu/%llu fot); render A %.2f | B %.2f ms; espera parpadeo6 A %.2f | B %.2f ms/fot; p99 A %.1f | B %.1f ms\n",
	            g_off.load() ? " [APAGADO POR SALVAGUARDA]" : "", fa, fb, fb - fa, static_cast<unsigned long long>(a.frames),
	            static_cast<unsigned long long>(b.frames), avg(a.render_ms, a.frames), avg(b.render_ms, b.frames), avg(a.parp_ms, a.frames),
	            avg(b.parp_ms, b.frames), p99(a), p99(b));
	std::printf("[cull-anterior] pops por fotograma: objetos distintos entre copias A %.1f | B %.1f; trozos A %.1f | B %.1f; alternancias "
	            "(objetos) A %.2f | B %.2f, trozos A %.2f | B %.2f\n",
	            pf(ca.diff_keys, a), pf(cb.diff_keys, b), pf(ca.diff_chunks, a), pf(cb.diff_chunks, b), pf(ca.alt_keys, a), pf(cb.alt_keys, b),
	            pf(ca.alt_chunks, a), pf(cb.alt_chunks, b));
	std::printf("[cull-anterior] B: llamadas %llu, ruta B %llu, servidos %llu (unidos a otro hilo %llu), camino de hoy %llu (sin copia %llu, "
	            "servido el anterior %llu, copia vieja %llu, epoca par %llu, malla/trozos distintos %llu, fila cambiada %llu), claves ambiguas %llu, "
	            "capturas %llu (fallidas %llu)\n",
	            L(cb.calls), L(cb.path_b), L(cb.served), L(cb.joined), L(cb.fallback), L(cb.no_copy), L(cb.consecutive), L(cb.stale),
	            L(cb.parity), L(cb.mismatch), L(cb.row_raced), L(cb.ambiguous), L(cb.captured), L(cb.cap_fail));
	std::printf("[cull-anterior] A: llamadas %llu, ruta B %llu, capturas %llu (fallidas %llu); DESCUADRES %llu, filas no devueltas %llu, "
	            "filas en curso llenas %llu (deben ser 0); tabla llena %llu\n",
	            L(ca.calls), L(ca.path_b), L(ca.captured), L(ca.cap_fail), L(ca.descuadres) + L(cb.descuadres),
	            L(ca.restore_fail) + L(cb.restore_fail), L(ca.inflight_full) + L(cb.inflight_full),
	            static_cast<unsigned long long>(g_full.load(std::memory_order_relaxed)));
	if (VerificaOn()) {
		const double n = static_cast<double>(cb.ver_n.load());
		std::printf("[cull-anterior] verifica (1 de cada 16 servidos): %llu comparados, con diferencias %llu (%.1f %%), trozos distintos "
		            "%llu de %llu puestos (%.2f por servido)\n",
		            L(cb.ver_n), L(cb.ver_keys_diff), n > 0 ? 100.0 * static_cast<double>(cb.ver_keys_diff.load()) / n : 0.0,
		            L(cb.ver_diff_chunks), L(cb.ver_bits), n > 0 ? static_cast<double>(cb.ver_diff_chunks.load()) / n : 0.0);
	}
	std::fflush(stdout);
	s.last_report = now;
}

} // namespace CullAnterior
