// (mh-buffers) Test de concurrencia de local/buffercache-mh.h: un escritor (registra/quita "buferes" en el espejo y los
// destruye cuando BcMh::Reclaimable lo permite) y N lectores sin cerrojo. Comprueba:
//  - ningun lector lee un objeto destruido (cada objeto tiene un canario; el destructor lo pisa);
//  - un id leido del indice siempre es uno publicado (nunca lectura partida index/generation);
//  - los campos leidos son los del objeto publicado con ese id (release/acquire).
// (§13) Ademas: sellos de pagina limpia (BcMh::StampsClean) con hilos del "juego" escribiendo a la vez que los lectores
// buscan y el render sube/certifica: 0 aciertos sobre paginas sucias; un control que no mira la epoca tiene que fallar.
// Y las ranuras de lector: 300 hilos que nacen y mueren las devuelven todas (antes se agotaban en el 65).
// Compilar (TSan): g++ -std=c++20 -O1 -g -fsanitize=thread -Isrc tests/BufferCacheMhTests.cpp -o /tmp/mh_test && /tmp/mh_test
#include "local/buffercache-mh.h"

#include <cstdio>
#include <mutex>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace {
constexpr uint64_t Alive = 0xA11CEA11CEull, Dead = 0xDEADDEADull;
struct Obj {
	std::atomic<uint64_t> canary {Alive};
	uint64_t              begin_page = 0, pages = 0;
	uint32_t              gen        = 0;
	~Obj() { canary.store(Dead, std::memory_order_relaxed); }
};
constexpr uint32_t Slots = 256;
std::atomic<Obj*>  g_slot[Slots]; // (como SlotVector: el objeto vive hasta Reclaimable)
std::atomic<bool>  g_stop {false};
std::atomic<uint64_t> g_bad {0}, g_hits {0}, g_reads {0};
} // namespace

int main() {
	using Idx = BcMh::Index<14, 40, 16>;
	auto           idx = std::make_unique<Idx>();
	constexpr int  Readers = 8;
	constexpr uint64_t Window = 4096; // paginas consultadas

	std::vector<std::thread> readers;
	for (int r = 0; r < Readers; ++r)
		readers.emplace_back([&, r] {
			std::mt19937_64 rng(r + 1);
			while (!g_stop.load(std::memory_order_relaxed)) {
				const BcMh::ReadSection section;
				if (!section.ok()) { g_bad++; return; }
				for (int k = 0; k < 64; ++k) {
					const uint64_t page = rng() % Window, packed = idx->Load(page);
					g_reads.fetch_add(1, std::memory_order_relaxed);
					if (packed == 0) continue;
					const uint32_t i = BcMh::IndexOf(packed), gen = BcMh::GenerationOf(packed);
					if (i >= Slots || gen == 0) { g_bad++; continue; }
					Obj* o = g_slot[i].load(std::memory_order_acquire);
					if (o == nullptr) { g_bad++; continue; } // (un id publicado no se libera mientras haya lector)
					if (o->canary.load(std::memory_order_relaxed) != Alive) { g_bad++; continue; }
					if (o->gen == gen) {
						if (page < o->begin_page || page >= o->begin_page + o->pages) g_bad++;
						g_hits.fetch_add(1, std::memory_order_relaxed);
					}
				}
			}
		});

	// Escritor: el patron de BufferCache (ChangeRegister + DeleteBuffer + EraseRetired).
	std::mt19937_64 rng(42);
	struct Retired { uint32_t slot; uint64_t mark; };
	std::vector<Retired> retired;
	std::vector<uint32_t> live, free_slots;
	for (uint32_t i = 0; i < Slots; ++i) free_slots.push_back(Slots - 1 - i);
	std::vector<uint32_t> gen(Slots, 0);
	std::vector<uint8_t> owner_used(Window, 0);
	uint64_t ops = 0, deferred = 0;
	const auto t_end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
	while (std::chrono::steady_clock::now() < t_end) {
		ops++;
		if (!free_slots.empty() && (live.empty() || rng() % 2)) {
			const uint64_t pages = 1 + rng() % 8, begin = rng() % (Window - pages);
			bool clash = false;
			for (uint64_t p = begin; p < begin + pages; ++p) clash |= owner_used[p] != 0;
			if (clash) continue;
			const uint32_t s = free_slots.back();
			free_slots.pop_back();
			auto* o = new Obj;
			o->begin_page = begin, o->pages = pages, o->gen = ++gen[s] == 0 ? ++gen[s] : gen[s];
			g_slot[s].store(o, std::memory_order_release);
			for (uint64_t p = begin; p < begin + pages; ++p) idx->Store(p, BcMh::Pack(s, o->gen)), owner_used[p] = 1;
			live.push_back(s);
		} else if (!live.empty()) {
			const size_t k = rng() % live.size();
			const uint32_t s = live[k];
			live[k] = live.back(), live.pop_back();
			Obj* o = g_slot[s].load(std::memory_order_relaxed);
			for (uint64_t p = o->begin_page; p < o->begin_page + o->pages; ++p) idx->Store(p, 0), owner_used[p] = 0;
			retired.push_back({s, BcMh::Retire()});
		}
		std::erase_if(retired, [&](const Retired& r) {
			if (!BcMh::Reclaimable(r.mark)) return deferred++, false;
			Obj* o = g_slot[r.slot].exchange(nullptr, std::memory_order_relaxed);
			delete o;
			free_slots.push_back(r.slot);
			return true;
		});
	}
	g_stop = true;
	for (auto& t: readers) t.join();
	std::printf("[mh-buffers test] ops escritor %llu, lecturas %llu, aciertos %llu, borrados aplazados %llu, ERRORES %llu\n",
	            (unsigned long long)ops, (unsigned long long)g_reads.load(), (unsigned long long)g_hits.load(),
	            (unsigned long long)deferred, (unsigned long long)g_bad.load());
	bool ok = g_bad.load() == 0;

	// ---------------------------------------------------------------- (§13) sellos con escrituras de la CPU concurrentes
	// Modelo de RegionManager por pagina: cerrojo, epoca (sube ANTES de ensuciar), sucia, version escrita / subida.
	const auto sellos = [&](bool control, uint64_t semilla) {
		constexpr uint64_t Pages = 256;
		struct Pg {
			std::mutex            lock;
			std::atomic<uint64_t> epoch {1}, escr {0}, sub {0};
			std::atomic<bool>     sucia {true};
		};
		auto stamps = std::make_unique<Idx>();
		auto pg     = std::make_unique<Pg[]>(Pages);
		std::atomic<bool>     stop {false};
		std::atomic<uint64_t> lookups {0}, hits {0}, sucios {0}, escrituras {0}, subidas {0};
		std::vector<std::thread> th;
		for (int w = 0; w < 2; ++w) // hilos del juego: escriben (fallo de escritura -> epoca, sucia)
			th.emplace_back([&, w] {
				std::mt19937_64 r(semilla * 7 + w);
				while (!stop.load(std::memory_order_relaxed)) {
					Pg& p = pg[r() % Pages];
					const std::lock_guard l(p.lock);
					p.epoch.fetch_add(1, std::memory_order_release);
					p.sucia.store(true, std::memory_order_relaxed);
					p.escr.fetch_add(1, std::memory_order_relaxed);
					escrituras.fetch_add(1, std::memory_order_relaxed);
				}
			});
		th.emplace_back([&] { // render: ObtainBuffer (sube y protege) + MhPublishClean (certifica bajo el cerrojo)
			std::mt19937_64 r(semilla * 13);
			while (!stop.load(std::memory_order_relaxed)) {
				const uint64_t k = r() % Pages;
				Pg&            p = pg[k];
				const std::lock_guard l(p.lock);
				if (p.sucia.load(std::memory_order_relaxed)) {
					p.sucia.store(false, std::memory_order_relaxed);
					p.sub.fetch_add(1, std::memory_order_relaxed);
					subidas.fetch_add(1, std::memory_order_relaxed);
				}
				stamps->Store(k, p.epoch.load(std::memory_order_acquire) + 1);
			}
		});
		for (int rd = 0; rd < 6; ++rd) // traductores: LookupBufferMh (T), sin cerrojo
			th.emplace_back([&, rd] {
				std::mt19937_64 r(semilla * 31 + rd);
				while (!stop.load(std::memory_order_relaxed)) {
					const uint64_t first = r() % Pages, last = std::min<uint64_t>(Pages - 1, first + r() % 3);
					// Oraculo: foto bajo el cerrojo antes y despues (solo test).
					struct Foto {
						bool     sucia;
						uint64_t escr, sub;
					};
					auto foto = [&](uint64_t k) {
						const std::lock_guard l(pg[k].lock);
						return Foto {pg[k].sucia.load(std::memory_order_relaxed), pg[k].escr.load(std::memory_order_relaxed),
						             pg[k].sub.load(std::memory_order_relaxed)};
					};
					std::vector<Foto> antes;
					for (uint64_t k = first; k <= last; ++k) antes.push_back(foto(k));
					uint64_t   sello = 0;
					const bool hit   = BcMh::StampsClean(*stamps, first, last, [&](uint64_t k, uint64_t& e) {
						e = control ? stamps->Load(k) - 1 : pg[k].epoch.load(std::memory_order_acquire); // (control: no mira)
						return true;
					}, sello);
					lookups.fetch_add(1, std::memory_order_relaxed);
					if (!hit) continue;
					hits.fetch_add(1, std::memory_order_relaxed);
					for (uint64_t k = first; k <= last; ++k) {
						const Foto d = foto(k), &a = antes[k - first];
						if (a.sucia && d.sucia && a.escr == d.escr && a.sub == d.sub) {
							sucios.fetch_add(1, std::memory_order_relaxed); // sucia durante toda la busqueda y dio acierto
							break;
						}
					}
				}
			});
		std::this_thread::sleep_for(std::chrono::seconds(2));
		stop = true;
		for (auto& t: th) t.join();
		std::printf("[mh-buffers test] sellos%s semilla %llu: busquedas %llu, aciertos %llu, escrituras CPU %llu, subidas %llu, "
		            "ACIERTOS SOBRE PAGINAS SUCIAS %llu\n",
		            control ? " (CONTROL sin mirar la epoca)" : "", (unsigned long long)semilla, (unsigned long long)lookups.load(),
		            (unsigned long long)hits.load(), (unsigned long long)escrituras.load(), (unsigned long long)subidas.load(),
		            (unsigned long long)sucios.load());
		return std::pair {sucios.load(), hits.load()};
	};
	for (uint64_t sem = 1; sem <= 3; ++sem) {
		const auto [sucios, hits] = sellos(false, sem);
		ok = ok && sucios == 0 && hits > 0;
	}
	const auto [c_sucios, c_hits] = sellos(true, 99);
	const bool control_visto      = c_sucios > 0;
	std::printf("[mh-buffers test] control detectado: %s\n", control_visto ? "si" : "NO");

	// ---------------------------------------------------------------- ranuras de lector: se devuelven al terminar el hilo
	const uint32_t antes = BcMh::SlotsTaken();
	std::atomic<uint64_t> sin_ranura {0};
	for (int i = 0; i < 300; ++i) {
		std::thread t([&] {
			const BcMh::ReadSection s;
			if (!s.ok()) sin_ranura.fetch_add(1);
		});
		t.join();
	}
	const uint32_t despues = BcMh::SlotsTaken();
	std::printf("[mh-buffers test] ranuras: 300 hilos de vida corta, sin ranura %llu, ocupadas antes %u despues %u\n",
	            (unsigned long long)sin_ranura.load(), antes, despues);
	ok = ok && sin_ranura.load() == 0 && despues == antes;
	std::printf("[mh-buffers test] resultado: %s\n", ok && control_visto ? "OK" : "FALLO");
	return ok && control_visto ? 0 : 1;
}
