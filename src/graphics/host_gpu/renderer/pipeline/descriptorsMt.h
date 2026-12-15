#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DESCRIPTORSMT_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DESCRIPTORSMT_H_
// (desc-mt, KYTY_CACHE_MT) Constructor de descriptores por draw FUERA del DescriptorHeap del hilo de render: uno por
// hilo de job (como las listas de rn-envio), con su propio VkDescriptorPool. Escribe EXACTAMENTE la misma disposicion
// que CommitBindings (mismo codigo: AppendNativeWrites en descriptors.cpp): set 0, un binding por (etapa, tipo), los
// recursos en el orden de program.bindings.descriptors, y los push constants del pipeline traducido.
//
// Uso (hilo de job; el PreparedBindings lo llenan ResolveTextureMt / ResolveSamplerMt / ResolveStorageBufferMt):
//   DescriptorSetBuilderMt b(context);          // uno por hilo, vive mientras el hilo
//   b.Recycle(tick_completado_gpu);              // al empezar un fotograma: reutiliza los pools ya terminados
//   Output o; if (!b.Build(bind_point, pipeline, preparados, tick_de_esta_lista, o)) -> hilo de render
//   DescriptorSetBuilderMt::Record(cb_secundario, bind_point, pipeline, o);
// Build no transita imagenes ni pone barreras: solo acepta imagenes ya con su disposicion de lectura (layout puesta
// por ResolveTextureMt) y draws sin GDS. Las transiciones de las texturas las hace quien envia la lista.
// Apagado por defecto: nadie lo usa sin KYTY_CACHE_MT (el hilo de render sigue con CommitBindings, identico).
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"

#include <array>
#include <cstdint>
#include <deque>
#include <span>
#include <utility>
#include <vector>

namespace Libs::Graphics {

class RenderContext;

class DescriptorSetBuilderMt {
public:
	struct Output {
		vk::DescriptorSet                       set  = nullptr; // (sin push descriptors)
		bool                                    push = false;   // push descriptors: `writes` (dstSet nulo)
		std::span<const vk::WriteDescriptorSet> writes;         // valido hasta el siguiente Build
		ShaderRecompiler::IR::PushData          push_data;
		bool                                    has_push_data = false;
		vk::ShaderStageFlags                    push_stages;
		// (mt, revision M2) Lo que AppendNativeWrites leyo del BufferCache (desde T): {BdaTableGeneration leida ANTES,
		// GetBdaPageTableBuffer, GetFaultBuffer, GetLodStatsBuffer} (punteros como enteros). La union los compara con los
		// de ahora (Mt::GrabacionKyty::GlobalesActuales) y descarta si difieren.
		std::array<uint64_t, 4>                 globales {};
	};

	explicit DescriptorSetBuilderMt(RenderContext& context);
	~DescriptorSetBuilderMt(); // (el dueno garantiza que la GPU termino con sus sets)
	DescriptorSetBuilderMt(const DescriptorSetBuilderMt&)            = delete;
	DescriptorSetBuilderMt& operator=(const DescriptorSetBuilderMt&) = delete;

	// Pools cuyo ultimo uso (tick) ya termino en la GPU: se reinician y vuelven a servir.
	void Recycle(uint64_t completed_tick);
	// false: algo que no se puede hacer fuera del hilo de render (GDS, imagen sin disposicion, recurso nulo).
	[[nodiscard]] bool Build(vk::PipelineBindPoint bind_point, const PipelineCache::Pipeline& pipeline,
	                         std::span<const PreparedBindings* const> prepared, uint64_t tick, Output& out);
	// (mt paso 5-2) Lo mismo que Build sin asignar ni escribir ningun set: las escrituras (dstSet nulo, validas hasta el
	// siguiente Build/BuildWrites) y los push constants. Para el grabador T (mt/grabacionKyty.h), que asigna el set en los
	// pools de su hilo (creados por la M: un traductor no crea objetos Vulkan).
	[[nodiscard]] bool BuildWrites(vk::PipelineBindPoint bind_point, std::span<const PreparedBindings* const> prepared,
	                               Output& out);
	static void        Record(vk::CommandBuffer cb, vk::PipelineBindPoint bind_point,
	                          const PipelineCache::Pipeline& pipeline, const Output& out);

private:
	[[nodiscard]] vk::DescriptorSet Allocate(vk::DescriptorSetLayout layout, uint64_t tick);
	void                            NewPool();

	RenderContext&                                      m_context;
	vk::DescriptorPool                                  m_pool      = nullptr;
	uint64_t                                            m_pool_tick = 0;
	std::deque<std::pair<vk::DescriptorPool, uint64_t>> m_used;  // llenos, a la espera de su tick
	std::vector<vk::DescriptorPool>                     m_free;  // ya reiniciados
	std::vector<vk::DescriptorBufferInfo>               m_buffers;
	std::vector<vk::DescriptorImageInfo>                m_images;
	std::vector<vk::WriteDescriptorSet>                 m_writes;
	std::vector<uint32_t>                               m_occurrences;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DESCRIPTORSMT_H_
