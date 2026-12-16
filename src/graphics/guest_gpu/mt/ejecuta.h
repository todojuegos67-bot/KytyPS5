#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTA_H_
// (kyty-base-multihilo, paso 3c-b, docs §31) KYTY_MT_EJECUTA=1: la serie procesa todos los paquetes de estado igual que
// siempre, pero NO graba (GrabaDraw) las draws que T grabo en un segmento (Foto::grabada); de ellas hace en orden solo lo
// que el diseno deja al hilo de render: MaterializaDraw (ObservaDraw, FrameGen::NoteDraw/FlipSlot, ...), el
// ShaderAlphaToMaskNoteDraw de RefreshShaders (antes, sin cambios) y los ganchos de despues de la draw (FrameGen::AfterDraw,
// TableStore), y llama a EjecutaSegmento(primer draw) en la posicion de la primera draw de cada segmento (vacio aun).
// Solo el estado del hilo de render; sin dependencias (lo usa tests/EjecutaSegmentoSim.cpp tal cual).
#include <cstdint>

namespace Libs::Graphics::Mt::Ejecuta {

// Puesto una vez al arrancar (graphicsRun.cpp, EjecutaActivo): KYTY_MT=1, KYTY_MT_VERIFICA=1, KYTY_MT_3B=2,
// KYTY_MT_EJECUTA=1 y ningun modo que salte draws fuera de la ruta paquete a paquete. Falso: nada de esto corre.
inline bool g_activo = false;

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
};

struct Hilo {
	const uint32_t* paquete  = nullptr;
	bool            marcada  = false;
	uint32_t        epd      = 0;    // ExecutePreparedDraw de la draw marcada
	uint64_t        seg      = 0;    // segmento abierto (Foto::seg + 1; 0 = ninguno)
	uint64_t        ult      = 0;    // ultimo segmento empezado (Foto::seg + 1): nunca dos EjecutaSegmento del mismo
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
	if (!con_foto) ++h.c.sin_foto;
	if (con_foto && grabada && !datos_ok) ++h.c.datos_mal;
	h.marcada = con_foto && grabada && datos_ok;
	h.epd     = 0;
	if (!h.marcada) {
		h.seg = 0; // (una draw que T no grabo cierra el segmento: Hilo::Cierra en la pasada)
		return false;
	}
	++h.c.marcadas;
	if (h.seg == seg + 1) return false;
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

// El segmento: punto de enganche del paso c (la M lo ejecutara aqui). Vacio por ahora.
inline void EjecutaSegmento(const uint32_t* /*primer_draw*/) noexcept {}

} // namespace Libs::Graphics::Mt::Ejecuta

#endif
