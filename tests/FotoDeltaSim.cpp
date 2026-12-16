// (int-weave-c, docs §40) Foto por delta (mt/fotoDelta.h): la foto reconstruida es BYTE A BYTE la foto completa.
//   g++ -std=c++20 -O2 -pthread -I src tests/FotoDeltaSim.cpp -o /tmp/fotodelta && /tmp/fotodelta [draws] [semilla]
//   (TSan) g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/FotoDeltaSim.cpp -o /tmp/fotodelta_t && /tmp/fotodelta_t hilos
// Estado modelo del MISMO tamano que Mt::Foto::Estado en MSVC (6928 B) con relleno (bool/uint8 sueltos) para probar que
// el relleno tambien sale exacto. Cambios por draw realistas (por bloques: user data, registros de contexto, direcciones
// de shader, indices/instancias; a veces un CLEAR_STATE o un push/pop de contexto entero; dispatches entre draws).
// Lectura: en orden (como T recorre su tramo), a saltos al azar (otro tramo, la serie con VERIFICA) y un lector que vive
// de una DCB a la siguiente. Controles (deben dar diferencias): 1 delta sin un campo, 2 base de otra DCB, 3 lector que no
// mira la generacion. Modo `hilos`: escritor + 3 lectores con publicacion release/acquire, como Pasada::publicadas.
// Velocidad: la foto entera en memoria fria (lo de antes) contra Toma en caliente + Apunta.
#include "graphics/guest_gpu/mt/fotoDelta.h"

#include <atomic>
#include <cstddef>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {
struct Ctx { uint32_t r[620]; };
struct Est {
	Ctx      ctx, saved;
	uint32_t ucfg[120];
	uint32_t sh[354];
	bool     pushed;          // (relleno detras)
	uint8_t  marker;
	uint32_t ints[6];
	uint64_t addrs[4];
	bool     pred;            // (relleno detras)
};
static_assert(sizeof(Est) == 6928, "el tamano de MSVC");
using Delta = Libs::Graphics::Mt::Foto::DeltaDe<Est, 65536>;

struct Gen {
	std::mt19937_64 rng;
	Est             s {};
	uint64_t        saved_gen = 0, visto = 0; // (m_foto_saved_gen y Pasada::saved_gen)
	bool            control_sin_gen = false;  // control 4: una escritura del contexto guardado sin subir el contador
	explicit Gen(uint64_t semilla): rng(semilla) {
		std::memset(&s, 0, sizeof s);
		for (auto& w: s.ctx.r) w = static_cast<uint32_t>(rng());
	}
	uint32_t R(uint32_t n) { return static_cast<uint32_t>(rng() % n); }
	// Un paso de estado (lo que hacen los paquetes entre dos draws). Devuelve si es dispatch.
	bool Paso() {
		const uint32_t t = R(1000);
		auto           set = [&](uint32_t* base, uint32_t n, uint32_t desde, uint32_t cuantos) {
            for (uint32_t k = 0; k < cuantos; ++k) base[(desde + k) % n] = static_cast<uint32_t>(rng());
		};
		set(s.sh, 354, 40 + R(32), 4 + R(12)); // user data de la etapa
		if (R(3) == 0) set(s.sh, 354, R(354), 2);               // direccion de shader
		if (R(2) == 0) set(s.ctx.r, 620, R(620), 1 + R(10));     // registros de contexto
		if (R(4) == 0) s.ints[R(6)] = static_cast<uint32_t>(rng()), s.addrs[R(4)] = rng();
		if (t < 5) std::memset(&s.ctx, 0, sizeof s.ctx);        // CLEAR_STATE
		else if (t < 15) std::swap(s.ctx, s.saved), s.pushed = !s.pushed, saved_gen += control_sin_gen ? 0 : 1; // push/pop
		else if (t < 60) set(s.ucfg, 120, R(120), 1 + R(40));
		if (R(50) == 0) s.marker = static_cast<uint8_t>(rng()), s.pred = !s.pred;
		return R(4) == 0;
	}
	// Como FotoMtTomaDelta del emulador: los escalares a Actual() y los bloques grandes leidos de su sitio (sin copia).
	uint64_t ApuntaTramos(Delta& d, uint32_t i) {
		Est& e = d.Actual();
		e.pushed = s.pushed, e.marker = s.marker, e.pred = s.pred;
		std::memcpy(e.ints, s.ints, sizeof e.ints), std::memcpy(e.addrs, s.addrs, sizeof e.addrs);
		// (como FotoMtTomaDelta: el contexto guardado solo en la clave o si su contador cambio)
		const bool   saved = i % Delta::Clave == 0 || saved_gen != visto;
		visto              = saved_gen;
		Delta::Tramo t[5];
		size_t       nt = 0;
		t[nt++] = {offsetof(Est, ctx), sizeof(Ctx), &s.ctx};
		if (saved) t[nt++] = {offsetof(Est, saved), sizeof(Ctx), &s.saved};
		t[nt++] = {offsetof(Est, ucfg), sizeof s.ucfg, s.ucfg};
		t[nt++] = {offsetof(Est, sh), sizeof s.sh, s.sh};
		t[nt++] = {offsetof(Est, pushed), sizeof(Est) - offsetof(Est, pushed), nullptr};
		return d.Apunta(i, t, nt);
	}
	// Toma "como FotoMtToma": campo a campo (el relleno del destino queda como estaba: basura distinta en cada foto).
	void Toma(Est& e) {
		e.ctx = s.ctx, e.saved = s.saved;
		std::memcpy(e.ucfg, s.ucfg, sizeof e.ucfg), std::memcpy(e.sh, s.sh, sizeof e.sh);
		e.pushed = s.pushed, e.marker = s.marker, e.pred = s.pred;
		std::memcpy(e.ints, s.ints, sizeof e.ints), std::memcpy(e.addrs, s.addrs, sizeof e.addrs);
	}
};

int Secuencial(uint64_t draws, uint64_t semilla, int control) {
	auto            d = std::make_unique<Delta>();
	auto            otro = std::make_unique<Delta>();
	Gen             g(semilla);
	std::mt19937_64 r(semilla * 7 + 1);
	auto            lec = std::make_unique<Delta::Lector>(), lec_vivo = std::make_unique<Delta::Lector>(), salto = std::make_unique<Delta::Lector>();
	if (control == 3) lec_vivo->prueba_sin_generacion = true;
	g.control_sin_gen = control == 4;
	std::vector<Est> completas;
	uint64_t         hechos = 0, dif = 0, comparadas = 0, bytes = 0, dcbs = 0;
	while (hechos < draws) {
		const uint32_t n = 1 + static_cast<uint32_t>(r() % (r() % 8 == 0 ? 20000 : 3000));
		completas.resize(n);
		// relleno distinto en cada DCB
		std::memset(static_cast<void*>(&d->Actual()), static_cast<int>(dcbs * 37 + 11), sizeof(Est));
		for (uint32_t i = 0; i < n; ++i) {
			(void)g.Paso();
			if (control == 4 || (control != 1 && dcbs % 2 == 1)) { // (por tramos, como el emulador)
				bytes += g.ApuntaTramos(*d, i);
				// la completa de verdad: los bloques de su sitio + la cola de Actual (lo que FotoMtToma daria)
				Est ref;
				std::memcpy(static_cast<void*>(&ref), &d->Actual(), sizeof(Est));
				ref.ctx = g.s.ctx, ref.saved = g.s.saved;
				std::memcpy(ref.ucfg, g.s.ucfg, sizeof ref.ucfg), std::memcpy(ref.sh, g.s.sh, sizeof ref.sh);
				completas[i] = ref;
				++comparadas, dif += std::memcmp(&d->Vigente(), &ref, sizeof(Est)) != 0;
				continue;
			}
			g.Toma(d->Actual());
			if (control == 1) // delta sin un campo: la pasada "olvida" ints[2] (no lo compara ni lo guarda)
				if (i % Delta::Clave != 0) {
					const Est& prev = lec->En(*d, i - 1);
					d->Actual().ints[2] = prev.ints[2];
				}
			Est full;
			std::memcpy(static_cast<void*>(&full), &d->Actual(), sizeof(Est));
			if (control == 1) full.ints[2] = g.s.ints[2]; // (la completa si lo tiene)
			completas[i] = full;
			bytes += d->Apunta(i);
		}
		if (control == 2) { // base de otra DCB: la clave 0 de otra DCB + los deltas de esta
			for (uint32_t i = 0; i < std::min<uint32_t>(n, 64); ++i) { otro->Actual() = completas[i]; otro->Actual().ctx.r[3] ^= 1; (void)otro->Apunta(i); }
			Est s = lec->En(*otro, 0);
			for (uint32_t i = 1; i < std::min<uint32_t>(n, 64); ++i) {
				const Est& b = lec->En(*d, i); // (deltas reales de esta DCB: aplicados a una base ajena)
				(void)b;
			}
			for (uint32_t i = 0; i < std::min<uint32_t>(n, 64); ++i) {
				// reconstruccion con la base equivocada
				Est x = s;
				const Est& real = lec->En(*d, i);
				const Est& clave = lec->En(*d, 0);
				const auto* a = reinterpret_cast<const uint32_t*>(&real);
				const auto* c0 = reinterpret_cast<const uint32_t*>(&clave);
				auto* xx = reinterpret_cast<uint32_t*>(&x);
				for (uint32_t w = 0; w < Delta::Palabras; ++w) if (a[w] != c0[w]) xx[w] = a[w];
				++comparadas, dif += std::memcmp(&x, &completas[i], sizeof(Est)) != 0;
			}
		}
		// en orden (T)
		for (uint32_t i = 0; i < n; ++i) ++comparadas, dif += std::memcmp(&lec->En(*d, i), &completas[i], sizeof(Est)) != 0;
		// a saltos (otro tramo / la serie)
		for (uint32_t k = 0; k < std::min<uint32_t>(n, 2000); ++k) {
			const uint32_t i = static_cast<uint32_t>(r() % n);
			++comparadas, dif += std::memcmp(&salto->En(*d, i), &completas[i], sizeof(Est)) != 0;
		}
		// un lector que viene de la DCB anterior: su primera foto (y unas pocas)
		for (uint32_t i = 1; i < std::min<uint32_t>(n, 4); ++i) ++comparadas, dif += std::memcmp(&lec_vivo->En(*d, i), &completas[i], sizeof(Est)) != 0;
		(void)lec_vivo->En(*d, 0); // (la proxima DCB lee 1..3: mismo grupo, por delante)
		hechos += n, ++dcbs;
	}
	std::printf("  control %d: draws %llu en %llu DCB, comparadas %llu, DIFERENCIAS %llu, bytes/foto %.1f (completa %zu: %.2f %%)\n", control,
	            static_cast<unsigned long long>(hechos), static_cast<unsigned long long>(dcbs), static_cast<unsigned long long>(comparadas),
	            static_cast<unsigned long long>(dif), static_cast<double>(bytes) / static_cast<double>(hechos), sizeof(Est),
	            100.0 * static_cast<double>(bytes) / static_cast<double>(hechos) / sizeof(Est));
	return dif == 0 ? 0 : 1;
}

// Escritor + 3 lectores (TSan): publicadas con release, lectores con acquire; cada lector compara con la completa.
int Hilos(uint64_t dcbs_n, uint64_t semilla) {
	auto                  d = std::make_unique<Delta>();
	std::vector<Est>      completas(4096);
	std::atomic<uint32_t> publicadas {0};
	std::atomic<uint64_t> dif {0}, comparadas {0};
	std::atomic<int>      fase {0}; // par: DCB en curso; lectores dentro: `dentro`
	std::atomic<int>      dentro {0};
	std::atomic<bool>     fin {false};
	Gen                   g(semilla);
	auto lector = [&](int id) {
		auto            l = std::make_unique<Delta::Lector>();
		std::mt19937_64 r(semilla + static_cast<uint64_t>(id));
		while (!fin.load(std::memory_order_acquire)) {
			dentro.fetch_add(1, std::memory_order_seq_cst);
			if (fase.load(std::memory_order_seq_cst) % 2 == 0) {
				const uint32_t n = publicadas.load(std::memory_order_acquire);
				if (n != 0) {
					const uint32_t i = id == 0 ? static_cast<uint32_t>(r() % n) : n - 1 - static_cast<uint32_t>(r() % std::min<uint32_t>(n, 70));
					comparadas.fetch_add(1, std::memory_order_relaxed);
					if (std::memcmp(&l->En(*d, i), &completas[i], sizeof(Est)) != 0) dif.fetch_add(1, std::memory_order_relaxed);
				}
			}
			dentro.fetch_sub(1, std::memory_order_seq_cst);
		}
	};
	std::vector<std::thread> ts;
	for (int k = 0; k < 3; ++k) ts.emplace_back(lector, k);
	for (uint64_t c = 0; c < dcbs_n; ++c) {
		const uint32_t n = 1 + static_cast<uint32_t>(g.rng() % 4096);
		for (uint32_t i = 0; i < n; ++i) {
			(void)g.Paso();
			const bool mal = std::getenv("FOTO_CONTROL_TSAN") != nullptr; // control: publicar ANTES de apuntar
			if (mal) publicadas.store(i + 1, std::memory_order_release);
			g.Toma(d->Actual());
			std::memcpy(static_cast<void*>(&completas[i]), &d->Actual(), sizeof(Est));
			(void)d->Apunta(i);
			if (!mal) publicadas.store(i + 1, std::memory_order_release);
		}
		// fin de la DCB (FotoMtTermina): nadie dentro antes de reutilizar
		fase.fetch_add(1, std::memory_order_seq_cst);
		while (dentro.load(std::memory_order_seq_cst) != 0) std::this_thread::yield();
		publicadas.store(0, std::memory_order_relaxed);
		fase.fetch_add(1, std::memory_order_seq_cst);
	}
	fin.store(true, std::memory_order_release);
	for (auto& t: ts) t.join();
	std::printf("  hilos: %llu DCB, comparadas %llu, DIFERENCIAS %llu\n", static_cast<unsigned long long>(dcbs_n),
	            static_cast<unsigned long long>(comparadas.load()), static_cast<unsigned long long>(dif.load()));
	return dif.load() == 0 ? 0 : 1;
}

void Velocidad(uint64_t semilla) {
	using Reloj = std::chrono::steady_clock;
	constexpr uint32_t N = 11913, Fotogramas = 60; // (log 061043: fotos por fotograma)
	Gen                g(semilla);
	// antes: una Foto entera por draw (Foto ~7,1 KB: Estado + rastro + campos) en su objeto
	struct FotoVieja { uint8_t cab[96]; Est e; uint8_t resto[160]; };
	std::vector<std::unique_ptr<FotoVieja>> viejas(N);
	for (auto& f: viejas) f = std::make_unique<FotoVieja>();
	auto   d  = std::make_unique<Delta>();
	double ta = 0, td = 0, tp = 0, tt = 0;
	uint64_t bytes = 0;
	for (uint32_t f = 0; f < Fotogramas; ++f) {
		std::vector<Gen> pasos; // mismo estado para las dos
		Gen              g1 = g, g2 = g, g3 = g;
		auto t0 = Reloj::now();
		for (uint32_t i = 0; i < N; ++i) (void)g3.Paso(); // (el coste del modelo de paquetes, para restarlo)
		auto t1 = Reloj::now();
		for (uint32_t i = 0; i < N; ++i) (void)g1.Paso(), g1.Toma(viejas[i]->e);
		auto t2 = Reloj::now();
		for (uint32_t i = 0; i < N; ++i) (void)g2.Paso(), g2.Toma(d->Actual()), bytes += d->Apunta(i);
		auto t3 = Reloj::now();
		for (uint32_t i = 0; i < N; ++i) (void)g1.Paso(), (void)g1.ApuntaTramos(*d, i);
		auto t4 = Reloj::now();
		tt += std::chrono::duration<double, std::milli>(t4 - t3).count();
		tp += std::chrono::duration<double, std::milli>(t1 - t0).count();
		ta += std::chrono::duration<double, std::milli>(t2 - t1).count();
		td += std::chrono::duration<double, std::milli>(t3 - t2).count();
		g = g2;
	}
	ta = ta / Fotogramas - tp / Fotogramas, td = td / Fotogramas - tp / Fotogramas, tt = tt / Fotogramas - tp / Fotogramas;
	std::printf("  velocidad (%u fotos/fot, sin el modelo de paquetes): foto ENTERA %.3f ms/fot, DELTA con copia %.3f ms/fot (x%.1f), DELTA por tramos (el emulador) %.3f ms/fot (x%.1f); bytes %.1f MB/fot -> %.2f MB/fot (%.2f %%)\n",
	            N, ta, td, ta / td, tt, ta / tt, N * sizeof(FotoVieja) / 1e6, static_cast<double>(bytes) / Fotogramas / 1e6,
	            100.0 * static_cast<double>(bytes) / Fotogramas / (N * sizeof(Est)));
}
} // namespace

int main(int argc, char** argv) {
	if (argc > 1 && std::string(argv[1]) == "hilos") {
		std::printf("[FotoDeltaSim] hilos\n");
		const int r = Hilos(argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 200, 99);
		std::printf(r == 0 ? "OK\n" : "FALLO\n");
		return r;
	}
	const uint64_t draws  = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1'000'000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	std::printf("[FotoDeltaSim] semilla %llu\n", static_cast<unsigned long long>(semilla));
	const int ok = Secuencial(draws, semilla, 0);
	const int c1 = Secuencial(200'000, semilla, 1), c2 = Secuencial(50'000, semilla, 2), c3 = Secuencial(200'000, semilla, 3);
	const int c4 = Secuencial(200'000, semilla, 4);
	std::printf("  control 1 (delta sin un campo): %s\n", c1 ? "DETECTADO" : "NO detectado");
	std::printf("  control 2 (base de otra DCB): %s\n", c2 ? "DETECTADO" : "NO detectado");
	std::printf("  control 3 (lector sin mirar la generacion: base de la DCB anterior): %s\n", c3 ? "DETECTADO" : "NO detectado");
	std::printf("  control 4 (contexto guardado cambiado sin subir m_foto_saved_gen): %s\n", c4 ? "DETECTADO" : "NO detectado");
	Velocidad(semilla);
	const bool bien = ok == 0 && c1 && c2 && c3 && c4;
	std::printf(bien ? "OK\n" : "FALLO\n");
	return bien ? 0 : 1;
}
