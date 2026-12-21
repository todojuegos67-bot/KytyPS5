// Simulacion del precalentado por ruta (src/local/scene-ruta.h, KYTY_RUTA): invariantes, modelo de partida, archivo e hilos.
//   g++ -std=c++20 -O1 -g -fsanitize=address,undefined -DXXH_INLINE_ALL -I 3rdparty/xxHash \
//       -DHEADER='"../../src/local/scene-ruta.h"' tools/local/sim-scene-ruta.cpp -o sim && ./sim 300
// (y con -fsanitize=thread). Debe acabar en "OK: 0 errores". Los errores metidos a proposito que caza (cada uno, un
// cambio de una linea en una copia del header): Pedir sin marcar lo pedido, ventana con desbordamiento o un indice
// corta, NoteUse sin comprobar la escena, Load sin suma o sin identidad, Entrar sin limpiar lo pedido, lo ligado sin
// marcar, Entrar sin tope, el anillo del final sin girar, una receta contada dos veces, una receta nueva como centro,
// visitas cortas que pisan lo guardado, el final sin prioridad al reanudar y un Save que no escribe (15 de 15).
#include <unistd.h>
#include HEADER
#include <cassert>
#include <cstdio>
#include <random>
#include <set>
#include <thread>
#include <map>
static int fallos = 0;
#define CHECK(c, msg) do { if (!(c)) { if (fallos++ < 10) std::printf("FALLO: %s (linea %d)\n", msg, __LINE__); } } while (0)

struct Mundo {
	// receta -> intervalo de la ruta en que se ve
	std::vector<std::pair<int,int>> ve; int largo;
	std::vector<uint64_t> clave;
};
static Mundo Hacer(std::mt19937_64& rng, int n, int largo) {
	Mundo m; m.largo = largo;
	std::unordered_set<uint64_t> usadas;
	for (int i = 0; i < n; ++i) {
		int a, b;
		if (rng() % 20 == 0) { a = 0; b = largo; }                 // global
		else { a = int(rng() % largo); b = std::min(largo, a + 1 + int(rng() % 40)); }
		m.ve.push_back({a, b});
		uint64_t k; do k = rng() | 1; while (!usadas.insert(k).second);
		m.clave.push_back(k);
	}
	return m;
}
struct Res { uint64_t primeras = 0, fallos_sync = 0, hechas_fondo = 0, sin_usar = 0; };

// Una visita: empieza en `desde`, anda hasta `hasta`. hechas: lo que existe ya (sesion). con_ruta: usa Entrar/Pedir.
static Res Visita(Mundo& m, uint32_t escena, std::vector<uint64_t>& orden_grab, std::unordered_set<uint64_t>& etiquetas,
                  int desde, int hasta, bool primera, bool con_ruta, int retraso, std::mt19937_64& rng) {
	Res r;
	std::unordered_set<uint64_t> hechas, ligadas, fondo, pedidas_todas;
	std::unordered_map<uint64_t,int> idx; for (int i = 0; i < (int)m.clave.size(); ++i) idx[m.clave[i]] = i;
	std::vector<uint64_t> orden; std::unordered_set<uint64_t> en_orden;
	for (auto k: orden_grab) if (etiquetas.contains(k)) { orden.push_back(k); en_orden.insert(k); }
	std::vector<std::pair<int, std::vector<uint64_t>>> cola; // (tick listo, claves)
	auto recibe = [&](const std::vector<uint64_t>& v, const char* de) {
		for (auto k: v) {
			CHECK(en_orden.contains(k) || ligadas.contains(k), "clave pedida fuera del orden de la escena");
			CHECK(pedidas_todas.insert(k).second, de);
			CHECK(!ligadas.contains(k), "se pide una receta ya ligada en la visita");
		}
	};
	if (con_ruta) {
		auto seguro = SceneRuta::Entrar(escena, orden, primera, 2048);
		CHECK(seguro.size() <= 2048, "Entrar pasa del tope");
		recibe(seguro, "Entrar repite una clave");
		for (auto k: seguro) { hechas.insert(k); fondo.insert(k); } // (hecho durante la carga)
	}
	int paso = desde <= hasta ? 1 : -1, tick = 0;
	for (int p = desde; p != hasta + paso; p += paso, ++tick) {
		for (auto it = cola.begin(); it != cola.end();)
			if (it->first <= tick) { for (auto k: it->second) if (hechas.insert(k).second) fondo.insert(k); it = cola.erase(it); } else ++it;
		for (int i = 0; i < (int)m.clave.size(); ++i) {
			if (m.ve[i].first > p || m.ve[i].second < p) continue;
			const auto k = m.clave[i];
			if (!ligadas.insert(k).second) continue;
			r.primeras++;
			if (!hechas.contains(k)) { r.fallos_sync++; hechas.insert(k); }
			if (!etiquetas.contains(k)) { etiquetas.insert(k); if (std::find(orden_grab.begin(), orden_grab.end(), k) == orden_grab.end()) orden_grab.push_back(k); }
			if (con_ruta) SceneRuta::NoteUse(escena, k);
			if (con_ruta && rng() % 50 == 0) SceneRuta::NoteUse(escena + 1, k ^ 0x55); // otra escena: se ignora
		}
		if (con_ruta) {
			auto v = SceneRuta::Pedir(64);
			recibe(v, "Pedir repite una clave");
			if (!v.empty()) cola.push_back({tick + retraso, std::move(v)});
		}
	}
	r.hechas_fondo = fondo.size();
	for (auto k: fondo) if (!ligadas.contains(k)) r.sin_usar++;
	return r;
}

int main(int argc, char** argv) {
	const uint64_t casos = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200;
	std::mt19937_64 rng(12345);
	const auto file = std::filesystem::temp_directory_path() / ("ruta-sim-" + std::to_string(::getpid()) + ".ruta");
	std::filesystem::remove(file);
	SceneRuta::Activar(256, 96);
	uint64_t tot_primeras = 0, tot_sync = 0, tot_fondo = 0, tot_sin = 0, visitas = 0, tot_sync_reanuda = 0, tot_prim_reanuda = 0;
	for (uint64_t c = 0; c < casos; ++c) {
		CHECK(SceneRuta::Load(file, "id"), "Load de un archivo propio o ausente");
		Mundo m = Hacer(rng, 1500 + int(rng() % 6000), 300 + int(rng() % 700));
		const uint32_t escena = 0x02000000u + uint32_t(c % 7);
		std::vector<uint64_t> orden_grab; std::unordered_set<uint64_t> etiquetas;
		// Sesion 0 (sin ruta: la grabacion nace): de la archipiedra hasta un punto.
		int fin = int(rng() % m.largo);
		(void)Visita(m, escena, orden_grab, etiquetas, 0, fin, true, false, 0, rng);
		for (int s = 0; s < 6; ++s) {
			const bool primera = s % 2 == 0;              // sesiones: reanudar; viajes: desde 0
			const int  desde   = primera ? fin : 0;
			const int  hasta   = int(rng() % m.largo);
			const auto r = Visita(m, escena, orden_grab, etiquetas, desde, hasta, primera, true, 2, rng);
			CHECK(r.fallos_sync <= r.primeras, "mas fallos que primeras ligadas");
			tot_primeras += r.primeras; tot_sync += r.fallos_sync; tot_fondo += r.hechas_fondo; tot_sin += r.sin_usar; visitas++;
			if (primera && s >= 2) { tot_sync_reanuda += r.fallos_sync; tot_prim_reanuda += r.primeras; }
			fin = hasta;
			CHECK(SceneRuta::Save(), "Save");
			if (primera) { // fin de sesion: se relee el archivo (otro proceso)
				CHECK(SceneRuta::Load(file, "id"), "Load tras Save");
			}
		}
		// Archivo: identidad ajena y danado se rechazan y dejan vacio.
		CHECK(!SceneRuta::Load(file, "otra") || !std::filesystem::exists(file), "identidad ajena aceptada");
		if (std::filesystem::exists(file) && std::filesystem::file_size(file) > 64) {
			{ std::fstream f(file, std::ios::in | std::ios::out | std::ios::binary); f.seekp(40 + (rng() % 16)); char ch = 0; f.read(&ch, 1); f.seekp(-1, std::ios::cur); ch ^= 0x5a; f.write(&ch, 1); }
			CHECK(!SceneRuta::Load(file, "id"), "archivo danado aceptado");
			auto v = SceneRuta::Entrar(escena, {}, true, 2048);
			CHECK(v.empty(), "tras un archivo danado queda algo guardado");
		}
		std::filesystem::remove(file);
	}
	// Unidad: ventana exacta, otra escena, Entrar limpia, identidad ajena del mismo largo.
	for (int rep = 0; rep < 2000; ++rep) {
		SceneRuta::Load(file, "id");
		std::filesystem::remove(file);
		const size_t n = 1 + rng() % 3000;
		std::vector<uint64_t> orden; for (size_t i = 0; i < n; ++i) orden.push_back((rep * 100000ull + i + 1) * 0x9E3779B97F4A7C15ull | 1);
		for (int vez = 0; vez < 2; ++vez) {
			auto seguro = SceneRuta::Entrar(9, orden, vez == 0, 0);
			CHECK(seguro.empty(), "Entrar con tope 0 devuelve algo");
			const auto antes = SceneRuta::Contar().ligadas;
			SceneRuta::NoteUse(10, orden[rng() % n]); // otra escena
			CHECK(SceneRuta::Contar().ligadas == antes, "se apunta lo ligado en otra escena");
			CHECK(SceneRuta::Pedir(1u << 30).empty(), "lo ligado en otra escena pide vecinas");
			const size_t c = rng() % n;
			SceneRuta::NoteUse(9, orden[c]);
			auto v = SceneRuta::Pedir(1u << 30);
			std::set<uint64_t> got(v.begin(), v.end()), want;
			for (size_t i = c >= 96 ? c - 96 : 0; i < std::min(n, c + 257); ++i) if (i != c) want.insert(orden[i]);
			CHECK(got == want && v.size() == want.size(), "la ventana de un centro no es [c-96, c+256] sin el centro");
			SceneRuta::NoteUse(9, orden[c]);
			CHECK(SceneRuta::Pedir(1u << 30).empty(), "un centro ya servido vuelve a pedir");
			SceneRuta::NoteUse(9, 0xABCDEF0000000001ull + rep * 2 + vez); // grabada en esta sesion: no es centro
			CHECK(SceneRuta::Pedir(1u << 30).empty(), "una receta nueva de la sesion pide vecinas");
		}
		// visita larga para que Save escriba, e identidad ajena
		SceneRuta::Entrar(9, orden, false, 0);
		for (size_t i = 0; i < n; ++i) SceneRuta::NoteUse(9, orden[i]);
		CHECK(SceneRuta::Save(), "Save");
		if (n >= SceneRuta::MinVisita) {
			CHECK(std::filesystem::exists(file), "una visita larga no se guarda");
			CHECK(!SceneRuta::Load(file, "xx"), "identidad ajena (mismo largo) aceptada");
			CHECK(SceneRuta::Load(file, "id"), "Load propio");
			// lo guardado: viaje = las primeras min(n, 2048) en orden; al volver viajando se piden esas primero
			auto otra = SceneRuta::Entrar(9, orden, false, 100);
			CHECK(otra.size() == std::min<size_t>(n, 100), "Entrar no devuelve lo guardado de la llegada");
			for (size_t i = 0; i < otra.size(); ++i) CHECK(otra[i] == orden[i], "la llegada guardada no esta en su orden");
			// reanudar: lo mas nuevo del final primero (si la visita paso de la cabeza)
			SceneRuta::Load(file, "id");
			auto re = SceneRuta::Entrar(9, orden, true, 100);
			if (n > SceneRuta::MaxCabeza) CHECK(!re.empty() && re[0] == orden[n - 1], "reanudar no empieza por lo ultimo ligado");
		}
		std::filesystem::remove(file);
		SceneRuta::Load(file, "id");
	}
	// Unidad: visita mas larga que cabeza + cola (el anillo gira), y un centro cuenta una vez.
	for (int rep = 0; rep < 40; ++rep) {
		std::filesystem::remove(file);
		SceneRuta::Load(file, "id");
		const size_t n = SceneRuta::MaxCabeza + SceneRuta::MaxCola + 1 + rng() % 3000;
		std::vector<uint64_t> orden; for (size_t i = 0; i < n; ++i) orden.push_back((rep * 100000ull + i + 1) * 0x9E3779B97F4A7C15ull | 1);
		SceneRuta::Entrar(11, orden, true, 0);
		const auto c0 = SceneRuta::Contar().centros;
		for (size_t i = 0; i < n; ++i) { SceneRuta::NoteUse(11, orden[i]); SceneRuta::NoteUse(11, orden[i]); }
		CHECK(SceneRuta::Contar().centros - c0 == n, "un centro cuenta mas de una vez");
		CHECK(SceneRuta::Save() && SceneRuta::Load(file, "id"), "Save/Load de una visita larga");
		auto re = SceneRuta::Entrar(11, orden, true, 4096);
		CHECK(re.size() == 4096, "reanudar una visita larga no devuelve cabeza + cola");
		bool ok = re.size() == 4096;
		for (size_t i = 0; ok && i < 2048; ++i) ok = re[i] == orden[n - 1 - i];             // lo mas nuevo primero
		for (size_t i = 0; ok && i < SceneRuta::MaxCabeza; ++i) ok = re[2048 + i] == orden[i]; // luego la cabeza
		for (size_t i = 0; ok && i < 1024; ++i) ok = re[3072 + i] == orden[n - 2049 - i];      // luego el resto de la cola
		CHECK(ok, "reanudar: el orden de cola y cabeza no es el esperado");
	}
	std::filesystem::remove(file);
	SceneRuta::Load(file, "id");
	// Hilos: NoteUse desde 4 hilos mientras otro pide y guarda (TSan).
	{
		std::vector<uint64_t> orden; for (uint64_t i = 1; i <= 20000; ++i) orden.push_back(i * 2654435761u);
		SceneRuta::Load(file, "hilos");
		SceneRuta::Entrar(7, orden, true, 2048);
		std::atomic<bool> stop {false};
		std::vector<std::thread> ts;
		for (int t = 0; t < 4; ++t) ts.emplace_back([&, t] { std::mt19937_64 r(t); for (int i = 0; i < 200000; ++i) SceneRuta::NoteUse(7, orden[r() % orden.size()]); });
		std::set<uint64_t> vistas; bool rep = false;
		std::thread pide([&] { while (!stop) { for (auto k: SceneRuta::Pedir(64)) rep |= !vistas.insert(k).second; SceneRuta::Save(); } });
		for (auto& t: ts) t.join(); stop = true; pide.join();
		CHECK(!rep, "Pedir repite con hilos");
		std::filesystem::remove(file);
	}
	std::printf("casos %llu, visitas %llu: primeras ligadas %llu, hechas en el hilo de render %llu (%.1f %%; sin ruta 100 %%), "
	            "reanudando %.1f %%, hechas en fondo %llu, de ellas sin usar %llu (%.0f %%)\n",
	            (unsigned long long)casos, (unsigned long long)visitas, (unsigned long long)tot_primeras, (unsigned long long)tot_sync,
	            100.0 * tot_sync / std::max<uint64_t>(1, tot_primeras), 100.0 * tot_sync_reanuda / std::max<uint64_t>(1, tot_prim_reanuda),
	            (unsigned long long)tot_fondo, (unsigned long long)tot_sin, 100.0 * tot_sin / std::max<uint64_t>(1, tot_fondo));
	std::printf(fallos == 0 ? "OK: 0 errores\n" : "ERRORES: %d\n", fallos);
	return fallos != 0;
}
