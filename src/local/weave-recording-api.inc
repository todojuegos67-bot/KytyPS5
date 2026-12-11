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
void ReplayApartExecute(std::span<const Segment> segments, const vk::detail::DispatchLoaderDynamic& dispatch) {
    const auto& part = *static_cast<const ApartExecute*>(segments[0].data);
    InvalidateRawState(); // (what the command buffer holds after it is undefined)
    part.buffer->Execute(part.target, part.tick, dispatch.vkCmdExecuteCommands);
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
            if (producer) producer->Flush();
        } else {
            LocalVulkanRecording::ReplayInline(ReplayApartExecute, {&segment, 1});
        }
        return true;
    }
    const ApartPart part {buffer.get(), target, begin, end, last};
    const Segment segment {&part, sizeof(part)};
    if (LocalVulkanRecording::EnqueuePacket(ReplayApartPart, {&segment, 1}, buffer)) {
        // (Published now: a part is hundreds of calls in one entry, which would otherwise wait for 127 more.)
        if (producer) producer->Flush();
    } else {
        LocalVulkanRecording::ReplayInline(ReplayApartPart, {&segment, 1});
    }
    return true;
}
uint64_t ApartCalls() { return t_apart ? t_apart->Calls() : 0; }
