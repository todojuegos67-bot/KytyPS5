#pragma once
// (cull-prio-seg) KYTY_CULL_PRIO_SEG: version SEGURA de cull-prio (local/cull-prio.h), solo como interruptor EN VIVO de
// KYTY_CONVAR_AB (p. ej. KYTY_CONVAR_AB=base|KYTY_CULL_PRIO_SEG=1). Apagado por defecto (sin esa ventana vale 0).
//
// Causa del destello de cull-prio (12-11): adelantaba la DCB del cull de la cola 0 sobre CUALQUIER ACB que tuviera el
// turno de la ronda, tambien sobre ACB que el juego ENVIO ANTES que ese cull. En el PS5 las colas van a la vez y un ACB
// enviado antes ya esta corriendo cuando entra el cull; el juego no pone WAIT_REG_MEM entre ellos (confia en ese orden de
// llegada), asi que el "ready" de cull-prio (sin bloqueo + CanProcessSubmission) no veia la dependencia: el cull (y la
// etiqueta que espera 0xa1f290) se traducia antes que el ACB anterior y (a) leia lo que ese ACB aun no habia escrito
// (RAW: entradas del fotograma viejo) o (b) pisaba lo que ese ACB aun tenia que leer (WAR). Una sombra sin su lista de
// visibles un fotograma = destello blanco.
//
// Regla segura (imposible por construccion leer datos de otro orden que el del PS5): el cull solo se adelanta sobre ACB
// enviados DESPUES de el (numero global de envio, GuestGpu::Enqueue, bajo el mismo cerrojo). Si en cualquier cola de
// computo hay pendiente (aunque sea a medias) un envio anterior al cull, NO se adelanta (motivo "acb-anterior"). Con
// eso el orden de traduccion respeta el orden de llegada de todo lo enviado antes: lo que un ACB anterior escribe ya esta
// escrito, y lo que lee aun no esta pisado. Un ACB posterior del que dependa el cull solo puede estar ordenado por
// etiqueta: el cull se bloquea en su WAIT_REG_MEM (cuenta "bloqueado dentro") y sigue el turno normal, como en el PS5.
//
// Modo verificacion (siempre que el interruptor vale 1): en cada adelanto se recorren ENTERAS todas las colas de computo
// (no solo la cabeza) buscando cualquier envio con numero menor que el del cull: cada uno es un "peligro" (TIENE que
// dar 0). Linea "[cull-prio-seg]" cada 30 s.

#include <atomic>
#include <cstdint>
#include <cstdio>

#include "local/ab-interruptores.h"

namespace CullPrioSeg {

[[nodiscard]] inline bool Active() noexcept {
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* slot = AbInterruptores::Slot("KYTY_CULL_PRIO_SEG");
	return slot->load(std::memory_order_relaxed) == 1;
}

struct State {
	uint64_t frames = 0, culls_vistos = 0, adelantos = 0, den_acb_anterior = 0, den_bloqueado = 0, den_frontera = 0,
	         bloqueado_dentro = 0, peligros = 0, viejo_habria_saltado = 0;
	int64_t  last_report = 0;
};
inline State& S() {
	static State* s = new State;
	return *s;
}

// Hilo de render, bajo el cerrojo de las colas.
inline void NoteSeen() { ++S().culls_vistos; }
inline void NoteDenyOlder() { ++S().den_acb_anterior, ++S().viejo_habria_saltado; }
inline void NoteDenyBlocked() { ++S().den_bloqueado; }
inline void NoteDenyBoundary() { ++S().den_frontera; }
inline void NoteAhead() { ++S().adelantos; }
inline void NoteBlockedInside() { ++S().bloqueado_dentro; }
inline void NoteHazard(uint64_t n) { S().peligros += n; }

inline void OnFrame(int64_t now_ns) {
	auto& s = S();
	if (s.culls_vistos == 0 && s.adelantos == 0) return; // nunca encendido
	if (Active()) ++s.frames;
	if (s.last_report == 0) s.last_report = now_ns;
	if (now_ns - s.last_report < 30'000'000'000ll) return;
	s.last_report = now_ns;
	const double f = s.frames ? static_cast<double>(s.frames) : 1.0;
	std::printf("[cull-prio-seg] culls vistos %llu | adelantos %llu (%.2f/fot) | denegados: acb-anterior %llu (%.2f/fot; el "
	            "cull-prio viejo los habria saltado), bloqueado %llu, frontera %llu | bloqueados dentro %llu | PELIGROS %llu "
	            "(debe ser 0)\n",
	            static_cast<unsigned long long>(s.culls_vistos), static_cast<unsigned long long>(s.adelantos),
	            static_cast<double>(s.adelantos) / f, static_cast<unsigned long long>(s.den_acb_anterior),
	            static_cast<double>(s.den_acb_anterior) / f, static_cast<unsigned long long>(s.den_bloqueado),
	            static_cast<unsigned long long>(s.den_frontera), static_cast<unsigned long long>(s.bloqueado_dentro),
	            static_cast<unsigned long long>(s.peligros));
	std::fflush(stdout);
}

} // namespace CullPrioSeg
