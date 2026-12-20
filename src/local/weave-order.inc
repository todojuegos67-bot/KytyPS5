// The weave on the GPU thread: CommandProcessor members at queue 0's top-level draw packets (weave.h). Included by
// graphicsRun.cpp under KYTY_LOCAL_VULKAN_RECORDING, after weave-reader.inc and before ProcessPm4.
//
// ProcessPm4's loop calls WeaveAt at each such packet while the weave runs on queue 0's processor
// (ProcessPm4Loop<true>, before the loop's own Scout::NoteDraw). With no parcel open, it passes the parcels it is past,
// posts its registers for the reader when the reader asked, and finds the parcel that starts at this packet. It opens a
// parcel whose worker is done (or, by its pace, done within Weave::WaitBudgetUs) when the parcel's start registers are
// its own and the executor's tests pass (RenderExecutor::WeaveOpen). Inside the open parcel each draw packet is the
// executor's turn (WeaveTurnAt): a part of a worker's strand spliced there, whose packets the GPU thread then skips,
// applying the register log's last write of each block (WeaveSkip); or the GPU thread's own draw, made today's way by
// the loop. The parcel closes at the first draw packet outside it, or when a handler's draw in it changed the
// registers.

namespace {

// The GPU thread's side of the order: the first published parcel it has not passed; after it sent the reader out of
// step, the reader's generation then, at or below which every parcel is passed unused; whether a parcel is open, and
// the open parcel (its serial, submission, buffer and packets); the packet a spliced part's draws are passed one by one
// up to (the register log off); a handler's draw in it that may have changed the registers, one being made (watched:
// WeaveYieldBegin), and the registers before that draw; a queue-0 DISPATCH_DIRECT's place and the write clock before
// it, the records' cursor, and the matched copies' write-clock windows an open passes over (the linear-copy records);
// the weave started, or stood down at its start; the submission queue 0's processor is in (the scout's numbering,
// WeaveSubmission), and that processor while the weave runs on it (null: none; ProcessPm4 tests it, one load). All of
// it the GPU thread's: there is one weave, on queue 0's one processor.
struct WeaveOrder {
	uint64_t                                   cursor = 0, distrust = 0, sequence = 0;
	bool                                       distrusting = false, open = false;
	uint64_t                                   open_serial = 0, open_sequence = 0;
	const uint32_t*                            open_base  = nullptr;
	const uint32_t*                            open_first = nullptr;
	const uint32_t*                            open_end   = nullptr;
	const uint32_t*                            skip_until = nullptr;
	bool                                       changed = false, yield = false;
	Weave::Registers                           before;
	const uint32_t*                            copy_base  = nullptr;
	uint32_t                                   copy_at    = 0;
	uint64_t                                   copy_clock = 0, copies_cursor = 0;
	std::vector<std::pair<uint64_t, uint64_t>> copies_passed;
	bool                                       started = false, failed = false;
	const CommandProcessor*                    turns = nullptr;
};
WeaveOrder g_weave_order;

// KYTY_WEAVE_DRAW_INDIRECT (live weave_draw_indirect; 1 with the weave): 1, in the weave's loop the GPU thread offers a
// DRAW_INDIRECT the normal path would draw from GPU-written arguments (TryGpuIndirectDraw's route) to the table path,
// which draws it by vkCmdDrawIndirect of its one 16-byte record (WeaveIndirectDraw, TableDraw); 2, the same with the
// record's buffer and offset checked against a fresh lookup at every such draw (a difference counted, that draw the
// normal way). The packet stays an ender for the reader: workers never make it.
static std::atomic<int64_t>& WeaveDrawIndirectSwitch() {
	static auto& value = LiveSwitch::FindBase("weave_draw_indirect");
	return value;
}

[[nodiscard]] int64_t WeaveNowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
	    .count();
}

// KYTY_WEAVE_INFORME, lo que cuenta el hilo de GPU (solo el lo escribe y lo lee): las llamadas de draw que hizo el
// mismo fuera de una parcela abierta (ninguna empezaba alli, o la rechazo), los draws empalmados (los de los workers,
// como los cuenta TableDraws), y el tiempo dentro de WeaveAt medido en 1 de cada 8 llamadas (TSC; x8 al informar).
struct WeaveGpuCensus {
	uint64_t calls = 0, outside = 0, spliced_draws = 0, sampled_ticks = 0, sampled_calls = 0;
	// (Parcelas que paso sin llegar a su primer draw: ya iba por detras de ellas, o eran de un lector sin confianza.)
	uint64_t passed_behind = 0, passed_distrusted = 0;
	// (El coste de decidir cada parcela que encuentra, abierta o rechazada: TSC desde que la encuentra hasta su primer
	// draw, sin la espera al worker.)
	uint64_t open_ticks = 0, opens = 0;
};
WeaveGpuCensus g_weave_gpu_census;

// El tiempo de una llamada de WeaveAt, en 1 de cada 8 con el informe encendido (dos lecturas del TSC).
class WeaveCensusTimer {
public:
	WeaveCensusTimer() noexcept {
		if (Weave::CensusOn() && (++g_weave_gpu_census.calls & 7u) == 0) m_from = __rdtsc();
	}
	~WeaveCensusTimer() {
		if (m_from == 0) return;
		g_weave_gpu_census.sampled_ticks += __rdtsc() - m_from;
		++g_weave_gpu_census.sampled_calls;
	}
	WeaveCensusTimer(const WeaveCensusTimer&)            = delete;
	WeaveCensusTimer& operator=(const WeaveCensusTimer&) = delete;

private:
	uint64_t m_from = 0;
};

// KYTY_WEAVE_INFORME: una parcela rechazada por tarde: sin worker aun (Cut) o con el a medias (Taken), y entonces lo que
// le faltaba por su ritmo (el de WeaveWait).
void WeaveCensusLate(const Weave::Parcel& parcel, uint32_t state) {
	auto& c = Weave::g_census;
	if (state != Weave::Parcel::Taken) {
		c.late_cut.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	c.late_taken.fetch_add(1, std::memory_order_relaxed);
	const auto words   = std::max<uint64_t>(static_cast<uint64_t>(parcel.end - parcel.first), 1u);
	const auto done    = std::min(parcel.progress.load(std::memory_order_relaxed), words);
	const auto elapsed = std::max<int64_t>(WeaveNowNs() - parcel.taken_ns.load(std::memory_order_relaxed), 0);
	const double left_us =
	    done == 0 ? 1e9 : static_cast<double>(elapsed) * static_cast<double>(words - done) / static_cast<double>(done) / 1e3;
	c.late_left[left_us < 50.0 ? 0 : left_us < 200.0 ? 1 : 2].fetch_add(1, std::memory_order_relaxed);
}

// The reader's registers no longer trusted (a parcel's start registers not the GPU thread's, or a handler's draw in an
// open parcel changed them): the parcels it cut before its next sync, from the same registers, are passed unused, and
// it goes out of step.
void WeaveOutOfStep() {
	auto& order       = g_weave_order;
	order.distrust    = g_weave->generation.load(std::memory_order_acquire);
	order.distrusting = true;
	g_weave->force_out.fetch_add(1, std::memory_order_release);
	Weave::WakeReader();
}

// A parcel a worker is still on (Taken): waited for only when its pace so far (the time since it took the parcel over
// the dwords it has reached) says it is done within Weave::WaitBudgetUs, and at most that long. Its state then.
[[nodiscard]] uint32_t WeaveWait(const Weave::Parcel& parcel) {
	// (KYTY_WEAVE_WAIT: up to min(its cap, 0.3 us a draw of the parcel), never under WaitBudgetUs; the GPU thread's own
	// make of it costs ~0.58 us a draw (logs of 17/12, 12 threads: 0.577 us a draw without the weave). 0: WaitBudgetUs.)
	const uint32_t cap_us    = Weave::WaitMaxUs();
	const int64_t  budget_ns = cap_us == 0 ? int64_t {Weave::WaitBudgetUs} * 1000
	                                       : std::max<int64_t>(int64_t {Weave::WaitBudgetUs} * 1000,
	                                                           std::min<int64_t>(int64_t {cap_us} * 1000,
	                                                                             int64_t {parcel.draws} * 300));
	const auto     now       = WeaveNowNs();
	const auto        words     = std::max<uint64_t>(static_cast<uint64_t>(parcel.end - parcel.first), 1u);
	const auto        done      = std::min(parcel.progress.load(std::memory_order_relaxed), words);
	const auto        elapsed   = std::max<int64_t>(now - parcel.taken_ns.load(std::memory_order_relaxed), 0);
	if (done == 0 || static_cast<double>(elapsed) * static_cast<double>(words - done) / static_cast<double>(done) >
	                     static_cast<double>(budget_ns))
		return Weave::Parcel::Taken;
	uint32_t state = Weave::Parcel::Taken;
	for (const auto deadline = now + budget_ns;
	     (state = parcel.state.load(std::memory_order_acquire)) == Weave::Parcel::Taken && WeaveNowNs() < deadline;)
		_mm_pause();
	// (KYTY_WEAVE_INFORME: lo que giro aqui, y si la espera acabo con la parcela hecha.)
	if (Weave::CensusOn()) {
		Weave::g_census.open_wait_ns.fetch_add(static_cast<uint64_t>(std::max<int64_t>(WeaveNowNs() - now, 0)),
		                                       std::memory_order_relaxed);
		(state == Weave::Parcel::Done ? Weave::g_census.wait_won : Weave::g_census.wait_lost)
		    .fetch_add(1, std::memory_order_relaxed);
	}
	return state;
}

} // namespace

// The weave's register image of this processor, taken, applied and compared whole (the HW structs' defaulted
// operator==, never a byte compare: their padding is not theirs). Left out, as no packet of a parcel writes them: the
// CE/DE counters and the constant RAM (the constant engine's packets and a submission's slices), the flip and the
// submit id (set per submission), the synthetic occlusion counter (EVENT_WRITE's), the draw-run skip (the GPU thread's
// skip clears it).
void CommandProcessor::WeaveSnapshot(Weave::Registers& out) const {
	out.ctx            = m_ctx;
	out.saved_ctx      = m_saved_ctx;
	out.pushed         = m_context_state_pushed;
	out.ucfg           = m_ucfg;
	out.sh             = m_sh_ctx;
	out.marker         = m_user_data_marker;
	out.index_type     = m_index_type_and_size;
	out.index_size     = m_index_buffer_size;
	out.index_base     = m_index_base_addr;
	out.draw_args      = m_draw_indirect_args_base_addr;
	out.dispatch_args  = m_dispatch_indirect_args_base_addr;
	out.num_instances  = m_num_instances;
	out.predicate_skip = m_predicate_skip;
}

void CommandProcessor::WeaveRestore(const Weave::Registers& in) {
	m_ctx                              = in.ctx;
	m_saved_ctx                        = in.saved_ctx;
	m_context_state_pushed             = in.pushed;
	m_ucfg                             = in.ucfg;
	m_sh_ctx                           = in.sh;
	m_user_data_marker                 = in.marker;
	m_index_type_and_size              = in.index_type;
	m_index_buffer_size                = in.index_size;
	m_index_base_addr                  = in.index_base;
	m_draw_indirect_args_base_addr     = in.draw_args;
	m_dispatch_indirect_args_base_addr = in.dispatch_args;
	m_num_instances                    = in.num_instances;
	m_predicate_skip                   = in.predicate_skip;
}

// WeaveSame's compare of a large part: == answered by its bytes first, by its members only where the bytes differ (a
// member, a padding byte, +0 against -0). Equal bytes are equal members in HW::UserConfig and HW::Shader: every member
// there, through its nested structs, is an integer, a bool, an enum or an array of them, and every operator== in
// hardwareContext.h is defaulted. In HW::Context too, but for its floats, where a NaN is unequal to itself: a context of
// equal bytes is equal when none of them is a NaN (WeaveNoNan, which a float member added to the context joins).
template <typename Part>
[[nodiscard]] static bool WeaveSamePart(const Part& a, const Part& b) {
	return std::memcmp(&a, &b, sizeof(Part)) == 0 || a == b;
}

// None of the context's 145 floats is a NaN: the line width, the depth clear value and bounds, the blend colour, the
// polygon offset, the guard bands and the 16 viewports' scales, offsets and depth ranges.
[[nodiscard]] static bool WeaveNoNan(const HW::Context& ctx) {
	uint32_t nan = 0; // (a NaN's bits, the sign left out, are above infinity's)
	const auto note = [&nan](float value) {
		nan |= static_cast<uint32_t>((std::bit_cast<uint32_t>(value) & 0x7fffffffu) > 0x7f800000u);
	};
	note(ctx.GetLineWidth());
	note(ctx.GetDepthClearValue());
	note(ctx.GetDepthBoundsMin());
	note(ctx.GetDepthBoundsMax());
	const auto& blend = ctx.GetBlendColor();
	for (const float value: {blend.red, blend.green, blend.blue, blend.alpha}) note(value);
	const auto& poly = ctx.GetPolyOffset();
	for (const float value: {poly.clamp, poly.front_scale, poly.front_offset, poly.back_scale, poly.back_offset}) note(value);
	const auto& screen = ctx.GetScreenViewport();
	for (const float value: {screen.guard_band_horz_clip, screen.guard_band_vert_clip, screen.guard_band_horz_discard,
	                         screen.guard_band_vert_discard})
		note(value);
	for (const auto& v: screen.viewports)
		for (const float value: {v.zmin, v.zmax, v.xscale, v.xoffset, v.yscale, v.yoffset, v.zscale, v.zoffset}) note(value);
	return nan == 0;
}

[[nodiscard]] static bool WeaveSameContext(const HW::Context& a, const HW::Context& b) {
	return std::memcmp(&a, &b, sizeof(HW::Context)) == 0 ? WeaveNoNan(a) : a == b;
}

bool CommandProcessor::WeaveSame(const Weave::Registers& in) const {
	return m_index_type_and_size == in.index_type && m_index_buffer_size == in.index_size &&
	       m_index_base_addr == in.index_base && m_draw_indirect_args_base_addr == in.draw_args &&
	       m_dispatch_indirect_args_base_addr == in.dispatch_args && m_num_instances == in.num_instances &&
	       m_user_data_marker == in.marker && m_predicate_skip == in.predicate_skip &&
	       m_context_state_pushed == in.pushed && WeaveSamePart(m_sh_ctx, in.sh) && WeaveSamePart(m_ucfg, in.ucfg) &&
	       WeaveSameContext(m_ctx, in.ctx) && WeaveSameContext(m_saved_ctx, in.saved_ctx);
}

// The log's blocks [begin, end) written into a register image's parts, but a block written again before `end`
// (block_next). True: the scalars' block was among them (in `scalars`).
static bool WeaveLogPut(const Weave::RegisterLog& log, uint32_t begin, uint32_t end, HW::Context& ctx,
                        HW::UserConfig& ucfg, HW::Shader& sh, WeaveScalars& scalars) {
	constexpr uint32_t block = Weave::LogBlockBytes;
	// (A block into one object of the image, `size` bytes: what of it lies inside the object.)
	const auto put = [&](void* live, uint32_t offset, uint32_t size, const uint8_t* bytes) {
		std::memcpy(static_cast<uint8_t*>(live) + offset, bytes, std::min(block, size - offset));
	};
	bool scalars_set = false;
	for (auto k = begin; k < end; ++k) {
		if (log.block_next[k] < end) continue;
		const uint32_t at    = log.block_ids[k] * block;
		const auto*    bytes = log.block_bytes.data() + size_t {k} * block;
		if (at < WeaveLogUcfg) {
			put(&ctx, at, sizeof(ctx), bytes);
		} else if (at < WeaveLogSh) {
			put(&ucfg, at - WeaveLogUcfg, sizeof(ucfg), bytes);
		} else if (at < WeaveLogScalars) {
			put(&sh, at - WeaveLogSh, sizeof(sh), bytes);
		} else {
			std::memcpy(&scalars, bytes, sizeof(scalars));
			scalars_set = true;
		}
	}
	return scalars_set;
}

// The narrow walk test, which the executor's turn asks before it splices a strand that follows a hole, or a part of one
// reached past its first draw (RenderExecutor::WeaveTurnAt): the GPU thread's registers now against the worker's
// before made draw `index`, whole. A block a draw reads but no packet of the part writes may differ too, so the test is
// not the blocks the log writes. At the strand's first draw (`index` == `first`) the worker's are the strand's start
// image; past it, that image with the register log's blocks of the strand's draws up to `index`, which hold the
// registers at each one's end (its own draw packets set only the start-instance SGPR, which a draw packet sets anew:
// it is taken as the GPU thread's). With no log, a late part is not spliced.
bool CommandProcessor::WeaveSameOf(const void* processor, const Weave::Registers& start, const Weave::RegisterLog& log,
                                   uint32_t first, uint32_t index) {
	const auto& cp = *static_cast<const CommandProcessor*>(processor);
	if (index == first) return cp.WeaveSame(start);
	if (!log.on || index < first || index >= log.draws.size()) return false;
	thread_local Weave::Registers worker;
	worker = start;
	WeaveScalars scalars {.marker        = static_cast<uint32_t>(worker.marker),
	                      .index_type    = worker.index_type,
	                      .index_size    = worker.index_size,
	                      .num_instances = worker.num_instances,
	                      .index_base    = worker.index_base,
	                      .draw_args     = worker.draw_args,
	                      .dispatch_args = worker.dispatch_args};
	if (WeaveLogPut(log, first == 0 ? 0u : log.draws[first - 1].blocks_end, log.draws[index].blocks_end, worker.ctx,
	                worker.ucfg, worker.sh, scalars)) {
		worker.marker        = static_cast<HW::UserSgprType>(scalars.marker);
		worker.index_type    = scalars.index_type;
		worker.index_size    = scalars.index_size;
		worker.num_instances = scalars.num_instances;
		worker.index_base    = scalars.index_base;
		worker.draw_args     = scalars.draw_args;
		worker.dispatch_args = scalars.dispatch_args;
	}
	worker.sh.SetStartInstanceUserSgpr(cp.m_sh_ctx.GetVs().start_instance_user_sgpr);
	return cp.WeaveSame(worker);
}

namespace {

// The linear-copy records WeaveCopiesStart made, freed (weave-copies.inc).
void WeaveCopiesForget();

} // namespace

// A live switch's start line (WeaveStart), as the register log's: its value, and whether it is the default (its
// variable unset and no live `set` to another value before the start).
static void WeaveSwitchLine(const char* variable, const char* name, const char* what) {
	const char*   env = std::getenv(variable);
	const int64_t now = LiveSwitch::FindBase(name).load(std::memory_order_relaxed);
	std::printf("Weave: %s=%lld%s; %s\n", variable, static_cast<long long>(now),
	            (env == nullptr || *env == '\0') && now == LiveSwitch::BaseDefault(name) ? " (the default)" : "", what);
	std::fflush(stdout);
}

// The GPU thread, at queue 0's first top-level draw packet woven: the reader's and the workers' processors, the
// executor's state for them, the linear-copy records, and the threads. Once; false: the weave stood down (each reason
// says so in one line, Weave::Start), and the run goes on in mode 0 as if it had never been asked (`undo`).
bool CommandProcessor::WeaveStart() {
	auto& order = g_weave_order;
	if (order.started || order.failed) return order.started;
	order.failed        = true; // (until it has started: never tried again)
	const auto workers  = Weave::Workers();
	auto&      executor = m_renderer.GetRenderExecutor();
	// A start that failed frees what was made for it. No weave thread runs (none started, or Weave::Start joined them)
	// and no parcel was opened, so it goes in the reverse order: the linear-copy records, the reader's and the
	// workers' processors, the executor's views and rings (Weave::Start's runtime stays, as it was made to). Then the
	// switch is 0 and the GPU thread's core is given back if only the weave kept it (Weave::StartFailed).
	const auto undo = [&executor] {
		WeaveCopiesForget();
		delete std::exchange(g_weave, nullptr);
		executor.WeaveForget();
		Weave::StartFailed();
	};
	CheckBuffer();
	if (workers == 0 || !executor.WeaveStart(workers, this, &CommandProcessor::WeaveSameOf)) {
		undo(); // (stood down: Enabled() false from here on)
		return false;
	}
	auto* weave     = new WeaveCp;
	weave->executor = &executor;
	weave->reader   = std::make_unique<CommandProcessor>(m_renderer, m_interrupt_event_id);
	for (uint32_t i = 0; i < workers && i < Weave::MaxWorkers; ++i)
		weave->workers[i] = std::make_unique<CommandProcessor>(m_renderer, m_interrupt_event_id);
	weave->gpu_sequence.store(g_weave_order.sequence, std::memory_order_relaxed);
	g_weave = weave;
	WeaveCopiesStart(); // (before the reader and the workers start)
	if (!Weave::Start({.read    = &CommandProcessor::WeaveRead,
	                   .make    = &CommandProcessor::WeaveMake,
	                   .release = &CommandProcessor::WeaveRelease})) {
		undo();
		return false;
	}
	order.started = true;
	order.failed  = false;
#if !defined(_WIN32)
	WeaveReadsLine();
#endif
	WeaveLogBlocksLine();
	WeaveTurnNotesLine(RenderExecutor::WeaveTurnNotes());
	WeavePageChainsLine(RenderExecutor::WeavePageChains());
	std::printf("Weave: KYTY_WEAVE_TOUCH_ONCE=%lld; =1 marks each buffer of a parcel used once\n",
	            static_cast<long long>(LiveSwitch::FindBase("weave_touch_once").load(std::memory_order_relaxed)));
	std::printf("Weave: KYTY_WEAVE_REGION_EPOCHS=%lld; =1 reads each tracker region's CPU epoch once a strand test\n",
	            static_cast<long long>(LiveSwitch::FindBase("weave_region_epochs").load(std::memory_order_relaxed)));
	WeaveSwitchLine("KYTY_WEAVE_TURN_CUTS", "weave_turn_cuts",
	                "bits: 1 slabs reclaimed less often, 2 a worker's list of CPU-index draws, 4 firsts marked, "
	                "8 a part's counts tallied");
	WeaveSwitchLine("KYTY_WEAVE_TURN_LISTS", "weave_turn_lists",
	                "=2 a marked part's layouts walk the worker's events (with KYTY_WEAVE_TURN_CUTS bit 4), =4 the events "
	                "compared with the marks and today's loop run");
	WeaveSwitchLine("KYTY_WEAVE_CONTRACT", "weave_contract",
	                "=1 a strand's layouts placed at the turn only where its draws bring a new image range (no target or "
	                "transit needs), =2 those marks verified against today's placements, =3 the verify with planted moves");
	WeaveSwitchLine("KYTY_WEAVE_DRAW_INDIRECT", "weave_draw_indirect",
	                "=1 the GPU thread's DRAW_INDIRECT of GPU-written arguments a table draw, =2 its record's buffer "
	                "checked");
	WeaveSwitchLine("KYTY_WEAVE_LEAN_MAKE", "weave_lean_make",
	                "=bits a worker's make leaner: 1 the parcel end's lists deduplicated by hash before the sort, 4 "
	                "the draw-state key from the observer's changes, 8 with 4 both keys compared");
	return true;
}

uint32_t CommandProcessor::WeaveIndirectDraw(std::span<const uint32_t> packet) {
	using Prospero::PrimitiveType;
	// What CpOpDrawIndirect and DrawIndirect take as a draw of vertices (0xc0032400, draw initiator 2, an argument
	// base), of a type drawn as it is, a triangle list or strip.
	const auto primitive = m_ucfg.GetPrimType();
	if (packet.size() < 5 || packet[0] != 0xc0032400u || (packet[4] & ~0x20u) != 2u ||
	    m_draw_indirect_args_base_addr == 0 || FrameCapture::Active() || XprCapture::Enabled() ||
	    (primitive != PrimitiveType::kTriList && primitive != PrimitiveType::kTriStrip))
		return 0;
	// The normal path's route (TryGpuIndirectDraw, a count of 1): a mapped record the GPU wrote, none of it an image's,
	// is drawn from GPU arguments; any other is read on the CPU, which sets the instance count: its handler's.
	const uint64_t args      = m_draw_indirect_args_base_addr + packet[1];
	constexpr auto bytes     = uint64_t {sizeof(DrawIndirectArgs)};
	auto&          resources = GetGpuResources();
	if ((args & 3u) != 0 || !resources.IsMapped(args, bytes) || !resources.GetBufferCache().HasGpuDirtyBytes(args, bytes) ||
	    resources.GetTextureCache().IsRegionGpuModified(args, bytes))
		return LiveCounters::Add(LiveCounters::WeaveIndirectCpu), 0u;
	CheckBuffer();
	// KYTY_RENDER_ASPECT: the HUD as DrawIndexAuto places this draw (a vertex count of 1, as TryGpuIndirectDraw gives
	// it); a draw over several of its areas goes the normal way.
	HudAnchor::NoteMenuDraw(m_sh_ctx.GetVs(), m_sh_ctx.GetPs());
	const auto hud = HudAnchor::Split(HudAnchor::Classify(m_ctx, m_sh_ctx.GetVs(), m_ucfg.GetIndexOffset(), 1, primitive));
	if (hud.Several()) return LiveCounters::Add(LiveCounters::WeaveIndirectRefused), 0u;
	std::optional<HudAnchor::Scope>        anchor;
	std::optional<HudAnchor::StretchScope> widen;
	std::optional<HudAnchor::ScaleScope>   scaled;
	if (hud.Single()) {
		anchor.emplace(m_ctx, m_sh_ctx.GetPs(), static_cast<uint32_t>(std::countr_zero(hud.areas)), false);
	} else if (hud.marker) {
		anchor.emplace(m_ctx, m_sh_ctx.GetPs(), HudAnchor::MarkerArea, false);
	} else {
		HudAnchor::RestoreMask(m_sh_ctx.GetPs());
		if (HudAnchor::Stretched(m_ctx)) widen.emplace(m_ctx, m_sh_ctx.GetPs());
		else if (HudAnchor::Scaled(m_ctx, m_sh_ctx.GetVs(), m_sh_ctx.GetPs())) scaled.emplace(m_ctx, m_sh_ctx.GetPs());
	}
	RenderExecutor::NativeXprDirectDraw draw;
	draw.index_count    = 1;
	draw.instance_count = 1;
	draw.indexed        = false;
	draw.gpu_args       = args;
	if (!m_renderer.GetRenderExecutor().NativeXprTry(CurrentBuffer(), false, {}, 0, 0, vk::IndexType::eUint16, &draw))
		return LiveCounters::Add(LiveCounters::WeaveIndirectRefused), 0u;
	LiveCounters::Add(LiveCounters::WeaveIndirectTables);
	return 5;
}

namespace {

// KYTY_WEAVE_INFORME: el nombre corto de un paquete que corta parcelas (o su opcode).
[[nodiscard]] std::string WeaveCauseName(uint32_t cause) {
	switch (cause) {
		case Weave::CloseFull: return "llena";
		case Weave::CloseEnd: return "fin-envio";
		case Pm4::IT_NOP: return "NOP";
		case Pm4::IT_DISPATCH_DIRECT: return "DISPATCH_DIRECT";
		case Pm4::IT_DISPATCH_INDIRECT: return "DISPATCH_INDIRECT";
		case Pm4::IT_DRAW_INDIRECT: return "DRAW_INDIRECT";
		case Pm4::IT_DRAW_INDEX_AUTO: return "DRAW_INDEX_AUTO";
		case Pm4::IT_WRITE_DATA: return "WRITE_DATA";
		case Pm4::IT_WAIT_REG_MEM: return "WAIT_REG_MEM";
		case Pm4::IT_INDIRECT_BUFFER: return "INDIRECT_BUFFER";
		case Pm4::IT_COPY_DATA: return "COPY_DATA";
		case Pm4::IT_PFP_SYNC_ME: return "PFP_SYNC_ME";
		case Pm4::IT_EVENT_WRITE: return "EVENT_WRITE";
		case Pm4::IT_EVENT_WRITE_EOP: return "EVENT_WRITE_EOP";
		case Pm4::IT_EVENT_WRITE_EOS: return "EVENT_WRITE_EOS";
		case Pm4::IT_RELEASE_MEM: return "RELEASE_MEM";
		case Pm4::IT_DMA_DATA: return "DMA_DATA";
		case Pm4::IT_ACQUIRE_MEM: return "ACQUIRE_MEM";
		case Pm4::IT_SET_PREDICATION: return "SET_PREDICATION";
		default: break;
	}
	char text[16];
	std::snprintf(text, sizeof(text), "0x%02X", cause & 0xffu);
	return text;
}

// KYTY_WEAVE_INFORME: el hilo de GPU, al empezar cada envio de la cola 0 mientras el weave corre: cada 5 s, dos lineas
// [weave] con lo contado desde la anterior (solo lee contadores; no cambia nada de lo que se hace).
void WeaveCensusReport() {
	if (!Weave::CensusOn()) return;
	using C = LiveCounters::Id;
	static constexpr std::array ids {C::TableDraws,
	                                 C::WeaveParcels,
	                                 C::WeaveParcelsOpened,
	                                 C::WeaveParcelsRefusedLate,
	                                 C::WeaveParcelsRefusedRegisters,
	                                 C::WeaveParcelsRefusedFreed,
	                                 C::WeaveParcelsRefusedMapping,
	                                 C::WeaveParcelsRefusedRing,
	                                 C::WeaveParcelsRefusedShaders,
	                                 C::WeaveParcelsRefusedImageStart,
	                                 C::WeaveParcelsRefusedBda,
	                                 C::WeaveParcelsRefusedCopies,
	                                 C::WeaveParcelsRefusedCapture,
	                                 C::WeaveStrandsSpliced,
	                                 C::WeaveStrandsCut,
	                                 C::WeaveDrawsSpliced,
	                                 C::WeaveDrawsOwn,
	                                 C::WeaveHoles,
	                                 C::WeaveHolesBuffers,
	                                 C::WeaveHolesRing,
	                                 C::WeaveSlabRefused,
	                                 C::WeaveSafepoints};
	enum : size_t {
		Draws, Parcels, Opened, Late, Registers, Freed, Mapping, Ring, Shaders, ImageStart, Bda, Copies, Capture,
		StrandsSpliced, StrandsCut, PacketsSpliced, PacketsOwn, Holes, HolesBuffers, HolesRing, SlabRefused, Safepoints
	};
	static_assert(ids.size() == Safepoints + 1);
	struct Mark {
		std::chrono::steady_clock::time_point time {};
		uint64_t                              tsc = 0, flips = 0;
		std::array<uint64_t, ids.size()>      counts {};
		WeaveGpuCensus                        gpu {};
		uint64_t open_wait_ns = 0, hold_wait_ns = 0, hold_waits = 0, worker_done = 0, worker_dropped = 0, worker_ns = 0,
		         reader_lost = 0, reader_ns = 0, adapt_cuts = 0, late_cut = 0, late_taken = 0, wait_won = 0, wait_lost = 0;
		std::array<uint64_t, 3> late_left {};
		std::array<uint64_t, Weave::CloseCauses> published {}, published_draws {}, short_parcels {}, short_draws {};
		std::array<uint64_t, std::tuple_size_v<decltype(Weave::Census::holes)>> holes {};
	};
	static Mark last;
	const auto  now = std::chrono::steady_clock::now();
	if (last.time != std::chrono::steady_clock::time_point {} && now - last.time < std::chrono::seconds(5)) return;
	auto& c = Weave::g_census;
	Mark  mark;
	mark.time  = now;
	mark.tsc   = __rdtsc();
	mark.flips = LiveControl::g_flips.load(std::memory_order_relaxed);
	for (size_t i = 0; i < ids.size(); ++i)
		mark.counts[i] = LiveCounters::Value(ids[i]);
	mark.gpu            = g_weave_gpu_census;
	mark.open_wait_ns   = c.open_wait_ns.load(std::memory_order_relaxed);
	mark.hold_wait_ns   = c.hold_wait_ns.load(std::memory_order_relaxed);
	mark.hold_waits     = c.hold_waits.load(std::memory_order_relaxed);
	mark.worker_done    = c.worker_done.load(std::memory_order_relaxed);
	mark.worker_dropped = c.worker_dropped.load(std::memory_order_relaxed);
	mark.worker_ns      = c.worker_ns.load(std::memory_order_relaxed);
	mark.reader_lost    = c.reader_lost.load(std::memory_order_relaxed);
	mark.reader_ns      = c.reader_ns.load(std::memory_order_relaxed);
	mark.adapt_cuts     = c.adapt_cuts.load(std::memory_order_relaxed);
	mark.late_cut       = c.late_cut.load(std::memory_order_relaxed);
	mark.late_taken     = c.late_taken.load(std::memory_order_relaxed);
	mark.wait_won       = c.wait_won.load(std::memory_order_relaxed);
	mark.wait_lost      = c.wait_lost.load(std::memory_order_relaxed);
	for (size_t k = 0; k < mark.late_left.size(); ++k)
		mark.late_left[k] = c.late_left[k].load(std::memory_order_relaxed);
	for (uint32_t k = 0; k < Weave::CloseCauses; ++k) {
		mark.published[k]       = c.published[k].load(std::memory_order_relaxed);
		mark.published_draws[k] = c.published_draws[k].load(std::memory_order_relaxed);
		mark.short_parcels[k]   = c.short_parcels[k].load(std::memory_order_relaxed);
		mark.short_draws[k]     = c.short_draws[k].load(std::memory_order_relaxed);
	}
	for (size_t k = 0; k < mark.holes.size(); ++k)
		mark.holes[k] = c.holes[k].load(std::memory_order_relaxed);
	const uint64_t hold_max_ns = c.hold_max_ns.exchange(0, std::memory_order_relaxed);
	if (last.time == std::chrono::steady_clock::time_point {}) {
		last = mark; // (la primera vez solo toma la marca)
		return;
	}
	const double seconds = std::chrono::duration<double>(now - last.time).count();
	const auto   d       = [&](size_t i) { return static_cast<unsigned long long>(mark.counts[i] - last.counts[i]); };
	const double frames  = static_cast<double>(std::max<uint64_t>(mark.flips - last.flips, 1));
	const auto   pct     = [](double part, double whole) { return whole > 0.0 ? 100.0 * part / whole : 0.0; };
	// (El TSC a ms con el reloj de este intervalo; el tiempo de WeaveAt se midio en 1 de cada 8 llamadas.)
	const double tsc_per_ms   = static_cast<double>(mark.tsc - last.tsc) / std::max(seconds * 1000.0, 1e-9);
	const auto   sampled      = mark.gpu.sampled_calls - last.gpu.sampled_calls;
	const auto   calls        = mark.gpu.calls - last.gpu.calls;
	const double weave_ms     = sampled == 0 || tsc_per_ms <= 0.0
	                                ? 0.0
	                                : static_cast<double>(mark.gpu.sampled_ticks - last.gpu.sampled_ticks) / tsc_per_ms *
	                                      (static_cast<double>(calls) / static_cast<double>(sampled));
	const auto   spliced      = mark.gpu.spliced_draws - last.gpu.spliced_draws;
	const auto   parcels      = d(Parcels);
	std::printf("[weave] %.1f s (%.0f fotogramas): draws de tabla %llu, empalmados de los workers %llu (%.1f %%) | "
	            "llamadas del hilo GPU: en parcelas abiertas %llu, fuera de parcela %llu; paquetes empalmados %llu | "
	            "parcelas: publicadas %llu, abiertas %llu (%.1f %%); rechazadas: tarde %llu, registros %llu, liberado %llu, "
	            "mapeo %llu, anillo %llu, shaders %llu, imagen %llu, bda %llu, copias %llu, captura %llu; pasadas sin "
	            "abrir: detras %llu, lector sin confianza %llu | strands empalmados %llu, cortados %llu; agujeros %llu "
	            "(bufer %llu, anillo %llu); losa sin sitio %llu | por fotograma: weave en el hilo GPU %.2f ms, espera "
	            "al abrir %.3f ms, safepoints %.1f (con espera %.1f, %.3f ms; la mas larga %.0f us)\n",
	            seconds, frames, d(Draws), static_cast<unsigned long long>(spliced),
	            pct(static_cast<double>(spliced), static_cast<double>(d(Draws))), d(PacketsOwn),
	            static_cast<unsigned long long>(mark.gpu.outside - last.gpu.outside), d(PacketsSpliced), parcels,
	            d(Opened), pct(static_cast<double>(d(Opened)), static_cast<double>(parcels)), d(Late), d(Registers),
	            d(Freed), d(Mapping), d(Ring), d(Shaders), d(ImageStart), d(Bda), d(Copies), d(Capture),
	            static_cast<unsigned long long>(mark.gpu.passed_behind - last.gpu.passed_behind),
	            static_cast<unsigned long long>(mark.gpu.passed_distrusted - last.gpu.passed_distrusted),
	            d(StrandsSpliced), d(StrandsCut), d(Holes), d(HolesBuffers), d(HolesRing), d(SlabRefused),
	            weave_ms / frames, static_cast<double>(mark.open_wait_ns - last.open_wait_ns) / 1e6 / frames,
	            static_cast<double>(d(Safepoints)) / frames,
	            static_cast<double>(mark.hold_waits - last.hold_waits) / frames,
	            static_cast<double>(mark.hold_wait_ns - last.hold_wait_ns) / 1e6 / frames,
	            static_cast<double>(hold_max_ns) / 1e3);
	// La segunda: el lector (que corta las parcelas) y los workers.
	uint64_t full_draws = 0, end_draws = 0, ender_draws = 0, short_draws = 0, short_parcels = 0;
	std::array<std::pair<uint64_t, uint32_t>, Weave::CloseCauses> by_cause {};
	for (uint32_t k = 0; k < Weave::CloseCauses; ++k) {
		const auto published = mark.published_draws[k] - last.published_draws[k];
		const auto shorts    = mark.short_draws[k] - last.short_draws[k];
		(k == Weave::CloseFull ? full_draws : k == Weave::CloseEnd ? end_draws : ender_draws) += published;
		short_draws += shorts;
		short_parcels += mark.short_parcels[k] - last.short_parcels[k];
		// (Ordenados por los draws que deja al hilo de GPU en parcelas cortas, y despues por las parcelas que cierra.)
		by_cause[k] = {shorts * 1000000ull + std::min<uint64_t>(mark.published[k] - last.published[k] +
		                                                            mark.short_parcels[k] - last.short_parcels[k],
		                                                        999999ull),
		               k};
	}
	std::sort(by_cause.begin(), by_cause.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
	std::string causes;
	for (size_t i = 0; i < 6 && by_cause[i].first != 0; ++i) {
		const uint32_t k = by_cause[i].second;
		char           item[96];
		std::snprintf(item, sizeof(item), "%s%s %llu/%llu/%llu", causes.empty() ? "" : ", ", WeaveCauseName(k).c_str(),
		              static_cast<unsigned long long>(mark.short_draws[k] - last.short_draws[k]),
		              static_cast<unsigned long long>(mark.short_parcels[k] - last.short_parcels[k]),
		              static_cast<unsigned long long>(mark.published[k] - last.published[k]));
		causes += item;
	}
	// (Los agujeros por motivo, los que hubo.)
	static constexpr const char* misses[] = {"paquete", "par", "shaders", "variante", "estado", "destinos",
	                                         "tablas",  "set", "bufer",   "anillo",   "memoria", "otro"};
	static_assert(std::size(misses) == std::tuple_size_v<decltype(Weave::Census::holes)>);
	std::string holes;
	for (size_t k = 0; k < mark.holes.size(); ++k)
		if (const auto n = mark.holes[k] - last.holes[k]; n != 0) {
			char item[48];
			std::snprintf(item, sizeof(item), "%s%s %llu", holes.empty() ? "" : ", ", misses[k],
			              static_cast<unsigned long long>(n));
			holes += item;
		}
	const auto   workers     = std::max<uint32_t>(Weave::Workers(), 1u);
	const double worker_ms   = static_cast<double>(mark.worker_ns - last.worker_ns) / 1e6;
	const auto   all_read    = full_draws + end_draws + ender_draws + short_draws;
	std::printf("[weave] lector %.1f s: draws leidos %llu: en parcelas publicadas %llu (llenas %llu, cortadas por un "
	            "paquete %llu, al fin del envio %llu), en parcelas cortas (<%u draws) que hace el hilo GPU %llu (%.1f %%, "
	            "%llu parcelas); perdio el paso %llu veces | quien corta (draws cortos/parcelas cortas/publicadas): %s | "
	            "agujeros por motivo: %s | workers %u: hechas %llu, dejadas a medias %llu, ocupados %.0f ms (%.0f %% de "
	            "%u x %.1f s)\n",
	            seconds, static_cast<unsigned long long>(all_read),
	            static_cast<unsigned long long>(full_draws + end_draws + ender_draws),
	            static_cast<unsigned long long>(full_draws), static_cast<unsigned long long>(ender_draws),
	            static_cast<unsigned long long>(end_draws), Weave::ShortestParcel,
	            static_cast<unsigned long long>(short_draws),
	            pct(static_cast<double>(short_draws), static_cast<double>(all_read)),
	            static_cast<unsigned long long>(short_parcels),
	            static_cast<unsigned long long>(mark.reader_lost - last.reader_lost), causes.empty() ? "-" : causes.c_str(),
	            holes.empty() ? "-" : holes.c_str(), workers, static_cast<unsigned long long>(mark.worker_done - last.worker_done),
	            static_cast<unsigned long long>(mark.worker_dropped - last.worker_dropped), worker_ms,
	            pct(worker_ms, static_cast<double>(workers) * seconds * 1000.0), workers, seconds);
	// La tercera: por que llegan tarde las parcelas y lo que hace KYTY_WEAVE_ADAPT.
	const auto dl = [&](uint64_t now_value, uint64_t last_value) { return static_cast<unsigned long long>(now_value - last_value); };
	std::printf("[weave] ritmo %.1f s: lector ocupado %.0f ms (%.0f %%); tarde: sin worker %llu, a medias %llu (le faltaban "
	            "<50 us %llu, 50-200 us %llu, >=200 us %llu); esperas al abrir (KYTY_WEAVE_WAIT=%u us): ganadas %llu, perdidas %llu; "
	            "parcelas pequenas (KYTY_WEAVE_ADAPT=%u llamadas) %llu; decidir una parcela en el hilo GPU %.1f us (%.3f ms "
	            "por fotograma)\n",
	            seconds, static_cast<double>(mark.reader_ns - last.reader_ns) / 1e6,
	            pct(static_cast<double>(mark.reader_ns - last.reader_ns) / 1e6, seconds * 1000.0),
	            dl(mark.late_cut, last.late_cut), dl(mark.late_taken, last.late_taken),
	            dl(mark.late_left[0], last.late_left[0]), dl(mark.late_left[1], last.late_left[1]),
	            dl(mark.late_left[2], last.late_left[2]), Weave::WaitMaxUs(), dl(mark.wait_won, last.wait_won),
	            dl(mark.wait_lost, last.wait_lost), Weave::AdaptCalls(), dl(mark.adapt_cuts, last.adapt_cuts),
	            mark.gpu.opens == last.gpu.opens || tsc_per_ms <= 0.0
	                ? 0.0
	                : static_cast<double>(mark.gpu.open_ticks - last.gpu.open_ticks) / tsc_per_ms * 1000.0 /
	                      static_cast<double>(mark.gpu.opens - last.gpu.opens),
	            tsc_per_ms <= 0.0 ? 0.0 : static_cast<double>(mark.gpu.open_ticks - last.gpu.open_ticks) / tsc_per_ms / frames);
	std::fflush(stdout);
	last = mark;
}

} // namespace

namespace {

// (weave-pocos-hilos) El arbitro (Weave::ArbiterOn, weave-pocos-hilos.h): en cada envio de la cola 0 le da al arbitro
// los contadores del hilo de render (reloj, flips, su espera de trabajo del juego, draws de tabla) y dice si el weave va
// encendido. Solo el hilo GPU lo toca. Cuenta en el registro cada par y la decision; apagado para siempre, el nucleo que
// el weave guardaba para el hilo GPU vuelve a todos (como con KYTY_WEAVE=0, LocalPlatform::ReleaseRenderCore).
Weave::PocosHilos::Arbiter g_weave_arbiter;

[[nodiscard]] int64_t WeaveMaxFrameNs(uint64_t from, uint64_t to) {
	int64_t longest = 0;
	// (El anillo de flips guarda los ultimos LiveControl::FlipTimes: solo los de la ventana, que son menos.)
	if (to > from + LiveControl::FlipTimes - 1) from = to - (LiveControl::FlipTimes - 1);
	for (uint64_t flip = from + 1; flip < to; ++flip) {
		const auto a = LiveControl::g_flip_times[(flip - 1) % LiveControl::FlipTimes].load(std::memory_order_relaxed);
		const auto b = LiveControl::g_flip_times[flip % LiveControl::FlipTimes].load(std::memory_order_relaxed);
		if (a != 0 && b > a) longest = std::max(longest, b - a);
	}
	return longest;
}

[[nodiscard]] bool WeaveArbiterWantsOn() {
	if (!Weave::ArbiterOn()) return true;
	using Weave::PocosHilos::Event;
	auto&                           arbiter = g_weave_arbiter;
	const Weave::PocosHilos::Sample sample {
	    .now_ns  = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
	                   .count(),
	    .flips   = LiveControl::g_flips.load(std::memory_order_relaxed),
	    .idle_ns = LiveControl::g_render_idle_ns,
	    .draws   = LiveCounters::Value(LiveCounters::TableDraws)};
	const bool on = arbiter.Feed(sample, WeaveMaxFrameNs);
	const auto line = [&](const char* what) {
		const auto& off = arbiter.Off();
		const auto& with = arbiter.On();
		std::printf("[weave] arbitro: %s | sin weave: hilo de render %.2f ms por fotograma, fotograma %.2f ms (el mas largo "
		            "%.1f), %.0f draws | con weave: %.2f ms, %.2f ms (%.1f), %.0f draws | pares buenos %u, no validos %u\n",
		            what, off.busy_ms, off.frame_ms, off.max_frame_ms, off.draws, with.busy_ms, with.frame_ms,
		            with.max_frame_ms, with.draws, arbiter.GoodPairs(), arbiter.BadPairs());
	};
	switch (arbiter.LastEvent()) {
		case Event::PairDone: line("par medido"); break;
		case Event::PairBad: line("par no valido (poca carga, una carga o tiron, o escena distinta): se repite"); break;
		case Event::DecidedOn:
			line("decide");
			std::printf("[weave] arbitro: SE QUEDA ENCENDIDO: el hilo de render gana %.1f %% (mediana de %u pares; hace "
			            "falta %.0f %%) y el fotograma cambia %+.1f %%\n",
			            100.0 * arbiter.BusyGain(), arbiter.GoodPairs(), 100.0 * arbiter.Config().min_gain,
			            -100.0 * arbiter.FrameGain());
			break;
		case Event::DecidedOff:
			line("decide");
			std::printf("[weave] arbitro: SE APAGA el resto de la sesion: el hilo de render gana %.1f %% (mediana de %u "
			            "pares; hace falta %.0f %%) y el fotograma cambia %+.1f %%. El nucleo del hilo GPU vuelve a todos "
			            "(como KYTY_WEAVE=0)\n",
			            100.0 * arbiter.BusyGain(), arbiter.GoodPairs(), 100.0 * arbiter.Config().min_gain,
			            -100.0 * arbiter.FrameGain());
			LocalPlatform::ReleaseRenderCore();
			break;
		case Event::GaveUp:
			std::printf("[weave] arbitro: sin decidir tras %u pares no validos (poca carga o escena cambiante): el weave "
			            "sigue encendido\n",
			            arbiter.BadPairs());
			break;
		case Event::None: break;
	}
	if (arbiter.LastEvent() != Event::None) std::fflush(stdout);
	return on;
}

} // namespace

void CommandProcessor::WeaveSubmission(uint64_t sequence) {
	// (Queue 0's other submissions, a flip preparation's: not the reader's, their draws made today's way.)
	if (sequence == 0) {
		g_weave_order.turns = nullptr;
		return;
	}
	g_weave_order.sequence = sequence;
	// One parallel path at a time: while KYTY_SPECULATE is 4 the weave stays paused (the GPU thread paused it at the
	// live change, before any other packet or guest command: WeaveModeChanged; here a no-op then), and it resumes at
	// the first submission back in mode 0.
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) {
		if (g_weave_order.started && Weave::Active()) WeavePause();
		g_weave_order.turns = nullptr;
		return;
	}
	if (g_weave_order.failed) {
		g_weave_order.turns = nullptr;
		return;
	}
	if (g_weave_order.started) {
		g_weave->gpu_sequence.store(sequence, std::memory_order_release);
		// (weave-pocos-hilos) El arbitro: sus ventanas sin weave lo pausan aqui, entre envios, como el paso a modo 4; si
		// lo apaga, se queda pausado.
		if (!WeaveArbiterWantsOn()) {
			if (Weave::Active()) WeavePause();
			g_weave_order.turns = nullptr;
			return;
		}
		if (!Weave::Active()) {
			// (Back from mode 4: the registers the reader went on with are the stream's no longer.)
			Weave::Resume();
			WeaveOutOfStep();
		}
		// (KYTY_WEAVE_TURN_CUTS bit 1: the draw packets reclaim only now and then; each submission reclaims.)
		if ((Weave::TurnCuts() & 1u) != 0) g_weave->executor->WeaveReclaim();
		WeaveCensusReport(); // (KYTY_WEAVE_INFORME: las lineas [weave], cada 5 s; un bool con 0)
	}
	g_weave_order.turns = this;
}

// ThreadRun, at the top of its loop, right after a live change set KYTY_SPECULATE to 4 (no queue-0 submission is
// started then: the change waits until none is). Mode 4's threads, started by the change, only read until the GPU
// thread runs; the weave pauses here first, so the GPU thread runs no packet or guest command while a worker may be
// inside a draw.
void CommandProcessor::WeaveModeChanged() {
	if (g_weave_order.started && Weave::Active()) WeavePause();
}

// The open parcel closed with the tick of now, then every parcel dropped and released, the workers outside every draw
// and idle (Weave::Pause); the ones published are passed with it. Only between queue 0's submissions, before the
// next one's first packet (WeaveSubmission, WeaveModeChanged).
void CommandProcessor::WeavePause() {
	WeaveClose(false);
	Weave::Pause();
	g_weave_order.cursor = Weave::Published();
	g_weave->gpu_cursor.store(g_weave_order.cursor, std::memory_order_relaxed); // (KYTY_WEAVE_ADAPT)
}

bool CommandProcessor::WeaveAt(Pm4Execution& execution) {
	auto& order = g_weave_order;
	if (!order.started && !WeaveStart()) {
		order.turns = nullptr;
		return false;
	}
	// (No longer active, stopping: the packet is made today's way.)
	if (!Weave::Active()) return false;
	const WeaveCensusTimer timer; // (KYTY_WEAVE_INFORME: 1 de cada 8 llamadas medida; nada con 0)
	// (KYTY_WEAVE_INFORME: una llamada de draw que hace el hilo de GPU fuera de una parcela abierta.)
	const auto outside = [] {
		if (Weave::CensusOn()) ++g_weave_gpu_census.outside;
		return false;
	};
	const auto& cursor = execution.m_buffer_stack.back();
	const auto* base   = cursor.Position();
	const auto* packet = base + cursor.offset_dw;
	if (order.open) {
		if (order.changed) {
			WeaveClose(true); // (a handler's draw in it changed the registers: the reader's after it may not hold)
		} else if (base == order.open_base && g_weave_order.sequence == order.open_sequence &&
		           packet >= order.open_first && packet < order.open_end) {
			return WeaveInside(execution, packet);
		} else {
			WeaveClose(false);
		}
	}
	const auto serial = WeaveFind(cursor);
	if (serial < 0) return outside();
	auto& parcel = Weave::ParcelAt(static_cast<uint64_t>(serial));
	++order.cursor;
	if (Weave::AdaptCalls() != 0) g_weave->gpu_cursor.store(order.cursor, std::memory_order_relaxed); // (KYTY_WEAVE_ADAPT)
	// (Not under a frame capture, a debug dump or the XPR capture, which see every draw on the normal path; not while
	// predicated packets are skipped one by one; not with the native path off. A capture can begin while the game
	// runs.)
	if (GraphicsRunDebugDumpEnabled() || FrameCapture::Active() || XprCapture::Enabled() ||
	    ShouldSkipPredicatedPackets() || kyty_local_native_xpr_mode.load(std::memory_order_relaxed) == 0) {
		LiveCounters::Add(LiveCounters::WeaveParcelsRefusedCapture);
		Weave::PassParcel(parcel);
		return outside();
	}
	auto state = parcel.state.load(std::memory_order_acquire);
	if (state == Weave::Parcel::Taken) state = WeaveWait(parcel);
	// (KYTY_WEAVE_INFORME: lo que cuesta decidir esta parcela, de aqui a su primer draw o a su rechazo.)
	struct OpenTime {
		uint64_t from = 0;
		~OpenTime() {
			if (from == 0) return;
			g_weave_gpu_census.open_ticks += __rdtsc() - from;
			++g_weave_gpu_census.opens;
		}
	} const open_time {Weave::CensusOn() ? __rdtsc() : 0};
	if (state != Weave::Parcel::Done) {
		// (Not done, its worker on it or not yet at it: dropped, its worker stops at its next draw, and the GPU thread
		// makes it today's way.)
		if (state == Weave::Parcel::Taken || state == Weave::Parcel::Cut)
			LiveCounters::Add(LiveCounters::WeaveParcelsRefusedLate);
		if (Weave::CensusOn()) WeaveCensusLate(parcel, state); // (KYTY_WEAVE_INFORME: sin worker o a medias, y lo que le faltaba)
		Weave::PassParcel(parcel);
		return outside();
	}
	// (Its worker started from the reader's registers at its first draw: they must be the GPU thread's here. A
	// difference sends the reader out of step, so the parcels after this one, cut from the same registers, are not each
	// found wrong in turn.)
	if (!WeaveSame(parcel.start)) {
		LiveCounters::Add(LiveCounters::WeaveParcelsRefusedRegisters);
		WeaveOutOfStep();
		Weave::PassParcel(parcel);
		return outside();
	}
	// (What the linear-copy records say of it: every copy it read through ran as recorded; the windows of the matched
	// copies listed before it, which the write ring's test passes over.)
	const bool copies_matched = WeaveCopiesOf(parcel, order.copies_passed);
	CheckBuffer();
	if (!g_weave->executor->WeaveOpen(parcel, copies_matched, order.copies_passed)) {
		Weave::PassParcel(parcel);
		return outside();
	}
	order.open          = true;
	order.open_serial   = static_cast<uint64_t>(serial);
	order.open_sequence = g_weave_order.sequence;
	order.open_base     = base;
	order.open_first    = parcel.first;
	order.open_end      = parcel.end;
	order.skip_until    = nullptr;
	order.changed       = false;
	return WeaveInside(execution, packet);
}

// At a draw packet of queue 0's top level outside an open parcel (the cursor on it): the slabs whose tick is done
// reclaimed, the linear-copy records and the parcels the GPU thread is past passed; the serial of the parcel that
// starts here (-1: none). With none here, the GPU thread's registers posted when the reader asked for them at or before
// this packet.
int64_t CommandProcessor::WeaveFind(const Pm4Execution::BufferCursor& cursor) {
	auto&       order  = g_weave_order;
	const auto* base   = cursor.Position();
	const auto* packet = base + cursor.offset_dw;
	g_weave->executor->WeaveReclaim((Weave::TurnCuts() & 1u) != 0); // (KYTY_WEAVE_TURN_CUTS bit 1: sparing)
	(void)WeaveCopiesPass(base, cursor.offset_dw, false);
	const auto published = Weave::Published();
	for (; order.cursor < published; ++order.cursor) {
		auto& parcel = Weave::ParcelAt(order.cursor);
		if (parcel.serial != order.cursor) break; // (never: parcels are published and passed in order)
		const bool distrusted = order.distrusting && parcel.generation <= order.distrust;
		const bool behind =
		    parcel.sequence < g_weave_order.sequence ||
		    (parcel.sequence == g_weave_order.sequence && (parcel.guest != base || parcel.first < packet));
		if (!behind && !distrusted) break;
		if (Weave::CensusOn()) ++(distrusted ? g_weave_gpu_census.passed_distrusted : g_weave_gpu_census.passed_behind);
		Weave::PassParcel(parcel);
	}
	// (KYTY_WEAVE_ADAPT: where the GPU thread is, for the reader's cuts; a plain store, read as a heuristic.)
	if (Weave::AdaptCalls() != 0) g_weave->gpu_cursor.store(order.cursor, std::memory_order_relaxed);
	if (order.cursor < published) {
		const auto& parcel = Weave::ParcelAt(order.cursor);
		if (parcel.serial == order.cursor && parcel.sequence == g_weave_order.sequence && parcel.guest == base &&
		    parcel.first == packet)
			return static_cast<int64_t>(order.cursor);
	}
	auto& sync = g_weave->sync;
	if (sync.state.load(std::memory_order_acquire) == 1 &&
	    (g_weave_order.sequence > sync.wanted_sequence ||
	     (g_weave_order.sequence == sync.wanted_sequence && cursor.offset_dw >= sync.wanted_offset))) {
		sync.sequence = g_weave_order.sequence;
		sync.guest    = base;
		sync.dwords   = static_cast<uint32_t>(cursor.commands.size());
		sync.offset   = cursor.offset_dw;
		WeaveSnapshot(sync.registers);
		sync.state.store(2, std::memory_order_release);
		Weave::WakeReader();
	}
	return -1;
}

// A draw packet of the open parcel (`packet`, the guest's): passed when a spliced part's draws are passed one by one up
// to `skip_until`; else the executor's turn there: a part spliced (true; its packets skipped from the register log, or
// passed one by one without it) or the GPU thread's own draw (false; the loop makes it today's way).
bool CommandProcessor::WeaveInside(Pm4Execution& execution, const uint32_t* packet) {
	auto& order = g_weave_order;
	if (packet < order.skip_until) {
		WeavePassDraw(execution);
		return true;
	}
	CheckBuffer(); // (as before the GPU thread's own draw: the scheduler active)
	auto&           executor = *g_weave->executor;
	const uint32_t* until    = nullptr;
	if (!executor.WeaveTurnAt(packet, until)) return false;
	uint32_t    begin = 0, end = 0;
	const auto& parcel = Weave::ParcelAt(order.open_serial);
	if (executor.WeaveSkip(begin, end) && begin < end && end <= parcel.result->log.draws.size()) {
		WeaveSkip(execution, parcel, begin, end, until);
		return true;
	}
	// (No register log: the part's packets go through the loop, its draw packets passed here one by one.)
	order.skip_until = until;
	WeavePassDraw(execution);
	return true;
}

// A spliced part's made draws [begin, end) skipped to `until` (the packet after the last one's draw packets): the
// registers set from the log's blocks, only the last write of each block in the part, which give what the handlers
// would; the start-instance SGPR as the part's last draw packet sets it (a block it doesn't change keeps the GPU
// thread's value from before the part); and what the loop counts and calls for the packets advanced: the counts by
// opcode (each made draw one, as its entry is one turn of the loop), the scout's draw numbering (its last packet noted,
// as the loop notes a run's first and skips the rest), the observer's record of the registers forgotten (the next draw
// is not clean), the table draws and the batch's draws, once for the part (a batch end inside it submits at its end
// what the splice put in the command buffer already). Guest commands are served at the next packet, as after a faster
// walk.
void CommandProcessor::WeaveSkip(Pm4Execution& execution, const Weave::Parcel& parcel, uint32_t begin, uint32_t end,
                                 const uint32_t* until) {
	auto&       cursor = execution.m_buffer_stack.back();
	const auto& log    = parcel.result->log;
	WeaveLogApply(parcel, begin == 0 ? 0u : log.draws[begin - 1].blocks_end, log.draws[end - 1].blocks_end);
	uint32_t packets = 0, draws = 0;
	if ((Weave::TurnCuts() & 8u) != 0) {
		// (KYTY_WEAVE_TURN_CUTS bit 8: the counts by opcode tallied, the log's run-length counts between the part's
		// draws and each made draw's one, and added once an opcode; the packets and draws by the log's sums.)
		thread_local std::array<uint32_t, 256> tally {};
		thread_local std::vector<uint8_t>      used;
		const auto                             add = [&](uint32_t opcode, uint32_t n) {
			auto& count = tally[opcode & 0xffu];
			if (count == 0) used.push_back(static_cast<uint8_t>(opcode & 0xffu));
			count += n;
		};
		for (auto k = log.draws[begin].counts_end; k < log.draws[end - 1].counts_end; ++k)
			add(log.counts[k].opcode, log.counts[k].count);
		for (auto i = begin; i < end; ++i)
			add(log.draws[i].opcode, 1);
		for (const auto opcode: used) {
			LiveCounters::AddPm4(opcode, tally[opcode]);
			tally[opcode] = 0;
		}
		used.clear();
		const auto* before = begin == 0 ? nullptr : &log.draws[begin - 1];
		packets = log.draws[end - 1].packets_sum - (before != nullptr ? before->packets_sum : 0u);
		draws   = log.draws[end - 1].draws_sum - (before != nullptr ? before->draws_sum : 0u);
		LiveCounters::Add(LiveCounters::WeaveSkipTallies);
	} else {
		for (auto i = begin; i < end; ++i) {
			const auto& draw = log.draws[i];
			if (i > begin)
				for (auto k = log.draws[i - 1].counts_end; k < draw.counts_end; ++k)
					for (uint32_t n = 0; n < log.counts[k].count; ++n)
						LiveCounters::AddPm4(log.counts[k].opcode);
			LiveCounters::AddPm4(draw.opcode);
			packets += draw.packets;
			draws += draw.draws;
		}
	}
	const auto& last   = log.draws[end - 1];
	const auto* packet = cursor.commands.data() + (last.last - cursor.Position()); // (the view the loop reads)
	if (Scout::Running()) {
		if (packets > 1) Scout::SkipDraws(packets - 1);
		Scout::NoteDraw(packet);
	}
	m_sh_ctx.SetStartInstanceUserSgpr(WeaveStartInstanceSgpr(last.opcode, packet));
	DrawStateObserver::Invalidate();
	LiveCounters::Add(LiveCounters::TableDraws, draws);
	if (Weave::CensusOn()) g_weave_gpu_census.spliced_draws += draws; // (KYTY_WEAVE_INFORME)
	m_draw_run_skip           = 0;
	cursor.offset_dw          = static_cast<uint32_t>(until - cursor.Position());
	execution.m_made_progress = true;
	GetScheduler().CompleteDraws(draws);
}

// The log's blocks [begin, end) written into the registers, but a block the part writes again later (block_next).
void CommandProcessor::WeaveLogApply(const Weave::Parcel& parcel, uint32_t begin, uint32_t end) {
	WeaveScalars scalars;
	if (!WeaveLogPut(parcel.result->log, begin, end, m_ctx, m_ucfg, m_sh_ctx, scalars)) return;
	m_user_data_marker                 = static_cast<HW::UserSgprType>(scalars.marker);
	m_index_type_and_size              = scalars.index_type;
	m_index_buffer_size                = scalars.index_size;
	m_num_instances                    = scalars.num_instances;
	m_index_base_addr                  = scalars.index_base;
	m_draw_indirect_args_base_addr     = scalars.draw_args;
	m_dispatch_indirect_args_base_addr = scalars.dispatch_args;
}

// A draw packet of a spliced part passed as the loop passes a draw the table path took (no register log: the part's
// other packets go through the loop): the scout's numbering, the start-instance SGPR, the observer (its record then
// forgotten: the next draw is not clean), the counts, the table draws and the batch's draws.
void CommandProcessor::WeavePassDraw(Pm4Execution& execution) {
	auto&          cursor = execution.m_buffer_stack.back();
	const auto*    packet = cursor.commands.data() + cursor.offset_dw;
	const uint32_t header = packet[0];
	const uint32_t opcode = (header >> 8u) & 0xffu;
	const uint32_t length =
	    std::min(KYTY_PM4_LEN(header), static_cast<uint32_t>(cursor.commands.size()) - cursor.offset_dw);
	if (Scout::Running()) Scout::NoteDraw(packet);
	m_sh_ctx.SetStartInstanceUserSgpr(WeaveStartInstanceSgpr(opcode, packet));
	if (kyty_local_native_xpr_mode.load(std::memory_order_relaxed) != 0)
		DrawStateObserver::ObservePacket(opcode, packet, length, false);
	DrawStateObserver::Invalidate();
	LiveCounters::AddPm4(opcode);
	m_draw_run_skip      = 0;
	const uint32_t draws = header == 0xc0083800u ? packet[5] : 1u;
	LiveCounters::Add(LiveCounters::TableDraws, draws);
	if (Weave::CensusOn()) g_weave_gpu_census.spliced_draws += draws; // (KYTY_WEAVE_INFORME)
	cursor.offset_dw += length;
	execution.m_made_progress = true;
	GetScheduler().CompleteDraws(draws);
}

// The open parcel left: the turn's state closed (its counts added), its slab released with the tick of now (after its
// last splice), the parcel passed. `distrust`: a handler's draw in it changed the registers, and the reader goes out of
// step.
void CommandProcessor::WeaveClose(bool distrust) {
	auto& order = g_weave_order;
	if (!order.open) return;
	auto& parcel   = Weave::ParcelAt(order.open_serial);
	auto& executor = *g_weave->executor;
	executor.WeaveClose();
	executor.WeaveRelease(parcel, true);
	Weave::PassParcel(parcel);
	order.open       = false;
	order.yield      = false;
	order.skip_until = nullptr;
	order.changed    = false;
	if (distrust) WeaveOutOfStep();
}

// A draw of the open parcel a handler makes (the table path did not take it on the GPU thread: after the native
// attempts): the registers before it, compared once the packet is consumed (WeaveYieldEnd). A handler may change
// registers a worker's walk doesn't (an indirect draw's instance count, the interface's scopes); then the parcel
// closes at its next draw packet and the reader goes out of step. A packet that never comes back to the loop (a
// suspension) closes it too.
void CommandProcessor::WeaveYieldBegin(const Pm4Execution& execution) {
	auto&       order  = g_weave_order;
	const auto& cursor = execution.m_buffer_stack.back();
	const auto* packet = cursor.Position() + cursor.offset_dw;
	if (execution.m_buffer_stack.size() != 1 || cursor.Position() != order.open_base ||
	    g_weave_order.sequence != order.open_sequence || packet < order.open_first || packet >= order.open_end)
		return;
	WeaveSnapshot(order.before);
	order.changed = true;
	order.yield   = true;
}

void CommandProcessor::WeaveYieldEnd() {
	g_weave_order.yield = false;
	if (WeaveSame(g_weave_order.before)) g_weave_order.changed = false;
}
