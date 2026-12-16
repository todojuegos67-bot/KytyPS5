#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace vk::detail { class DispatchLoaderDynamic; }
struct VkCommandBuffer_T;

// Vulkan command recording on a worker thread (KYTY_VULKAN_RECORDING). The
// renderer remains the sole resource/cache owner; a producer scope transfers
// only fully copied Vulkan call arguments.
namespace LocalVulkanRecording {
void Install();
// The Vulkan entry points without recording: for a queue the recording worker does not own.
const vk::detail::DispatchLoaderDynamic& DirectDispatch();
// Replaces the vkCmdBindPipeline every bind ends in (recorded, packet or direct: the device-loss breadcrumbs of
// device-fault.h) and returns the one replaced. After Install, before any command is recorded.
void* ReplaceBindPipeline(void* entry);
// Complete this producer's CPU recording before handing its Vulkan objects to
// another thread. A receiver's drain cannot flush the sender's thread-local queue.
// This does not wait for GPU execution.
void Drain();
struct Segment {
    const void* data = nullptr;
    size_t size = 0;
};
using ReplayPacket = void (*)(std::span<const Segment>, const vk::detail::DispatchLoaderDynamic&);
// Draws and descriptor encoding are recorded as whole packets.
bool PacketsEnabled();
// Segments are copied transactionally. An optional immutable owner is retained
// until replay finishes; callers never lend stack or mutable-cache pointers.
bool EnqueuePacket(ReplayPacket replay, std::span<const Segment> segments,
                   std::shared_ptr<const void> owner = {});
// Preserve order when a packet cannot fit. Does not retain any argument.
void ReplayInline(ReplayPacket replay, std::span<const Segment> segments);
// (tej-repro, KYTY_TEJ=3 paso A) A packet replay that records only through the dispatcher it is given (draws,
// descriptors): it may be captured and replayed in shadow (needs_owner: its segments point into the owner, captured
// only with it). The discard dispatcher: every vkCmd* only hashes into
// TejRepro::t_acc (never the driver). TejReplay replays a capture (tej-repro.h format) into cb with dispatcher d;
// false = malformed or not replayable.
void TejAllow(ReplayPacket replay, bool needs_owner = false);
const vk::detail::DispatchLoaderDynamic& TejStubDispatch();
bool TejReplay(const uint64_t* words, size_t count, VkCommandBuffer_T* cb, const vk::detail::DispatchLoaderDynamic& d);
// (tej-cose, KYTY_TEJ=4 paso B) The same capture recorded for real into the render thread's command buffer `cb`: calls
// through the recording dispatcher (VULKAN_HPP_DEFAULT_DISPATCHER, in order with the render's own), packets enqueued as
// packets with `owner` kept until they replay (ReplayInline if the queue refuses). The capture must have been checked
// first by TejReplay with TejStubDispatch (same parser): false here = an entry it could not record (some may have been).
bool TejReplayReal(const uint64_t* words, size_t count, VkCommandBuffer_T* cb, std::shared_ptr<const void> owner);
// A packet's replay that records commands the recording does not see (a library's own: DLSS through Streamline)
// ends the reuse of bound pipelines and dynamic state the draws' replays keep, as a direct call does.
void InvalidateReplayState();
// Command-buffer begin/end and queue submission, queued in order with the recorded
// commands instead of draining the recording queue first (KYTY_DEFERRED_SUBMIT).
// A submit packet is published at once: other threads may wait on its tick.
bool DeferredSubmitEnabled();
bool EnqueueDeferred(ReplayPacket replay, std::span<const Segment> segments, bool publish);
// (envio-junto, local/envio-junto.h) The recording worker may hold submissions of `submit` (its replay) and hand them
// together: `other` hands them before any other deferred packet, `last` before the worker marks its last published chunk
// done (so a Drain always finds them handed). Set from the submit replay on the worker; idempotent.
void SetHeldHooks(ReplayPacket submit, void (*other)(), void (*last)());
// On a recording worker (replaying a stream), and whether a later chunk than the one replayed is already published.
bool OnRecordingWorker();
bool MorePublished();
// Deferred queue submissions: counted when queued and when the worker has handed them to
// the driver. WaitDeferredSubmits blocks until every submission queued so far reached the
// driver (not the GPU). A present must not depend on a signal still in the worker's queue:
// the Windows driver then blocks inside vkQueuePresentKHR, holding the queue lock the
// worker needs for that very submission.
void NoteDeferredSubmitQueued();
void NoteDeferredSubmitDone();
// (grabador-lento) A deferred submit's phases on the worker, in us: waiting for Kyty.Upload, vkEndCommandBuffer, the
// graphics queue lock, vkQueueSubmit (read by the worker's slow-command line).
void NoteSubmitPhases(uint64_t upload_us, uint64_t end_us, uint64_t lock_us, uint64_t submit_us);
void WaitDeferredSubmits();
// Deferred submissions queued and handed to the driver so far (diagnostics).
uint64_t DeferredSubmitsQueued();
uint64_t DeferredSubmitsDone();
uint64_t StateEpoch();
// Commands the calling thread recorded that do GPU work or synchronize (draws, dispatches,
// copies, clears, rendering scopes, barriers): unchanged between two barriers = no work in between.
uint64_t WorkCalls();
// Work calls and packets (draws, descriptors) the calling thread recorded: unchanged = nothing recorded.
uint64_t RecordedWork();
// Commands that change memory or images (draws, dispatches, copies, clears) and packets the calling thread
// recorded: unchanged = nothing but barriers and rendering scopes recorded.
uint64_t RecordedWrites();
// (par1, KYTY_PAR_QUEUES=1) The calling thread's own stream (a ProducerScope's; null: none), and another thread
// records into it from now on (null: stops). The two threads must never record at the same time (the queue lock).
void* CurrentProducer();
void  AdoptProducer(void* stream);
class ProducerScope {
public:
    ProducerScope();
    ~ProducerScope();
    ProducerScope(const ProducerScope&) = delete;
    ProducerScope& operator=(const ProducerScope&) = delete;
};
// --- Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2) ---
// A weave worker's calls recorded apart (weave.h). The worker has no producer: between BeginApart and EndApart every
// call it records goes, numbered, into a buffer of its own, from a pool of this file's chunks, and none reaches the
// driver. It records through ApartMarker() as its command buffer (the address of an object of this file's: no driver
// handle equals it); a direct call on the marker fails the buffer. The GPU thread, a producer, splices parts of the
// buffer into its own stream, in order: SpliceApartPart enqueues calls [begin, end) as one packet, published at once,
// whose replay on the recording worker writes `target` over each call's marker and executes it, carrying on from where
// the last part of the same buffer stopped; the calls before `begin` no part took are destroyed unexecuted, and with
// `last` the calls after `end` too. A buffer no part takes destroys its calls unexecuted. Nothing here changes how any
// other call is recorded or replayed.
class Apart;
VkCommandBuffer_T* ApartMarker();
void BeginApart();
// The open buffer closed and handed over: with `keep`, once every call's first captured word is proven the marker;
// null when not kept or not so proven (the buffer destroyed).
std::shared_ptr<Apart> EndApart(bool keep);
// GPU thread: false, nothing enqueued, for a range the buffer doesn't hold or one before the last part's end.
bool SpliceApartPart(const std::shared_ptr<Apart>& buffer, VkCommandBuffer_T* target, uint64_t begin, uint64_t end,
                     bool last, uint64_t secondary_tick = 0);
// KYTY_WEAVE_SECONDARIES (live weave_secondaries, 0 by default; the device's VK_KHR_maintenance7 only where the
// weave will run and the variable, set or not, reads 1). SecondaryPasses: the device has it (SetSecondaryDevice, at its
// creation), the weave is active (SetSecondaryWeave: Weave's Start and Resume, Pause and Shut) and the switch is 1: the
// GPU thread's passes begin with both contents flags, and a worker records each whole strand in one pass as a secondary.
void SetSecondaryDevice(bool enabled);
void SetSecondaryWeave(bool active);
[[nodiscard]] bool SecondaryPasses() noexcept;
// A strand's calls [0, end) run into `secondary` (begun by the buffer's worker after EndApart, before the buffer is
// handed on, and ended by it) and kept with the buffer: SpliceApartPart with a tick executes it in place of the part's
// replay when the part is [0, end) and last; otherwise it goes back unexecuted when the buffer is released. `back`
// returns it to its pool with the tick of the command buffer it was executed into (0: not executed).
using SecondaryBack = void (*)(void* pool, VkCommandBuffer_T* secondary, uint64_t tick);
bool RecordApartSecondary(Apart& buffer, VkCommandBuffer_T* secondary, uint64_t end);
void KeepApartSecondary(Apart& buffer, VkCommandBuffer_T* secondary, uint64_t end, SecondaryBack back, void* pool);
// The calls the calling thread recorded into its open buffer so far (a made draw's calls are [before, after)).
uint64_t ApartCalls();
}
