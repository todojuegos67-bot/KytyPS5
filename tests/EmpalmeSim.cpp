// (int-weave, docs §39) Simulacion de mt/reparto.h (tal cual): subsegmentos de K draws (corte por prefijo), espera
// <= 20 us en la primera draw de un tramo EnCurso y empalme tardio (Empalme + Listas + Llega + Sigue). Idea tomada del
// "weave" de DSW; implementacion propia (su codigo es GPL-2 y no se copia).
// Hilos de verdad: pasada (fotos + tramos), W hilos T y la serie (Reclama con espera; por draw, Llega; ejecuta un
// subsegmento entero en su primera draw si su prevalidacion pasa; si no, lo graba ella).
// Comprobaciones: salida == 0..N-1 en orden, cada draw una vez; ningun subsegmento ejecutado con una draw que falla la
// prevalidacion; la serie nunca lee una foto a medio escribir o de otra DCB.
// Controles: 1 Listas antes de escribir la foto, 2 aceptar a mitad de subsegmento, 3 Empalme sin mirar Listas,
// 4 ejecutar aunque falle la prevalidacion.
// g++ -std=c++20 -O2 -pthread -I src tests/EmpalmeSim.cpp -o /tmp/empalme && /tmp/empalme [dcbs] [semilla] [control] [W] [K] [espera]
#include "graphics/guest_gpu/mt/reparto.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;

namespace {
constexpr uint32_t MaxN = 2048, MaxTramos = 2048;
struct Item { bool pasada_t = true, t_falla = false, prev_falla = false; };
struct Foto {
	std::atomic<uint32_t> tramo {Reparto::Ninguno}, ver {0}, escribiendo {0}, seg {0};
	std::atomic<bool>     grabada {false};
};
struct Seg { uint32_t primera = 0, n = 0, id = 0; };
struct Mundo {
	std::vector<Item> it;
	uint32_t          n = 0, dcb = 0, K = Reparto::SubsegDraws;
	int               control = 0;
	Foto              fotos[MaxN];
	std::atomic<uint32_t> pub {0};
	Seg               segs[MaxTramos][Reparto::DrawsTramo + 1];
	Reparto::Cola     cola;
};
uint64_t Ahora() { return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
void Gira(uint32_t v) { for (uint32_t i = 0; i < v; ++i) asm volatile(""); }
constexpr auto R = std::memory_order_relaxed;

void GrabaTramo(Mundo& w, uint32_t t, std::mt19937_64& rng) {
	const auto& tr = w.cola[t];
	uint32_t nsegs = 0, en_seg = 0, local = 0;
	const auto cierra = [&](uint32_t hasta_rel) {
		if (en_seg == 0) return;
		w.segs[t][nsegs] = {tr.primera + hasta_rel - en_seg, en_seg, (t << 16u) | local};
		++nsegs, ++local, en_seg = 0;
	};
	const bool lento = rng() % 4 == 0;
	for (uint32_t k = tr.primera; k < tr.primera + tr.n; ++k) {
		if (!w.cola.Sigue(t, k)) return;
		Gira(static_cast<uint32_t>(rng() % (lento ? 3000u : 300u)));
		auto& f = w.fotos[k];
		const bool ok = !w.it[k].t_falla;
		const uint32_t rel = k + 1 - tr.primera;
		if (w.control == 1 && !ok) cierra(rel - 1), w.cola.Listas(t, rel, nsegs); // CONTROL 1
		f.escribiendo.store(1, R);
		if (w.control == 1) Gira(2000);
		f.grabada.store(ok, R), f.seg.store((t << 16u) | local, R), f.ver.store(w.dcb, R);
		f.escribiendo.store(0, R);
		if (ok) {
			if (++en_seg >= w.K) cierra(rel), w.cola.Listas(t, rel, nsegs);
		} else if (w.control != 1) {
			cierra(rel - 1), w.cola.Listas(t, rel, nsegs);
		}
	}
	cierra(tr.n);
	w.cola.Listas(t, tr.n, nsegs);
}
struct Res { uint64_t draws = 0, desde_t = 0, fallos = 0, ej = 0, dev = 0, emp = 0, a_tiempo = 0, tarde = 0, esp_ns = 0; };

void UnaDcb(Mundo& w, uint32_t W, std::mt19937_64& rng, Res& r, bool espera) {
	++w.dcb;
	w.n = 64 + static_cast<uint32_t>(rng() % (MaxN - 64));
	w.it.assign(w.n, {});
	for (auto& x: w.it) x.pasada_t = rng() % 100 < 93, x.t_falla = rng() % 100 < 4, x.prev_falla = rng() % 1000 < 15;
	for (uint32_t i = 0; i < w.n; ++i) w.fotos[i].tramo.store(Reparto::Ninguno, R), w.fotos[i].grabada.store(false, R);
	w.pub.store(0, R);
	w.cola.EmpiezaSerie();
	w.cola.Empieza(W);
	std::vector<std::thread> ts;
	for (uint32_t h = 0; h < W; ++h)
		ts.emplace_back([&w, h, s = rng()] {
			std::mt19937_64 rr(s);
			for (uint32_t t; (t = w.cola.Toma()) != Reparto::Ninguno;) {
				if (!w.cola.Empieza(t, h)) continue;
				GrabaTramo(w, t, rr);
				(void)w.cola.Termina(t);
			}
		});
	std::thread pasada([&w, s = rng()] {
		std::mt19937_64 rr(s);
		for (uint32_t i = 0; i < w.n; ++i) {
			Gira(static_cast<uint32_t>(rr() % 200));
			if (w.it[i].pasada_t) {
				const uint32_t t = w.cola.Agrega(i, 0);
				w.fotos[i].tramo.store(t, R);
			} else {
				w.cola.Cierra();
			}
			w.pub.store(i + 1, std::memory_order_release);
		}
		w.cola.Fin();
	});
	std::vector<uint32_t> salida;
	salida.reserve(w.n);
	uint32_t fin_ej = 0;
	uint64_t ult_seg = 0;
	for (uint32_t i = 0; i < w.n; ++i) {
		Gira(static_cast<uint32_t>(rng() % 500));
		if (i < fin_ej) continue; // salio en el subsegmento ejecutado
		bool usar = false;
		const uint32_t t = i < w.pub.load(std::memory_order_acquire) ? w.fotos[i].tramo.load(R) : Reparto::Ninguno;
		if (t != Reparto::Ninguno) {
			const auto& tr = w.cola[t];
			bool nuevo = false;
			const bool tom = w.cola.Reclama(t, tr.primera == i, &nuevo, false, espera, &Ahora, &r.esp_ns);
			const uint8_t e = w.cola.EstadoDe(t);
			if (nuevo) ++(tom ? r.a_tiempo : e == Reparto::Empalme ? r.emp : r.tarde);
			uint32_t L = e == Reparto::Tomado ? tr.n : e == Reparto::Empalme ? w.cola.Llega(t, i) : 0;
			if (w.control == 3 && e == Reparto::Empalme) L = tr.n; // CONTROL 3
			if (i - tr.primera < L) {
				const Foto& f = w.fotos[i];
				if (f.escribiendo.load(R) != 0 || f.ver.load(R) != w.dcb) {
					++r.fallos;
					if (r.fallos < 4 && w.control == 0) std::printf("FALLO: foto %u leida a medias (dcb %u)\n", i, w.dcb);
				} else if (f.grabada.load(R)) {
					const uint32_t sg = f.seg.load(R);
					const bool primera = i == tr.primera || !w.fotos[i - 1].grabada.load(R) || w.fotos[i - 1].seg.load(R) != sg;
					// (int-weave-t, §40) la regla de graphicsRun.cpp tal cual (Tomado: L = n, misma regla)
					if (Reparto::AceptaEmpalme(L, i - tr.primera, true, sg, primera, ult_seg, w.control == 2)) {
						const Seg* s = nullptr;
						for (uint32_t j = 0, ns = w.cola.Nsegs(t); j < ns; ++j)
							if (w.segs[t][j].id == sg) s = &w.segs[t][j];
						if (s == nullptr) {
							++r.fallos;
							if (r.fallos < 4 && w.control == 0) std::printf("FALLO: subsegmento no cerrado (dcb %u foto %u)\n", w.dcb, i);
						} else {
							bool ok = true;
							for (uint32_t d = s->primera; d < s->primera + s->n; ++d) ok = ok && !w.it[d].prev_falla;
							if (w.control == 4 && !ok) ++r.fallos, ok = true; // CONTROL 4 (ejecuta igual: detectado aqui)
							if (ok) {
								usar = true, ++r.ej;
								for (uint32_t d = s->primera; d < s->primera + s->n; ++d) salida.push_back(d), ++r.desde_t;
								fin_ej = s->primera + s->n;
							} else {
								++r.dev;
							}
						}
					}
				}
			}
		}
		if (!usar) salida.push_back(i);
	}
	pasada.join();
	w.cola.EsperaHilos();
	for (auto& x: ts) x.join();
	bool bien = salida.size() == w.n;
	for (uint32_t i = 0; bien && i < w.n; ++i) bien = salida[i] == i;
	if (!bien) {
		++r.fallos;
		if (r.fallos < 4 && w.control == 0) std::printf("FALLO: salida distinta (dcb %u, %zu de %u)\n", w.dcb, salida.size(), w.n);
	}
	r.draws += w.n;
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t dcbs = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000;
	const uint64_t sem  = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	const int      ctl  = argc > 3 ? std::atoi(argv[3]) : 0;
	const uint32_t W    = argc > 4 ? static_cast<uint32_t>(std::atoi(argv[4])) : 3;
	const uint32_t K    = argc > 5 ? static_cast<uint32_t>(std::atoi(argv[5])) : Reparto::SubsegDraws;
	const bool     esp  = argc > 6 ? std::atoi(argv[6]) != 0 : true;
	auto* w = new Mundo;
	w->control = ctl, w->K = K;
	std::mt19937_64 rng(sem);
	Res r;
	for (uint64_t d = 0; d < dcbs; ++d) UnaDcb(*w, W, rng, r, esp);
	std::printf("EmpalmeSim dcbs %llu W %u K %u espera %d control %d: draws %llu, desde T %.1f %%, subseg ejecutados %llu devueltos %llu, "
	            "tramos a tiempo %llu empalme %llu tarde %llu, espera %.2f us/tramo; FALLOS %llu\n",
	            (unsigned long long)dcbs, W, K, esp ? 1 : 0, ctl, (unsigned long long)r.draws, 100.0 * double(r.desde_t) / double(r.draws ? r.draws : 1),
	            (unsigned long long)r.ej, (unsigned long long)r.dev, (unsigned long long)r.a_tiempo, (unsigned long long)r.emp, (unsigned long long)r.tarde,
	            double(r.esp_ns) / 1e3 / double(r.a_tiempo + r.emp + r.tarde + 1), (unsigned long long)r.fallos);
	return ctl == 0 ? (r.fallos == 0 ? 0 : 1) : (r.fallos != 0 ? 0 : 2);
}
