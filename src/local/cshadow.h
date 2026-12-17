// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_RT_SHADOWS (frame-gen.cpp CShadowApply / cshadow.comp del fork viejo).
// En el port lo pone el lanzador a fuerza 0 con la Luz volumétrica o las motas: no oscurece nada, pero es lo que le da
// el SOL a godrays (GodraysSetSun) cada fotograma. Ver cshadow.cpp. Apagado: ContactShadowsWanted() false, nada creado.
#ifndef EMULATOR_SRC_LOCAL_CSHADOW_H_
#define EMULATOR_SRC_LOCAL_CSHADOW_H_
#include "local/frame-gen.h"

#include <array>
#include <cstdint>
#include <span>

namespace Libs::Graphics::FrameGen {

// KYTY_RT_SHADOWS (o KYTY_CONTACT_SHADOWS) > 0. Leído una vez.
[[nodiscard]] bool ContactShadowsWanted();
// renderCompute.cpp, hilo de GPU fuera de la especulación: un dispatch que lee el array de sombras del sol (cuadrado,
// >= 512, >= 4 capas) lleva las matrices de las cascadas en su SRT y sus buferes de constantes.
struct ShadowConsumer {
	uint64_t                 shadow_address = 0;
	uint32_t                 shadow_size = 0, shadow_layers = 0;
	uint32_t                 buffers = 0;
	std::array<uint64_t, 16> buffer_address {};
	std::array<uint64_t, 16> buffer_size {};
};
void               OnShadowConsumer(uint64_t cs_hash, const ShadowConsumer& consumer, std::span<const uint32_t> flattened_srt);
[[nodiscard]] bool IsShadowConsumer(uint64_t cs_hash);
// El SRT de vértice de una draw que hace el hilo de GPU (nunca un worker del weave ni la especulación): su matriz
// ortográfica (draws de sombra) es la fuente de reserva del sol; la de una draw del G-buffer, la cámara.
void OnShadowDraw(uint64_t vs_hash, std::span<const uint32_t> flattened_srt, bool shadow_target);
// RunUpscale, antes de SSGI / GTAO / SSR / Reflejos RT / godrays (el orden del fork viejo): inputs.color pasa a la copia
// compuesta (idéntica a fuerza 0). False: nada hecho.
bool CShadowApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics);

} // namespace Libs::Graphics::FrameGen

#endif // EMULATOR_SRC_LOCAL_CSHADOW_H_
