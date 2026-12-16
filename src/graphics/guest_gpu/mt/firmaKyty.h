#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FIRMAKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_FIRMAKYTY_H_
// (kyty-base-multihilo, hito 6 de 3c, verificador KYTY_MT_VERIFICA=1 con EJECUTA) La firma de una draw con las piezas reales
// de Kyty: la MISMA funcion en T (extractorKyty.cpp, con la DrawT que grabo) y en la serie (renderDraw.cpp, con lo que dejo
// MaterializaDraw en su sitio). Partes (mt/ejecutaSeg.h): pipeline (objeto PipelineCache::Pipeline), vertices (cuantos,
// VkBuffer y desplazamiento de cada uno), indices (si es indexada: VkBuffer, desplazamiento, tipo), pase (tamano, capas,
// vistas y layouts de los adjuntos).
#include "graphics/guest_gpu/mt/ejecutaSeg.h"
#include "graphics/host_gpu/renderer/renderTarget.h"

#include <array>
#include <cstdint>

namespace Libs::Graphics::Mt::FirmaKyty {

[[nodiscard]] inline uint64_t H(vk::Buffer b) noexcept { return reinterpret_cast<uint64_t>(static_cast<VkBuffer>(b)); }
[[nodiscard]] inline uint64_t H(vk::ImageView v) noexcept { return reinterpret_cast<uint64_t>(static_cast<VkImageView>(v)); }

[[nodiscard]] inline std::array<uint64_t, 4> Firma(const void* pipeline, uint32_t num_vb, const vk::Buffer* vb, const vk::DeviceSize* vb_off,
                                                   bool indexada, vk::Buffer ib, vk::DeviceSize ib_off, vk::IndexType ib_tipo,
                                                   const RenderState& pase) noexcept {
	using EjecutaSeg::Mezcla;
	std::array<uint64_t, 4> f {};
	Mezcla(f[EjecutaSeg::Pipeline], reinterpret_cast<uint64_t>(pipeline));
	Mezcla(f[EjecutaSeg::Vertices], num_vb);
	for (uint32_t i = 0; i < num_vb; ++i) Mezcla(f[EjecutaSeg::Vertices], H(vb[i])), Mezcla(f[EjecutaSeg::Vertices], vb_off[i]);
	Mezcla(f[EjecutaSeg::Indices], indexada ? 1u : 0u);
	if (indexada) Mezcla(f[EjecutaSeg::Indices], H(ib)), Mezcla(f[EjecutaSeg::Indices], ib_off), Mezcla(f[EjecutaSeg::Indices], static_cast<uint64_t>(ib_tipo));
	auto& p = f[EjecutaSeg::Pase];
	Mezcla(p, pase.width), Mezcla(p, pase.height), Mezcla(p, pase.num_layers), Mezcla(p, pase.num_color_attachments);
	for (uint32_t i = 0; i < pase.num_color_attachments && i < pase.color_attachments.size(); ++i)
		Mezcla(p, H(pase.color_attachments[i].image_view)), Mezcla(p, static_cast<uint64_t>(pase.color_attachments[i].image_layout));
	Mezcla(p, H(pase.depth_stencil_attachment.image_view)), Mezcla(p, static_cast<uint64_t>(pase.depth_stencil_attachment.image_layout));
	return f;
}

} // namespace Libs::Graphics::Mt::FirmaKyty

#endif
