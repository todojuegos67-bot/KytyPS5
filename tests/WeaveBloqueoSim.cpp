// (int-weave-fix2, docs §48) El bloqueo del weave del log 20261216-103716-510 y las esperas de la serie, con hilos reales.
//
// 1) "bloqueo": como en el juego. Workers (hilos) dentro de Ebr::Entra (mt/safepoint.h, real), BcMh::ReadSection (real) y el
//    catalogo en lectura (TejLinea::BrLock, real, como TableTry) leen palabras de la tabla de la draw de una pagina del
//    "juego" con la lectura de native-xpr.inc (NativeXprReadGuestWord: con el arreglo, un worker no lee una pagina vigilada,
//    mt/weaveHilo.h). El render toma el catalogo para escribir (CatalogWrite -> BrLock::lock, con el aviso real del weave)
//    y hace "GPU": marca la pagina vigilada (bandera y despues mprotect PROT_NONE, como el PageManager) y la lee de vuelta
//    despues. La falta (SIGSEGV real) la trata un manejador como KytyExceptionHandler: un hilo del weave dentro de su __try
//    (t_seh_propio) no la resuelve -> su __except (siglongjmp: sin destructores, como SEH con /EHsc) suelta sus secciones
//    (SueltaLecturaDeEsteHilo, SueltaSeccionesDeEsteHilo, Ebr::Sale) y apaga el weave; cualquier otra falta se "resuelve"
//    como HandleGpuFault: una lectura de vuelta que ESPERA a que el render avance (como la del juego: espera a la GPU, que
//    espera al render). Vigilante: si el render no avanza en 2 s -> BLOQUEO.
//    Control sin-arreglo (como d3e5e08fb: el worker lee la pagina vigilada y su falta se resuelve esperando al render):
//    tiene que dar BLOQUEO.
// 2) "atasco": un worker se queda 3 ms dentro del catalogo (expropiado). El aviso del BrLock (>= 1 ms) apaga el weave: el
//    render espera esa vez y ninguna mas. Control sin-aviso: las esperas largas se repiten.
// 3) "copia": el lector copia una DCB lenta (Reparto::Copia::Toma real, abortable). La serie en la etiqueta espera <= 50 us y
//    aborta: su espera total = 50 us + un paquete. Y las tablas guardadas por la serie antes de la copia
//    (Copia::IgualCon) dan lo mismo que Copia::Igual con la copia hecha, con tablas cambiadas al azar entre medias.
//    Control sin-abortar: la serie espera la copia entera.
// uso: WeaveBloqueoSim <escenario: bloqueo|atasco|copia> <semilla> <iteraciones> [control]
// (TSan: "bloqueo ... tsan" sin mprotect ni faltas -TSan no admite siglongjmp desde la senal-; atasco y copia tal cual)
// g++ -std=c++20 -O2 -pthread -Isrc tests/WeaveBloqueoSim.cpp -o /tmp/WeaveBloqueoSim
#include "graphics/guest_gpu/mt/reparto.h"
#include "graphics/guest_gpu/mt/safepoint.h"
#include "graphics/guest_gpu/mt/weaveHilo.h"
#include "local/buffercache-mh.h"
#include "local/tej-linea.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csetjmp>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <sys/mman.h>
#include <unistd.h>

namespace WH = Libs::Graphics::Mt::WeaveHilo;
using namespace std::chrono;

namespace {
uint64_t AhoraNs() { return static_cast<uint64_t>(duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count()); }

// ------------------------------------------------------------------------------------------------ 1) bloqueo
std::string          g_control;
std::atomic<bool>    g_weave {true};   // WeaveKyty::Activo()
std::atomic<bool>    g_fin {false};
std::atomic<uint64_t> g_progreso {0};  // el render avanzo (cada CatalogWrite hecho)
uint32_t*            g_pagina = nullptr;
std::atomic<bool>    g_vigilada {false}; // Memory::ReadFaults del modelo (la bandera va ANTES del mprotect)
TejLinea::BrLock     g_catalogo;
Libs::Graphics::Mt::Safepoint::Ebr g_ebr;
thread_local uint32_t t_seh_propio = 0; // (Common::HostException::t_seh_propio)
thread_local sigjmp_buf t_salto;
std::atomic<uint64_t> g_excepciones {0}, g_rechazadas {0}, g_draws {0}, g_resueltas_por_espera {0};
std::atomic<uint64_t> g_max_espera_ns {0}, g_esperas_largas {0}, g_sumidero {0};

// Como native-xpr.inc NativeXprReadGuestWord (la rama sin TryReadGpuCleanBackingOnWatchedPage: el worker no es hilo traductor).
thread_local bool t_carrera = false; // (la ventana entre mirar la bandera y leer, forzada 1 de cada 64 draws: la falta llega igual)
uint32_t LeePalabra(const uint32_t* p) {
	if (g_control != "sin-arreglo" && WH::t_worker && !t_carrera && g_vigilada.load(std::memory_order_acquire)) return ++WH::t_vigiladas, 0u;
	return *static_cast<const volatile uint32_t*>(p); // (la lectura de verdad: falla si la pagina esta protegida)
}

// Como KytyExceptionHandler: el arreglo (runtimeLinker.cpp) antes de HandleGpuFault.
void Manejador(int, siginfo_t* si, void*) {
	const auto dir = reinterpret_cast<uintptr_t>(si->si_addr);
	const auto pag = reinterpret_cast<uintptr_t>(g_pagina);
	if (dir < pag || dir >= pag + 4096) std::_Exit(90); // (otra falta: error del test)
	if (g_control != "sin-arreglo" && t_seh_propio != 0) siglongjmp(t_salto, 1); // (return false -> su __except)
	// HandleGpuFault: la lectura de vuelta espera a la GPU, que espera al render (aqui: a que el render avance).
	const uint64_t visto = g_progreso.load();
	while (g_progreso.load() == visto && !g_fin.load()) std::this_thread::sleep_for(microseconds(100));
	mprotect(g_pagina, 4096, PROT_READ | PROT_WRITE); // (leida de vuelta: la pagina vuelve a ser legible)
	g_vigilada.store(false);
	g_resueltas_por_espera.fetch_add(1);
}

void WorkerBloqueo(uint32_t i, uint64_t semilla) {
	std::mt19937_64 rng(semilla);
	WH::t_worker = true;
	while (!g_fin.load(std::memory_order_relaxed)) {
		if (!g_weave.load(std::memory_order_acquire)) { std::this_thread::sleep_for(microseconds(50)); continue; }
		WH::t_vigiladas = 0;
		t_carrera       = g_control != "tsan" && rng() % 64 == 0;
		if (!g_ebr.Entra(1 + i)) continue;
		++t_seh_propio;
		if (sigsetjmp(t_salto, 1) == 0) {
			const BcMh::ReadSection seccion;
			std::shared_lock cat(g_catalogo); // (TableTry: CatalogRead)
			uint32_t suma = 0;
			for (int k = 0; k < 32; ++k) suma += LeePalabra(g_pagina + (rng() % 1024));
			g_sumidero.fetch_add(suma, std::memory_order_relaxed);
			g_draws.fetch_add(1);
			if (WH::t_vigiladas != 0) g_rechazadas.fetch_add(1); // (hueco: TableDrawWeave no la acepta)
		} else { // __except: sin destructores. Limpieza de mt/weaveKyty.cpp + apagado
			BcMh::SueltaSeccionesDeEsteHilo();
			g_catalogo.SueltaLecturaDeEsteHilo();
			g_excepciones.fetch_add(1);
			g_weave.store(false, std::memory_order_release);
		}
		--t_seh_propio;
		g_ebr.Sale(1 + i);
	}
}

void AvisoWeave(uint64_t ns, bool sigue) { // (mt/weaveKyty.cpp AvisoCatalogo)
	if (!sigue) return void(g_esperas_largas.fetch_add(ns >= 1'000'000 ? 1 : 0));
	if (ns >= 1'000'000) g_weave.store(false, std::memory_order_release);
}

void RenderBloqueo(uint64_t iters, uint64_t semilla) {
	std::mt19937_64 rng(semilla);
	for (uint64_t it = 0; it < iters && !g_fin.load(); ++it) {
		const uint64_t t0 = AhoraNs();
		{ std::unique_lock w(g_catalogo); } // CatalogWrite
		const uint64_t dt = AhoraNs() - t0;
		uint64_t m = g_max_espera_ns.load();
		while (dt > m && !g_max_espera_ns.compare_exchange_weak(m, dt)) {}
		g_progreso.fetch_add(1);
		switch (rng() % 4) {
		case 0: // la GPU escribe la pagina: vigilada (bandera ANTES de proteger, como el PageManager)
			if (!g_vigilada.load()) g_vigilada.store(true), (g_control == "tsan" ? 0 : mprotect(g_pagina, 4096, PROT_NONE));
			break;
		case 1: // el render la lee de vuelta
			if (g_vigilada.load()) (g_control == "tsan" ? 0 : mprotect(g_pagina, 4096, PROT_READ | PROT_WRITE)), g_vigilada.store(false);
			break;
		default: break;
		}
		if ((it & 1023u) == 0 && !g_weave.load()) g_weave.store(true); // (el test vuelve a encender el weave para seguir probando)
	}
	g_fin.store(true);
}

int Bloqueo(uint64_t semilla, uint64_t iters) {
	g_pagina = static_cast<uint32_t*>(mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
	struct sigaction sa {};
	sa.sa_sigaction = Manejador, sa.sa_flags = SA_SIGINFO | SA_NODEFER;
	sigaction(SIGSEGV, &sa, nullptr);
	TejLinea::g_aviso_espera.store(&AvisoWeave);
	std::vector<std::thread> w;
	for (uint32_t i = 0; i < 4; ++i) w.emplace_back(WorkerBloqueo, i, semilla * 11 + i);
	std::thread render(RenderBloqueo, iters, semilla);
	// Vigilante: el render tiene que avanzar.
	uint64_t visto = 0;
	auto     ultimo = steady_clock::now();
	bool     bloqueo = false;
	while (!g_fin.load()) {
		std::this_thread::sleep_for(milliseconds(20));
		const uint64_t p = g_progreso.load();
		if (p != visto) visto = p, ultimo = steady_clock::now();
		else if (steady_clock::now() - ultimo > seconds(2)) { bloqueo = true; break; }
	}
	std::printf("bloqueo semilla %llu%s%s: render %llu pasos, draws de los workers %llu (huecos por pagina vigilada %llu), faltas en un worker"
	            " recogidas (weave apagado) %llu, faltas resueltas esperando al render %llu, la mayor espera del render al catalogo %.1f us | %s\n",
	            (unsigned long long)semilla, g_control.empty() ? "" : ", control ", g_control.c_str(), (unsigned long long)g_progreso.load(),
	            (unsigned long long)g_draws.load(), (unsigned long long)g_rechazadas.load(), (unsigned long long)g_excepciones.load(),
	            (unsigned long long)g_resueltas_por_espera.load(), static_cast<double>(g_max_espera_ns.load()) / 1e3,
	            bloqueo ? "BLOQUEO (el render no avanzo en 2 s)" : "sin bloqueo");
	std::fflush(stdout);
	const bool control = g_control == "sin-arreglo";
	if (bloqueo) std::_Exit(control ? 0 : 1); // (los hilos siguen atascados: salir sin unirlos)
	render.join();
	for (auto& t: w) t.join();
	return control ? 1 : 0;
}

// ------------------------------------------------------------------------------------------------ 2) atasco
int Atasco(uint64_t semilla, uint64_t iters) {
	if (g_control != "sin-aviso") TejLinea::g_aviso_espera.store(&AvisoWeave);
	std::atomic<uint64_t> largas {0};
	std::vector<std::thread> w;
	for (uint32_t i = 0; i < 4; ++i)
		w.emplace_back([i, semilla] {
			std::mt19937_64 rng(semilla * 13 + i);
			while (!g_fin.load(std::memory_order_relaxed)) {
				if (!g_weave.load(std::memory_order_acquire)) { std::this_thread::sleep_for(microseconds(20)); continue; }
				std::shared_lock cat(g_catalogo);
				if (rng() % 2000 == 0) std::this_thread::sleep_for(milliseconds(3)); // (expropiado dentro de la draw)
				g_draws.fetch_add(1);
			}
		});
	for (uint64_t it = 0; it < iters; ++it) {
		const uint64_t t0 = AhoraNs();
		{ std::unique_lock wr(g_catalogo); }
		const uint64_t dt = AhoraNs() - t0;
		if (dt >= 1'000'000) largas.fetch_add(1);
		uint64_t m = g_max_espera_ns.load();
		while (dt > m && !g_max_espera_ns.compare_exchange_weak(m, dt)) {}
		std::this_thread::sleep_for(microseconds(5));
	}
	g_fin.store(true);
	for (auto& t: w) t.join();
	std::printf("atasco semilla %llu%s%s: %llu escrituras del render, esperas >= 1 ms %llu (la mayor %.2f ms), weave %s, draws %llu\n",
	            (unsigned long long)semilla, g_control.empty() ? "" : ", control ", g_control.c_str(), (unsigned long long)iters,
	            (unsigned long long)largas.load(), static_cast<double>(g_max_espera_ns.load()) / 1e6, g_weave.load() ? "encendido" : "APAGADO",
	            (unsigned long long)g_draws.load());
	const bool ok = largas.load() <= 4 && !g_weave.load(); // (como mucho una por worker que ya estuviera dentro al apagarse)
	return g_control.empty() ? (ok ? 0 : 1) : (largas.load() > 1 ? 0 : 1);
}

// ------------------------------------------------------------------------------------------------ 3) copia
namespace R = Libs::Graphics::Mt::Reparto;
std::vector<uint32_t> g_tablas_mem; // las tablas del "juego"
std::atomic<uint32_t> g_lento_ns {0};
uint32_t Opaco(const uint32_t*, size_t) { // (el lector va lento: un retraso por paquete)
	const uint64_t t0 = AhoraNs();
	while (AhoraNs() - t0 < g_lento_ns.load(std::memory_order_relaxed)) {}
	return 0;
}
bool TablaSi(uint64_t, uint32_t) { return true; }

int Copia(uint64_t semilla, uint64_t iters) {
	std::mt19937_64 rng(semilla);
	uint64_t max_espera = 0, abortadas = 0, dif = 0, comparadas = 0;
	std::vector<uint64_t> esperas;
	for (uint64_t it = 0; it < iters; ++it) {
		// Una DCB: NOPs y tablas 0x63 (5 palabras) que apuntan a g_tablas_mem.
		const uint32_t ntab = 8;
		g_tablas_mem.assign(ntab * 16, 0);
		for (auto& x: g_tablas_mem) x = static_cast<uint32_t>(rng());
		std::vector<uint32_t> dcb;
		std::vector<size_t>   pos;
		for (uint32_t k = 0; k < 400; ++k) {
			if (k % 50 == 7 && pos.size() < ntab) {
				const uint64_t dir = reinterpret_cast<uint64_t>(g_tablas_mem.data() + pos.size() * 16);
				pos.push_back(dcb.size());
				dcb.push_back(0xC0000000u | (3u << 16u) | (0x63u << 8u)); // tipo 3, 0x63, len 5
				dcb.push_back(static_cast<uint32_t>(dir)), dcb.push_back(static_cast<uint32_t>(dir >> 32u)), dcb.push_back(0), dcb.push_back(8u); // 8 pares = 64 B
			} else {
				dcb.push_back(0xC0000000u | (0u << 16u) | (0x10u << 8u)), dcb.push_back(0); // NOP len 2
			}
		}
		// Prueba A: la serie guarda lo que ve antes de la copia; despues IgualCon == Igual (tablas cambiadas al azar entre medias).
		R::Copia c;
		std::vector<std::vector<uint32_t>> vistos;
		for (size_t t = 0; t < pos.size(); ++t) vistos.emplace_back(g_tablas_mem.begin() + t * 16, g_tablas_mem.begin() + t * 16 + 16);
		const uint32_t cambia = static_cast<uint32_t>(rng() % (pos.size() + 1)); // (una tabla cambia ANTES de la copia: la serie vio otra)
		if (cambia < pos.size()) g_tablas_mem[cambia * 16 + rng() % 16] ^= 1u;
		g_lento_ns.store(0);
		if (!c.Toma(dcb.data(), dcb.size(), nullptr, &TablaSi)) return std::printf("copia: Toma fallo\n"), 1;
		for (size_t t = 0; t < pos.size(); ++t) {
			const uint32_t* p   = dcb.data() + pos[t];
			const uint64_t  dir = (static_cast<uint64_t>(p[1]) & 0xfffffffcu) | (static_cast<uint64_t>(p[2]) << 32u);
			// Igual "en el momento" (la memoria como la vio la serie): se pone la memoria como estaba, se compara y se devuelve.
			std::vector<uint32_t> ahora(g_tablas_mem.begin() + t * 16, g_tablas_mem.begin() + t * 16 + 16);
			std::copy(vistos[t].begin(), vistos[t].end(), g_tablas_mem.begin() + t * 16);
			const bool igual = c.Igual(p);
			std::copy(ahora.begin(), ahora.end(), g_tablas_mem.begin() + t * 16);
			// (control-igualcon: la serie guarda lo que hay DESPUES -la memoria de la copia- y no lo que vio)
			const bool con = c.IgualCon(p, dir, (p[4] & 0x3fffu) * 8u, g_control == "control-igualcon" ? ahora.data() : vistos[t].data());
			++comparadas;
			if (igual != con) ++dif;
		}
		// Prueba B: copia lenta abortada por la serie en la etiqueta (<= 50 us de espera y despues solo lo que tarda en verlo).
		std::atomic<bool> abortar {false}, copiada {false};
		g_lento_ns.store(2000); // 2 us por paquete: ~0,8 ms la DCB entera
		std::thread lector([&] {
			R::Copia c2;
			(void)c2.Toma(dcb.data(), dcb.size(), &Opaco, &TablaSi, &abortar);
			copiada.store(true, std::memory_order_release);
		});
		std::this_thread::sleep_for(microseconds(rng() % 200));
		const uint64_t t0 = AhoraNs();
		for (uint32_t n = 0; !copiada.load(std::memory_order_acquire); ++n)
			if (g_control != "sin-abortar" && AhoraNs() - t0 >= 50'000) { abortar.store(true, std::memory_order_release), ++abortadas; break; }
		while (!copiada.load(std::memory_order_acquire)) {}
		max_espera = std::max(max_espera, AhoraNs() - t0);
		esperas.push_back(AhoraNs() - t0);
		lector.join();
	}
	std::sort(esperas.begin(), esperas.end());
	const uint64_t p50 = esperas[esperas.size() / 2], p99 = esperas[esperas.size() * 99 / 100];
	std::printf("copia semilla %llu%s%s: %llu DCB, tablas comparadas despues %llu, IgualCon distinto de Igual %llu | etiqueta: copias abortadas %llu,"
	            " espera de la serie p50 %.1f us, p99 %.1f us, la mayor %.1f us (copia entera sin abortar ~800 us)\n",
	            (unsigned long long)semilla, g_control.empty() ? "" : ", control ", g_control.c_str(), (unsigned long long)iters,
	            (unsigned long long)comparadas, (unsigned long long)dif, (unsigned long long)abortadas, static_cast<double>(p50) / 1e3,
	            static_cast<double>(p99) / 1e3, static_cast<double>(max_espera) / 1e3);
	if (g_control == "sin-abortar") return p50 > 200'000 ? 0 : 1;
	if (g_control == "control-igualcon") return dif != 0 ? 0 : 1;
	return dif == 0 && p50 < 70'000 ? 0 : 1; // (50 us + un paquete de 2 us; la mayor depende del planificador de esta maquina de 2 nucleos)
}
} // namespace

int main(int argc, char** argv) {
	const std::string esc    = argc > 1 ? argv[1] : "bloqueo";
	const uint64_t    semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	const uint64_t    iters   = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 200000;
	g_control                 = argc > 4 ? argv[4] : "";
	if (esc == "bloqueo") return Bloqueo(semilla, iters);
	if (esc == "atasco") return Atasco(semilla, iters);
	if (esc == "copia") return Copia(semilla, iters);
	return 2;
}
