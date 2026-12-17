#include <random>
#include <thread>
static std::atomic<uint8_t> g_alive[1 << 20];
int main(int argc, char** argv) {
	const uint64_t ops = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	Weave::g_active.store(true);
	std::mt19937_64 r(1);
	uint64_t found = 0, missed = 0, diffs = 0, lost = 0;
	{ // Fase A: un hilo, frente a la seleccion de la base
		Cache c; (void)c.WeaveSlotInsert(0, 16, 0, false, false, false); // NULL_BUFFER_ID
		for (uint64_t i = 0; i < ops; ++i) {
			if (i % 4096 == 0) { // estado nuevo
				c.~Cache(); new (&c) Cache(); (void)c.WeaveSlotInsert(0, 16, 0, false, false, false);
				for (auto& m : c.m_memory_tracker.m_regions) { delete m.load(); m.store((r() & 7) ? new RegionManager : nullptr); }
				for (int b = 0; b < 24; ++b) {
					const uint64_t a = 0x1000 * (1 + r() % 2000), s = 0x1000 * (1 + r() % 16);
					const auto id = c.WeaveSlotInsert(a, s, ++c.next_gen, (r() & 15) == 0, (r() & 15) == 0, (r() & 15) == 0);
					if (r() & 7) c.ChangeRegister(id, true);
				}
				TexOffload::g_lo = (r() & 3) == 0 ? 0x1000 * (r() % 2000) : 0; g_zone = (r() & 7) == 0;
			}
			if ((r() & 7) == 0) if (auto* m = c.m_memory_tracker.m_regions[r() % 32].load()) (((r() & 1) ? m->cpu : m->gpu)[r() % 64]).store((r() & 1) != 0);
			const uint64_t v = 0x1000 * (r() % 2100) + (r() % 0x1000), s = 1 + r() % 0x6000;
			const bool w = (r() & 15) == 0, t = (r() & 15) == 0;
			const BufferId hint = (r() & 3) == 0 ? BufferId {static_cast<uint32_t>(r() % 26), 1 + static_cast<uint32_t>(r() % 2)} : BufferId {};
			Cache::WeaveBufferMiss miss {};
			const auto [b, off] = c.ObtainBufferNoCreate(v, s, w, t, hint, miss);
			c.created.clear();
			const bool valid = GuestRange {v, s}.Valid();
			const BufferId base = valid ? c.BaseSelect(v, s, hint) : BufferId {};
			const bool made = !c.created.empty();
			bool tracked = false; const bool dirty = valid && c.m_memory_tracker.IsRegionModifiedNoCreate(v, s, tracked);
			if (b != nullptr) {
				++found;
				const auto* bb = c.m_slot_buffers.try_get(base);
				if (made || bb != b || off != v - bb->addr || dirty || w || t || TexOffload::Overlaps(v, s) || b->lazy_resident || b->sparse || b->shared) ++diffs;
			} else {
				++missed;
				const auto* bb = c.m_slot_buffers.try_get(base);
				const bool hint_used = !c.IsBufferInvalid(hint) && c.m_slot_buffers[hint].IsInBounds(v, s);
				if (valid && v != 0 && !made && bb != nullptr && !dirty && !w && !t && !TexOffload::Overlaps(v, s) && !(g_zone && !hint_used) &&
				    !bb->lazy_resident && !bb->sparse && !bb->shared && base != NULL_BUFFER_ID) ++lost;
			}
		}
		std::printf("fase A: %llu consultas, encontradas %llu, fallos %llu, DIFERENCIAS %llu, perdidas %llu\n", (unsigned long long)ops,
		            (unsigned long long)found, (unsigned long long)missed, (unsigned long long)diffs, (unsigned long long)lost);
	}
	// Fase B: 8 workers en DrawScope; el hilo GPU crea/registra/quita/borra; el juego ensucia regiones y libera memoria.
	Cache c; (void)c.WeaveSlotInsert(0, 16, 0, false, false, false);
	for (auto& m : c.m_memory_tracker.m_regions) m.store(new RegionManager);
	std::atomic<bool> stop {false}; std::atomic<uint64_t> looks {0}, bad {0}, got {0};
	std::vector<std::thread> ws;
	for (uint32_t w = 0; w < 8; ++w) ws.emplace_back([&, w] {
		Weave::t_thread = Weave::Thread::Worker; std::mt19937_64 rr(50 + w);
		while (!stop.load(std::memory_order_relaxed)) {
			const Weave::DrawScope scope(w);
			const uint64_t v = 0x1000 * (1 + rr() % 600), s = 1 + rr() % 0x2000;
			Cache::WeaveBufferMiss miss {};
			const auto [b, off] = c.ObtainBufferNoCreate(v, s, false, false, BufferId {}, miss);
			if (b != nullptr) { got.fetch_add(1, std::memory_order_relaxed); if (!b->IsInBounds(v, s) || off != v - b->addr || g_alive[b->gen].load(std::memory_order_relaxed) != 1) bad.fetch_add(1); }
			looks.fetch_add(1, std::memory_order_relaxed);
		}
	});
	std::thread game([&] { std::mt19937_64 g(3); std::vector<std::vector<uint8_t>> heap;
		while (!stop.load(std::memory_order_relaxed)) { auto* m = c.m_memory_tracker.m_regions[g() % 16].load(); m->cpu[g() % 64].store((g() & 3) == 0, std::memory_order_relaxed);
			heap.emplace_back(1 + g() % 4096); if (heap.size() > 32) heap.erase(heap.begin()); std::this_thread::yield(); } });
	std::vector<BufferId> live; const uint64_t gpu_ops = ops / 10;
	for (uint64_t i = 0; i < gpu_ops; ++i) {
		if (live.size() < 64 || (r() & 1)) {
			const uint64_t a = 0x1000 * (1 + r() % 600), s = 0x1000 * (1 + r() % 8);
			const uint32_t gen = ++c.next_gen % (1 << 20); g_alive[gen].store(1);
			const auto id = c.WeaveSlotInsert(a, s, gen, false, false, false);
			c.ChangeRegister(id, true); live.push_back(id);
		} else {
			const auto k = r() % live.size(); const auto id = live[k]; live[k] = live.back(); live.pop_back();
			c.ChangeRegister(id, false);
			const uint32_t gen = c.m_slot_buffers[id].gen;
			c.WeaveSlotErase(id); // con los workers fuera: ninguno tiene ya este bufer
			g_alive[gen].store(0);
		}
	}
	stop = true; for (auto& t : ws) t.join(); game.join();
	std::printf("fase B: %llu busquedas de 8 workers (%llu con bufer) con %llu altas/bajas del hilo GPU y el juego ensuciando y liberando: %llu buferes muertos o fuera de rango\n",
	            (unsigned long long)looks.load(), (unsigned long long)got.load(), (unsigned long long)gpu_ops, (unsigned long long)bad.load());
	return diffs == 0 && lost == 0 && bad == 0 ? 0 : 1;
}
