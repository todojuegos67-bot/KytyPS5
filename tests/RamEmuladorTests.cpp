// (ram-emulador) g++ -std=c++20 -O1 -fsanitize=address,undefined -I src tests/RamEmuladorTests.cpp -o /tmp/ramemu-t && /tmp/ramemu-t [fallo]
// Hilos (TSan): g++ -std=c++20 -O1 -fsanitize=thread -pthread -I src tests/RamEmuladorTests.cpp -o /tmp/ramemu-tt && /tmp/ramemu-tt 0 hilos
// 0 fallos sin error metido; con fallo 1..7 tiene que fallar (cada uno es un error tipico de esta logica):
//  1 el corte toma las mas NUEVAS; 2 los empates con el corte salen todos; 3 cupo sin el limite `max`; 4 cupo = vivas (olvida
//  el tope); 5 se expulsa una ya ligada; 6 se expulsa una joven; 7 el primer ligado no descuenta la viva; 8 el barrido
//  espera a pasar del tope mas que la ruta (los dos parados: la ruta no vuelve a pedir nunca).
// Prueba 1: CorteRuta / SaleRuta contra fuerza bruta (ordenar y tomar las `cupo` primeras).
// Prueba 2: un modelo del tope de la ruta como lo usa PipelineCache::EvictIdlePipelines (mismas funciones, mismas
//   condiciones), con eventos al azar: la ruta hace pipelines, los draws las ligan, pasan fotogramas, pasadas del tope,
//   otros barridos, rehechas. Invariantes: el contador `vivas` = las que tienen marca y handle; por el tope nunca sale una
//   ligada, ni una joven, ni mas de `max`, ni deja menos vivas que el tope; las que salen son las mas antiguas.
// Prueba 4: la ruta frenada por el tope (RutaLoop) y el barrido por edad (EvictIdlePipelines), fotograma a fotograma, con
//   aciertos del 0 al 90 %: las sin ligar vivas nunca pasan de tope + margen + un lote, y la ruta nunca se queda parada
//   para siempre (ni con 0 aciertos: lo viejo sale y vuelve a pedir).
// Prueba 3 (hilos): varios hilos ligan por primera vez y uno expulsa a la vez, con el mismo intercambio de la marca: la
//   cuenta final cuadra y ninguna pipeline cuenta dos veces.
#include "local/ram-emulador.h"

#include <cstdio>
#include <map>
#include <random>
#include <thread>

static int g_fallo = 0;

// Lo que hace EvictIdlePipelines con una candidata (la marca decide), con los errores metidos.
static RamEmulador::Corte Corte(std::vector<uint32_t> flips, size_t vivas, size_t tope, size_t max) {
	if (g_fallo == 1) {
		// las mas nuevas: se invierte el orden
		for (auto& f: flips) f = ~f;
		auto c = RamEmulador::CorteRuta(flips, vivas, tope, max);
		c.flip = ~c.flip;
		return c;
	}
	if (g_fallo == 3) return RamEmulador::CorteRuta(flips, vivas, tope, SIZE_MAX);
	if (g_fallo == 4) return RamEmulador::CorteRuta(flips, vivas, 0, max);
	return RamEmulador::CorteRuta(flips, vivas, tope, max);
}
static bool Sale(RamEmulador::Corte& c, uint32_t flip) {
	if (g_fallo == 1) return c.Cupo() != 0 && flip >= c.flip; // (coherente con el corte invertido)
	if (g_fallo == 2) return c.Cupo() != 0 && flip <= c.flip;
	return RamEmulador::SaleRuta(c, flip);
}

int main(int argc, char** argv) {
	g_fallo            = argc > 1 ? std::atoi(argv[1]) : 0;
	const bool   hilos = argc > 2;
	std::mt19937_64 rng(20261221);
	uint64_t casos = 0, fallos = 0;
	const auto mal = [&](const char* que) {
		if (fallos++ < 5) std::printf("FALLO: %s\n", que);
	};

	if (!hilos) {
		// ---- Prueba 1 ----
		for (int ronda = 0; ronda < 400000; ronda++) {
			const size_t n = rng() % 40;
			std::vector<uint32_t> flips(n);
			const uint32_t        rango = 1 + static_cast<uint32_t>(rng() % (rng() % 2 ? 4 : 1000)); // muchos empates o pocos
			for (auto& f: flips) f = 100 + static_cast<uint32_t>(rng() % rango);
			const size_t vivas = n + rng() % 10, tope = rng() % 50, max = rng() % 5 == 0 ? rng() % 4 : 1 + rng() % 40;
			auto         c     = Corte(flips, vivas, tope, max);
			const size_t esperado = vivas > tope ? std::min({vivas - tope, n, max}) : 0;
			auto         orden = flips;
			std::sort(orden.begin(), orden.end());
			orden.resize(esperado);
			// las candidatas en un orden cualquiera (el del mapa de pipelines)
			auto barajadas = flips;
			std::shuffle(barajadas.begin(), barajadas.end(), rng);
			std::vector<uint32_t> fuera;
			for (const auto f: barajadas)
				if (Sale(c, f)) fuera.push_back(f);
			std::sort(fuera.begin(), fuera.end());
			casos++;
			if (fuera != orden) mal("prueba 1: no salen exactamente las mas antiguas hasta el tope");
		}
		// RutaToca / RutaVuelven / ClaseDe / RutaTope: tablas.
		casos += 12;
		if (RamEmulador::RutaToca(5000, 0, false)) mal("toca sin tope");
		if (RamEmulador::RutaToca(5000, 1536, true)) mal("toca apagado");
		if (RamEmulador::RutaToca(1536 + 256, 1536, false)) mal("toca en el margen justo");
		if (!RamEmulador::RutaToca(1536 + 257, 1536, false)) mal("no toca pasado el margen");
		if (RamEmulador::RutaToca(-3, 1536, false)) mal("toca con contador negativo");
		if (RamEmulador::RutaVuelven(255, 255)) mal("vuelven sin muestra");
		if (!RamEmulador::RutaVuelven(256, 64)) mal("no vuelven con 1 de 4");
		if (RamEmulador::RutaVuelven(256, 63)) mal("vuelven con menos de 1 de 4");
		if (RamEmulador::ClaseDe(uint64_t {1017} << 20u, false) != RamEmulador::ClPools) mal("pool de 1 GiB");
		if (RamEmulador::ClaseDe(uint64_t {128} << 20u, true) != RamEmulador::ClAnillos) mal("anillo de 128");
		if (RamEmulador::ClaseDe(uint64_t {128} << 20u, false) != RamEmulador::ClGrandes) mal("128 sin apuntar");
		if (RamEmulador::ClaseDe(uint64_t {16} << 20u, false) != RamEmulador::ClMedianas ||
		    RamEmulador::ClaseDe(4096, false) != RamEmulador::ClPequenas)
			mal("medianas / pequenas");

		// ---- Prueba 2 ----
		struct P {
			bool     handle = true, remake = true;
			uint8_t  sin_ligar = 1, fuera = 0;
			uint32_t last_flip = 0;
		};
		for (int sesion = 0; sesion < 3000; sesion++) {
			std::vector<P> ps;
			int64_t        vivas = 0; // el contador (RamEmulador::Ruta::vivas)
			uint64_t       fuera = 0, rehechas = 0, ligadas = 0, hechas = 0;
			uint32_t       flip = 1000;
			const uint32_t tope = static_cast<uint32_t>(rng() % 60), edad = 5 + static_cast<uint32_t>(rng() % 20), max = 1 + static_cast<uint32_t>(rng() % 32);
			const uint32_t margen = static_cast<uint32_t>(rng() % 8);
			for (int paso = 0; paso < 300; paso++) {
				const auto que = rng() % 100;
				if (que < 35) { // la ruta hace un lote
					for (auto k = rng() % 12; k != 0; k--) {
						P p;
						p.last_flip = flip;
						p.remake    = rng() % 10 != 0;
						// (Como WarmPipelines: solo la que guarda como rehacerse nace marcada y cuenta para el tope.)
						if (p.remake) vivas++;
						else p.sin_ligar = 0;
						ps.push_back(p);
						hechas++;
					}
				} else if (que < 60 && !ps.empty()) { // un draw liga una
					auto& p     = ps[rng() % ps.size()];
					p.last_flip = flip;
					if (p.sin_ligar != 0) {
						p.sin_ligar = 0;
						if (g_fallo != 7) vivas--;
						ligadas++;
					}
					if (!p.handle && p.remake) { // rehecha en el ligado
						p.handle = true;
						if (p.fuera != 0) {
							p.fuera = 0;
							rehechas++;
						}
					}
				} else if (que < 70 && !ps.empty()) { // otro barrido se lleva una sin uso (mundo dejado / VRAM)
					auto& p = ps[rng() % ps.size()];
					if (p.handle && p.remake) {
						p.handle = false;
						if (p.sin_ligar != 0) {
							p.sin_ligar = 0;
							vivas--;
						}
					}
				} else if (que < 90) { // pasan fotogramas
					flip += 1 + static_cast<uint32_t>(rng() % 10);
				} else { // pasada del tope (EvictIdlePipelines con ruta_toca)
					if (vivas <= static_cast<int64_t>(tope) + margen) continue;
					const uint32_t below = flip > edad ? flip - edad : 0;
					std::vector<uint32_t> flips;
					size_t                cuenta = 0;
					for (const auto& p: ps) {
						if (p.sin_ligar == 0 || !p.handle) continue;
						cuenta++;
						if (p.remake && p.last_flip < below) flips.push_back(p.last_flip);
					}
					auto candidatas = flips;
					std::sort(candidatas.begin(), candidatas.end());
					auto         c        = Corte(flips, cuenta, tope, max);
					const size_t esperado = cuenta > tope ? std::min<size_t>({cuenta - tope, candidatas.size(), max}) : 0;
					std::vector<uint32_t> salen;
					size_t                ahora = 0;
					for (auto& p: ps) {
						if (!p.handle || !p.remake) continue;
						const bool ligada_mal = g_fallo == 5 && p.sin_ligar == 0 && p.last_flip < below && rng() % 50 == 0;
						const bool joven_mal  = g_fallo == 6 && p.sin_ligar != 0 && p.last_flip >= below && rng() % 50 == 0;
						if (!ligada_mal && !joven_mal) {
							if (p.sin_ligar == 0 || p.last_flip >= below || !Sale(c, p.last_flip)) continue;
						}
						// (lo que la prueba exige de cada una que sale por el tope)
						if (p.sin_ligar == 0) mal("prueba 2: sale por el tope una ya ligada");
						if (p.last_flip >= below) mal("prueba 2: sale por el tope una joven");
						salen.push_back(p.last_flip);
						if (p.sin_ligar != 0) {
							p.sin_ligar = 0;
							vivas--;
						}
						p.fuera  = 1;
						p.handle = false;
						ahora++;
					}
					fuera += ahora;
					std::sort(salen.begin(), salen.end());
					candidatas.resize(std::min(candidatas.size(), esperado));
					casos++;
					if (ahora > max) mal("prueba 2: mas de `max` en una pasada");
					if (salen != candidatas) mal("prueba 2: no salen las mas antiguas hasta el tope");
					if (cuenta - std::min(cuenta, ahora) < std::min<size_t>(cuenta, tope)) mal("prueba 2: quedan menos vivas que el tope");
				}
				// El contador cuadra siempre con las que tienen marca y handle.
				int64_t reales = 0;
				for (const auto& p: ps) reales += p.sin_ligar != 0 && p.handle ? 1 : 0;
				casos++;
				if (reales != vivas) mal("prueba 2: el contador de vivas no cuadra");
				if (rehechas > fuera) mal("prueba 2: mas rehechas que expulsadas");
				if (ligadas > hechas) mal("prueba 2: mas ligadas que hechas");
			}
		}
		// ---- Prueba 4 ----
		for (int sesion = 0; sesion < 400; sesion++) {
			const uint32_t tope = 64 + static_cast<uint32_t>(rng() % 2000), lote = 1 + static_cast<uint32_t>(rng() % 512);
			const uint32_t edad = 200 + static_cast<uint32_t>(rng() % 1000), max = 256, acierto = static_cast<uint32_t>(rng() % 10) * 10;
			std::vector<uint32_t> nacidas; // el fotograma de creacion de cada sin ligar viva
			uint64_t              hechas = 0;
			uint32_t              espera = 0, pico = 0, ultimo_lote = 0, parada = 0; // (parada: lo mas que la ruta estuvo sin pedir)
			const uint32_t        fin = 40000;
			for (uint32_t flip = 1; flip <= fin; flip++) {
				// la ruta: cada 20 fotogramas un lote, si no esta sobre el tope + margen
				if (flip % 20 == 0 && !RamEmulador::RutaToca(static_cast<int64_t>(nacidas.size()), tope, false)) {
					for (uint32_t k = 0; k < lote; k++) nacidas.push_back(flip);
					hechas += lote;
					parada      = std::max(parada, flip - ultimo_lote);
					ultimo_lote = flip;
				}
				// los draws ligan parte de las hechas (dejan de ser sin ligar)
				if (acierto != 0 && !nacidas.empty() && rng() % 100 < acierto) {
					const size_t k = rng() % nacidas.size();
					nacidas[k]     = nacidas.back();
					nacidas.pop_back();
				}
				// el barrido: cada 60 fotogramas
				const uint32_t umbral = g_fallo == 8 ? tope + RamEmulador::RutaMargen + lote + 1 : 0;
				if (flip % 60 == 0 && flip >= espera &&
				    (g_fallo == 8 ? nacidas.size() > umbral : RamEmulador::RutaToca(static_cast<int64_t>(nacidas.size()), tope, false))) {
					const uint32_t        below = flip > edad ? flip - edad : 0;
					std::vector<uint32_t> flips;
					for (const auto f: nacidas)
						if (f < below) flips.push_back(f);
					auto c = RamEmulador::CorteRuta(flips, nacidas.size(), tope, max);
					if (c.Cupo() == 0) espera = flip + 120;
					for (size_t k = 0; k < nacidas.size();) {
						if (nacidas[k] < below && RamEmulador::SaleRuta(c, nacidas[k])) {
							nacidas[k] = nacidas.back();
							nacidas.pop_back();
						} else {
							k++;
						}
					}
				}
				pico = std::max(pico, static_cast<uint32_t>(nacidas.size()));
			}
			casos += 2;
			if (pico > tope + RamEmulador::RutaMargen + lote) mal("prueba 4: mas sin ligar vivas que tope + margen + un lote");
			// (Lo mas que puede estar sin pedir: hasta que lo mas viejo cumple la edad, mas la espera del barrido sin fruto
			// (120), su periodo (60) y el de la ruta (20).)
			parada = std::max(parada, fin - ultimo_lote);
			if (hechas == 0 || parada > edad + 120 + 60 + 20 + 60) mal("prueba 4: la ruta se queda parada");
		}
	} else {
		// ---- Prueba 3 (hilos) ----
		for (int ronda = 0; ronda < 300; ronda++) {
			constexpr size_t N = 4000;
			std::vector<uint8_t>  marca(N, 1);
			std::atomic<int64_t>  vivas {static_cast<int64_t>(N)};
			std::atomic<uint64_t> ligadas {0}, fuera {0};
			const auto ligar = [&](uint64_t semilla) {
				std::mt19937_64 r(semilla);
				for (int k = 0; k < 6000; k++) {
					auto* m = &marca[r() % N];
					if (__atomic_load_n(m, __ATOMIC_RELAXED) != 0 && __atomic_exchange_n(m, uint8_t {0}, __ATOMIC_RELAXED) != 0) {
						vivas.fetch_sub(1, std::memory_order_relaxed);
						ligadas.fetch_add(1, std::memory_order_relaxed);
					}
				}
			};
			const auto expulsar = [&] {
				for (size_t i = 0; i < N; i += 3) {
					auto* m = &marca[i];
					if (__atomic_load_n(m, __ATOMIC_RELAXED) == 0) continue;
					if (__atomic_exchange_n(m, uint8_t {0}, __ATOMIC_RELAXED) == 0) continue;
					vivas.fetch_sub(1, std::memory_order_relaxed);
					fuera.fetch_add(1, std::memory_order_relaxed);
				}
			};
			std::thread a(ligar, 1 + ronda), b(ligar, 1000 + ronda), c(ligar, 2000 + ronda), d(expulsar);
			a.join();
			b.join();
			c.join();
			d.join();
			int64_t reales = 0;
			for (const auto m: marca) reales += m != 0 ? 1 : 0;
			casos++;
			if (reales != vivas.load() || ligadas.load() + fuera.load() + static_cast<uint64_t>(reales) != N)
				mal("prueba 3: la cuenta con hilos no cuadra");
		}
	}
	std::printf("ram-emulador: %llu casos, %llu fallos (error metido %d%s)\n", static_cast<unsigned long long>(casos),
	            static_cast<unsigned long long>(fallos), g_fallo, hilos ? ", hilos" : "");
	return fallos == 0 ? 0 : 1;
}
