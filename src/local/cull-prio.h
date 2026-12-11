#pragma once
// (cull-prio) KYTY_CULL_PRIO (encendido por defecto desde 12-10; =0 lo apaga): el hilo de render atiende la DCB del cull del XPR
// (cola 0, forma Serie1::Cull: dispatches + etiqueta, sin draws/IB/flip) ANTES que las colas de computo (ACB) pendientes
// cuando la cola 0 la tiene en cabeza. Una sola cola de GPU; el orden DENTRO de cada cola no cambia nunca (FIFO de la
// cola 0 intacto: no adelanta a ninguna DCB del fotograma anterior). Entre colas distintas el PS5 no garantiza orden
// salvo por etiquetas/WAIT_REG_MEM: si la DCB del cull esta bloqueada (su WAIT_REG_MEM no cumplido) o la frontera de
// fotograma no lo permite (CanProcessSubmission), NO se adelanta ("no adelantados por dependencia"); si se adelanta y
// se bloquea dentro (su espera depende de un ACB de delante), cuenta como "intentado y bloqueado" y sigue el turno normal.
//
// Por que no se adelanta a las DCB del fotograma anterior (Ghidra + datos):
//   - 0xa0de50 pone a 0 la etiqueta de vista (*(view+0x120)+0x120/+0x1c0) y graba XPRPreRender (0xa04ed0 flags 2,
//     contexto grafico 0x9035e0) -> KickoffSubmitJob 0xa08ae0 -> SubmitJob 0xa18840 -> sce::Agc::submitGraphics: cola 0.
//     El job 0xa0a980 espera 20 etiquetas (0x8351b0) de la cadena Hi-Z CS ff095e4db6ee5511 -> LOD 0xa1f600 -> cull
//     0xa1f930 en la cola asincrona q49; esa cadena (un ACB de ~30K dwords) espera con WAIT_REG_MEM la etiqueta de FIN
//     del fotograma anterior (partial flushes + RELEASE_MEM + WAIT_REG_MEM sobre si mismo + etiqueta, al final de la
//     ultima DCB, detras del post-proceso/UI): depende de TODO el fotograma N-1, no solo del pase que escribe la
//     profundidad. Partir las DCB N-1 por la profundidad no adelanta esa etiqueta; adelantarla seria cambiar la
//     sincronizacion del juego (la etiqueta de fin tambien protege los anillos por fotograma).
//   - Misma cola 0 = orden implicito en el PS5 (sin etiqueta): la Hi-Z lee la profundidad / HiZ del fotograma anterior
//     (local/serie1.h, seguimiento de ticks), escrita por esas DCB.
// KYTY_CULL_PRIO_AB=1: ventanas de 5 s A (orden normal) / B (prioridad) en la misma partida. Linea "[cull-prio]" cada 30 s.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace CullPrio {

[[nodiscard]] inline bool Env1(const char* name) noexcept {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] == '1' && v[1] == '\0';
}
[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		// (12-10, A/B en vivo log 20261210-205526-983: B-A -0.73/-0.94 ms, p99 26.3->23.4, orden violado 0) encendido por
		// defecto; KYTY_CULL_PRIO=0 lo apaga sin compilar.
		const char* v = std::getenv("KYTY_CULL_PRIO");
		const bool  r = v != nullptr && v[0] == '1'; // (12-11 09:56) APAGADO por defecto: el usuario lo confirmo como causa de destellos blancos de un fotograma (sombra perdida); KYTY_CULL_PRIO=1 lo enciende
		if (r) {
			std::printf("[cull-prio] KYTY_CULL_PRIO=1: la DCB del cull (cola 0, en cabeza) va antes que las colas de computo "
			            "pendientes; el orden dentro de cada cola no cambia. A/B=%d\n",
			            Env1("KYTY_CULL_PRIO_AB") ? 1 : 0);
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}
[[nodiscard]] inline bool AbOn() noexcept {
	static const bool on = On() && Env1("KYTY_CULL_PRIO_AB");
	return on;
}

[[nodiscard]] inline int64_t NowNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

constexpr uint32_t HistN = 1000; // 0.1 ms por cubo, hasta 100 ms
struct Side {
	uint64_t frames = 0;
	double   frame_ms = 0, render_ms = 0, parp_ms = 0;
	uint32_t hist[HistN] {};
	uint64_t cull_n = 0;
	double   cull_ms = 0;
	uint64_t ahead = 0, dep = 0, tried_blocked = 0, culls = 0;
};
struct State {
	Side     side[2];
	int      cur = 0;                 // 0 = A, 1 = B (lo lee el hilo de render)
	int64_t  t0 = 0, last = 0, last_report = 0;
	int64_t  last_idle = 0;
	uint64_t last_parp_us = 0;
	bool     skip = true;             // primer fotograma de cada ventana: no se cuenta
	uint64_t last_q0_serial = 0;
	uint64_t violated = 0;
};
inline State& S() {
	static State* s = new State;
	return *s;
}

// Espera del juego en 0xa1f290 (parpadeo6), acumulada sin reiniciar (la suma parpadeo6.h).
inline std::atomic<uint64_t> g_parp_us {0};

// Hilo de render, bajo el cerrojo de las colas: hoy se prioriza (B, o siempre sin A/B).
[[nodiscard]] inline bool Active() noexcept { return On() && (!AbOn() || S().cur == 1); }

inline void NoteAhead() { ++S().side[S().cur].ahead; }
inline void NoteDep() { ++S().side[S().cur].dep; }
inline void NoteTriedBlocked() { ++S().side[S().cur].tried_blocked; }
// Cada cull de la cola 0 acabado: latencia en cola -> etiqueta (Enqueue -> fin de su traduccion).
inline void NoteCull(int64_t enqueue_ns) {
	auto&         s   = S().side[S().cur];
	const int64_t now = NowNs();
	++s.culls;
	if (enqueue_ns > 0 && now > enqueue_ns && now - enqueue_ns < 200'000'000ll)
		++s.cull_n, s.cull_ms += static_cast<double>(now - enqueue_ns) / 1e6;
}
// Cada submission de la cola 0 sacada de su cola: el serial no puede bajar (re-trozos repiten el mismo).
inline void NoteQ0Pop(uint64_t serial) {
	auto& s = S();
	if (serial < s.last_q0_serial) ++s.violated;
	else s.last_q0_serial = serial;
}

inline void Report(int64_t now) {
	auto&      s   = S();
	const Side& a  = s.side[0];
	const Side& b  = s.side[1];
	const auto p99 = [](const Side& x) {
		if (x.frames == 0) return 0.0;
		const uint64_t lim = x.frames - x.frames / 100;
		uint64_t       acc = 0;
		for (uint32_t i = 0; i < HistN; ++i)
			if ((acc += x.hist[i]) >= lim) return (i + 1) * 0.1;
		return 100.0;
	};
	const auto avg  = [](double v, uint64_t n) { return n ? v / static_cast<double>(n) : 0.0; };
	const double fa = avg(a.frame_ms, a.frames), fb = avg(b.frame_ms, b.frames);
	std::printf("[cull-prio] A/B acumulado: fotograma A %.2f ms | B %.2f ms | B-A %+.2f ms (%llu/%llu fot); render A %.2f | B %.2f; "
	            "espera del juego [parpadeo6] A %.2f | B %.2f ms/fot; p99 A %.1f | B %.1f; latencia cola1 (en cola->etiqueta) "
	            "A %.2f | B %.2f ms; culls/fot A %.2f | B %.2f; adelantados/fot B %.2f (A habria %.2f); no adelantados por "
	            "dependencia/fot B %.2f (A %.2f); adelantados y bloqueados dentro/fot B %.2f; orden violado %llu\n",
	            fa, fb, fb - fa, static_cast<unsigned long long>(a.frames), static_cast<unsigned long long>(b.frames),
	            avg(a.render_ms, a.frames), avg(b.render_ms, b.frames), avg(a.parp_ms, a.frames), avg(b.parp_ms, b.frames),
	            p99(a), p99(b), avg(a.cull_ms, a.cull_n), avg(b.cull_ms, b.cull_n), avg(static_cast<double>(a.culls), a.frames),
	            avg(static_cast<double>(b.culls), b.frames), avg(static_cast<double>(b.ahead), b.frames),
	            avg(static_cast<double>(a.ahead), a.frames), avg(static_cast<double>(b.dep), b.frames),
	            avg(static_cast<double>(a.dep), a.frames), avg(static_cast<double>(b.tried_blocked), b.frames),
	            static_cast<unsigned long long>(s.violated));
	std::fflush(stdout);
	s.last_report = now;
}

// Hilo de render, en cada frontera de fotograma (bajo el cerrojo de las colas). idle_ns = LiveControl::g_render_idle_ns.
inline void OnFrame(int64_t idle_ns) {
	if (!On()) return;
	auto&         s   = S();
	const int64_t now = NowNs();
	const uint64_t pu = g_parp_us.load(std::memory_order_relaxed);
	if (s.t0 == 0) {
		s.t0 = s.last = s.last_report = now, s.last_idle = idle_ns, s.last_parp_us = pu;
		return;
	}
	const double frame  = static_cast<double>(now - s.last) / 1e6;
	const double idle   = static_cast<double>(idle_ns - s.last_idle) / 1e6;
	const double parp   = static_cast<double>(pu - s.last_parp_us) / 1000.0;
	s.last = now, s.last_idle = idle_ns, s.last_parp_us = pu;
	if (!s.skip && frame > 0 && frame < 1000) {
		Side& x = s.side[s.cur];
		++x.frames, x.frame_ms += frame, x.render_ms += frame - (idle > 0 ? idle : 0), x.parp_ms += parp;
		const auto i = static_cast<uint32_t>(frame * 10.0);
		++x.hist[i < HistN ? i : HistN - 1];
	}
	s.skip       = false;
	const int nc = AbOn() ? static_cast<int>(((now - s.t0) / 5'000'000'000ll) & 1) : 1;
	if (nc != s.cur) s.cur = nc, s.skip = true;
	if (now - s.last_report >= 30'000'000'000ll) Report(now);
}

} // namespace CullPrio
