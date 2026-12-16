// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Copyright de sus autores; se distribuye bajo GPL-2 (ver LICENSE).
// --- The weave on a worker (weave.h, docs/WEAVE.md): a parcel's draws, holes, strands and lists -------------------
//
// Included by renderDraw.cpp after weave-draw.inc (local Vulkan recording builds only). The command processor's walk of
// a parcel (weave-reader.inc) brings each of its draws here, on the worker's thread, with the worker's own registers:
// WeaveDraw makes it with the table path's worker instantiation (WeaveTableDraw, weave-draw.inc) into the worker's view
// of the GPU thread's command buffer, which records through the apart marker into a buffer of the worker's own
// (vulkan-recording.h), and the draw's notes go into the parcel's result. Here: a parcel's begin and end; its stretches
// (from a cut of the reader's or a render pass's first draw: its needs are grouped by them); its strands (the calls
// between two holes or cuts, one apart buffer each, spliced by the GPU thread in parts); its holes; the slab of the
// worker's ring its blocks and copies go into; and at its end what the GPU thread's turn reads (weave-turn.inc): each
// strand's lists, the objects its draws used, its pages, the register log's links.
//
// A worker writes only its own state and its parcel's result. It reads the GPU thread's structures only inside a
// Weave::DrawScope, which keeps it out while the GPU thread changes one under a Weave::Hold, and the turn reads no
// pair, set or draw state of a parcel before the free log shows it alive (Weave::FreedHits).

// A worker's upload ring: RingBytes of host-coherent memory with a device address, whose slabs its parcels' blocks and
// copies go into. The worker takes a slab at a parcel's begin (Take) and keeps what it used at its end (Keep). The slab
// is released once (Release): by the GPU thread with the tick of the command buffer the parcel's calls were spliced
// into, or with none when nothing of it was spliced. The GPU thread frees released slabs in order once their tick is
// done (Reclaim). An empty slab keeps SlabKeepBytes: kept at 0 it left the head where it was, and with the slabs before
// it freed, the tail met the head while it was live and Take read the ring as full until it was freed too.
struct WeaveRing {
	enum : uint32_t { Free, Writing, Done, Claimed, Released };
	struct Record {
		std::atomic<uint32_t> state {Free};
		uint64_t              id = 0, begin = 0, end = 0, tick = 0;
	};
	std::unique_ptr<StreamBuffer>          buffer;
	uint8_t*                               mapped  = nullptr; // (null: no ring)
	vk::DeviceAddress                      address = 0;
	std::array<Record, Weave::RingRecords> records;
	uint64_t                               head = 0, made = 0;      // the worker's
	std::atomic<uint64_t>                  tail {0}, reclaimed {0}; // the GPU thread's (Reclaim)

	// The worker: a slab of SlabBytes, its record and where it begins (-1: no room, or every record live).
	int64_t Take(uint64_t& begin) {
		const auto live = made - reclaimed.load(std::memory_order_acquire);
		if (live >= Weave::RingRecords) return -1;
		const auto t  = tail.load(std::memory_order_acquire);
		uint64_t   at = 0;
		if (live == 0 || head > t) {
			// (Free: [head, RingBytes) and [0, tail).)
			if (Weave::RingBytes - head >= Weave::SlabBytes)
				at = head;
			else if (live == 0 || Weave::SlabBytes <= t)
				at = 0;
			else
				return -1;
		} else if (head + Weave::SlabBytes <= t) {
			at = head; // (free: [head, tail))
		} else {
			return -1;
		}
		auto& record = records[made % Weave::RingRecords];
		record.id    = made;
		record.begin = record.end = at;
		record.tick               = 0;
		record.state.store(Writing, std::memory_order_relaxed);
		begin = at;
		return static_cast<int64_t>(made++);
	}
	// The worker, at the parcel's end: the slab ends after what it used (Take placed it where a whole slab fits).
	void Keep(int64_t id, uint64_t used) {
		auto&          record = records[static_cast<uint64_t>(id) % Weave::RingRecords];
		const uint64_t kept   = std::max(used, Weave::SlabKeepBytes);
		record.end            = record.begin + (kept + Weave::RingAlign - 1) / Weave::RingAlign * Weave::RingAlign;
		head                  = record.end;
		record.state.store(Done, std::memory_order_release);
	}
	// Any thread, once the slab is kept: released with `tick` (0: none). False: it was released already (its record is
	// another slab's by now, which the claim puts back).
	bool Release(int64_t id, uint64_t tick) {
		auto&    record   = records[static_cast<uint64_t>(id) % Weave::RingRecords];
		uint32_t expected = Done;
		if (!record.state.compare_exchange_strong(expected, Claimed, std::memory_order_acq_rel)) return false;
		if (record.id != static_cast<uint64_t>(id)) {
			record.state.store(Done, std::memory_order_release);
			return false;
		}
		record.tick = tick;
		record.state.store(Released, std::memory_order_release);
		return true;
	}
	// The GPU thread: the released slabs, in order, whose tick is done. (A record's other fields are read only once its
	// state says the worker and the release wrote them.)
	void Reclaim(CommandScheduler& scheduler) {
		for (auto at = reclaimed.load(std::memory_order_relaxed);; ++at) {
			auto& record = records[at % Weave::RingRecords];
			if (record.state.load(std::memory_order_acquire) != Released || record.id != at) return;
			if (record.tick != 0 && !scheduler.IsFree(record.tick)) return;
			tail.store(record.end, std::memory_order_release);
			record.state.store(Free, std::memory_order_relaxed);
			reclaimed.store(at + 1, std::memory_order_release);
		}
	}
};

// KYTY_WEAVE_SECONDARIES: a strand's pass formats and samples as its secondary inherits them (its first draw state's
// NativeXprDrawState::Inherit, copied inside that draw).
struct WeaveInherit {
	std::array<vk::Format, RENDER_COLOR_ATTACHMENTS_MAX> colors {};
	vk::Format depth = vk::Format::eUndefined, stencil = vk::Format::eUndefined;
	uint32_t   color_count = 0, samples = 0;
	bool       known = false;
};

// A worker's own state: its view of the GPU thread's command buffer (aimed at the apart marker), its ring, and the
// parcel it is making. Only its thread touches it while a parcel is made, but for the ring's GPU-thread side.
struct WeaveWorker {
	uint32_t                       index = 0;
	std::unique_ptr<CommandBuffer> view;
	WeaveRing                      ring;
	// The parcel being made (null between parcels), its result, and its slot's notes beside it (WeaveTurn::Begun).
	Weave::Parcel* parcel = nullptr;
	Weave::Result* result = nullptr;
	void*          begun  = nullptr;
	// Its slab: mapped bytes, their device address, the bytes taken (null: no slab).
	uint8_t*          slab_mapped = nullptr;
	vk::DeviceAddress slab_device = 0;
	uint64_t          slab_used   = 0;
	// The draw being made: its first packet, why the table path declined it, whether its pass change began its
	// pass inside the strand.
	const uint32_t* draw_packet = nullptr;
	Weave::Miss     miss        = Weave::Miss::Other;
	bool            pass_opened = false;
	// Moves whenever nothing the view's buffer has bound may be assumed bound (WeaveForgetCount).
	uint64_t forget = 0;
	// An apart buffer is open; the next made draw begins a strand (its buffer holds no made draw yet); a hole since
	// the last strand began; the last made draw began one.
	bool recording = false, pending = true, hole = false, started = false;
	// The last draw's render pass (a change of it begins a stretch).
	bool        pass_known = false;
	RenderState pass;
	// Counted once at the parcel's end.
	uint32_t holes = 0, holes_buffers = 0, holes_ring = 0;
	// KYTY_WEAVE_SECONDARIES: its pool (WeaveSecondaryPool, made at the first use, never freed) and the GPU's clock.
	void*                  secondaries = nullptr;
	const MasterSemaphore* master      = nullptr;
	// ... and the open strand's facts, taken inside its draws' scopes, so its secondary reads no draw state: its first
	// draw's pass formats, free log, slot clock and pipeline evictions as that draw began, and whether a draw of it tests
	// stencil.
	WeaveInherit strand_inherit {};
	bool         strand_stencil   = false;
	uint64_t     strand_freed     = 0;
	uint64_t     strand_slots     = 0;
	uint64_t     strand_evictions = 0;
};

// The worker of the calling thread (null on every other thread): set at each parcel's begin.
static thread_local WeaveWorker* t_weave_worker = nullptr;

// KYTY_WEAVE_SECONDARIES: a worker's secondaries. Its command pool is its own thread's alone (allocate, begin, end);
// a secondary handed back (by Record's execute, with the tick of the command buffer it went into, or by a release,
// with 0) waits in `back` until the GPU has passed its tick. Never freed: a hand-back may come after its worker ends.
struct WeaveSecondaryPool {
	static constexpr uint32_t                           MaxMade = 1024;
	vk::CommandPool                                     pool = nullptr;
	std::vector<vk::CommandBuffer>                      free;
	uint32_t                                            made = 0;
	std::mutex                                          mutex;
	std::vector<std::pair<vk::CommandBuffer, uint64_t>> back;
};
static void WeaveSecondaryBack(void* pool, VkCommandBuffer_T* secondary, uint64_t tick) {
	if (tick == 0) LiveCounters::Add(LiveCounters::WeaveSecondariesUnused);
	auto&                 to = *static_cast<WeaveSecondaryPool*>(pool);
	const std::lock_guard lock(to.mutex);
	to.back.emplace_back(vk::CommandBuffer {secondary}, tick);
}

// The depth clear the normal path's target acquisition would make at a draw of a draw state now (AcquireRenderTargets):
// the rendering to begin the draw's pass with (its state's, the depth attachment's clear flags and values as that
// function sets them), the depth target's metadata and slice whose pending clear it drops, and whether the turn can't
// make it so (`refused`).
struct RenderExecutor::WeaveClear {
	RenderState rendering;
	uint64_t    metadata = 0;
	uint32_t    slice    = 0;
	bool        refused  = false;
};

// The weave's executor state: the workers', and the GPU thread's turn over the open parcel (weave-turn.inc). One,
// made by WeaveStart for the executor every weave call is made on (the GPU thread's: WeaveCp::executor,
// weave-reader.inc), and deleted with that executor (~RenderExecutor, at shutdown), or when the start failed
// (WeaveForget).
struct WeaveTurn {
	const RenderExecutor*                      executor = nullptr;
	std::array<WeaveWorker, Weave::MaxWorkers> workers;
	uint32_t                                   worker_count = 0;
	// KYTY_WEAVE_TURN_CUTS bit 1: a worker's Take found no room in its ring since the GPU thread last reclaimed (any
	// worker sets it, the GPU thread clears it), and the GPU thread's draw packets since its last reclaim.
	std::atomic<bool> slab_starved {false};
	uint32_t          reclaim_calls = 0;
	// What a parcel slot's worker notes beside its result (by the parcel's serial % ParcelSlots; written by the worker
	// that makes the parcel, read by the GPU thread once it is Done): the epochs as it began that the result's clocks
	// leave out (the mapping's, the images', the CPU-dirty images'), its slab's record, and by strand whether it began
	// after a hole (the narrow walk test's).
	struct Begun {
		uint64_t             mapping = 0, images = 0, cpu_dirty = 0;
		int64_t              slab = -1;
		std::vector<uint8_t> after_hole;
	};
	std::array<Begun, Weave::ParcelSlots> begun;
	// The narrow walk test: whether the GPU thread's processor's registers are the worker's before a strand's made draw
	// `index` (`first` its first; CommandProcessor::WeaveSameOf).
	const void* processor        = nullptr;
	bool (*same)(const void* processor, const Weave::Registers& start, const Weave::RegisterLog& log, uint32_t first,
	             uint32_t index) = nullptr;
	// The open parcel's turn, strand by strand.
	struct StrandTurn {
		bool     tested = false, seen = false, late = false, spliced = false, counted = false;
		uint32_t prefix_end = 0; // its made draws before this may be spliced (absolute)
		uint32_t resume_at  = 0; // the next part's first made draw, when the last part ended before a pass (0: none)
	};
	// The turn's actions for the strand last tested, by made draw (ascending): a held use copied again (its index in
	// Result::held_uses), an index range uploaded, a set's CPU-written sampled images refreshed.
	struct Recopy {
		uint32_t made = 0, use = 0;
	};
	struct Upload {
		uint32_t made    = 0;
		uint64_t address = 0, size = 0;
		// (KYTY_WEAVE_KEEP_DIRTY, E: a held V#'s range, not the draw's indices; a formatted one's, synced as a texel
		// buffer's.)
		bool held = false, texel = false;
	};
	struct Refresh {
		uint32_t    made  = 0;
		const void* set   = nullptr;
		const void* state = nullptr;
	};
	// A target need refused only for a depth target's pending clear: the strand's first draw's (deferred to its splice,
	// which makes the clear with its pass), and later draws' of the same strand on that clear (done once it is made).
	struct Deferred {
		uint32_t    made  = UINT32_MAX;
		const void* state = nullptr;
		const void* set   = nullptr;
	};
	struct Open {
		Weave::Parcel*          parcel = nullptr; // (null: none open)
		Weave::Result*          result = nullptr;
		const Begun*            begun  = nullptr;
		std::vector<StrandTurn> strands;
		std::vector<uint32_t>   refused; // by stretch: the first made draw a refused need cuts from (UINT32_MAX: none)
		uint32_t                cursor = 0, stretch_cursor = 0;
		// What the needs put in place at needs_packet: the layouts there don't do it again.
		const uint32_t*                                  needs_packet = nullptr;
		std::vector<const void*>                         needs_states;
		std::vector<std::pair<const void*, const void*>> needs_sets;
		Deferred                                         clear;
		uint64_t                                         clear_metadata = 0;
		uint32_t                                         clear_slice    = 0;
		std::vector<Deferred>                            clear_later;
		std::vector<Recopy>                              recopies;
		std::vector<Upload>                              uploads;
		std::vector<Refresh>                             refreshes;
		// The part just spliced, for the skip.
		bool     skip       = false;
		uint32_t skip_begin = 0, skip_end = 0;
		// Counted at the close.
		uint64_t own = 0, spliced = 0, strands_spliced = 0, strands_cut = 0;
		// KYTY_WEAVE_TURN_NOTES (RenderExecutor::WeaveTurnNotes), read as the parcel opens: the turn leaves a draw
		// state's targets and a set's images as they are while the note TableDraw keeps of their last placement holds
		// (emitted_epoch; transit_epoch under transit_state), and notes those it places. The placements so skipped.
		bool     notes         = false;
		uint64_t notes_skipped = 0;
		// KYTY_WEAVE_KEEP_DIRTY as the parcel opened (Weave::KeepDirty), and its counts.
		uint32_t keep = 0;
		uint64_t keep_uploads = 0, keep_pending = 0;
		// KYTY_WEAVE_TURN_CUTS as the parcel opened (Weave::TurnCuts), the strand tests that walked a worker's list of
		// CPU-index draws (bit 2), and the parts whose layouts pushed on the worker's marks (bit 4).
		uint32_t cuts         = 0;
		uint64_t index_lists  = 0;
		uint64_t marked_parts = 0;
		// KYTY_WEAVE_TURN_LISTS as the parcel opened (Weave::TurnLists): the marked parts whose layouts loop walked the
		// worker's events (bit 2), the events walked, and at bit 4 the parts whose list was compared, and differed.
		uint32_t lists         = 0;
		uint64_t list_parts    = 0, list_events = 0;
		uint64_t list_verified = 0, list_mismatch = 0;
		// KYTY_WEAVE_CONTRACT (the parcel's Result::contract): its counts.
		uint64_t contract_marked = 0, contract_own_parts = 0, contract_checked = 0, contract_mismatch = 0;
		uint64_t contract_others = 0, contract_planted = 0;
		// The free log over the parcel's objects (Result::objects), read from the parcel's begin clock and each entry
		// once: how far, the objects freed since the parcel began, and whether it turned over (none provably alive).
		uint64_t                 freed_scanned = 0;
		std::vector<const void*> freed_hits;
		bool                     freed_lost = false;
		// The entries since the last read; whether `object` (one of the parcel's) may have been freed since it began.
		void FreedRead() {
			if (!freed_lost && Weave::FreedHits(freed_scanned, result->objects, freed_hits) == 2) freed_lost = true;
		}
		[[nodiscard]] bool Freed(const void* object) const {
			return freed_lost || (object != nullptr && std::ranges::find(freed_hits, object) != freed_hits.end());
		}
	} open;
	// The texture cache's image start log, as the open's test last read it (a copy of every (epoch, address) with
	// from < epoch <= seen).
	struct Starts {
		std::vector<std::pair<uint64_t, uint64_t>> recent;
		std::vector<uint64_t>                      addresses;
		uint64_t                                   from = 0, seen = 0;
	} starts;
};

// (Null until WeaveStart. The weave's threads read it, a worker at each parcel's begin and any thread at a slot's
// release: WeaveStart wrote it before they started, and it is deleted only once StopAll has joined them, or once a
// start that failed has joined them, WeaveForget.)
static WeaveTurn* g_weave_turn = nullptr;

namespace {

// An exact set of the entries a list holds, by their index in it: open addressing on a hash of an entry's key, emptied
// by a new stamp. Past half its slots it takes no more (`full`), and the caller searches the rest of the list itself.
struct WeaveSeen {
	static constexpr uint32_t  Size = 4096;
	std::array<uint32_t, Size> at {}, stamp {};
	uint32_t                   now = 0, count = 0;

	void Clear() {
		if (++now == 0) {
			stamp.fill(0);
			now = 1;
		}
		count = 0;
	}
	// True: an entry `same` holds is in the set. Else `index` goes in under `hash`, unless the set is full.
	template <class Same>
	bool Seen(uint64_t hash, uint32_t index, Same&& same, bool& full) {
		full = false;
		for (auto slot = static_cast<uint32_t>(hash) & (Size - 1);; slot = (slot + 1) & (Size - 1)) {
			if (stamp[slot] != now) {
				if (count >= Size / 2) return full = true, false;
				stamp[slot] = now;
				at[slot]    = index;
				++count;
				return false;
			}
			if (same(at[slot])) return true;
		}
	}
};

uint64_t WeaveHash(std::initializer_list<uint64_t> values) {
	uint64_t h = 0x9e3779b97f4a7c15ull;
	for (const auto v: values) {
		h ^= v + 0x9e3779b97f4a7c15ull + (h << 6u) + (h >> 2u);
		h ^= h >> 31u;
		h *= 0xbf58476d1ce4e5b9ull;
	}
	return h ^ (h >> 29u);
}

uint64_t WeavePointer(const void* object) {
	return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(object));
}

// `entry` added to `list` (from `begin`, the strand's part of it) unless an equal one is there.
template <typename T, typename Same>
void WeaveAddOnce(std::vector<T>& list, size_t begin, const T& entry, uint64_t hash, WeaveSeen& seen, Same&& same) {
	bool full = false;
	if (seen.Seen(hash, static_cast<uint32_t>(list.size()), [&](uint32_t k) { return same(list[k], entry); }, full))
		return;
	if (full)
		for (auto k = begin; k < list.size(); ++k)
			if (same(list[k], entry)) return;
	list.push_back(entry);
}

// At a parcel's end, on its worker: what the turn reads of the made draws, made once here rather than by the GPU
// thread. The pages read, sorted by their start and merged (the open's mapping and write-ring tests take them in one
// call each). The pairs, sets and draw states the draws used, sorted and unique (the free log's test). The buffers they
// took, each once (touched at the open). Each strand's lists: its distinct items (pair, draw state, set, and the
// pipeline of a draw that bound one), each with the first of its draws that holds it; its distinct ranges (held V#s,
// held index and argument ranges, slab copies), with their first draw too; its least epochs; its stamps (pairs, sets
// and draw states once each, with the last draw that holds them, whose variant and proof the stamp takes; pipelines in
// the order of their first bind; draw states whose targets were found in place, in the order of their last use). The
// register log's links: each block's next write of the same block, so the skip applies only the last. (With page
// chains, Result::chains: the pages read sorted, the bytes left in their chains, and the pages' ranges merged.)
void WeaveLists(Weave::Result& r) {
	if (r.chains) {
		std::sort(r.chain_pages.begin(), r.chain_pages.end(),
		          [](const auto& x, const auto& y) { return x.page < y.page; });
		for (const auto& entry: r.chain_pages) {
			const uint64_t begin = entry.page << 12u;
			if (!r.pages.empty() && r.pages.back().second == begin)
				r.pages.back().second = begin + 4096u;
			else
				r.pages.emplace_back(begin, begin + 4096u);
		}
	} else {
		std::sort(r.pages.begin(), r.pages.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
		size_t kept = 0;
		for (size_t i = 0; i < r.pages.size(); ++i) {
			if (kept != 0 && r.pages[i].first <= r.pages[kept - 1].second)
				r.pages[kept - 1].second = std::max(r.pages[kept - 1].second, r.pages[i].second);
			else
				r.pages[kept++] = r.pages[i];
		}
		r.pages.resize(kept);
	}
	thread_local WeaveSeen seen;
	const auto             touch_key = [](const Weave::Touch& touch) {
		return std::tuple {touch.handle, touch.buffer, touch.address, touch.size};
	};
	r.objects.clear();
	if ((t_weave_lean & 1u) != 0) {
		// KYTY_WEAVE_LEAN_MAKE bit 1: each object and each touch once by the hash set, then only those sorted. The
		// same lists: the free log's test searches the objects, and the open's touch-once walk takes a buffer's
		// touches side by side.
		uint64_t objects_in = 0;
		seen.Clear();
		for (const auto& made: r.made)
			for (const void* object: {made.pair, made.set, made.state})
				if (object != nullptr) {
					++objects_in;
					WeaveAddOnce(r.objects, 0, object, WeaveHash({WeavePointer(object)}), seen,
					             [](const void* x, const void* y) { return x == y; });
				}
		std::sort(r.objects.begin(), r.objects.end());
		r.touched_unique.clear();
		seen.Clear();
		for (const auto& touch: r.touched)
			WeaveAddOnce(r.touched_unique, 0, touch, WeaveHash({touch.handle, touch.buffer, touch.address, touch.size}),
			             seen, [&](const Weave::Touch& x, const Weave::Touch& y) { return touch_key(x) == touch_key(y); });
		std::sort(r.touched_unique.begin(), r.touched_unique.end(),
		          [&](const auto& x, const auto& y) { return touch_key(x) < touch_key(y); });
		auto& counts = t_weave_lean_counts;
		++counts.lists;
		counts.lists_in += objects_in + r.touched.size();
		counts.lists_out += r.objects.size() + r.touched_unique.size();
	} else {
		for (const auto& made: r.made)
			for (const void* object: {made.pair, made.set, made.state})
				if (object != nullptr) r.objects.push_back(object);
		std::sort(r.objects.begin(), r.objects.end());
		r.objects.erase(std::unique(r.objects.begin(), r.objects.end()), r.objects.end());
		r.touched_unique = r.touched;
		std::sort(r.touched_unique.begin(), r.touched_unique.end(),
		          [&](const auto& x, const auto& y) { return touch_key(x) < touch_key(y); });
		r.touched_unique.erase(std::unique(r.touched_unique.begin(), r.touched_unique.end(),
		                                   [&](const auto& x, const auto& y) { return touch_key(x) == touch_key(y); }),
		                       r.touched_unique.end());
	}

	auto& lists = r.lists;

	const auto same_item = [](const Weave::ListItem& x, const Weave::ListItem& y) {
		return x.pair == y.pair && x.state == y.state && x.set == y.set && x.pipeline == y.pipeline;
	};
	const auto same_range = [](const Weave::ListRange& x, const Weave::ListRange& y) {
		return x.kind == y.kind && x.begin == y.begin && x.end == y.end && x.cpu_epoch == y.cpu_epoch;
	};
	const auto same_object = [](const void* x, const void* y) { return x == y; };

	const auto range_of = [](const auto& list, size_t begin) {
		return Weave::Range {static_cast<uint32_t>(begin), static_cast<uint32_t>(list.size())};
	};
	for (auto& strand: r.strands) {
		const uint32_t first = strand.first_made, last = strand.first_made + strand.count;
		strand.mapping = strand.registration = strand.resolution = UINT64_MAX;
		// Items and ranges, each with the first draw holding it: the draws come in order.
		const auto items_begin = lists.items.size();
		seen.Clear();
		for (auto i = first; i < last; ++i) {
			const auto& made    = r.made[i];
			strand.mapping      = std::min(strand.mapping, made.mapping);
			strand.registration = std::min(strand.registration, made.registration);
			strand.resolution   = std::min(strand.resolution, made.resolution);
			const Weave::ListItem item {.pair     = made.pair,
			                            .state    = made.state,
			                            .set      = made.set,
			                            .pipeline = made.pipeline_handle != 0 ? made.pipeline : nullptr,
			                            .first    = i - first};
			WeaveAddOnce(lists.items, items_begin, item,
			             WeaveHash({WeavePointer(item.pair), WeavePointer(item.state), WeavePointer(item.set),
			                        WeavePointer(item.pipeline)}),
			             seen, same_item);
		}
		strand.items            = range_of(lists.items, items_begin);
		const auto ranges_begin = lists.ranges.size();
		seen.Clear();
		const auto add_range = [&](const Weave::ListRange& range) {
			WeaveAddOnce(lists.ranges, ranges_begin, range,
			             WeaveHash({static_cast<uint64_t>(range.kind), range.begin, range.end, range.cpu_epoch}), seen,
			             same_range);
		};
		for (auto i = first; i < last; ++i) {
			const auto& made = r.made[i];
			for (auto k = made.held_uses.begin; k < made.held_uses.end; ++k) {
				const auto& use = r.held_uses[k];
				add_range({.kind      = Weave::RangeKind::Held,
				           .first     = i - first,
				           .begin     = use.address,
				           .end       = use.address + use.size,
				           .cpu_epoch = use.cpu_epoch});
			}
			for (auto k = made.held_buffers.begin; k < made.held_buffers.end; ++k)
				if (const auto& use = r.held_buffers[k]; use.end > use.begin)
					add_range({.kind      = Weave::RangeKind::HeldBuffer,
					           .first     = i - first,
					           .begin     = use.begin,
					           .end       = use.end,
					           .cpu_epoch = use.cpu_epoch});
			for (auto k = made.ring_uses.begin; k < made.ring_uses.end; ++k) {
				const auto& use = r.ring_uses[k];
				add_range({.kind  = Weave::RangeKind::Ring,
				           .first = i - first,
				           .begin = use.address,
				           .end   = use.address + use.size});
			}
		}
		strand.ranges = range_of(lists.ranges, ranges_begin);
		// Stamps: the draws from the last, so each object's is its last draw's.
		const auto stamps_begin = lists.stamps.size();
		seen.Clear();
		for (auto i = last; i-- > first;) {
			const auto& made = r.made[i];

			const auto add = [&](const Weave::ListItem& stamp, const void* object) {
				WeaveAddOnce(lists.stamps, stamps_begin, stamp, WeaveHash({WeavePointer(object)}), seen, same_item);
			};
			if (made.pair != nullptr) add({.pair = made.pair, .first = i - first}, made.pair);
			if (made.set != nullptr) add({.set = made.set, .first = i - first}, made.set);
			if (made.state != nullptr) add({.state = made.state, .first = i - first}, made.state);
		}
		strand.stamps              = range_of(lists.stamps, stamps_begin);
		const auto pipelines_begin = lists.pipelines.size();
		seen.Clear();
		for (auto i = first; i < last; ++i)
			if (const auto& made = r.made[i]; made.pipeline_handle != 0 && made.pipeline != nullptr)
				WeaveAddOnce(lists.pipelines, pipelines_begin, made.pipeline, WeaveHash({WeavePointer(made.pipeline)}),
				             seen, same_object);
		strand.pipelines = range_of(lists.pipelines, pipelines_begin);
		// (Buffers are touched once a parcel, at its open: no strand lists them.)
		strand.touches          = range_of(lists.touches, lists.touches.size());
		const auto placed_begin = lists.placed.size();
		seen.Clear();
		for (auto i = last; i-- > first;) {
			const auto& made = r.made[i];
			for (auto k = made.placed.end; k-- > made.placed.begin;)
				WeaveAddOnce(lists.placed, placed_begin, r.placed[k], WeaveHash({WeavePointer(r.placed[k])}), seen,
				             same_object);
		}
		std::reverse(lists.placed.begin() + static_cast<std::ptrdiff_t>(placed_begin), lists.placed.end());
		strand.placed = range_of(lists.placed, placed_begin);
		// KYTY_WEAVE_TURN_CUTS bit 4: each draw marked when it is the strand's first of its draw state, and of its (set,
		// draw state); the turn's layouts push on the marks instead of searching what they placed.
		if (r.firsts_marked) {
			thread_local std::vector<const void*>                         states;
			thread_local std::vector<std::pair<const void*, const void*>> sets;
			states.clear();
			seen.Clear();
			for (auto i = first; i < last; ++i) {
				auto& made       = r.made[i];
				made.first_state = false;
				if (made.state == nullptr) continue;
				const auto before = states.size();
				WeaveAddOnce(states, 0, made.state, WeaveHash({WeavePointer(made.state)}), seen, same_object);
				made.first_state = states.size() != before;
			}
			sets.clear();
			seen.Clear();
			for (auto i = first; i < last; ++i) {
				auto& made     = r.made[i];
				made.first_set = false;
				if (made.set == nullptr) continue;
				const auto before = sets.size();
				WeaveAddOnce(sets, 0, std::pair {made.set, made.state},
				             WeaveHash({WeavePointer(made.set), WeavePointer(made.state)}), seen,
				             [](const auto& x, const auto& y) { return x == y; });
				made.first_set = sets.size() != before;
			}
		}
		// KYTY_WEAVE_TURN_LISTS: the strand's draws its turn's layouts loop acts at, by the marks: a first use, or a
		// pass begun.
		const auto events_begin = lists.events.size();
		if (r.turn_listed)
			for (auto i = first; i < last; ++i)
				if (const auto& made = r.made[i]; made.first_state || made.first_set || made.pass_begin)
					lists.events.push_back(i);
		strand.events = range_of(lists.events, events_begin);
	}
	// The register log, when it holds every made draw: each block's next write of the same block id.
	auto& log = r.log;
	if (log.on && log.draws.size() != r.made.size()) log.on = false;
	log.block_next.clear();
	if (log.on) {
		thread_local std::vector<uint32_t> next_of;
		log.block_next.assign(log.block_ids.size(), UINT32_MAX);
		for (size_t k = log.block_ids.size(); k-- > 0;) {
			const auto id = log.block_ids[k];
			if (id >= next_of.size()) next_of.resize(size_t {id} + 1, UINT32_MAX);
			log.block_next[k] = next_of[id];
			next_of[id]       = static_cast<uint32_t>(k);
		}
		for (const auto id: log.block_ids)
			next_of[id] = UINT32_MAX;
	}
}

} // namespace

bool RenderExecutor::WeaveParcelBegin(uint32_t worker, Weave::Parcel& parcel, HW::Context& registers,
                                      HW::UserConfig& user_config, HW::Shader& shaders) {
	if (!g_weave_turn || worker >= g_weave_turn->worker_count || !g_weave_turn->workers[worker].view) return false;
	auto& t        = *g_weave_turn;
	auto& w        = t.workers[worker];
	t_weave_worker = &w;
	if (!parcel.result) parcel.result = std::make_shared<Weave::Result>();
	auto& r = *parcel.result;
	// (The apart buffers the slot's last parcel left unspliced are destroyed here, on the worker, their calls with
	// them. The vectors keep their memory from parcel to parcel.)
	for (auto& strand: r.strands)
		strand.buffer = {};
	r.made.clear();
	r.held_uses.clear();
	r.held_buffers.clear();
	r.ring_uses.clear();
	r.held_words.clear();
	r.touched.clear();
	r.touched_unique.clear();
	r.placed.clear();
	r.proofs.clear();
	r.needs.clear();
	r.stretches.clear();
	r.strands.clear();
	r.lists.items.clear();
	r.lists.ranges.clear();
	r.lists.stamps.clear();
	r.lists.pipelines.clear();
	r.lists.touches.clear();
	r.lists.placed.clear();
	r.lists.events.clear();
	r.log.draws.clear();
	r.log.block_ids.clear();
	r.log.block_bytes.clear();
	r.log.block_next.clear();
	r.log.counts.clear();
	r.log.on = false;
	r.pages.clear();
	// KYTY_WEAVE_PAGE_CHAINS (WeavePageChains), read once a make, before any read: the form of its notes, which its end
	// and the open follow.
	r.chains           = WeavePageChains().load(std::memory_order_relaxed) != 0;
	r.chains_fell_back = false;
	r.chain_pages.clear();
	r.chain_pieces.clear();
	if (r.chains) WeaveHere().ChainsBegin();
	r.objects.clear();
	r.copies_used.clear();
	r.cpu_index_draws.clear();
	r.cpu_index_listed = (Weave::TurnCuts() & 2u) != 0; // (KYTY_WEAVE_TURN_CUTS bit 2: once a make)
	r.firsts_marked    = (Weave::TurnCuts() & 4u) != 0; // (bit 4: the same)
	r.turn_listed      = r.firsts_marked && Weave::TurnLists() != 0; // (KYTY_WEAVE_TURN_LISTS: the same)
	r.contract         = Weave::Contract();                          // (KYTY_WEAVE_CONTRACT: the same)
	r.secondaries      = LocalVulkanRecording::SecondaryPasses();    // (KYTY_WEAVE_SECONDARIES: the same)
	w.master           = &m_context.GetCommandScheduler().GetMasterSemaphore();
	r.spoiled = r.lost = false;
	// The clocks, before the parcel's first read: a host write after it is a later write clock, a moved epoch a later
	// value, an object freed after it a later entry of the free log. The pipelines evicted, before any handle is read.
	auto& textures      = m_context.GetTextureCache();
	auto& begun         = t.begun[parcel.serial % Weave::ParcelSlots];
	r.write_clock       = Scout::WriteClock();
	r.freed_clock       = Weave::FreedClock();
	r.shader_generation = ShaderMapGeneration();
	r.image_start_epoch = textures.StartEpoch();
	r.bda_generation    = BufferCache::BdaTableGeneration();
	r.evictions         = PipelineEvictionCount();
	begun.mapping       = m_context.GetGpuResources().MappingEpoch();
	begun.images        = textures.ImagesEpoch();
	begun.cpu_dirty     = Image::CpuDirtyEpoch();
	begun.after_hole.clear();
	// Its slab (none: every draw that needs a block is a hole, and the parcel is never opened).
	begun.slab    = -1;
	r.slab        = {};
	w.slab_mapped = nullptr;
	w.slab_device = 0;
	w.slab_used   = 0;
	if (w.ring.mapped != nullptr) {
		uint64_t at = 0;
		if (const auto id = w.ring.Take(at); id >= 0) {
			begun.slab    = id;
			r.slab.ring   = static_cast<int32_t>(worker);
			r.slab.offset = at;
			w.slab_mapped = w.ring.mapped + at;
			w.slab_device = w.ring.address + at;
		} else {
			LiveCounters::Add(LiveCounters::WeaveSlabRefused);
			t.slab_starved.store(true, std::memory_order_release); // (KYTY_WEAVE_TURN_CUTS bit 1: reclaim at once)
		}
	}
	w.parcel = &parcel;
	w.result = &r;
	w.begun  = &begun;
	// Its view draws with the worker's registers, in no render pass yet: the turn begins a strand's first.
	w.view->Bind(registers, user_config, shaders);
	w.view->m_rendering    = false;
	w.view->m_render_state = {};
	w.pending              = true;
	w.hole = w.started = w.pass_known = w.pass_opened = false;
	w.holes = w.holes_buffers = w.holes_ring = 0;
	t_weave_keep         = Weave::KeepDirty(); // (KYTY_WEAVE_KEEP_DIRTY: once a parcel)
	t_weave_lean = static_cast<uint32_t>(WeaveLeanMakeSwitch().load(std::memory_order_relaxed)); // (KYTY_WEAVE_LEAN_MAKE)
	t_weave_keep_taken   = 0;
	t_weave_keep_pending = 0;
	++w.forget;
	LocalVulkanRecording::BeginApart();
	w.recording = true;
	return true;
}

// The worker's open strand closed (its buffer kept with it when it holds a made draw) and a new apart buffer begun for
// the next, which starts with nothing bound and in no render pass.
void RenderExecutor::WeaveBreak() {
	auto& w = *t_weave_worker;
	++w.forget;
	w.view->m_rendering    = false;
	w.view->m_render_state = {};
	// (No made draw in it and nothing recorded: the buffer serves the next strand as it is.)
	if (w.recording && w.pending && LocalVulkanRecording::ApartCalls() == 0) return;
	if (w.recording) {
		auto buffer = LocalVulkanRecording::EndApart(!w.pending);
		if (!w.pending) {
			w.result->strands.back().buffer = std::move(buffer);
			if (w.result->secondaries) WeaveSecondary(); // (KYTY_WEAVE_SECONDARIES)
		}
	}
	LocalVulkanRecording::BeginApart();
	w.recording = true;
	w.pending   = true;
}

// KYTY_WEAVE_SECONDARIES: the strand just ended (its buffer kept), when it is one pass, none of its draws tests stencil
// and its first draw's state knows the pass's formats, recorded into a secondary of the worker's: calls [0, its last
// made draw's end), the part the turn splices when it takes the strand whole (from its first draw, last). Any failure
// leaves it to today's replay.
void RenderExecutor::WeaveSecondary() {
	auto&       w      = *t_weave_worker;
	auto&       r      = *w.result;
	const auto& strand = r.strands.back();
	if (!strand.buffer || strand.count == 0 || w.master == nullptr) return;
	const uint32_t first = strand.first_made, last = strand.first_made + strand.count - 1;
	if (last >= r.made.size()) return;
	for (auto i = first; i <= last; ++i) {
		if (r.made[i].pass_begin) { // (a call of it ends and begins a pass: no secondary holds that)
			LiveCounters::Add(LiveCounters::WeaveSecondariesPasses);
			return;
		}
	}
	// (A draw that tests stencil: the strand replays. Executed from a secondary, a draw's stencil writes can be read by
	// later tests otherwise than the same calls replayed inline: a driver's, seen as spots of tiles lit or unlit as the
	// strand goes one way or the other from frame to frame. Readers too, by caution.)
	if (w.strand_stencil) {
		LiveCounters::Add(LiveCounters::WeaveSecondariesStencil);
		return;
	}
	if (!w.strand_inherit.known) {
		LiveCounters::Add(LiveCounters::WeaveSecondariesFormats);
		return;
	}
	const auto  failed  = [] { LiveCounters::Add(LiveCounters::WeaveSecondariesFailed); };
	const auto& inherit = w.strand_inherit;
	auto&       graphics = w.view->GetGraphics();
	if (w.secondaries == nullptr) {
		auto*                     made = new WeaveSecondaryPool;
		vk::CommandPoolCreateInfo create {};
		create.queueFamilyIndex = graphics.queue_family;
		create.flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
		if (graphics.device.createCommandPool(&create, nullptr, &made->pool) != vk::Result::eSuccess) made->pool = nullptr;
		w.secondaries = made;
	}
	auto& pool = *static_cast<WeaveSecondaryPool*>(w.secondaries);
	if (!pool.pool) return failed();
	{
		const auto            gpu = w.master->KnownGpuTick();
		const std::lock_guard lock(pool.mutex);
		for (size_t k = 0; k < pool.back.size();) {
			if (pool.back[k].second <= gpu) {
				pool.free.push_back(pool.back[k].first);
				pool.back[k] = pool.back.back();
				pool.back.pop_back();
			} else {
				++k;
			}
		}
	}
	// Recorded inside a draw scope, so no hold frees anything meanwhile, and counted as a pipeline recording, so
	// EvictIdlePipelines (which takes no hold) destroys none meanwhile, as for a speculation's translation; and only
	// where nothing the strand used can have gone since its first draw began: no pair, set or draw state freed (the free
	// log), no buffer or image slot retired (the slot clock), no pipeline evicted (the count, which EvictIdlePipelines
	// adds to before its flag goes down). Its calls reach the driver here, before the turn proves them.
	const Weave::DrawScope scope(w.index);
	struct Recording {
		Recording() { kyty_local_pipeline_recordings.fetch_add(1, std::memory_order_seq_cst); }
		~Recording() { kyty_local_pipeline_recordings.fetch_sub(1, std::memory_order_seq_cst); }
		Recording(const Recording&)            = delete;
		Recording& operator=(const Recording&) = delete;
	} const recording;
	if (Weave::FreedClock() != w.strand_freed || Weave::SlotClock() != w.strand_slots ||
	    kyty_local_pipelines_evicting.load(std::memory_order_seq_cst) != 0 ||
	    PipelineEvictionCount() != w.strand_evictions) {
		LiveCounters::Add(LiveCounters::WeaveSecondariesMoved);
		return;
	}
	vk::CommandBuffer secondary = nullptr;
	if (!pool.free.empty()) {
		secondary = pool.free.back();
		pool.free.pop_back();
	} else if (pool.made < WeaveSecondaryPool::MaxMade) {
		vk::CommandBufferAllocateInfo allocate {};
		allocate.commandPool        = pool.pool;
		allocate.level              = vk::CommandBufferLevel::eSecondary;
		allocate.commandBufferCount = 1;
		if (graphics.device.allocateCommandBuffers(&allocate, &secondary) != vk::Result::eSuccess) return failed();
		++pool.made;
	} else {
		return failed();
	}
	vk::CommandBufferInheritanceRenderingInfo rendering {};
	// (The pass's flags less the secondary-contents bit: VUID-vkCmdExecuteCommands-flags-06026. The GPU thread's passes
	// begin with both, CommandBuffer::BeginRendering.)
	rendering.flags = vk::RenderingFlags(static_cast<VkRenderingFlags>(VK_RENDERING_CONTENTS_INLINE_BIT_KHR));
	rendering.colorAttachmentCount    = inherit.color_count;
	rendering.pColorAttachmentFormats = inherit.colors.data();
	rendering.depthAttachmentFormat   = inherit.depth;
	rendering.stencilAttachmentFormat = inherit.stencil;
	rendering.rasterizationSamples    = vulkan_sample_count(inherit.samples);
	vk::CommandBufferInheritanceInfo inheritance {};
	inheritance.pNext = &rendering;
	vk::CommandBufferBeginInfo begin {};
	begin.flags            = vk::CommandBufferUsageFlagBits::eRenderPassContinue | vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
	begin.pInheritanceInfo = &inheritance;
	if (secondary.begin(&begin) != vk::Result::eSuccess) {
		pool.free.push_back(secondary);
		return failed();
	}
	const uint64_t end      = r.made[last].commands_end;
	const bool     recorded = LocalVulkanRecording::RecordApartSecondary(*strand.buffer, secondary, end);
	if (secondary.end() != vk::Result::eSuccess || !recorded) {
		pool.free.push_back(secondary);
		return failed();
	}
	LocalVulkanRecording::KeepApartSecondary(*strand.buffer, secondary, end, WeaveSecondaryBack, &pool);
	LiveCounters::Add(LiveCounters::WeaveSecondariesRecorded);
}

// A stretch from draw packet `packet` on: the needs noted from here are its (the last stretch's end where this begins).
void RenderExecutor::WeaveNewStretch(const uint32_t* packet) {
	auto&      w     = *t_weave_worker;
	auto&      r     = *w.result;
	const auto needs = static_cast<uint32_t>(r.needs.size());
	if (!r.stretches.empty()) r.stretches.back().needs.end = needs;
	r.stretches.push_back({.first_packet = packet, .needs = {needs, needs}});
	++w.forget;
}

void RenderExecutor::WeaveStretch(const uint32_t* packet) {
	WeaveNewStretch(packet);
	WeaveBreak();
}

void RenderExecutor::WeaveHole(Weave::Miss miss) {
	auto& w = *t_weave_worker;
	++w.holes;
	Weave::g_holes_by_miss[static_cast<uint32_t>(miss) % Weave::MissKinds].fetch_add(1, std::memory_order_relaxed);
	if (miss == Weave::Miss::Buffers) ++w.holes_buffers;
	if (miss == Weave::Miss::Ring) ++w.holes_ring;
	w.hole    = true;
	w.started = false;
	WeaveBreak();
}

bool RenderExecutor::WeaveDraw(const uint32_t* packet, const uint32_t* packet_end, bool clean,
                               std::span<const uint64_t> commands, uint64_t index_base, uint64_t index_bytes,
                               vk::IndexType index_type, const NativeXprDirectDraw* direct) {
	auto& w   = *t_weave_worker;
	auto& r   = *w.result;
	w.started = false;
	if (r.stretches.empty()) WeaveNewStretch(packet);
	// (As NativeXprTry's callers: a draw of GPU-read arguments names them, a direct draw names none, a run is at most
	// 64 draws, an indexed draw has indices.)
	const bool indexed = direct == nullptr || direct->indexed;
	if (kyty_local_table_xpr_mode.load(std::memory_order_relaxed) == 0 || w.view->IsInvalid() ||
	    (direct == nullptr || direct->indirect ? commands.empty() : !commands.empty()) || commands.size() > 64 ||
	    (indexed && (index_base == 0 || index_bytes == 0))) {
		WeaveHole(Weave::Miss::Packet);
		return false;
	}
	// (No hold of the GPU thread's from here to the draw's end: what it reads of the shared caches holds still. A draw
	// that fails leaves it before its hole, whose strand's end may record a secondary under a scope of its own.)
	std::optional<Weave::DrawScope> scope(std::in_place, w.index);
	// (KYTY_WEAVE_SECONDARIES: the pipelines evicted before this draw reads a handle, for a strand it begins.)
	const uint64_t evictions = w.pending ? PipelineEvictionCount() : 0;
	// The epochs as the draw begins, before any of its reads: what it read is proven from them.
	const uint64_t mapping      = m_context.GetGpuResources().MappingEpoch();
	const uint64_t registration = m_context.GetBufferCache().RegistrationEpoch();
	const uint64_t resolution   = m_context.GetTextureCache().ResolutionEpoch();
	const auto     size_of      = [](const auto& vector) { return static_cast<uint32_t>(vector.size()); };
	const uint32_t held_uses = size_of(r.held_uses), held_buffers = size_of(r.held_buffers),
	               ring_uses = size_of(r.ring_uses), held_words = size_of(r.held_words), touched = size_of(r.touched),
	               placed = size_of(r.placed), proofs = size_of(r.proofs), needs = size_of(r.needs),
	               cpu_index_draws = size_of(r.cpu_index_draws);
	w.draw_packet = packet;
	w.miss        = Weave::Miss::Other;
	w.pass_opened = false;
	// (KYTY_WEAVE_CONTRACT: a draw that begins a strand begins its image ranges afresh.)
	if (w.pending) WeaveHere().ContractBegin(r.contract);
	const uint32_t keep_taken = t_weave_keep_taken, keep_pending = t_weave_keep_pending;
	{
		auto& made          = r.made.emplace_back();
		made.packet         = packet;
		made.packet_end     = packet_end;
		made.commands_begin = static_cast<uint32_t>(LocalVulkanRecording::ApartCalls());
		made.mapping        = mapping;
		made.registration   = registration;
		made.resolution     = resolution;
	}
	if (WeaveTableDraw(*w.view, commands, index_base, index_bytes, index_type, direct, clean) != TableResult::Drawn) {
		// (Its notes go: no turn reads them. What it read stays in the pages: a later draw may take what it cached.)
		r.made.pop_back();
		r.held_uses.resize(held_uses);
		r.held_buffers.resize(held_buffers);
		r.ring_uses.resize(ring_uses);
		r.held_words.resize(held_words);
		r.touched.resize(touched);
		r.placed.resize(placed);
		r.proofs.resize(proofs);
		r.needs.resize(needs);
		r.cpu_index_draws.resize(cpu_index_draws);
		t_weave_keep_taken   = keep_taken;
		t_weave_keep_pending = keep_pending;
		scope.reset();
		WeaveHole(w.miss);
		return false;
	}
	const auto index  = static_cast<uint32_t>(r.made.size() - 1);
	auto&      made   = r.made.back();
	made.commands_end = static_cast<uint32_t>(LocalVulkanRecording::ApartCalls());
	made.pass_begin   = w.pass_opened;
	made.held_uses    = {held_uses, size_of(r.held_uses)};
	made.held_buffers = {held_buffers, size_of(r.held_buffers)};
	made.ring_uses    = {ring_uses, size_of(r.ring_uses)};
	made.held_words   = {held_words, size_of(r.held_words)};
	made.touched      = {touched, size_of(r.touched)};
	made.placed       = {placed, size_of(r.placed)};
	made.proofs       = {proofs, size_of(r.proofs)};
	if (r.secondaries) { // (KYTY_WEAVE_SECONDARIES: the strand's facts, read while this draw's scope holds)
		const auto* drawn = static_cast<const NativeXprDrawState*>(made.state);
		if (w.pending) {
			w.strand_inherit = {};
			if (drawn != nullptr)
				w.strand_inherit = {.colors      = drawn->inherit.colors,
				                    .depth       = drawn->inherit.depth,
				                    .stencil     = drawn->inherit.stencil,
				                    .color_count = drawn->inherit.color_count,
				                    .samples     = drawn->inherit.samples,
				                    .known       = drawn->inherit.known};
			w.strand_stencil   = false;
			w.strand_freed     = Weave::FreedClock();
			w.strand_slots     = scope->Seen();
			w.strand_evictions = evictions;
		}
		if (drawn != nullptr && drawn->resolved.stencil) w.strand_stencil = true;
	}
	if (w.pending) {
		auto& strand      = r.strands.emplace_back();
		strand.first_made = index;
		strand.stretch    = static_cast<uint32_t>(r.stretches.size() - 1);
		strand.log_first  = index;
		strand.contract   = WeaveHere().contract_on; // (as its first draw left it)
		if (strand.contract) LiveCounters::Add(LiveCounters::WeaveContractStrands);
		static_cast<WeaveTurn::Begun*>(w.begun)->after_hole.push_back(w.hole ? 1 : 0);
		w.pending = w.hole = false;
		w.started          = true;
	}
	made.strand = static_cast<uint32_t>(r.strands.size() - 1);
	++r.strands.back().count;
	return true;
}

Weave::Registers* RenderExecutor::WeaveStrandStart() noexcept {
	auto& w = *t_weave_worker;
	return w.started ? &w.result->strands.back().start : nullptr;
}

void RenderExecutor::WeaveSpoil() noexcept {
	if (!t_weave_worker->result->spoiled) Weave::g_spoiled.fetch_add(1, std::memory_order_relaxed);
	t_weave_worker->result->spoiled = true;
}

uint32_t RenderExecutor::WeaveMadeCount() const noexcept {
	return static_cast<uint32_t>(t_weave_worker->result->made.size());
}

#if !defined(_WIN32)
void RenderExecutor::WeaveNoteRead(uint64_t address, uint64_t bytes) {
	WeaveHere().NoteRange(*t_weave_worker->result, address, bytes);
}
#endif

void RenderExecutor::WeaveParcelEnd() {
	auto& w = *t_weave_worker;
	auto& r = *w.result;
	if (!r.stretches.empty()) r.stretches.back().needs.end = static_cast<uint32_t>(r.needs.size());
	if (w.recording) {
		auto buffer = LocalVulkanRecording::EndApart(!w.pending);
		if (!w.pending) {
			r.strands.back().buffer = std::move(buffer);
			if (r.secondaries) WeaveSecondary(); // (KYTY_WEAVE_SECONDARIES)
		}
		w.recording = false;
	}
	if (auto& begun = *static_cast<WeaveTurn::Begun*>(w.begun); begun.slab >= 0) {
		w.ring.Keep(begun.slab, w.slab_used);
		r.slab.used = w.slab_used;
	}
	WeaveLists(r);
	if (w.holes != 0) LiveCounters::Add(LiveCounters::WeaveHoles, w.holes);
	if (w.holes_buffers != 0) LiveCounters::Add(LiveCounters::WeaveHolesBuffers, w.holes_buffers);
	if (w.holes_ring != 0) LiveCounters::Add(LiveCounters::WeaveHolesRing, w.holes_ring);
	if (t_weave_keep_taken != 0) LiveCounters::Add(LiveCounters::WeaveKeepTaken, t_weave_keep_taken);
	if (t_weave_keep_pending != 0) LiveCounters::Add(LiveCounters::WeaveKeepPending, t_weave_keep_pending);
	t_weave_keep_taken = t_weave_keep_pending = 0;
	if (auto& counts = t_weave_lean_counts; counts.lists != 0 || counts.keys != 0) { // (KYTY_WEAVE_LEAN_MAKE)
		if (counts.lists != 0) {
			LiveCounters::Add(LiveCounters::WeaveLeanLists, counts.lists);
			LiveCounters::Add(LiveCounters::WeaveLeanListsIn, counts.lists_in);
			LiveCounters::Add(LiveCounters::WeaveLeanListsOut, counts.lists_out);
		}
		if (counts.keys != 0) {
			LiveCounters::Add(LiveCounters::WeaveLeanKeys, counts.keys);
			LiveCounters::Add(LiveCounters::WeaveLeanKeysKept, counts.keys_kept);
		}
		if (counts.keys_verified != 0) {
			LiveCounters::Add(LiveCounters::WeaveLeanKeysVerified, counts.keys_verified);
			LiveCounters::Add(LiveCounters::WeaveLeanKeyMismatches, counts.key_mismatches);
		}
		counts = {};
	}
	w.parcel = nullptr;
	w.result = nullptr;
	w.begun  = nullptr;
}

// --- What the table path's worker instantiation asks of its worker ---

Weave::Parcel& RenderExecutor::WeaveParcel() noexcept {
	return *t_weave_worker->parcel;
}

void RenderExecutor::WeaveMiss(Weave::Miss miss) noexcept {
	t_weave_worker->miss = miss;
}

std::pair<uint8_t*, vk::DeviceAddress> RenderExecutor::WeaveSlabTake(uint64_t size, uint64_t alignment) noexcept {
	auto& w = *t_weave_worker;
	if (w.slab_mapped == nullptr || size == 0) return {nullptr, 0};
	const uint64_t align = std::max<uint64_t>(alignment, 1);
	const uint64_t at    = (w.slab_used + align - 1) / align * align;
	if (at > Weave::SlabBytes || size > Weave::SlabBytes - at) return {nullptr, 0};
	w.slab_used = at + size;
	return {w.slab_mapped + at, w.slab_device + at};
}

uint64_t RenderExecutor::WeaveParcelSerial() noexcept {
	return t_weave_worker->parcel->serial;
}

uint64_t RenderExecutor::WeaveForgetCount() noexcept {
	return t_weave_worker->forget;
}

// First in the worker's TableDraw, before its evaluation, so that what the draw notes goes with its pass. A pass other
// than the last draw's begins a stretch at this draw: its needs are the GPU thread's to do before that pass. Inside an
// open strand the strand goes on into the new pass: its buffer ends the one and begins the other, so that a run of
// passes between two holes is spliced at once (the turn ends a part before a later pass it must prepare, and the next
// part begins there, after these calls). A strand's first pass is noted only: the turn begins it. (Inside a strand a
// stretch begins exactly where its buffer changes pass, as BeginRendering compares passes: the turn finds a later
// pass's needs only there.)
void RenderExecutor::WeavePass(CommandBuffer& view, const RenderState& rendering) {
	auto&      w     = *t_weave_worker;
	const bool other = w.pass_known && !(w.pass == rendering);
	w.pass           = rendering;
	w.pass_known     = true;
	if (w.pending) {
		if (other) WeaveNewStretch(w.draw_packet);
		view.AdoptRendering(rendering);
		return;
	}
	if (view.RenderingWith(rendering)) return;
	WeaveNewStretch(w.draw_packet);
	view.PassChange(rendering);
	view.AdoptRendering(rendering);
	w.pass_opened                        = true;
	w.result->made.back().commands_begin = static_cast<uint32_t>(LocalVulkanRecording::ApartCalls());
	++w.forget;
}
