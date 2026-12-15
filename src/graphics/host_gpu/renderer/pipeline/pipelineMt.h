#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_PIPELINEMT_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_PIPELINEMT_H_
// (kyty-base-multihilo, revision B1) Ciclo de vida del handle de un PipelineCache::Pipeline frente a los traductores
// (docs/DISENO-MULTIHILO.md §21). Generico (sin Vulkan): `H` es el handle crudo (VkPipeline en el emulador; un entero o
// un puntero en las pruebas, que usan este mismo codigo).
//
// Escritor unico: el hilo de render (rehacer en BindPipelineHandle, desalojo en EvictIdlePipelines, promocion en
// PromoteOptimized). Lectores: traductores (T), sin cerrojo.
//
// Generacion: un contador por Pipeline, PAR cuando el par (handle, generacion) es estable e IMPAR mientras el escritor lo
// cambia (seqlock). Cada cambio del handle la sube en 2: dos lecturas con la misma generacion vieron el MISMO objeto,
// aunque el valor del handle se repita (ABA: el driver puede devolver el mismo valor a un pipeline rehecho).
//   Escritor: g -> g+1 (relaxed); fence release; handle (release); g+2 (release).
//   Lector:   g1 (acquire); impar -> sin lectura; handle (acquire); fence acquire; g2 (relaxed); g1 != g2 -> sin lectura.
// (Seqlock con atomicos: H.-J. Boehm, "Can seqlocks get along with programming language memory models?", 2012.)
//
// Vida del objeto: un handle que deja de estar en el Pipeline (desalojo; el reemplazado de RamDiet) no se destruye hasta
// que ninguna TexMt::Seccion abierta antes de su retirada siga abierta (TexMt::Retirados). Un traductor lee el handle
// dentro de la Seccion de su trozo, y la union compara la generacion apuntada con la actual (distinta: descarte). Con
// KYTY_MT=0 la marca es 0 y Recoge destruye en la misma llamada: lo mismo que destruir directamente.
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <utility>
#include <vector>

namespace Libs::Graphics::PipelineMt {

template <class H>
struct Lectura {
	H        handle {};
	uint64_t generacion = 0;
};

// T: el par (handle, generacion) coherente. false: el escritor estaba a mitad (el traductor corta).
template <class H>
[[nodiscard]] inline bool Lee(const H& campo, const uint64_t& generacion, Lectura<H>& out) noexcept {
	std::atomic_ref<uint64_t> g(const_cast<uint64_t&>(generacion));
	std::atomic_ref<H>        h(const_cast<H&>(campo));
	const uint64_t            g1 = g.load(std::memory_order_acquire);
	if ((g1 & 1u) != 0) return false;
	const H v = h.load(std::memory_order_acquire);
	std::atomic_thread_fence(std::memory_order_acquire);
	if (g.load(std::memory_order_relaxed) != g1) return false;
	out.handle     = v;
	out.generacion = g1;
	return true;
}

// Escritor (hilo de render): pone `nuevo` y sube la generacion en 2.
template <class H>
inline void Escribe(H& campo, uint64_t& generacion, H nuevo) noexcept {
	std::atomic_ref<uint64_t> g(generacion);
	std::atomic_ref<H>        h(campo);
	const uint64_t            g0 = g.load(std::memory_order_relaxed);
	g.store(g0 + 1, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	h.store(nuevo, std::memory_order_release);
	g.store(g0 + 2, std::memory_order_release);
}

// (5c, condicion I-a) Cerrojos de la cache de pipelines y de los compiladores que tiene ESTE hilo: PipelineCache::m_mutex
// (y el de ProgramCache), la cola de CompileWorkers y la cache de disco de SPIR-V (pipelineCache.cpp: cada sitio que los
// toma pone un CuentaCerrojo justo despues). La union (GrabacionKyty::Ejecuta) y PipelineCache::PromueveMt salen con EXIT
// si no es 0: nunca se llaman dentro de un cerrojo de la cache ni de los compiladores. Con KYTY_MT=0 solo se suma y
// resta un entero del hilo en cada toma (nadie lo lee).
inline thread_local uint32_t t_cerrojos_pc = 0;
struct CuentaCerrojo {
	CuentaCerrojo() noexcept { ++t_cerrojos_pc; }
	~CuentaCerrojo() { --t_cerrojos_pc; }
	CuentaCerrojo(const CuentaCerrojo&)            = delete;
	CuentaCerrojo& operator=(const CuentaCerrojo&) = delete;
};
[[nodiscard]] inline uint32_t CerrojosEnEsteHilo() noexcept { return t_cerrojos_pc; }

// Union (hilo de render, el escritor): la generacion actual (el escritor no puede estar a mitad en su propio hilo).
[[nodiscard]] inline uint64_t Generacion(const uint64_t& generacion) noexcept {
	return std::atomic_ref<uint64_t>(const_cast<uint64_t&>(generacion)).load(std::memory_order_acquire);
}

// Escritor (hilo de render): handles que ya no estan en ningun Pipeline, a la espera de la EBR de TexMt::Seccion.
// `activo` false (KYTY_MT=0): Retira llama a `destruye` en el acto, en el mismo sitio y orden que antes; no guarda nada,
// no llama a TexMt::Retirar ni a MinimoAbierto. `activo` true: marca TexMt::Retirar() (llamar DESPUES de quitar el
// handle del Pipeline con Escribe) y Recoge destruye los que TexMt::Liberable.
template <class H>
class Retirados {
public:
	explicit Retirados(bool activo): m_activo(activo) {}
	template <class D>
	void Retira(H h, D&& destruye) {
		if (!m_activo) {
			destruye(h);
			return;
		}
		m_v.emplace_back(h, TexMt::Retirar());
	}
	template <class D>
	void Recoge(D&& destruye) {
		if (m_v.empty()) return; // (siempre con activo false)
		const uint64_t minimo = TexMt::MinimoAbierto();
		std::erase_if(m_v, [&](const std::pair<H, uint64_t>& e) {
			if (!TexMt::Liberable(e.second, minimo)) return ++m_aplazados, false;
			destruye(e.first);
			return true;
		});
	}
	// Al destruir la cache (sin traductores ni GPU): todo.
	template <class D>
	void Todos(D&& destruye) {
		for (const auto& e: m_v) destruye(e.first);
		m_v.clear();
	}
	[[nodiscard]] size_t   size() const noexcept { return m_v.size(); }
	[[nodiscard]] uint64_t Aplazados() const noexcept { return m_aplazados; }
	[[nodiscard]] bool     Activo() const noexcept { return m_activo; }

private:
	bool                                m_activo;
	std::vector<std::pair<H, uint64_t>> m_v;
	uint64_t                            m_aplazados = 0;
};

} // namespace Libs::Graphics::PipelineMt

#endif
