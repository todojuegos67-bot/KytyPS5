// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Copyright de sus autores; se distribuye bajo GPL-2 (ver LICENSE).
// The apart recording's public API (vulkan-recording.h), included into vulkan-recording.cpp after its anonymous
// namespace closes, so that these are the header's LocalVulkanRecording:: functions.
VkCommandBuffer_T* ApartMarker() { return Marker(); }
void BeginApart() {
    // (A buffer still open is destroyed, its calls unexecuted: the thread starts over.)
    if (t_apart == nullptr) g_apart_threads.fetch_add(1, std::memory_order_relaxed);
    t_apart = nullptr;
    t_apart_owner.buffer = std::make_shared<Apart>();
    t_apart = t_apart_owner.buffer.get();
}
std::shared_ptr<Apart> EndApart(bool keep) {
    if (t_apart == nullptr) return nullptr;
    t_apart = nullptr;
    auto buffer = std::move(t_apart_owner.buffer);
    g_apart_threads.fetch_sub(1, std::memory_order_relaxed);
    if (!keep || !buffer->Proven()) return nullptr; // (destroyed here: nothing of it executed)
    return buffer;
}
namespace {
// KYTY_WEAVE_SECONDARIES: the device's maintenance7 (set at its creation), the weave active (SetSecondaryWeave), and the
// live switch (made at the first ask).
bool              g_secondary_device = false;
std::atomic<bool> g_secondary_weave {false};
// SpliceApartPart's other packet: a whole strand executed from its worker's secondary.
struct ApartExecute {
    Apart* buffer = nullptr;
    VkCommandBuffer target = VK_NULL_HANDLE;
    uint64_t tick = 0;
};
// After an executed secondary, every dynamic state the draws set (viewport and scissor with count, the blend constants,
// depth test, write and compare, depth bias enable and bias, the stencil masks and reference) recorded twice, with two
// different values. Vulkan leaves a command buffer's state undefined after vkCmdExecuteCommands, and the GPU thread's next
// draw records all of it again; but a driver that skips a set equal to the value it last recorded in this command buffer,
// not counting the secondary's, keeps the secondary's value. AMD's Windows driver (26.10.44) dropped the next draw's
// vkCmdSetDepthBiasEnable(VK_FALSE) after a shadow pass's secondary, which drew it with the shadow's bias: a floor in the
// Nexus dark in about one frame in five (S333). With two different values recorded the driver holds what the GPU holds,
// so the next draw's own sets go through. Live weave_secondaries_resync (1; 0: none).
void ResyncAfterSecondary(VkCommandBuffer command, const vk::detail::DispatchLoaderDynamic& d) {
    for (uint32_t k = 1; k <= 2; ++k) {
        const auto       f = static_cast<float>(k);
        const VkViewport viewport {0.0f, 0.0f, f, f, 0.0f, 1.0f};
        const VkRect2D   scissor {{0, 0}, {k, k}};
        const float      blend[4] {0.25f * f, 0.25f * f, 0.25f * f, 0.25f * f};
        d.vkCmdSetViewportWithCount(command, 1, &viewport);
        d.vkCmdSetScissorWithCount(command, 1, &scissor);
        d.vkCmdSetBlendConstants(command, blend);
        d.vkCmdSetDepthTestEnable(command, k == 1 ? VK_TRUE : VK_FALSE);
        d.vkCmdSetDepthWriteEnable(command, k == 1 ? VK_TRUE : VK_FALSE);
        d.vkCmdSetDepthCompareOp(command, k == 1 ? VK_COMPARE_OP_NEVER : VK_COMPARE_OP_ALWAYS);
        d.vkCmdSetDepthBiasEnable(command, k == 1 ? VK_TRUE : VK_FALSE);
        d.vkCmdSetDepthBias(command, f, 0.0f, f);
        d.vkCmdSetStencilCompareMask(command, VK_STENCIL_FACE_FRONT_AND_BACK, 0x11u * k);
        d.vkCmdSetStencilWriteMask(command, VK_STENCIL_FACE_FRONT_AND_BACK, 0x11u * k);
        d.vkCmdSetStencilReference(command, VK_STENCIL_FACE_FRONT_AND_BACK, 0x11u * k);
    }
}
void ReplayApartExecute(std::span<const Segment> segments, const vk::detail::DispatchLoaderDynamic& dispatch) {
    const auto& part = *static_cast<const ApartExecute*>(segments[0].data);
    InvalidateRawState(); // (what the command buffer holds after it is undefined)
    part.buffer->Execute(part.target, part.tick, dispatch.vkCmdExecuteCommands);
    static std::atomic<int64_t>& resync = LiveSwitch::Find("weave_secondaries_resync", 1);
    if (resync.load(std::memory_order_relaxed) != 0) ResyncAfterSecondary(part.target, dispatch);
}
} // namespace
// (Made with its value while the weave runs at the device's creation, before the start gates: LiveSwitch::FollowWeave
// then sets it 0 for a run without the weave, as the base's other switches.)
std::atomic<int64_t>& SecondarySwitch() {
    static std::atomic<int64_t>& live = LiveSwitch::Find("weave_secondaries", LiveSwitch::BaseValueOf("weave_secondaries"));
    return live;
}
void SetSecondaryDevice(bool enabled) {
    g_secondary_device = enabled;
    (void)SecondarySwitch();
}
void SetSecondaryWeave(bool active) { g_secondary_weave.store(active, std::memory_order_relaxed); }
bool SecondaryPasses() noexcept {
    return g_secondary_device && g_secondary_weave.load(std::memory_order_relaxed) &&
           SecondarySwitch().load(std::memory_order_relaxed) == 1;
}
bool RecordApartSecondary(Apart& buffer, VkCommandBuffer_T* secondary, uint64_t end) {
    return buffer.Record(secondary, end);
}
void KeepApartSecondary(Apart& buffer, VkCommandBuffer_T* secondary, uint64_t end, SecondaryBack back, void* pool) {
    buffer.KeepSecondary(secondary, end, back, pool);
}
bool SpliceApartPart(const std::shared_ptr<Apart>& buffer, VkCommandBuffer_T* target, uint64_t begin, uint64_t end,
                     bool last, uint64_t secondary_tick) {
    if (!buffer || target == VK_NULL_HANDLE || !buffer->Take(begin, end, last)) return false;
    // (Another thread recorded them: to this thread's stream they are writing work recorded now, which its barrier
    // dedupe must see.)
    g_writing_calls += end - begin;
    // (KYTY_WEAVE_SECONDARIES: the whole strand, recorded by its worker as a secondary, executed in place of the replay.)
    if (secondary_tick != 0 && begin == 0 && last && buffer->HasSecondary(end)) {
        const ApartExecute part {buffer.get(), target, secondary_tick};
        const Segment segment {&part, sizeof(part)};
        LiveCounters::Add(LiveCounters::WeaveSecondaries);
        if (LocalVulkanRecording::EnqueuePacket(ReplayApartExecute, {&segment, 1}, buffer)) {
            if (auto* producer = Producer()) producer->Flush();
        } else {
            LocalVulkanRecording::ReplayInline(ReplayApartExecute, {&segment, 1});
        }
        return true;
    }
    const ApartPart part {buffer.get(), target, begin, end, last};
    const Segment segment {&part, sizeof(part)};
    if (LocalVulkanRecording::EnqueuePacket(ReplayApartPart, {&segment, 1}, buffer)) {
        // (Published now: a part is hundreds of calls in one entry, which would otherwise wait for 127 more.)
        if (auto* producer = Producer()) producer->Flush();
    } else {
        LocalVulkanRecording::ReplayInline(ReplayApartPart, {&segment, 1});
    }
    return true;
}
uint64_t ApartCalls() { return t_apart ? t_apart->Calls() : 0; }
