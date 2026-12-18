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
                          OpSetShReg = 0x76, OpSetUconfigReg = 0x79, OpSetUconfigRegIndex = 0x7A,
                          OpSetShRegIndirect = 0x63, OpSetUconfigRegIndirect = 0x64, OpSetContextRegIndirect = 0x9F,
                          OpSetBase = 0x11, OpEventWrite = 0x46;
// (18/12) Codigos propios de NOP (KYTY_PM4_R) que solo nombran el pase (CpOpPushMarker/CpOpPopMarker: registro, PassCost,
// BlackBox y el nombre que mira la imagen sin HUD antes de cada dispatch; ninguno graba comandos ni cambia registros).
inline constexpr uint32_t RPushMarker = 0x0B, RPopMarker = 0x0C;
// (18/12 c) ACQUIRE_MEM: el NOP propio R 0x14 (cabecera exacta 0xC0061050, 8 dwords) y el paquete 0x58 (0xC0055800, 7
// dwords). En el hilo GPU (CpOpAcquireMem) es EmitGlobalBarrier y nada mas (sin KYTY_DISPATCH_SYNC=0: nada).
inline constexpr uint32_t RAcquireMem = 0x14, OpAcquireMem = 0x58;
inline constexpr uint32_t AcquireNopHeader = 0xC0061050u, AcquireMemHeader = 0xC0055800u;
// (18/12) Los eventos de EVENT_WRITE que son una barrera y nada mas (TriggerEvent -> EmitPartialFlushBarrier):
// CS_PARTIAL_FLUSH, VS_PARTIAL_FLUSH y PS_PARTIAL_FLUSH.
[[nodiscard]] constexpr bool PartialFlushEvent(uint32_t type) noexcept {
	return type == 0x07u || type == 0x0Fu || type == 0x10u;
}
// (18/12 c) Los eventos de cache de EVENT_WRITE que en TriggerEvent son EmitGuestBarrier y nada mas (con indice 0 o 7;
// otro indice: EXIT en el hilo GPU, aqui se corta): CB_DB_DATA_WB_INV (0x16), CB_DATA_WB_INV (0x31), DB_DATA_WB_INV
// (0x2A), DB_META_WB_INV (0x2C) y CB_META_WB_INV (0x2E). (0x39 es ZPASS_DONE, el volcado de oclusion: escribe en memoria
// del juego; sigue cortando.)
[[nodiscard]] constexpr bool GuestCacheEvent(uint32_t type) noexcept {
	return type == 0x16u || type == 0x31u || type == 0x2Au || type == 0x2Cu || type == 0x2Eu;
}
[[nodiscard]] constexpr bool ValidCacheEventIndex(uint32_t index) noexcept {
	return index == 0u || index == 7u;
}
// (18/12 c) Un EVENT_WRITE de 2 dwords que el worker graba en su sitio (Kind::Flush).
[[nodiscard]] constexpr bool BarrierEvent(uint32_t word1) noexcept {
	const uint32_t type = word1 & 0x3fu, index = (word1 >> 8u) & 0x7u;
	return PartialFlushEvent(type) || (GuestCacheEvent(type) && ValidCacheEventIndex(index));
}
inline constexpr uint32_t MarkerTag = 0x68750000u; // un NOP de longitud cero cuyo primer dword es un marcador

[[nodiscard]] constexpr uint32_t Opcode(uint32_t header) noexcept {
	return (header >> 8u) & 0xffu;
}
[[nodiscard]] constexpr uint32_t Length(uint32_t header) noexcept { // dwords del paquete con su cabecera
	return ((header >> 16u) & 0x3fffu) + 2u;
}

// Indirect: SET_CONTEXT_REG_INDIRECT (0x9F), SET_SH_REG_INDIRECT (0x63), SET_UCONFIG_REG_INDIRECT (0x64), 5 dwords sin
// predicado: registros de una lista en memoria del juego. El lector y el worker los aplican con su copia de la lista
// (el worker la apunta en su ReadLog: el empalme la vuelve a leer); si no pueden, el lector pierde el paso y el worker
// recorta la parcela antes.
// Flush (18/12): EVENT_WRITE de un vaciado parcial (2 dwords; 18/12 c: tambien los eventos de cache y ACQUIRE_MEM): el lector no cambia nada; el worker graba la misma
// barrera en su sitio (WeaveTurn::WorkerFlush) y el hilo GPU, dentro del tramo empalmado, ya no la graba.
enum class Kind : uint8_t { Cut, Skip, Marker, Register, Draw, Indirect, Flush };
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
			if (r == RPushMarker || r == RPopMarker) return {Kind::Skip, dwords, 0}; // (18/12: el hilo GPU lo sigue haciendo)
			if (r == RAcquireMem) return header == AcquireNopHeader ? Packet {Kind::Flush, dwords, 0} : Packet {}; // (18/12 c)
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
		case OpSetBase: {
			// (18/12) SET_BASE: solo la base de los argumentos indirectos (CpOpSetBase); lo que alli seria EXIT se corta.
			const uint32_t shader_type = (header >> 1u) & 0x3u;
			return dwords == 4 && (p[1] & 0xfu) == 1u && shader_type <= 1u ? Packet {Kind::Register, dwords, 0} : Packet {};
		}
		case OpEventWrite:
			// (18/12) Un vaciado parcial: 2 dwords (los demas eventos, y el 0x39 de 4, son del hilo GPU).
			// (18/12 c) y los eventos de cache que son solo EmitGuestBarrier.
			return dwords == 2 && BarrierEvent(p[1]) ? Packet {Kind::Flush, dwords, 0} : Packet {};
		case OpAcquireMem: return header == AcquireMemHeader ? Packet {Kind::Flush, dwords, 0} : Packet {}; // (18/12 c)
		case OpSetShRegIndirect:
		case OpSetUconfigRegIndirect:
		case OpSetContextRegIndirect: return dwords == 5 ? Packet {Kind::Indirect, dwords, 0} : Packet {};
		case OpDrawIndex2:
		case OpDispatchDrawPreamble:
		case OpDrawIndexOffset2:
		case OpDrawIndexAuto: return {Kind::Draw, dwords, 0};
		default: return {};
	}
}

inline constexpr const char* DroppedWhy = "soltada";

// El recorrido de [begin, end): Ops da Dropped(), Marker(id), Register(p, left), Indirect(p, left), Flush(p, left) y Draw(p, left) (los
// dwords que tomo el manejador, o 0 con `why` puesto: rechazado), Made(p, dwords) tras cada draw hecho y Progress(p).
// Devuelve el motivo por el que se dejo la parcela, o null si se hizo entera.
template <class Ops>
[[nodiscard]] const char* Run(const uint32_t* begin, const uint32_t* end, Ops& ops) {
	const uint32_t* p = begin;
	while (p < end) {
		if (ops.Dropped()) return DroppedWhy;
		const auto left   = static_cast<uint64_t>(end - p);
		const auto packet = Classify(p, left);
		uint32_t   taken  = packet.dwords;
		const char* why   = nullptr;
		switch (packet.kind) {
			case Kind::Cut: return "paquete";
			case Kind::Skip: break;
			case Kind::Marker: ops.Marker(packet.marker); break;
			case Kind::Register: taken = ops.Register(p, left, why); break;
			case Kind::Indirect: taken = ops.Indirect(p, left, why); break;
			case Kind::Draw: taken = ops.Draw(p, left, why); break;
			case Kind::Flush: taken = ops.Flush(p, left, why); break;
		}
		if (why != nullptr) return why;
		if (taken == 0 || taken > left) return "paquete-largo"; // (el hilo GPU sale con EXIT_IF ahi)
		if (packet.kind == Kind::Draw) ops.Made(p, taken);
		p += taken;
		ops.Progress(p);
	}
	return nullptr;
}

// wolv-weave-b: el recorte. Un draw rechazado ya no tira la parcela entera: `pass(stop, why, made_end)` traduce
// [begin, stop) desde cero (estado, grabacion, deudas, lecturas y losa limpios) y da el motivo (null: entera) y el final
// del ultimo draw hecho (null: ninguno). Si falla con draws hechos, se vuelve a traducir solo hasta el final del ultimo
// (los registros que siguen los aplica el hilo GPU como siempre, fuera del tramo empalmado). `stop` baja en cada vuelta
// (como mucho MaxPasses). Devuelve el final del tramo hecho, o null con `why` (nada que empalmar); `cut_why`: el motivo
// del primer recorte (null: no se recorto). "soltada" no se recorta (el hilo GPU ya va por delante).
inline constexpr uint32_t MaxPasses = 4;
template <class Pass>
[[nodiscard]] const uint32_t* RunCut(const uint32_t* begin, const uint32_t* end, Pass&& pass, const char*& why,
                                     const char*& cut_why) {
	why                  = nullptr;
	cut_why              = nullptr;
	const uint32_t* stop = end;
	for (uint32_t i = 0; i < MaxPasses; i++) {
		const uint32_t* made_end = nullptr;
		const char*     failed   = pass(stop, made_end);
		if (failed == nullptr) return stop;
		if (failed == DroppedWhy || made_end == nullptr || made_end <= begin || made_end >= stop) {
			why = failed;
			return nullptr;
		}
		if (cut_why == nullptr) cut_why = failed;
		stop = made_end;
	}
	why = "recortes";
	return nullptr;
}

} // namespace Weave::Walk
