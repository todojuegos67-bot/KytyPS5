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
// Las reglas (asegurado, texturas que son adjunto) son las del NUCLEO comun mt/prevalida.h (pg6), el mismo que usa la prueba
// de enlace; aqui solo la fuente Kyty. Adjunto con `desc`: TextureCache::PgAdjuntoMt (algo que subir, limpieza DCC);
// textura: PgTexturaMt (huecos, limpieza DCC/HTile, subida).
// Hay que llamarlo dentro de un Mt::Prohibido::Ambito (EXIT si no). Sin efectos. Nadie lo llama con KYTY_MT=0.
#include "graphics/guest_gpu/mt/prevalida.h"
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/render.h"

#include "common/assert.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Libs::Graphics::Mt::PrevalidaKyty {

struct Adjunto {
	Image*                               imagen = nullptr;
	std::optional<ImageSubresourceRange> rango;
	vk::ImageLayout                      layout = vk::ImageLayout::eUndefined;
	vk::AccessFlags2                     acceso {};
	const TextureCache::ImageDesc*       desc = nullptr; // (si se sabe: subidas/limpiezas pendientes de FindRenderTarget)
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

// La fuente Kyty del nucleo (mt/prevalida.h). Sin efectos.
class Fuente {
public:
	Fuente(RenderExecutor& ex, BufferCache& b, TextureCache& t, const Entrada& e): m_ex(ex), m_b(b), m_t(t), m_e(e) {
		for (const auto* p: e.prepared)
			for (size_t i = 0; i < p->runtime->program->info.images.size(); ++i) m_tex.push_back(&p->images[i]);
	}
	[[nodiscard]] bool   TerminaPrevisto() const { return m_e.termina_previsto; }
	[[nodiscard]] bool   Eventos() const { return false; } // (los puntos del planificador los dan las consultas de abajo)
	[[nodiscard]] size_t NumBuferes() const { return m_e.buferes.size(); }
	[[nodiscard]] bool   Bufer(size_t i, uint64_t& id) {
		const auto& b         = m_e.buferes[i];
		const auto [buf, off] = m_b.ObtainBuffer(b.vaddr, b.size, b.escribe); // (modo activo: consulta pura de PG-3)
		(void)off;
		if (buf == nullptr) return true; // (Necesita ya pedido)
		id = IdBufer(buf);
		return false;
	}
	[[nodiscard]] bool     BuferEscribe(size_t i) const { return m_e.buferes[i].escribe; }
	[[nodiscard]] size_t   NumAdjuntos() const { return m_e.adjuntos.size(); }
	[[nodiscard]] bool     AdjuntoPide(size_t i) {
		const auto& a = m_e.adjuntos[i];
		EXIT_IF(a.imagen == nullptr);
		if (a.desc != nullptr && m_t.PgAdjuntoMt(*a.imagen, *a.desc)) return Prohibido::Necesita(Prohibido::Punto::Subida);
		return a.imagen->TransitProhibida(a.layout, a.acceso, a.rango);
	}
	[[nodiscard]] uint64_t AdjuntoId(size_t i) const { return IdImagen(m_e.adjuntos[i].imagen); }
	[[nodiscard]] size_t   NumTexturas() const { return m_tex.size(); }
	[[nodiscard]] bool     TexturaPide(size_t i) {
		const Image* im = Img(i);
		if (im == nullptr) return Prohibido::Necesita(Prohibido::Punto::Otro);
		const uint8_t p = m_t.PgTexturaMt(*im, m_tex[i]->desc);
		if (p < static_cast<uint8_t>(Prohibido::Punto::Count)) return Prohibido::Necesita(static_cast<Prohibido::Punto>(p));
		return false;
	}
	[[nodiscard]] uint64_t TexturaId(size_t i) { return IdImagen(Img(i)); }
	[[nodiscard]] bool     TexturaEsAdjunto(size_t i) {
		const Image* im = Img(i);
		if (im == nullptr) return false; // (TexturaPide lo manda a serie)
		bool adjunto = im->binding.is_target;
		for (const auto& a: m_e.adjuntos) adjunto = adjunto || a.imagen == im;
		return adjunto;
	}
	[[nodiscard]] bool TexturaEscribe(size_t i) {
		const Image* im = Img(i);
		return m_tex[i]->desc.type == TextureCache::BindingType::Storage || (im != nullptr && im->binding.shader_write);
	}
	[[nodiscard]] bool TransitsTexturas() {
		m_ex.TransitaTexturasCommit(vk::CommandBuffer {}, vk::PipelineBindPoint::eGraphics, m_e.prepared, false);
		return Prohibido::t_necesita;
	}

private:
	[[nodiscard]] const Image* Img(size_t i) { return m_t.TryGetImage(m_tex[i]->image_id); }
	RenderExecutor&                    m_ex;
	BufferCache&                       m_b;
	TextureCache&                      m_t;
	const Entrada&                     m_e;
	std::vector<const TextureBinding*> m_tex;
};

inline void Prevalida(RenderExecutor& ex, BufferCache& buffers, TextureCache& textures, const Entrada& e,
                      BackendMt::Prevalidacion& out) {
	if (!Prohibido::Activo()) EXIT("[mt] PrevalidaKyty fuera de un Prohibido::Ambito\n");
	Fuente f(ex, buffers, textures, e);
	PrevalidaNucleo::Prevalida(f, out);
}

} // namespace Libs::Graphics::Mt::PrevalidaKyty

#endif
