// (fork-weave-efectos) Traído de todojuegos67-bot/kytyps5 (GPL-2): la copia del G-buffer empaquetado (frame-gen.cpp
// SsrCaptureGbuffer), rehecha para el fork weave.
#ifndef EMULATOR_SRC_LOCAL_GBUF_CAPTURA_H_
#define EMULATOR_SRC_LOCAL_GBUF_CAPTURA_H_
// Demon's Souls dibuja el G-buffer en una imagen R32_UINT de 4 capas (RT0..RT3) que la iluminación diferida (un compute)
// lee entera en un solo slot. Antes de ESE dispatch, en el hilo de GPU (Role 0, fuera de la especulación), se copia una
// vez por fotograma a una imagen nuestra. Por qué no rompe la confianza del weave: los dispatches no van a los workers
// (una parcela se corta en un paquete que solo el hilo de GPU corre), y la copia es solo trabajo de GPU sobre una imagen
// ya empalmada: no lee ni escribe memoria del juego, registros, tablas ni páginas que el weave compruebe. La imagen del
// juego pasa por TransferSrc y vuelve a su layout por Image::Transit (el mismo estado de barreras que usa la caché).
// Quién la quiere: SSGI (albedo para la luz emisiva) y SSR. (GTAO no: sus normales del G-buffer piden la cámara.) Con ninguno encendido:
// GbufWanted() es false, el enganche no hace nada (una carga de un bool estático).
#include "local/frame-gen.h"

#include <array>
#include <span>

namespace Libs::Graphics {
class TextureCache;
struct TextureBinding;
} // namespace Libs::Graphics

namespace Libs::Graphics::FrameGen {

// Algún efecto la usa (decidido una vez al arrancar, por las variables).
[[nodiscard]] bool GbufWanted();
// renderCompute.cpp, hilo de GPU, antes de CommitBindings de un dispatch.
void GbufOnDispatch(GraphicContext& graphics, TextureCache& cache, vk::CommandBuffer command, uint64_t cs_hash,
                    std::span<const TextureBinding> images);
// Una vez por fotograma desde RunUpscale (el contador de fotogramas de la copia).
void GbufFrameTick();

struct GbufCopy {
	vk::ImageView views[4] {}; // capas 0..3, R32_UINT, eShaderReadOnlyOptimal
	vk::Extent2D  extent {};
	// (fork-weave-rt3) Solo con KYTY_RT_REFLECTIONS: el depth que enlaza el mismo consumidor, copiado justo después (la
	// detección de agua de los Reflejos RT; null: no hay).
	vk::ImageView   depth        = nullptr;
	vk::ImageLayout depth_layout = vk::ImageLayout::eUndefined;
};
// La copia de este fotograma o del anterior (false: ninguna reciente).
[[nodiscard]] bool GbufGet(GbufCopy& out);
// La view-projection del G-buffer (frame-gen.cpp; de renderDraw.cpp / native-xpr.inc con GbufWanted()): la del último
// draw del G-buffer de los últimos 250 ms (false: ninguna; con el weave, los draws que hacen los workers no la dejan).
void               EfectosOnDraw(uint64_t vs_hash, std::span<const uint32_t> srt);
[[nodiscard]] bool EfectosViewProj(std::array<float, 16>& vp);
// (fork-weave-rt3) El contador de fotogramas de la copia (GbufFrameTick): la guía de los Reflejos RT lo usa igual.
[[nodiscard]] uint64_t GbufFrame();
// Copias hechas (para el contador [efectos]).
[[nodiscard]] uint64_t GbufCopies();
// (rtrefl1, traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_RTREFL1=1: el fotograma (GbufFrame) de la última copia del
// G-buffer, y la cámara del primer draw del G-buffer de ese fotograma o del anterior (la del juego y su matriz anterior,
// SRT 45..): 1 el mismo fotograma, 2 el anterior, 0 ninguno. Apagado: no se guarda nada.
[[nodiscard]] bool     Rtrefl1Wanted();
[[nodiscard]] uint64_t GbufCopiedFrame();
[[nodiscard]] int      EfectosCameraOfFrame(uint64_t frame, std::array<float, 16>& vp, std::array<float, 16>& pv, bool& have_pv);

} // namespace Libs::Graphics::FrameGen

#endif // EMULATOR_SRC_LOCAL_GBUF_CAPTURA_H_
