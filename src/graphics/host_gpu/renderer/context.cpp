#include "common/assert.h"
#include "common/common.h"
#include "common/profiler.h"
#include "common/threads.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.h"
#include "graphics/host_gpu/renderer/render.h"
#include "live-counters.h"
#include "live-trace.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif

#include <algorithm>
#include <bit>
#include <cstring>
#include <atomic>

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_speculate_mode; // KYTY_SPECULATE (graphics/guest_gpu/speculation.cpp)
}

namespace Libs::Graphics {

CommandBuffer::CommandBuffer(CommandScheduler& scheduler)
    : m_context(scheduler.Context()), m_graphics(scheduler.Graphics()) {}

// A weave worker's view (render.h): `real`'s context, graphics and handle (aimed at the apart marker next, Aim), with
// the worker's own registers. Its graphics generation is one no other CommandBuffer object has had or will reach (2^20
// InvalidateGraphicsState calls apart, from 2^61; Begin's placeholder segments take theirs from 2^62): the emission
// caches that key on (handle, generation) never take another buffer's bound state for its own, the marker being every
// view's handle.
CommandBuffer::CommandBuffer(const CommandBuffer& real, HW::Context& registers, HW::UserConfig& user_config,
                             HW::Shader& shaders)
    : m_context(real.m_context), m_graphics(real.m_graphics), m_buffer(real.m_buffer), m_registers(&registers),
      m_user_config(&user_config), m_shaders(&shaders) {
	static std::atomic<uint64_t> g_view_generation {uint64_t {1} << 61u};
	m_graphics_generation = g_view_generation.fetch_add(uint64_t {1} << 20u, std::memory_order_relaxed);
}

bool CommandBuffer::IsInvalid() const {
	return m_buffer == nullptr;
}

vk::CommandBuffer CommandBuffer::Handle() const {
	// (An empty buffer: none. Read by the worker packets' splice only: KYTY_SPECULATE=4.)
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) ++m_handle_requests;
	EXIT_IF(IsInvalid());
	FlushCopyRun();
	if (m_compute_access_pending) {
		ShaderAccessBarrier(m_buffer, vk::PipelineStageFlagBits::eComputeShader);
		m_compute_access_pending = false;
	}
	return m_buffer;
}

vk::CommandBuffer CommandBuffer::ChainHandle() const {
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) ++m_handle_requests; // (as Handle)
	EXIT_IF(IsInvalid() || m_rendering);
	FlushCopyRun();
	return m_buffer;
}

void CommandBuffer::FlushRunTail() const {
	if (m_run_tail.empty()) return;
	VulkanMemoryBarrier between {};
	between.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	between.dstAccessMask = vk::AccessFlagBits::eTransferRead;
	m_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, 1, &between,
	                         0, nullptr, 0, nullptr);
	for (const auto& tail: m_run_tail) {
		const vk::BufferCopy copy {tail.source_offset, tail.destination_offset, tail.size};
		m_buffer.copyBuffer(tail.source, tail.destination, 1, &copy);
	}
	m_run_tail.clear();
	// (The host reads the snapshots after the submission completes.)
	VulkanMemoryBarrier host {};
	host.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	host.dstAccessMask = vk::AccessFlagBits::eHostRead;
	m_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eHost, {}, 1, &host, 0,
	                         nullptr, 0, nullptr);
}

void CommandBuffer::CopyAfterRun(vk::Buffer source, uint64_t source_offset, vk::Buffer destination,
                                 uint64_t destination_offset, uint64_t size) const {
	EXIT_IF(IsInvalid() || m_rendering || m_copy_run.empty());
	const VkBuffer src = source, dst = destination;
	m_run_tail.push_back({src, dst, source_offset, destination_offset, size});
	// A later copy of the run that writes what this reads, or touches what this writes, starts a new run first.
	m_copy_run.push_back({src, source_offset, source_offset + size, false});
	m_copy_run.push_back({dst, destination_offset, destination_offset + size, true});
}

void CommandBuffer::FlushCopyRun() const {
	if (m_copy_run.empty()) return;
	m_copy_run.clear();
	FlushRunTail();
	VulkanMemoryBarrier after {};
	after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	after.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
	m_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eAllCommands, {}, 1, &after,
	                         0, nullptr, 0, nullptr);
}

vk::CommandBuffer CommandBuffer::CopyRunHandle(vk::Buffer source, uint64_t source_offset, vk::Buffer destination,
                                               uint64_t destination_offset, uint64_t size) const {
	++m_handle_requests; // (an empty buffer: none)
	EXIT_IF(IsInvalid() || m_rendering);
	const auto meets = [](const CopyRunRange& range, VkBuffer buffer, uint64_t begin, uint64_t end) {
		return range.buffer == buffer && begin < range.end && range.begin < end;
	};
	const VkBuffer src = source, dst = destination;
	bool           opens = m_copy_run.empty();
	for (const auto& range: m_copy_run)
		if ((range.written && meets(range, src, source_offset, source_offset + size)) ||
		    meets(range, dst, destination_offset, destination_offset + size)) {
			opens = true;
			break;
		}
	if (opens) {
		// Everything before (the previous run too) ahead of the run's copies.
		const auto          native = Handle();
		VulkanMemoryBarrier before {};
		before.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
		before.dstAccessMask = vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
		native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eTransfer, {}, 1,
		                       &before, 0, nullptr, 0, nullptr);
	}
	m_copy_run.push_back({src, source_offset, source_offset + size, false});
	m_copy_run.push_back({dst, destination_offset, destination_offset + size, true});
	return m_buffer;
}

void CommandBuffer::ContinueComputeChain() const {
	EXIT_IF(IsInvalid() || m_rendering);
	m_compute_access_pending = true;
}

vk::CommandBuffer CommandBuffer::HandleForFullBarrier() const {
	++m_handle_requests; // (an empty buffer: none)
	EXIT_IF(IsInvalid());
	// The caller records a full AllCommands memory dependency immediately (after the run's owed copies).
	m_compute_access_pending = false;
	if (!m_copy_run.empty()) FlushRunTail();
	m_copy_run.clear();
	return m_buffer;
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
static void ReplayBegin(std::span<const LocalVulkanRecording::Segment> segments,
                        const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto command = *static_cast<const VkCommandBuffer*>(segments[0].data);
	VkCommandBufferBeginInfo info {};
	info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	if (dispatch.vkBeginCommandBuffer(command, &info) != VK_SUCCESS) {
		EXIT("deferred vkBeginCommandBuffer failed\n");
	}
	const auto slot = *static_cast<const uint32_t*>(segments[1].data);
	if (slot != UINT32_MAX && LiveTrace::g_timestamp_pool != nullptr) {
		const auto pool = static_cast<VkQueryPool>(LiveTrace::g_timestamp_pool);
		dispatch.vkCmdResetQueryPool(command, pool, slot * 2u, 2u);
		dispatch.vkCmdWriteTimestamp(command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, pool, slot * 2u);
	}
}
#endif

void CommandBuffer::Begin(bool placeholder) {
	EXIT_IF(m_rendering || IsInvalid());
	InvalidateGraphicsState();
	m_barrier_work = UINT64_MAX;
	m_handle_requests = 0;
	m_copy_run.clear();
	m_run_tail.clear();
	if (placeholder) {
		// Every speculation's segments name the same placeholder handle, and the emission caches that reuse what a
		// command buffer has bound key on (handle, GraphicsGeneration): each segment takes a generation no other
		// CommandBuffer object has had or will reach (2^20 InvalidateGraphicsState calls apart), so no segment
		// takes another's bound state for its own (a real buffer's handle told them apart).
		static std::atomic<uint64_t> g_segment_generation {uint64_t {1} << 62u};
		m_graphics_generation = g_segment_generation.fetch_add(uint64_t {1} << 20u, std::memory_order_relaxed);
		m_timestamp_slot      = UINT32_MAX;
		return;
	}
	// Not Handle(): nothing may be recorded before the buffer begins.
	const vk::CommandBuffer buffer = m_buffer;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// The recording worker owns this pool's buffers while it replays them; begin there too.
	{
		const VkCommandBuffer raw = buffer;
		m_timestamp_slot          = LiveTrace::g_on.load(std::memory_order_relaxed) && LiveTrace::g_timestamp_pool
		                                ? LiveTrace::g_timestamp_next.fetch_add(1) % LiveTrace::TimestampSlots
		                                : UINT32_MAX;
		const LocalVulkanRecording::Segment segments[] {{&raw, sizeof(raw)}, {&m_timestamp_slot, sizeof(m_timestamp_slot)}};
		if (LocalVulkanRecording::EnqueueDeferred(ReplayBegin, segments, false)) {
			return;
		}
	}
#endif

	vk::CommandBufferBeginInfo begin_info {};
	begin_info.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;

	auto result = buffer.begin(&begin_info);

	EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess);
}

void CommandBuffer::InvalidateGraphicsState() const noexcept {
	++m_graphics_generation;
}

void CommandBuffer::End() const {
	EndRendering();
	auto buffer = Handle();

	auto result = buffer.end();

	EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess);
}

void CommandBuffer::SetDebugInfo(uint32_t op, uint64_t submit_id, uint32_t arg0, uint32_t arg1,
                                 uint32_t arg2, uint32_t arg3, uint64_t arg4) {
	m_debug_op        = op;
	m_debug_submit_id = submit_id;
	m_debug_arg0      = arg0;
	m_debug_arg1      = arg1;
	m_debug_arg2      = arg2;
	m_debug_arg3      = arg3;
	m_debug_arg4      = arg4;
}

// The same rendering: the size, the layers, the depth/stencil attachment and the color attachments up to the count
// (those past it are no part of a rendering). (All eight compared, at every table draw: ~1% of the render thread at
// Latria standing.)
// The store of a depth or stencil aspect the attachment's layout makes read-only: none. The draws of such a pass cannot
// write that aspect, and a store is a write for synchronization (a pass sampling the depth buffer it tests against, then
// the next transition of it: a write-after-write the barrier, made for the shader reads before it, did not cover).
[[gnu::noinline]] static vk::AttachmentStoreOp DepthStoreOp(vk::ImageLayout layout) {
	switch (layout) {
		case vk::ImageLayout::eDepthStencilReadOnlyOptimal:
		case vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal:
		case vk::ImageLayout::eDepthReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
		default: return vk::AttachmentStoreOp::eStore;
	}
}
[[gnu::noinline]] static vk::AttachmentStoreOp StencilStoreOp(vk::ImageLayout layout) {
	switch (layout) {
		case vk::ImageLayout::eDepthStencilReadOnlyOptimal:
		case vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal:
		case vk::ImageLayout::eStencilReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
		default: return vk::AttachmentStoreOp::eStore;
	}
}

static bool SameRendering(const RenderState& a, const RenderState& b) {
	if (a.num_color_attachments != b.num_color_attachments || a.width != b.width || a.height != b.height ||
	    a.num_layers != b.num_layers || !(a.depth_stencil_attachment == b.depth_stencil_attachment))
		return false;
	for (uint32_t i = 0; i < a.num_color_attachments; i++)
		if (!(a.color_attachments[i] == b.color_attachments[i])) return false;
	return true;
}

void CommandBuffer::BeginRendering(const RenderState& state) const {
	EXIT_IF(state.width == 0 || state.height == 0 || state.num_layers == 0 ||
	        state.num_color_attachments > RENDER_COLOR_ATTACHMENTS_MAX);
	if (m_rendering && SameRendering(m_render_state, state)) {
		return;
	}
	EndRendering();

	std::array<vk::RenderingAttachmentInfo, RENDER_COLOR_ATTACHMENTS_MAX> colors {};
	for (uint32_t i = 0; i < state.num_color_attachments; i++) {
		const auto& attachment = state.color_attachments[i];
		colors[i].imageView    = attachment.image_view;
		colors[i].imageLayout  = attachment.image_layout;
		colors[i].loadOp =
		    attachment.is_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
		colors[i].storeOp                 = vk::AttachmentStoreOp::eStore;
		colors[i].clearValue.color.uint32 = attachment.clear_value;
	}

	const auto&                 depth_stencil = state.depth_stencil_attachment;
	vk::RenderingAttachmentInfo depth {};
	depth.imageView   = depth_stencil.image_view;
	depth.imageLayout = depth_stencil.image_layout;
	depth.loadOp =
	    depth_stencil.depth_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
	depth.storeOp                       = DepthStoreOp(depth_stencil.image_layout);
	depth.clearValue.depthStencil.depth = std::bit_cast<float>(depth_stencil.clear_value[0]);

	vk::RenderingAttachmentInfo stencil {};
	stencil.imageView   = depth_stencil.image_view;
	stencil.imageLayout = depth_stencil.image_layout;
	stencil.loadOp =
	    depth_stencil.stencil_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
	stencil.storeOp                         = StencilStoreOp(depth_stencil.image_layout);
	stencil.clearValue.depthStencil.stencil = depth_stencil.clear_value[1];

	vk::RenderingInfo rendering {};
	rendering.renderArea.extent    = {state.width, state.height};
	rendering.layerCount           = state.num_layers;
	rendering.colorAttachmentCount = state.num_color_attachments;
	rendering.pColorAttachments    = colors.data();
	rendering.pDepthAttachment     = depth_stencil.has_depth ? &depth : nullptr;
	rendering.pStencilAttachment   = depth_stencil.has_stencil ? &stencil : nullptr;
	m_secondary_contents           = false;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// (KYTY_WEAVE_SECONDARIES: the weave's whole strands may run in it from their workers' secondaries, beside its own.)
	if (LocalVulkanRecording::SecondaryPasses()) {
		rendering.flags = vk::RenderingFlags(static_cast<VkRenderingFlags>(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT |
		                                                                  VK_RENDERING_CONTENTS_INLINE_BIT_KHR));
		m_secondary_contents = true;
	}
#endif
	// (Mode 4: a hook set around this call (RenderingHookScope, a worker's table draw under a captured state whose commit
	// makes a colour target) records it instead when it names a view the commit makes. The global first.)
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 0 || t_rendering_hook == nullptr ||
	    !t_rendering_hook(t_rendering_hook_data, Handle(), rendering))
		Handle().beginRendering(rendering);
	LiveCounters::Add(LiveCounters::RenderPasses);
	m_render_state = state;
	m_rendering    = true;
}

void CommandBuffer::EndRendering() const {
	if (!m_rendering) {
		return;
	}
	Handle().endRendering();
	m_rendering    = false;
	m_render_state = {};
	m_secondary_contents = false;
}

void CommandBuffer::ResumeRendering(const RenderState& state) const {
	RenderState load = state;
	for (uint32_t i = 0; i < load.num_color_attachments; i++) {
		load.color_attachments[i].is_clear = false;
	}
	load.depth_stencil_attachment.depth_clear   = false;
	load.depth_stencil_attachment.stencil_clear = false;
	BeginRendering(load);
	m_render_state = state;
}

// A weave worker's view, inside its strand: the pass in progress ended and `next` begun, both recorded into the view's
// buffer. The strand's first pass is the turn's, begun on the GPU thread's buffer, so the view keeps no pass of its
// own: it stays as if outside one (the turn's splice adopts the pass a part leaves open, AdoptRendering).
void CommandBuffer::PassChange(const RenderState& next) {
	Handle().endRendering();
	m_rendering = false;
	BeginRendering(next);
	m_rendering    = false;
	m_render_state = {};
}

bool CommandBuffer::RenderingWith(const RenderState& state) const {
	return m_rendering && SameRendering(m_render_state, state);
}

} // namespace Libs::Graphics
