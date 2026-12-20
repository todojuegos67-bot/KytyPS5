// wolv-weave-d: "imagen-registrada" con re-busqueda (src/local/weave-reresolve.h REAL, Decide). Modelo de la cache de
// imagenes (registro por rangos, generaciones, formatos, la lectura del stencil por su imagen de profundidad a OTRO
// rango) y de FindImage/FindImageNoCreate (candidatas que solapan el rango, la ultima registrada con el mismo rango y, si
// exact, el mismo formato; stencil: la de profundidad cuyo stencil es ese rango). Un worker hace sus busquedas en la
// epoca E0 (algunas imagenes del libro vienen de otra via, sin busqueda); entre el worker y el empalme el hilo GPU da de
// alta/baja imagenes (mismo rango otro formato, rangos que solapan, bajas, la imagen del stencil). Al empalmar: las del
// libro con altas encima (NoneSinceExact, el texto de weaveEpochs.h) -> Decide. VERDAD: la parcela vale si cada busqueda
// da hoy la misma imagen y cada imagen del libro sin busqueda no tuvo altas encima. 0 aceptadas sin verdad.
// Errores metidos (BUGX): 1 sin repetir las busquedas a otro rango; 2 sin mirar que cada imagen con altas tenga busqueda;
// 3 la re-busqueda compara solo el indice (sin la generacion); 4 (TSan) los workers buscan sin el candado de la cache; 5 sin mirar las imagenes
// de las busquedas que no estan en el libro (el agujero de la regla de antes, "regla de antes" en la salida); 6 sin mirar
// las imagenes que llegaron por otra via (depth_id de un stencil).
#include "weave-reresolve.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

#ifndef BUGX
#define BUGX 0
#endif

namespace {
struct Id {
	uint32_t index = 0, gen = 0;
	bool operator==(const Id&) const = default;
};
struct Desc {
	uint64_t address = 0, size = 0;
	uint32_t format = 0;
	bool     stencil = false; // la lectura del stencil: el rango es el del stencil de una imagen de profundidad
	uint32_t pad = 0;
};
struct Lookup {
	Desc desc;
	bool exact = false, off_range = false;
	uint8_t pad[6] {};
	Id   id;
};
struct Image {
	uint64_t address = 0, size = 0, stencil_address = 0;
	uint32_t format = 0, gen = 0;
	bool     registered = false, depth = false;
	uint64_t order = 0;
};
struct LogEntry {
	uint64_t epoch, begin, end;
};

struct Cache {
	std::mutex            lock;
	std::vector<Image>    images;
	std::vector<LogEntry> log;
	uint64_t              epoch = 1, order = 0;
	// FindImageNoCreate (modelo): la ultima registrada con el mismo rango (y formato si exact); stencil: la de profundidad
	// cuyo stencil esta en ese rango.
	Id Find(const Desc& d, bool exact, bool use_format = true) const {
		const Image* best = nullptr;
		uint32_t     best_i = 0;
		for (uint32_t i = 0; i < images.size(); i++) {
			const auto& im = images[i];
			if (!im.registered) continue;
			if (d.stencil) {
				if (!im.depth || im.stencil_address != d.address) continue;
			} else {
				if (im.address != d.address || im.size != d.size) continue;
				if (exact && use_format && im.format != d.format) continue;
			}
			if (best == nullptr || im.order > best->order) best = &im, best_i = i;
		}
		return best ? Id {best_i + 1, best->gen} : Id {};
	}
	bool Live(Id id) const {
		return id.index != 0 && id.index <= images.size() && images[id.index - 1].registered && images[id.index - 1].gen == id.gen;
	}
	const Image* Get(Id id) const { return Live(id) ? &images[id.index - 1] : nullptr; }
	void Note(uint64_t b, uint64_t e) { log.push_back({++epoch, b, e}); }
	void Register(uint32_t i) {
		auto& im = images[i];
		im.registered = true;
		im.order = ++order;
		Note(im.address, im.address + im.size);
		if (im.depth) Note(im.stencil_address, im.stencil_address + 64);
	}
	void Unregister(uint32_t i) {
		auto& im = images[i];
		if (!im.registered) return;
		im.registered = false;
		im.gen++;
		Note(im.address, im.address + im.size);
		if (im.depth) Note(im.stencil_address, im.stencil_address + 64);
	}
	// weaveEpochs.h NoneSinceExact (con el log entero)
	bool NoneSinceExact(uint64_t a, uint64_t e, uint64_t since) const {
		for (auto it = log.rbegin(); it != log.rend() && it->epoch > since; ++it)
			if (it->begin < e && a < it->end) return false;
		return true;
	}
};

constexpr uint64_t Slot = 1 << 16;
void Populate(Cache& c, std::mt19937_64& rng) {
	c.images.clear();
	c.log.clear();
	c.epoch = 1;
	for (uint32_t s = 0; s < 6; s++) {
		for (uint32_t k = 0; k < 3; k++) {
			Image im;
			im.address = 0x100000 + s * Slot + (k == 2 ? 0x1000 : 0);
			im.size    = k == 2 ? 0x2000 : 0x4000;
			im.format  = 1 + (rng() % 3);
			im.depth   = (s % 3) == 0 && k == 0;
			im.stencil_address = im.address + 0x8000;
			c.images.push_back(im);
		}
	}
	for (uint32_t i = 0; i < c.images.size(); i++)
		if (rng() % 3 != 0) c.Register(i);
}

std::atomic<bool> g_stop {false};
} // namespace

int main(int argc, char** argv) {
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	std::mt19937_64 rng(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1);
	Cache cache;
	// Workers buscando a la vez con el candado (como FindImageNoCreate) mientras el hilo GPU da altas/bajas (TSan).
	std::vector<std::thread> workers;
	for (int w = 0; w < 3; w++)
		workers.emplace_back([&cache, w] {
			std::mt19937_64 r(77 + w);
			while (!g_stop.load(std::memory_order_relaxed)) {
#if BUGX == 4
				std::unique_lock l(cache.lock, std::defer_lock); // (sin candado)
#else
				std::lock_guard l(cache.lock);
#endif
				if (cache.images.empty()) continue;
				const auto& im = cache.images[r() % cache.images.size()];
				(void)cache.Find(Desc {im.address, im.size, im.format, false, 0}, (r() & 1) != 0);
			}
		});
	uint64_t old_diffs = 0, old_accept = 0, new_accept = 0, diffs = 0, truth_ok = 0, parcels = 0;
	Weave::ReResolve::Stats stats;
	std::vector<const Lookup*> scratch;
	for (uint64_t p = 0; p < n; p++) {
		std::vector<Lookup> lookups;
		std::vector<Id>     ledger, other_way, unknown_way;
		uint64_t            e0 = 0;
		{
			std::lock_guard l(cache.lock);
			if (p % 512 == 0) Populate(cache, rng);
			e0 = cache.epoch;
			const uint32_t k = 1 + rng() % 8;
			for (uint32_t i = 0; i < k; i++) {
				const auto& im = cache.images[rng() % cache.images.size()];
				Lookup L;
				const bool stencil = im.depth && (rng() % 3) == 0;
				L.desc  = stencil ? Desc {im.stencil_address, 64, 9, true, 0} : Desc {im.address, im.size, im.format, false, 0};
				L.exact = (rng() & 1) != 0;
				L.id    = cache.Find(L.desc, L.exact);
				if (L.id.index == 0) continue; // (el worker corta ese draw)
				const auto* found = cache.Get(L.id);
				L.off_range = found->address != L.desc.address || found->size != L.desc.size;
				lookups.push_back(L);
				if ((rng() % 4) != 0) ledger.push_back(L.id);
			}
			// imagenes del libro sin busqueda (otra via: el depth_id de un stencil; WeaveNoteImageLink)
			if ((rng() % 4) == 0) {
				const uint32_t i = rng() % cache.images.size();
				if (cache.images[i].registered) {
					const Id id {i + 1, cache.images[i].gen};
					ledger.push_back(id);
					other_way.push_back(id);
				}
			}
			// imagenes del libro que no salen de ninguna busqueda ni enlace (no deberia haberlas: la cobertura lo pide)
			if ((rng() % 16) == 0) {
				const uint32_t i = rng() % cache.images.size();
				bool looked = false;
				for (const auto& L: lookups) looked = looked || L.id == Id {i + 1, cache.images[i].gen};
				if (cache.images[i].registered && !looked) {
					const Id id {i + 1, cache.images[i].gen};
					ledger.push_back(id);
					unknown_way.push_back(id);
				}
			}
			// entre el worker y el empalme: altas y bajas
			const uint32_t changes = rng() % 4;
			for (uint32_t c = 0; c < changes; c++) {
				const uint32_t i = rng() % cache.images.size();
				switch (rng() % 3) {
					case 0: cache.Unregister(i); break;
					case 1:
						cache.Unregister(i);
						cache.images[i].format = 1 + rng() % 3;
						cache.Register(i);
						break;
					default:
						if (!cache.images[i].registered) cache.Register(i);
						else cache.Note(cache.images[i].address, cache.images[i].address + 16); // (alta encima, sin cambio)
						break;
				}
			}
		}
		if (lookups.empty() && ledger.empty()) continue;
		parcels++;
		// el empalme (hilo GPU)
		std::vector<Id> failed;
		bool            old_ok = true;
		{
			std::lock_guard l(cache.lock);
			for (const auto& id: ledger) {
				const auto* im = cache.Get(id);
				if (im == nullptr || !cache.NoneSinceExact(im->address, im->address + im->size, e0)) {
					failed.push_back(id);
					old_ok = false;
				}
			}
			// (wolv-weave-d) y las imagenes de las busquedas que no estan en el libro (a su propio rango)
#if BUGX != 5
			for (const auto& L: lookups) {
				if (L.off_range) continue;
				bool in = false;
				for (const auto& id: failed) in = in || id == L.id;
				for (const auto& id: ledger) in = in || id == L.id;
				if (in) continue;
				const auto* im = cache.Get(L.id);
				if (im == nullptr || !cache.NoneSinceExact(im->address, im->address + im->size, e0)) failed.push_back(L.id);
			}
#endif
		}
		const auto still = [&](const Lookup& L) {
#if 0
#else
			std::lock_guard l(cache.lock);
#if BUGX == 3
			return cache.Find(L.desc, L.exact).index == L.id.index; // (sin la generacion)
#else
			return cache.Find(L.desc, L.exact) == L.id;
#endif
#endif
		};
		const auto off = [](const Lookup& L) { return BUGX == 1 ? false : L.off_range; };
		auto same = [](const Id& a, const Id& b) { return a == b; };
		auto linked = [&](const Id& id) {
#if BUGX == 6
			return false;
#endif
			for (const auto& o: other_way) if (o == id) return true;
			return false;
		};
		std::vector<Lookup> covered_lookups = lookups;
#if BUGX == 2
		// (el error: cada imagen con altas "cubierta" aunque no tenga busqueda)
		for (const auto& id: failed) covered_lookups.push_back(Lookup {Desc {}, false, false, {}, id});
		const auto still2 = [&](const Lookup& L) { return L.desc.size == 0 ? true : still(L); };
		const char* why = Weave::ReResolve::Decide(covered_lookups, failed, scratch, still2, off, same, linked, stats);
#else
		const char* why = Weave::ReResolve::Decide(lookups, failed, scratch, still, off, same, linked, stats);
#endif
		const bool new_ok = why == nullptr && [&] {
			std::lock_guard l(cache.lock);
			for (const auto& id: failed) if (!cache.Live(id)) return false; // (y luego RefreshAtCommit, que falla si no)
			return true;
		}();
		// VERDAD
		bool truth = true;
		{
			std::lock_guard l(cache.lock);
			for (const auto& L: lookups) if (cache.Find(L.desc, L.exact) != L.id) truth = false;
			for (const auto& id: unknown_way) {
				const auto* im = cache.Get(id);
				if (im == nullptr || !cache.NoneSinceExact(im->address, im->address + im->size, e0)) truth = false;
			}
			for (const auto& id: other_way) {
				const auto* im = cache.Get(id);
				if (im == nullptr || !cache.NoneSinceExact(im->address, im->address + im->size, e0)) truth = false;
			}
		}
		truth_ok += truth;
		old_accept += old_ok;
		new_accept += new_ok;
		if (new_ok && !truth) diffs++;
		if (old_ok && !truth) old_diffs++; // (la regla de antes)
	}
	g_stop = true;
	for (auto& t: workers) t.join();
	std::printf("re-busqueda: parcelas %llu, validas de verdad %llu, aceptadas antes %llu, ahora %llu (salvadas %llu); sin "
	            "busqueda %llu, otra imagen %llu, otro rango %llu, busquedas repetidas %llu; DIFERENCIAS %llu (regla de antes: %llu)\n",
	            (unsigned long long)parcels, (unsigned long long)truth_ok, (unsigned long long)old_accept,
	            (unsigned long long)new_accept, (unsigned long long)stats.parcels_rescued,
	            (unsigned long long)stats.not_covered, (unsigned long long)stats.other_image,
	            (unsigned long long)stats.off_range_fail, (unsigned long long)stats.lookups_redone,
	            (unsigned long long)diffs, (unsigned long long)old_diffs);
	const bool ok = diffs == 0 && new_accept > old_accept;
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
