#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOESTADO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FOTOESTADO_H_
// (kyty-base-multihilo, paso 6b, docs §28) FOTO de estado por draw desde la DCB, para que un traductor tenga los registros
// de cada draw sin esperar a que el procesador PM4 los interprete en serie.
//
// Como: una PASADA DE ESTADO (CommandProcessor::SetStateOnly, la misma de KYTY_SPECULATE=4 y prep-mt: los MISMOS
// manejadores de ProcessPm4 para SET_*_REG, *_INDIRECT, INDEX_*, NUM_INSTANCES, CLEAR_STATE, SET_BASE, contadores, COND_EXEC,
// predicacion, push/pop de contexto, IB indirectos; escrituras a memoria a un Spec::State propio, nada a la memoria del
// juego) sobre la DCB entera, en el hilo de render, al empezar la DCB. Antes de cada draw/dispatch (el punto de corte de
// trozos de ProcessPm4) apunta el estado del procesador: la foto.
// KYTY_MT_VERIFICA=1: en la serie, en ese mismo punto, el estado real se compara con la foto de ese paquete (por su
// direccion y su aparicion); la primera diferencia sale en el log con el campo, la palabra, valor foto/real y el paquete.
// Con KYTY_MT=1 el juego sigue por la serie: solo se calcula (y compara). KYTY_MT=0: nadie crea una Pasada.
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/mt/fotoBusca.h"
#include "graphics/guest_gpu/mt/fotoStats.h"
#include "local/speculation-state.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace Libs::Graphics {
class CommandProcessor;
}

namespace Libs::Graphics::Mt::Foto {

// El estado que CommandProcessor::SameState compara (todo lo que CopyStateFrom copia salvo flip, submit y CE).
struct Estado {
	HW::Context      ctx, saved_ctx;
	HW::UserConfig   ucfg;
	HW::Shader       sh;
	bool             context_state_pushed = false;
	HW::UserSgprType user_data_marker     = HW::UserSgprType::Unknown;
	uint32_t         index_type_and_size = 0, index_buffer_size = 0, num_instances = 0, de_count = 0, ce_count = 0;
	uint32_t         draw_run_skip = 0;
	uint64_t         index_base_addr = 0, draw_indirect_args_base_addr = 0, dispatch_indirect_args_base_addr = 0;
	uint64_t         synthetic_occlusion_counter = 0;
	bool             predicate_skip = false;
};

// Los ultimos paquetes que vio el bucle de ProcessPm4 (direccion y opcode), para saber en la primera diferencia que
// paquetes recorrio la pasada y cuales la serie antes del mismo draw (uno que la serie toma por otro camino no sale).
struct Rastro {
	static constexpr uint32_t N = 16;
	const uint32_t* p[N] {};
	uint8_t         op[N] {};
	uint32_t        i = 0;
	void            Anota(const uint32_t* q, uint32_t o) noexcept {
        p[i % N]  = q;
        op[i % N] = static_cast<uint8_t>(o);
        ++i;
	}
};

struct Foto {
	const uint32_t* paquete = nullptr; // el draw/dispatch (direccion en la DCB o en su IB)
	uint32_t        opcode = 0, anterior = 0; // su opcode y el del paquete anterior de la pasada
	Rastro          rastro; // (con KYTY_MT_VERIFICA=1) los paquetes de la pasada antes de este
	Estado          e;
};

// Una por procesador de la cola 0 (hilo de render).
struct Pasada {
	std::unique_ptr<CommandProcessor> cp; // (estado solo)
	Spec::State                       record;
	std::vector<std::unique_ptr<Foto>> fotos; // (reutilizadas entre DCB: sin reservar por draw)
	size_t                            n = 0, cursor = 0;
	bool                              tomando = false; // true: en la pasada (toma); false: en la serie (compara)
	bool                              verifica = false;
	Rastro                            rastro_pasada, rastro_serie;
	std::vector<uint32_t>             tabla; // (un bloque indirecto leido a traves del registro de la pasada)
};

} // namespace Libs::Graphics::Mt::Foto

#endif
