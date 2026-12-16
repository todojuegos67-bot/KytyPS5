// (int-weave-c, docs §40) Microbenchmark de las piezas que KYTY_MT=1 anade a la serie sin ejecutar nada en T, antes y
// despues de los arreglos. Modelos fieles de cada pieza (mismos atomicos, cerrojo de region como TrackingSpinLock:
// test_and_set + dueno + secuencia + fence) y, para la tabla de vistas, el codigo REAL (textureCacheMt.h).
//   g++ -std=c++20 -O2 -pthread -I src -I src/graphics/host_gpu/renderer/cache tests/MtCosteBench.cpp -o /tmp/mtcoste
// Imprime ns por llamada de cada pieza. Con las llamadas por fotograma de [mt-coste] da ms/fot.
#include "graphics/guest_gpu/mt/mtCoste.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"
#include "local/buffercache-mh.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace {
using Reloj = std::chrono::steady_clock;
volatile uint64_t g_sumidero = 0;

// Cerrojo de region modelo (TrackingSpinLock sin los extras de diagnostico).
struct Cerrojo {
	std::atomic_flag      f = ATOMIC_FLAG_INIT;
	std::atomic<uint64_t> owner {0}, seq {0};
	void                  lock(uint64_t t) {
        if (owner.load(std::memory_order_relaxed) == t) std::abort();
        while (f.test_and_set(std::memory_order_acquire)) {
        }
        owner.store(t, std::memory_order_relaxed);
        seq.store(seq.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
	}
	void unlock() {
		seq.store(seq.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
		owner.store(0, std::memory_order_relaxed);
		f.clear(std::memory_order_release);
	}
};
struct Region {
	Cerrojo                cerrojo;
	std::atomic<uint64_t>  epoca {7};
	std::atomic<int>       diferidas {0};
	std::array<uint64_t, 64> sucias {}, escribibles {}; // bits por pagina de 4 KiB
	bool Limpia(uint32_t p) const { return sucias[p / 64] == 0 && escribibles[p / 64] == 0; }
};

template <class F>
double Ns(const char* nombre, uint64_t n, F&& f) {
	const auto t0 = Reloj::now();
	for (uint64_t i = 0; i < n; ++i) f(i);
	const double ns = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(Reloj::now() - t0).count()) / static_cast<double>(n);
	std::printf("  %-58s %7.1f ns\n", nombre, ns);
	return ns;
}
} // namespace

int main() {
	constexpr uint64_t N = 20'000'000;
	std::printf("[MtCosteBench] ns por llamada (1 hilo; el cerrojo de region sin contencion: el mejor caso del antes)\n");
	// ---- mh-sellos: MhPublishClean de un bufer de 1-4 paginas de 16 KiB
	std::vector<Region> regiones(64);
	BcMh::Index<14, 40, 16> sellos;
	const uint64_t hilo = 1234;
	auto certifica = [&](uint64_t page, uint64_t& e) {
		Region& r = regiones[page & 63];
		r.cerrojo.lock(hilo);
		const bool ok = r.diferidas.load(std::memory_order_acquire) == 0 && r.Limpia(static_cast<uint32_t>(page & 63));
		e = r.epoca.load(std::memory_order_relaxed);
		r.cerrojo.unlock();
		return ok;
	};
	auto antes = [&](uint64_t i) {
		const uint64_t first = (i * 2654435761u) & 0xfffff, last = first + (i & 3);
		for (uint64_t page = first; page <= last; ++page) {
			uint64_t e = 0;
			if (certifica(page, e)) sellos.Store(page, e + 1);
		}
	};
	auto despues = [&](uint64_t i) {
		const uint64_t first = (i * 2654435761u) & 0xfffff, last = first + (i & 3);
		for (uint64_t page = first; page <= last; ++page) {
			uint64_t   e  = 0;
			Region&    r  = regiones[page & 63];
			const bool ok = r.diferidas.load(std::memory_order_acquire) == 0 && ((e = r.epoca.load(std::memory_order_acquire)), true);
			if (BcMh::YaSellada(sellos.Load(page), ok, e)) continue;
			if (certifica(page, e)) sellos.Store(page, e + 1);
		}
	};
	for (uint64_t i = 0; i < (1u << 20); ++i) antes(i); // (todas selladas: el caso estable del juego)
	const double a = Ns("mh-sellos ANTES (cerrojo por pagina)", N / 4, antes);
	const double d = Ns("mh-sellos DESPUES (ya sellada: 2 cargas)", N / 4, despues);
	std::printf("  -> x%.1f\n", a / d);

	// ---- vistas: TablaVistas::Publicar de la misma vista (lo normal: cada bind de textura vuelve a publicar la suya)
	TexMt::TablaVistas<14> tabla;
	TexMt::VistaMt         v;
	v.vista = 0x1000, v.imagen = 0x2000, v.serial = 3, v.layout = 5, v.formato = 37, v.ancho = 1920, v.alto = 1080, v.capas = 1, v.muestras = 1;
	for (uint64_t id = 1; id <= 4000; ++id) (void)tabla.Publicar(id, id * 77, v);
	Ns("vistas DESPUES (misma vista: comparar y salir)", N, [&](uint64_t i) { g_sumidero += tabla.Publicar(1 + (i % 4000), (1 + (i % 4000)) * 77, v); });
	TexMt::VistaMt w = v;
	Ns("vistas ANTES (escribir la entrada: secuencia + 8 stores)", N, [&](uint64_t i) {
		w.serial = 3 + (i & 1); // (otra vista cada vez: fuerza Escribe, lo que hacia siempre antes)
		g_sumidero += tabla.Publicar(1 + (i % 4000), (1 + (i % 4000)) * 77, w);
	});

	// ---- desc-comprueba y desc-publica (modelo: entrada de ~200 B, como DescriptorValue + ImageResource + TextureBinding)
	struct Entrada {
		std::array<uint64_t, 12> value {}, resource {};
		std::array<uint64_t, 4>  binding {};
		uint64_t                 epoch = 0;
	};
	std::vector<std::unique_ptr<const Entrada>> own(65536);
	std::vector<std::atomic<const Entrada*>>    tex(65536);
	std::vector<std::unique_ptr<const Entrada>> retiradas;
	Entrada                                     base {};
	for (size_t h = 0; h < 65536; ++h) own[h] = std::make_unique<Entrada>(base);
	Ns("desc-comprueba (comparar la entrada del hueco)", N, [&](uint64_t i) {
		const Entrada* e = own[i & 0xffff].get();
		g_sumidero += e->epoch == base.epoch && e->value == base.value && e->resource == base.resource;
	});
	Ns("desc-publica (copia + exchange seq_cst + retirada)", N / 4, [&](uint64_t i) {
		auto f = std::make_unique<const Entrada>(base);
		(void)tex[i & 0xffff].exchange(f.get(), std::memory_order_seq_cst);
		retiradas.push_back(std::move(own[i & 0xffff]));
		own[i & 0xffff] = std::move(f);
		if (retiradas.size() >= 1024) retiradas.clear();
	});

	// ---- el medidor [mt-coste]
	Ns("medidor MtCoste::Mide (1 de 8 con rdtsc)", N, [&](uint64_t) { const MtCoste::Mide m(MtCoste::DescComprueba); });
	std::printf("[MtCosteBench] FIN (sumidero %llu)\n", static_cast<unsigned long long>(g_sumidero));
	return 0;
}
