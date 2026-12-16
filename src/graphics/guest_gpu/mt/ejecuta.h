#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTA_H_
// (kyty-base-multihilo, paso 3c-b, docs §31) KYTY_MT_EJECUTA=1: la serie procesa todos los paquetes de estado igual que
// siempre, pero NO graba (GrabaDraw) las draws que T grabo en un segmento (Foto::grabada); de ellas hace en orden solo lo
// que el diseno deja al hilo de render: MaterializaDraw (ObservaDraw, FrameGen::NoteDraw/FlipSlot, ...), el
// ShaderAlphaToMaskNoteDraw de RefreshShaders (antes, sin cambios) y los ganchos de despues de la draw (FrameGen::AfterDraw,
// TableStore), y llama a EjecutaSegmento(primer draw) en la posicion de la primera draw de cada segmento (vacio aun).
// Solo el estado del hilo de render; sin dependencias (lo usa tests/EjecutaSegmentoSim.cpp tal cual).
#include <array>
#include <utility>
#include <cstdint>

namespace Libs::Graphics::Mt::Ejecuta {

// Puesto una vez al arrancar (graphicsRun.cpp, EjecutaActivo): KYTY_MT=1, KYTY_MT_VERIFICA=1, KYTY_MT_3B=2,
// KYTY_MT_EJECUTA=1 y ningun modo que salte draws fuera de la ruta paquete a paquete. Falso: nada de esto corre.
inline bool g_activo = false;
inline char g_primera_dif[192] = {}; // (hito 6, verificador) la primera diferencia (draw y parte)

struct Cuenta {
	uint64_t marcadas      = 0; // draws de la serie con foto grabada (van en un segmento de T)
	uint64_t saltadas      = 0; // GrabaDraw no hecha (llamadas a ExecutePreparedDraw de draws marcadas)
	uint64_t segmentos     = 0; // EjecutaSegmento llamado (primera draw de cada segmento)
	uint64_t multi         = 0; // draws marcadas con mas de una ExecutePreparedDraw (HUD partido)
	uint64_t sin_salto     = 0; // marcadas que no llegaron a ExecutePreparedDraw (vacia, salto de shader, copia, termina)
	uint64_t violacion     = 0; // marcadas que la serie tuvo que grabar (flip, NativeXpr verify/store, direct_run)
	uint64_t otra_ruta     = 0; // fotos grabadas que la serie no recorrio (resync / fin de DCB: otra ruta las consumio)
	uint64_t sin_foto      = 0; // draws de la serie sin foto (no marcadas)
	uint64_t dispatch_seg  = 0; // dispatches dentro de un segmento abierto (pendiente del paso c: orden)
	uint64_t partido       = 0; // segmento de T que la serie corto con una draw que T no vio (sin foto): no se repite
	uint64_t datos_mal     = 0; // (hito 1) grabada sin datos propios validos (otro paquete/segmento, flip publicado despues)
	// (hito 6) EjecutaSegmento
	uint64_t ejecutados    = 0; // segmentos ejecutados (secundario de T en el primario)
	uint64_t devueltos     = 0; // segmentos devueltos a la serie (nada ejecutado)
	uint64_t devueltas     = 0; // draws de segmentos devueltos (las graba la serie)
	uint64_t forzada_ej    = 0; // draw ejecutada por T que la serie habria tenido que grabar (no se graba otra vez)
	uint64_t diferencias   = 0; // (verificador) firma de T distinta de la de la serie
	uint64_t verificadas   = 0; // (verificador) draws comparadas
	uint64_t ganchos       = 0; // (16/12) paquetes del gancho de copia lineal vistos por la serie
	uint64_t gancho_seg    = 0; // (16/12) VIOLACION: draw del MISMO segmento de T despues de un gancho (la pasada no corto)
};

struct Hilo {
	const uint32_t* paquete  = nullptr;
	bool            marcada  = false;
	uint32_t        epd      = 0;    // ExecutePreparedDraw de la draw marcada
	uint64_t        seg      = 0;    // segmento abierto (Foto::seg + 1; 0 = ninguno)
	uint64_t        ult      = 0;    // ultimo segmento empezado (Foto::seg + 1): nunca dos EjecutaSegmento del mismo
	uint64_t        devuelto = 0;    // (hito 6) segmento devuelto a la serie (Foto::seg + 1): sus draws no se marcan
	bool            con_firma = false; // (hito 6, verificador) la draw marcada trae la firma de T
	std::array<uint64_t, 4> firma {}; // (verificador) la firma de T de esa draw
	bool            gancho   = false; // (16/12) hubo un gancho de copia lineal despues de la ultima draw
	Cuenta          c;
};
inline thread_local Hilo t;

// Al empezar cada paquete en la serie (FotoMtAnota): la marca vale solo para el paquete que la puso.
inline void Anota(Hilo& h = t) noexcept {
	if (h.marcada) {
		if (h.epd == 0) ++h.c.sin_salto;
		else if (h.epd > 1) ++h.c.multi;
	}
	h.marcada = false, h.epd = 0, h.paquete = nullptr;
}

// Un draw / dispatch de la serie con su foto (FotoMtPaso). `seg`: el segmento de T de la foto (si grabada). Devuelve true
// si es la primera draw de un segmento: el llamador hace EjecutaSegmento(paquete) ahi, antes de la draw.
// `datos_ok` (hito 1): los datos propios de la draw son de este paquete y su epoca de flips sigue; si no, no se marca.
inline bool Paso(const uint32_t* paquete, bool es_draw, bool con_foto, bool grabada, uint64_t seg, Hilo& h = t,
                 bool datos_ok = true) noexcept {
	h.paquete = paquete;
	if (!es_draw) {
		if (h.seg != 0) ++h.c.dispatch_seg;
		return false;
	}
	const bool gancho = std::exchange(h.gancho, false);
	if (!con_foto) ++h.c.sin_foto;
	if (con_foto && grabada && !datos_ok) ++h.c.datos_mal;
	// (hito 6) Una draw de un segmento YA empezado (ejecutado en su primera draw) va marcada aunque sus datos ya no casen (p. ej.
	// epoca de flips publicada a mitad): esta en el secundario; grabarla otra vez la dibujaria dos veces.
	if (con_foto && grabada && !datos_ok && h.ult == seg + 1 && h.devuelto != seg + 1) datos_ok = true;
	h.marcada = con_foto && grabada && datos_ok;
	h.epd     = 0;
	if (h.marcada && h.devuelto == seg + 1) { // (hito 6) segmento devuelto: la serie graba sus draws
		++h.c.devueltas;
		h.marcada = false;
	}
	if (!h.marcada) {
		h.seg = 0; // (una draw que T no grabo cierra el segmento: Hilo::Cierra en la pasada)
		return false;
	}
	++h.c.marcadas;
	if (h.seg == seg + 1) return h.c.gancho_seg += gancho ? 1u : 0u, false; // (16/12) el segmento ya se ejecuto ANTES de la copia
	if (gancho && h.ult == seg + 1) ++h.c.gancho_seg;
	h.seg = seg + 1;
	if (h.ult == seg + 1) {
		++h.c.partido;
		return false;
	}
	h.ult = seg + 1;
	++h.c.segmentos;
	return true;
}

// En ExecutePreparedDraw, tras MaterializaDraw (sin terminar): true = no grabar (ganchos de despues si). `forzada`: la
// draw tiene algo que solo la serie graba (flip, verify/store de NativeXpr, direct_run): se graba y se cuenta.
[[nodiscard]] inline bool Salta(bool forzada, Hilo& h = t) noexcept {
	if (!h.marcada) return false;
	++h.epd;
	if (forzada) {
		++h.c.violacion;
		return false;
	}
	++h.c.saltadas;
	return true;
}

// (hito 6) Variante del hilo de render con la ejecucion real: una draw marcada ya va en un secundario EJECUTADO, asi que
// nunca se graba otra vez (forzada: se cuenta; CorteT y la prevalidacion la mantienen en 0).
[[nodiscard]] inline bool SaltaEjecutada(bool forzada, Hilo& h = t) noexcept {
	if (!h.marcada) return false;
	++h.epd;
	++(forzada ? h.c.forzada_ej : h.c.saltadas);
	return true;
}

// (hito 6) EjecutaSegmento no ejecuto el segmento (motivo de mt/ejecutaSeg.h): la draw actual y las siguientes de ese
// segmento las graba la serie. Llamar justo despues de Paso (que devolvio true).
inline void Devuelve(Hilo& h = t) noexcept {
	if (!h.marcada) return;
	++h.c.devueltos, ++h.c.devueltas;
	--h.c.marcadas;
	h.devuelto = h.seg;
	h.marcada  = false;
	h.seg      = 0;
}

// (16/12) La serie en un paquete del gancho de copia lineal (la haga o no): lo que viene detras va despues de la copia;
// la pasada corta el tramo ahi (CorteT::Razon::Gancho). Una draw del mismo segmento despues cuenta gancho_seg.
inline void Gancho(Hilo& h = t) noexcept { ++h.c.ganchos, h.gancho = true; }

// El segmento: punto de enganche del paso c. La simulacion de 3c-b lo usa vacio; el emulador (hito 6) llama a
// FotoMtEjecutaSegmento de graphicsRun.cpp (mt/ejecutaSeg.h).
inline void EjecutaSegmento(const uint32_t* /*primer_draw*/) noexcept {}

} // namespace Libs::Graphics::Mt::Ejecuta

#endif
