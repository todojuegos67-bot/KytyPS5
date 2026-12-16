// (int-weave2-b, docs §43) Simulacion con hilos reales de mt/tablaPolitica.h (la ruta de buferes de la tabla como plantilla)
// + mt/safepoint.h. Una serie y W workers; segmentos de 12 draws. El worker resuelve por Resuelve<Politica::Worker>
// (copias de constantes a SU anillo de parcelas), graba "aparte"; la serie valida en orden y reproduce en el primario, o
// hace la draw ella (hueco). Una "GPU" consume los anillos con retraso Lag draws.
// Oraculo: la misma secuencia solo con Resuelve<Politica::Serie>. Comprobacion: el primario es identico orden a orden
// (tipo, direccion del bufer, bytes que lee la GPU del anillo, efecto de marca).
// Controles: 1 constante leida antes de la observacion, 2 anillo reutilizado antes de tiempo, 3 escritura de la memo sin
// punto seguro, 4 reproducir sin validar.
// uso: TablaWorkerSim <semilla> <draws> <workers> [control]
#include "graphics/guest_gpu/mt/safepoint.h"
#include "graphics/guest_gpu/mt/tablaPolitica.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;
using namespace Libs::Graphics::Mt::TablaPol;

static constexpr uint64_t Mem = 4ull << 20, Reg = 64 << 10, Pag = 4096, NReg = Mem / Reg, NPag = Mem / Pag;
static constexpr uint32_t K = 12, MaxVs = 3, NSlotSeg = 256, Lag = 48;
// Un envio (DCB) = D draws. Los eventos del juego (escrituras de la CPU, observacion, registro) ocurren ANTES de enviarlo,
// como en el emulador: el lector/los workers solo ven envios ya enviados (el fork: el lector corta parcelas de un envio en
// cola). La GPU escribe a lo largo del envio (marcas en orden).
static constexpr uint32_t D = 480;

static uint64_t Mezcla(uint64_t x) {
	x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33;
	return x;
}

struct Ent {
	std::unique_ptr<std::atomic<uint32_t>[]> w {new std::atomic<uint32_t>[Mem / 4]};
	std::unique_ptr<std::atomic<uint8_t>[]>  sucia {new std::atomic<uint8_t>[NPag]}, gpu {new std::atomic<uint8_t>[NPag]};
	std::atomic<uint64_t>                    obs {2};
	std::atomic<uint64_t>                    ep[NReg], rg[NReg];
	std::atomic<uint32_t>                    id[NReg];
	uint32_t                                 sig_id = 1;
	std::vector<Held>                        held = std::vector<Held>(4096);
	Safepoint::Ebr*                          ebr = nullptr;
	uint32_t                                 serie_id = 0;
	Controles                                c;
	std::vector<uint8_t>                     ring = std::vector<uint8_t>(1 << 20);
	uint64_t                                 ring_off = 0;
	std::atomic<uint64_t>                    rotas {0};
	std::mutex                               mu_ruido; // la serie no lee a la vez que el ruido (el juego no escribe lo que ella lee)
	uint64_t                                 memo_omitida = 0, para_ns = 0;
	Ent() {
		for (uint64_t i = 0; i < Mem / 4; ++i) w[i].store(static_cast<uint32_t>(Mezcla(i)), std::memory_order_relaxed);
		for (uint64_t p = 0; p < NPag; ++p) {
			sucia[p] = p < NPag / 2 ? 1 : 0; // constantes (regiones bajas) escritas por el juego; buferes de GPU limpios
			gpu[p]   = 0;
		}
		for (uint64_t r = 0; r < NReg; ++r) {
			ep[r] = 2;
			rg[r] = 1;
			id[r] = r >= NReg / 2 ? sig_id++ : 0;
		}
	}
	uint64_t Observacion() const { return obs.load(std::memory_order_seq_cst); }
	uint64_t TamRegion() const { return Reg; }
	uint64_t EpocaRegion(uint64_t r) const { return ep[r].load(std::memory_order_seq_cst); }
	uint64_t EpocaCpu(uint64_t d, uint64_t) const { return EpocaRegion(d / Reg); }
	uint64_t Registro(uint64_t d, uint64_t) const { return rg[d / Reg].load(std::memory_order_acquire); }
	bool     CpuSucia(uint64_t d, uint64_t t) const {
        for (uint64_t p = d / Pag; p <= (d + t - 1) / Pag; ++p)
            if (sucia[p].load(std::memory_order_acquire)) return true;
        return false;
	}
	bool GpuEscrita(uint64_t d, uint64_t t) const {
		for (uint64_t p = d / Pag; p <= (d + t - 1) / Pag; ++p)
			if (gpu[p].load(std::memory_order_acquire)) return true;
		return false;
	}
	bool BuscaBufer(uint64_t d, uint64_t, uint64_t& dev) const {
		const uint32_t i = id[d / Reg].load(std::memory_order_acquire);
		if (i == 0) return false;
		dev = (uint64_t {i} << 24) + d % Reg;
		return true;
	}
	void Lee(uint64_t d, uint8_t* m, uint64_t t) const {
		for (uint64_t i = 0; i < t / 4; ++i) {
			const uint32_t x = w[d / 4 + i].load(std::memory_order_relaxed);
			std::memcpy(m + 4 * i, &x, 4);
		}
	}
	const Held* LeeHeld(uint64_t clave) const { return &held[clave & 4095]; }
	void        NotaRota(bool r) {
        if (r) rotas.fetch_add(1, std::memory_order_relaxed);
	}
	uint64_t Obtiene(uint64_t d, uint64_t t) {
		const uint64_t r = d / Reg;
		if (id[r].load(std::memory_order_relaxed) == 0) {
			id[r].store(sig_id++, std::memory_order_release);
			rg[r].fetch_add(1, std::memory_order_acq_rel);
		}
		for (uint64_t p = d / Pag; p <= (d + t - 1) / Pag; ++p) sucia[p].store(0, std::memory_order_release);
		uint64_t dev = 0;
		(void)BuscaBufer(d, t, dev);
		return dev;
	}
	void MarcaGpu(uint64_t d, uint64_t t) {
		for (uint64_t p = d / Pag; p <= (d + t - 1) / Pag; ++p) gpu[p].store(1, std::memory_order_release);
	}
	void GuardaHeld(const Vs& v, uint64_t dev) {
		Held h {.clave = v.clave, .dir = v.dir, .tam = v.tam, .device = dev, .reg = Registro(v.dir, v.tam),
		        .cpu = EpocaCpu(v.dir, v.tam)};
		h.suma  = h.Suma();
		auto& e = held[v.clave & 4095];
		if (e.clave == h.clave && e.device == h.device && e.reg == h.reg && e.cpu == h.cpu && e.dir == h.dir && e.tam == h.tam) return;
		if (c.cache_sin_punto || ebr == nullptr) {
			e.clave = h.clave; e.dir = h.dir; e.tam = h.tam; e.device = h.device; e.reg = h.reg; e.cpu = h.cpu; e.suma = h.suma;
			return;
		}
		uint64_t esp = 0;
		if (ebr->Para(serie_id, Safepoint::TopeNs, &esp)) {
			e = h;
			ebr->Sigue();
		} else
			++memo_omitida;
		para_ns = std::max(para_ns, esp);
	}
	uint8_t* MapSerie(uint64_t t) {
		if (ring_off + t > ring.size()) ring_off = 0;
		uint8_t* m = ring.data() + ring_off;
		ring_off += (t + 15) & ~uint64_t {15};
		return m;
	}
	uint64_t DeviceSerie(const uint8_t* p) const { return 0x6000'0000'0000ull + static_cast<uint64_t>(p - ring.data()); }
	void     Eventos(uint64_t sem, uint64_t k) {
        const uint64_t x = Mezcla(sem ^ k * 0x9e3779b97f4a7c15ull);
        if (k % D == 0) obs.fetch_add(1, std::memory_order_seq_cst);
        if ((x & 1023) < 300) { // la CPU escribe constantes
            const uint64_t r = (x >> 10) % (NReg / 2), off = ((x >> 20) % (Reg - 8192)) & ~uint64_t {3},
                           t = 256 + ((x >> 40) % 16) * 256, a = r * Reg + off;
            ep[r].fetch_add(1, std::memory_order_seq_cst); // (falta de pagina: antes de escribir)
            for (uint64_t i = 0; i < t / 4; ++i) w[a / 4 + i].store(static_cast<uint32_t>(Mezcla(x + i)), std::memory_order_relaxed);
            for (uint64_t p = a / Pag; p <= (a + t - 1) / Pag; ++p) {
                sucia[p].store(1, std::memory_order_release);
                gpu[p].store(0, std::memory_order_release);
            }
            ep[r].fetch_add(1, std::memory_order_seq_cst);
        }
        if (((x >> 50) & 1023) < 2) { // bufer de GPU desregistrado
            const uint64_t r = NReg / 2 + (x >> 8) % (NReg / 2);
            id[r].store(0, std::memory_order_release);
            rg[r].fetch_add(1, std::memory_order_acq_rel);
        }
        if (((x >> 30) & 1023) < 3) { // la CPU reescribe una pagina de un bufer de GPU
            const uint64_t r = NReg / 2 + (x >> 12) % (NReg / 2), p0 = r * Reg / Pag + (x >> 3) % 16;
            ep[r].fetch_add(1, std::memory_order_seq_cst);
            sucia[p0].store(1, std::memory_order_release);
            gpu[p0].store(0, std::memory_order_release);
            ep[r].fetch_add(1, std::memory_order_seq_cst);
        }
        if (((x >> 20) & 1023) < 40) gpu[NPag / 2 + (x >> 33) % (NPag / 2)].store(0, std::memory_order_release);
	}
};

// V#s de la draw k (deterministas): 47 % constantes, 48 % buferes escritos por el shader, 5 % leidos de la GPU.
static uint32_t g_lee_gpu = 50; // por mil (SIM_LEE_GPU)
static uint32_t VsDe(uint64_t sem, uint64_t k, Vs* v) {
	const uint64_t x = Mezcla(sem * 7 + k);
	const uint32_t n = 1 + static_cast<uint32_t>(x % MaxVs);
	for (uint32_t i = 0; i < n; ++i) {
		const uint64_t y = Mezcla(x + i * 0x1234567ull);
		Vs&            a = v[i];
		a                = {};
		const uint32_t c = static_cast<uint32_t>(y % 1000);
		if (c < 470) {
			const uint64_t r = (y >> 10) % (NReg / 2);
			a.dir = r * Reg + (((y >> 20) % (Reg - 8192)) & ~uint64_t {255});
			a.tam = 256 + ((y >> 40) % 16) * 256;
		} else {
			a.escrito        = c < 1000 - g_lee_gpu;
			const uint64_t r = NReg / 2 + (y >> 10) % (NReg / 2);
			a.dir = r * Reg + ((y >> 20) % 16) * Pag;
			a.tam = 2048;
		}
		a.clave = Mezcla(a.dir ^ a.tam << 40 ^ (a.escrito ? 1 : 0));
	}
	return n;
}

struct Linea {
	uint64_t v[MaxVs] {};
	bool     operator==(const Linea& o) const { return std::memcmp(v, o.v, sizeof v) == 0; }
};
static uint64_t HashBytes(const uint8_t* p, uint64_t t) {
	uint64_t h = 0xcbf29ce484222325ull;
	for (uint64_t i = 0; i < t; ++i) h = (h ^ p[i]) * 0x100000001b3ull;
	return h;
}
static uint64_t Canon(const Slot& s) {
	const uint64_t m = s.marca ? 1ull << 63 : 0;
	if (s.tipo == Tipo::Bufer) return m | 1ull << 62 | s.device;
	if (s.tipo == Tipo::Anillo) return m | 2ull << 62 | (HashBytes(s.host, s.tam) >> 2);
	return m;
}

struct Orden {
	uint32_t n = 0, motivo = 0, resueltos = 0; // resueltos: mascara de V# que el worker resolvio (aunque la draw sea hueco)
	Slot     s[MaxVs];
	Prueba   p[MaxVs];
};
struct alignas(64) Seg {
	std::atomic<uint64_t> estado {0}; // seg<<2 | 0 libre, 1 worker, 2 listo, 3 serie
	Grabacion<Orden>      g;
};

int main(int argc, char** argv) {
	const uint64_t sem = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint64_t N   = (argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1000000) / K * K;
	const uint32_t W   = argc > 3 ? static_cast<uint32_t>(std::atoi(argv[3])) : 3;
	const int      ctl = argc > 4 ? std::atoi(argv[4]) : 0;
	if (const char* x = std::getenv("SIM_LEE_GPU")) g_lee_gpu = static_cast<uint32_t>(std::atoi(x));
	Controles      c;
	c.constante_antes = ctl == 1;
	c.anillo_antes    = ctl == 2;
	c.cache_sin_punto = ctl == 3;
	c.sin_validar     = ctl == 4;

	std::vector<Linea> oraculo(N);
	{
		Ent              e;
		AnilloSerie<Ent> an {e};
		Vs               v[MaxVs];
		for (uint64_t k = 0; k < N; ++k) {
			if (k % D == 0)
				for (uint64_t j = k; j < k + D; ++j) e.Eventos(sem, j);
			const uint32_t n = VsDe(sem, k, v);
			for (uint32_t i = 0; i < n; ++i) {
				Slot s; Prueba p;
				(void)Resuelve<Politica::Serie>(e, an, v[i], s, p);
				oraculo[k].v[i] = Canon(s);
			}
		}
	}

	Safepoint::Controles sc;
	Safepoint::Ebr       ebr(sc);
	Ent                  e;
	e.ebr = &ebr; e.serie_id = W; e.c = c;
	AnilloSerie<Ent>   an {e};
	std::vector<Seg>   segs(NSlotSeg);
	for (uint32_t i = 0; i < NSlotSeg; ++i) {
		segs[i].estado.store(uint64_t {i} << 2);
		segs[i].g.ordenes.reserve(K);
	}
	std::atomic<uint64_t>    pos_seg {0}, hecho {0}, enviado {0};
	std::atomic<bool>        fin {false};
	std::vector<std::thread> ws;
	const uint64_t           nseg = N / K;
	// Anillos de los workers (emulador: 16 x SlabBytes = RingBytes); viven hasta que la GPU los consumio.
	std::vector<std::unique_ptr<AnilloParcelas>> anillos;
	for (uint32_t t = 0; t < W; ++t) anillos.emplace_back(new AnilloParcelas(16, 64 * 1024, c));
	const bool espera_worker = std::getenv("SIM_ESPERA_WORKER") != nullptr; // capacidad: la serie no pasa por delante
	for (uint32_t t = 0; t < W; ++t)
		ws.emplace_back([&, t] {
			AnilloParcelas& anillo = *anillos[t];
			Vs             v[MaxVs];
			for (uint64_t s = t; s < nseg && !fin.load(std::memory_order_relaxed); s += W) {
				while (s >= enviado.load(std::memory_order_acquire) && !fin.load(std::memory_order_relaxed))
					std::this_thread::yield();
				Seg& g = segs[s % NSlotSeg];
				while ((g.estado.load(std::memory_order_acquire) >> 2) < s) std::this_thread::yield();
				uint64_t esp = s << 2;
				if (!g.estado.compare_exchange_strong(esp, s << 2 | 1, std::memory_order_acq_rel)) continue;
				g.g.Limpia();
				// (el worker si puede esperar a la GPU; la serie nunca)
				bool con_anillo = false;
				for (uint32_t r = 0; r < 4096 && !(con_anillo = anillo.Toma(s * K + K - 1, hecho)); ++r) std::this_thread::yield();
				for (uint32_t d = 0; d < K; ++d) {
					Orden o;
					o.n = VsDe(sem, s * K + d, v);
					if (!ebr.Entra(t)) o.motivo = Parada;
					for (uint32_t i = 0; i < o.n && o.motivo != Parada; ++i) {
						Motivo m = Ninguno;
						if (!con_anillo && !v[i].escrito && e.CpuSucia(v[i].dir, v[i].tam)) m = AnilloLleno;
						else m = Resuelve<Politica::Worker>(e, anillo, v[i], o.s[i], o.p[i], c);
						if (m == Ninguno) o.resueltos |= 1u << i;
						else if (o.motivo == Ninguno) o.motivo = m;
					}
					ebr.Sale(t);
					g.g.Graba(o);
				}
				anillo.Suelta();
				g.estado.store(s << 2 | 2, std::memory_order_release);
			}
		});

	// Ruido: el juego escribe basura en constantes y la restaura (contenido neto igual; epocas movidas antes de cada
	// escritura y despues, como la falta de pagina y la observacion). Un worker que copia a la vez debe dejarlo hueco.
	std::thread ruido([&] {
		uint64_t x = sem * 977;
		std::vector<uint32_t> viejo(1024);
		while (!fin.load(std::memory_order_relaxed)) {
			x = Mezcla(x);
			const uint64_t r = x % (NReg / 2), a = r * Reg + (((x >> 8) % (Reg - 8192)) & ~uint64_t {255}), t = 4096;
			{
				std::lock_guard<std::mutex> l(e.mu_ruido);
				e.ep[r].fetch_add(1, std::memory_order_seq_cst);
				for (uint64_t i = 0; i < t / 4; ++i) {
					viejo[i] = e.w[a / 4 + i].load(std::memory_order_relaxed);
					e.w[a / 4 + i].store(~viejo[i], std::memory_order_relaxed);
				}
				for (int s = 0; s < 2000; s = s + 1) std::atomic_signal_fence(std::memory_order_seq_cst);
				for (uint64_t i = 0; i < t / 4; ++i) e.w[a / 4 + i].store(viejo[i], std::memory_order_relaxed);
				e.ep[r].fetch_add(1, std::memory_order_seq_cst);
			}
			for (int s = 0; s < 20000; s = s + 1) std::atomic_signal_fence(std::memory_order_seq_cst);
		}
	});
	std::vector<Linea> primario(N);
	struct Pend {
		uint64_t k;
		uint32_t i;
		Slot     s;
	};
	std::vector<Pend> pend;
	size_t            pend_i = 0;
	uint64_t motivos[NumMotivos] {}, vs_total = 0, vs_worker = 0, draws_worker = 0, espera_max = 0;
	Vs       v[MaxVs];
	const auto gpu = [&](uint64_t hasta) { // la GPU consume lo reproducido (lee los anillos de los workers)
		while (pend_i < pend.size() && pend[pend_i].k < hasta) {
			auto& q              = pend[pend_i++];
			primario[q.k].v[q.i] = Canon(q.s);
		}
		if (pend_i > 2048) { pend.erase(pend.begin(), pend.begin() + static_cast<long>(pend_i)); pend_i = 0; }
		hecho.store(hasta, std::memory_order_release);
	};
	for (uint64_t s = 0; s < nseg; ++s) {
		if (s * K % D == 0) { // envio nuevo: lo del juego antes, luego se publica a los workers
			{
				std::lock_guard<std::mutex> l(e.mu_ruido);
				for (uint64_t j = s * K; j < s * K + D; ++j) e.Eventos(sem, j);
			}
			enviado.store((s * K + D) / K, std::memory_order_release);
		}
		Seg&     g   = segs[s % NSlotSeg];
		uint64_t esp = s << 2;
		bool     del_worker = false;
		if (espera_worker)
			while ((g.estado.load(std::memory_order_acquire) & 3) == 0) std::this_thread::yield();
		if (!g.estado.compare_exchange_strong(esp, s << 2 | 3, std::memory_order_acq_rel)) {
			const uint64_t t0 = Safepoint::AhoraNs();
			while ((g.estado.load(std::memory_order_acquire) & 3) != 2) {}
			espera_max = std::max(espera_max, Safepoint::AhoraNs() - t0);
			del_worker = true;
		}
		for (uint32_t d = 0; d < K; ++d) {
			const uint64_t k = s * K + d;
			const uint32_t n = VsDe(sem, k, v);
			vs_total += n;
			const Orden* o = del_worker ? &g.g.ordenes[d] : nullptr;
			if (o == nullptr) ++motivos[Tarde];
			else if (o->motivo != Ninguno) ++motivos[o->motivo];
			// Hueco por V# (no por draw): en orden, cada V# del worker que valide se reproduce; el que no, lo hace la
			// serie en su sitio (y los siguientes se validan despues de lo que ella hizo).
			bool entera = o != nullptr;
			std::lock_guard<std::mutex> lr(e.mu_ruido);
			for (uint32_t i = 0; i < n; ++i) {
				const bool ok = o != nullptr && (o->resueltos >> i & 1u) &&
				                (c.sin_validar || Valida(e, v[i], o->s[i], o->p[i]));
				if (o != nullptr && (o->resueltos >> i & 1u) && !ok) ++motivos[Invalida];
				if (ok) {
					++vs_worker;
					const Slot& sl = o->s[i];
					if (sl.marca) e.MarcaGpu(sl.dir, sl.tam);
					if (sl.tipo == Tipo::Anillo) pend.push_back({k, i, sl});
					else primario[k].v[i] = Canon(sl);
				} else {
					entera = false;
					Slot sl; Prueba p;
					(void)Resuelve<Politica::Serie>(e, an, v[i], sl, p);
					primario[k].v[i] = Canon(sl);
				}
			}
			if (entera) ++draws_worker;
		}
		pos_seg.store(s + 1, std::memory_order_release);
		const uint64_t done = (s + 1) * K;
		gpu(done > Lag ? done - Lag : 0);
		g.estado.store((s + NSlotSeg) << 2, std::memory_order_release);
	}
	gpu(N);
	fin = true;
	for (auto& t: ws) t.join();
	ruido.join();

	uint64_t dif = 0, primera = UINT64_MAX;
	for (uint64_t k = 0; k < N; ++k)
		if (!(primario[k] == oraculo[k])) { ++dif; primera = std::min(primera, k); }
	const uint64_t fallos = dif + e.rotas.load() + (e.para_ns > Safepoint::LimiteNs ? 1 : 0);
	std::printf("TablaWorkerSim semilla %" PRIu64 " draws %" PRIu64 " workers %u control %d: FALLOS %" PRIu64
	            " (diferencias de orden %" PRIu64 ", memo rota %" PRIu64 ", punto seguro max %.1f us)\n",
	            sem, N, W, ctl, fallos, dif, e.rotas.load(), e.para_ns / 1000.0);
	std::printf("  draws enteras del worker %.1f %%, BUFERES resueltos por el worker %.1f %% (%" PRIu64 " de %" PRIu64
	            "); memo omitida %" PRIu64 "; espera de la serie max %.1f us\n  draws con algun hueco, por motivo (el primero):",
	            100.0 * draws_worker / N, 100.0 * vs_worker / vs_total, vs_worker, vs_total, e.memo_omitida, espera_max / 1000.0);
	for (uint32_t m = 1; m < NumMotivos; ++m) std::printf(" [%s %" PRIu64 "]", Nombre(m), motivos[m]);
	std::printf("\n");
	return fallos != 0 ? 1 : 0;
}
