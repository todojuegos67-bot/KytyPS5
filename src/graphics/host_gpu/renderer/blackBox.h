#pragma once
// KYTY_CAJA_NEGRA=1 (diagnostico, apagado por defecto): caja negra de fallos graficos de milesimas.
//
// Sin pulsar nada, cada dibujo/dispatch sospechoso queda apuntado en un anillo en memoria (nada a
// disco por fotograma): fotograma, VS/PS/CS, pase del juego (el marcador PushMarker abierto, que
// el juego manda con sceAgcDcbPushMarker, envoltorio en 0x3f5bbc6 segun Ghidra), motivo y
// rectangulo (scissor) si se conoce. Motivos: textura de reserva (bindless pendiente o rechazada),
// shader abandonado / saltado / primer uso sin recursos / pipeline pendiente, traduccion de
// respaldo (dispatcher), cs-fallo, dibujo de un shader marcado por lo anterior, RT0 sospechoso.
//  - cada 5 s una linea [caja-negra] con lo mas repetido; al salir la lista completa ordenada;
//  - F10 ("lo acabo de ver"): vuelca a caja-negra/cn-<hora>.txt los ultimos ~3 s (todos los
//    eventos) y, si la sonda de imagen esta activa, las ultimas imagenes reducidas (.bmp);
//  - KYTY_CAJA_NEGRA=2: ademas apunta TODOS los dibujos (motivo "dibujo"), para el volcado.
// Apagado: un bool estatico leido una vez; ningun gancho hace nada mas.

#include <cstdint>

namespace Libs::Graphics::BlackBox {

namespace Detail {
int Level(); // 0 apagado, 1 sospechosos, 2 todos los dibujos
} // namespace Detail

inline bool On() {
	static const bool on = Detail::Level() > 0;
	return on;
}

// Marcadores del juego (CpOpPushMarker / CpOpPopMarker), por hilo de grabacion.
void PushMarker(const char* name, uint32_t max_chars);
void PopMarker();
uint64_t PickPassId();
void PickPassName(uint64_t id, char* dst, uint32_t size);

// Un shader queda marcado (abandonado, respaldo, cs-fallo...): sus dibujos se apuntan despues.
// why: el mismo texto que LogSkip ("gave-up", "skip-list", "first-use", "refresh",
// "pipeline-pending") o "fallback" / "cs-fallo".
void NoteShader(const char* why, uint64_t hash);

// Bindless: una clave muestreada mientras estaba pendiente (hueco de reserva) o rechazada.
void NoteBindless(bool rejected, uint32_t key, uint32_t binding, uint32_t format, uint32_t w,
                  uint32_t h);

// El scissor del dibujo que se va a grabar (para el rectangulo), en pixeles del RT.
void NoteScissor(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t rt_w, uint32_t rt_h);

// Cada dibujo / dispatch grabado (solo se apunta si es sospechoso, o todo con nivel 2).
void NoteDraw(uint64_t vs, uint64_t ps, uint32_t rt0_fmt, uint32_t rt0_w, uint32_t rt0_h,
              bool has_rt0);
void NoteDispatch(uint64_t cs);

// Flip del juego (hilo GPU): resumen cada 5 s y peticiones de volcado.
void AtFlip(uint64_t guest_flip);

// F10 (hilo de ventana).
void RequestDump();

// Para la sonda de imagen (swapchain.cpp): numero de peticiones F10 atendidas (cambia cuando
// hay que guardar imagenes), carpeta y nombre base del ultimo volcado.
uint32_t DumpGeneration();
const char* LastDumpBase(); // "caja-negra/cn-<hora>" (sin extension)

// Detector de glitches (KYTY_DETECTOR_GLITCH): vuelca los eventos de [from, to] y los que se
// cruzan con el rectangulo (en 1/65535 de la pantalla). Devuelve cuantos escribio.
uint32_t DumpForGlitch(const char* path, uint64_t from_flip, uint64_t to_flip, uint16_t x0,
                       uint16_t y0, uint16_t x1, uint16_t y1);

uint64_t CurrentFlip();

} // namespace Libs::Graphics::BlackBox
