#pragma once
// (corte-acb, 12-14) KYTY_CORTE_ACB=1 (con el modo 4, KYTY_PAR_RENDER=N; KYTY_CORTE_PAR ya no hace falta; apagado por defecto). En vivo: "KYTY_CORTE_ACB_AB"
// en KYTY_CONVAR_AB (B = las ACB nuevas se entregan al trabajador; A = traduccion de siempre en el hilo de render).
// Medida que lo motiva (log 20261214-024958-726, zona pesada, KYTY_CORTE_PAR solo): el hilo de render pasa 3.46 ms/fot en
// las colas de computo (73.9 envios ACB/fot, [fuera-region]), fuera de la region paralela; el mecanismo de envio3 (Kyty.Acb2:
// traduce cada ACB con un Recorder propio, el render la entrega EN ORDEN y la re-valida con el mismo CommitSegments que el
// modo 4: EffectsLog, lecturas limpias, chain reads, esperas, H1 en Before; lo que no valida se re-traduce por el camino
// normal) estaba vetado con el modo 4 por tres cosas, resueltas aqui:
//   1. un registro de efectos por hilo: ahora Spec::t_effects2 duplica cada escritura en el registro del otro (lo que el
//      render escribe al entregar DCB llega a las ACB en vuelo y lo que escribe al entregar ACB a los trozos del modo 4);
//   2. ranura de paquetes y papel del catalogo: el traductor de Acb2 usaba el 0, el mismo que el trabajador 0 del modo 4
//      (destruccion de buferes en uso); ahora el primero libre tras los trabajadores (y su verificador);
//   3. orden de un solo hilo (orden-acb, crash 0x9a44c8): un hueco de etiqueta (EOP/EOS/RELEASE_MEM/...) de una entrega
//      del modo 4 con una ACB entregada sin confirmar hacia SuspendPm4 dentro de RunHole (EXIT_IF). Ahora el hueco se
//      bloquea ANTES de ejecutarlo (un solo paquete: nada aplicado), la DCB vuelve a la cola sin bloquear, la ACB se
//      confirma (espera forzada a Acb2) y la DCB sigue desde ese hueco.
// KYTY_CORTE_VERIFICA=1: el traductor de verificacion tambien en las ACB (cada segmento re-traducido en el render y
// comparado por contenido; debe dar 0 diferencias).
// Linea [corte-acb] cada ~5 s: ms/fot por categoria (ACB, DCB fuera del bucle de trozos, "resto" del hilo principal).
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "local/ab-interruptores.h"

namespace CorteAcb {

[[nodiscard]] inline bool ParEnv() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_PAR");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
[[nodiscard]] inline bool Env() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_ACB");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
[[nodiscard]] inline bool AbConfigured() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		return v != nullptr && std::strstr(v, "KYTY_CORTE_ACB_AB") != nullptr;
	}();
	return on;
}
// (corte-acb3) El modo 4 de las colas de computo (sin Kyty.Acb2) junto al de la cola grafica: KYTY_CORTE_ACB=1 (o ventanas
// que lo nombran) con el modo 4 (KYTY_PAR_RENDER=N, con o sin KYTY_CORTE_PAR).
// (corte-acb-m4, 12-14) Antes exigia KYTY_CORTE_PAR=1, que trae la pasada de estado en orden que se come la ganancia del modo
// 4. Nada del camino de las ACB depende de KYTY_CORTE_PAR (auditado: pasada de estado de la cola de computo sin plan de
// cortes, un trozo por ACB; ranuras tras los trabajadores y el verificador; CorteLimpias/CorteAnillo/H1 en la entrega; After
// anota sus escrituras GPU en los OTROS registros, corte-acb4; registro de la cola grafica activo en todo trozo porque sin A/B
// ParRender::Armed() es siempre cierto, mas estricto que KYTY_CORTE_PAR, cuyos trozos sin armar no tenian registro). Que el
// modo 4 este realmente puesto lo decide la creacion (gpu->m_speculation).
[[nodiscard]] inline bool ModeEnv() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_RENDER");
		return ParEnv() || (v != nullptr && std::strtol(v, nullptr, 10) > 0);
	}();
	return on;
}
[[nodiscard]] inline bool Wanted() { return ModeEnv() && (Env() || AbConfigured()); }
// Encendido AHORA (solo decide si una ACB nueva se entrega; lo ya entregado se confirma siempre).
[[nodiscard]] inline bool On() {
	if (!Wanted()) return false;
	if (AbConfigured()) {
		static std::atomic<int>* slot = nullptr;
		return AbInterruptores::Cached(slot, "KYTY_CORTE_ACB_AB") != 0;
	}
	return true;
}

// Categorias del "resto" del hilo principal del modo 4 (traduccion normal dentro del bucle de trozos), por que el trozo no
// estaba en un trabajador cuando el render llego (Speculation::LastMiss).
enum Miss : uint32_t { MissRenderSeg, MissPassLate, MissPassBroken, MissNoEntry, MissNoChunk, MissKinds };
// Categorias de las DCB fuera del bucle de trozos (ligeras empujadas y no empujadas) segun su plan de cortes.
enum Light : uint32_t { LightSafeMid, LightSafeSmall, LightUnsafe, LightOpaque, LightKinds };

struct Totals {
	std::atomic<uint64_t> acb_ns {0}, acb_n {0};            // tiempo del render en envios ACB (todo Process)
	std::atomic<uint64_t> commit_ns {0}, commits {0};       // entrega de lo traducido por Acb2 (sin la espera)
	std::atomic<uint64_t> wait_ns {0}, waits {0};           // esperas del render a Acb2
	std::atomic<uint64_t> normal_ns {0}, normals {0};       // traduccion normal de ACB en el render (sin entregar / caidas)
	std::atomic<uint64_t> miss_c_ns {0}, miss_c {0}, partly {0}; // (corte-acb3) intentos sin trozo listo; entregadas en parte
	std::atomic<uint64_t> hole_blocks {0};                  // huecos de etiqueta del modo 4 retenidos hasta confirmar la ACB
	std::atomic<uint64_t> vf_segs {0}, vf_dif {0};          // verificacion de ACB: segmentos y segmentos con diferencias
	std::atomic<uint64_t> frames {0}, frames_b {0};
	std::array<std::atomic<uint64_t>, LightKinds> light_ns {}, light_n {};
	std::array<std::atomic<uint64_t>, MissKinds>  miss_ns {}, miss_n {};
};
inline Totals g;

inline void Add(std::atomic<uint64_t>& a, uint64_t v = 1) { a.fetch_add(v, std::memory_order_relaxed); }

// En la frontera de fotograma del hilo de render. `moved_ms`/`lost_ms`: lo de [envio3] (Acb2 conservado / tirado).
inline void Frame(bool b_window) {
	if (!Wanted()) return;
	Add(g.frames);
	if (b_window) Add(g.frames_b);
}
template <typename Extra>
inline void MaybePrint(Extra&& extra) {
	if (!Wanted()) return;
	const uint64_t frames = g.frames.load(std::memory_order_relaxed);
	if (frames < 300) return;
	auto        take = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const auto  fb   = take(g.frames_b);
	const double f   = static_cast<double>(take(g.frames));
	auto        ms   = [&](std::atomic<uint64_t>& a) { return static_cast<double>(take(a)) / 1e6 / f; };
	auto        per  = [&](std::atomic<uint64_t>& a) { return static_cast<double>(take(a)) / f; };
	const double acb = ms(g.acb_ns), acb_n = per(g.acb_n), com = ms(g.commit_ns), com_n = per(g.commits),
	             wt = ms(g.wait_ns), wt_n = per(g.waits), nor = ms(g.normal_ns), nor_n = per(g.normals);
	const double hb = per(g.hole_blocks);
	const auto   vs = take(g.vf_segs), vd = take(g.vf_dif);
	double       l[LightKinds], ln[LightKinds], m[MissKinds], mn[MissKinds];
	for (uint32_t i = 0; i < LightKinds; ++i) l[i] = ms(g.light_ns[i]), ln[i] = per(g.light_n[i]);
	for (uint32_t i = 0; i < MissKinds; ++i) m[i] = ms(g.miss_ns[i]), mn[i] = per(g.miss_n[i]);
	const double mc = ms(g.miss_c_ns), mc_n = per(g.miss_c), pa = per(g.partly);
	std::printf("[corte-acb] %s (%llu de %.0f fot en B), por fotograma: ACB en el hilo de render %.2f ms (%.1f envios) = "
	            "entrega de lo del trabajador %.2f (%.1f; en parte %.1f) + esperas al trabajador %.2f (%.1f) + intentos sin "
	            "trozo listo %.2f (%.1f) + traduccion normal/re-traducido %.2f (%.1f) + resto %.2f; verificacion ACB %llu "
	            "segmentos, con DIFERENCIAS %llu\n",
	            Env() ? "PUESTO" : AbConfigured() ? "en ventanas KYTY_CORTE_ACB_AB" : "apagado",
	            static_cast<unsigned long long>(fb), f, acb, acb_n, com, com_n, pa, wt, wt_n, mc, mc_n, nor, nor_n,
	            acb - com - wt - mc - nor, static_cast<unsigned long long>(vs), static_cast<unsigned long long>(vd));
	(void)hb;
	// (corte-acb-m4) La verificacion por contenido de los segmentos ACB (KYTY_PAR_VERIFICA=1 o KYTY_CORTE_VERIFICA=1), aparte.
	if (vs != 0)
		std::printf("[corte-acb] verificacion ACB por contenido: verificados %llu, con diferencias %llu\n",
		            static_cast<unsigned long long>(vs), static_cast<unsigned long long>(vd));
	std::printf("[corte-acb] DCB fuera del bucle de trozos (traduccion normal en el render), por plan: seguro 64-255 "
	            "(KYTY_CORTE_PAR2 las lleva) %.2f ms (%.1f), solo seguros <64 %.2f ms (%.1f), sin segmento seguro (heredan SH) "
	            "%.2f ms (%.1f), opacas (IB/paquete desconocido) %.2f ms (%.1f)\n",
	            l[LightSafeMid], ln[LightSafeMid], l[LightSafeSmall], ln[LightSafeSmall], l[LightUnsafe], ln[LightUnsafe],
	            l[LightOpaque], ln[LightOpaque]);
	std::printf("[corte-acb] resto del hilo principal (traduccion normal dentro del bucle de trozos) por causa: segmento "
	            "del render (plan) %.2f ms (%.1f), pasada de estado aun no llego %.2f ms (%.1f), pasada rota %.2f ms (%.1f), "
	            "DCB sin entrada %.2f ms (%.1f), pasada hecha sin ese trozo %.2f ms (%.1f)",
	            m[MissRenderSeg], mn[MissRenderSeg], m[MissPassLate], mn[MissPassLate], m[MissPassBroken], mn[MissPassBroken],
	            m[MissNoEntry], mn[MissNoEntry], m[MissNoChunk], mn[MissNoChunk]);
	extra(f);
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace CorteAcb
