// (kyty-base-multihilo, paso 5b.2b) Vida de las entradas de desc-mt con traductores: TexMt::Retirados + TexMt::Seccion
// (codigo real, textureCacheMt.h), con la misma regla que descriptors.cpp (DescMtPublishTexture): el hilo de render cambia
// la entrada de un hueco (exchange seq_cst), retira la vieja y, con 16+ retiradas, recoge si no hay lectores cortos
// (`readers`, los de ResolveTextureMt) y la EBR lo permite. Traductores: abren la Seccion de su trozo (larga), leen
// muchas entradas (carga seq_cst) y las usan mas tarde, aun dentro de la seccion. Lectores cortos: el contador de siempre.
// Comprueba 0 usos de entradas liberadas (canario + TSan). Controles: sin EBR (marca 0: la regla de antes) y seccion
// cerrada antes de usar.
//   g++ -std=c++20 -O2 -pthread -I src tests/DescMtEbrSim.cpp -o /tmp/descmt && /tmp/descmt 200 3
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace {
constexpr uint32_t Vivo = 0x600dcafeu, Muerto = 0xdeadbeefu, Huecos = 64;
struct Entrada {
	std::atomic<uint32_t> canario {Vivo};
	uint64_t              valor = 0;
	explicit Entrada(uint64_t v): valor(v) {}
	~Entrada() { canario.store(Muerto, std::memory_order_relaxed); }
};
enum class Error { Ninguno, SinEbr, CierraAntes };

struct Total {
	uint64_t usos = 0, liberadas = 0, aplazados = 0, recogidas = 0;
};

void Caso(uint64_t semilla, uint32_t hilos, Error err, Total& t) {
	std::array<std::atomic<const Entrada*>, Huecos> hueco {};
	std::vector<std::unique_ptr<const Entrada>>     vivas;
	TexMt::Retirados<std::unique_ptr<const Entrada>> retiradas {err != Error::SinEbr};
	std::atomic<int64_t>                            readers {0};
	std::atomic<bool>                               parar {false};
	std::atomic<uint64_t>                           usos {0}, liberadas {0};
	for (uint32_t i = 0; i < Huecos; ++i) {
		vivas.push_back(std::make_unique<const Entrada>(i));
		hueco[i].store(vivas.back().get(), std::memory_order_seq_cst);
	}
	std::vector<std::thread> lectores;
	for (uint32_t h = 0; h < hilos; ++h)
		lectores.emplace_back([&, h] {
			std::mt19937_64 r(semilla * 131 + h);
			while (!parar.load(std::memory_order_relaxed)) {
				if (h % 3 == 2) { // lector corto (ResolveTextureMt): el contador de siempre
					readers.fetch_add(1, std::memory_order_seq_cst);
					const Entrada* e = hueco[r() % Huecos].load(std::memory_order_seq_cst);
					if (e->canario.load(std::memory_order_relaxed) != Vivo) liberadas.fetch_add(1, std::memory_order_relaxed);
					readers.fetch_sub(1, std::memory_order_seq_cst);
					continue;
				}
				TexMt::Seccion sec = TexMt::Seccion::Abrir(); // (la del trozo: larga)
				if (!sec.ok()) continue;
				std::vector<const Entrada*> vistas;
				const uint32_t n = 4 + static_cast<uint32_t>(r() % 60);
				for (uint32_t i = 0; i < n; ++i) {
					vistas.push_back(hueco[r() % Huecos].load(std::memory_order_seq_cst));
					if (r() % 8 == 0) std::this_thread::yield();
				}
				if (err == Error::CierraAntes) sec.Cerrar();
				for (int i = 0; i < 10; ++i) std::this_thread::yield(); // (la grabacion y la union tardan)
				for (const Entrada* e: vistas) {
					usos.fetch_add(1, std::memory_order_relaxed);
					if (e->canario.load(std::memory_order_relaxed) != Vivo) liberadas.fetch_add(1, std::memory_order_relaxed);
				}
			}
		});
	std::mt19937_64 r(semilla);
	const uint32_t  pasos = 2000 + static_cast<uint32_t>(r() % 4000);
	for (uint32_t p = 0; p < pasos; ++p) { // hilo de render: DescMtPublishTexture
		const uint32_t i     = static_cast<uint32_t>(r() % Huecos);
		auto           nueva = std::make_unique<const Entrada>(p + 1000);
		const Entrada* vieja = hueco[i].exchange(nueva.get(), std::memory_order_seq_cst);
		vivas.push_back(std::move(nueva));
		for (auto& v: vivas)
			if (v.get() == vieja) {
				retiradas.Retira(std::move(v));
				v = std::move(vivas.back());
				vivas.pop_back();
				break;
			}
		if (retiradas.size() >= 16) {
			const size_t antes = retiradas.size();
			retiradas.Recoge([&] { return readers.load(std::memory_order_seq_cst) == 0; });
			t.recogidas += antes - retiradas.size();
		}
		if (p % 64 == 0) std::this_thread::yield();
	}
	parar = true;
	for (auto& h: lectores) h.join();
	t.usos += usos.load();
	t.liberadas += liberadas.load();
	t.aplazados += retiradas.Aplazados();
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t casos    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200;
	const uint64_t semillas = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	setenv("KYTY_MT", "1", 1);
	bool ok = true;
	for (uint64_t s = 0; s < semillas; ++s) {
		Total t;
		for (uint64_t c = 0; c < casos; ++c) Caso((s + 1) * 7919 + c, 2 + static_cast<uint32_t>(c % 7), Error::Ninguno, t);
		std::printf("semilla %llu: usos %llu, USOS DE ENTRADAS LIBERADAS %llu, liberadas %llu, aplazadas por secciones %llu\n",
		            (unsigned long long)s, (unsigned long long)t.usos, (unsigned long long)t.liberadas,
		            (unsigned long long)t.recogidas, (unsigned long long)t.aplazados);
		ok = ok && t.liberadas == 0 && t.recogidas != 0 && t.aplazados != 0;
	}
	for (Error e: {Error::SinEbr, Error::CierraAntes}) {
		Total t;
		for (uint64_t c = 0; c < 100; ++c) Caso(424242 + c, 6, e, t);
		const bool det = t.liberadas != 0;
		std::printf("CONTROL %s: %s (usos de liberadas %llu)\n",
		            e == Error::SinEbr ? "sin EBR (la regla de antes, solo `readers`)" : "seccion cerrada antes de usar",
		            det ? "DETECTADO" : "NO DETECTADO", (unsigned long long)t.liberadas);
		ok = ok && det;
	}
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
