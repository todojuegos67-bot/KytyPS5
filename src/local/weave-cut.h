#pragma once
// wolv-weave-b (2g, 2h): el corte de un envio en parcelas (el lector) y su orden en el hilo GPU (el empalme), sin
// dependencias del renderizador para que la simulacion (tools/weave-b/sim-camino) use este mismo texto
// (graphics/guest_gpu/weaveTurn.cpp los usa). Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2):
// scout.cpp (el corte) y weave-turn.inc (el orden de apertura).

#include "weave-walk.h"

#include <cstdint>

namespace Weave::Cut {

// Paquetes que cambian registros por un camino que el lector no sigue (un salto a otro bufer, el control de contexto,
// registros leidos de memoria): tras ellos el lector deja de estar en paso. CLEAR_STATE y el NOP de estado de contexto
// (R_CONTEXT_STATE) si los sigue (Ops::StateOnly: solo cambian registros).
inline constexpr uint32_t RContextState = 0x1A;
inline constexpr uint32_t OpClearState = 0x12, OpContextControl = 0x28, OpIndirectBufferConst = 0x33,
                          OpIndirectBuffer = 0x3F, OpSetShRegIndirect = Walk::OpSetShRegIndirect,
                          OpSetUconfigRegIndirect = Walk::OpSetUconfigRegIndirect,
                          OpSetContextRegIndirect = Walk::OpSetContextRegIndirect;
// (18/12 d) Los draws indirectos: el hilo GPU deja en el estado el registro de START_INST, las instancias y los SGPR de
// usuario del indice de draw y de la instancia inicial (leidos de los argumentos en memoria). El lector los sigue
// (StateOnly); si no puede (predicado, memoria ilegible), pierde el paso. Antes el lector no los seguia y el siguiente
// empalme veia "registros:m_sh_ctx".
inline constexpr uint32_t OpDrawIndirect = 0x24, OpDrawIndexIndirect = 0x25, OpDrawIndirectMulti = 0x2C,
                          OpDrawIndexIndirectMulti = 0x38;
[[nodiscard]] constexpr bool IndirectDraw(uint32_t opcode) noexcept {
	return opcode == OpDrawIndirect || opcode == OpDrawIndexIndirect || opcode == OpDrawIndirectMulti ||
	       opcode == OpDrawIndexIndirectMulti;
}
[[nodiscard]] constexpr bool LosesStep(uint32_t opcode) noexcept {
	return opcode == OpIndirectBuffer || opcode == OpIndirectBufferConst || opcode == OpContextControl || opcode == OpSetShRegIndirect || opcode == OpSetUconfigRegIndirect ||
	       opcode == OpSetContextRegIndirect || IndirectDraw(opcode);
}

// (18/12) Un dispatch (0x15 directo, 0x16 indirecto) cambia el tamano de ola del CS (m_sh_ctx, SetCsWaveSize): el
// lector lo aplica (StateOnly); con predicado (o un SET_BASE con predicado) no sabe si el hilo GPU lo ejecuta: pierde
// el paso.
inline constexpr uint32_t OpDispatchDirect = 0x15, OpDispatchIndirect = 0x16;
[[nodiscard]] constexpr bool LosesStepPredicated(uint32_t header) noexcept {
	const uint32_t op = Walk::Opcode(header);
	return (header & 1u) != 0 && (op == OpDispatchDirect || op == OpDispatchIndirect || op == Walk::OpSetBase);
}

// El lector sobre la copia de un envio, [0, total): Ops da Stopping(), Register(p, left, taken) (false: el manejador
// no pudo; el estado del lector ya no vale), Marker(id), Draw(at) (un draw directo en el dword `at`: abre una parcela si
// no hay una; false: no hay hueco, parar), Close(at, draws) (cierra la abierta antes del dword `at`, con sus draws), StateOnly(p, dwords) (un paquete
// que el worker no toma pero que solo cambia registros: el lector lo aplica, true; si no, false). Una parcela
// se cierra tambien a `max_draws` draws. True: el lector sigue en paso al final del envio.
template <class Ops>
[[nodiscard]] bool Run(const uint32_t* data, uint32_t total, uint32_t max_draws, Ops& ops) {
	uint32_t draws = 0;
	const auto close = [&](uint32_t at) {
		if (draws != 0) ops.Close(at, draws);
		draws = 0;
	};
	for (uint32_t pos = 0; pos < total;) {
		if (ops.Stopping()) {
			close(pos);
			return false;
		}
		const uint32_t* p      = data + pos;
		const uint32_t  header = p[0];
		const uint32_t  left   = total - pos;
		if ((header >> 30u) == 0u) { // tipo 0: el hilo GPU lo salta; el worker no lo toma
			close(pos);
			const uint32_t skip = ((header >> 16u) & 0x3fffu) + 2u;
			pos += skip < left ? skip : left;
			continue;
		}
		if ((header >> 30u) != 3u) { // relleno (0x80000000) u otro: el worker no lo toma
			close(pos);
			pos++;
			continue;
		}
		const uint32_t dwords = Walk::Length(header);
		if (dwords > left) {
			close(pos);
			return false;
		}
		const auto packet = Walk::Classify(p, left);
		switch (packet.kind) {
			case Walk::Kind::Register: {
				uint32_t taken = 0;
				if (!ops.Register(p, left, taken) || taken == 0 || taken > left) {
					close(pos);
					return false;
				}
				pos += taken;
				continue;
			}
			case Walk::Kind::Indirect:
				// wolv-weave-b: el lector aplica la lista (StateOnly) y la parcela sigue (el worker tambien la aplica);
				// si no puede, la cierra aqui y pierde el paso.
				if (ops.StateOnly(p, dwords)) break;
				close(pos);
				return false;
			case Walk::Kind::Marker: ops.Marker(packet.marker); break;
			case Walk::Kind::Skip: break;
			case Walk::Kind::Flush: break; // (18/12) solo una barrera: los registros no cambian
			case Walk::Kind::Draw:
				if (!ops.Draw(pos)) {
					close(pos);
					return false;
				}
				if (++draws >= max_draws) close(pos + dwords);
				break;
			case Walk::Kind::Dispatch:
				// wolv-weave-c (paso 5): un dispatch directo dentro de la parcela (como un draw), si los Ops lo dejan; el
				// lector aplica lo que cambia del estado (la ola del CS, StateOnly). Si no, lo de antes (Cut).
				if constexpr (requires { ops.Dispatches(); }) {
					if (ops.Dispatches()) {
						// (Draw antes: el estado de la parcela es el de ANTES de su primer paquete, el que compara el
						// hilo GPU al abrir; luego la ola de este dispatch.)
						if (!ops.Draw(pos)) {
							close(pos);
							return false;
						}
						++draws;
						if (!ops.StateOnly(p, dwords)) {
							close(pos + dwords);
							return false;
						}
						if (draws >= max_draws) close(pos + dwords);
						break;
					}
				}
				[[fallthrough]];
			case Walk::Kind::Cut:
				close(pos);
				if (ops.StateOnly(p, dwords)) break;
				if (LosesStep(Walk::Opcode(header)) || LosesStepPredicated(header)) return false;
				break;
		}
		pos += dwords;
	}
	close(total);
	return true;
}

// El hilo GPU en el paquete `packet` del bufer `base` del envio `sequence`: las parcelas publicadas desde `next`, en
// orden. Ops da Published(), Sequence(serial), Guest(serial), First(serial) (de la parcela `serial`), Open(serial) (la
// parcela empieza aqui) y Late(serial) (el hilo GPU ya paso su primer draw, o es de un envio anterior: se suelta).
template <class Ops>
void Match(uint64_t& next, uint64_t sequence, const uint32_t* base, const uint32_t* packet, Ops& ops) {
	for (const uint64_t published = ops.Published(); next < published;) {
		const uint64_t  serial = next;
		const uint64_t  seq    = ops.Sequence(serial);
		const uint32_t* guest  = ops.Guest(serial);
		const uint32_t* first  = ops.First(serial);
		if (seq > sequence) return;
		if (seq == sequence && guest == base && first > packet) return;
		next++;
		if (seq == sequence && guest == base && first == packet) {
			ops.Open(serial);
			return;
		}
		ops.Late(serial);
	}
}

// Lo empalmado: los paquetes [first, end) del bufer `base`; sus draws los cuenta Draw (el hilo GPU solo paga).
struct Spliced {
	const uint32_t* base  = nullptr;
	const uint32_t* first = nullptr;
	const uint32_t* end   = nullptr;
	uint32_t        expected = 0, seen = 0;
	bool            active   = false;

	enum class At : uint8_t { Inside, Other, Left, None };
	// Donde esta `packet` del bufer `base` (profundidad `depth`): dentro, en otro bufer (el del motor de constantes, o un
	// salto: no cierra nada), fuera (cierra), o sin empalme abierto.
	[[nodiscard]] At Where(const uint32_t* buffer, uint64_t depth, const uint32_t* packet) const noexcept {
		if (!active) return At::None;
		if (depth != 1 || buffer != base) return At::Other;
		return packet >= first && packet < end ? At::Inside : At::Left;
	}
};

} // namespace Weave::Cut
