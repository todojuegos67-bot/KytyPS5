#include <random>
#include <thread>
static ImageDesc RandomDesc(std::mt19937_64& r, const Cache& c) {
	ImageDesc d;
	if (!c.m_slot_images.v.empty() && (r() & 3) != 0) { // casi siempre sobre una imagen que existe
		const auto& im = c.m_slot_images.v[1 + r() % (c.m_slot_images.v.size() - 1)];
		d.info = im.info;
		d.info.metadata = {};
	}
	else d.info.data = {(r() % 64) * 0x1000, (r() % 4) * 0x1000};
	d.type = static_cast<BindingType>(r() % 8 < 6 ? 0 : r() % 4);
	const vk::Format f[] = {vk::Format::eRGBA8, vk::Format::eRG16, vk::Format::eR8Unorm, vk::Format::eS8Uint, vk::Format::eR32};
	if ((r() & 3) == 0) d.info.pixel_format = f[r() % 5];
	d.view_info.format = (r() & 7) == 0 ? f[r() % 5] : d.info.pixel_format;
	if ((r() & 7) == 0) d.info.resources.levels = 1 + r() % 3;
	if ((r() & 15) == 0) d.info.metadata.kind = static_cast<ImageMetadataKind>(r() % 4);
	if ((r() & 15) == 0) d.info.tag ^= 1;
	return d;
}
static void Fill(std::mt19937_64& r, Cache& c, uint32_t n) {
	c.m_slot_images.v.assign(n + 1, Image {}); c.m_slot_images.gens.assign(n + 1, 0);
	const vk::Format f[] = {vk::Format::eRGBA8, vk::Format::eRG16, vk::Format::eR8Unorm, vk::Format::eS8Uint};
	for (uint32_t i = 1; i <= n; ++i) {
		auto& im = c.m_slot_images.v[i];
		c.m_slot_images.gens[i] = (r() & 7) == 0 ? 0 : 1 + r() % 5;
		im.info.data = {(r() % 64) * 0x1000, (1 + r() % 4) * 0x1000};
		im.info.pixel_format = f[r() % 4]; im.info.resources.levels = 1 + r() % 3; im.info.resources.layers = 1 + r() % 2;
		im.info.tag = r() % 2;
		im.registered = (r() & 15) != 0; im.alias_owner = (r() & 3) == 0; im.gpu_modified = (r() & 1) != 0;
		im.offload_state = (r() & 31) == 0;
		if ((r() & 7) == 0) im.depth_id = {1 + static_cast<uint32_t>(r() % n), 1};
	}
}
int main(int argc, char** argv) {
	const uint64_t cases = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	std::mt19937_64 r(5);
	Cache c;
	uint64_t found = 0, missed = 0, wrong = 0, lost = 0, cur_diff = 0;
	uint64_t by_miss[9] {};
	for (uint64_t i = 0; i < cases; ++i) {
		if (i % 64 == 0) { Fill(r, c, 2 + r() % 14); g_alias_age = (r() & 1) != 0; }
		ImageDesc d = RandomDesc(r, c);
		const bool exact = (r() & 3) == 0;
		Cache::WeaveImageMiss miss {};
		const ImageId w = c.FindImageNoCreate(d, exact, miss);
		c.mutated = 0; c.got_mip = c.got_layer = -1;
		ImageDesc d2 = d;
		const ImageId b = c.Base(d2, exact);
		const bool clean = c.mutated == 0 && c.got_mip < 0 && c.got_layer < 0;
		{ // apagado = identico: el FindImage actual hace lo mismo que el de la base
			const int bm = c.mutated; const int32_t bmip = c.got_mip, blay = c.got_layer;
			c.mutated = 0; c.got_mip = c.got_layer = -1; ImageDesc d3 = d;
			const ImageId n = c.Cur(d3, exact);
			if (!(n == b) || c.mutated != bm || c.got_mip != bmip || c.got_layer != blay || d3.view_info.base_level != d2.view_info.base_level ||
			    d3.view_info.base_layer != d2.view_info.base_layer) ++cur_diff;
			c.mutated = bm; c.got_mip = bmip; c.got_layer = blay;
		}
		if (w) {
			++found;
			if (!(w == b) || !clean) ++wrong; // el worker dio algo que la base no daria tal cual
		} else {
			++missed; ++by_miss[static_cast<int>(miss)];
			const auto* im = clean && b ? c.m_slot_images.try_get(b) : nullptr;
			if (im != nullptr && im->offload_state == 0) { ++lost; if (lost < 6) std::printf("perdida: motivo %d\n", (int)miss); } // la base la da limpia y el worker no (cobertura)
		}
	}
	std::printf("casos %llu: encontradas %llu, fallos %llu (nula %llu, no-creada %llu, alias %llu, formato %llu, recursos %llu, metadatos %llu, video-out %llu, offload %llu), DIFERENCIAS %llu, perdidas %llu\n",
	            (unsigned long long)cases, (unsigned long long)found, (unsigned long long)missed, (unsigned long long)by_miss[1], (unsigned long long)by_miss[2], (unsigned long long)by_miss[3],
	            (unsigned long long)by_miss[4], (unsigned long long)by_miss[5], (unsigned long long)by_miss[6], (unsigned long long)by_miss[7], (unsigned long long)by_miss[8],
	            (unsigned long long)wrong, (unsigned long long)lost);
	std::printf("FindImage actual frente al de la base: %llu diferencias\n", (unsigned long long)cur_diff);
	// Concurrencia: 8 workers buscan (bajo m_lock) mientras el hilo GPU crea/borra/reusa huecos y el juego escribe/libera.
	Cache shared; std::mt19937_64 r2(9); Fill(r2, shared, 32);
	std::atomic<bool> stop {false}; std::atomic<uint64_t> looks {0}, bad {0};
	std::vector<std::thread> ws;
	for (int w = 0; w < 8; ++w)
		ws.emplace_back([&, w] {
			std::mt19937_64 rr(100 + w);
			while (!stop.load(std::memory_order_relaxed)) {
				ImageDesc d; d.info.data = {(rr() % 64) * 0x1000, 0x1000 * (1 + rr() % 2)}; d.info.pixel_format = vk::Format::eRGBA8;
				Cache::WeaveImageMiss miss {};
				const ImageId id = shared.FindImageNoCreate(d, false, miss);
				if (id) { std::scoped_lock l {shared.m_lock}; if (!(shared.m_slot_images[id].info.data == d.info.data) && miss == Cache::WeaveImageMiss::None) {} }
				looks.fetch_add(1, std::memory_order_relaxed);
			}
		});
	std::thread game([&] { std::vector<std::vector<uint8_t>> heap; std::mt19937_64 g(3);
		while (!stop.load(std::memory_order_relaxed)) { heap.emplace_back(1 + g() % 8192, 0xAB); if (heap.size() > 32) heap.erase(heap.begin()); } });
	for (uint64_t i = 0; i < 200000; ++i) {
		std::scoped_lock l {shared.m_lock};
		const uint32_t s = 1 + static_cast<uint32_t>(r2() % 32);
		auto& im = shared.m_slot_images.v[s];
		shared.m_slot_images.gens[s] = (r2() & 3) == 0 ? 0 : shared.m_slot_images.gens[s] + 1; // borra o reusa el hueco
		im.info.data = {(r2() % 64) * 0x1000, 0x1000 * (1 + r2() % 2)}; im.info.tag = 0; im.depth_id = {};
		im.info.pixel_format = vk::Format::eRGBA8; im.offload_state = (r2() & 15) == 0;
	}
	stop = true; for (auto& t : ws) t.join(); game.join();
	std::printf("concurrencia: %llu busquedas de 8 workers con 200000 cambios del hilo GPU y el juego liberando memoria\n", (unsigned long long)looks.load());
	return wrong == 0 && lost == 0 && cur_diff == 0 ? 0 : 1;
}
