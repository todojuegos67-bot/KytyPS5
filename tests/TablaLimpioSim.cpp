// (int-weave-fix2, docs §48) El V# limpio del worker del weave (mt/tablaLimpio.h: Resuelve y ValidaRango, EL MISMO codigo
// que corre en TableBlocksT<Worker> y en WeaveAplica) contra lo que la serie haria (ObtainBuffer: el bufer que cubre el
// rango, con los bytes del juego subidos), con hilos reales:
//  - juego (2 hilos): escriben paginas del juego como el MemoryTracker las ve: pagina limpia y protegida -> la epoca de su
//    region sube ANTES de dejar escribir (falta) y queda sucia; pagina con la proteccion en cola (limpia sin proteger aun):
//    la escritura no se ve hasta que la proteccion llega (write-watch: entonces sube la epoca y queda sucia);
//  - render (la serie): registra buferes (ObtainBuffer: crea, fusiona los que se solapan y retira los viejos con la EBR
//    real), sube paginas sucias (proteccion en cola), pone las protecciones, certifica sellos §13, escribe con la "GPU" y
//    lee de vuelta, destruye buferes... y REPRODUCE en orden lo que los workers resolvieron (Accion::Prueba: registro
//    igual; Accion::Rango: TablaLimpio::ValidaRango), comprobando contra el oraculo: el bufer que cubre el rango ahora
//    (el de FindBuffer) y que los bytes que la GPU leeria (el bufer) son los del juego (nada sin subir ni de la GPU);
//  - workers (W hilos): dentro de una BcMh::ReadSection real, TablaLimpio::Resuelve con LookupBufferMh del modelo, que usa
//    el indice MH REAL (BcMh::Index), la vida por EBR REAL (BcMh::Retire / Reclaimable) y los sellos REALES
//    (BcMh::StampsClean), y la comprobacion de TableDrawWeave (rango(): epoca e1, sin GPU, sin sucio).
// Controles (DEBEN dar errores): sin-sellos-ni-pendientes (el worker no mira ni los sellos §13 ni las protecciones en cola:
// acepta una pagina limpia aun escribible y la CPU la cambia sin que la epoca se mueva; solo uno de los dos basta: los
// controles sin-pendientes y sin-prueba solos dan 0, son redundantes con los sellos y con ValidaBufer), sin-rango (la serie no llama ValidaRango),
// sin-bufer (la serie no llama ValidaBufer: el registro igual NO basta, porque ChangeRegister sube la epoca ANTES de escribir
// el indice y el worker puede ver el bufer de antes con la epoca de despues).
// uso: TablaLimpioSim <semilla> <operaciones de la serie> <workers> [control]
// g++ -std=c++20 -O2 -pthread -Isrc tests/TablaLimpioSim.cpp -o /tmp/TablaLimpioSim
#include "graphics/guest_gpu/mt/tablaLimpio.h"
#include "local/buffercache-mh.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace TL = Libs::Graphics::Mt::TablaLimpio;

namespace {
constexpr uint64_t Pagina = 16384, Base = 0x10000000ull;
constexpr uint32_t PagsRegion = 4, NPags = 512, NReg = NPags / PagsRegion;
constexpr uint64_t TamRegion = Pagina * PagsRegion;
constexpr uint32_t NSlots = 4096;
constexpr uint64_t Vivo = 0xA11CEull, Muerto = 0xDEADull;

uint64_t PagDe(uint64_t dir) { return (dir - Base) / Pagina; }

struct Buf {
	std::atomic<uint64_t> canario {Vivo};
	uint32_t              pag0 = 0, npags = 0, slot = 0, gen = 0;
	uint64_t              device = 0;
	std::vector<std::atomic<uint64_t>> datos; // version de cada pagina en el bufer (lo que la GPU leeria)
	Buf(uint32_t p0, uint32_t n): pag0(p0), npags(n), datos(n) {}
	~Buf() { canario.store(Muerto, std::memory_order_relaxed); }
	[[nodiscard]] uint64_t BufferDeviceAddress() const { return device; }
};
struct Hit {
	Buf*     buffer = nullptr;
	uint64_t offset = 0;
};

struct Cache {
	TL::Controles c;
	bool          sin_rango = false, sin_prueba = false, sin_bufer = false, sin_sellos = false;
	// Memoria del juego, por pagina.
	std::array<std::atomic<uint64_t>, NPags> contenido {};
	std::array<std::atomic<int>, NPags>      estado {};   // 0 limpia y protegida, 1 sucia, 2 limpia con la proteccion en cola
	std::array<std::atomic<bool>, NPags>     gpu {};      // escrita por la GPU (el bufer tiene lo bueno)
	std::array<bool, NPags>                  escrita_en_cola {};
	std::array<std::atomic<uint64_t>, NReg>  epoca {};    // epoca de CPU por region (sube ANTES de dejar escribir)
	std::array<std::mutex, NReg>             cerrojo;
	// Registro de buferes.
	std::atomic<uint64_t>                    registro {1};
	std::array<std::atomic<Buf*>, NSlots>    slots {};
	std::array<std::atomic<uint32_t>, NSlots> gens {};
	BcMh::Index<14, 40, 16>                  indice, sellos;
	// Solo la serie.
	std::array<uint32_t, NPags>              dueno {};    // slot + 1 del bufer que cubre la pagina (0: ninguno)
	std::vector<std::pair<uint64_t, Buf*>>   retirados;
	uint32_t                                 sig_slot = 0;
	uint64_t                                 sig_device = 0x7000'0000'0000ull;

	// ---- la interfaz que usa mt/tablaLimpio.h (la de BufferCache) ----
	[[nodiscard]] uint64_t RegistrationEpoch() const { return registro.load(std::memory_order_acquire); }
	[[nodiscard]] uint64_t CpuModificationEpoch(uint64_t dir, uint64_t tam) const {
		uint64_t s = 0;
		for (uint64_t r = PagDe(dir) / PagsRegion; r <= PagDe(dir + tam - 1) / PagsRegion; ++r) s += epoca[r].load(std::memory_order_acquire);
		return s;
	}
	[[nodiscard]] bool DeferredProtectionPending(uint64_t dir_region) const {
		const uint64_t r = PagDe(dir_region) / PagsRegion;
		for (uint32_t k = 0; k < PagsRegion; ++k)
			if (estado[r * PagsRegion + k].load(std::memory_order_acquire) == 2) return true;
		return false;
	}
	[[nodiscard]] bool IsRegionCpuModified(uint64_t dir, uint64_t tam) const {
		for (uint64_t p = PagDe(dir); p <= PagDe(dir + tam - 1); ++p)
			if (estado[p].load(std::memory_order_acquire) == 1) return true;
		return false;
	}
	[[nodiscard]] bool IsRegionGpuModified(uint64_t dir, uint64_t tam) const {
		for (uint64_t p = PagDe(dir); p <= PagDe(dir + tam - 1); ++p)
			if (gpu[p].load(std::memory_order_acquire)) return true;
		return false;
	}
	// Como BufferCache::LookupBufferMh (sin cerrojo): seccion EBR, epoca de registro, indice, vida del slot, sellos §13.
	[[nodiscard]] bool LookupBufferMh(uint64_t dir, uint64_t tam, Hit& hit) {
		hit = {};
		const BcMh::ReadSection seccion;
		if (!seccion.ok()) return false;
		const uint64_t packed = indice.Load(dir >> 14u);
		if (packed == 0) return false;
		const uint32_t s = BcMh::IndexOf(packed), g = BcMh::GenerationOf(packed);
		if (s >= NSlots || gens[s].load(std::memory_order_acquire) != g) return false;
		Buf* b = slots[s].load(std::memory_order_acquire);
		if (b == nullptr || b->gen != g || PagDe(dir) < b->pag0 || PagDe(dir + tam - 1) >= b->pag0 + b->npags) return false;
		uint64_t sello = 0;
		const auto epoca_de = [&](uint64_t pag16k, uint64_t& e) {
			e = epoca[PagDe(pag16k << 14u) / PagsRegion].load(std::memory_order_acquire);
			return true;
		};
		if (!sin_sellos && !BcMh::StampsClean(sellos, dir >> 14u, (dir + tam - 1) >> 14u, epoca_de, sello)) return false;
		hit = {b, dir - (Base + uint64_t {b->pag0} * Pagina)};
		return true;
	}
	[[nodiscard]] bool IsRegionCpuDirty(uint64_t dir, uint64_t tam) const { return IsRegionCpuModified(dir, tam); }
	// (serie) Como FindBuffer + GetBufferIfLive: la direccion de dispositivo del rango en el bufer que lo cubre ahora (0: ninguno).
	[[nodiscard]] uint64_t DeviceDeBufer(uint64_t dir, uint64_t tam) const {
		const uint32_t p0 = static_cast<uint32_t>(PagDe(dir)), p1 = static_cast<uint32_t>(PagDe(dir + tam - 1));
		if (dueno[p0] == 0) return 0;
		const Buf* b = slots[dueno[p0] - 1].load(std::memory_order_relaxed);
		if (b == nullptr || p1 >= b->pag0 + b->npags) return 0;
		return b->device + (dir - (Base + uint64_t {b->pag0} * Pagina));
	}
};

struct Resultado {
	uint64_t r0 = 0, dir = 0, tam = 0, device = 0, e1 = 0;
};
struct Cola {
	std::mutex            m;
	std::deque<Resultado> q;
	std::atomic<uint64_t> n {0};
};

std::atomic<bool>     g_fin {false};
std::atomic<uint64_t> g_err_dev {0}, g_err_bytes {0}, g_err_vida {0}, g_aceptadas {0}, g_rechazadas {0}, g_resueltas {0}, g_intentos {0};

// ---- juego ----
void Juego(Cache& c, uint64_t semilla) {
	std::mt19937_64 rng(semilla);
	while (!g_fin.load(std::memory_order_relaxed)) {
		const uint32_t p = static_cast<uint32_t>(rng() % NPags), r = p / PagsRegion;
		std::lock_guard l(c.cerrojo[r]);
		if (c.gpu[p].load(std::memory_order_relaxed)) continue; // (pagina de la GPU: su falta de lectura la leeria de vuelta antes)
		const int e = c.estado[p].load(std::memory_order_relaxed);
		if (e == 0) c.epoca[r].fetch_add(1, std::memory_order_acq_rel), c.estado[p].store(1, std::memory_order_release); // (falta: epoca ANTES)
		else if (e == 2) c.escrita_en_cola[p] = true; // (proteccion aun no puesta: escritura sin falta, no se ve aun)
		c.contenido[p].fetch_add(1, std::memory_order_release);
	}
}

// ---- serie (render) ----
void Certifica(Cache& c, uint32_t r) { // (bajo el cerrojo de la region) sello = epoca + 1 en sus paginas limpias y protegidas
	for (uint32_t k = 0; k < PagsRegion; ++k) {
		const uint32_t p = r * PagsRegion + k;
		if (c.estado[p].load(std::memory_order_relaxed) == 0) c.sellos.Store((Base + uint64_t {p} * Pagina) >> 14u, c.epoca[r].load(std::memory_order_relaxed) + 1);
	}
}
void Sube(Cache& c, uint32_t p) { // (bajo el cerrojo) pagina sucia -> bufer, proteccion en cola
	if (c.dueno[p] == 0) return;
	Buf* b = c.slots[c.dueno[p] - 1].load(std::memory_order_relaxed);
	b->datos[p - b->pag0].store(c.contenido[p].load(std::memory_order_acquire), std::memory_order_release);
	c.estado[p].store(2, std::memory_order_release), c.escrita_en_cola[p] = false;
}
void Quita(Cache& c, uint32_t s) { // retira un bufer (sin quitar sus paginas del dueno: lo hace quien llama)
	Buf* b = c.slots[s].load(std::memory_order_relaxed);
	for (uint32_t k = 0; k < b->npags; ++k) c.indice.Store((Base + uint64_t {b->pag0 + k} * Pagina) >> 14u, 0);
	c.slots[s].store(nullptr, std::memory_order_release);
	c.retirados.push_back({BcMh::Retire(), b});
}
void Registra(Cache& c, uint32_t p0, uint32_t n) { // ObtainBuffer: fusiona lo que se solapa
	uint32_t a = p0, z = p0 + n;
	for (bool crece = true; crece;) {
		crece = false;
		for (uint32_t p = a; p < z; ++p)
			if (c.dueno[p] != 0) {
				Buf* b = c.slots[c.dueno[p] - 1].load(std::memory_order_relaxed);
				if (b->pag0 < a) a = b->pag0, crece = true;
				if (b->pag0 + b->npags > z) z = b->pag0 + b->npags, crece = true;
			}
	}
	c.registro.fetch_add(1, std::memory_order_acq_rel); // (ChangeRegister: la epoca ANTES de las paginas)
	for (uint32_t p = a; p < z; ++p)
		if (c.dueno[p] != 0) {
			const uint32_t s = c.dueno[p] - 1;
			Buf* b = c.slots[s].load(std::memory_order_relaxed);
			for (uint32_t k = 0; k < b->npags; ++k) c.dueno[b->pag0 + k] = 0;
			Quita(c, s);
		}
	const uint32_t s = c.sig_slot++ % NSlots;
	if (c.slots[s].load(std::memory_order_relaxed) != nullptr) return; // (ranura aun ocupada: sin bufer esta vez)
	auto* b   = new Buf(a, z - a);
	b->slot   = s, b->gen = c.gens[s].load(std::memory_order_relaxed) + 1, b->device = c.sig_device;
	c.sig_device += uint64_t {z - a} * Pagina + 0x100000;
	for (uint32_t p = a; p < z; ++p) {
		std::lock_guard l(c.cerrojo[p / PagsRegion]);
		b->datos[p - a].store(c.contenido[p].load(std::memory_order_acquire), std::memory_order_relaxed);
	}
	c.gens[s].store(b->gen, std::memory_order_release);
	c.slots[s].store(b, std::memory_order_release);
	for (uint32_t p = a; p < z; ++p) c.dueno[p] = s + 1, c.indice.Store((Base + uint64_t {p} * Pagina) >> 14u, BcMh::Pack(s, b->gen));
	for (uint32_t p = a; p < z; ++p) { // (lo sucio, subido; lo de la GPU vuelve a ella: el bufer nuevo lleva sus bytes)
		std::lock_guard l(c.cerrojo[p / PagsRegion]);
		if (c.gpu[p].load(std::memory_order_relaxed)) c.contenido[p].store(b->datos[p - a].load(), std::memory_order_release), c.gpu[p].store(false, std::memory_order_release);
		if (c.estado[p].load(std::memory_order_relaxed) == 1) Sube(c, p);
	}
}
void Recoge(Cache& c) {
	for (size_t i = 0; i < c.retirados.size();)
		if (BcMh::Reclaimable(c.retirados[i].first)) delete c.retirados[i].second, c.retirados[i] = c.retirados.back(), c.retirados.pop_back();
		else ++i;
}
void Reproduce(Cache& c, const Resultado& r) { // en orden, como WeaveAplica (Prueba + Rango + Bufer) y el oraculo
	// (el juego quieto en esas regiones mientras: validar y lo que la GPU leeria son el mismo instante)
	std::vector<std::unique_lock<std::mutex>> quieto;
	for (uint64_t rg = PagDe(r.dir) / PagsRegion; rg <= PagDe(r.dir + r.tam - 1) / PagsRegion; ++rg) quieto.emplace_back(c.cerrojo[rg]);
	if (!c.sin_prueba && c.RegistrationEpoch() != r.r0) return void(g_rechazadas.fetch_add(1));
	if (!c.sin_bufer && !TL::ValidaBufer(c, r.dir, r.tam, r.device)) return void(g_rechazadas.fetch_add(1));
	if (!c.sin_rango && !TL::ValidaRango(c, r.dir, r.tam, r.e1)) return void(g_rechazadas.fetch_add(1));
	g_aceptadas.fetch_add(1);
	const uint32_t p0 = static_cast<uint32_t>(PagDe(r.dir)), p1 = static_cast<uint32_t>(PagDe(r.dir + r.tam - 1));
	if (c.dueno[p0] == 0) return void(g_err_dev.fetch_add(1));
	Buf* b = c.slots[c.dueno[p0] - 1].load(std::memory_order_relaxed);
	if (b->canario.load() != Vivo) return void(g_err_vida.fetch_add(1));
	if (p1 >= b->pag0 + b->npags || b->device + (r.dir - (Base + uint64_t {b->pag0} * Pagina)) != r.device) return void(g_err_dev.fetch_add(1));
	for (uint32_t p = p0; p <= p1; ++p) { // lo que la GPU leeria del bufer = lo del juego ahora (nada sin subir, nada de la GPU)
		if (c.gpu[p].load() || c.escrita_en_cola[p] || b->datos[p - b->pag0].load() != c.contenido[p].load()) {
			if (std::getenv("TLS_DEBUG") && g_err_bytes.load() < 8)
				std::printf("  error bytes: pagina %u estado %d gpu %d en_cola %d datos %llx contenido %llx epoca %llu e1 %llu\n", p, c.estado[p].load(), (int)c.gpu[p].load(),
				            (int)c.escrita_en_cola[p], (unsigned long long)b->datos[p - b->pag0].load(), (unsigned long long)c.contenido[p].load(),
				            (unsigned long long)c.CpuModificationEpoch(r.dir, r.tam), (unsigned long long)r.e1);
			return void(g_err_bytes.fetch_add(1));
		}
	}
}
void Serie(Cache& c, Cola& q, uint64_t semilla, uint64_t ops) {
	std::mt19937_64 rng(semilla);
	for (uint64_t i = 0; i < ops; ++i) {
		const uint32_t p = static_cast<uint32_t>(rng() % NPags), r = p / PagsRegion;
		switch (rng() % 16) {
		case 0: { const uint32_t n = 1 + static_cast<uint32_t>(rng() % 6); Registra(c, std::min(p, NPags - n), n); break; }
		case 1: case 2: { std::lock_guard l(c.cerrojo[r]); if (c.estado[p].load() == 1) Sube(c, p); break; }
		case 3: case 4: case 5: { // la proteccion llega (lo escrito mientras, se ve ahora: write-watch)
			std::lock_guard l(c.cerrojo[r]);
			for (uint32_t k = 0; k < PagsRegion; ++k) {
				const uint32_t x = r * PagsRegion + k;
				if (c.estado[x].load() != 2) continue;
				if (c.escrita_en_cola[x]) c.epoca[r].fetch_add(1, std::memory_order_acq_rel), c.estado[x].store(1), c.escrita_en_cola[x] = false;
				else c.estado[x].store(0, std::memory_order_release);
			}
			Certifica(c, r);
			break;
		}
		case 6: { std::lock_guard l(c.cerrojo[r]); Certifica(c, r); break; }
		case 7: { // la GPU escribe una pagina de un bufer
			std::lock_guard l(c.cerrojo[r]);
			if (c.dueno[p] != 0 && c.estado[p].load() == 0) {
				Buf* b = c.slots[c.dueno[p] - 1].load(std::memory_order_relaxed);
				c.gpu[p].store(true, std::memory_order_release);
				b->datos[p - b->pag0].store(rng() | 1u << 31u, std::memory_order_release);
			}
			break;
		}
		case 8: { // lectura de vuelta
			std::lock_guard l(c.cerrojo[r]);
			if (c.gpu[p].load() && c.dueno[p] != 0) {
				Buf* b = c.slots[c.dueno[p] - 1].load(std::memory_order_relaxed);
				c.contenido[p].store(b->datos[p - b->pag0].load(), std::memory_order_release), c.gpu[p].store(false, std::memory_order_release);
			}
			break;
		}
		case 9: if (c.dueno[p] != 0 && rng() % 4 == 0) { // destruir un bufer
				const uint32_t s = c.dueno[p] - 1;
				Buf* b = c.slots[s].load(std::memory_order_relaxed);
				c.registro.fetch_add(1, std::memory_order_acq_rel);
				for (uint32_t k = 0; k < b->npags; ++k) {
					std::lock_guard l(c.cerrojo[(b->pag0 + k) / PagsRegion]);
					if (c.gpu[b->pag0 + k].load()) c.contenido[b->pag0 + k].store(b->datos[k].load()), c.gpu[b->pag0 + k].store(false);
					c.dueno[b->pag0 + k] = 0;
				}
				Quita(c, s);
			}
			break;
		default: { // reproducir lo de los workers, en orden
			for (int k = 0; k < 4; ++k) {
				Resultado res;
				{
					std::lock_guard l(q.m);
					if (q.q.empty()) break;
					res = q.q.front(), q.q.pop_front();
				}
				Reproduce(c, res);
			}
			break;
		}
		}
		if ((i & 255u) == 0) Recoge(c);
	}
	g_fin.store(true);
}

// ---- worker ----
void Worker(Cache& c, Cola& q, uint64_t semilla) {
	std::mt19937_64 rng(semilla);
	while (!g_fin.load(std::memory_order_relaxed)) {
		const uint64_t n = 1 + rng() % 3;
		const uint64_t p = rng() % (NPags - n);
		const uint64_t dir = Base + p * Pagina + (rng() % 4) * 256, tam = n * Pagina - (rng() % 4) * 256 - (dir - (Base + p * Pagina));
		const BcMh::ReadSection seccion; // (la draw del worker: ningun bufer visto se destruye)
		const uint64_t r0 = c.RegistrationEpoch(); // (Accion::Prueba, al empezar la llamada)
		g_intentos.fetch_add(1, std::memory_order_relaxed);
		const bool cpu_written = c.IsRegionCpuDirty(dir, tam) && !c.IsRegionGpuModified(dir, tam); // (BloquesChk::CpuWritten directo)
		TL::Limpio w;
		if (!TL::Resuelve<Hit>(c, dir, tam, cpu_written, TamRegion, w, c.c)) continue;
		if (w.reg < r0) continue; // (imposible: leida despues)
		// TableDrawWeave rango(): e1 despues, sin GPU, sin sucio (no es copia al anillo)
		const uint64_t e1 = c.CpuModificationEpoch(dir, tam);
		if (e1 == 0 || c.IsRegionGpuModified(dir, tam) || c.IsRegionCpuModified(dir, tam)) continue;
		g_resueltas.fetch_add(1, std::memory_order_relaxed);
		std::lock_guard l(q.m);
		if (q.q.size() < 4096) q.q.push_back({r0, dir, tam, w.device, e1});
	}
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t    semilla = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint64_t    ops     = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1000000;
	const int         W       = argc > 3 ? std::atoi(argv[3]) : 3;
	const std::string control = argc > 4 ? argv[4] : "";
	auto              c       = std::make_unique<Cache>();
	for (auto& e: c->epoca) e.store(1);
	c->c.sin_pendientes = control == "sin-pendientes" || control == "sin-sellos-ni-pendientes";
	c->sin_sellos       = control == "sin-sellos-ni-pendientes";
	c->sin_rango        = control == "sin-rango";
	c->sin_prueba       = control == "sin-prueba";
	c->sin_bufer        = control == "sin-bufer";
	Cola q;
	std::vector<std::thread> h;
	h.emplace_back(Juego, std::ref(*c), semilla * 7 + 1);
	h.emplace_back(Juego, std::ref(*c), semilla * 7 + 2);
	for (int w = 0; w < W; ++w) h.emplace_back(Worker, std::ref(*c), std::ref(q), semilla * 7 + 3 + w);
	std::thread serie(Serie, std::ref(*c), std::ref(q), semilla, ops);
	serie.join();
	for (auto& t: h) t.join();
	const uint64_t err = g_err_dev + g_err_bytes + g_err_vida;
	std::printf("TablaLimpioSim semilla %llu, %llu ops, W %d%s%s: intentos %llu, resueltas por el worker %llu, aceptadas en orden %llu,"
	            " rechazadas %llu | ERRORES %llu (bufer distinto %llu, bytes no del juego %llu, bufer destruido %llu)\n",
	            (unsigned long long)semilla, (unsigned long long)ops, W, control.empty() ? "" : ", control ", control.c_str(),
	            (unsigned long long)g_intentos.load(), (unsigned long long)g_resueltas.load(), (unsigned long long)g_aceptadas.load(),
	            (unsigned long long)g_rechazadas.load(), (unsigned long long)err, (unsigned long long)g_err_dev.load(),
	            (unsigned long long)g_err_bytes.load(), (unsigned long long)g_err_vida.load());
	for (auto& [m, b]: c->retirados) delete b;
	for (auto& s: c->slots) delete s.load();
	return control.empty() ? (err == 0 && g_aceptadas > 0 ? 0 : 1) : (err != 0 ? 0 : 1);
}
