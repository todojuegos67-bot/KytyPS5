#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ENTRADAPM4_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ENTRADAPM4_H_
// (kyty-base-multihilo, paso 3a, docs §30) La Extractor::Entrada de un paquete de draw PM4 y el estado de la foto, sin
// leer memoria del juego: lo que pm4Handlers.cpp (CpOpDrawIndex / CpOpDrawIndexOffset / CpOpDrawIndexAuto /
// CpOpDrawIndirect / CpOpDrawIndirectMulti) y CommandProcessor::DrawIndex / DrawIndexOffset / DrawIndexAuto ponen en
// DrawIndexArgs / DrawAutoArgs. Puro: lo prueba tests/Medida3aSim.cpp con un codificador de referencia.
// No cubre (se cuentan aparte): run_directo (TryDrawIndexRun lo decide la serie), render_target_slice_offset (0, como
// los paquetes directos).
#include "graphics/guest_gpu/mt/extractor.h"

#include <atomic>
#include <cstdint>

namespace Libs::Graphics::Mt::EntradaPm4 {

struct Estado {
	uint32_t index_type_and_size = 0, num_instances = 0;
	uint64_t index_base_addr = 0, draw_indirect_args_base_addr = 0;
};

enum Resultado : uint32_t { Bien = 0, NoEsDraw, FormaRara, NumResultados };

// `packet`: la cabecera (tipo 3: opcode en los bits 8-15, cuenta-1 en 16-29); las palabras de datos siguen.
inline Resultado Decodifica(const uint32_t* packet, const Estado& s, Extractor::Entrada& e) {
	e                    = {};
	const uint32_t cmd   = packet[0];
	const uint32_t* b    = packet + 1;
	const uint32_t  op   = (cmd >> 8u) & 0xffu;
	const auto      inst = [&](uint32_t n) { return n != 0 ? n : s.num_instances; };
	switch (op) {
		case 0x27: // IT_DRAW_INDEX_2
			if (cmd != 0xc0042700u) return FormaRara;
			e.indexada = true, e.dir_indices = b[1] | (uint64_t {b[2]} << 32u), e.cuenta = b[3];
			e.instancias = inst(0), e.tipo_indice = s.index_type_and_size;
			return Bien;
		case 0x3a: // (forma 0xc0073a00: con instancias en el paquete)
			if (cmd != 0xc0073a00u) return FormaRara;
			e.indexada = true, e.cuenta = b[0], e.dir_indices = b[1] | (uint64_t {b[2]} << 32u);
			e.instancias = inst(b[6]), e.tipo_indice = s.index_type_and_size;
			return Bien;
		case 0x35: { // IT_DRAW_INDEX_OFFSET_2
			if (cmd != 0xc0033500u) return FormaRara;
			const uint32_t t   = s.index_type_and_size;
			const uint64_t tam = t == 0 ? 2u : t == 1 ? 4u : t == 2 ? 1u : 0u;
			if (tam == 0) return FormaRara; // (DrawIndexOffset: EXIT)
			e.indexada = true, e.cuenta = b[2], e.dir_indices = s.index_base_addr + uint64_t {b[1]} * tam;
			e.instancias = inst(0), e.tipo_indice = t;
			return Bien;
		}
		case 0x2d: // IT_DRAW_INDEX_AUTO
			if (cmd != 0xc0012d00u) return FormaRara;
			e.cuenta = b[0], e.instancias = inst(0);
			return Bien;
		case 0x24: // IT_DRAW_INDIRECT
		case 0x25: // IT_DRAW_INDEX_INDIRECT
			if (cmd != 0xc0032400u && cmd != 0xc0032500u) return FormaRara;
			e.indexada = op == 0x25, e.indirecta = true, e.cuenta = 1, e.instancias = 1;
			e.gpu_args = s.draw_indirect_args_base_addr + b[0], e.tipo_indice = s.index_type_and_size;
			e.dir_indices = e.indexada ? s.index_base_addr : 0; // (TryGpuIndirectDraw: todo el bufer de indices)
			return Bien;
		case 0x2c: // IT_DRAW_INDIRECT_MULTI
		case 0x38: // IT_DRAW_INDEX_INDIRECT_MULTI
			if (cmd != 0xc0082c00u && cmd != 0xc0083800u) return FormaRara;
			e.indexada = op == 0x38, e.indirecta = true, e.cuenta = 1, e.instancias = 1;
			e.gpu_args = s.draw_indirect_args_base_addr + b[0], e.tipo_indice = s.index_type_and_size;
			e.dir_indices = e.indexada ? s.index_base_addr : 0;
			return Bien;
		default: return NoEsDraw;
	}
}

// El paso en bytes entre argumentos indirectos (DrawIndirectMulti: palabra 7 de datos; las otras: un solo argumento).
inline uint32_t PasoIndirecto(const uint32_t* packet) {
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	if (op == 0x2c || op == 0x38) return packet[1 + 7];
	return op == 0x25 ? 20u : 16u;
}

// Cuantos argumentos indirectos: 1, o los del paquete multi; 0 si la cuenta esta en memoria (count_indirect: no se sabe).
inline uint32_t CuentaIndirecta(const uint32_t* packet) {
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	if (op != 0x2c && op != 0x38) return 1;
	return ((packet[1 + 3] >> 30u) & 1u) != 0 ? 0u : packet[1 + 4];
}

// Contadores (el hilo de la foto suma, el de render lee para el log): atomicos relajados.
struct Medida {
	static constexpr uint32_t MaxMotivos = 64;
	std::atomic<uint64_t> draws {0}, grabables {0}, ns {0}, forma_rara {0}, no_es_draw {0}, seccion_llena {0};
	std::atomic<uint64_t> medidas {0}, grabables_indirectas {0}, con_paquetes {0}; // (muestra 1 de cada 8: medidas)
	std::atomic<uint64_t> grabadas {0}, graba_ns {0}, graba_corte[300] {};
	// (3c-1, hilo de render, con VERIFICA) en el orden de la serie: draws, de ellas grabadas por T, tramos seguidos de
	// grabadas (= segmentos que la M ejecutaria) y el mas largo
	std::atomic<uint64_t> t_segmentos {0}, t_seg_draws {0}, t_seg_max {0}; // (3c-2: segmentos cerrados en T, de draws seguidas)
	std::atomic<uint64_t> serie_draws {0}, serie_grabadas {0}, serie_tramos {0}, serie_tramo_max {0}; // (3b-2: grabadas de verdad en el secundario de T)
	std::atomic<uint64_t> motivo[MaxMotivos] {};
	void Suma(std::atomic<uint64_t>& a, uint64_t n = 1) noexcept { a.fetch_add(n, std::memory_order_relaxed); }
};
inline Medida& M() {
	static Medida m;
	return m;
}

} // namespace Libs::Graphics::Mt::EntradaPm4

#endif /* EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ENTRADAPM4_H_ */
