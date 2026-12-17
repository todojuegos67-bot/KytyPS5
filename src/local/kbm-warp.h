#ifndef EMULATOR_SRC_LOCAL_KBM_WARP_H_
#define EMULATOR_SRC_LOCAL_KBM_WARP_H_
// Traído de todojuegos67-bot/kytyps5 (GPL-2). Cámara instantánea: KYTY_KBM_WARP=1 (apagada por defecto; apagada, nada
// de esto corre). Cada fotograma que se presenta se desplaza por el giro de la cámara que aún no muestra, leído justo
// antes de presentarlo en el hilo de presentación (no en el del juego):
//  - ratón (KYTY_KBM=1): cámara directa de demonsSoulsCamera, cuentas x grados por cuenta menos lo que el juego ya giró
//    en el fotograma mostrado (DirectWarpYawDeg); el vertical, los grados aprendidos (HostInputKbmWarpDegrees);
//  - mando (fork-weave-warp): la entrada de cámara del propio juego (tras su zona muerta y curva) x su velocidad de
//    giro x el tiempo desde el fotograma del juego mostrado, escalada por el stick de ahora (DemonsSoulsCamera::PadWarpDeg).
// Sin frame generation y con DLSS-G: una vez por fotograma real, en Swapchain::RecordPresentCommands (con DLSS-G la
// imagen sin HUD que se le etiqueta se desplaza igual; los generados los hace DLSS-G entre dos reales ya desplazados).
// Con FSR 3 (FFX): en su presentCallback, en cada fotograma que presenta, real y generado (RecordFsrPresent), con la
// máscara del HUD del real del que procede (RecordFsrMask). El HUD no se mueve; los bordes, zoom fijo (KYTY_KBM_WARP_ZOOM,
// 0.05). KYTY_KBM_WARP_FOV (70): campo de visión horizontal; KYTY_KBM_WARP_THRESHOLD / _RADIUS: la máscara del HUD.
// Log [warp] cada 5 s.
#include "graphics/host_gpu/graphicContext.h"

#include <cstdint>

namespace Libs::Graphics::KbmWarp {

// KYTY_KBM_WARP=1.
[[nodiscard]] bool On();

// What a guest flip's frame shows (TakeMark, at the flip).
struct Mark {
	uint64_t kbm_seq = 0; // HostInputKbmOnFlip
	int64_t  turned  = 0; // DirectTurnedMark
	int64_t  hook_ns = 0; // DemonsSoulsCamera::HookNs
	bool     valid   = false;
};
[[nodiscard]] Mark TakeMark();
// The turn not shown yet by the frame of `shown`, read now.
struct Turn {
	double  yaw = 0.0, pitch = 0.0; // degrees (+ right / down)
	bool    mouse = false, pad = false;
	int64_t read_ns = 0;
};
[[nodiscard]] Turn ReadTurn(const Mark& shown);
// The present thread: the warp of the frame about to be recorded (Swapchain::RecordPresentCommands).
struct Pending {
	bool         on            = false;
	VulkanImage* hudless       = nullptr; // the HUD-less image of its frame (null: none)
	Turn         turn {};
	bool         write_hudless = false;   // (DLSS-G) the HUD-less image moved too
};

// Present thread (no frame generation, DLSS-G), in the present's command buffer before the present blit. `final_image`
// (TRANSFER_SRC, sampled, its view `final_view`) is the frame, `hudless` the frame without its HUD (TRANSFER_SRC, same
// size; null: none, the whole image moves). `write_hudless` (DLSS-G): `hudless` itself is replaced by its warped copy
// (DLSS-G takes the HUD from it). Returns the image to blit instead (TRANSFER_SRC, same size), or null: nothing recorded.
[[nodiscard]] VulkanImage* Record(GraphicContext& graphics, vk::CommandBuffer command, VulkanImage& final_image,
                                  vk::ImageView final_view, VulkanImage* hudless, const Turn& turn, bool write_hudless);
// Present thread: a frame skipped (`why`, a short literal) and the warp's read-to-present time of the frame just presented.
void NoteSkipped(const char* why);
void NotePresentCall(const Turn& turn);

// FSR 3 (Windows backend). Present thread: the mark of the frame being recorded (NoteFsrFrame, before
// RecordPresentCommands); its HUD mask from its copy and its HUD-less image (RecordFsrMask, both sampled, shader-read
// layout, the backbuffer's size); its FFX frame id and the game's region in the backbuffer (BindFsrFrame, when the id is
// made).
void NoteFsrFrame(const Mark& mark);
void RecordFsrMask(GraphicContext& graphics, vk::CommandBuffer command, VulkanImage& final_copy, vk::ImageView final_view,
                   VulkanImage& hudless, vk::ImageView hudless_view);
void BindFsrFrame(uint64_t id, vk::Rect2D region);
// FFX's presentCallback (any thread): `back` (layout `back_layout`, the presented frame, real or generated) into `out`
// (the swapchain image, `out_layout`), both left in their layouts. Always writes `out` (warped, or copied as it is).
void RecordFsrPresent(vk::CommandBuffer command, vk::Image back, vk::ImageLayout back_layout, vk::Image out,
                      vk::ImageLayout out_layout, vk::Extent2D extent, vk::Format format, bool generated, uint64_t id);

} // namespace Libs::Graphics::KbmWarp

#endif // EMULATOR_SRC_LOCAL_KBM_WARP_H_
