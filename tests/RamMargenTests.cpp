// (ram-margen / ram-desglose, 12-21) Simulacion de local/ram-margen.h (el lastre de la RAM simulada que cede, el minimo
// duro del working set que se ablanda, la tabla de bloques) y de la aritmetica de local/ram-desglose.h (muestras y sumas).
// Miles de PCs al azar con invariantes, y las mismas pruebas con errores metidos a proposito: cada uno debe ser cazado.
// Sin dependencias:  g++ -std=c++20 -O2 -I src tests/RamMargenTests.cpp -o ram_margen_tests -pthread && ./ram_margen_tests
// TSan (la tabla la lee otro hilo):  g++ -std=c++20 -O1 -g -fsanitize=thread -I src tests/RamMargenTests.cpp -pthread
#include "local/ram-desglose.h"
#include "local/ram-margen.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <random>
#include <thread>
#include <vector>

using namespace RamMargen;

namespace {

struct Politica {
	std::function<uint32_t(const LastreCfg&, uint64_t, uint64_t)>                     ceder;
	std::function<uint32_t(const LastreCfg&, uint64_t, uint64_t, uint64_t, uint32_t)> crecer;
	LastreCfg                                                                         cfg {};
};

Politica Buena() {
	return {BloquesACeder, BloquesACrecer, LastreCfg {}};
}

struct Fallos {
	uint64_t cede_poco = 0, negativo = 0, sin_reserva = 0, en_pausa = 0, vaiven = 0, atascado = 0, sobra = 0;
	[[nodiscard]] uint64_t Total() const { return cede_poco + negativo + sin_reserva + en_pausa + vaiven + atascado + sobra; }
};

// Un PC: RAM total, lo que usan los demas programas y el emulador (paseos al azar con saltos), y el lastre bloqueado.
// disponible = total - demas - emulador - lastre (0 si no cabe: el PC esta paginando).
Fallos SimulaLastre(const Politica& p, uint64_t semilla, uint32_t pcs, uint32_t muestras) {
	Fallos       f;
	std::mt19937_64 rng(semilla);
	const auto   mib = [](uint64_t n) { return n * MiB; };
	for (uint32_t pc = 0; pc < pcs; pc++) {
		const uint64_t total    = mib(16384 + (rng() % 7) * 8192);              // 16..64 GB
		const uint64_t visible  = mib(8192 + (rng() % 3) * 4096);               // 8, 12 o 16 GB simulados
		const int64_t  objetivo = total > visible ? static_cast<int64_t>((total - visible) / p.cfg.bloque) : 0;
		int64_t        demas    = static_cast<int64_t>(mib(2048 + rng() % 12288));
		int64_t        emu      = static_cast<int64_t>(mib(1024 + rng() % 2048));
		int64_t        bloques  = 0;
		uint32_t       desde    = UINT32_MAX;
		uint32_t       quieto   = 0; // muestras que quedan con la demanda congelada
		bool           crecio_en_quieto = false;
		const auto     disp = [&] {
            const int64_t d = static_cast<int64_t>(total) - demas - emu - bloques * static_cast<int64_t>(p.cfg.bloque);
            return d > 0 ? static_cast<uint64_t>(d) : uint64_t {0};
		};
		for (uint32_t t = 0; t < muestras; t++) {
			if (quieto == 0) {
				// La demanda se mueve: pasos pequenos, y a veces un salto (carga de un mundo, un programa que se abre).
				emu += static_cast<int64_t>(rng() % mib(96)) - static_cast<int64_t>(mib(46));
				demas += static_cast<int64_t>(rng() % mib(64)) - static_cast<int64_t>(mib(32));
				if (rng() % 400 == 0) emu += static_cast<int64_t>(mib(rng() % 4096));
				if (rng() % 400 == 0) emu -= static_cast<int64_t>(mib(rng() % 4096));
				if (rng() % 900 == 0) demas += static_cast<int64_t>(mib(rng() % 6144));
				if (rng() % 900 == 0) demas -= static_cast<int64_t>(mib(rng() % 6144));
				emu   = std::clamp<int64_t>(emu, mib(512), mib(15000));
				demas = std::clamp<int64_t>(demas, mib(1500), mib(22000));
				if (rng() % 700 == 0) {
					quieto           = 600; // 150 s sin cambios
					crecio_en_quieto = false;
				}
			} else if (--quieto == 0) {
				// Fin de la calma: con lastre, tiene que quedar el margen; sin lastre, no hay nada mas que ceder.
				if (disp() < p.cfg.bajo && bloques > 0) f.atascado++;
			}
			if (desde != UINT32_MAX) desde++;
			const uint64_t antes = disp();
			const uint32_t n     = p.ceder(p.cfg, antes, bloques > 0 ? static_cast<uint64_t>(bloques) : 0);
			if (antes < p.cfg.bajo && bloques > 0) {
				const uint64_t hace_falta = std::min<uint64_t>(static_cast<uint64_t>(bloques),
				                                                (p.cfg.alto - antes + p.cfg.bloque - 1) / p.cfg.bloque);
				if (n < hace_falta) f.cede_poco++;
			}
			if (n != 0) {
				bloques -= n;
				desde = 0;
				if (bloques < 0) {
					f.negativo++;
					bloques = 0;
				}
				if (quieto != 0 && crecio_en_quieto) f.vaiven++;
				continue;
			}
			if (t % 20 == 0) {
				for (;;) {
					const uint64_t d = disp();
					const uint32_t g = p.crecer(p.cfg, d, static_cast<uint64_t>(bloques), static_cast<uint64_t>(objetivo), desde);
					if (g == 0) break;
					if (desde < p.cfg.pausa) f.en_pausa++;
					bloques += g;
					if (bloques > objetivo) f.sobra++;
					if (disp() < LastreCfg {}.reserva) f.sin_reserva++; // (contra la reserva buena, no la de la politica)
					if (quieto != 0) crecio_en_quieto = true;
				}
			}
		}
	}
	return f;
}

// --- El minimo duro -------------------------------------------------------------------------------------------------
struct FallosMin {
	uint64_t ablanda_mal = 0, endurece_mal = 0, tarde = 0, cuenta = 0;
	[[nodiscard]] uint64_t Total() const { return ablanda_mal + endurece_mal + tarde + cuenta; }
};
using Paso = std::function<Accion(const MinimoCfg&, MinimoEstado&, uint64_t)>;

FallosMin SimulaMinimo(const Paso& paso, uint64_t semilla, uint32_t series, uint32_t muestras) {
	FallosMin       f;
	std::mt19937_64 rng(semilla);
	const MinimoCfg c {};
	for (uint32_t s = 0; s < series; s++) {
		MinimoEstado          e {};
		std::vector<uint64_t> hist;
		uint32_t              acciones = 0, bajas_seguidas = 0;
		bool                  duro = true;
		int64_t               d    = static_cast<int64_t>(3000 * MiB);
		for (uint32_t t = 0; t < muestras; t++) {
			d += static_cast<int64_t>(rng() % (400 * MiB)) - static_cast<int64_t>(200 * MiB);
			if (rng() % 60 == 0) d = static_cast<int64_t>(rng() % (6000 * MiB));
			d = std::clamp<int64_t>(d, 0, static_cast<int64_t>(8000 * MiB));
			hist.push_back(static_cast<uint64_t>(d));
			bajas_seguidas = duro && static_cast<uint64_t>(d) < c.bajo ? bajas_seguidas + 1 : 0;
			const Accion a = paso(c, e, static_cast<uint64_t>(d));
			if (a == Accion::Ablandar) {
				acciones++;
				// Solo tras `n` muestras seguidas bajas con el minimo duro.
				bool ok = duro && hist.size() >= c.n;
				for (uint32_t k = 0; ok && k < c.n; k++) ok = hist[hist.size() - 1 - k] < c.bajo;
				if (!ok) f.ablanda_mal++;
				duro           = false;
				bajas_seguidas = 0;
			} else if (a == Accion::Endurecer) {
				acciones++;
				bool ok = !duro && hist.size() >= c.m;
				for (uint32_t k = 0; ok && k < c.m; k++) ok = hist[hist.size() - 1 - k] >= c.alto;
				if (!ok) f.endurece_mal++;
				duro = true;
			}
			// Con el minimo duro nunca mas de `n` muestras seguidas bajas sin ablandar.
			if (duro && bajas_seguidas >= c.n) f.tarde++;
			if (e.duro != duro) f.cuenta++;
		}
		if (e.cambios != acciones) f.cuenta++;
	}
	return f;
}

// --- La aritmetica del desglose -------------------------------------------------------------------------------------
struct FallosDes {
	uint64_t pesos = 0, sumas = 0;
	[[nodiscard]] uint64_t Total() const { return pesos + sumas; }
};
template <class M>
FallosDes SimulaDesglose(M&& muestras, uint64_t semilla, uint32_t casos) {
	FallosDes       f;
	std::mt19937_64 rng(semilla);
	for (uint32_t c = 0; c < casos; c++) {
		RamDesglose::Juego j;
		uint64_t           mapeado = 0, en_ram = 0, gpu_m = 0, gpu_r = 0, solo_e = 0, dos = 0;
		const uint32_t     rangos = 1 + rng() % 40;
		for (uint32_t r = 0; r < rangos; r++) {
			const uint64_t inicio = (0x200000000ull + (rng() % 0x100000) * 0x4000);
			const uint64_t tam    = (1 + rng() % 600) * 0x4000; // 16 KiB .. 9,6 MiB
			const int      clase  = static_cast<int>(rng() % RamDesglose::Clases);
			const bool     gpu    = rng() % 2 == 0;
			char           nombre[32];
			std::snprintf(nombre, sizeof(nombre), "n%u", static_cast<unsigned>(rng() % 6));
			const uint32_t ni = j.Nombre(nombre);
			uint64_t       suma = 0;
			muestras(inicio, tam, [&](uint64_t dir, uint64_t peso) {
				if (dir < inicio || dir >= inicio + tam) f.pesos++;
				const bool jg = rng() % 3 != 0, em = rng() % 4 == 0;
				suma += peso;
				j.Suma(clase, gpu, ni, peso, jg, em);
				mapeado += peso;
				if (gpu) gpu_m += peso;
				if (jg || em) {
					en_ram += peso;
					if (gpu) gpu_r += peso;
					if (em && !jg) solo_e += peso;
					if (em && jg) dos += peso;
				}
			});
			if (suma != tam) f.pesos++;
		}
		uint64_t por_nombre_m = 0, por_nombre_r = 0;
		for (const auto& n: j.nombres) {
			por_nombre_m += n.mapeado;
			por_nombre_r += n.en_ram;
		}
		if (j.Mapeado() != mapeado || j.EnRam() != en_ram || j.gpu_mapeado != gpu_m || j.gpu_en_ram != gpu_r ||
		    j.solo_emulador != solo_e || j.dos_vistas != dos || por_nombre_m != mapeado || por_nombre_r != en_ram ||
		    j.EnRam() > j.Mapeado())
			f.sumas++;
	}
	return f;
}

// --- La tabla de bloques: un hilo escribe, otros leen -----------------------------------------------------------------
uint64_t PruebaTabla(bool rota) {
	static TablaBloques tabla; // (estatica: 8 KiB de atomicos)
	std::atomic<bool>   fin {false};
	std::atomic<uint64_t> fallos {0};
	const uint64_t      fijo = 0x7ff000000000ull, nunca = 0x000056780000ull;
	tabla.Apunta(fijo);
	std::vector<std::thread> lectores;
	for (int i = 0; i < 3; i++)
		lectores.emplace_back([&] {
			while (!fin.load(std::memory_order_relaxed)) {
				if (!tabla.Es(fijo)) fallos.fetch_add(1);
				if (tabla.Es(nunca) || tabla.Es(0)) fallos.fetch_add(1);
			}
		});
	std::mt19937_64       rng(7);
	std::vector<uint64_t> mios;
	uint64_t              siguiente = 0x100000000000ull; // (lejos de `fijo` y de `nunca`: 200000 x 256 MiB no llegan)
	for (uint32_t paso = 0; paso < 400000; paso++) {
		if (mios.size() < 900 && (mios.empty() || rng() % 2 == 0)) {
			const uint64_t b = (siguiente += 0x10000000ull);
			if (!tabla.Apunta(b)) fallos.fetch_add(1); // (con huecos reutilizados nunca se agota: 900 + 1 < 1024)
			mios.push_back(b);
		} else {
			const size_t k = rng() % mios.size();
			tabla.Quita(mios[k]);
			if (rota && paso % 1000 == 0) tabla.Quita(fijo); // (error a proposito: se quita un bloque que sigue vivo)
			if (tabla.Es(mios[k])) fallos.fetch_add(1);
			mios[k] = mios.back();
			mios.pop_back();
			if (rota && paso % 1000 == 0) tabla.Apunta(fijo);
		}
		if (paso % 4096 == 0)
			for (uint64_t b: mios)
				if (!tabla.Es(b)) fallos.fetch_add(1);
	}
	fin.store(true);
	for (auto& t: lectores) t.join();
	for (uint64_t b: mios) tabla.Quita(b);
	tabla.Quita(fijo);
	return fallos.load();
}

int g_malas = 0;
void Espera(const char* que, bool ok) {
	std::printf("%s %s\n", ok ? "  ok  " : " FALLA", que);
	if (!ok) g_malas++;
}

} // namespace

int main() {
	// 1) El lastre: 3000 PCs x 6000 muestras (25 min cada uno) = 18 millones de muestras.
	{
		const auto f = SimulaLastre(Buena(), 1, 3000, 6000);
		std::printf("lastre: cede_poco %llu negativo %llu sin_reserva %llu en_pausa %llu vaiven %llu atascado %llu sobra %llu\n",
		            (unsigned long long)f.cede_poco, (unsigned long long)f.negativo, (unsigned long long)f.sin_reserva,
		            (unsigned long long)f.en_pausa, (unsigned long long)f.vaiven, (unsigned long long)f.atascado,
		            (unsigned long long)f.sobra);
		Espera("lastre: 18 M de muestras, 0 fallos", f.Total() == 0);
		// Errores a proposito.
		Politica m1 = Buena(); // redondeo hacia abajo: cede menos de lo que hace falta
		m1.ceder    = [](const LastreCfg& c, uint64_t d, uint64_t tengo) -> uint32_t {
            if (d >= c.bajo || tengo == 0) return 0;
            return static_cast<uint32_t>(std::min<uint64_t>((c.alto - d) / c.bloque - 1, tengo));
		};
		Espera("error a proposito cazado: cede de menos", SimulaLastre(m1, 1, 300, 6000).cede_poco != 0);
		Politica m2 = Buena(); // sin tope de los bloques que tiene
		m2.ceder    = [](const LastreCfg& c, uint64_t d, uint64_t tengo) -> uint32_t {
            if (d >= c.bajo || tengo == 0) return 0;
            return static_cast<uint32_t>((c.alto - d + c.bloque - 1) / c.bloque);
		};
		Espera("error a proposito cazado: suelta mas bloques de los que tiene", SimulaLastre(m2, 1, 300, 6000).negativo != 0);
		Politica m3 = Buena(); // crece sin mirar la reserva
		m3.crecer   = [](const LastreCfg& c, uint64_t d, uint64_t tengo, uint64_t obj, uint32_t desde) -> uint32_t {
            if (tengo >= obj || desde < c.pausa) return 0;
            return static_cast<uint32_t>(std::min<uint64_t>({d / c.bloque, obj - tengo, c.paso}));
		};
		Espera("error a proposito cazado: crece sin dejar la reserva", SimulaLastre(m3, 1, 300, 6000).sin_reserva != 0);
		Politica m4 = Buena(); // crece dentro de la pausa
		m4.crecer   = [](const LastreCfg& c, uint64_t d, uint64_t tengo, uint64_t obj, uint32_t) -> uint32_t {
            return BloquesACrecer(c, d, tengo, obj, UINT32_MAX);
		};
		Espera("error a proposito cazado: crece durante la pausa", SimulaLastre(m4, 1, 300, 6000).en_pausa != 0);
		Politica m5 = Buena(); // reserva por debajo del umbral de ceder: crece y cede sin parar con la demanda quieta
		m5.cfg.reserva = 256 * MiB;
		m5.cfg.pausa   = 0;
		const auto f5  = SimulaLastre(m5, 1, 300, 6000);
		Espera("error a proposito cazado: vaiven (crece y cede con la demanda quieta)", f5.vaiven != 0 || f5.sin_reserva != 0);
		Politica m6 = Buena(); // nunca cede (lo de antes): el PC se queda sin margen con lastre puesto
		m6.ceder    = [](const LastreCfg&, uint64_t, uint64_t) -> uint32_t { return 0; };
		const auto f6 = SimulaLastre(m6, 1, 300, 6000);
		Espera("error a proposito cazado: el lastre de antes (no cede) deja al PC sin margen", f6.atascado != 0 && f6.cede_poco != 0);
	}
	// 2) El minimo duro: 2000 series x 5000 muestras = 10 millones.
	{
		const auto f = SimulaMinimo(PasoMinimo, 2, 2000, 5000);
		Espera("minimo duro: 10 M de muestras, 0 fallos", f.Total() == 0);
		const Paso m1 = [](const MinimoCfg& c, MinimoEstado& e, uint64_t d) { // no pone a cero las bajas: ablanda sin ser seguidas
			if (e.duro) {
				if (d < c.bajo) e.bajas++;
				if (e.bajas >= c.n) {
					e.duro = false;
					e.bajas = 0;
					e.cambios++;
					return Accion::Ablandar;
				}
				return Accion::Nada;
			}
			return PasoMinimo(c, e, d);
		};
		Espera("error a proposito cazado: ablanda con bajas no seguidas", SimulaMinimo(m1, 2, 200, 5000).ablanda_mal != 0);
		const Paso m2 = [](const MinimoCfg& c, MinimoEstado& e, uint64_t d) { // endurece a la primera alta
			if (!e.duro && d >= c.alto) {
				e.duro = true;
				e.altas = 0;
				e.cambios++;
				return Accion::Endurecer;
			}
			return PasoMinimo(c, e, d);
		};
		Espera("error a proposito cazado: endurece sin esperar", SimulaMinimo(m2, 2, 200, 5000).endurece_mal != 0);
		const Paso m3 = [](const MinimoCfg&, MinimoEstado&, uint64_t) { return Accion::Nada; }; // nunca ablanda (lo de antes)
		Espera("error a proposito cazado: el minimo de antes (siempre duro)", SimulaMinimo(m3, 2, 200, 5000).tarde != 0);
	}
	// 3) Suelo residente y guardas: los casos reales.
	{
		const uint64_t gib = uint64_t {1} << 30u;
		Espera("suelo: PC de 16 GB real (16306 MiB) -> 6522 MiB", SueloResidente(8192 * MiB, 16306 * MiB) == 16306 * MiB / 5 * 2);
		Espera("suelo: 16 GB simulados (16384 MiB) -> 6553 MiB, no 8192", SueloResidente(8192 * MiB, 16384 * MiB) < 8192 * MiB);
		Espera("suelo: PC de 64 GB -> los 8192 pedidos", SueloResidente(8192 * MiB, 65186 * MiB) == 8192 * MiB);
		Espera("guardas: 16 GB si, 20 GiB si, 24 GB no, 64 GB no, 0 (desconocida) no",
		       GuardasPorRam(16 * gib) && GuardasPorRam(20 * gib) && !GuardasPorRam(24 * gib) && !GuardasPorRam(64 * gib) &&
		           !GuardasPorRam(0));
	}
	// 3b) Los demas programas: al juego le queda (visible - tipicos) cuando los demas ocupan mas que eso.
	{
		// El log 20261221-021153-372: 65186 MiB, 47753 disponibles, el emulador en ~1000 MiB, 16306 visibles.
		const uint64_t exc = ExcesoDeOtros(65186 * MiB, 47753 * MiB, 1000 * MiB, 4096 * MiB);
		Espera("otros: el log del reinicio (16,4 GB de otros) -> el lastre baja 12337 MiB", exc == (65186 - 47753 - 1000 - 4096) * MiB);
		Espera("otros: un PC limpio (3 GB de otros) no cambia nada; 0 = como antes",
		       ExcesoDeOtros(65186 * MiB, 61000 * MiB, 1000 * MiB, 4096 * MiB) == 0 && ExcesoDeOtros(65186 * MiB, 1000 * MiB, 0, 0) == 0);
		std::mt19937_64 rng(5);
		uint64_t        mal = 0, mal_sin_propio = 0;
		for (uint32_t i = 0; i < 1000000; i++) {
			const uint64_t total = (16384 + rng() % 49152) * MiB, visible = (8192 + rng() % 8192) * MiB;
			if (total <= visible) continue;
			const uint64_t tipicos = (2048 + rng() % 4096) * MiB, otros = (1024 + rng() % 20000) * MiB, propio = (rng() % 3000) * MiB;
			if (otros + propio >= total) continue;
			const uint64_t disponible = total - otros - propio;
			const uint64_t objetivo   = total - visible;
			const uint64_t e          = ExcesoDeOtros(total, disponible, propio, tipicos);
			const uint64_t nuevo      = objetivo - std::min(objetivo, e);
			// Lo que le queda al juego (con el suyo dentro): total - lastre - otros.
			const int64_t queda = static_cast<int64_t>(total) - static_cast<int64_t>(nuevo) - static_cast<int64_t>(otros);
			const int64_t debe  = otros > tipicos ? std::min<int64_t>(static_cast<int64_t>(visible) - static_cast<int64_t>(tipicos),
			                                                         static_cast<int64_t>(total) - static_cast<int64_t>(otros))
			                                      : static_cast<int64_t>(visible) - static_cast<int64_t>(otros);
			if (queda != debe) mal++;
			// Error a proposito: sin descontar lo propio, al juego le sobra RAM cuando ya tenia algo cargado.
			const uint64_t e2 = ExcesoDeOtros(total, disponible, 0, tipicos);
			if (static_cast<int64_t>(total) - static_cast<int64_t>(objetivo - std::min(objetivo, e2)) - static_cast<int64_t>(otros) != debe) mal_sin_propio++;
		}
		Espera("otros: 1 M de PCs al azar, al juego le queda visible - tipicos", mal == 0);
		Espera("error a proposito cazado: no descontar lo propio", mal_sin_propio != 0);
	}
	// 3c) El uso del PC simulado: propio + min(otros, tipicos), haya lo que haya abierto y sea cual sea el lastre.
	{
		std::mt19937_64 rng(11);
		uint64_t        mal = 0, mal_antes = 0;
		for (uint32_t i = 0; i < 2000000; i++) {
			const uint64_t total = (32768 + rng() % 65536) * MiB, otros = (rng() % 24000) * MiB, propio = (rng() % 15000) * MiB;
			const uint64_t lastre = (rng() % 60000) * MiB, tipicos = (2048 + rng() % 4096) * MiB;
			if (otros + propio + lastre >= total) continue;
			const uint64_t libre = total - otros - propio - lastre;
			if (UsoSimulado(total, libre, lastre, propio, tipicos) != propio + std::min(otros, tipicos)) mal++;
			if (UsoSimulado(total, libre, lastre, propio, 0) != propio + std::min(otros, tipicos)) mal_antes++; // (como antes)
		}
		Espera("uso simulado: 2 M de PCs al azar, propio + min(otros, tipicos)", mal == 0);
		Espera("error a proposito cazado: la cuenta de antes", mal_antes != 0);
		const uint64_t log = UsoSimulado(65186 * MiB, 7680 * MiB, 33024 * MiB, 13312 * MiB, 4096 * MiB);
		Espera("uso simulado: el log 212316 da 17408 MiB (13 GB del juego + 4)", log == 17408 * MiB);
	}
	// 4) El desglose: 200000 juegos al azar.
	{
		const auto f = SimulaDesglose([](uint64_t i, uint64_t t, auto&& fn) { RamDesglose::Muestras(i, t, fn); }, 3, 200000);
		Espera("desglose: 200000 casos, pesos = tamano y sumas exactas", f.Total() == 0);
		const auto mala = SimulaDesglose(
		    [](uint64_t i, uint64_t t, auto&& fn) {
			    for (uint64_t at = 0; at < t; at += RamDesglose::Paso) fn(i + at, RamDesglose::Paso); // peso fijo
		    },
		    3, 2000);
		Espera("error a proposito cazado: peso fijo de 64 KiB por muestra", mala.pesos != 0);
		Espera("clases: 2 directa, 3 flexible, 5 pila; reservas fuera",
		       RamDesglose::ClaseDe(2) == RamDesglose::Directa && RamDesglose::ClaseDe(3) == RamDesglose::Flexible &&
		           RamDesglose::ClaseDe(5) == RamDesglose::Pila && RamDesglose::ClaseDe(0) < 0 && RamDesglose::ClaseDe(1) < 0);
		Espera("GPU: 0x10 y 0x20 si, 0x03 no", RamDesglose::AccesoGpu(0x10) && RamDesglose::AccesoGpu(0x33) && !RamDesglose::AccesoGpu(0x03));
	}
	// 5) La tabla de bloques con lectores a la vez.
	{
		Espera("tabla de bloques: 400000 pasos con 3 lectores, 0 fallos", PruebaTabla(false) == 0);
		Espera("error a proposito cazado: quitar un bloque vivo", PruebaTabla(true) != 0);
	}
	std::printf(g_malas == 0 ? "TODO BIEN\n" : "HAY %d FALLOS\n", g_malas);
	return g_malas == 0 ? 0 : 1;
}
