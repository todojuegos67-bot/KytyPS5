// (revision 3b-2, docs §30) Simulacion de los arreglos 1 y 2 del hilo Kyty.Foto con KYTY_MT_3B=2.
//  A (arreglo 2): BcMh real (local/buffercache-mh.h). Un "render" retira buferes (quita del indice -> Retire -> los
//     destruye si Reclaimable, si no los difiere: nunca espera). La "foto" hace DCBs: en cada draw busca el bufer
//     bajo el cerrojo, lo suelta y USA su handle mas tarde (grabacion del segmento, al cerrar la DCB). Con la
//     ReadSection de toda la DCB: 0 usos de un bufer destruido. Controles (sin seccion / seccion solo en la busqueda):
//     se detectan usos tras destruir.
//  B (arreglo 1): orden de cierre. Hijo con fork: pool como static local creado ANTES del atexit que para el hilo
//     (el codigo de antes) -> el hilo lo usa ya destruido (detectado); con new sin liberar: 0.
// uso: g++ -std=c++20 -O2 -pthread -I src -I src/local tests/Foto3b2RevisionSim.cpp; ./a.out [draws]
#include "local/buffercache-mh.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>

namespace {
struct Buf {
	std::atomic<uint64_t> vivo {0xB0FFu}; // 0xDEAD: destruido
};
enum class Modo { Arreglo, SinSeccion, SeccionSoloBusqueda };

uint64_t SimA(Modo modo, uint64_t draws, uint32_t semilla) {
	std::mutex                         cerrojo;
	std::unordered_map<uint32_t, Buf*> indice;
	constexpr uint32_t                 N = 64;
	for (uint32_t i = 0; i < N; ++i) indice[i] = new Buf();
	std::atomic<bool>     fin {false};
	std::atomic<uint64_t> malos {0};
	std::thread           render([&] {
		std::mt19937                           r(semilla * 7 + 1);
		std::vector<std::pair<Buf*, uint64_t>> retirados;
		while (!fin.load(std::memory_order_acquire)) {
			const uint32_t id = r() % N;
			Buf*           viejo;
			{
				std::lock_guard l(cerrojo);
				viejo      = indice[id];
				indice[id] = new Buf();
			}
			retirados.emplace_back(viejo, BcMh::Retire());
			std::erase_if(retirados, [](auto& e) { // (EraseRetired: difiere, nunca espera)
				if (!BcMh::Reclaimable(e.second)) return false;
				e.first->vivo.store(0xDEAD, std::memory_order_relaxed); // ("destruido": envenenado para detectarlo)
				return true;
			});
		}
	});
	std::mt19937 r(semilla);
	uint64_t     hechos = 0;
	while (hechos < draws) {
		std::optional<BcMh::ReadSection> ebr; // (el arreglo: toda la DCB)
		if (modo == Modo::Arreglo) ebr.emplace();
		std::vector<Buf*> usados;
		const uint32_t    n = 1 + r() % 32;
		for (uint32_t k = 0; k < n; ++k, ++hechos) {
			Buf* b;
			{
				std::optional<BcMh::ReadSection> s2; // (como FindGpuReadBufferMt: seccion solo en la busqueda)
				if (modo == Modo::SeccionSoloBusqueda) s2.emplace();
				std::lock_guard l(cerrojo);
				b = indice[r() % N];
			}
			if ((k & 3) == 0) std::this_thread::yield();
			if (b->vivo.load(std::memory_order_relaxed) != 0xB0FFu) malos.fetch_add(1);
			usados.push_back(b);
		}
		for (Buf* b: usados) // (Cierra del segmento: VB/IB/V# se leen aqui)
			if (b->vivo.load(std::memory_order_relaxed) != 0xB0FFu) malos.fetch_add(1);
	}
	fin.store(true, std::memory_order_release);
	render.join();
	return malos.load();
}

struct Pool {
	std::atomic<uint64_t> vivo {0xB0FFu};
	~Pool() { vivo.store(0xDEAD); }
};
std::atomic<Pool*> g_pool {nullptr};
std::atomic<bool>  g_parar {false}, g_salido {false};
void CreaHilo(bool control) {
	// (como el emulador: la pasada y su atexit se crean en la primera DCB; el Hilo de grabacion despues)
	std::atexit([] {
		g_parar = true;
		while (!g_salido.load()) std::this_thread::yield();
	});
	if (control) {
		static auto p = std::make_unique<Pool>(); // (lo de antes)
		g_pool        = p.get();
	} else {
		g_pool = new Pool(); // (el arreglo: nunca se libera)
	}
	std::thread([] {
		while (!g_parar.load()) std::this_thread::yield();
		if (g_pool.load()->vivo.load() != 0xB0FFu) _exit(3); // (acaba su DCB en el cierre: usa el pool)
		g_salido = true;
	}).detach();
}
int SimB(bool control) {
	std::fflush(stdout);
	const pid_t pid = fork();
	if (pid == 0) {
		CreaHilo(control);
		std::exit(0);
	}
	int st = 0;
	waitpid(pid, &st, 0);
	return WIFEXITED(st) ? WEXITSTATUS(st) : 99;
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t draws = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	bool           ok    = true;
	for (uint32_t s = 1; s <= 3; ++s) {
		const uint64_t a = SimA(Modo::Arreglo, draws, s);
		std::printf("A semilla %u arreglo, %llu draws: usos tras destruir %llu\n", s, (unsigned long long) draws, (unsigned long long) a);
		ok &= a == 0;
	}
	const uint64_t c1 = SimA(Modo::SinSeccion, draws / 4, 9), c2 = SimA(Modo::SeccionSoloBusqueda, draws / 4, 9);
	std::printf("A controles: sin seccion %llu; seccion solo en la busqueda %llu (deben ser > 0)\n", (unsigned long long) c1, (unsigned long long) c2);
	ok &= c1 > 0 && c2 > 0;
	int b_ok = 0, b_ctl = 0;
	for (int i = 0; i < 200; ++i) b_ok += SimB(false) != 0, b_ctl += SimB(true) != 0;
	std::printf("B cierre x200: con new %d fallos; control static local %d detectados (deben ser 200)\n", b_ok, b_ctl);
	ok &= b_ok == 0 && b_ctl == 200;
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
