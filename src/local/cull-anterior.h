#pragma once
// (cull-anterior, 12-11) KYTY_CULL_ANTERIOR=1 (APAGADO por defecto; se lee una vez). KYTY_CULL_ANTERIOR_AB=1: ventanas de 5 s
// A (como hoy) / B (bits del fotograma anterior) en la misma partida; linea "[cull-anterior]" cada 30 s.
//
// Que hace: en la RUTA A de 0xa1f290 (la que va a 0xad8bc0) el juego NO espera a que la GPU escriba los bits del cull de
// camara del fotograma N: recibe los del fotograma N-1 de ese mismo (seccion, vista, pase, slot), ya terminados en la GPU.
// El juego y la GPU dejan de ir a turnos en ese punto (la espera de [parpadeo6] desaparece en los servidos).
//
// GHIDRA (proyecto pjs25, eboot 1.07):
//   - 0xab6080 (pase; param_3[0xb] = bloque de la vista, param_4 = n.o de pase): espera la etiqueta del XPR con 0x8351b0
//     (*(bloque+0x2cd30+pase*0x28) == 1) y luego, por cada seccion de la lista (view+0x100..0x108), llama a 0xa1f290.
//   - 0xa1f290 (seccion, vista, pase): fila = *(vista+0x58) + seccion[0x198]*0x2d0; slot = f(pase+0x20, pase+0x24);
//     bits = fila[slot]. RUTA A (config+0x4c == 0 y (tipo 0/6 o flags+0xcac != 1)): 0xad8bc0(malla, bits, pase, vista).
//     RUTA B: 0xad92f0(malla, fila[f(config+0x44)], bits) con los args en config+0x28 (bufer del pase).
//   - 0xad8bc0: por cada bit c < malla+100 puesto, un DRAW_INDEX_INDIRECT con el V# de malla+0x40 (args del trozo, ESTATICOS
//     de la malla: 0x909460(.., 0x1c, 4, 1, 0x800, malla+0x40)) en el desplazamiento c*0x14 (0x1d0b110), material/tablas de
//     malla+0x50 (estaticos) y la mascara de pase *(malla+0x50)[4][c] >> tipo. NINGUN indice depende del rango del bit ni de
//     datos que la GPU escriba con la mascara de N: con la mascara de N-1 dibuja trozos reales de la malla con sus args
//     reales => sin descuadre posible. La ruta B (0xad92f0) SI indexa por rango de bit sobre un bufer del pase: aqui
//     NUNCA se sirve (va como hoy, con su espera). Ningun dispatch de la GPU lee los bits (cull-nativo.h, paso 2).
//   - Bits: bufer NUEVO por fotograma del arena 0x2f64408 (0x80a510 -> 0x7f9cf0); la tabla (0x2daf0 B) tambien
//     (0xa0d2d0). Por eso la copia N-1 la guarda el emulador (memoria propia, anillo de 3) y el puntero de la fila se
//     cambia a esa copia ANTES de que corra el codigo del juego (gancho de entrada de 0xa1f290, el de parpadeo5/6).
//   - Sombras: las cascadas van por 0xa20750/0xad92f0 (ruta B o su propio cull nativo): no se tocan.
//
// Coherencia / guardas (cada rechazo va por el camino de hoy, con su espera, y se cuenta):
//   - Solo ruta A; misma malla y mismo n.o de trozos que la copia; copia de un bloque de vista anterior (fotograma anterior).
//   - La captura de N (en N+1) solo si el tick de GPU del ultimo cull traducido en N ya acabo (sin esperar), la fila de la
//     tabla de N aun tiene lo que dejamos (el bloque no se reutilizo) y ninguna pagina de esos bits la ha vuelto a usar un
//     cull de un fotograma posterior (sello por pagina: "reutilizadas", debe ser 0).
//   - "descuadres": servidos que no cumplieran ruta A / malla / trozos (imposible por construccion: debe ser 0).
//   - Pops: objetos (claves) y trozos distintos entre N y N-1 por fotograma (en A con lo que lee el juego; en B en la captura).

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
		const bool r = Env1("KYTY_CULL_ANTERIOR");
		if (r) {
			std::printf("[cull-anterior] KYTY_CULL_ANTERIOR=1: ruta A de 0xa1f290 con los bits del cull del fotograma ANTERIOR "
			            "(sin esperar a la GPU); ruta B y sombras como siempre. A/B=%d. Linea [cull-anterior] cada 30 s.\n",
			            Env1("KYTY_CULL_ANTERIOR_AB") ? 1 : 0);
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
[[nodiscard]] inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---- Lado GPU (graphicsRun.cpp, al traducir la etiqueta del cull): su tick y si la GPU ya lo corrio ----
using IsFreeFn = bool (*)(const void* master, uint64_t tick);
inline std::atomic<uint64_t>    g_tick {0};
inline std::atomic<IsFreeFn>    g_is_free {nullptr};
inline std::atomic<const void*> g_master {nullptr};
inline void NoteCullLabel(const void* master, IsFreeFn fn, uint64_t tick) noexcept {
	g_master.store(master, std::memory_order_relaxed);
	g_is_free.store(fn, std::memory_order_relaxed);
	g_tick.store(tick, std::memory_order_release);
}
[[nodiscard]] inline bool TickDone(uint64_t tick) noexcept {
	const IsFreeFn fn = g_is_free.load(std::memory_order_relaxed);
	const void*    m  = g_master.load(std::memory_order_relaxed);
	return tick != 0 && fn != nullptr && m != nullptr && fn(m, tick);
}

// ---- A/B (hilo de render, frontera de fotograma; mismo esquema que cull-prio) ----
constexpr uint32_t HistN = 1000; // 0.1 ms por cubo
struct Side {
	uint64_t frames = 0;
	double   frame_ms = 0, render_ms = 0, parp_ms = 0;
	uint32_t hist[HistN] {};
};
struct State {
	Side    side[2];
	int64_t t0 = 0, last = 0, last_report = 0, last_idle = 0;
	uint64_t last_parp_us = 0;
	bool    skip = true;
};
inline State& S() {
	static State* s = new State;
	return *s;
}
inline std::atomic<int>      g_cur {0};      // 0 = A (como hoy), 1 = B (N-1)
inline std::atomic<uint64_t> g_parp_us {0};  // espera de [parpadeo6] (la suma parpadeo6.h)
// Contadores por lado (hilos del juego).
struct alignas(64) Cnt {
	std::atomic<uint64_t> calls {0}, served {0}, fallback {0}, no_copy {0}, not_done {0}, row_changed {0}, reused {0},
	    mismatch {0}, captured {0}, cap_fail {0}, diff_keys {0}, diff_chunks {0}, compared {0}, path_b {0}, descuadres {0},
	    repeat {0}, alt_keys {0}, alt_chunks {0}, shown_n {0};
};
inline Cnt g_cnt[2];

[[nodiscard]] inline bool ServeNow() noexcept { return On() && (!AbOn() || g_cur.load(std::memory_order_relaxed) == 1); }
[[nodiscard]] inline Cnt& C() noexcept { return g_cnt[ServeNow() ? 1 : 0]; }

// ---- Sello por pagina: (epoca de render, bufer de bits dueno) de la ultima llamada que vio cada pagina ----
// (12-11 v2) Antes el sello era el bloque de vista (view+0x58): el arena REPITE esa direccion entre fotogramas, asi que
// no distinguia fotogramas. Ahora: g_epoch (fronteras de fotograma del hilo de render, monotono) y el bufer dueno.
inline std::atomic<uint64_t> g_epoch {1};
inline constexpr uint32_t PageSlots = 1u << 15;
inline std::atomic<uint64_t>* g_page_tag   = new std::atomic<uint64_t>[PageSlots]();
inline std::atomic<uint64_t>* g_page_epoch = new std::atomic<uint64_t>[PageSlots]();
inline std::atomic<uint64_t>* g_page_owner = new std::atomic<uint64_t>[PageSlots]();
inline uint32_t Mix(uint64_t v) noexcept {
	v ^= v >> 33;
	v *= 0xff51afd7ed558ccdull;
	v ^= v >> 33;
	return static_cast<uint32_t>(v) & (PageSlots - 1u);
}
inline void StampPages(uint64_t at, uint64_t bytes, uint64_t /*table*/) noexcept {
	const uint64_t ep = g_epoch.load(std::memory_order_relaxed);
	for (uint64_t p = at >> 12, e = (at + bytes + 4095u) >> 12; p < e; ++p) {
		const uint32_t i = Mix(p);
		g_page_epoch[i].store(ep, std::memory_order_relaxed);
		g_page_owner[i].store(at, std::memory_order_relaxed);
		g_page_tag[i].store(p, std::memory_order_release);
	}
}
// Alguna pagina vista en una epoca posterior a `epoch` como parte de OTRO bufer de bits (el arena la reutilizo).
[[nodiscard]] inline bool PagesReused(uint64_t at, uint64_t bytes, uint64_t epoch) noexcept {
	for (uint64_t p = at >> 12, e = (at + bytes + 4095u) >> 12; p < e; ++p) {
		const uint32_t i = Mix(p);
		if (g_page_tag[i].load(std::memory_order_acquire) == p && g_page_epoch[i].load(std::memory_order_relaxed) > epoch &&
		    g_page_owner[i].load(std::memory_order_relaxed) != at)
			return true;
	}
	return false;
}

// ---- Copias por clave (nunca se liberan: el juego puede tener un puntero a una de ellas) ----
inline constexpr uint32_t MaxWords = 1024, Ring = 3;
struct Entry {
	std::mutex m;
	uint64_t   mesh = 0;
	uint32_t   words = 0;
	bool       have = false;                 // copy[cur] = bits de un fotograma anterior
	uint32_t   cur = 0;
	uint64_t   copy_epoch = 0;
	std::unique_ptr<uint64_t[]> copy[Ring];
	// Pendiente de capturar (bits de un fotograma servido sin leerlos): su bufer, su epoca y el tick del cull.
	uint64_t   p_at = 0, p_epoch = 0, p_tick = 0;
	// Identidad del fotograma SIN direcciones del juego (el arena las repite): lo que habia en la fila al entrar.
	uint64_t   served_ptr = 0;               // puntero propio puesto en la fila en el fotograma actual (0: no servido)
	uint64_t   guard_epoch = 0;             // epoca de la ultima copia guardada por el camino de hoy
	uint64_t   seen_bits = 0;                // puntero del juego visto en la fila en el fotograma actual
	// (alternancias) lo que el juego vio en los dos fotogramas anteriores de esta clave.
	std::unique_ptr<uint64_t[]> shown[2];
	uint32_t   shown_n = 0, shown_words = 0;
};
inline std::mutex                                        g_map_m;
inline std::unordered_map<uint64_t, std::unique_ptr<Entry>>* g_map = new std::unordered_map<uint64_t, std::unique_ptr<Entry>>;
inline std::atomic<uint64_t>                             g_full {0};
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
[[nodiscard]] inline uint64_t Key(uint64_t section, uint64_t view_obj, uint64_t pass_idx, uint32_t slot, uint32_t pkind) noexcept {
	uint64_t k = section * 0x9e3779b97f4a7c15ull;
	k ^= (view_obj + 0x632be59bd9b4e019ull) * 0xc2b2ae3d27d4eb4full;
	k ^= (pass_idx << 40) ^ (uint64_t {slot} << 20) ^ pkind;
	return k;
}
// Nueva copia en el anillo (no pisa la que el juego pueda estar leyendo) + pops contra la anterior.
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

// (alternancias) Lo que el juego ve en este fotograma para la clave: un trozo que va 1->0->1 o 0->1->0 en tres
// fotogramas seguidos es un parpadeo (una entrada/salida real de camara no vuelve atras al fotograma siguiente).
inline void NoteShown(Entry& e, Cnt& c, const uint64_t* bits, uint32_t words) {
	if (!e.shown[0]) e.shown[0] = std::make_unique<uint64_t[]>(MaxWords), e.shown[1] = std::make_unique<uint64_t[]>(MaxWords);
	if (e.shown_words != words) e.shown_n = 0, e.shown_words = words;
	c.shown_n.fetch_add(1, std::memory_order_relaxed);
	if (e.shown_n >= 2) {
		const uint64_t* s2 = e.shown[1].get(); // hace 2
		const uint64_t* s1 = e.shown[0].get(); // anterior
		uint64_t        alt = 0;
		for (uint32_t w = 0; w < words; ++w) alt += static_cast<uint64_t>(std::popcount(~(s2[w] ^ bits[w]) & (s1[w] ^ bits[w])));
		if (alt != 0) c.alt_keys.fetch_add(1, std::memory_order_relaxed), c.alt_chunks.fetch_add(alt, std::memory_order_relaxed);
	}
	std::swap(e.shown[0], e.shown[1]);
	std::memcpy(e.shown[0].get(), bits, words * 8u);
	if (e.shown_n < 2) ++e.shown_n;
}

// Hilo de render, cada frontera de fotograma. idle_ns = LiveControl::g_render_idle_ns.
inline void Report(int64_t now);
inline void OnFrame(int64_t idle_ns) {
	if (!On()) return;
	auto&          s  = S();
	const int64_t  now = NowNs();
	const uint64_t pu  = g_parp_us.load(std::memory_order_relaxed);
	if (s.t0 == 0) {
		s.t0 = s.last = s.last_report = now, s.last_idle = idle_ns, s.last_parp_us = pu;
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
		Side& x = s.side[cur];
		++x.frames, x.frame_ms += frame, x.render_ms += frame - (idle > 0 ? idle : 0), x.parp_ms += parp;
		const auto i = static_cast<uint32_t>(frame * 10.0);
		++x.hist[i < HistN ? i : HistN - 1];
	}
	s.skip       = false;
	const int nc = AbOn() ? static_cast<int>(((now - s.t0) / 5'000'000'000ll) & 1) : 1;
	if (nc != cur) g_cur.store(nc, std::memory_order_relaxed), s.skip = true;
	if (now - s.last_report >= 30'000'000'000ll) Report(now);
}

inline void Report(int64_t now) {
	auto&       s  = S();
	const auto  p99 = [](const Side& x) {
		if (x.frames == 0) return 0.0;
		const uint64_t lim = x.frames - x.frames / 100;
		uint64_t       acc = 0;
		for (uint32_t i = 0; i < HistN; ++i)
			if ((acc += x.hist[i]) >= lim) return (i + 1) * 0.1;
		return 100.0;
	};
	const auto avg = [](double v, uint64_t n) { return n ? v / static_cast<double>(n) : 0.0; };
	const auto L   = [](const std::atomic<uint64_t>& a) { return static_cast<unsigned long long>(a.load(std::memory_order_relaxed)); };
	const Side& a = s.side[0];
	const Side& b = s.side[1];
	const Cnt&  ca = g_cnt[0];
	const Cnt&  cb = g_cnt[1];
	const double fa = avg(a.frame_ms, a.frames), fb = avg(b.frame_ms, b.frames);
	const auto  pf = [&](const std::atomic<uint64_t>& v, const Side& x) { return avg(static_cast<double>(v.load(std::memory_order_relaxed)), x.frames); };
	std::printf("[cull-anterior] A/B acumulado (A = bits de N esperando a la GPU, B = bits de N-1): fotograma A %.2f | B %.2f ms "
	            "(B-A %+.2f; %llu/%llu fot); render A %.2f | B %.2f ms; espera del juego parpadeo6 A %.2f | B %.2f ms/fot; p99 A %.1f | "
	            "B %.1f ms; objetos distintos entre N y N-1 por fotograma A %.1f | B %.1f (trozos A %.1f | B %.1f; comparados/fot A %.1f "
	            "| B %.1f) | B: llamadas %llu, servidos N-1 %llu (repetidos en el mismo fot %llu), por el camino de hoy %llu (sin copia %llu, GPU de N-1 sin acabar %llu, "
	            "sin uso %llu, reutilizadas %llu, malla/trozos distintos %llu, ruta B %llu), capturas %llu (fallidas %llu); "
	            "DESCUADRES %llu (debe ser 0); A: llamadas %llu, ruta B %llu; tabla llena %llu\n",
	            fa, fb, fb - fa, static_cast<unsigned long long>(a.frames), static_cast<unsigned long long>(b.frames),
	            avg(a.render_ms, a.frames), avg(b.render_ms, b.frames), avg(a.parp_ms, a.frames), avg(b.parp_ms, b.frames), p99(a), p99(b),
	            pf(ca.diff_keys, a), pf(cb.diff_keys, b), pf(ca.diff_chunks, a), pf(cb.diff_chunks, b), pf(ca.compared, a),
	            pf(cb.compared, b), pf(ca.alt_keys, a), pf(cb.alt_keys, b), pf(ca.alt_chunks, a), pf(cb.alt_chunks, b), L(cb.calls),
	            L(cb.served), L(cb.repeat), L(cb.fallback), L(cb.no_copy), L(cb.not_done), L(cb.row_changed),
	            L(cb.reused), L(cb.mismatch), L(cb.path_b), L(cb.captured), L(cb.cap_fail),
	            static_cast<unsigned long long>(ca.descuadres.load(std::memory_order_relaxed) + cb.descuadres.load(std::memory_order_relaxed)),
	            L(ca.calls), L(ca.path_b), static_cast<unsigned long long>(g_full.load(std::memory_order_relaxed)));
	std::fflush(stdout);
	s.last_report = now;
}

} // namespace CullAnterior
