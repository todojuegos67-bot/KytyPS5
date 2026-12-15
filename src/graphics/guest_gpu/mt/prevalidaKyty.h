#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PREVALIDAKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PREVALIDAKYTY_H_
// (kyty-base-multihilo, PROHIBIDO GRABAR, pg5, docs §25) La PREVALIDACION de una draw del backend Kyty (P::Prevalida de
// mt/backendMt.h): una CONSULTA PROPIA, no MaterializaDraw. MaterializaDraw tiene efectos que no pueden pasar dos veces ni
// antes de tiempo (ObservaDraw y ganchos de FrameGen, CaptureFrameDraw/CaptureXprTargets, la espera del pipeline
// asincrono, RnEscenaIniciar, NoteTarget, BindImage...): la fase en orden los hace UNA vez, al materializar.
//
// Entrada (lo que T ya sabe de la draw: sondeo y PreparedBindings T; la M solo la consulta):
//   - termina_previsto: la draw que la serie saltaria (pipeline asincrono sin terminar): out.termina, sin esperar;
//   - buferes: los rangos que MaterializaDraw pediria a ObtainBuffer (VB/IB/argumentos/SRT): con el modo activo
//     ObtainBuffer es la consulta pura de PG-3 (LookupBufferMh y sellos §13; Necesita(Subida) si subiria);
//   - adjuntos: la imagen, el rango, el layout y el acceso con que AcquireRenderTargets la transitaria (el plan de layouts
//     del sondeo): Image::TransitProhibida (ConsultaLimpieza / ConsultaBarrera de PG-1);
//   - prepared: los PreparedBindings T: RenderExecutor::TransitaTexturasCommit con el modo activo (los Transit de
//     texturas de CommitBindings solo preguntan; sin GetImage/LRU ni binding.layout).
// Conservador: una textura que es adjunto de esta draw, o con binding.is_target puesto, depende de lo que
// AcquireRenderTargets de ESTA draw deja en image.binding (attachment_layout/access): la consulta no lo puede asegurar
// -> Necesita(Otro) (serie).
// Hay que llamarlo dentro de un Mt::Prohibido::Ambito (EXIT si no). Sin efectos. Nadie lo llama con KYTY_MT=0.
#include "graphics/guest_gpu/mt/backendMt.h"
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/render.h"

#include "common/assert.h"

#include <cstdint>
#include <optional>
#include <span>

namespace Libs::Graphics::Mt::PrevalidaKyty {

struct Adjunto {
	Image*                               imagen = nullptr;
	std::optional<ImageSubresourceRange> rango;
	vk::ImageLayout                      layout = vk::ImageLayout::eUndefined;
	vk::AccessFlags2                     acceso {};
};
struct Lectura {
	uint64_t vaddr = 0, size = 0;
	bool     escribe = false;
};
struct Entrada {
	bool                                termina_previsto = false;
	std::span<const Lectura>            buferes;
	std::span<const Adjunto>            adjuntos;
	std::span<PreparedBindings* const>  prepared;
};

[[nodiscard]] inline uint64_t IdImagen(const Image* i) noexcept {
	return (uint64_t {1} << 63u) | static_cast<uint64_t>(reinterpret_cast<uintptr_t>(i));
}
[[nodiscard]] inline uint64_t IdBufer(const Buffer* b) noexcept {
	return (uint64_t {1} << 62u) | static_cast<uint64_t>(reinterpret_cast<uintptr_t>(b));
}

inline void Prevalida(RenderExecutor& ex, BufferCache& buffers, TextureCache& textures, const Entrada& e,
                      BackendMt::Prevalidacion& out) {
	if (!Prohibido::Activo()) EXIT("[mt] PrevalidaKyty fuera de un Prohibido::Ambito\n");
	if (e.termina_previsto) {
		out.termina = true;
		return;
	}
	for (const auto& b: e.buferes) {
		const auto [buf, off] = buffers.ObtainBuffer(b.vaddr, b.size, b.escribe);
		(void)off;
		if (buf == nullptr) return; // (Necesita ya pedido por ObtainBuffer)
		out.usos.push_back({IdBufer(buf), !b.escribe});
	}
	for (const auto& a: e.adjuntos) {
		EXIT_IF(a.imagen == nullptr);
		if (a.imagen->TransitProhibida(a.layout, a.acceso, a.rango)) return;
		out.usos.push_back({IdImagen(a.imagen), true});
	}
	for (const auto* p: e.prepared) {
		for (size_t i = 0; i < p->runtime->program->info.images.size(); ++i) {
			const Image* im = textures.TryGetImage(p->images[i].image_id);
			if (im == nullptr) {
				(void)Prohibido::Necesita(Prohibido::Punto::Otro);
				return;
			}
			bool adjunto = im->binding.is_target;
			for (const auto& a: e.adjuntos) adjunto = adjunto || a.imagen == im;
			if (adjunto) {
				(void)Prohibido::Necesita(Prohibido::Punto::Otro);
				return;
			}
			out.usos.push_back({IdImagen(im), true});
		}
	}
	ex.TransitaTexturasCommit(vk::CommandBuffer {}, vk::PipelineBindPoint::eGraphics, e.prepared, false);
}

} // namespace Libs::Graphics::Mt::PrevalidaKyty

#endif
