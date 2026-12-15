// (kyty-base-multihilo, paso 5b.1) Simulacion del indice de programas para traductores
// (src/graphics/host_gpu/renderer/pipeline/programasMt.h, codigo real) con la EBR real (TexMt::Seccion).
//  - Escritor (hilo de render): un doble de ProgramCache::Get con sus contratos: entrada por clave con su plan, la
//    especializacion se evalua leyendo la memoria del juego (sincronizando la escrita por la GPU: M), permutaciones en
//    un deque con id unico, borrado de la entrada si cambia el codigo. Con el indice encendido publica al final de Get y
//    retira al borrar (como el enganche de pipelineCache.cpp).
//  - Traductor (T): busca la clave, evalua la especializacion con lectores T (corta con MemoriaGpu si toca memoria
//    escrita por la GPU), busca la permutacion. Lo hace (a) en el mismo hilo justo tras cada Get: debe dar el mismo
//    programa (0 diferencias), y (b) desde N hilos a la vez con nodos usados un rato dentro de su seccion: ningun uso de
//    memoria liberada (canario + TSan).
//  - M: compara el id de T con el de Get (si difiere, descarte); con el control "no compara" las diferencias llegan a la
//    grabacion.
//   g++ -std=c++20 -O2 -pthread -I src tests/ProgramasMtSim.cpp -o /tmp/progsim && /tmp/progsim 3000 3
//   (TSan) g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/ProgramasMtSim.cpp -o /tmp/progsim_tsan
#include "graphics/host_gpu/renderer/pipeline/programasMt.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {

constexpr uint32_t K = 16, Dirs = 64;
constexpr uint32_t Vivo = 0x5a5a1234u, Muerto = 0xdeadbeefu;

struct Clave {
	uint32_t k = 0, version = 0; // version: el codigo (cambia = otra entrada con la misma clave? no: misma clave, warm)
	bool     operator==(const Clave& o) const { return k == o.k; }
};
struct ClaveHash {
	size_t operator()(const Clave& c) const { return c.k * 0x9E3779B97F4A7C15ull; }
};
struct PlanReal { // (ResourcePlan)
	uint32_t a = 0, b = 0; // direcciones que lee la SRT
};
// Contadores del deleter (decision B): un plan nunca se destruye en un traductor.
std::atomic<uint64_t> g_planes_en_traductor {0}, g_planes_encolados {0};
std::mutex            g_cola_mx;
std::vector<PlanReal*> g_cola; // (para el hilo de render)
bool                   g_borra_en_traductor = false; // (control)
struct BorraPlan {
	void operator()(PlanReal* p) const {
		if (TexMt::IsTranslator()) {
			if (g_borra_en_traductor) {
				g_planes_en_traductor.fetch_add(1, std::memory_order_relaxed);
				delete p;
				return;
			}
			g_planes_encolados.fetch_add(1, std::memory_order_relaxed);
			const std::lock_guard l(g_cola_mx);
			g_cola.push_back(p);
			return;
		}
		delete p;
	}
};
void DrenaCola() { // (hilo de render)
	std::vector<PlanReal*> v;
	{
		const std::lock_guard l(g_cola_mx);
		v.swap(g_cola);
	}
	for (auto* p: v) delete p;
}
using Plan = std::weak_ptr<const PlanReal>;
struct Spec {
	uint32_t va = 0, vb = 0;
	bool     operator==(const Spec&) const = default;
};
struct Perm {
	uint64_t              id = 0;
	std::atomic<uint32_t> canario {Vivo};
	Perm() = default;
	Perm(uint64_t i): id(i) {}
	Perm(const Perm& o): id(o.id), canario(o.canario.load(std::memory_order_relaxed)) {}
	~Perm() { canario.store(Muerto, std::memory_order_relaxed); }
};
using Indice = ProgMt::Indice<Clave, ClaveHash, Plan, Spec, Perm>;

enum class Error { Ninguno, SinEbr, NoCortaGpu, NoComparaId, BorraEnTraductor };

struct Memoria {
	std::array<std::atomic<uint32_t>, Dirs> valor {}, ram {}; // valor: lo que vale de verdad; ram: lo que ve la CPU
	std::array<std::atomic<uint8_t>, Dirs>  gpu {};           // 1: la GPU lo escribio y la RAM no esta al dia
};

// Doble de ProgramCache (solo el hilo de render).
struct Cache {
	struct Entrada {
		std::shared_ptr<PlanReal> plan; // (SourceEntry::resource_plan, decision B)
		bool                      fuera = false; // plan descargado (plan_out)
		uint32_t         version = 0;
		std::deque<std::pair<Spec, uint64_t>> perms;
	};
	std::unordered_map<uint32_t, Entrada> programas;
	uint64_t                              sig_id = 1;
	Indice*                               indice = nullptr; // (encendido = KYTY_MT=1)
	Memoria*                              mem    = nullptr;
	std::mutex                            mx; // (m_mutex)

	uint32_t Lee(uint32_t d) { // ReadShaderGuestMemory con SyncGpuCleanBacking (M: la lectura de vuelta)
		if (mem->gpu[d].load(std::memory_order_acquire) != 0) {
			mem->ram[d].store(mem->valor[d].load(std::memory_order_relaxed), std::memory_order_relaxed);
			mem->gpu[d].store(0, std::memory_order_release);
		}
		return mem->ram[d].load(std::memory_order_relaxed);
	}
	static std::shared_ptr<PlanReal> Nuevo(uint32_t k) {
		return std::shared_ptr<PlanReal>(new PlanReal {(k * 7) % Dirs, (k * 13 + 5) % Dirs}, BorraPlan {});
	}
	// Descarga del plan (la barrida de planes): el objeto sale de la entrada (en Kyty va a `freed`, a un trabajador).
	void Descarga(uint32_t k) {
		std::lock_guard l(mx);
		auto it = programas.find(k);
		if (it == programas.end() || it->second.fuera) return;
		it->second.plan.reset();
		it->second.fuera = true;
	}
	static uint64_t Hash(const Spec& s) { return (uint64_t {s.va} * 0x100000001b3ull ^ s.vb) | 1; }
	uint64_t Get(uint32_t k, uint32_t version, bool table_mode, uint32_t push) {
		std::lock_guard l(mx);
		auto it = programas.find(k);
		if (it != programas.end() && it->second.version != version) { // (warm_code distinto: se borra)
			programas.erase(it);
			if (indice != nullptr) indice->Retirar({k, 0});
			it = programas.end();
		}
		if (it == programas.end())
			it = programas.try_emplace(k, Entrada {Nuevo(k), false, version, {}}).first;
		auto& e = it->second;
		if (e.fuera) { // EnsurePlan: RestorePlan en un objeto nuevo
			e.plan = Nuevo(k);
			e.fuera = false;
		}
		const Spec s {Lee(e.plan->a), Lee(e.plan->b)};
		uint64_t   id = 0;
		for (const auto& [sp, i]: e.perms)
			if (sp == s && (i & 1) == (table_mode ? 1u : 0u) && ((i >> 1) & 3) == push) id = i;
		if (id == 0) {
			id = (sig_id++ << 3) | (uint64_t {push} << 1) | (table_mode ? 1u : 0u);
			e.perms.push_back({s, id});
		}
		if (indice != nullptr) { // (el enganche: al final de Get, lo inmutable)
			auto* n = indice->Clave({k, 0}, Plan(e.plan));
			const Plan& pub = Indice::PlanDe(*n);
			if (pub.owner_before(e.plan) || e.plan.owner_before(pub)) indice->CambiarPlan(*n, Plan(e.plan));
			indice->Publicar(*n, s, Hash(s), table_mode, Perm {id}, [&](const Perm& q) { return q.id == id; });
			indice->Recoger();
		}
		return id;
	}
};

// T: el sondeo de un programa. 0 = corte (fallo o memoria de la GPU).
struct ResT {
	uint64_t    id = 0;
	bool        mem_gpu = false, plan_fuera = false;
	const Perm* perm = nullptr;
};
ResT BuscaT(const Indice& ix, Memoria& mem, uint32_t k, bool table_mode, uint32_t push, Error err,
            std::atomic<uint64_t>& lecturas_gpu) {
	ResT r;
	const auto* n = ix.Buscar({k, 0});
	if (n == nullptr) return r;
	const std::shared_ptr<const PlanReal> plan = Indice::PlanDe(*n).lock(); // (se suelta al salir: deleter encola)
	if (plan == nullptr) {
		r.plan_fuera = true; // (motivo nuevo: plan descargado)
		return r;
	}
	auto lee = [&](uint32_t d, uint32_t& v) {
		if (mem.gpu[d].load(std::memory_order_acquire) != 0) {
			if (err != Error::NoCortaGpu) return false;
			lecturas_gpu.fetch_add(1, std::memory_order_relaxed);
		}
		v = mem.ram[d].load(std::memory_order_relaxed);
		return true;
	};
	Spec s;
	if (!lee(plan->a, s.va) || !lee(plan->b, s.vb)) {
		r.mem_gpu = true;
		return r;
	}
	const auto* p = Indice::BuscarPerm(*n, s, Cache::Hash(s), table_mode,
	                                    [&](const Perm& q) { return ((q.id >> 1) & 3) == push; });
	if (p == nullptr) return r;
	r.id   = p->perm.id;
	r.perm = &p->perm;
	return r;
}

struct Total {
	uint64_t cortes_plan = 0, en_traductor = 0, encolados = 0;
	uint64_t gets = 0, t_aciertos = 0, t_cortes_gpu = 0, t_fallos = 0, dif = 0, dif_grabadas = 0, liberada = 0,
	         lecturas_gpu = 0, aplazados = 0, retiradas_fin = 0, conc_busquedas = 0;
};

void Caso(uint64_t semilla, uint32_t hilos, Error err, Total& t) {
	std::mt19937_64 r(semilla);
	Memoria         mem;
	Indice          ix;
	Cache           c;
	c.mem    = &mem;
	c.indice = &ix;
	std::array<uint32_t, K> version {};
	std::atomic<bool>       parar {false};
	std::atomic<uint64_t>   liberada {0}, busq {0}, lecturas_gpu {0};
	std::vector<std::thread> lectores;
	for (uint32_t h = 0; h < hilos; ++h)
		lectores.emplace_back([&, h] {
			const TexMt::ScopedTranslator trad;
			std::mt19937_64 rr(semilla * 31 + h);
			while (!parar.load(std::memory_order_relaxed)) {
				TexMt::Seccion sec = TexMt::Seccion::Abrir(); // (la del trozo)
				if (!sec.ok()) continue;
				std::vector<const Perm*> usados;
				for (int i = 0; i < 8; ++i) {
					const ResT x = BuscaT(ix, mem, static_cast<uint32_t>(rr() % K), (rr() % 4) == 0,
					                      static_cast<uint32_t>(rr() % 2), err, lecturas_gpu);
					busq.fetch_add(1, std::memory_order_relaxed);
					if (x.perm != nullptr) usados.push_back(x.perm);
					std::this_thread::yield();
				}
				if (err == Error::SinEbr) sec.Cerrar(); // (control: la seccion se cierra antes de usar)
				for (int i = 0; i < 20; ++i) std::this_thread::yield(); // (la grabacion tarda)
				for (const Perm* p: usados) // (la grabacion los usa mas tarde, aun dentro de la seccion)
					if (p->canario.load(std::memory_order_relaxed) != Vivo) liberada.fetch_add(1, std::memory_order_relaxed);
			}
		});
	const uint32_t n = 200 + static_cast<uint32_t>(r() % 400);
	for (uint32_t i = 0; i < n; ++i) {
		const uint32_t tipo = static_cast<uint32_t>(r() % 100);
		const uint32_t d    = static_cast<uint32_t>(r() % Dirs);
		if (tipo < 10) { // el juego escribe (CPU)
			const uint32_t v = static_cast<uint32_t>(r() % 4);
			mem.valor[d].store(v, std::memory_order_relaxed);
			mem.ram[d].store(v, std::memory_order_relaxed);
		} else if (tipo < 16) { // la GPU escribe (la RAM queda vieja hasta la lectura de vuelta)
			mem.valor[d].store(static_cast<uint32_t>(r() % 4), std::memory_order_relaxed);
			mem.gpu[d].store(1, std::memory_order_release);
		} else if (tipo < 26) { // la barrida descarga un plan
			c.Descarga(static_cast<uint32_t>(r() % K));
		} else if (tipo < (err == Error::SinEbr ? 46u : 30u)) { // cambia el codigo de un programa (warm_code distinto en el siguiente Get)
			++version[r() % K];
		} else { // un draw: T y luego M (Get) en orden; M compara
			const uint32_t k = static_cast<uint32_t>(r() % K);
			const bool     tm = (r() % 4) == 0;
			const uint32_t push = static_cast<uint32_t>(r() % 2);
			TexMt::Seccion sec = TexMt::Seccion::Abrir();
			ResT           x;
			{
				const TexMt::ScopedTranslator trad; // (el sondeo es de un traductor)
				x = BuscaT(ix, mem, k, tm, push, err, lecturas_gpu);
			}
			if (x.plan_fuera) ++t.cortes_plan;
			const uint64_t g   = c.Get(k, version[k], tm, push);
			++t.gets;
			if (x.mem_gpu) ++t.t_cortes_gpu;
			else if (x.id == 0) ++t.t_fallos;
			else {
				++t.t_aciertos;
				if (x.id != g) {
					++t.dif; // (M lo descarta)
					if (err == Error::NoComparaId) ++t.dif_grabadas;
				}
			}
			if (err == Error::NoCortaGpu && x.id != 0 && x.id != g) ++t.dif_grabadas;
		}
		DrenaCola(); // (la materializacion: lo que soltaron los traductores se destruye aqui)
		if (err == Error::SinEbr) { // (control: libera sin mirar las secciones)
			std::lock_guard l(c.mx);
			// Recoger con minimo infinito: se simula con secciones cerradas antes de usar (arriba) + recogida normal.
			ix.Recoger();
		}
	}
	parar = true;
	for (auto& h: lectores) h.join();
	DrenaCola();
	{
		std::lock_guard l(c.mx);
		ix.Recoger();
	}
	t.liberada += liberada.load();
	t.en_traductor += g_planes_en_traductor.exchange(0);
	t.encolados += g_planes_encolados.exchange(0);
	t.lecturas_gpu += lecturas_gpu.load();
	t.aplazados += ix.Aplazados();
	t.retiradas_fin += ix.Retirados();
	t.conc_busquedas += busq.load();
}

const char* Nombre(Error e) {
	switch (e) {
		case Error::SinEbr: return "seccion cerrada antes de usar el programa (sin EBR)";
		case Error::NoCortaGpu: return "T lee memoria escrita por la GPU sin cortar (nuevo)";
		case Error::NoComparaId: return "M no compara el id de T con el de Get (nuevo)";
		case Error::BorraEnTraductor: return "plan destruido en un traductor (nuevo)";
		default: return "ninguno";
	}
}

void Imprime(const char* que, const Total& t) {
	std::printf("%s: cortes por plan descargado %llu, planes soltados por traductores %llu (todos destruidos en el render), "
	            "destruidos en un traductor %llu\n  ",
	            que, (unsigned long long)t.cortes_plan, (unsigned long long)t.encolados, (unsigned long long)t.en_traductor);
	std::printf("%s: Get %llu, T aciertos %llu (iguales a Get %llu, distintos %llu: descartados en M), cortes por memoria "
	            "de la GPU %llu, fallos %llu | grabados distintos %llu, lecturas de memoria GPU en T %llu, usos de "
	            "programa liberado %llu, busquedas concurrentes %llu, liberaciones aplazadas por EBR %llu, retirados sin "
	            "liberar al final %llu\n",
	            que, (unsigned long long)t.gets, (unsigned long long)t.t_aciertos,
	            (unsigned long long)(t.t_aciertos - t.dif), (unsigned long long)t.dif, (unsigned long long)t.t_cortes_gpu,
	            (unsigned long long)t.t_fallos, (unsigned long long)t.dif_grabadas, (unsigned long long)t.lecturas_gpu,
	            (unsigned long long)t.liberada, (unsigned long long)t.conc_busquedas, (unsigned long long)t.aplazados,
	            (unsigned long long)t.retiradas_fin);
	std::fflush(stdout);
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t casos    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000;
	const uint64_t semillas = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	bool           ok       = true;
	for (uint64_t s = 0; s < semillas; ++s)
		for (int multi = 0; multi < 2; ++multi) {
			Total t;
			for (uint64_t i = 0; i < casos; ++i) {
				const uint64_t sem = (s + 1) * 1000003ull + i;
				Caso(sem, multi ? 1 + static_cast<uint32_t>(sem % 8) : 1, Error::Ninguno, t);
			}
			char que[64];
			std::snprintf(que, sizeof que, "semilla %llu, %s", (unsigned long long)s, multi ? "N=1-8" : "N=1");
			Imprime(que, t);
			ok = ok && t.dif_grabadas == 0 && t.lecturas_gpu == 0 && t.liberada == 0 && t.retiradas_fin == 0 &&
			     t.en_traductor == 0 && t.cortes_plan != 0;
		}
	for (Error e: {Error::SinEbr, Error::NoCortaGpu, Error::NoComparaId, Error::BorraEnTraductor}) {
		Total t;
		g_borra_en_traductor = e == Error::BorraEnTraductor;
		for (uint64_t i = 0; i < 300; ++i) Caso(77777ull + i, 4, e, t);
		g_borra_en_traductor = false;
		const bool det = t.liberada != 0 || t.lecturas_gpu != 0 || t.dif_grabadas != 0 || t.en_traductor != 0;
		std::printf("CONTROL %s: %s (usos de liberado %llu, lecturas GPU %llu, grabados distintos %llu, planes destruidos en "
		            "traductor %llu)\n",
		            Nombre(e), det ? "DETECTADO" : "NO DETECTADO", (unsigned long long)t.liberada,
		            (unsigned long long)t.lecturas_gpu, (unsigned long long)t.dif_grabadas, (unsigned long long)t.en_traductor);
		ok = ok && det;
	}
	// KYTY_MT=0: sin indice, Get no publica ni retira; ninguna destruccion se aplaza (ni marcas ni recogida).
	{
		Memoria mem;
		Cache   c;
		c.mem = &mem;
		const uint64_t marca0 = TexMt::g_epoca.load();
		for (uint32_t i = 0; i < 20000; ++i) (void)c.Get(i % K, i / 997, (i % 4) == 0, i % 2);
		const bool igual = TexMt::g_epoca.load() == marca0;
		std::printf("KYTY_MT=0: 20000 Get con borrados: marcas EBR tomadas %llu (debe ser 0)\n",
		            (unsigned long long)(TexMt::g_epoca.load() - marca0));
		ok = ok && igual;
	}
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
