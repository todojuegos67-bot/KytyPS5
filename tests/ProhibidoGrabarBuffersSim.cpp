// (PROHIBIDO GRABAR, buferes) Doble de bufferCache.cpp / streamBuffer.cpp con la API REAL mt/prohibidoGrabar.h.
// Cada operacion del doble copia el patron del codigo real: la comprobacion (Necesita, o la consulta pura de
// ObtainBuffer / FindBuffer / SynchronizeBuffer) va ANTES de tocar estado. Estado = paginas (sucia/protegida), sellos,
// epocas (registro y CPU por region), anillo (cursor, marca, vigilancias), LRU, registro de buferes y lista de comandos.
//
// Comprueba, con millones de secuencias aleatorias:
//  1. Modo activo: toda llamada que avisa (Necesita) deja 0 comandos y la instantanea COMPLETA identica; las consultas
//     puras que no avisan tampoco cambian nada.
//  2. Modo apagado: el doble con comprobaciones == el doble sin ellas (referencia), estado y comandos, en cada paso.
//  3. Contadores globales de la API == avisos contados (varios hilos a la vez: TSan).
//  4. Control: el doble con UNA comprobacion quitada (cada uno de los sitios, uno por uno) tiene que detectarse.
//
//  g++ -std=c++20 -O2 -pthread -I src tests/ProhibidoGrabarBuffersSim.cpp -o /tmp/pgsim && /tmp/pgsim 3000000 3
//  g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/ProhibidoGrabarBuffersSim.cpp -o /tmp/pgsim_t
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

namespace PG = ::Kyty::Libs::Graphics::Mt::Prohibido;
using PG::Punto;

namespace {

constexpr int kOps = 42, kCpu = 41;
constexpr int kPages = 32, kRegions = 4, kBuffers = 8, kRing = 256;

// Sitios (los mismos nombres que el codigo real; ver docs/MH-BUFFERS.md, "prohibido grabar").
enum Sitio : int {
	sObtain, sFind, sSync, sCreate, sJoin, sUploadDirty, sUploadCopies, sWriteData, sBeginReadback, sFinishReadback,
	sDownload, sReadMemory, sLodGpu, sLodCpu, sGrowBda, sSplit, sPrefetch, sFill, sCopy, sCopyLinear, sDefrag, sBufRam,
	sSpilled, sGc, sRenote, sStage, sInvalidate,
	// streamBuffer.cpp
	sMap, sCommit, sCopyRing, sWait, sResolve, sBWrite, sBFlush, sCopyFrom, sCopyInRun, sBFill, sResident, sReclaim,
	sCount
};

struct Estado {
	std::array<uint8_t, kPages>  sucia {}, protegida {};
	std::array<uint64_t, kPages> sello {};
	std::array<uint64_t, kRegions> epoca_cpu {};
	uint64_t epoca_registro = 1;
	std::array<int8_t, kPages> dueno {}; // -1: sin bufer
	std::array<uint8_t, kBuffers> vivo {};
	std::array<uint64_t, kBuffers> lru {};
	uint64_t reloj = 0, anillo_off = 0, anillo_mapeado = 0, marca = 0, vigilancias = 0, tick = 1, gpu_escrito = 0;
	uint64_t lecturas_pendientes = 0, bda = 16, tex_invalidada = 0, pase_defrag = 0, exits = 0, esperas = 0;
	bool operator==(const Estado&) const = default;
};

struct Cmd {
	int      tipo;
	uint64_t a, b;
	bool     operator==(const Cmd&) const = default;
};

int RegionDe(int p) { return p * kRegions / kPages; }

// Gates: true = con comprobaciones (el codigo nuevo). quitado: sitio sin comprobacion (control) o -1.
struct Doble {
	Estado           e;
	std::vector<Cmd> cmds;
	bool             gates;
	int              quitado;

	Doble(bool g, int q): gates(g), quitado(q) {
		e.dueno.fill(-1);
		for (int p = 0; p < kPages; ++p) e.sello[p] = 0;
	}
	bool N(Sitio s, Punto p) { return gates && s != quitado && PG::Necesita(p); }
	bool Act(Sitio s) { return gates && s != quitado && PG::Activo(); }
	void Graba(int t, uint64_t a, uint64_t b) { cmds.push_back({t, a, b}); }
	bool Limpia(int p) const { return e.sello[p] == e.epoca_cpu[RegionDe(p)] + 1; }

	// --- primitivas internas (sin comprobacion propia: las llaman sitios ya comprobados, como en el real) ---
	void Ensucia(int p) { ++e.epoca_cpu[RegionDe(p)]; e.sucia[p] = 1; e.protegida[p] = 0; }
	void Sella(int p) { if (!e.sucia[p] && e.protegida[p]) e.sello[p] = e.epoca_cpu[RegionDe(p)] + 1; }

	// --- bufferCache.cpp ---
	int Create(int p) {
		if (N(sCreate, Punto::Copia)) return -1;
		for (int b = 0; b < kBuffers; ++b)
			if (!e.vivo[b]) {
				e.vivo[b] = 1; ++e.epoca_registro; e.dueno[p] = static_cast<int8_t>(b); e.lru[b] = ++e.reloj;
				if (p > 0 && e.dueno[p - 1] >= 0 && e.dueno[p - 1] != b) Join(b, e.dueno[p - 1]);
				return b;
			}
		return -1;
	}
	void Join(int nuevo, int viejo) {
		if (N(sJoin, Punto::Copia)) return;
		Graba(1, nuevo, viejo);
		e.vivo[viejo] = 0; ++e.epoca_registro;
		for (auto& d: e.dueno) if (d == viejo) d = static_cast<int8_t>(nuevo);
	}
	int Find(int p) {
		if (Act(sFind)) {
			if (e.dueno[p] >= 0 && Limpia(p) && e.lecturas_pendientes == 0) return e.dueno[p];
			if (N(sFind, Punto::Copia)) return -1;
		}
		if (e.lecturas_pendientes) --e.lecturas_pendientes; // DrainGuestReadback (efecto directo de FindBuffer)
		if (e.dueno[p] >= 0) return e.dueno[p];
		return Create(p);
	}
	void UploadDirty(int p) {
		if (N(sUploadDirty, Punto::Subida)) return;
		if (e.sucia[p]) { Graba(2, p, 0); e.sucia[p] = 0; e.protegida[p] = 1; }
	}
	bool Sync(int p, bool escrito, bool limpio_conocido) {
		if (Act(sSync)) {
			if (!escrito && (limpio_conocido || Limpia(p))) return false;
			if (N(sSync, Punto::Subida)) return false;
		}
		struct S { Doble& d; int p; ~S() { d.Sella(p); } } sello {*this, p};
		if (!escrito && (limpio_conocido || !e.sucia[p])) return false;
		UploadDirty(p);
		return false;
	}
	std::pair<int, int> Obtain(int p, bool escrito) {
		if (Act(sObtain)) {
			if (!escrito && e.dueno[p] >= 0 && Limpia(p) && e.lecturas_pendientes == 0) return {e.dueno[p], p};
			if (N(sObtain, Punto::Subida)) return {-1, 0};
		}
		const int b = Find(p);
		if (b < 0) return {-1, 0};
		e.lru[b] = ++e.reloj;
		Sync(p, escrito, false);
		if (escrito) { e.gpu_escrito |= uint64_t {1} << p; e.protegida[p] = 1; } // MarkGpuWritten
		return {b, p};
	}
	void UploadCopies(int p) { if (N(sUploadCopies, Punto::Subida)) return; Graba(3, p, 0); MapRing(16); CommitRing(); }
	void WriteData(int p) { if (N(sWriteData, Punto::Subida)) return; Graba(4, p, 0); e.sucia[p] = 0; }
	void BeginReadback(int p) {
		if (N(sBeginReadback, Punto::Copia)) return;
		Graba(5, p, 0); ++e.lecturas_pendientes; ++e.tick; Flush();
	}
	void FinishReadback() { if (N(sFinishReadback, Punto::Flush)) return; if (e.lecturas_pendientes) { --e.lecturas_pendientes; Flush(); } }
	void Download(int p) { if (N(sDownload, Punto::Copia)) return; Graba(6, p, 0); ++e.tick; }
	void ReadMemory(int p) { if (N(sReadMemory, Punto::Copia)) return; Download(p); e.gpu_escrito &= ~(uint64_t {1} << p); Ensucia(p); }
	bool LodGpu() { if (N(sLodGpu, Punto::Barrera)) return false; Graba(7, 0, 0); Graba(8, 0, 0); return true; }
	void LodCpu() { if (N(sLodCpu, Punto::Barrera)) return; Graba(8, 1, 0); ++e.tick; }
	void GrowBda() { if (N(sGrowBda, Punto::Copia)) return; Graba(9, e.bda, 0); e.bda *= 2; }
	void Split(int p) { if (N(sSplit, Punto::Copia)) return; if (e.dueno[p] >= 0) { Graba(10, p, 0); e.dueno[p] = -1; ++e.epoca_registro; } }
	void Prefetch() { if (N(sPrefetch, Punto::Flush)) return; Flush(); }
	void FillBuf(int p) { if (N(sFill, Punto::Limpieza)) return; ++e.tex_invalidada; const int b = Find(p); if (b >= 0) BFill(b); }
	void CopyBuf(int a, int b) { if (N(sCopy, Punto::Copia)) return; ++e.tex_invalidada; const int x = Find(a), y = Find(b); if (x >= 0 && y >= 0 && x != y) CopyFrom(x, y); }
	void CopyLinear(int a, int b) { if (N(sCopyLinear, Punto::Copia)) return; e.tex_invalidada += 2; CopyBuf(a, b); }
	void Defrag() { if (N(sDefrag, Punto::Copia)) return; ++e.pase_defrag; for (int b = 0; b < kBuffers; ++b) if (e.vivo[b]) { CopyFrom(b, b); break; } }
	void BufRam() { if (N(sBufRam, Punto::Copia)) return; for (int b = kBuffers - 1; b >= 0; --b) if (e.vivo[b] && e.lru[b] + 8 < e.reloj) { CopyFrom(b, b); e.lru[b] = e.reloj; break; } }
	bool Spilled() { if (N(sSpilled, Punto::Copia)) return false; Graba(11, 0, 0); return true; }
	void Gc() {
		if (N(sGc, Punto::Otro)) return;
		for (int b = 0; b < kBuffers; ++b) if (e.vivo[b] && e.lru[b] + 16 < e.reloj) { e.vivo[b] = 0; ++e.epoca_registro; for (auto& d: e.dueno) if (d == b) d = -1; }
	}
	bool Renote(int p) { if (N(sRenote, Punto::Otro)) return false; e.gpu_escrito |= uint64_t {1} << p; return true; }
	void Stage(int p) { if (N(sStage, Punto::Subida)) return; MapRing(8); CommitRing(); Graba(12, p, 0); }
	void Invalidate(int p) { if (N(sInvalidate, Punto::Otro)) return; Ensucia(p); }
	void Flush() { ++e.tick; }

	// --- streamBuffer.cpp ---
	bool MapRing(uint64_t n) {
		if (N(sMap, Punto::Subida)) return false;
		uint64_t off = e.anillo_off;
		if (off + n > kRing) { off = 0; e.marca = e.vigilancias; e.vigilancias = 0; if (!Wait()) return false; }
		e.anillo_off = off; e.anillo_mapeado = n; return true;
	}
	void CommitRing() { if (N(sCommit, Punto::Subida)) return; BFlush(); e.anillo_off += e.anillo_mapeado; ++e.vigilancias; }
	uint64_t CopyRing(uint64_t n) { if (N(sCopyRing, Punto::Subida)) return 0; if (!MapRing(n)) return ++e.exits, 0; /* EXIT_IF del real */ const auto o = e.anillo_off; CommitRing(); return o; }
	bool Wait() { if (N(sWait, Punto::Otro)) return false; if (e.marca) { ++e.esperas; --e.marca; } return true; }
	void Resolve(uint64_t t) { if (N(sResolve, Punto::Otro)) return; if (e.vigilancias) e.tick = std::max(e.tick, t); }
	void BWrite(int p) { if (N(sBWrite, Punto::Subida)) return; e.sucia[p] = 0; BFlush(); }
	void BFlush() { if (N(sBFlush, Punto::Flush)) return; Graba(13, e.anillo_off, 0); }
	void CopyFrom(int a, int b) { if (N(sCopyFrom, Punto::Copia)) return; Graba(14, a, b); Graba(15, a, b); e.lru[a] = ++e.reloj; }
	void CopyInRun(int a, int b) { if (N(sCopyInRun, Punto::Copia)) return; Graba(16, a, b); }
	void BFill(int b) { if (N(sBFill, Punto::Limpieza)) return; Graba(17, b, 0); }
	void Resident(int b) { if (N(sResident, Punto::Otro)) return; ++e.tick; BFill(b); }
	void Reclaim() { if (N(sReclaim, Punto::Flush)) return; ++e.tick; }

	// Una operacion del juego (llamada de entrada), elegida por `op`.
	void Op(int op, int p, int q, uint64_t r) {
		switch (op % kOps) {
			case 0: case 1: case 2: (void)Obtain(p, r & 1); break;
			case 3: (void)Find(p); break;
			case 4: case 5: (void)Sync(p, r & 1, r & 2); break;
			case 6: UploadCopies(p); break;
			case 7: WriteData(p); break;
			case 8: BeginReadback(p); break;
			case 9: FinishReadback(); break;
			case 10: Download(p); break;
			case 11: ReadMemory(p); break;
			case 12: if (!LodGpu()) LodCpu(); break;
			case 13: GrowBda(); break;
			case 14: Split(p); break;
			case 15: Prefetch(); break;
			case 16: FillBuf(p); break;
			case 17: CopyBuf(p, q); break;
			case 18: CopyLinear(p, q); break;
			case 19: Defrag(); break;
			case 20: BufRam(); break;
			case 21: (void)Spilled(); break;
			case 22: Gc(); break;
			case 23: (void)Renote(p); break;
			case 24: Stage(p); break;
			case 25: Invalidate(p); break;
			case 26: (void)CopyRing(1 + r % 64); break;
			case 27: Resolve(e.tick + (r & 3)); break;
			case 28: BWrite(p); break;
			case 29: CopyInRun(p % kBuffers, q % kBuffers); break;
			case 30: Resident(p % kBuffers); break;
			case 31: Reclaim(); break;
			// Sitios internos llamados como entrada (para que el control de cada uno sea alcanzable).
			case 32: (void)Create(p); break;
			case 33: if (e.vivo[p % kBuffers] && e.vivo[q % kBuffers] && p % kBuffers != q % kBuffers) Join(p % kBuffers, q % kBuffers); break;
			case 34: UploadDirty(p); break;
			case 35: (void)MapRing(1 + r % 64); break;
			case 36: CommitRing(); break;
			case 37: (void)Wait(); break;
			case 38: BFlush(); break;
			case 39: CopyFrom(p % kBuffers, q % kBuffers); break;
			case 40: BFill(p % kBuffers); break;
			default: Ensucia(p); break; // la CPU del juego escribe (no es un sitio)
		}
	}
};

struct Res {
	uint64_t pasos = 0, avisos = 0, puras = 0, fallos_activo = 0, fallos_apagado = 0, cmds_en_aviso = 0;
};

// Una semilla: secuencia aleatoria; cada paso se hace a veces en modo activo (prevalidacion) y luego en serie.
Res Corre(uint64_t semilla, uint64_t pasos, int quitado) {
	std::mt19937_64 rng(semilla);
	Doble a(true, quitado), ref(false, -1);
	Res r;
	for (uint64_t i = 0; i < pasos; ++i) {
		const int      op = static_cast<int>(rng() % kOps), p = static_cast<int>(rng() % kPages), q = static_cast<int>(rng() % kPages);
		const uint64_t x  = rng();
		if (op != kCpu && (x >> 40) % 3 == 0) { // prevalidacion: modo activo
			const Estado antes = a.e;
			const size_t c0    = a.cmds.size();
			bool         aviso;
			{
				PG::Ambito ambito;
				a.Op(op, p, q, x);
				aviso = ambito.necesita();
			}
			const bool cambio = !(a.e == antes) || a.cmds.size() != c0;
			if (aviso) ++r.avisos; else ++r.puras;
			if (aviso && a.cmds.size() != c0) ++r.cmds_en_aviso;
			if (cambio) {
				++r.fallos_activo;
				a.e = antes; a.cmds.resize(c0); // sigue desde el estado bueno
			}
		}
		// Serie (modo apagado): el doble con comprobaciones == la referencia sin ellas.
		a.Op(op, p, q, x);
		ref.Op(op, p, q, x);
		if (!(a.e == ref.e) || a.cmds != ref.cmds) {
			++r.fallos_apagado;
			a.e = ref.e; a.cmds = ref.cmds;
		}
		if (a.cmds.size() > 4096) { a.cmds.clear(); ref.cmds.clear(); }
		++r.pasos;
	}
	return r;
}

uint64_t SumaContadores() {
	uint64_t s = 0;
	for (int i = 0; i < static_cast<int>(Punto::Count); ++i) s += PG::LeeContador(static_cast<Punto>(i));
	return s;
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t pasos    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const int      semillas = argc > 2 ? std::atoi(argv[2]) : 3;
	const int      hilos    = argc > 3 ? std::atoi(argv[3]) : 8;
	int            malos    = 0;

	// 1-3: semillas en hilos a la vez (thread_local por hilo; contadores atomicos compartidos).
	const uint64_t c0 = SumaContadores();
	std::vector<Res>         res(static_cast<size_t>(semillas * hilos));
	std::vector<std::thread> th;
	for (int s = 0; s < semillas * hilos; ++s)
		th.emplace_back([&, s] { res[static_cast<size_t>(s)] = Corre(0x9E3779B97F4A7C15ull * (s + 1), pasos / hilos, -1); });
	for (auto& t: th) t.join();
	Res tot;
	for (auto& x: res) {
		tot.pasos += x.pasos; tot.avisos += x.avisos; tot.puras += x.puras;
		tot.fallos_activo += x.fallos_activo; tot.fallos_apagado += x.fallos_apagado; tot.cmds_en_aviso += x.cmds_en_aviso;
	}
	const uint64_t contados = SumaContadores() - c0;
	std::printf("pasos %llu  avisos %llu  consultas puras %llu  cambios con modo activo %llu  comandos en aviso %llu  "
	            "apagado != referencia %llu  contadores %llu (>= avisos)\n",
	            (unsigned long long)tot.pasos, (unsigned long long)tot.avisos, (unsigned long long)tot.puras,
	            (unsigned long long)tot.fallos_activo, (unsigned long long)tot.cmds_en_aviso,
	            (unsigned long long)tot.fallos_apagado, (unsigned long long)contados);
	if (tot.fallos_activo || tot.fallos_apagado || tot.cmds_en_aviso || contados < tot.avisos || tot.avisos == 0) malos++;

	// 4: controles, cada sitio sin comprobacion (un hilo, pocas semillas).
	if (argc <= 4 || std::atoi(argv[4]) != 0) {
		int detectados = 0, total = 0;
		for (int s = 0; s < sCount; ++s) {
			Res c;
			for (int k = 0; k < semillas; ++k) {
				const auto x = Corre(1234 + k, std::min<uint64_t>(pasos / 10 + 1000, 400000), s);
				c.fallos_activo += x.fallos_activo; c.fallos_apagado += x.fallos_apagado;
			}
			++total;
			if (c.fallos_activo > 0) ++detectados;
			else std::printf("  control sitio %d: NO detectado\n", s);
		}
		std::printf("controles: %d de %d sitios sin comprobacion detectados\n", detectados, total);
		if (detectados != total) malos++;
	}
	std::printf(malos ? "FALLO\n" : "OK\n");
	return malos ? 1 : 0;
}
