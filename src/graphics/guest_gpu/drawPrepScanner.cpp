#include "graphics/guest_gpu/drawPrepScanner.h"

#include "common/profiler.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/command_processor/pm4Dispatch.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/pm4.h"
#include "graphics/host_gpu/renderer/dispatchRun.h"
#include "graphics/host_gpu/renderer/drawPrep.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/renderDraw.h"
#include "graphics/shader/shader.h"
#include "kernel/memory.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <vector>

namespace Libs::Graphics {

namespace {

bool IsGraphicsDraw(uint32_t opcode) {
	return DrawPrep::CountsAsDrawOrDispatch(opcode) && opcode != Pm4::IT_DISPATCH_DIRECT &&
	       opcode != Pm4::IT_DISPATCH_INDIRECT;
}

} // namespace

namespace RunPrep {

bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_RENDER_MT");
		// OFF by default again (2026-12-12): GPU hangs at load appeared once it was on by default
		// (f181f59); dd8538f (off) never hangs. KYTY_RENDER_MT=1 turns it on.
		return (value != nullptr && value[0] >= '1' && value[0] <= '9') && DrawPrep::Enabled() &&
		       DispatchRunsEnabled();
	}();
	return enabled;
}

bool Verify() {
	static const bool verify = [] {
		const char* value = std::getenv("KYTY_RENDER_MT");
		return value != nullptr && value[0] == '2';
	}();
	return verify;
}

namespace {
// Single producer (the scanner) and single consumer (whichever command-processor thread runs the
// queue; a queue changes threads only under the GPU queue lock). The producer writes slots in
// [tail, head + Size) and publishes them with tail (release); the consumer reads slots in
// [head, tail) and gives them back with head (release). No lock, no wait on either side.
constexpr uint64_t RingSize = 4096;
struct Ring {
	std::array<Info, RingSize> slots;
	alignas(64) std::atomic<uint64_t> head {0};
	alignas(64) std::atomic<uint64_t> tail {0};
};
std::array<std::unique_ptr<Ring>, DrawPrep::MaxQueues> g_rings;
std::array<std::atomic<uint64_t>, static_cast<size_t>(Counter::Count)> g_counters {};

Ring& RingOf(uint32_t queue) {
	// Created before the scanner thread starts (DrawPrepScanner constructor): never raced.
	return *g_rings[queue % DrawPrep::MaxQueues];
}
} // namespace

const Info* Find(const DrawPrep::Key& key) {
	auto&    ring = RingOf(key.queue);
	uint64_t head = ring.head.load(std::memory_order_relaxed);
	const uint64_t tail = ring.tail.load(std::memory_order_acquire);
	const Info* found = nullptr;
	while (head < tail) {
		const auto& slot = ring.slots[head % RingSize];
		if (slot.key == key) {
			found = &slot; // kept: a packet suspended and run again asks again
			break;
		}
		if (!slot.key.Before(key)) {
			break; // the scanner prepared a later packet only (this one was skipped)
		}
		head++;
	}
	ring.head.store(head, std::memory_order_release);
	return found;
}

void Add(Counter counter) {
	g_counters[static_cast<size_t>(counter)].fetch_add(1, std::memory_order_relaxed);
}

namespace {
std::atomic<uint64_t> g_reg_runs {0};
std::atomic<uint64_t> g_reg_packets {0};
} // namespace

void AddRegisterRun(uint32_t packets) {
	if (packets == 0) return;
	g_reg_runs.fetch_add(1, std::memory_order_relaxed);
	g_reg_packets.fetch_add(packets, std::memory_order_relaxed);
}

void LogIfDue() {
	static auto last = std::chrono::steady_clock::now();
	const auto  now  = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(5)) return;
	const double s = std::chrono::duration<double>(now - last).count();
	last           = now;
	uint64_t v[static_cast<size_t>(Counter::Count)];
	for (size_t i = 0; i < std::size(v); i++) v[i] = g_counters[i].exchange(0);
	const uint64_t reg_runs = g_reg_runs.exchange(0), reg_packets = g_reg_packets.exchange(0);
	std::fprintf(stderr,
	             "[render-mt] fase2 registros seguidos sin el bucle por paquete: %.0f paquetes/s en "
	             "%.0f tandas/s\n",
	             reg_packets / s, reg_runs / s);
	std::fprintf(stderr,
	             "[render-mt] fase1 escaneo de tandas en el hilo previo: usados %.0f/s, en el render "
	             "%.0f/s (%.1f %%), listas usadas %.0f/s, listas en el render %.0f/s, anillo lleno "
	             "%.0f/s, DIFERENCIAS %llu%s\n",
	             v[0] / s, v[1] / s, v[0] + v[1] ? 100.0 * v[0] / (v[0] + v[1]) : 0.0, v[2] / s,
	             v[3] / s, v[4] / s, static_cast<unsigned long long>(v[5]),
	             Verify() ? " (verificando: se usa el escaneo del render)" : "");
}

} // namespace RunPrep

DrawPrepScanner::DrawPrepScanner(RenderContext& renderer): m_renderer(renderer) {
	for (auto& ring: RunPrep::g_rings) {
		if (ring == nullptr) ring = std::make_unique<RunPrep::Ring>();
	}
	m_thread = std::thread([this] { Run(); });
}


void DrawPrepScanner::PrepareRun(uint64_t seq, uint32_t ordinal, const uint32_t* packet,
                                 uint32_t length, const uint32_t* end, uint32_t opcode,
                                 const uint32_t*& expected_next) {
	const bool start = expected_next != packet;
	const auto* next = NextRunDispatch(packet + length, end, nullptr);
	expected_next    = next;
	const DrawPrep::Key key {.queue = m_queue, .seq = seq, .ordinal = ordinal, .packet = packet};
	if (!DrawPrep::GpuProgress(m_queue).Before(key)) {
		return; // the GPU thread is there already
	}
	auto&          ring = RunPrep::RingOf(m_queue);
	const uint64_t tail = ring.tail.load(std::memory_order_relaxed);
	if (tail - ring.head.load(std::memory_order_acquire) >= RunPrep::RingSize) {
		RunPrep::Add(RunPrep::Counter::Full); // never wait: the GPU thread scans this one
		return;
	}
	auto& info        = ring.slots[tail % RunPrep::RingSize];
	info.key          = key;
	info.end          = end;
	info.next         = next;
	info.has_upcoming = false;
	info.upcoming.clear();
	const uint32_t mode = opcode != Pm4::IT_DISPATCH_INDIRECT ? 0u
	                      : packet[0] == 0xc0021600u          ? packet[3]
	                                                          : packet[2];
	// KYTY_RUNPREP_LISTS (default 1): also a list for a run's first indirect dispatch when the run
	// started with another dispatch (direct, or indirect without thread counts): before, the GPU
	// thread scanned those itself ("listas en el render", ~78000/s in Wolverine). Same scan from
	// the same packet, so the same list (KYTY_RENDER_MT=2 checks it).
	static const bool more_lists = [] {
		const char* value = std::getenv("KYTY_RUNPREP_LISTS");
		return value == nullptr || value[0] != '0';
	}();
	// KYTY_RUNPREP_ALL_LISTS (default 1; =0 as before): a list also for indirect dispatches an
	// earlier list of the run covered. The GPU thread rescans them whenever its run.converted lacks
	// them (a run restarted after KYTY_SRT_DEFER clears it, a conversion that stops at an args
	// buffer it cannot obtain): those were the remaining "listas en el render" (~26000/s, 9108ae0).
	// Same ScanRunUpcoming walk from the same packet, so the same list (KYTY_RENDER_MT=2 checks).
	static const bool all_lists = [] {
		const char* value = std::getenv("KYTY_RUNPREP_ALL_LISTS");
		return value != nullptr && value[0] == '1'; // OFF by default: with it on, two GPU hangs (BVH chain) at load, 991cb7f; off, none (2026-12-12)
	}();
	if (start) m_list_cover.clear();
	// Runs longer than 256 dispatches keep the old cover (the ring's lists stay small: each slot keeps
	// its vector's capacity, 4096 slots).
	const bool covered = !start && (!all_lists || m_list_cover.size() >= 256) &&
	                     std::binary_search(m_list_cover.begin(), m_list_cover.end(), packet);
	if ((start || (more_lists && !covered)) && opcode == Pm4::IT_DISPATCH_INDIRECT &&
	    (mode & Pm4::COMPUTE_DISPATCH_INITIATOR_USE_THREAD_DIMENSIONS) != 0) {
		// As ScanRunUpcoming (graphicsRun.cpp), with the args of the short form left as an offset
		// (the GPU thread adds its args base) and the args checks left to the GPU thread.
		info.has_upcoming = true;
		std::array<uint32_t, 3> local {0, 0, 0};
		for (const uint32_t* p = packet; p != nullptr && info.upcoming.size() < 4096;) {
			const uint32_t header = p[0] & ~1u;
			if (((header >> 8u) & 0xffu) == Pm4::IT_DISPATCH_INDIRECT) {
				RunPrep::Upcoming e {.packet = p, .local = local};
				uint32_t          m = 0;
				if (header == 0xc0021600u) {
					e.args = p[1] | (static_cast<uint64_t>(p[2]) << 32u);
					m      = p[3];
				} else if (header == 0xc0011600u) {
					e.args          = p[1];
					e.base_relative = true;
					m               = p[2];
				} else {
					break;
				}
				if ((m & Pm4::COMPUTE_DISPATCH_INITIATOR_USE_THREAD_DIMENSIONS) != 0) {
					info.upcoming.push_back(e);
				}
			}
			p = NextRunDispatch(p + KYTY_PM4_LEN(header), end, &local);
		}
		if (info.upcoming.size() >= 4096) {
			info.has_upcoming = false; // longer than the GPU thread's cap may need: scan there
		}
		m_list_cover.clear();
		if (info.upcoming.size() > 1) { // the GPU thread converts only lists of 2 or more
			for (size_t i = 0; i < info.upcoming.size() && i < 1024; i++) {
				m_list_cover.push_back(info.upcoming[i].packet); // ascending: stream order
			}
		}
	}
	ring.tail.store(tail + 1, std::memory_order_release);
}

DrawPrepScanner::QueueState& DrawPrepScanner::State(uint32_t queue) {
	auto& state = m_queues[queue % m_queues.size()];
	if (state == nullptr) {
		state            = std::make_unique<QueueState>();
		state->cp        = std::make_unique<CommandProcessor>(m_renderer, queue == 0 ? 0 : 0x1f + static_cast<int>(queue));
		state->saved_ctx = std::make_unique<HW::Context>();
		// As GuestGpu: the graphics processor starts reset, a compute one as constructed.
		if (queue == 0) {
			state->cp->Reset();
		}
	}
	return *state;
}

DrawPrepScanner::~DrawPrepScanner() {
	{
		std::lock_guard lock(m_mutex);
		m_stop = true;
	}
	m_work.notify_one();
	if (m_thread.joinable()) {
		m_thread.join();
	}
}

void DrawPrepScanner::EnqueueSubmission(uint32_t queue, uint64_t seq,
                                        std::span<const uint32_t> commands) {
	{
		std::lock_guard lock(m_mutex);
		m_items.push_back({queue, seq, commands});
	}
	m_work.notify_one();
}

void DrawPrepScanner::EnqueueReset(uint32_t queue) {
	{
		std::lock_guard lock(m_mutex);
		m_items.push_back({queue, 0, {}});
	}
	m_work.notify_one();
}

void DrawPrepScanner::Run() {
	KYTY_PROFILER_THREAD("Thread_DrawPrep");
	// The clean-backing reads (TryReadGpuCleanBacking) answer "maybe GPU-written" on any other
	// thread; a read delegate checks the buffer cache's GPU-dirty ranges under their shared lock,
	// which the GPU thread holds exclusively whenever it changes them.
	LibKernel::Memory::SetGpuReadDelegate(true);
	for (;;) {
		Item item;
		{
			std::unique_lock lock(m_mutex);
			m_work.wait(lock, [this] { return m_stop || !m_items.empty(); });
			if (m_stop) {
				return;
			}
			item = m_items.front();
			m_items.pop_front();
		}
		m_queue = item.queue;
		m_state = &State(item.queue);
		if (item.seq == 0) {
			// The GPU thread resets its command processor at a suspend point.
			m_state->cp->Reset();
			m_state->pushed  = false;
			m_state->tainted = false;
		} else {
			Scan(item);
		}
		DrawPrep::LogCountersIfDue();
	}
}

// As CommandProcessor::ApplyContextStateOperation, without its exits: a sequence the scanner
// cannot follow only makes its register copy unreliable.
void DrawPrepScanner::ApplyContextState(uint32_t operation) {
	auto&      ctx        = m_state->cp->GetCtx();
	const bool was_tainted = m_state->tainted;
	struct Count {
		const bool& was;
		const bool& now;
		~Count() {
			if (!was && now) {
				DrawPrep::Add(DrawPrep::Counter::TaintContext);
			}
		}
	} count {was_tainted, m_state->tainted};
	switch (static_cast<ContextStateOperation>(operation)) {
		case ContextStateOperation::Clear: ctx.Reset(); break;
		case ContextStateOperation::Push:
			m_state->tainted |= m_state->pushed;
			*m_state->saved_ctx = ctx;
			m_state->pushed     = true;
			break;
		case ContextStateOperation::Pop:
			m_state->tainted |= !m_state->pushed;
			ctx      = *m_state->saved_ctx;
			m_state->pushed = false;
			break;
		case ContextStateOperation::PushClear:
			m_state->tainted |= m_state->pushed;
			*m_state->saved_ctx = ctx;
			m_state->pushed     = true;
			ctx.Reset();
			break;
		default: m_state->tainted = true; break;
	}
}

// SET_*_REG_INDIRECT: the register pairs are read with the clean backing read (no fault, no wait)
// and handed to the command processor's own handler from a local copy. False when the pairs
// cannot be read that way (the GPU wrote them): the register copy is then unreliable.
bool DrawPrepScanner::ApplyRegisterIndirect(uint32_t header, const uint32_t* body) {
	if (KYTY_PM4_LEN(header) != 5u) {
		return false;
	}
	const uint64_t address =
	    (static_cast<uint64_t>(body[0]) & 0xfffffffcu) | (static_cast<uint64_t>(body[1]) << 32u);
	const uint32_t count = body[3] & 0x3fffu;
	if (count == 0) {
		return true;
	}
	if (address == 0) {
		return false;
	}
	thread_local std::vector<uint32_t> pairs;
	pairs.resize(static_cast<size_t>(count) * 2u);
	if (!LibKernel::Memory::TryReadGpuCleanBacking(address, pairs.data(),
	                                               pairs.size() * sizeof(uint32_t))) {
		return false;
	}
	const auto                    local = reinterpret_cast<uint64_t>(pairs.data());
	const std::array<uint32_t, 4> copy {static_cast<uint32_t>(local), static_cast<uint32_t>(local >> 32u),
	                                    body[2], body[3]};
	const auto opcode = (header >> 8u) & 0xffu;
	g_cp_lenient        = true;
	g_cp_lenient_failed = false;
	(void)g_cp_op_func[opcode](*m_state->cp, header, copy.data(), 5u, 5u);
	g_cp_lenient = false;
	return !g_cp_lenient_failed;
}

void DrawPrepScanner::ScanDraw(uint64_t seq, uint32_t ordinal, const uint32_t* packet) {
	if (m_state->tainted) {
		DrawPrep::Add(DrawPrep::Counter::Tainted);
		return;
	}
	const DrawPrep::Key key {.queue = m_queue, .seq = seq, .ordinal = ordinal, .packet = packet};
	if (!DrawPrep::GpuProgress(m_queue).Before(key)) {
		DrawPrep::Add(DrawPrep::Counter::SkipBehind);
		return;
	}
	const auto& ctx  = m_state->cp->GetCtx();
	const auto& sh   = m_state->cp->GetShCtx();
	const auto& ucfg = m_state->cp->GetUcfg();
	if (!DrawPrepHasVertexShader(sh)) {
		DrawPrep::Add(DrawPrep::Counter::SkipUnsupported);
		return;
	}
	std::array<Prospero::ColorComponentMapping, 8> mapping {};
	const bool ps_active = DrawPrepPixelState(ctx, sh, mapping);
	DrawPrep::PacketResult result;
	DrawPrep::Recycle(result);
	result.key = key;
	if (m_renderer.GetPipelineCache().DrawPrepGraphics(sh.GetVs(), sh.GetPs(),
	                                                   ctx.GetShaderRegisters(), ctx, ucfg, mapping,
	                                                   ps_active, result)) {
		DrawPrep::Publish(std::move(result));
	}
}

// A dispatch: the compute inputs RenderExecutor::DispatchDirect / DispatchIndirect build.
void DrawPrepScanner::ScanDispatch(uint64_t seq, uint32_t ordinal, const uint32_t* packet,
                                   uint32_t opcode) {
	if (m_state->tainted) {
		DrawPrep::Add(DrawPrep::Counter::Tainted);
		return;
	}
	const DrawPrep::Key key {.queue = m_queue, .seq = seq, .ordinal = ordinal, .packet = packet};
	if (!DrawPrep::GpuProgress(m_queue).Before(key)) {
		DrawPrep::Add(DrawPrep::Counter::SkipBehind);
		return;
	}
	// As CommandProcessor::DispatchDirect / DispatchIndirect: the dispatch initiator selects the
	// wave size, which is part of the program key (without it, wave32 dispatches found no entry).
	{
		uint32_t mode = 0;
		if (opcode == Pm4::IT_DISPATCH_DIRECT) {
			mode = KYTY_PM4_LEN(packet[0]) == 5u ? packet[4] : 0u;
		} else {
			mode = packet[0] == 0xc0021600u ? packet[3] : packet[2];
		}
		m_state->cp->GetShCtx().SetCsWaveSize(Pm4::ComputeWaveSize(mode));
	}
	const auto& cs = m_state->cp->GetShCtx().GetCs();
	if (cs.cs_regs.data_addr == 0 || PipelineCache::IsSkipListed(cs.cs_regs.data_addr)) {
		DrawPrep::Add(DrawPrep::Counter::SkipUnsupported);
		return;
	}
	ShaderComputeInputInfo input_info {};
	if (opcode == Pm4::IT_DISPATCH_DIRECT) {
		if (KYTY_PM4_LEN(packet[0]) != 5u) {
			DrawPrep::Add(DrawPrep::Counter::SkipUnsupported);
			return;
		}
		const uint32_t groups[3] = {packet[1], packet[2], packet[3]};
		const uint32_t mode      = packet[4];
		if (groups[0] == 0 || groups[1] == 0 || groups[2] == 0) {
			DrawPrep::Add(DrawPrep::Counter::SkipUnsupported);
			return;
		}
		const bool use_thread_dimensions =
		    (mode & Pm4::COMPUTE_DISPATCH_INITIATOR_USE_THREAD_DIMENSIONS) != 0;
		input_info.dispatch_thread_dimensions = use_thread_dimensions;
		const uint32_t group_sizes[3] = {cs.cs_regs.num_thread_x, cs.cs_regs.num_thread_y,
		                                 cs.cs_regs.num_thread_z};
		for (uint32_t axis = 0; axis < 3u; ++axis) {
			input_info.workgroup_counts[axis] = groups[axis];
			if (use_thread_dimensions) {
				const auto size = std::max(group_sizes[axis], 1u);
				input_info.workgroup_counts[axis] = groups[axis] / size + (groups[axis] % size != 0u);
			}
		}
	} else {
		const uint32_t mode = packet[0] == 0xc0021600u ? packet[3] : packet[2];
		const bool     use_thread_dimensions =
		    (mode & Pm4::COMPUTE_DISPATCH_INITIATOR_USE_THREAD_DIMENSIONS) != 0;
		input_info.dispatch_thread_dimensions   = use_thread_dimensions;
		input_info.dispatch_dimensions_indirect = use_thread_dimensions;
	}
	DrawPrep::PacketResult result;
	DrawPrep::Recycle(result);
	result.key = key;
	if (m_renderer.GetPipelineCache().DrawPrepCompute(cs, m_state->cp->GetCtx().GetShaderRegisters(),
	                                                  input_info, result, m_queue)) {
		DrawPrep::Publish(std::move(result));
	}
}

// The packet walk of CommandProcessor::ProcessPm4, for registers only: register writes go to the
// scanner's command processor, draws are prepared, everything else is stepped over.
void DrawPrepScanner::Scan(const Item& item) {
	struct Cursor {
		std::span<const uint32_t> commands;
		uint32_t                  offset = 0;
	};
	std::vector<Cursor> stack {{item.commands}};
	uint32_t            ordinal = 0;
	const uint32_t*     run_expected_next = nullptr; // KYTY_RENDER_MT, as g_run_expected_next
	while (!stack.empty()) {
		auto& cursor = stack.back();
		if (cursor.offset >= cursor.commands.size()) {
			stack.pop_back();
			continue;
		}
		const auto* const packet    = cursor.commands.data() + cursor.offset;
		const auto        total     = static_cast<uint32_t>(cursor.commands.size());
		const auto        remaining = total - cursor.offset;
		const auto        header    = packet[0];
		if (header == 0x80000000u) {
			cursor.offset++;
			continue;
		}
		if (remaining < 2) {
			return;
		}
		if ((header >> 30u) == 0u) {
			const auto length = ((header >> 16u) & 0x3fffu) + 2u;
			if (length > remaining) {
				return;
			}
			cursor.offset += length;
			continue;
		}
		const auto opcode = (header >> 8u) & 0xffu;
		const auto length = KYTY_PM4_LEN(header);
		if (length > remaining) {
			return;
		}
		if (DrawPrep::CountsAsDrawOrDispatch(opcode)) {
			const auto this_ordinal = ordinal++;
			DrawPrep::Add(DrawPrep::Counter::Scanned);
			if (IsGraphicsDraw(opcode)) {
				ScanDraw(item.seq, this_ordinal, packet);
			} else {
				if (RunPrep::Enabled()) {
					PrepareRun(item.seq, this_ordinal, packet, length,
					           cursor.commands.data() + cursor.commands.size(), opcode,
					           run_expected_next);
				}
				ScanDispatch(item.seq, this_ordinal, packet, opcode);
			}
			cursor.offset += length;
			continue;
		}
		const auto command = header & ~1u;
		switch (opcode) {
			case Pm4::IT_SET_CONTEXT_REG:
			case Pm4::IT_SET_SH_REG:
			case Pm4::IT_SET_UCONFIG_REG:
			case Pm4::IT_SET_UCONFIG_REG_INDEX: {
				const auto consumed = g_cp_op_func[opcode](*m_state->cp, command, packet + 1, remaining, total) + 1u;
				cursor.offset += consumed;
				continue;
			}
			case Pm4::IT_SET_CONTEXT_REG_INDIRECT:
			case Pm4::IT_SET_SH_REG_INDIRECT:
			case Pm4::IT_SET_UCONFIG_REG_INDIRECT:
				if (!ApplyRegisterIndirect(command, packet + 1)) {
					m_state->tainted = true;
					DrawPrep::Add(DrawPrep::Counter::TaintIndirect);
				}
				break;
			case Pm4::IT_CLEAR_STATE: m_state->cp->GetCtx().Reset(); break;
			case Pm4::IT_INDIRECT_BUFFER: {
				if (length != 4u) {
					// A conditional branch on guest memory: the scanner cannot follow it.
					return;
				}
				const auto* sub = reinterpret_cast<const uint32_t*>(
				    packet[1] | (static_cast<uint64_t>(packet[2]) << 32u));
				const uint32_t control = packet[3];
				const uint32_t count   = control & 0xfffffu;
				cursor.offset += length;
				if (count != 0 && sub != nullptr) {
					if ((control & (1u << 20u)) != 0) {
						cursor = {std::span(sub, count)};
					} else {
						stack.push_back({std::span(sub, count)});
					}
				}
				continue;
			}
			case Pm4::IT_NOP: {
				const auto r = KYTY_PM4_R(header);
				if (r == Pm4::R_ZERO) {
					if ((packet[1] & 0xffff0000u) == 0x68750000u) {
						const auto id = packet[1] & 0xfffu;
						if (id == 0x4u || id == 0xdu) {
							(void)g_cp_op_func[Pm4::IT_NOP](*m_state->cp, command, packet + 1, remaining,
							                                total);
						}
					}
				} else if (r == Pm4::R_CONTEXT_STATE) {
					ApplyContextState(packet[1]);
				} else if (r == Pm4::R_DISPATCH_RESET) {
					m_state->cp->Reset();
					m_state->pushed = false;
				}
				break;
			}
			default: break;
		}
		cursor.offset += length;
	}
}

} // namespace Libs::Graphics
