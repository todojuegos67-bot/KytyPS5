// wolv-weave-b pieza (d): simulacion de las epocas y el registro (src/graphics/host_gpu/renderer/cache/weaveEpochs.h,
// el real) frente a un modelo con toda la historia.
// Buferes: el hilo GPU registra y quita buferes (entradas de la tabla de paginas con store release, luego Note, como
// BufferCache::WeaveNoteRegistration); 4 workers leen la epoca y una entrada a la vez; al "empalmar" (hilo GPU) una
// lectura que la comprobacion acepta (RegisteredSince / RegisteredSinceExact sin cambios) tiene que ser la entrada
// actual: si no, lectura vieja aceptada. Cada respuesta se compara ademas con la historia.
// Imagenes: registro, baja, borrado del hueco y reuso con otra generacion, como TextureCache; capturas (id, serial,
// epoca) comprobadas despues con StillResolved / Exact / Stamped frente al modelo (bytes y paginas de 1 MiB).
// Uso: sim <operaciones> ; sale 1 con cualquier diferencia o lectura vieja aceptada.
#include "graphics/host_gpu/renderer/cache/weaveEpochs.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::WeaveEpochs;

namespace {

uint64_t g_diffs = 0, g_stale = 0, g_accepted = 0, g_checked = 0;

// ---------------- Buferes ----------------
constexpr uint64_t BufBase  = uint64_t {0x7f00} << 22u; // cruza regiones de 4 MiB
constexpr uint64_t BufPages = 4096;                    // paginas de 16 KiB: 64 MiB
struct Event {
	uint64_t epoch, begin, size;
};

void Buffers(uint64_t ops) {
	BufferRegistrations                regs;
	std::vector<std::atomic<uint64_t>> table(BufPages);
	std::vector<Event>                 history;
	struct Buf {
		uint64_t page, pages, id;
	};
	std::vector<Buf>  live;
	uint64_t          next_id = 1;
	std::atomic<bool> stop {false};
	struct Read {
		uint64_t epoch, page, owner, region_epoch;
	};
	std::mutex        reads_mutex;
	std::vector<Read> reads;
	std::vector<std::thread> workers;
	for (int w = 0; w < 4; w++)
		workers.emplace_back([&, w] {
			std::mt19937_64   rng(w + 11);
			std::vector<Read> mine;
			while (!stop.load(std::memory_order_relaxed)) {
				const uint64_t page  = rng() % BufPages;
				const uint64_t epoch = regs.Epoch();
				const uint64_t owner = table[page].load(std::memory_order_acquire);
				// (Despues de la epoca global: la de la region tiene que cubrir todo cambio de esa region hasta ella.)
				const uint64_t region_epoch = regs.RegionEpoch(BufBase + (page << 14u));
				mine.push_back({epoch, page, owner, region_epoch});
				if (mine.size() == 64) {
					std::unique_lock lock(reads_mutex);
					if (reads.size() < 4096) reads.insert(reads.end(), mine.begin(), mine.end());
					lock.unlock();
					mine.clear();
					std::this_thread::yield();
				}
			}
		});
	std::mt19937_64 rng(5);
	const auto      note = [&](const Buf& b, bool insert) {
        for (uint64_t p = b.page; p < b.page + b.pages; p++) table[p].store(insert ? b.id : 0, std::memory_order_release);
        const auto epoch = regs.Note(BufBase + (b.page << 14u), b.pages << 14u);
        history.push_back({epoch, BufBase + (b.page << 14u), b.pages << 14u});
	};
	const auto model_since = [&](uint64_t begin, uint64_t size, uint64_t epoch, uint64_t unit_bits) {
		for (auto it = history.rbegin(); it != history.rend() && it->epoch > epoch; ++it)
			if ((it->begin >> unit_bits) <= ((begin + size - 1) >> unit_bits) &&
			    (begin >> unit_bits) <= ((it->begin + it->size - 1) >> unit_bits))
				return true;
		return false;
	};
	for (uint64_t op = 0; op < ops; op++) {
		if (live.empty() || rng() % 2 == 0) {
			Buf b {rng() % BufPages, 1 + rng() % 64, next_id++};
			b.pages = std::min(b.pages, BufPages - b.page);
			// (Como una union de la cache: los que se solapan se quitan antes.)
			for (size_t i = 0; i < live.size();) {
				if (live[i].page < b.page + b.pages && b.page < live[i].page + live[i].pages) {
					note(live[i], false);
					live[i] = live.back();
					live.pop_back();
				} else {
					i++;
				}
			}
			note(b, true);
			live.push_back(b);
		} else {
			const size_t i = rng() % live.size();
			note(live[i], false);
			live[i] = live.back();
			live.pop_back();
		}
		if (op % 64 == 0) {
			std::vector<Read> batch;
			{
				std::lock_guard lock(reads_mutex);
				batch.swap(reads);
			}
			for (const auto& r: batch) {
				const uint64_t address = BufBase + (r.page << 14u), size = 1 + rng() % (1u << 14u);
				const bool     since   = regs.Since(address, size, r.epoch);
				const bool     exact   = regs.SinceExact(address, size, r.epoch);
				g_checked++;
				if (since != model_since(address, size, r.epoch, 22)) g_diffs++;
				if (exact != model_since(address, size, r.epoch, 14)) g_diffs++;
				if (exact && !since) g_diffs++;
				const uint64_t now = table[r.page].load(std::memory_order_relaxed);
				if (!exact) {
					g_accepted++;
					if (r.owner != now) g_stale++;
				}
				// El ultimo cambio de la region de la pagina con epoca <= la global leida: la de region leida despues lo cubre.
				const uint64_t region = address >> 22u;
				for (uint64_t k = r.epoch; k >= 2 && r.epoch - k < 4096; k--) {
					const auto& ev = history[k - 2];
					if ((ev.begin >> 22u) <= region && region <= ((ev.begin + ev.size - 1) >> 22u)) {
						if (r.region_epoch < ev.epoch) g_stale++;
						break;
					}
				}
			}
		}
	}
	stop = true;
	for (auto& t: workers) t.join();
}

// ---------------- Imagenes ----------------
constexpr uint64_t ImgBase = uint64_t {0x500} << 20u;
struct Img {
	uint64_t begin = 0, end = 0;
	uint32_t generation = 1;
	bool     alive = false, registered = false;
	uint8_t  offload_state = 0;
};
uint64_t IdOf(uint32_t index, uint32_t generation) { return (uint64_t {generation} << 32u) | index; }

void Images(uint64_t ops) {
	ImageRegistrations regs;
	std::vector<Img>   slots(64);
	struct ImgEvent {
		uint64_t epoch, begin, end;
	};
	std::vector<ImgEvent> history;
	struct Capture {
		uint32_t index;
		uint64_t serial, epoch;
	};
	std::vector<Capture> captures;
	std::mt19937_64      rng(9);
	const auto           overlapping = [&](uint64_t begin, uint64_t end) {
        std::vector<uint64_t> ids;
        for (uint32_t i = 0; i < slots.size(); i++)
            if (slots[i].alive && slots[i].registered && slots[i].begin < end && begin < slots[i].end)
                ids.push_back(IdOf(i, slots[i].generation));
        return ids;
	};
	// = TextureCache::WeaveNoteRegistration (la imagen ya en la tabla al registrar, aun en ella al quitarla)
	const auto note = [&](uint32_t i, bool insert) {
		auto       ids = overlapping(slots[i].begin, slots[i].end);
		const auto own = IdOf(i, slots[i].generation);
		if (std::find(ids.begin(), ids.end(), own) == ids.end()) ids.push_back(own);
		const auto epoch = regs.Note(slots[i].begin, slots[i].end, ids);
		if (!insert) regs.Forget(own);
		history.push_back({epoch, slots[i].begin, slots[i].end});
	};
	const auto live = [&](uint64_t id, uint64_t serial) -> const Img* { // = WeaveLiveImage
		if (id != serial) return nullptr;
		const auto& s = slots[id & 0xffffffffu];
		if (!s.alive || s.generation != (id >> 32u) || !s.registered || s.offload_state != 0) return nullptr;
		return &s;
	};
	for (uint64_t op = 0; op < ops; op++) {
		const uint32_t i = rng() % slots.size();
		auto&          s = slots[i];
		switch (rng() % 6) {
			case 0:
			case 1: // nueva imagen en el hueco (reuso: otra generacion)
				if (s.alive) break;
				s.alive = true;
				s.begin = ImgBase + (rng() % 1024) * 0x40000 + (rng() % 4) * 0x1000;
				s.end   = s.begin + 0x1000 + rng() % (rng() % 4 == 0 ? 0x300000 : 0x40000);
				note(i, true); // (RegisterImage: registered antes del Note, como Wolverine)
				s.registered = true;
				break;
			case 2: // baja (invalidacion); los huecos altos viven mucho (capturas mas viejas que el log)
				if (s.alive && s.registered && (i < 48 || rng() % 4096 == 0)) {
					note(i, false);
					s.registered = false;
				}
				break;
			case 3: // borrado del hueco
				if (s.alive && !s.registered) {
					s.alive = false;
					if (++s.generation == 0) s.generation = 1;
					regs.NoteErase();
				}
				break;
			case 4: s.offload_state = s.offload_state ? 0 : (rng() % 8 == 0); break; // tex-offload
			case 5: // captura de un worker
				if (s.alive && s.registered) captures.push_back({i, IdOf(i, s.generation), regs.ResolutionEpoch()});
				break;
		}
		if (op % 1009 == 0 && regs.LogFront() > 2) { // el borde del log: alcanza justo hasta su primera entrada
			const auto front = regs.LogFront();
			g_checked++;
			if (regs.LogReaches(front - 2) || !regs.LogReaches(front - 1) || !regs.LogReaches(front)) g_diffs++;
			// (y la historia: lo que queda en el log son las ultimas entradas, sin huecos)
			if (history.size() < 2 || history[history.size() - 1].epoch - front + 1 > ImageRegistrations::LogMax) g_diffs++;
		}
		if (op % 5 == 0 && !captures.empty()) {
			for (int k = 0; k < 8 && !captures.empty(); k++) {
				const size_t c   = rng() % captures.size();
				const auto   cap = captures[c];
				if (rng() % 4 == 0) {
					captures[c] = captures.back();
					captures.pop_back();
				}
				const uint64_t id = IdOf(cap.index, slots[cap.index].generation);
				const auto*    img = live(id, cap.serial);
				bool           truth_exact = img != nullptr, truth_pages = img != nullptr;
				if (img != nullptr)
					for (auto it = history.rbegin(); it != history.rend() && it->epoch > cap.epoch; ++it) {
						if (it->begin < img->end && img->begin < it->end) truth_exact = false;
						if ((it->begin >> 20u) <= ((img->end - 1) >> 20u) && (img->begin >> 20u) <= ((it->end - 1) >> 20u))
							truth_pages = false;
					}
				// = TextureCache::StillResolved / Exact / Stamped
				const bool resolved = img != nullptr && !regs.PagesSince(img->begin, img->end - img->begin, cap.epoch);
				const bool exact    = img != nullptr && regs.NoneSinceExact(img->begin, img->end, cap.epoch);
				const bool stamped  = img != nullptr && regs.OverlapStampsCover(cap.epoch) && !regs.StampedSince(cap.serial, cap.epoch);
				const bool reaches  = history.empty() || regs.LogReaches(cap.epoch);
				g_checked++;
				if (resolved != truth_pages) g_diffs++;
				if (exact != (truth_exact && (truth_pages || reaches))) g_diffs++;
				if (stamped != (truth_exact && reaches)) g_diffs++;
				if ((resolved || exact || stamped) && !truth_exact) g_stale++;
				if (resolved || exact || stamped) g_accepted++;
			}
		}
	}
	if (regs.EraseEpoch() == 0) g_diffs++;
	// Caso dirigido: el unico cambio sobre los bytes de A queda fuera del log (recortado); las entradas que quedan
	// tocan la misma pagina de 1 MiB sin tocar sus bytes. La prueba exacta no puede aceptarlo.
	ImageRegistrations    r2;
	const uint64_t        p = ImgBase;
	std::vector<uint64_t> none;
	r2.Note(p, p + 0x1000, none);
	const auto e = r2.ResolutionEpoch();
	r2.Note(p, p + 0x800, none);
	for (size_t k = 0; k < ImageRegistrations::LogMax + 10; k++) r2.Note(p + 0x2000, p + 0x3000, none);
	g_checked++;
	if (r2.NoneSinceExact(p, p + 0x1000, e) || r2.LogReaches(e)) g_diffs++;
	if (!r2.NoneSinceExact(p + 0x4000, p + 0x5000, r2.ResolutionEpoch() - 3)) g_diffs++; // (bytes no tocados, log alcanza)
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t ops = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	Buffers(ops);
	const auto buf_checked = g_checked, buf_accepted = g_accepted;
	Images(ops * 4);
	std::printf("buferes: %llu comprobaciones (%llu aceptadas); imagenes: %llu comprobaciones (%llu aceptadas); "
	            "lecturas viejas aceptadas %llu, diferencias con el modelo %llu\n",
	            (unsigned long long)buf_checked, (unsigned long long)buf_accepted,
	            (unsigned long long)(g_checked - buf_checked), (unsigned long long)(g_accepted - buf_accepted),
	            (unsigned long long)g_stale, (unsigned long long)g_diffs);
	const bool ok = g_stale == 0 && g_diffs == 0 && buf_accepted > 0 && g_accepted > buf_accepted;
	std::printf(ok ? "OK\n" : "DIFERENCIAS\n");
	return ok ? 0 : 1;
}
