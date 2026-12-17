#pragma once
// wolv-weave-b (2f): el recorrido de los paquetes PM4 de una parcela por un worker del weave (weave-draw.cpp), sin
// dependencias del renderizador para que la simulacion (tools/weave-b/sim-worker) use este mismo texto.
//
// Un worker solo toma lo que el inventario de 2f (NOTAS-WEAVE-B.md, tools/weave-b/grafo-2f) deja hacer fuera del hilo
// GPU: las escrituras de registros (contexto, shader, uconfig, tipo/base/tamano de indices, instancias), los NOP
// simples y los marcadores de datos de usuario (0, Vsharp, Region), y los draws directos (DRAW_INDEX_2, el de 0x3A,
// DRAW_INDEX_OFFSET_2, DRAW_INDEX_AUTO). Cualquier otro paquete (dispatch, barrera, copia, escritura de memoria,
// eventos, draws indirectos, saltos, predicado, flip...) es del hilo GPU en orden: la parcela se desconfia ("paquete")
// y el worker la deja. El lector (2g) ya corta las parcelas antes de esos paquetes; esto es la puerta del worker.

#include <cstdint>

namespace Weave::Walk {

// Las constantes PM4 que usa (las de graphics/guest_gpu/pm4.h, repetidas aqui para no depender del renderizador; la
// comprobacion de que coinciden esta en weave-draw.cpp con static_assert).
inline constexpr uint32_t OpNop = 0x10, OpIndexBufferSize = 0x13, OpIndexBase = 0x26, OpDrawIndex2 = 0x27,
                          OpIndexType = 0x2A, OpDrawIndexAuto = 0x2D, OpNumInstances = 0x2F,
                          OpDrawIndexOffset2 = 0x35, OpDispatchDrawPreamble = 0x3A, OpSetContextReg = 0x69,
                          OpSetShReg = 0x76, OpSetUconfigReg = 0x79, OpSetUconfigRegIndex = 0x7A;
inline constexpr uint32_t MarkerTag = 0x68750000u; // un NOP de longitud cero cuyo primer dword es un marcador

[[nodiscard]] constexpr uint32_t Opcode(uint32_t header) noexcept {
	return (header >> 8u) & 0xffu;
}
[[nodiscard]] constexpr uint32_t Length(uint32_t header) noexcept { // dwords del paquete con su cabecera
	return ((header >> 16u) & 0x3fffu) + 2u;
}

enum class Kind : uint8_t { Cut, Skip, Marker, Register, Draw };
struct Packet {
	Kind     kind   = Kind::Cut;
	uint32_t dwords = 0; // con la cabecera
	uint32_t marker = 0; // Kind::Marker: su id
};

// `left`: los dwords desde `p` hasta el final de la parcela.
[[nodiscard]] constexpr Packet Classify(const uint32_t* p, uint64_t left) noexcept {
	if (left == 0) return {};
	const uint32_t header = p[0];
	if ((header >> 30u) != 3u || (header & 1u) != 0) return {}; // solo tipo 3 y sin predicado
	const uint32_t dwords = Length(header);
	if (dwords > left) return {};
	switch (Opcode(header)) {
		case OpNop: {
			const uint32_t r = (header >> 2u) & 0x3fu; // KYTY_PM4_R: un NOP con codigo propio es del hilo GPU
			if (r != 0) return {};
			if (dwords >= 2 && (p[1] & 0xffff0000u) == MarkerTag) {
				const uint32_t id = p[1] & 0xfffu;
				if (id == 0x0 || id == 0x4 || id == 0xd) return {Kind::Marker, dwords, id};
				return {}; // flips (0x777, 0x778, 0x781) y desconocidos
			}
			return {Kind::Skip, dwords, 0};
		}
		case OpSetContextReg:
		case OpSetShReg:
		case OpSetUconfigReg:
		case OpSetUconfigRegIndex:
		case OpIndexType:
		case OpIndexBase:
		case OpIndexBufferSize:
		case OpNumInstances: return {Kind::Register, dwords, 0};
		case OpDrawIndex2:
		case OpDispatchDrawPreamble:
		case OpDrawIndexOffset2:
		case OpDrawIndexAuto: return {Kind::Draw, dwords, 0};
		default: return {};
	}
}

// El recorrido de [begin, end): Ops da Dropped(), Marker(id), Register(p, left) y Draw(p, left) (los dwords que tomo
// el manejador, o 0 con `why` puesto: rechazado), Made(p, dwords) tras cada draw hecho y Progress(p). Devuelve el
// motivo por el que se dejo la parcela, o null si se hizo entera.
template <class Ops>
[[nodiscard]] const char* Run(const uint32_t* begin, const uint32_t* end, Ops& ops) {
	const uint32_t* p = begin;
	while (p < end) {
		if (ops.Dropped()) return "soltada";
		const auto left   = static_cast<uint64_t>(end - p);
		const auto packet = Classify(p, left);
		uint32_t   taken  = packet.dwords;
		const char* why   = nullptr;
		switch (packet.kind) {
			case Kind::Cut: return "paquete";
			case Kind::Skip: break;
			case Kind::Marker: ops.Marker(packet.marker); break;
			case Kind::Register: taken = ops.Register(p, left, why); break;
			case Kind::Draw: taken = ops.Draw(p, left, why); break;
		}
		if (why != nullptr) return why;
		if (taken == 0 || taken > left) return "paquete-largo"; // (el hilo GPU sale con EXIT_IF ahi)
		if (packet.kind == Kind::Draw) ops.Made(p, taken);
		p += taken;
		ops.Progress(p);
	}
	return nullptr;
}

} // namespace Weave::Walk
