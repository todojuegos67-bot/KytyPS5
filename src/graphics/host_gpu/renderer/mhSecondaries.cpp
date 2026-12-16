// (mh-pipelines) Command buffers secundarios por hilo de traduccion: ver mhSecondaries.h y docs/MH-PIPELINES.md.
#include "graphics/host_gpu/renderer/mhSecondaries.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace Libs::Graphics::MhSecondaries {

namespace {
constexpr uint64_t Busy = UINT64_MAX;

[[noreturn]] void Fail(const char* what, vk::Result result) {
	std::printf("[mh-secundarios] %s fallo: %s\n", what, vk::to_string(result).c_str());
	std::fflush(stdout);
	std::abort();
}
} // namespace

Lane::Lane(vk::Device device, uint32_t queue_family, uint32_t index): m_device(device), m_index(index) {
	vk::CommandPoolCreateInfo create {};
	create.queueFamilyIndex = queue_family;
	// (RESET: Begin vuelve a empezar uno ya ejecutado sin vaciar el pool entero; TRANSIENT: se regraban cada fotograma.)
	create.flags = vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
	if (const auto result = m_device.createCommandPool(&create, nullptr, &m_pool); result != vk::Result::eSuccess)
		Fail("vkCreateCommandPool", result);
}

Lane::~Lane() {
	// (Los buferes se liberan con el pool.)
	if (m_pool) m_device.destroyCommandPool(m_pool, nullptr);
}

vk::CommandBuffer Lane::Begin(const Inheritance& inheritance, uint64_t completed_tick) {
	const char*       what   = nullptr;
	vk::Result        result = vk::Result::eSuccess;
	vk::CommandBuffer cb     = TryBegin(inheritance, completed_tick, &what, &result);
	if (!cb) Fail(what, result);
	return cb;
}

vk::CommandBuffer Lane::TryBegin(const Inheritance& inheritance, uint64_t completed_tick, const char** what, vk::Result* why) {
	const auto falla = [&](const char* w, vk::Result r) -> vk::CommandBuffer {
		if (what != nullptr) *what = w;
		if (why != nullptr) *why = r;
		return nullptr;
	};
	if (m_open != UINT32_MAX) return falla("Begin con un secundario abierto", vk::Result::eErrorUnknown);
	uint32_t found = UINT32_MAX;
	for (uint32_t i = 0; i < m_slots.size(); i++) {
		const auto tick = m_slots[i].tick.load(std::memory_order_acquire);
		if (tick == 0 || (tick != Busy && tick <= completed_tick)) {
			found = i;
			break;
		}
	}
	if (found == UINT32_MAX) {
		vk::CommandBufferAllocateInfo allocate {};
		allocate.commandPool        = m_pool;
		allocate.level              = vk::CommandBufferLevel::eSecondary;
		allocate.commandBufferCount = 1;
		vk::CommandBuffer handle    = nullptr;
		if (const auto result = m_device.allocateCommandBuffers(&allocate, &handle); result != vk::Result::eSuccess)
			return falla("vkAllocateCommandBuffers", result);
		auto& slot  = m_slots.emplace_back();
		slot.handle = handle;
		found       = static_cast<uint32_t>(m_slots.size() - 1);
	}
	auto& slot = m_slots[found];
	slot.tick.store(Busy, std::memory_order_relaxed);

	vk::CommandBufferInheritanceRenderingInfo rendering {};
	vk::CommandBufferInheritanceInfo          inherit {};
	vk::CommandBufferBeginInfo                begin {};
	if (inheritance.inside_rendering) {
		rendering.colorAttachmentCount    = static_cast<uint32_t>(inheritance.color_formats.size());
		rendering.pColorAttachmentFormats = inheritance.color_formats.data();
		rendering.depthAttachmentFormat   = inheritance.depth_format;
		rendering.stencilAttachmentFormat = inheritance.stencil_format;
		rendering.rasterizationSamples    = inheritance.samples;
		rendering.viewMask                = inheritance.view_mask;
		inherit.pNext                     = &rendering;
		begin.flags                       = vk::CommandBufferUsageFlagBits::eRenderPassContinue;
	}
	begin.pInheritanceInfo = &inherit; // (obligatorio en un secundario, aunque este vacio)
	if (const auto result = slot.handle.begin(&begin); result != vk::Result::eSuccess) {
		slot.tick.store(0, std::memory_order_release); // (no empezado: libre otra vez)
		return falla("vkBeginCommandBuffer", result);
	}
	m_open = found;
	return slot.handle;
}

Recorded Lane::End(uint64_t order) {
	if (m_open == UINT32_MAX) Fail("End sin secundario abierto", vk::Result::eErrorUnknown);
	auto& slot = m_slots[m_open];
	m_open     = UINT32_MAX;
	slot.handle.end();
	return {.order = order, .handle = slot.handle, .lane = m_index, .tick = &slot.tick};
}

void Lane::Discard() {
	if (m_open == UINT32_MAX) return;
	auto& slot = m_slots[m_open];
	m_open     = UINT32_MAX;
	slot.handle.reset(); // (permitido en estado de grabacion; nunca se entrego)
	slot.tick.store(0, std::memory_order_release);
}

Pools::~Pools() = default;

Lane& Pools::ForThread(uint32_t index) {
	std::lock_guard lock(m_mutex);
	if (index >= m_lanes.size()) m_lanes.resize(index + 1);
	if (!m_lanes[index]) m_lanes[index] = std::unique_ptr<Lane>(new Lane(m_device, m_queue_family, index));
	return *m_lanes[index];
}

uint32_t Pools::Execute(vk::CommandBuffer primary, std::span<Recorded> batch, uint64_t submit_tick) {
	if (batch.empty()) return 0;
	// (0 es "libre" y UINT64_MAX "grabando": el tick de una entrega real nunca es ninguno de los dos.)
	if (submit_tick == 0 || submit_tick == Busy) Fail("Execute con un tick invalido", vk::Result::eErrorUnknown);
	std::stable_sort(batch.begin(), batch.end(), [](const Recorded& a, const Recorded& b) { return a.order < b.order; });
	thread_local std::vector<vk::CommandBuffer> handles;
	handles.clear();
	for (const auto& r: batch) handles.push_back(r.handle);
	primary.executeCommands(static_cast<uint32_t>(handles.size()), handles.data());
	// (Despues de grabarlos: un Lane no puede reciclar uno hasta que la GPU termine `submit_tick`.)
	for (const auto& r: batch)
		if (r.tick != nullptr) r.tick->store(submit_tick, std::memory_order_release);
	return static_cast<uint32_t>(handles.size());
}

} // namespace Libs::Graphics::MhSecondaries
