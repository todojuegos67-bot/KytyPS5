// Prueba de src/local/weave-pocos-hilos.h (el codigo de verdad, incluido): la tabla de workers, el arbitro con sesiones
// simuladas del hilo de render (miles, con ruido, cargas, tirones, menus y cambios de escena) y la subida de prioridad
// con hilos (para TSan). Sale con 1 si algo falla.
//   g++ -std=c++20 -O2 -pthread -I src/local tools/weave-pocos-hilos-test.cpp -o /tmp/t && /tmp/t
//   g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src/local tools/weave-pocos-hilos-test.cpp -o /tmp/tt && /tmp/tt 2000
// tools/weave-pocos-hilos-mutantes.sh mete errores a proposito en una copia del header y comprueba que esto los caza.
#include "weave-pocos-hilos.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

using namespace Weave::PocosHilos;

static int g_fail = 0;
#define CHECK(cond, ...)                                                                                                \
	do {                                                                                                                \
		if (!(cond)) {                                                                                                  \
			if (++g_fail <= 20) {                                                                                       \
				std::printf("FALLO %s:%d: %s: ", __FILE__, __LINE__, #cond);                                            \
				std::printf(__VA_ARGS__);                                                                               \
				std::printf("\n");                                                                                      \
			}                                                                                                           \
		}                                                                                                               \
	} while (0)

// --- La tabla ---
static void Tabla() {
	for (uint32_t cpus = 0; cpus <= 64; ++cpus) {
		const uint32_t antes = cpus > 8 ? std::min(8u, cpus - 8) : 0u; // (la AutoWorkers de antes, weave.cpp)
		CHECK(AutoWorkers(cpus, false) == antes, "sin pocos, %u CPUs: %u, antes %u", cpus, AutoWorkers(cpus, false), antes);
		if (cpus >= 12) CHECK(AutoWorkers(cpus, true) == antes, "12 o mas como antes: %u CPUs", cpus);
		CHECK(!Pocos(cpus, false), "sin la tabla nunca pocos");
		CHECK(Pocos(cpus, true) == (cpus < 12), "pocos con menos de 12");
	}
	const uint32_t want[][2] = {{4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 2}, {9, 2}, {10, 3}, {11, 3}, {12, 4}, {16, 8}, {24, 8}};
	for (const auto& w: want)
		CHECK(AutoWorkers(w[0], true) == w[1], "%u CPUs: %u workers, se queria %u", w[0], AutoWorkers(w[0], true), w[1]);
	CHECK(AutoWorkers(10, true, 2) == 2, "tope de workers");
}

// --- El arbitro: una sesion simulada ---
// El hilo de render: busy = base * escena * (1 - gana si el weave va) + ruido; el fotograma, con tope de 60 fps si
// `tope`, si no el busy mas lo del juego. 12 envios por fotograma; el arbitro decide en cada envio si el weave va.
struct Sesion {
	double gana        = 0.10;  // lo que gana de verdad el hilo de render con el weave (fraccion)
	double pierde_fps  = 0.0;   // con el weave, el fotograma (juego) empeora en esta fraccion
	double base_ms     = 12.0;  // hilo de render sin weave
	double ruido       = 0.03;  // ruido por fotograma (fraccion, normal)
	double draws       = 10000; // draws por fotograma
	bool   tope        = true;  // 60 fps clavados
	double p_tiron     = 0.0;   // probabilidad por fotograma de un fotograma de 80 ms (carga)
	double deriva      = 0.0;   // la escena cambia su coste x e^(deriva) cada 1000 fotogramas (camara que se mueve)
	uint32_t menu_hasta = 0;    // fotogramas de menu (pocos draws) al principio
	uint32_t fotogramas = 12000;
};
struct Resultado {
	Phase    fase;
	uint32_t pares_buenos, pares_malos;
	uint64_t fotogramas_sin_weave_tras_decidir = 0;
	uint64_t cambios                           = 0; // encendido <-> apagado
};

static Resultado Simula(const Sesion& s, uint64_t seed, Settings settings = {}) {
	std::mt19937_64                  rnd(seed);
	std::normal_distribution<double> n01(0.0, 1.0);
	std::uniform_real_distribution<double> u01(0.0, 1.0);
	Arbiter                          arbiter(settings);
	std::vector<int64_t>             flip_times(1, 0);
	Sample                           sample;
	bool                             on = true, decided = false;
	Resultado                        r {};
	const auto max_frame = [&](uint64_t from, uint64_t to) {
		int64_t longest = 0;
		for (uint64_t f = from + 1; f < to && f < flip_times.size(); ++f)
			longest = std::max(longest, flip_times[f] - flip_times[f - 1]);
		return longest;
	};
	for (uint32_t frame = 0; frame < s.fotogramas; ++frame) {
		const bool   menu   = frame < s.menu_hasta;
		const double escena = std::exp(s.deriva * frame / 1000.0);
		double       busy   = (menu ? 2.0 : s.base_ms * escena) * (on ? 1.0 - s.gana : 1.0) * (1.0 + s.ruido * n01(rnd));
		busy                = std::max(busy, 0.1);
		double frame_ms     = s.tope ? std::max(busy, 16.667) : busy + 1.0;
		if (on && !menu) frame_ms *= 1.0 + s.pierde_fps;
		if (u01(rnd) < s.p_tiron) frame_ms = std::max(frame_ms, 80.0), busy = std::max(busy, 30.0);
		const double draws = menu ? 300.0 : s.draws * (1.0 + 0.02 * n01(rnd));
		// 12 envios repartidos en el fotograma; el arbitro mira en cada uno.
		for (int sub = 0; sub < 12; ++sub) {
			sample.now_ns += static_cast<int64_t>(frame_ms * 1e6 / 12);
			sample.idle_ns += static_cast<int64_t>((frame_ms - busy) * 1e6 / 12);
			sample.draws += static_cast<uint64_t>(draws / 12);
			if (sub == 11) {
				++sample.flips;
				flip_times.push_back(sample.now_ns);
			}
			const bool want = arbiter.Feed(sample, max_frame);
			if (want != on) ++r.cambios;
			on = want;
			if (arbiter.Current() == Phase::TurnedOff) decided = true;
		}
		if (decided && !on) ++r.fotogramas_sin_weave_tras_decidir;
	}
	r.fase         = arbiter.Current();
	r.pares_buenos = arbiter.GoodPairs();
	r.pares_malos  = arbiter.BadPairs();
	return r;
}

static void ArbitroCasos() {
	Sesion s;
	// Gana claro: encendido.
	for (uint64_t seed = 1; seed <= 50; ++seed) {
		s      = {};
		s.gana = 0.15;
		CHECK(Simula(s, seed).fase == Phase::KeptOn, "gana 15 %%, semilla %llu", (unsigned long long)seed);
	}
	// No gana, pierde o casi nada: apagado.
	for (const double g: {-0.10, -0.02, 0.0, 0.01}) {
		for (uint64_t seed = 1; seed <= 50; ++seed) {
			s      = {};
			s.gana = g;
			const auto r = Simula(s, seed);
			CHECK(r.fase == Phase::TurnedOff, "gana %.2f, semilla %llu: fase %d", g, (unsigned long long)seed, (int)r.fase);
			CHECK(r.fotogramas_sin_weave_tras_decidir > 0, "apagado de verdad tras decidir");
		}
	}
	// Gana el hilo de render pero el juego va mas lento (sin tope): apagado.
	for (uint64_t seed = 1; seed <= 30; ++seed) {
		s            = {};
		s.gana       = 0.10;
		s.tope       = false;
		s.base_ms    = 8.0;
		s.pierde_fps = 0.30; // (el fotograma sube mas de lo que baja el render)
		CHECK(Simula(s, seed).fase == Phase::TurnedOff, "pierde fps, semilla %llu", (unsigned long long)seed);
	}
	// Menus al principio (pocos draws): no decide en el menu.
	for (uint64_t seed = 1; seed <= 30; ++seed) {
		s            = {};
		s.gana       = 0.12;
		s.menu_hasta = 6000;
		const auto r = Simula(s, seed);
		CHECK(r.fase == Phase::KeptOn, "menu y luego partida, semilla %llu: fase %d", (unsigned long long)seed, (int)r.fase);
		s.fotogramas = 5000; // (solo menu: sigue encendido, sin pares)
		const auto m = Simula(s, seed);
		CHECK(m.fase == Phase::Looking && m.pares_buenos == 0 && m.cambios == 0, "solo menu: sin tocar nada");
	}
	// Cargas y tirones: esos pares no cuentan, y aun asi decide bien.
	for (uint64_t seed = 1; seed <= 30; ++seed) {
		s         = {};
		s.gana    = 0.12;
		s.p_tiron = 0.004;
		const auto r = Simula(s, seed);
		CHECK(r.fase == Phase::KeptOn || r.fase == Phase::GaveUp, "con tirones, semilla %llu: fase %d", (unsigned long long)seed,
		      (int)r.fase);
		s.gana = -0.05;
		const auto o = Simula(s, seed);
		CHECK(o.fase == Phase::TurnedOff || o.fase == Phase::GaveUp, "con tirones y perdiendo, semilla %llu: fase %d",
		      (unsigned long long)seed, (int)o.fase);
	}
	// Tirones todo el rato: no empieza pares (o se rinde) y sigue encendido, sin cambiar para siempre.
	{
		s           = {};
		s.p_tiron   = 0.2;
		s.fotogramas = 60000;
		const auto r = Simula(s, 7);
		CHECK(r.fase == Phase::GaveUp || (r.fase == Phase::Looking && r.pares_buenos == 0), "siempre tirones: no decide (fase %d)",
		      (int)r.fase);
		CHECK(r.cambios < 2 * 2 * 26, "cambios acotados: %llu", (unsigned long long)r.cambios);
	}
	// Deriva de la escena (sube el coste con el tiempo) y weave que no gana: el orden ABBA no se deja engañar.
	for (uint64_t seed = 1; seed <= 50; ++seed) {
		s        = {};
		s.gana   = 0.0;
		s.deriva = 0.5;
		s.base_ms = 5.0;
		const auto r = Simula(s, seed);
		CHECK(r.fase == Phase::TurnedOff, "deriva sin ganancia, semilla %llu: fase %d", (unsigned long long)seed, (int)r.fase);
	}
	// Y con la escena bajando de coste: sin ABBA la ventana con weave (la segunda) pareceria ganar.
	for (uint64_t seed = 1; seed <= 50; ++seed) {
		s        = {};
		s.gana   = 0.0;
		s.deriva = -0.5;
		s.base_ms = 12.0;
		const auto r = Simula(s, seed);
		CHECK(r.fase == Phase::TurnedOff, "deriva a la baja sin ganancia, semilla %llu: fase %d", (unsigned long long)seed,
		      (int)r.fase);
	}
	// Escena que cambia de golpe a mitad de un par (otra carga de draws): ese par no vale.
	{
		Settings st;
		Arbiter  a(st);
		Sample   x;
		const auto mf = [](uint64_t, uint64_t) { return int64_t {16'000'000}; };
		bool       on = true;
		uint32_t   frames = 0;
		while (a.Current() != Phase::Testing && frames < 5000) {
			x.flips += 1, x.now_ns += 16'666'667, x.idle_ns += 6'000'000, x.draws += 10000, ++frames;
			on = a.Feed(x, mf);
		}
		CHECK(a.Current() == Phase::Testing, "empieza un par");
		while (a.LastEvent() == Event::None && frames < 10000) {
			const uint64_t d = on ? 10000 : 7500; // (la ventana sin weave ve un 25 % menos de draws)
			x.flips += 1, x.now_ns += 16'666'667, x.idle_ns += 6'000'000, x.draws += d, ++frames;
			on = a.Feed(x, mf);
		}
		CHECK(a.LastEvent() == Event::PairBad, "escena distinta en el par: no valido (evento %d)", (int)a.LastEvent());
	}
}

// Miles de sesiones al azar: nunca se queda encendido si no gana (o pierde fps), y casi nunca se apaga si gana claro.
static void ArbitroAzar(uint32_t sesiones) {
	std::mt19937_64                        rnd(12345);
	std::uniform_real_distribution<double> u(0.0, 1.0);
	uint32_t falso_on = 0, falso_off = 0, claros = 0, malos = 0, rendidos = 0;
	for (uint32_t i = 0; i < sesiones; ++i) {
		Sesion s;
		s.gana       = -0.15 + 0.45 * u(rnd);
		s.ruido      = 0.01 + 0.06 * u(rnd);
		s.base_ms    = 6.0 + 14.0 * u(rnd);
		s.tope       = u(rnd) < 0.6;
		s.p_tiron    = u(rnd) < 0.3 ? 0.003 * u(rnd) : 0.0;
		s.deriva     = (u(rnd) - 0.5) * 0.08;
		s.menu_hasta = u(rnd) < 0.3 ? static_cast<uint32_t>(4000 * u(rnd)) : 0;
		s.pierde_fps = u(rnd) < 0.2 ? 0.05 + 0.2 * u(rnd) : 0.0;
		if (s.tope) s.pierde_fps = 0.0; // (con tope el fotograma esta clavado)
		s.fotogramas = 14000;
		const auto r = Simula(s, 1000 + i);
		if (r.fase == Phase::GaveUp) ++rendidos;
		// Sin tope, que el render baje un X % no da el mismo X % de fotograma: lo que pierde el juego manda.
		const double frame_change = s.tope ? 0.0 : (1.0 + s.pierde_fps) * (1.0 - s.gana * s.base_ms / (s.base_ms + 1.0)) - 1.0;
		const bool   no_gana      = s.gana <= 0.0 || frame_change > 0.02;
		const bool   gana_claro   = s.gana >= 0.08 && s.pierde_fps == 0.0;
		if (no_gana && r.fase == Phase::KeptOn) ++falso_on;
		if (gana_claro) {
			++claros;
			if (r.fase == Phase::TurnedOff) ++falso_off;
		}
		if (r.fase == Phase::Warm) ++malos;
	}
	std::printf("arbitro al azar: %u sesiones, encendido sin ganar %u, apagado ganando claro %u de %u, rendido %u\n", sesiones,
	            falso_on, falso_off, claros, rendidos);
	CHECK(falso_on == 0, "se quedo encendido sin ganar en %u sesiones", falso_on);
	CHECK(falso_off * 200 <= claros, "se apago ganando claro en %u de %u", falso_off, claros);
	CHECK(malos == 0, "sin salir del calentamiento %u", malos);
}

// --- La subida de prioridad: hilos que esperan (Up ... Down) a workers; un set falso guarda la prioridad de cada uno.
// Mientras una espera esta entre su Up y su Down, su worker tiene que estar subido; al final todos abajo.
static void Subidas(uint32_t rondas) {
	constexpr uint32_t                  W = 8;
	Boosts<W>                           boosts;
	std::array<std::atomic<int>, W>     prio {};   // 0 baja, 1 alta (lo que dejo el ultimo set)
	std::array<std::atomic<int>, W>     dentro {}; // esperas entre Up y Down
	std::atomic<uint32_t>               mal {0};
	const auto set = [&](uint32_t w, bool up) { prio[w].store(up ? 1 : 0, std::memory_order_relaxed); };
	std::vector<std::thread> holders;
	for (uint32_t h = 0; h < 6; ++h)
		holders.emplace_back([&, h] {
			std::mt19937 rnd(h * 7919u + 1u);
			for (uint32_t i = 0; i < rondas; ++i) {
				const uint32_t w = rnd() % W;
				boosts.Up(w, set);
				dentro[w].fetch_add(1);
				if (prio[w].load(std::memory_order_relaxed) != 1) mal.fetch_add(1);
				if ((rnd() & 3u) == 0) std::this_thread::yield();
				if (prio[w].load(std::memory_order_relaxed) != 1) mal.fetch_add(1);
				dentro[w].fetch_sub(1);
				boosts.Down(w, set);
			}
		});
	for (auto& t: holders)
		t.join();
	uint32_t altos = 0;
	for (uint32_t w = 0; w < W; ++w)
		altos += prio[w].load() + boosts.Count(w);
	std::printf("subidas: %u esperas, subido mientras se espera mal %u, al final arriba %u\n", 6 * rondas, mal.load(), altos);
	CHECK(mal.load() == 0, "un worker bajado mientras se le esperaba (%u)", mal.load());
	CHECK(altos == 0, "workers que quedaron subidos (%u)", altos);
	// Down sin Up no baja nada ni rompe la cuenta.
	boosts.Down(3, set);
	CHECK(boosts.Count(3) == 0, "Down de mas");
}

int main(int argc, char** argv) {
	const uint32_t n = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 20000;
	Tabla();
	ArbitroCasos();
	ArbitroAzar(n / 4 + 1);
	Subidas(n * 10);
	std::printf("%s (%d fallos)\n", g_fail == 0 ? "BIEN" : "MAL", g_fail);
	return g_fail == 0 ? 0 : 1;
}
