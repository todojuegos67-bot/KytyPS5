#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MHSECONDARIES_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_MHSECONDARIES_H_
// (mh-pipelines) Command buffers SECUNDARIOS por hilo de traduccion (render multihilo, docs/MH-PIPELINES.md).
//
// Reglas de Vulkan que esto cumple (validas en cualquier GPU: solo Vulkan 1.0, mas VkCommandBufferInheritanceRenderingInfo
// de 1.3, que el emulador ya exige con dynamicRendering):
//  - Un VkCommandPool solo se usa desde un hilo a la vez: cada hilo de traduccion tiene el suyo (Lane). Asignar, empezar,
//    grabar, terminar y reciclar sus secundarios solo lo hace ese hilo.
//  - vkCmdExecuteCommands solo sincroniza el pool del PRIMARIO: el hilo de render (orquestador) lo llama sobre su primario
//    con los secundarios de todos los hilos, en el orden del juego (Batch::order), sin tocar los pools de los hilos.
//  - Un secundario no se vuelve a grabar hasta que la GPU termino la ejecucion del primario que lo llevo: el orquestador
//    marca cada uno con el tick de esa entrega (Execute) y el hilo dueno lo recicla solo cuando el tick completado lo
//    alcanza (Begin recibe el tick completado; nunca espera a la GPU).
//  - Sin ONE_TIME_SUBMIT ni SIMULTANEOUS_USE: cada secundario se ejecuta en un solo primario una sola vez.
//  - Tras un secundario el estado ligado del primario no vale (pipeline, sets, estado dinamico): quien llama a Execute
//    invalida su cache de estado (CommandBuffer::InvalidateGraphicsState), como ya hace rn-envio.
//
// Con un solo hilo nadie crea Lanes: comportamiento identico al de antes (no se usa ningun secundario).
#include "graphics/host_gpu/vulkanCommon.h" // (mismas macros de vulkan.hpp que el resto: cargador dinamico, sin excepciones)

#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <span>
#include <vector>

namespace Libs::Graphics::MhSecondaries {

// Un secundario grabado, listo para el orquestador: su posicion en el orden del juego y su manejador.
struct Recorded {
	uint64_t          order  = 0; // (secuencia del trozo de DCB que lo grabo; el orquestador ejecuta de menor a mayor)
	vk::CommandBuffer handle = nullptr;
	uint32_t          lane   = 0;
	// (El tick de su Slot: el orquestador lo marca sin tocar el contenedor del Lane, que su hilo puede estar haciendo crecer.)
	std::atomic<uint64_t>* tick = nullptr;
};

// Lo que hereda el secundario del primario. Fuera de un pase de render: todo vacio. Dentro de un pase de dynamic
// rendering: los formatos de sus adjuntos y sus muestras (deben ser los del vkCmdBeginRendering del primario).
struct Inheritance {
	bool                      inside_rendering = false;
	std::vector<vk::Format>   color_formats;
	vk::Format                depth_format     = vk::Format::eUndefined;
	vk::Format                stencil_format   = vk::Format::eUndefined;
	vk::SampleCountFlagBits   samples          = vk::SampleCountFlagBits::e1;
	uint32_t                  view_mask        = 0;
};

class Pools;

// Los secundarios de UN hilo de traduccion (su pool y sus buferes). Solo su hilo llama a Begin/End.
class Lane {
public:
	Lane(const Lane&)            = delete;
	Lane& operator=(const Lane&) = delete;
	~Lane();

	// Empieza un secundario (reciclado si la GPU termino con uno, si no uno nuevo del pool). `completed_tick`: el
	// ultimo tick que la GPU termino (MasterSemaphore::KnownGpuTick o equivalente). Solo un secundario abierto a la vez.
	[[nodiscard]] vk::CommandBuffer Begin(const Inheritance& inheritance, uint64_t completed_tick);
	// Igual que Begin pero sin abortar: fallo de Vulkan -> nulo (what/why: que fallo). Camino de medida (KYTY_MT_3B=2).
	[[nodiscard]] vk::CommandBuffer TryBegin(const Inheritance& inheritance, uint64_t completed_tick, const char** what = nullptr,
	                                         vk::Result* why = nullptr);
	// Termina el abierto y lo devuelve con su orden en el juego.
	[[nodiscard]] Recorded End(uint64_t order);
	// Descarta el abierto sin ejecutarlo (una traduccion que se rinde): vuelve libre tal cual.
	void Discard();

	[[nodiscard]] uint32_t Index() const { return m_index; }
	[[nodiscard]] size_t   Allocated() const { return m_slots.size(); }

private:
	friend class Pools;
	Lane(vk::Device device, uint32_t queue_family, uint32_t index);
	struct Slot {
		vk::CommandBuffer     handle = nullptr;
		// 0: libre; UINT64_MAX: grabando o grabado sin entregar; si no, el tick de la entrega que lo ejecuto.
		std::atomic<uint64_t> tick {0};
	};
	vk::Device       m_device;
	vk::CommandPool  m_pool = nullptr;
	uint32_t         m_index = 0;
	uint32_t         m_open  = UINT32_MAX;
	std::deque<Slot> m_slots; // (deque: un Slot no se mueve al crecer; el orquestador escribe su tick)
};

// Todos los Lanes, y la ejecucion en orden en el primario.
class Pools {
public:
	Pools(vk::Device device, uint32_t queue_family): m_device(device), m_queue_family(queue_family) {}
	Pools(const Pools&)            = delete;
	Pools& operator=(const Pools&) = delete;
	~Pools(); // (la GPU debe haber terminado con todo lo entregado: quien destruye espera antes)

	// El Lane del hilo `index` (0..N-1), creado la primera vez. Se puede llamar desde cualquier hilo; el Lane devuelto
	// solo lo usa el hilo `index`.
	[[nodiscard]] Lane& ForThread(uint32_t index);

	// En el hilo del primario (orquestador), en la materializacion serial: ordena `batch` por `order` (estable) y graba
	// un unico vkCmdExecuteCommands en `primary`; marca cada secundario con `submit_tick` (el tick con el que se
	// entregara el primario). Devuelve cuantos ejecuto. Quien llama invalida despues su estado ligado.
	uint32_t Execute(vk::CommandBuffer primary, std::span<Recorded> batch, uint64_t submit_tick);

private:
	vk::Device                         m_device;
	uint32_t                           m_queue_family = 0;
	std::mutex                         m_mutex; // (solo para crear y listar Lanes)
	std::vector<std::unique_ptr<Lane>> m_lanes;
};

} // namespace Libs::Graphics::MhSecondaries

#endif
