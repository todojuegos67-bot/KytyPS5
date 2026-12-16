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
#include "graphics/guest_gpu/mt/fotoDelta.h" // (int-weave-c, §40: foto por delta) [MT-EJECUTA]
#include "graphics/guest_gpu/mt/fotoStats.h"
#include "local/speculation-state.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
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
// (int-weave-c, §40) Las fotos de una DCB por delta (mt/fotoDelta.h): la pasada apunta, T y la serie reconstruyen. [MT-EJECUTA]
using Delta  = DeltaDe<Estado, TopeFotos>; // [MT-EJECUTA]
using Lector = Delta::Lector; // (uno por hilo lector) [MT-EJECUTA]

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

// (log 20261215-211504) Rastro EXACTO de escrituras: los campos vigilados (lo que difiere en el log: shader de CS, user data
// de CS 0..15 y su count, draw_run_skip, num_instances). En cada paquete que decodifica el bucle (y antes de cada
// draw) se compara con lo anterior; cada cambio se apunta con el tramo de paquetes que lo hizo (desde el anterior
// decodificado hasta este: un tramo de varios paquetes es un camino que no pasa por el bucle: carril de registros,
// compute-puro, Port2, regfile/G1 dentro de un manejador...).
struct Vigila {
	uint64_t data_addr = 0;
	uint32_t ud[16] {};
	uint32_t count = 0, run_skip = 0, ninst = 0;
};
enum CampoVigila : uint8_t { VData = 0, VUd0 = 1, VCount = 17, VRunSkip = 18, VNinst = 19, VNum = 20 };
struct Escritura {
	const uint32_t* desde = nullptr; // paquete decodificado antes del tramo
	const uint32_t* hasta = nullptr; // paquete decodificado al ver el cambio (o el draw)
	uint8_t         op_desde = 0, op_hasta = 0, campo = 0;
	uint64_t        valor = 0;
};
struct RastroEscrituras {
	static constexpr uint32_t Cap = 4096;
	Escritura e[Cap];
	uint32_t  n = 0;
	Vigila    prev;
	const uint32_t* ult = nullptr;
	uint8_t         ult_op = 0;
};

struct Foto {
	const uint32_t* paquete = nullptr; // el draw/dispatch (direccion en la DCB o en su IB)
	uint32_t        n_escrituras = 0; // (con VERIFICA) cuantas llevaba el rastro de la pasada al tomar la foto
	uint32_t        opcode = 0, anterior = 0; // su opcode y el del paquete anterior de la pasada
	Rastro          rastro; // (con KYTY_MT_VERIFICA=1) los paquetes de la pasada antes de este
	// (int-weave-c, §40) `e`: con Pasada::por_delta la pasada NO lo escribe (el estado esta en Pasada::delta). [MT-EJECUTA]
	Estado          e;
	uint32_t        bindt_motivo = 0; // (KYTY_MT_BINDT=2, draws) ExtractorKyty::BindingsDeFoto en el hilo de la foto
	uint64_t        bindt_hash   = 0;
	bool            bindt        = false;
	bool            parte        = false; // (int-tramos) un paquete de clase Orden entre la draw anterior del tramo y esta: T parte el segmento aqui // [MT-EJECUTA]
	bool            grabada      = false; // (3b-2/3c-1) T la grabo en el secundario del segmento de la DCB
	uint64_t        seg          = 0;     // (3c-b) con grabada: el orden del segmento de T (Hilo::Cierra) [MT-EJECUTA]
	uint32_t        datos        = UINT32_MAX; // (hito 1) con grabada: indice de sus datos propios (ExtractorKyty::Datos) [MT-EJECUTA]
	uint32_t        tramo        = UINT32_MAX; // (hito 4, mt/reparto.h) tramo de la draw (lo graba un hilo T); grabada/seg/datos: los escribe ese hilo [MT-EJECUTA]
	const uint32_t* pkt          = nullptr;    // (hito 3) el paquete en la COPIA de la DCB (lo que lee el hilo T); `paquete` es la direccion original [MT-EJECUTA]
};

// Una para la cola 0. La PASADA corre en su propio hilo (Kyty.Foto, opcion 1 de §28: fuera del hilo de render): el render
// le da la DCB y sigue; el hilo publica las fotos en orden (`publicadas`, release). La serie (KYTY_MT_VERIFICA=1) busca la
// foto de cada draw entre las publicadas y, si aun no esta, espera a que el hilo la publique o acabe (`lista`).
struct Pasada {
	std::unique_ptr<CommandProcessor>  cp; // (estado solo; solo lo toca el hilo de la pasada mientras `lista` es false)
	Spec::State                        record;
	std::vector<std::unique_ptr<Foto>> fotos; // (TopeFotos punteros desde el principio: el vector nunca se mueve)
	std::atomic<size_t>                publicadas {0};
	std::atomic<bool>                  lista {true};
	std::atomic<uint64_t>              pedido {0};
	std::span<const uint32_t>          commands;
	size_t                             n = 0;      // (hilo de la pasada)
	size_t                             cursor = 0; // (hilo de render)
	bool                               verifica = false;
	Rastro                             rastro_pasada, rastro_serie;
	std::vector<uint32_t>              tabla; // (un bloque indirecto leido a traves del registro de la pasada)
	std::unique_ptr<RastroEscrituras>  esc_pasada = std::make_unique<RastroEscrituras>(), esc_serie = std::make_unique<RastroEscrituras>();
	size_t                             pendiente = SIZE_MAX; // (serie) foto del dispatch cuyo DispatchDirect/Indirect aun no corrio
	bool                               dcb_volcada = false; // (la primera diferencia de esta DCB ya volcada)
	// (revision bd82e0f5f, 3) Las tablas de los bloques indirectos de la DCB (y de sus IB), miradas en el hilo de render al
	// empezar la DCB: escritas por la GPU sin descargar (`sucias`) o no. La pasada decide SOLO con esto (determinista): una
	// tabla sucia o que el escaneo no vio (rama de IB, IB anidado de mas) para la pasada.
	std::vector<uint64_t> tablas_limpias, tablas_sucias;
	std::atomic<bool>     parar {false}, salido {false}; // (cierre del juego: el hilo sale del bucle)
	Delta                 delta; // (int-weave-c, §40) los estados de las fotos de la DCB, por delta [MT-EJECUTA]
	bool                  por_delta = false; // (hilo de la pasada, antes de publicar) esta DCB va por delta (EJECUTA: g_rep) [MT-EJECUTA]
	uint64_t              saved_gen = 0, w_bytes = 0; // (hilo de la pasada) m_foto_saved_gen de la foto anterior; bytes de las fotos [MT-EJECUTA]
	std::atomic<bool>     abortar {false}; // (hito 3) la serie ya acabo esta DCB: la pasada sigue el estado sin hacer fotos ni tramos [MT-EJECUTA]
	bool                  leer = false; // (int-weave2-a) el lector (este hilo) copia y escanea la DCB antes de la pasada [MT-EJECUTA]
	uint64_t              w_copia_ns = 0, w_copiadas = 0, w_no_copiables = 0, w_leer_ns = 0; // (int-weave2-a, lector) [MT-EJECUTA]
	uint32_t              w_rechazo = UINT32_MAX; // (int-weave2-a, lector) opcode que hizo la DCB no copiable [MT-EJECUTA]
	// Contadores del hilo de la pasada; el render los suma a Stats cuando `lista` (acquire).
	uint64_t w_ns = 0, w_fotos = 0, w_dcbs = 0, w_incompletas = 0, w_sobre_tope = 0, w_parcheadas = 0, w_corte_gpu = 0,
	         w_corte_escrita = 0, w_corte_sin_escanear = 0;
	uint64_t w_dcbs_lector = 0; // (int-weave2-b2: numero de DCB del lector para las parcelas del weave) [MT-WEAVE]
};

} // namespace Libs::Graphics::Mt::Foto

#endif
