// wolv-weave-b (17/12): simulacion de la subida pequena de un worker al anillo de su losa (bufferCache.cpp
// WeaveStreamCopy / WeaveStreamStill, weaveTurn.cpp CheckBuffers) con el ReadLog REAL (weaveProgramLookup.h).
// Modelo: rangos de memoria del juego (palabras atomicas), cada uno con CPU-sucio / GPU-sucio (el tracker, bajo su
// candado) y el contenido del bufer en la GPU. Hilos: el juego (escribe rangos: marca CPU-sucio y escribe), 4 workers
// (traducen parcelas de lecturas como ObtainBuffer de un worker: limpio -> el bufer, comprobado al empalmar;
// CPU-sucio sin GPU-sucio y pequeno -> copia a la losa con sus bytes en el ReadLog; si no -> "subida") y el hilo GPU
// (antes de cada parcela: escrituras de la GPU, sincronizaciones y descargas; luego empalma con las comprobaciones
// reales o hace el mismo las lecturas). Referencia: lo que veria el shader si el hilo GPU hiciera ObtainBuffer en el
// empalme (atajo del stream buffer si CPU-sucio, sin GPU-sucio y pequeno; si no, sincronizar y leer el bufer).
// Exige: cada lectura de cada parcela aceptada ve los mismos bytes que la referencia (0 diferencias).
// BUGX=1: el empalme no mira GPU-sucio; BUGX=2: el empalme no relee los bytes (ReadLog).
// (18/12) Las lecturas de mas de una pagina de cache (rangos impares) tambien se copian a la losa (WeaveStreamCopy hasta
// SlabRingBytes); la referencia sigue siendo la del hilo GPU (para ellas, SynchronizeBuffer y leer el bufer).
// VIEJO=1: el limite de antes (solo pequenas). BUGX=3: la copia grande apunta en el ReadLog solo su primera mitad.
#include "graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#ifndef BUGX
#define BUGX 0
#endif
namespace LocalPlatform {
void SetThreadName(const char*) {}
void CoreCounts(uint32_t& c, uint32_t& p, uint32_t& l) { c = p = l = 32; }
void AvoidCpuList(const char*) {}
bool ProcessCpusIdleTime(uint64_t* idle, uint64_t* total) { *idle = *total = 0; return false; }
} // namespace LocalPlatform

using Log = Libs::Graphics::WeaveProgram::ReadLog;
static constexpr uint32_t NR = 32, Words = 16, BigWords = 64, NWorkers = 4, Window = 16, ReadsPerParcel = 4;

struct Range {
	std::atomic<uint32_t> guest[BigWords];
	uint32_t              buffer[BigWords] = {}; // (solo el hilo GPU)
	bool                  cpu[2] = {}, gpu[2] = {}; // bajo g_tracker, por mitad (dos paginas del tracker)
};
static Range           g_r[NR];
static std::mutex      g_tracker;   // el candado de las regiones
static std::mutex      g_game_gate; // el juego no escribe mientras el hilo GPU empalma (el momento de su ObtainBuffer)
static bool Big(uint32_t r) { return r % 2 == 1; } // los impares: mas de una pagina de cache
static uint32_t SizeOf(uint32_t r) { return Big(r) ? BigWords : Words; }

struct Use { uint32_t r = 0; bool streamed = false; std::vector<uint32_t> copy; };
struct Job { std::vector<uint32_t> reads; std::vector<Use> uses; Log log; const char* why = nullptr; std::atomic<int> state {0}; };

static void ReadGuest(uint32_t r, uint32_t* out) {
	for (uint32_t w = 0; w < SizeOf(r); w++) out[w] = g_r[r].guest[w].load(std::memory_order_relaxed);
}
static void Dirty(uint32_t r, bool& cpu, bool& gpu) {
	std::scoped_lock lk(g_tracker); cpu = g_r[r].cpu[0] || g_r[r].cpu[1]; gpu = g_r[r].gpu[0] || g_r[r].gpu[1];
}
static uint32_t Half(uint32_t r, uint32_t w) { return w * 2 / SizeOf(r); }

// ObtainBuffer de un worker (ObtainBufferNoCreate + WeaveStreamCopy)
static const char* Worker(Job& job) {
	job.log.Clear(); job.uses.clear();
	for (const uint32_t r: job.reads) {
		bool cpu = false, gpu = false; Dirty(r, cpu, gpu);
		Use u; u.r = r;
		if (!cpu && !gpu) { job.uses.push_back(u); continue; }       // el bufer (sin subir)
		static const bool old = std::getenv("VIEJO") != nullptr;
		if (gpu || (Big(r) && old)) return "subida";
		u.streamed = true; u.copy.resize(SizeOf(r)); ReadGuest(r, u.copy.data());
		job.log.Note(0x1000u * r, u.copy.data(), BUGX == 3 && Big(r) ? u.copy.size() / 2 : u.copy.size());
		if (job.log.Full()) return "subida";
		job.uses.push_back(std::move(u));
	}
	return nullptr;
}
// Lo que ve el shader si el hilo GPU hace ObtainBuffer ahora (y lo que hace: sincroniza).
static std::vector<uint32_t> GpuObtain(uint32_t r, bool mutate) {
	std::vector<uint32_t> out(SizeOf(r));
	bool cpu = false, gpu = false; Dirty(r, cpu, gpu);
	if (!Big(r) && !gpu && cpu) { ReadGuest(r, out.data()); return out; } // el atajo del stream buffer
	auto& R = g_r[r];
	uint32_t buf[BigWords]; std::copy(R.buffer, R.buffer + BigWords, buf);
	bool c[2], g[2];
	{ std::scoped_lock lk(g_tracker); for (int h = 0; h < 2; h++) { c[h] = R.cpu[h]; g[h] = R.gpu[h]; } }
	// SynchronizeBuffer: las paginas CPU-sucias suben; las GPU-sucias se quedan (el bufer manda).
	for (uint32_t w = 0; w < SizeOf(r); w++) if (c[Half(r, w)]) buf[w] = R.guest[w].load(std::memory_order_relaxed);
	if (mutate && (c[0] || c[1])) { std::copy(buf, buf + BigWords, R.buffer); std::scoped_lock lk(g_tracker); R.cpu[0] = R.cpu[1] = false; }
	std::copy(buf, buf + SizeOf(r), out.begin());
	return out;
}

int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	std::vector<std::unique_ptr<Job>> jobs(Window);
	for (auto& j: jobs) j = std::make_unique<Job>();
	std::atomic<uint64_t> published {0}, next {0}; std::atomic<bool> stop {false};
	std::vector<std::thread> threads;
	for (uint32_t w = 0; w < NWorkers; w++)
		threads.emplace_back([&] {
			for (;;) {
				uint64_t p = next.load();
				if (p >= published.load(std::memory_order_acquire)) { if (stop.load()) return; std::this_thread::yield(); continue; }
				if (!next.compare_exchange_weak(p, p + 1)) continue;
				auto& j = *jobs[p % Window]; j.why = Worker(j); j.state.store(2, std::memory_order_release);
			}
		});
	std::thread game([&] {
		std::mt19937_64 rng(7);
		while (!stop.load()) {
			uint32_t r = rng() % NR;
			if (Big(r) && rng() % 2 != 0) r--; // (la mitad de las escrituras, a constantes pequenas)
			{
				std::scoped_lock gate(g_game_gate);
				const uint32_t w = rng() % SizeOf(r);
				{ std::scoped_lock lk(g_tracker); if (g_r[r].gpu[Half(r, w)]) continue; g_r[r].cpu[Half(r, w)] = true; }
				// (el fallo de escritura marca y luego escribe; una pagina GPU-sucia se descarga antes: aqui se salta)
				g_r[r].guest[w].store(static_cast<uint32_t>(rng()), std::memory_order_relaxed);
			}
			for (int k = 0; k < 20; k++) std::this_thread::yield();
		}
	});
	std::mt19937_64 rng(1234);
	auto publish = [&](uint64_t p) {
		auto& j = *jobs[p % Window]; j.reads.clear();
		for (uint32_t k = 0; k < ReadsPerParcel; k++) j.reads.push_back(static_cast<uint32_t>(rng() % NR));
		j.state.store(0); published.store(p + 1, std::memory_order_release);
	};
	uint64_t pub = 0, accepted = 0, streamed = 0, diffs = 0, rejected = 0, refused = 0, big_streamed = 0;
	for (; pub < Window / 2 && pub < parcels; pub++) publish(pub);
	std::mt19937_64 ev(99);
	for (uint64_t gp = 0; gp < parcels; gp++) {
		// El hilo GPU antes de la parcela: escrituras de la GPU, sincronizaciones y descargas.
		for (uint32_t k = ev() % 3; k > 0; k--) {
			const uint32_t r = ev() % NR; auto& R = g_r[r];
			const uint32_t kind = ev() % 6;
			switch (kind == 0 ? 0 : kind < 3 ? 1 : 2) {
				case 0: { (void)GpuObtain(r, true); const uint32_t h = ev() % 2; // un dispatch escribe una mitad
				          for (uint32_t w = 0; w < SizeOf(r); w++) if (Half(r, w) == h) R.buffer[w] = static_cast<uint32_t>(ev());
				          std::scoped_lock lk(g_tracker); R.gpu[h] = true; } break;
				case 1: (void)GpuObtain(r, true); break;                                     // una sincronizacion
				case 2: { std::scoped_lock gate(g_game_gate); std::scoped_lock lk(g_tracker); // una descarga
				          for (uint32_t w = 0; w < SizeOf(r); w++) if (R.gpu[Half(r, w)]) R.guest[w].store(R.buffer[w], std::memory_order_relaxed);
				          R.gpu[0] = R.gpu[1] = false; } break;
			}
		}
		auto& j = *jobs[gp % Window];
		while (j.state.load(std::memory_order_acquire) != 2) std::this_thread::yield();
		{
			std::scoped_lock gate(g_game_gate); // (el momento del empalme: el de la ObtainBuffer del hilo GPU)
			const char* why = j.why;
			if (why == nullptr && BUGX != 2 &&
			    !j.log.Still([](uint64_t a, void* out, uint64_t bytes) {
				    const uint32_t r = static_cast<uint32_t>(a / 0x1000u); if (bytes / 4 > SizeOf(r)) return false;
				    uint32_t all[BigWords]; ReadGuest(r, all); std::copy(all, all + bytes / 4, static_cast<uint32_t*>(out));
				    return true; }))
				why = "programa-cambiado";
			for (const auto& u: j.uses) {
				if (why != nullptr) break;
				bool cpu = false, gpu = false; Dirty(u.r, cpu, gpu);
				if (u.streamed) { if (gpu && BUGX != 1) why = "subida-al-empalmar"; }
				else if (cpu || gpu) why = "bufer-al-empalmar";
			}
			if (j.why != nullptr) refused++;
			else if (why != nullptr) rejected++;
			else {
				accepted++;
				for (const auto& u: j.uses) {
					const auto ref = GpuObtain(u.r, false);
					const auto seen = u.streamed ? u.copy : std::vector<uint32_t>(g_r[u.r].buffer, g_r[u.r].buffer + SizeOf(u.r));
					if (ref != seen) diffs++;
					streamed += u.streamed;
					big_streamed += u.streamed && Big(u.r);
				}
			}
		}
		if (j.why != nullptr || diffs == ~0ull) for (const uint32_t r: j.reads) (void)GpuObtain(r, true); // el hilo GPU la hace
		if (pub < parcels) publish(pub++);
	}
	stop.store(true);
	for (auto& t: threads) t.join();
	game.join();
	std::printf("sim-subida: %llu parcelas: aceptadas %llu (lecturas copiadas a la losa %llu, de ellas grandes %llu), "
	            "rechazadas al empalmar %llu, desconfiadas por el worker %llu; DIFERENCIAS %llu\n",
	            (unsigned long long)parcels, (unsigned long long)accepted, (unsigned long long)streamed,
	            (unsigned long long)big_streamed,
	            (unsigned long long)rejected, (unsigned long long)refused, (unsigned long long)diffs);
	return diffs != 0;
}
