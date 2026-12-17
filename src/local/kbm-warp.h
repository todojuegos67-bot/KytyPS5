#ifndef EMULATOR_SRC_LOCAL_KBM_WARP_H_
#define EMULATOR_SRC_LOCAL_KBM_WARP_H_
// Traído de todojuegos67-bot/kytyps5 (GPL-2). Cámara instantánea: KYTY_KBM_WARP=1 (con KYTY_KBM=1; apagada por defecto).
// El giro del ratón que el juego aún no muestra se reproyecta tarde, en el hilo de presentación, una vez por fotograma
// (Swapchain::RecordPresentCommands): con la imagen del fotograma sin HUD (frame-gen-hudless.h, capturada también sin
// frame generation mientras el warp está encendido) solo se mueve el 3D; kbm-warp.comp deja la imagen final donde
// difiere de la sin HUD (el HUD) y muestrea la sin HUD desplazada en el resto, con un zoom fijo de borde
// (KYTY_KBM_WARP_ZOOM, 0.05) para no descubrir bordes. Con cualquier frame generation (DLSS-G, FSR) no se aplica.
// Calibración: con la cámara directa del ratón (demonsSoulsCamera, KYTY_KBM_DIRECT, por defecto con KYTY_KBM=1) el
// ángulo es exacto: cuentas x grados por cuenta, menos lo que el juego ya giró en el fotograma mostrado
// (DemonsSoulsCamera::DirectWarpYawDeg). Sin ella, los grados aprendidos de la cámara (HostInputKbmWarpDegrees).
// KYTY_KBM_WARP_FOV (70): el campo de visión horizontal; KYTY_KBM_WARP_THRESHOLD / _RADIUS: la máscara del HUD.
#include "graphics/host_gpu/graphicContext.h"

namespace Libs::Graphics::KbmWarp {

// KYTY_KBM=1 and KYTY_KBM_WARP=1, and no frame generation.
[[nodiscard]] bool On();
// The present thread: the warp of the frame about to be recorded.
struct Pending {
	bool         on      = false;
	VulkanImage* hudless = nullptr; // the HUD-less image of its frame (null: none)
	double       yaw     = 0.0;     // the pending turn in degrees (+ right)
	double       pitch   = 0.0;     // (+ down)
};
// Present thread, in the present's command buffer before the present blit. `final_image` (TRANSFER_SRC, sampled, its
// view `final_view`) is the frame, `hudless` the frame without its HUD (TRANSFER_SRC, same size; null: a frame without
// one, the whole image moves, the HUD too, so the edge zoom never pops in or out). Returns the image to blit instead
// (TRANSFER_SRC, same size), or null: nothing recorded.
[[nodiscard]] VulkanImage* Record(GraphicContext& graphics, vk::CommandBuffer command, VulkanImage& final_image,
                                  vk::ImageView final_view, VulkanImage* hudless, double yaw_deg, double pitch_deg);

} // namespace Libs::Graphics::KbmWarp

#endif // EMULATOR_SRC_LOCAL_KBM_WARP_H_
