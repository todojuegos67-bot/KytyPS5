#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_CORTET_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_CORTET_H_
// (kyty-base-multihilo, hito 2 de 3c, docs §34) Donde T corta el tramo (cierra el segmento y la draw va a la serie), en el
// hilo de la foto. Una sola implementacion: la usan graphicsRun.cpp / extractorKyty.cpp y tests/CorteTSim.cpp.
//  - DISPATCH entre draws: cierra el segmento abierto (en serie el dispatch va entre dos draws del tramo; vkCmdExecuteCommands
//    del segmento antes de su primera draw lo dejaria detras).
//  - FLIP: MaterializaDraw da flip_slot >= 0 si FrameGen::Capturing, HudlessWanted, sin la copia HUD-less tomada aun y
//    algun destino de color es un flip registrado (FlipOf: imagen + direccion de g_flips[4], registrados en
//    FrameGen::PrepareInputs). T no tiene ids: lee la tabla mt/flips.h (las 8 ultimas direcciones que el swapchain publica
//    junto a PrepareInputs, superconjunto de g_flips) y corta si un destino de color SOLAPA un flip. Guarda la epoca: un flip
//    publicado despues (la pasada va por delante) lo detecta la M (epoca distinta).
//  - AfterDraw: hace algo solo dentro del pase del flip (g_flip_pass: OnBeginRendering con un adjunto que es vista de un
//    flip) y con Capturing: toda draw de ese pase tiene un destino que solapa un flip -> el mismo corte (razon AfterDraw si
//    Capturing). FrameGen no se toca: solo se lee Capturing en el hilo de render (CapturaModos).
//  - direct_run (TryDrawIndirectRun -> TryDrawIndexRun, cabecera 0xc0032500): solo si la serie puede tomar runs. Con
//    KYTY_MT_EJECUTA=1 la serie no los toma (guardia !g_activo en graphicsRun.cpp), asi que `run_serie` es false; si un dia
//    se quita la guardia, T corta toda draw candidata.
//  - XPR/tabla (NATIVE_XPR=1, TABLE_XPR=2): PUNTO PREPARADO. Las cabeceras que el bloque nativo de ProcessPm4 intenta
//    (TryNativeXprDraws 0xc0032500, Multi 0xc0083800, Auto 0xc0012d00, IndirectTabla 0xc0032400, Direct 0xc0042700 /
//    0xc0033500). Con `xpr_serie` (la serie puede dar la draw a XPR) la draw corta y va a la serie: XPR la sigue tratando.
//    Hoy, con EJECUTA activo, la guardia de graphicsRun.cpp no deja entrar en ese bloque (xpr_serie false).
#include <cstdint>

namespace Libs::Graphics::Mt::CorteT {

enum class Razon : uint8_t { Ninguna = 0, NoGrabada, Dispatch, Flip, AfterDraw, DirectRun, Xpr, Paquete, Gancho, Num };

[[nodiscard]] inline const char* Nombre(Razon r) noexcept {
	switch (r) {
		case Razon::Ninguna: return "ninguna";
		case Razon::NoGrabada: return "no grabada";
		case Razon::Dispatch: return "dispatch";
		case Razon::Flip: return "flip";
		case Razon::AfterDraw: return "AfterDraw (pase de flip)";
		case Razon::DirectRun: return "direct_run";
		case Razon::Xpr: return "XPR/tabla";
		case Razon::Paquete: return "paquete con efectos (hito 6)";
		case Razon::Gancho: return "gancho copia lineal (la serie la hace)";
		default: return "?";
	}
}

[[nodiscard]] constexpr bool RunCandidata(uint32_t cabecera) noexcept { return cabecera == 0xc0032500u; }
[[nodiscard]] constexpr bool XprCandidata(uint32_t cabecera) noexcept {
	return cabecera == 0xc0032500u || cabecera == 0xc0083800u || cabecera == 0xc0012d00u || cabecera == 0xc0032400u ||
	       cabecera == 0xc0042700u || cabecera == 0xc0033500u;
}

// (hito 6) Un paquete entre draws (ni draw ni dispatch) que la pasada deja dentro del tramo: solo los de ESTADO (registros,
// indices, instancias, base; NOP sin marca del port). Cualquier otro (copias, escrituras, eventos, IB, marcas del port) corta:
// el secundario del tramo se ejecuta en su primera draw y lo que la serie haga entre medias quedaria detras.
[[nodiscard]] constexpr bool PaqueteCorta(uint32_t opcode, bool marca_port) noexcept {
	switch (opcode) {
		case 0x10u: return marca_port;                                     // NOP
		case 0x11u: case 0x12u: case 0x13u: case 0x26u: case 0x28u:        // SET_BASE, CLEAR_STATE, INDEX_BUFFER_SIZE, INDEX_BASE, CONTEXT_CONTROL
		case 0x2au: case 0x2fu: case 0x69u: case 0x76u: case 0x79u: return false; // INDEX_TYPE, NUM_INSTANCES, SET_CONTEXT/SH/UCONFIG_REG
		default: return true;
	}
}


// (int-tramos, 16/12) Clase de un paquete entre dos draws de un tramo (ni draw ni dispatch). Solo (d) corta el tramo:
//  (a) Neutro: no toca nada que una draw lea ni graba nada en el primario.
//  (b) Estado: solo registros/estado del procesador; la pasada lo ejecuta (StatePassRuns) y la foto de la draw siguiente
//      ya lo lleva (FotoMtToma: ctx, ucfg, sh, index_type_and_size, num_instances, index_base, ...).
//  (c) Orden: la serie lo hace en SU punto (graba en el primario, escribe memoria, compara una tabla, hace la copia del
//      gancho). T parte el SEGMENTO justo antes de la draw siguiente (Foto::parte): cada subsegmento se prevalida y
//      ejecuta en su primera draw, que la serie alcanza DESPUES de este paquete. Igual que si un tramo nuevo empezara aqui.
//  (d) Corte: cierra el tramo (predicacion, COND_EXEC, IB, flips, marcas de pases nativos, desconocidos).
enum class Clase : uint8_t { Neutro = 0, Estado, Orden, Corte };
[[nodiscard]] inline const char* NombreClase(Clase c) noexcept {
	return c == Clase::Neutro ? "neutro" : c == Clase::Estado ? "estado" : c == Clase::Orden ? "orden (la serie lo intercala)" : "corte";
}
struct Nop {
	uint32_t r        = 0;     // KYTY_PM4_R de la cabecera
	bool     gancho   = false; // anuncio del gancho de copia lineal (DsLinearCopyHook)
	bool     port2    = false; // marcador de Port2 (sellado: estado aplicado de un flujo; sin sellar: NOP)
	bool     marca_ds = false; // marcas SOMB CENS / MARC / NATV de los pases nativos de Demon's Souls
	int32_t  hu       = -1;    // NOP R_ZERO "hu" (0x6875xxxx): su id (0x777/0x778/0x781 = flip)
};
// Control SOLO de la simulacion: (d) tratado como (a).
[[nodiscard]] constexpr Clase Clasifica(uint32_t opcode, const Nop& n = {}, bool control_d_como_a = false) noexcept {
	Clase c = Clase::Corte;
	switch (opcode) {
		case 0x10u: // NOP
			if (n.gancho) c = Clase::Orden;
			else if (n.marca_ds) c = Clase::Corte;
			else if (n.port2) c = Clase::Estado;
			else if (n.r == 0u) c = (n.hu == 0x777 || n.hu == 0x778 || n.hu == 0x781) ? Clase::Corte : n.hu >= 0 ? Clase::Estado : Clase::Neutro;
			else if (n.r == 0x0Bu || n.r == 0x0Cu) c = Clase::Neutro;                          // PUSH/POP_MARKER
			else if (n.r == 0x1Au || n.r == 0x09u) c = Clase::Estado;                          // CONTEXT_STATE, DISPATCH_RESET
			else if (n.r == 0x14u || n.r == 0x15u || n.r == 0x18u || n.r == 0x19u || n.r == 0x06u) c = Clase::Orden; // ACQUIRE/WRITE_DATA/RELEASE/DMA/WAIT_FLIP_DONE
			else c = Clase::Corte;                                                              // R_FLIP, SUPER_RESOLUTION, otros
			break;
		case 0x42u: c = Clase::Neutro; break; // PFP_SYNC_ME
		case 0x11u: case 0x12u: case 0x13u: case 0x26u: case 0x28u: case 0x2au: case 0x2fu: // SET_BASE, CLEAR_STATE, INDEX_BUFFER_SIZE, INDEX_BASE, CONTEXT_CONTROL, INDEX_TYPE, NUM_INSTANCES
		case 0x69u: case 0x76u: case 0x79u: case 0x7au: c = Clase::Estado; break; // SET_CONTEXT/SH/UCONFIG_REG, SET_UCONFIG_REG_INDEX (VGT_INDEX_TYPE)
		case 0x63u: case 0x64u: case 0x9fu: c = Clase::Estado; break; // registros indirectos: la pasada los aplica desde la instantanea
		                                                               // de la tabla (Copia::Toma) y EjecutaSegmento compara TODAS las del
		                                                               // segmento antes de ejecutarlo (Copia::IgualEntre)
		case 0x37u: case 0x40u: case 0x50u: // WRITE_DATA, COPY_DATA, DMA_DATA
		case 0x46u: case 0x47u: case 0x48u: case 0x49u: // EVENT_WRITE (barreras), EOP, EOS, RELEASE_MEM
		case 0x58u: case 0x3cu: case 0x8eu: c = Clase::Orden; break; // ACQUIRE_MEM, WAIT_REG_MEM, GET_LOD_STATS
		default: c = Clase::Corte; break; // 0x20 SET_PREDICATION, 0x22 COND_EXEC, 0x3f/0x33 IB, CE, REWIND, ...
	}
	if (control_d_como_a && c == Clase::Corte) c = Clase::Neutro;
	return c;
}
// Indice del contador por paquete: opcode; NOP = 0x100 + R; 0x140 = marca DS/Port2; 0x141 = gancho.
inline constexpr uint32_t NumIndices = 0x142;
[[nodiscard]] constexpr uint32_t Indice(uint32_t opcode, const Nop& n) noexcept {
	if (opcode != 0x10u) return opcode & 0xffu;
	if (n.gancho) return 0x141u;
	if (n.marca_ds || n.port2) return 0x140u;
	return 0x100u + (n.r & 0x3fu);
}

struct Entrada {
	bool     es_draw       = true;
	uint32_t cabecera      = 0;     // primera palabra del paquete
	bool     destino_flip  = false; // algun destino de color solapa un flip publicado (mt/flips.h)
	bool     captura_fg    = false; // FrameGen::Capturing (CapturaModos)
	bool     run_serie     = false; // la serie puede tomar runs (TryDrawIndirectRun) en este paquete
	bool     xpr_serie     = false; // la serie puede dar la draw a XPR/tabla nativa
};

// SOLO para los controles de la simulacion.
struct Controles {
	bool sin_dispatch = false, sin_flip = false, sin_after = false, sin_run = false, sin_xpr = false;
};

// Draw que T podria grabar: Ninguna = sigue en el segmento; otra = no se graba (cierra el segmento; va a la serie).
// Dispatch: devuelve Dispatch (quien llama cierra el segmento si esta abierto).
[[nodiscard]] inline Razon Decide(const Entrada& e, const Controles& c = {}) noexcept {
	if (!e.es_draw) return c.sin_dispatch ? Razon::Ninguna : Razon::Dispatch;
	if (e.destino_flip) {
		if (e.captura_fg && !c.sin_after) return Razon::AfterDraw;
		if (!e.captura_fg && !c.sin_flip) return Razon::Flip;
	}
	if (e.run_serie && RunCandidata(e.cabecera) && !c.sin_run) return Razon::DirectRun;
	if (e.xpr_serie && XprCandidata(e.cabecera) && !c.sin_xpr) return Razon::Xpr;
	return Razon::Ninguna;
}

} // namespace Libs::Graphics::Mt::CorteT

#endif
