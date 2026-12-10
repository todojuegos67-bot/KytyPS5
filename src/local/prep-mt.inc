// (prep-mt, KYTY_PREP_MT) Included by renderDraw.cpp after table-xpr.inc: the worker's evaluation of a draw's tables and the
// render thread's use of it (src/local/prep-mt.h has the why and the how).

namespace {
// The worker's own proofs of mapped 16 KiB pages (TableEvaluate's table.mapped), dropped when the mapping epoch moves.
struct PrepMapped {
	std::array<uint64_t, 256> pages;
	uint64_t                  epoch = UINT64_MAX;
};
thread_local PrepMapped t_prep_mapped;

[[nodiscard]] inline bool PrepGranuleClear(const std::atomic<uint64_t>* granules, uint64_t address) noexcept {
	if (address >= TRACKER_ADDRESS_SIZE) return false;
	const auto granule = address >> PageManager::READ_GRANULE_BITS;
	return ((granules[granule / 64u].load(std::memory_order_acquire) >> (granule % 64u)) & 1u) == 0;
}
} // namespace

void RenderExecutor::PrepEvaluate(RenderExecutor& owner, const HW::Shader& sh, const uint32_t* packet, PrepMt::Worker& worker) {
	using namespace PrepMt;
	const uint64_t t0      = NowNs();
	struct EvalTime {
		uint64_t t0;
		~EvalTime() { WAdd(WEvalNs, NowNs() - t0); }
	} eval_time {t0};
	// A slot for this packet (a refusal too: the render counts it apart from "not ready").
	const auto refuse = [&](WCount why) {
		WAdd(why);
		uint32_t* pool = nullptr;
		Slot*     slot = worker.NewSlot(0, pool);
		if (slot == nullptr) return;
		*slot        = Slot {};
		slot->packet = packet;
		worker.Publish(slot, 0);
	};
	const auto& vs = sh.GetVs();
	if (vs.es_regs.data_addr == 0 || vs.ls_regs.data_addr != 0 || vs.hs_regs.data_addr != 0) return refuse(WNoPair);
	const std::array<uint64_t, 3> pair_key {vs.es_regs.data_addr, sh.GetPs().ps_regs.data_addr,
	                                        static_cast<uint32_t>(vs.start_instance_user_sgpr)};
	const auto pair_hash = XXH3_64bits(pair_key.data(), sizeof(pair_key));
	// The owner's catalog, read shared (its writes are exclusive: CatalogWrite); held while the pair is read.
	std::shared_lock<CatalogMutex> read(owner.m_catalog_mutex);
	auto* table = owner.m_table_xpr.get();
	if (table == nullptr) return refuse(WNoPair);
	const auto found = table->pairs.find(pair_hash);
	if (found == table->pairs.end()) return refuse(WNoPair);
	const TablePair& pair = found->second;
	if (pair.vs != pair_key[0] || pair.ps != pair_key[1] || pair.start_instance != vs.start_instance_user_sgpr ||
	    pair.refused || pair.respecialize || pair.programs[0] == nullptr || pair.generation[0] != ShaderMapGeneration())
		return refuse(WPairState);
	const uint32_t stages = pair.programs[1] != nullptr ? 2u : 1u;
	const std::array<std::span<const uint32_t>, 2> user_data {std::span<const uint32_t> {vs.gs_user_sgpr.value},
	                                                          std::span<const uint32_t> {sh.GetPs().ps_user_sgpr.value}};
	uint32_t need = 0;
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program = *pair.programs[st];
		const auto& form    = pair.packed[st];
		// (TableEvaluate's flat form only, as the light path reads it; no address probes: those enumerate through the
		// materialization readers.)
		if (!form.valid || form.runs.size() != pair.runs[st].size() || user_data[st].size() < form.user_words ||
		    !program.table_plan.indirect.empty())
			return refuse(WNotFlat);
		need += program.table_plan.BlockDwords() + static_cast<uint32_t>(form.image_words.size()) +
		        static_cast<uint32_t>(form.image_counts.size());
	}
	uint32_t* pool = nullptr;
	Slot*     slot = worker.NewSlot(need, pool);
	if (slot == nullptr) return WAdd(WFull);
	auto& resources = owner.m_context.GetGpuResources();
	*slot               = Slot {};
	slot->packet        = packet;
	slot->pair          = &pair;
	slot->stages        = stages;
	slot->catalog_epoch = table->epoch;
	slot->mapping_epoch = resources.MappingEpoch();
	// (Before any read: a write noted after this sequence invalidates what is read below.)
	slot->seq = std::max(PrepMtNotas::g_seq.load(std::memory_order_acquire), uint64_t {0});
	for (uint32_t st = 0; st < stages; ++st) std::copy_n(user_data[st].data(), UdWords, slot->ud[st]);
	const auto* granules = resources.ReadGranules();
	auto&       mapped   = t_prep_mapped;
	if (mapped.epoch != slot->mapping_epoch) {
		mapped.pages.fill(UINT64_MAX);
		mapped.epoch = slot->mapping_epoch;
	}
	const auto note_page = [&](uint64_t page) {
		for (uint32_t i = 0; i < slot->npages; ++i)
			if (slot->pages[i] == page) return true;
		if (slot->npages >= MaxPages) return false;
		slot->pages[slot->npages++] = page;
		return true;
	};
	uint32_t* at = pool;
	std::vector<uint32_t> lod; // (few: one per sampled image with LOD statistics)
	lod.reserve(8);
	uint32_t words_n = 0;
	// Words first in the pool after the blocks: laid out as blocks[0], blocks[1], words, lod.
	std::array<uint32_t*, 2> blocks {};
	for (uint32_t st = 0; st < stages; ++st) {
		const auto n          = pair.programs[st]->table_plan.BlockDwords();
		blocks[st]            = at;
		slot->block_off[st]   = worker.PoolAt(at);
		slot->block_n[st]     = n;
		std::fill_n(at, n, 0u);
		at += n;
	}
	uint32_t* words = at;
	slot->words_off = worker.PoolAt(words);
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program = *pair.programs[st];
		const auto& form    = pair.packed[st];
		auto*       slots   = blocks[st];
		const std::array<const uint32_t*, 3> bases {user_data[st].data(), slots, form.constants.data()};
		const auto get = [&](uint16_t operand) { return bases[operand >> 14u][operand & 0x3fffu]; };
		uint32_t   begin = 0;
		for (const auto end: form.level_ends) {
			std::array<uint64_t, 64> addresses;
			if (end - begin > addresses.size()) return refuse(WNotFlat), void();
			for (auto i = begin; i < end; ++i) {
				const auto& run     = form.runs[i];
				const bool  bounded = run.records != TablePair::PackedRun::NotBounded;
				const auto  low = get(run.address[0]), high = get(run.address[1]), offset = get(run.address[2]);
				if (bounded) {
					const auto records = get(run.records);
					const auto stride  = (static_cast<uint32_t>(high) >> 16u) & 0x3fffu;
					const auto size    = stride == 0 ? uint64_t {records} : uint64_t {stride} * records;
					// (TableEvaluate fails here: the render does too, the normal path takes the draw.)
					if (run.immediate < 0 || static_cast<uint64_t>(run.immediate) + run.count * 4ull > size)
						return refuse(WUnmapped), void();
				}
				const auto address = ((uint64_t {low} | uint64_t {high} << 32u) & 0x0000fffffffffffcull) + (offset & ~3u) +
				                     static_cast<uint64_t>(int64_t {run.immediate});
				for (auto page = address >> 14u; page <= (address + run.count * 4ull - 1) >> 14u; ++page) {
					auto& seen = mapped.pages[page & 255u];
					if (seen == page) continue;
					if (!Libs::LibKernel::Memory::IsFullyMapped(page << 14u, 16384)) return refuse(WUnmapped), void();
					seen = page;
				}
				// (The render reads a run directly only within one 4 KiB page without read watchers: NativeXprReader.)
				const uint64_t last = address + run.count * 4ull - 1;
				if ((address >> 12u) != (last >> 12u) || !PrepGranuleClear(granules, address))
					return refuse(WWatched), void();
				if (!note_page(address >> 12u)) return refuse(WManyPages), void();
				addresses[i - begin] = address;
			}
			for (auto i = begin; i < end; ++i) {
				const auto* from = reinterpret_cast<const uint32_t*>(addresses[i - begin]);
				auto*       to   = slots + form.runs[i].first;
				for (uint32_t w = 0; w < form.runs[i].count; ++w) to[w] = from[w];
			}
			begin = end;
		}
		// The images' and samplers' words, as TableEvaluate's flat form appends them.
		auto*  out = words + words_n;
		size_t pos = 0;
		for (size_t i = 0; i < form.image_counts.size(); ++i) {
			std::array<uint32_t, 8> image {};
			const uint32_t          count = form.image_counts[i];
			for (uint32_t w = 0; w < count; ++w) {
				image[w]     = get(form.image_words[pos + w]);
				out[pos + w] = image[w] & ~NativeXprLodStatsMask[w];
			}
			pos += count;
			if (i < program.bindings.lod_stats_count) {
				ShaderTextureResource desc;
				std::memcpy(&desc, image.data(), sizeof(desc));
				lod.push_back(desc.MipStatsCntEn() ? (0x80000000u | desc.MipStatsCntId() | (uint32_t(desc.BaseLevel()) << 8u) |
				                                      (uint32_t(desc.MinLodWarn5()) << 12u))
				                                   : 0u);
			}
		}
		for (; pos < form.image_words.size(); ++pos) out[pos] = get(form.image_words[pos]);
		words_n += static_cast<uint32_t>(form.image_words.size());
	}
	slot->words_n = words_n;
	auto* lod_at  = words + words_n;
	if (lod.size() > need - static_cast<uint32_t>(lod_at - pool)) return refuse(WFull);
	std::copy(lod.begin(), lod.end(), lod_at);
	slot->lod_off = worker.PoolAt(lod_at);
	slot->lod_n   = static_cast<uint32_t>(lod.size());
	worker.Publish(slot, static_cast<uint32_t>(lod_at + lod.size() - pool));
	WAdd(WPrepared);
}

int RenderExecutor::PrepTry(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) {
	using namespace PrepMt;
	auto* worker = g_worker;
	if (worker == nullptr || !worker->Active() || !g_window_b || t_packet == nullptr || Role() != 0 ||
	    Spec::Current() != nullptr || TrustedDepth::t_capture.on || PortR::Verifying() || SyncStats::ReadProbe() ||
	    Techo::On() || MedirLotes::Track() || RenderDesglose::t_memo_dispatch)
		return -1;
	const uint64_t t0 = NowNs();
	struct ConsumeTime {
		uint64_t t0;
		~ConsumeTime() { g_r.c[RConsumeNs] += NowNs() - t0; }
	} consume_time {t0};
	auto&      r      = g_r.c;
	const auto stages = pair.programs[1] != nullptr ? 2u : 1u;
	++r[RDraws];
	const Slot* slot = worker->Find(t_packet);
	t_packet         = nullptr; // (one use: a later table draw without its own packet finds nothing)
	if (slot == nullptr) return ++r[RNotReady], -1;
	if (slot->pair == nullptr) return ++r[RRefused], -1;
	auto& table = OwnTable();
	if (slot->pair != &pair || slot->stages != stages) return ++r[RInvPair], -1;
	auto& resources = m_context.GetGpuResources();
	if (slot->catalog_epoch != table.epoch || slot->mapping_epoch != resources.MappingEpoch()) return ++r[RInvEpoch], -1;
	for (uint32_t st = 0; st < stages; ++st)
		if (user_data[st].size() < UdWords || std::memcmp(slot->ud[st], user_data[st].data(), UdWords * 4u) != 0)
			return ++r[RInvUd], -1;
	// Nothing the emulator wrote since the worker read (prep-mt-notas.h), and the pages still read directly.
	if (PrepMtNotas::g_big_seq.load(std::memory_order_acquire) > slot->seq) return ++r[RInvWrite], -1;
	const auto* granules = resources.ReadGranules();
	for (uint32_t i = 0; i < slot->npages; ++i) {
		if (PrepMtNotas::g_page_seq[PrepMtNotas::PageSlot(slot->pages[i])].load(std::memory_order_acquire) > slot->seq)
			return ++r[RInvWrite], -1;
		if (!PrepGranuleClear(granules, slot->pages[i] << 12u)) return ++r[RInvWatched], -1;
	}
	const uint32_t* pool = worker->Pool();
	// (KYTY_PREP_VERIFICA) 1 of 4: the serial evaluation is used, and compared with the worker's.
	static uint32_t verify_turn = 0;
	if (g_verify && (++verify_turn & 3u) == 0) {
		const bool evaluated = TableEvaluate(pair, user_data);
		++r[RVerified];
		bool        same = evaluated;
		const char* what = evaluated ? nullptr : "la evaluacion en serie fallo";
		uint32_t    at = 0, want = 0, got = 0, st_diff = 0;
		for (uint32_t st = 0; same && st < stages; ++st) {
			const auto& block = table.blocks[st];
			for (const auto& run: pair.packed[st].runs) {
				for (uint32_t w = 0; same && w < run.count; ++w) {
					const auto index = run.first + w;
					if (index >= block.size() || index >= slot->block_n[st] ||
					    block[index] != pool[slot->block_off[st] + index]) {
						same = false, what = "slot", st_diff = st, at = index;
						want = index < block.size() ? block[index] : 0;
						got  = index < slot->block_n[st] ? pool[slot->block_off[st] + index] : 0;
					}
				}
				if (!same) break;
			}
		}
		if (same && (table.words.size() != slot->words_n ||
		             !std::equal(table.words.begin(), table.words.end(), pool + slot->words_off))) {
			same = false, what = "words";
			for (at = 0; at < std::min<size_t>(table.words.size(), slot->words_n); ++at)
				if (table.words[at] != pool[slot->words_off + at]) break;
			want = at < table.words.size() ? table.words[at] : 0;
			got  = at < slot->words_n ? pool[slot->words_off + at] : 0;
		}
		if (same && (table.lod_stats.size() != slot->lod_n ||
		             !std::equal(table.lod_stats.begin(), table.lod_stats.end(), pool + slot->lod_off)))
			same = false, what = "lod_stats";
		if (!same) {
			static uint32_t printed = 0;
			++r[RVerifyDiff];
			if (printed < 32) {
				++printed;
				std::printf("[prep-mt] VERIFICA diferencia: vs %016llx ps %016llx stage %u %s en %u: serie %08x trabajador "
				            "%08x (paginas %u, seq %llu -> %llu)\n",
				            static_cast<unsigned long long>(pair.vs), static_cast<unsigned long long>(pair.ps), st_diff,
				            what, at, want, got, slot->npages, static_cast<unsigned long long>(slot->seq),
				            static_cast<unsigned long long>(PrepMtNotas::g_seq.load(std::memory_order_relaxed)));
				std::fflush(stdout);
			}
		}
		return evaluated ? 1 : 0;
	}
	// Served: what TableEvaluate leaves (the slots its runs read; the others keep what they held, as there).
	for (uint32_t st = 0; st < stages; ++st) {
		auto& block = table.blocks[st];
		block.resize(pair.programs[st]->table_plan.BlockDwords());
		const uint32_t* from = pool + slot->block_off[st];
		for (const auto& run: pair.packed[st].runs)
			std::copy_n(from + run.first, run.count, block.data() + run.first);
		table.indirect[st].clear();
	}
	table.words.assign(pool + slot->words_off, pool + slot->words_off + slot->words_n);
	table.lod_stats.assign(pool + slot->lod_off, pool + slot->lod_off + slot->lod_n);
	++r[RServed];
	return 1;
}
