// (int-weave2-b2, docs §44) Los workers del weave leen caches que la serie cambia a la vez: protocolo de mt/safepoint.h.
// Cache modelada (como la de buferes): una tabla de nodos que la serie
//   - reescribe nodo a nodo (el nuevo publicado con release; el viejo RETIRADO, liberado cuando ningun lector lo ve), y
//   - rehace entera (escritura ESTRUCTURAL) solo bajo Safepoint::Para (<= 40 us); si no para a tiempo, la difiere.
// W workers (hilos reales): por draw Entra (si hay parada: hueco Parada) -> leen K nodos -> Sale.
// Un nodo liberado se envenena (canario) y queda en cuarentena antes del delete: un lector que lo vea se CUENTA.
// Comprobacion: 0 lecturas de nodos/tablas liberados, 0 valores incoherentes; la serie nunca espera > 50 us.
// Control 1: workers sin seccion EBR (sin Entra/Sale) -> la prueba DEBE fallar (lecturas envenenadas).
// Control 2: la serie rehace sin Para (Controles::sin_parar) -> DEBE fallar.
// uso: WeaveEbrSim <semilla> <operaciones de la serie> <workers> [control]
#include "graphics/guest_gpu/mt/safepoint.h"

#include <atomic>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;

static constexpr uint64_t Vivo = 0x600DF00D600DF00Dull, Muerto = 0xDEADDEADDEADDEADull;
static constexpr uint32_t N = 1024, K = 8;

static uint64_t Mezcla(uint64_t x) {
	x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33;
	return x;
}

struct Nodo {
	std::atomic<uint64_t> canario {Vivo};
	uint64_t              clave = 0, ver = 0, valor = 0; // valor = Mezcla(clave ^ ver): coherente
};
struct Tabla {
	std::atomic<uint64_t> canario {Vivo};
	std::atomic<Nodo*>    e[N];
};

// Cuarentena: lo "liberado" se envenena y se borra de verdad mucho despues (para contar lecturas sin UB).
struct Cuarentena {
	std::mutex          mu;
	std::deque<Nodo*>   nodos;
	std::deque<Tabla*>  tablas;
	void Nodo_(Nodo* n) {
		n->canario.store(Muerto, std::memory_order_relaxed);
		std::lock_guard g(mu);
		nodos.push_back(n);
		if (nodos.size() > 200000) delete nodos.front(), nodos.pop_front();
	}
	void Tabla_(Tabla* t) {
		t->canario.store(Muerto, std::memory_order_relaxed);
		std::lock_guard g(mu);
		tablas.push_back(t);
		if (tablas.size() > 2000) delete tablas.front(), tablas.pop_front();
	}
	~Cuarentena() {
		for (auto* n: nodos) delete n;
		for (auto* t: tablas) delete t;
	}
};
static Cuarentena* g_q = nullptr;

int main(int argc, char** argv) {
	if (argc < 4) return std::printf("uso: WeaveEbrSim <semilla> <ops> <workers> [control]\n"), 2;
	const uint64_t sem = std::strtoull(argv[1], nullptr, 0), ops = std::strtoull(argv[2], nullptr, 0);
	const uint32_t W = std::strtoul(argv[3], nullptr, 0);
	const int      control = argc > 4 ? std::atoi(argv[4]) : 0;
	Cuarentena q;
	g_q = &q;
	Safepoint::Controles c;
	c.sin_parar = control == 2;
	Safepoint::Ebr ebr(c);
	const uint32_t serie_id = 0;

	auto nuevo = [](uint64_t clave, uint64_t ver) {
		auto* n  = new Nodo;
		n->clave = clave, n->ver = ver, n->valor = Mezcla(clave ^ ver);
		return n;
	};
	static Nodo paso;
	paso.canario.store(Muerto);
	std::atomic<Tabla*> tabla {new Tabla};
	for (uint32_t i = 0; i < N; ++i) tabla.load()->e[i].store(nuevo(i, 0));

	std::atomic<bool>     fin {false};
	std::atomic<uint64_t> envenenadas {0}, incoherentes {0}, draws {0}, huecos {0};
	std::vector<std::thread> ws;
	for (uint32_t w = 0; w < W; ++w)
		ws.emplace_back([&, w] {
			const uint32_t id = 1 + w;
			uint64_t       x  = Mezcla(sem ^ (w + 1) * 0x9e3779b97f4a7c15ull);
			while (!fin.load(std::memory_order_acquire)) {
				if (control != 1 && !ebr.Entra(id)) {
					huecos.fetch_add(1, std::memory_order_relaxed);
					std::this_thread::yield();
					continue;
				}
				Tabla* t = tabla.load(std::memory_order_acquire);
				if (t->canario.load(std::memory_order_relaxed) != Vivo) envenenadas.fetch_add(1, std::memory_order_relaxed);
				for (uint32_t k = 0; k < K; ++k) {
					x        = Mezcla(x);
					Nodo* n  = t->e[x % N].load(std::memory_order_acquire);
					if (n->canario.load(std::memory_order_relaxed) != Vivo) envenenadas.fetch_add(1, std::memory_order_relaxed);
					else if (n->valor != Mezcla(n->clave ^ n->ver)) incoherentes.fetch_add(1, std::memory_order_relaxed);
				}
				if (control != 1) ebr.Sale(id);
				draws.fetch_add(1, std::memory_order_relaxed);
			}
		});

	// La serie.
	uint64_t x = Mezcla(sem), rehechas = 0, diferidas = 0, espera_max = 0, ver = 1;
	for (uint64_t op = 0; op < ops; ++op) {
		x = Mezcla(x);
		if (x % 512 == 0) { // estructural: la tabla entera nueva
			uint64_t esp = 0, quit = 0;
			if (ebr.Para(serie_id, Safepoint::TopeNs, &esp, &quit)) {
				// EN SU SITIO (como rehacer la tabla de una cache): cada entrada pasa por un nodo de paso envenenado. Con
				// Para nadie esta dentro; con el control 2 un lector puede verlo.
				Tabla* vieja = tabla.load(std::memory_order_relaxed);
				Tabla* t     = new Tabla;
				for (uint32_t i = 0; i < N; ++i) {
					Nodo* n = vieja->e[i].load(std::memory_order_relaxed);
					vieja->e[i].store(&paso, std::memory_order_release);
					for (volatile int s = 0; s < 8; ++s) {}
					vieja->e[i].store(n, std::memory_order_release);
					t->e[i].store(n, std::memory_order_relaxed);
				}
				tabla.store(t, std::memory_order_release);
				ebr.Retira(vieja, [](void* p) { g_q->Tabla_(static_cast<Tabla*>(p)); });
				ebr.Sigue();
				++rehechas;
			} else
				++diferidas;
			espera_max = std::max(espera_max, esp);
		} else { // un nodo reescrito
			const uint32_t i     = x % N;
			Tabla*         t     = tabla.load(std::memory_order_relaxed);
			Nodo*          viejo = t->e[i].load(std::memory_order_relaxed);
			t->e[i].store(nuevo(i, ver++), std::memory_order_release);
			ebr.Retira(viejo, [](void* p) { g_q->Nodo_(static_cast<Nodo*>(p)); });
		}
		if (op % 64 == 0) ebr.Recoge();
	}
	fin.store(true, std::memory_order_release);
	for (auto& t: ws) t.join();
	ebr.Recoge();
	const bool ok = envenenadas.load() == 0 && incoherentes.load() == 0 && espera_max <= Safepoint::LimiteNs;
	std::printf("semilla %llu ops %llu W %u control %d: draws %llu (huecos por parada %llu), estructurales %llu (diferidas %llu), "
	            "espera max de la serie %.1f us | lecturas de liberados %llu, incoherentes %llu\n%s\n",
	            (unsigned long long)sem, (unsigned long long)ops, W, control, (unsigned long long)draws.load(),
	            (unsigned long long)huecos.load(), (unsigned long long)rehechas, (unsigned long long)diferidas,
	            double(espera_max) / 1000.0, (unsigned long long)envenenadas.load(), (unsigned long long)incoherentes.load(),
	            ok ? "OK" : "FALLO");
	delete tabla.load();
	return ok ? 0 : 1;
}
