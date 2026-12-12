#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_DRAWPREPSCANNER_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_DRAWPREPSCANNER_H_

#include <array>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <span>
#include <thread>
#include <vector>

#include "graphics/host_gpu/renderer/drawPrep.h"

namespace Libs::Graphics {

class RenderContext;
class CommandProcessor;

namespace HW {
class Context;
} // namespace HW

// The draw-prep scanner (host_gpu/renderer/drawPrep.h; KYTY_DRAW_PREP=0 turns it off): reads each graphics
// submission when it is queued, ahead of the GPU thread, follows its register writes on a command
// processor of its own (which never executes anything), and prepares the descriptor walks of its
// draws for the GPU thread to take.

// KYTY_RENDER_MT (fase 1, apagado por defecto): the draw-prep scanner also pre-decodes the
// dispatch-run structure of each command stream (what CommandProcessor's PrepareDispatchRun scans
// on the GPU thread: the next dispatch of the run and the run's indirect dispatches). It depends
// only on the command words, which the game may not change between submit and execution, so the
// GPU thread takes it without any validation. One single-producer/single-consumer ring per queue,
// lock-free; a result that is missing, late or for another buffer only means the GPU thread scans
// as before. KYTY_RENDER_MT=2: every result taken is compared with the scan ([render-mt] lines).
namespace RunPrep {
[[nodiscard]] bool Enabled();
[[nodiscard]] bool Verify();
struct Upcoming {
	const uint32_t*         packet        = nullptr;
	uint64_t                args          = 0; // absolute, or an offset from the args base
	bool                    base_relative = false;
	std::array<uint32_t, 3> local {};
};
struct Info {
	DrawPrep::Key         key;
	const uint32_t*       end  = nullptr; // the end of the command buffer the packet is in
	const uint32_t*       next = nullptr; // NextRunDispatch of the packet
	bool                  has_upcoming = false;
	std::vector<Upcoming> upcoming;
};
// GPU thread: the pre-decoded info of `key` (its queue's ring), or null. Valid until the next
// call on the same queue.
[[nodiscard]] const Info* Find(const DrawPrep::Key& key);
enum class Counter : uint32_t { Hit, Miss, UpcomingHit, UpcomingMiss, Full, Mismatch, Count };
void Add(Counter counter);
// Fase 2: a run of `packets` direct register writes the GPU thread ran without its loop work.
void AddRegisterRun(uint32_t packets);
void LogIfDue();
} // namespace RunPrep

// graphicsRun.cpp: the next dispatch of a dispatch run (KYTY_DISPATCH_RUNS), or null.
const uint32_t* NextRunDispatch(const uint32_t* p, const uint32_t* end,
                                std::array<uint32_t, 3>* local, uint32_t* stop = nullptr,
                                const uint32_t** stop_at = nullptr);

class DrawPrepScanner final {
public:
	explicit DrawPrepScanner(RenderContext& renderer);
	~DrawPrepScanner();
	DrawPrepScanner(const DrawPrepScanner&)            = delete;
	DrawPrepScanner& operator=(const DrawPrepScanner&) = delete;

	// Under the GPU queue lock, in queue order: a submission's command stream (graphics queue 0,
	// compute queues 1..), and the register reset the GPU thread does at a suspend point.
	void EnqueueSubmission(uint32_t queue, uint64_t seq, std::span<const uint32_t> commands);
	void EnqueueReset(uint32_t queue);

private:
	struct Item {
		uint32_t                  queue = 0;
		uint64_t                  seq   = 0; // 0: a register reset
		std::span<const uint32_t> commands;
	};
	// The register copy of one GPU queue (each queue has its own command processor).
	struct QueueState {
		std::unique_ptr<CommandProcessor> cp;
		std::unique_ptr<HW::Context>      saved_ctx; // the context-state push
		bool                              tainted = false;
		bool                              pushed  = false;
	};
	// KYTY_RUNPREP_LISTS (default 1): packets the last pre-built list of this queue's run covers
	// (the ones the GPU thread converts at that list's first dispatch, at most its 1024 cap).
	std::vector<const uint32_t*> m_list_cover;
	QueueState& State(uint32_t queue);

	void Run();
	void Scan(const Item& item);
	void ScanDraw(uint64_t seq, uint32_t ordinal, const uint32_t* packet);
	void ScanDispatch(uint64_t seq, uint32_t ordinal, const uint32_t* packet, uint32_t opcode);
	// KYTY_RENDER_MT: the dispatch-run pre-decode of one dispatch packet.
	void PrepareRun(uint64_t seq, uint32_t ordinal, const uint32_t* packet, uint32_t length,
	                const uint32_t* end, uint32_t opcode, const uint32_t*& expected_next);
	bool ApplyRegisterIndirect(uint32_t header, const uint32_t* body);
	void ApplyContextState(uint32_t operation);

	RenderContext&                         m_renderer;
	std::array<std::unique_ptr<QueueState>, 64> m_queues;
	QueueState*                            m_state = nullptr; // of the item being scanned
	uint32_t                               m_queue = 0;

	std::mutex              m_mutex;
	std::condition_variable m_work;
	std::deque<Item>        m_items;
	bool                    m_stop = false;
	std::thread             m_thread;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_DRAWPREPSCANNER_H_
