// KYTY_EMU_BARRIER_SKIP validator, second stage: the REAL Vulkan layers. Links the shipped
// barrierSink.cpp, barrierSkip.cpp (BarrierSkip::Core / JudgeDispatch / NoteEmuBarrier / NoteFlush) and
// barrierMerge.cpp (merge + coalesce, installed in the order vulkanWindow.cpp uses), installs them on
// VULKAN_HPP_DEFAULT_DISPATCHER over fake driver entry points that log what reaches the driver, and feeds
// them the command streams of emu_barrier_skip_sim.cpp exactly as the renderer records them:
//   renderCompute.cpp DispatchDirectRecord (pre barrier for storage writes, emu_barriers condition,
//   JudgeDispatch + SetNextDispatch, post barrier), CommandRecorder lambdas (emuDispatchBarrier,
//   guestPipelineBarrier2, dispatch with SetCommandDispatch, pipelineBarrier), graphicsRun.cpp
//   (EmitSkippableCsFlush / EmitGlobalBarrier with EndRendering first), the scheduler's rendering
//   begin/end, and NoteUnhookedCommands for FidelityFX/NGX.
// The flags are read once per process (like the emulator): run it once per configuration:
//   (none)                    the base build
//   KYTY_BARRIER_SKIP=1       barrier-skip only
//   KYTY_EMU_BARRIER_SKIP=1   this change
// Build: see build_emu_layer_sim.sh. Run: emu_layer_sim <seed> <streams> <frames> [gap-ms-per-barrier]

#define EMU_SIM_NO_MAIN
#include "emu_barrier_skip_sim.cpp"

#include "graphics/host_gpu/renderer/barrierMerge.h"
#include "graphics/host_gpu/renderer/barrierSink.h"
#include "graphics/host_gpu/renderer/barrierSkip.h"

#include <cstdint>

namespace BS = Libs::Graphics::BarrierSkip;
namespace G  = Libs::Graphics;

namespace {

std::vector<Event>* g_out = nullptr;
int                 g_cur = -1;
uint64_t            g_driver_barriers = 0;

VKAPI_ATTR VkResult VKAPI_CALL FBegin(VkCommandBuffer, const VkCommandBufferBeginInfo*) { return VK_SUCCESS; }
VKAPI_ATTR VkResult VKAPI_CALL FEnd(VkCommandBuffer) { return VK_SUCCESS; }
VKAPI_ATTR VkResult VKAPI_CALL FReset(VkCommandBuffer, VkCommandBufferResetFlags) { return VK_SUCCESS; }
VKAPI_ATTR void VKAPI_CALL FBeginRendering(VkCommandBuffer, const VkRenderingInfo*) {}
VKAPI_ATTR void VKAPI_CALL FEndRendering(VkCommandBuffer) {}
void Barrier() {
	g_out->push_back({true, -1});
	g_driver_barriers++;
}
VKAPI_ATTR void VKAPI_CALL FBarrier(VkCommandBuffer, VkPipelineStageFlags, VkPipelineStageFlags, VkDependencyFlags,
                                    uint32_t, const VkMemoryBarrier*, uint32_t, const VkBufferMemoryBarrier*, uint32_t,
                                    const VkImageMemoryBarrier*) {
	Barrier();
}
VKAPI_ATTR void VKAPI_CALL FBarrier2(VkCommandBuffer, const VkDependencyInfo*) { Barrier(); }
void Work() { g_out->push_back({false, g_cur}); }
VKAPI_ATTR void VKAPI_CALL FDraw(VkCommandBuffer, uint32_t, uint32_t, uint32_t, uint32_t) { Work(); }
VKAPI_ATTR void VKAPI_CALL FDispatch(VkCommandBuffer, uint32_t, uint32_t, uint32_t) { Work(); }
VKAPI_ATTR void VKAPI_CALL FDispatchIndirect(VkCommandBuffer, VkBuffer, VkDeviceSize) { Work(); }
VKAPI_ATTR void VKAPI_CALL FCopyBuffer(VkCommandBuffer, VkBuffer, VkBuffer, uint32_t, const VkBufferCopy*) { Work(); }
VKAPI_ATTR void VKAPI_CALL FTimestamp(VkCommandBuffer, VkPipelineStageFlagBits, VkQueryPool, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL FTrace(VkCommandBuffer, const VkStridedDeviceAddressRegionKHR*,
                                  const VkStridedDeviceAddressRegionKHR*, const VkStridedDeviceAddressRegionKHR*,
                                  const VkStridedDeviceAddressRegionKHR*, uint32_t, uint32_t, uint32_t) {
	Work();
}
VKAPI_ATTR void VKAPI_CALL FBuildAs(VkCommandBuffer, uint32_t, const VkAccelerationStructureBuildGeometryInfoKHR*,
                                    const VkAccelerationStructureBuildRangeInfoKHR* const*) {
	Work();
}

void Install() {
	auto& d                              = VULKAN_HPP_DEFAULT_DISPATCHER;
	d.vkBeginCommandBuffer               = FBegin;
	d.vkEndCommandBuffer                 = FEnd;
	d.vkResetCommandBuffer               = FReset;
	d.vkCmdBeginRendering                = FBeginRendering;
	d.vkCmdEndRendering                  = FEndRendering;
	d.vkCmdPipelineBarrier               = FBarrier;
	d.vkCmdPipelineBarrier2              = FBarrier2;
	d.vkCmdDraw                          = FDraw;
	d.vkCmdDispatch                      = FDispatch;
	d.vkCmdDispatchIndirect              = FDispatchIndirect;
	d.vkCmdCopyBuffer                    = FCopyBuffer;
	d.vkCmdWriteTimestamp                = FTimestamp;
	d.vkCmdTraceRaysKHR                  = FTrace;
	d.vkCmdBuildAccelerationStructuresKHR = FBuildAs;
	// vulkanWindow.cpp
	if (BS::Enabled()) {
		G::InstallBarrierMerge();
		G::InstallBarrierSink();
	} else {
		G::InstallBarrierSink();
		G::InstallBarrierMerge();
	}
	G::SetBarrierMergeThread();
}

VkCommandBuffer Handle(int i) { return reinterpret_cast<VkCommandBuffer>(static_cast<uintptr_t>(0x1000 + 0x10 * i)); }

struct Recorder {
	VkCommandBuffer cb        = nullptr;
	bool            rendering = false;
	int             n         = 0;
	auto&           D() { return VULKAN_HPP_DEFAULT_DISPATCHER; }
	void Begin() {
		cb = Handle(n++ & 3);
		VkCommandBufferBeginInfo bi {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
		D().vkBeginCommandBuffer(cb, &bi);
	}
	void EndRendering() { // CommandScheduler::EndRendering
		if (rendering) {
			D().vkCmdEndRendering(cb);
			rendering = false;
		}
	}
	void BeginRendering() {
		static VkRenderingAttachmentInfo color {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
		VkRenderingInfo                  ri {VK_STRUCTURE_TYPE_RENDERING_INFO};
		ri.layerCount           = 1;
		ri.colorAttachmentCount = 1;
		ri.pColorAttachments    = &color;
		D().vkCmdBeginRendering(cb, &ri);
		rendering = true;
	}
	void End() {
		EndRendering();
		D().vkEndCommandBuffer(cb);
	}
	// CommandRecorder::pipelineBarrier with one memory barrier.
	void V1(VkPipelineStageFlags src, VkPipelineStageFlags dst, VkAccessFlags sa, VkAccessFlags da) {
		VkMemoryBarrier b {VK_STRUCTURE_TYPE_MEMORY_BARRIER};
		b.srcAccessMask = sa;
		b.dstAccessMask = da;
		D().vkCmdPipelineBarrier(cb, src, dst, 0, 1, &b, 0, nullptr, 0, nullptr);
	}
	void ShaderWriteHazard() {
		V1(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
		   VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);
	}
	void ShaderAccess() {
		V1(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
		   VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
	}
	static VkMemoryBarrier2 Full(bool emu) {
		VkMemoryBarrier2 b {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
		b.srcStageMask  = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		b.srcAccessMask = emu ? (VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT) : VK_ACCESS_2_MEMORY_WRITE_BIT;
		b.dstStageMask  = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		b.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
		return b;
	}
	// CommandRecorder::emuDispatchBarrier / guestPipelineBarrier2 lambdas.
	void Tagged(const VkMemoryBarrier2& b, BS::Mark mark, bool guest_flag) {
		VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
		di.memoryBarrierCount = 1;
		di.pMemoryBarriers    = &b;
		if (guest_flag) G::SetCommandGuestBarrier(true);
		BS::SetCommandFlush(mark);
		D().vkCmdPipelineBarrier2(cb, &di);
		BS::SetCommandFlush({});
		if (guest_flag) G::SetCommandGuestBarrier(false);
	}
	void Plain2(const VkMemoryBarrier2& b) { // CommandRecorder::pipelineBarrier2
		VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
		di.memoryBarrierCount = 1;
		di.pMemoryBarriers    = &b;
		D().vkCmdPipelineBarrier2(cb, &di);
	}
	void Dispatch() { // CommandRecorder::dispatch
		const BS::Mark mark = BS::TakeNextDispatch();
		BS::SetCommandDispatch(mark);
		D().vkCmdDispatch(cb, 1, 1, 1);
		BS::SetCommandDispatch({});
	}
};

std::vector<Event> RecordReal(const std::vector<Cmd>& cmds, int threads) {
	(void)threads;
	std::vector<Event> out;
	g_out = &out;
	Recorder r;
	r.Begin();
	for (int i = 0; i < static_cast<int>(cmds.size()); i++) {
		const auto& c = cmds[i];
		g_cur         = i;
		// The renderer thread of a guest command: BarrierSkip keeps one core per thread (thread_local).
		// The sim's threads share one OS thread here, so every guest thread is played on this one core:
		// stricter (one core judges against the union of all threads' work).
		switch (c.op) {
			case Op::Dispatch:
			case Op::HudlessDispatch:
			case Op::RtDispatch: {
				const bool hudless = c.op == Op::HudlessDispatch;
				const bool rt      = c.op == Op::RtDispatch;
				r.EndRendering();
				const bool emu_barriers = BS::EmuEnabled() && !hudless && !rt;
				if (c.writes) {
					if (emu_barriers) r.Tagged(Recorder::Full(true), BS::NoteEmuBarrier(), true);
					else r.ShaderWriteHazard();
				}
				if (rt) {
					r.V1(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
					     VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
					VkStridedDeviceAddressRegionKHR z {};
					VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdTraceRaysKHR(r.cb, &z, &z, &z, &z, 1, 1, 1);
					r.V1(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
					     VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
				} else {
					if (BS::Enabled() && !hudless) {
						BS::Access a;
						a.judgeable = c.judgeable;
						a.reads     = c.decl_r;
						a.writes    = c.decl_w;
						BS::SetNextDispatch(BS::JudgeDispatch(a));
					}
					r.Dispatch();
				}
				if (emu_barriers) r.Tagged(Recorder::Full(true), BS::NoteEmuBarrier(), true);
				else r.ShaderAccess();
				break;
			}
			case Op::IndirectDispatch:
				r.EndRendering();
				if (c.writes) r.ShaderWriteHazard();
				r.V1(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT,
				     VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_INDIRECT_COMMAND_READ_BIT);
				VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdDispatchIndirect(r.cb, VK_NULL_HANDLE, 0);
				r.ShaderAccess();
				break;
			case Op::Draw:
				if (!r.rendering) r.BeginRendering();
				VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdDraw(r.cb, 3, 1, 0, 0);
				break;
			case Op::Copy: {
				r.EndRendering();
				VkBufferCopy bc {0, 0, 4};
				VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdCopyBuffer(r.cb, VK_NULL_HANDLE, VK_NULL_HANDLE, 1, &bc);
				break;
			}
			case Op::AsBuild:
				r.EndRendering();
				VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdBuildAccelerationStructuresKHR(r.cb, 0, nullptr, nullptr);
				break;
			case Op::Timestamp:
				VULKAN_HPP_DEFAULT_DISPATCHER.vkCmdWriteTimestamp(r.cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_NULL_HANDLE, 0);
				break;
			case Op::GuestCsFlush: // EmitPartialFlushBarrier (CS, not precise)
				if (BS::Enabled()) {
					r.EndRendering();
					r.Tagged(Recorder::Full(false), BS::NoteFlush(), true);
				} else {
					r.EndRendering(); // EmitGlobalBarrier without the sink
					r.Plain2(Recorder::Full(false));
				}
				break;
			case Op::GuestFull: // EmitGlobalBarrier
				if (BS::Enabled()) BS::NoteFullBarrier();
				r.EndRendering();
				r.Plain2(Recorder::Full(false));
				break;
			case Op::EmuOther:
				r.EndRendering();
				r.V1(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
				     VK_ACCESS_SHADER_READ_BIT);
				break;
			case Op::Native: // FidelityFX / NGX: announced, then recorded through their own pointers
				r.EndRendering();
				G::NoteUnhookedCommands(vk::CommandBuffer(r.cb));
				out.push_back({false, i});
				break;
			case Op::EndCmd:
				r.End();
				r.Begin();
				break;
		}
	}
	r.End();
	g_out = nullptr;
	return out;
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t seed    = argc > 1 ? std::strtoull(argv[1], nullptr, 0) : 0x5eed2026121502ull;
	const uint64_t streams = argc > 2 ? std::strtoull(argv[2], nullptr, 0) : 1000000;
	const uint64_t frames  = argc > 3 ? std::strtoull(argv[3], nullptr, 0) : 500;
	Install();
	const char* cfg = BS::EmuEnabled() ? "KYTY_EMU_BARRIER_SKIP=1" : BS::Enabled() ? "KYTY_BARRIER_SKIP=1" : "base";
	std::mt19937_64 rng(seed);
	uint64_t        viol = 0, pairs = 0, ncmd = 0;
	for (uint64_t s = 0; s < streams; s++) {
		const int  threads = 1 + static_cast<int>(rng() % 3);
		const int  length  = 8 + static_cast<int>(rng() % 56);
		const auto space   = 16 + rng() % 48;
		const auto cmds    = RandomStream(rng, threads, length, space);
		ncmd += cmds.size();
		viol += Check(cmds, Reference(cmds), RecordReal(cmds, threads), space, pairs);
	}
	g_driver_barriers = 0;
	uint64_t fviol = 0, fpairs = 0, fdisp = 0, ref_barriers = 0;
	for (uint64_t f = 0; f < frames; f++) {
		const int  n     = 950 + static_cast<int>(rng() % 101);
		const auto cmds  = FrameStream(rng, n);
		const auto ref   = Reference(cmds);
		for (auto& e: ref) ref_barriers += e.barrier;
		for (auto& c: cmds) fdisp += c.op == Op::Dispatch;
		fviol += Check(cmds, ref, RecordReal(cmds, 2), SpaceOf(cmds), fpairs);
	}
	std::printf("[%s] seed 0x%llx: random %llu streams (%llu commands): %llu violations / %llu pairs; "
	            "frames %llu (%.0f dispatches/f): %llu violations / %llu pairs; barriers reaching the driver %.1f/f "
	            "(requested %.1f/f)\n",
	            cfg, (unsigned long long)seed, (unsigned long long)streams, (unsigned long long)ncmd,
	            (unsigned long long)viol, (unsigned long long)pairs, (unsigned long long)frames, double(fdisp) / frames,
	            (unsigned long long)fviol, (unsigned long long)fpairs, double(g_driver_barriers) / frames,
	            double(ref_barriers) / frames);
	return viol == 0 && fviol == 0 ? 0 : 2;
}
