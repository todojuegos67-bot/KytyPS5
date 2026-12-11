#pragma once
// (TEX-CERCA, 12-11) KYTY_TEX_CERCA=1 (apagado por defecto). Streaming de texturas como un juego de PC con el pool del
// juego en 2048 MiB: las de CERCA nunca bajan de su mip deseado; las LEJANAS bajan de una en una, un trozo cada vez.
//
// Ghidra (eboot PPSA01341 01.007.000, base 0; en ejecucion eboot en 0x900000000):
//  - 0xac9d80 envoltorio: FUN_00ac9da0(mgr) y salta a 0xac9ea0 = actualizacion del pool (mgr = rdi). Peticiones de
//    0x28 B en *(mgr+0x2008), indice u16; bitsets mgr+0x282028 (subir) y mgr+0x284028 (bajar); fijo mgr+0x286048.
//  - Peticion: +0 trozos actuales, +8 CTexture*, +0x12 deseado (lo calcula 0xac5b70 con el mip que pide la GPU =
//    tamano en pantalla = distancia), +0x13 maximo, +0x14 minimo, +0x1c bit31 = no muestreada, tex+0x6c > 0 fijada.
//  - FUN_009015e0(tex, n) = bytes con n trozos: tabla tex+0x70 (0x48 B por trozo), (*(u32*)(+4) + *(u64*)(+8)) & ~0xffff.
//  - Subidas: lista ordenada con 0xacc070 modo 1 (llamada que vuelve a 0xacae4x); se sube en orden mientras quepa en el
//    presupuesto (0xacb0e0-0xacb16a: tamano <= libre, o fijada). Con el pool lleno las cercanas se quedaban sin subir.
//  - Pasada 1 (0xacb009 call 0xacc070 modo 3, vuelve a 0xacb00e): baja al deseado las que tienen mas trozos de los
//    deseados, para en cuanto cabe. Pasada 2 (0xacb432, otro 0xacc070 modo 3): si aun falta, pone +0x12 = 0 (TODO al
//    minimo) a cada textura de la lista hasta que cabe -> borrosas de golpe, tambien las de cerca. El juego solo aplica
//    el deseado despues (0xac5da0 lee +0x12: decommit 0x9014f4 / commit 0x901330), asi que se puede corregir al volver.
// Aqui:
//  - 0xac9ea0 desviado: guarda mgr, corre el original, y al volver deshace la pasada 2 en las cercanas (vuelven a su
//    deseado) y la hace gradual en las lejanas (deseado - 1 trozo, nunca bajo el minimo; la siguiente actualizacion,
//    si aun no cabe, baja otro trozo).
//  - 0xacc070 desviado: tras ordenar, modo 1 pone las cercanas PRIMERO (suben antes que las lejanas); modo 3 pone las
//    cercanas al FINAL (se bajan antes las lejanas).
//  Cercana = no fijada, muestreada este fotograma y lejania (maximo - deseado) < 2 trozos (la misma medida que usa
//  tex-stream.h). Fijadas: el juego ya las deja enteras.
// Velocidad (Ghidra 0xac9ea0, 0xac9f5f lee textureMaxLoadsInFlight *0x2f69d98, convar en FUN_00ad3070 0xad5046, de
// fabrica 8): huecos de carga = 8 - cargas en vuelo; se dan en el orden de la lista modo 1 y solo si caben en lo libre.
// Con las cercanas primero en esa lista se llevan los huecos antes que las lejanas; ds-settings sube el limite a 16
// con KYTY_TEX_CERCA=1. textureMinUnusedFramesForUnload (*0x2f69c98, 5) solo afecta a bajar.
// Linea [tex-cerca] cada 5 s (incluye la espera media/maxima de las cercanas hasta tener su mip).

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "tex-stream.h" // KYTY_TEXSTREAM_OK, KYTY_TEXSTREAM_SYSV y declaraciones de Windows

namespace TexCerca {

constexpr uint64_t kBase      = 0x900000000ull;
constexpr uint64_t kUpdRva    = 0xac9ea0;
constexpr uint64_t kSortRva   = 0xacc070;
constexpr uint64_t kUpdFin    = 0xacb5c0; // fin de 0xac9ea0 (llamadas a 0xacc070 desde dentro)
constexpr uint64_t kPasada1Ret = 0xacb00e;
constexpr int      kLejaniaCerca = 2;

constexpr uint8_t kUpdPro[17]  = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41,
                                  0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xe4, 0xe0};
constexpr uint8_t kSortPro[15] = {0x48, 0x39, 0xf7, 0x0f, 0x84, 0xa7, 0x01, 0x00, 0x00, 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57};

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TEX_CERCA");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[tex-cerca] KYTY_TEX_CERCA=%d: cercanas nunca bajan de su mip, lejanas bajan de trozo en trozo (0xac9ea0/0xacc070)\n", r ? 1 : 0);
		std::fflush(stdout);
		return r;
	}();
	return on;
}

inline std::atomic<bool>     g_instalado {false};
inline std::atomic<uint64_t> c_cercas_protegidas {0}, c_lejanas_bajadas {0}, c_cercas_primero {0}, c_pasadas2 {0};
inline std::atomic<uint64_t> g_exceso_bytes {0}; // ultimo exceso sobre el pool por proteger cercanas

using FnUpd  = void(KYTY_TEXSTREAM_SYSV*)(uint8_t*);
using FnSort = void(KYTY_TEXSTREAM_SYSV*)(uint16_t*, uint16_t*, uint32_t);
inline FnUpd  g_upd  = nullptr;
inline FnSort g_sort = nullptr;

inline thread_local uint8_t* t_mgr = nullptr;

// Espera de las cercanas: desde que entran en la lista de subidas (0xacc070 modo 1) con menos trozos que el deseado
// hasta que los tienen (+0 >= +0x12). Solo el hilo del streamer.
inline uint32_t g_ini[0x10000];   // ms+1 del inicio por indice de peticion (0 = sin esperar)
inline uint16_t g_pend[4096];
inline uint32_t g_npend = 0;
inline std::atomic<uint64_t> c_esp_n {0}, c_esp_suma {0}, c_esp_max {0};
inline uint32_t AhoraMs() {
	return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()) | 1u;
}
struct Guardada {
	uint16_t idx;
	uint8_t  deseado;
	bool     cerca;
};
inline Guardada t_p2[0x10000]; // solo el hilo del streamer del juego (0xac9ea0)
inline uint32_t t_p2n = 0;

inline uint8_t* Req(uint8_t* mgr, uint16_t i) { return *reinterpret_cast<uint8_t**>(mgr + 0x2008) + static_cast<uint64_t>(i) * 0x28; }

inline uint64_t Bytes(const uint8_t* tex, int n) { // FUN_009015e0
	const uint8_t* t = *reinterpret_cast<uint8_t* const*>(tex + 0x70);
	return (static_cast<uint64_t>(*reinterpret_cast<const uint32_t*>(t + 4 + n * 0x48)) +
	        *reinterpret_cast<const uint64_t*>(t + 8 + n * 0x48)) & ~0xffffull;
}

inline bool Cerca(const uint8_t* req) {
	const uint8_t* tex = *reinterpret_cast<uint8_t* const*>(req + 8);
	if (tex == nullptr || *reinterpret_cast<const int32_t*>(tex + 0x6c) > 0) return false; // fijada: el juego ya la respeta
	if ((*reinterpret_cast<const uint32_t*>(req + 0x1c) & 0x80000000u) != 0) return false;  // no muestreada
	return static_cast<int>(req[0x13]) - static_cast<int>(req[0x12]) < kLejaniaCerca;
}

inline void KYTY_TEXSTREAM_SYSV GanchoSort(uint16_t* b, uint16_t* e, uint32_t modo) {
	if (b == e) return;
	g_sort(b, e, modo);
	const uint64_t ret = reinterpret_cast<uint64_t>(__builtin_return_address(0)) - kBase;
	uint8_t*       mgr = t_mgr;
	if (mgr == nullptr || ret < kUpdRva || ret >= kUpdFin) return;
	if (modo == 1) { // subidas: cercanas primero
		auto* m = std::stable_partition(b, e, [&](uint16_t i) { return Cerca(Req(mgr, i)); });
		c_cercas_primero.fetch_add(static_cast<uint64_t>(m - b), std::memory_order_relaxed);
		const uint32_t ahora = AhoraMs();
		for (uint16_t* p = b; p != m && g_npend < 4096; ++p) {
			const uint8_t* r = Req(mgr, *p);
			if (g_ini[*p] == 0 && *reinterpret_cast<const int32_t*>(r) < r[0x12]) g_ini[*p] = ahora, g_pend[g_npend++] = *p;
		}
	} else if (modo == 3) { // bajadas: lejanas primero
		std::stable_partition(b, e, [&](uint16_t i) { return !Cerca(Req(mgr, i)); });
		if (ret != kPasada1Ret) { // pasada 2: guarda el deseado de cada una para deshacerla al volver
			t_p2n = 0;
			for (uint16_t* p = b; p != e && t_p2n < 0x10000; ++p) {
				const uint8_t* r = Req(mgr, *p);
				t_p2[t_p2n++]    = {*p, r[0x12], Cerca(r)};
			}
		}
	}
}

// (cerca-rapida) Por que esperaban (log 20261211-082149-072: media 0,8-2 s, max 11 s): Ghidra 0xac9ea0, las subidas
// (0xacb0e0-0xacb16a) solo entran si caben en lo libre del pool (mgr+0x286038 = pool<<20 - fijo mgr+0x286048); la
// pasada 1 solo suelta trozos POR ENCIMA del deseado (y tras textureMinUnusedFramesForUnload=5 fotogramas, 0xacabc8) y
// la pasada 2 solo corre con lo libre < 0. Con el pool lleno de lejanas en su deseado no se suelta nada: la cercana
// espera a que alguna lejana deje de verse. Ademas, si la cercana no cabe, el bucle sigue y da el hueco a lejanas mas
// pequenas que si caben. Aqui: si hay cercanas esperando > 32 ms, se baja 1 trozo a las lejanas residentes (las mas
// lejanas primero; bitset de residentes mgr+0x10) hasta cubrir lo que faltan, como mucho 96 MiB por actualizacion
// (sin tirones): deseado - 1 y su bit en mgr+0x284028 (el mismo que pone la pasada 1: el juego hace el decommit), y
// un tope en TexStream::g_cerca_tope para que 0xac5b70 no lo vuelva a subir mientras siga lejos.
inline std::atomic<uint64_t> c_sitio_bytes {0}, c_sitio_n {0};
inline void HacerSitio(uint8_t* mgr) {
	if (!TexStream::g_cerca_on.load(std::memory_order_relaxed)) return;
	uint8_t* base = *reinterpret_cast<uint8_t**>(mgr + 0x2008);
	TexStream::g_cerca_reqs.store(base, std::memory_order_relaxed);
	const int64_t libre0 = *reinterpret_cast<const int64_t*>(mgr + 0x286038);
	if (g_npend == 0) { // sin cercanas esperando y con sitio: los topes de las lejanas se sueltan poco a poco (32 por vez)
		static uint32_t cursor = 0;
		if (libre0 > (128ll << 20)) {
			for (int n = 0, k = 0; k < 4096 && n < 32; k++, cursor = (cursor + 1) & 0xffffu)
				if (TexStream::g_cerca_tope[cursor] != 0xff) TexStream::g_cerca_tope[cursor] = 0xff, n++;
		}
		return;
	}
	const uint32_t ahora = AhoraMs();
	uint64_t       falta = 0;
	for (uint32_t k = 0; k < g_npend; k++) {
		const uint16_t i = g_pend[k];
		if (ahora - g_ini[i] < 32) continue;
		const uint8_t* r   = Req(mgr, i);
		const uint8_t* tex = *reinterpret_cast<uint8_t* const*>(r + 8);
		const int      act = *reinterpret_cast<const int32_t*>(r);
		if (tex == nullptr || act < 0 || act >= r[0x12]) continue;
		const uint64_t q = Bytes(tex, r[0x12]), y = Bytes(tex, act);
		if (q > y) falta += q - y;
	}
	const int64_t libre = *reinterpret_cast<const int64_t*>(mgr + 0x286038);
	if (libre > 0) falta = falta > static_cast<uint64_t>(libre) ? falta - static_cast<uint64_t>(libre) : 0;
	if (falta == 0) return;
	falta = std::min<uint64_t>(falta, 96ull << 20u);
	const uint64_t* res = reinterpret_cast<const uint64_t*>(mgr + 0x10);
	uint64_t*       baja = reinterpret_cast<uint64_t*>(mgr + 0x284028);
	uint64_t        hecho = 0;
	for (int lej_min = 4; lej_min >= 2 && hecho < falta; lej_min--) {
		for (uint32_t wd = 0; wd < 1024 && hecho < falta; wd++) {
			for (uint64_t m = res[wd]; m != 0 && hecho < falta; m &= m - 1) {
				const uint32_t i   = wd * 64u + static_cast<uint32_t>(__builtin_ctzll(m));
				uint8_t*       r   = Req(mgr, static_cast<uint16_t>(i));
				const uint8_t* tex = *reinterpret_cast<uint8_t* const*>(r + 8);
				if (tex == nullptr || *reinterpret_cast<const int32_t*>(tex + 0x6c) > 0) continue; // fijada
				const int act = *reinterpret_cast<const int32_t*>(r), w = r[0x12], mx = r[0x13], mn = r[0x14];
				const bool no_m = (*reinterpret_cast<const uint32_t*>(r + 0x1c) & 0x80000000u) != 0;
				const int  lej  = no_m ? 99 : mx - w;
				if (lej < lej_min || (lej_min < 4 && lej >= lej_min + 1)) continue; // por capas: >=4 primero, luego 3, luego 2
				if (act <= mn || act <= 0 || act > mx) continue;
				const int nuevo = act - 1;
				const uint64_t a = Bytes(tex, act), z = Bytes(tex, nuevo);
				if (a <= z) continue;
				r[0x12] = static_cast<uint8_t>(nuevo);
				baja[i >> 6] |= 1ull << (i & 63u);
				TexStream::g_cerca_tope[i] = static_cast<uint8_t>(nuevo);
				hecho += a - z;
				c_sitio_n.fetch_add(1, std::memory_order_relaxed);
			}
		}
	}
	c_sitio_bytes.fetch_add(hecho, std::memory_order_relaxed);
}

inline void KYTY_TEXSTREAM_SYSV GanchoUpd(uint8_t* mgr) {
	t_mgr = mgr;
	t_p2n = 0;
	g_upd(mgr);
	if (t_p2n != 0) {
		c_pasadas2.fetch_add(1, std::memory_order_relaxed);
		uint64_t exceso = 0;
		for (uint32_t k = 0; k < t_p2n; k++) {
			const auto& g = t_p2[k];
			uint8_t*    r = Req(mgr, g.idx);
			if (r[0x12] == g.deseado) continue; // la pasada 2 no llego a ella
			const uint8_t* tex = *reinterpret_cast<uint8_t* const*>(r + 8);
			if (g.cerca) {
				r[0x12] = g.deseado; // cercana: nunca por debajo de su deseado
				if (tex != nullptr) {
					const int act = *reinterpret_cast<const int32_t*>(r);
					const uint64_t a = Bytes(tex, std::min<int>(g.deseado, act)), z = Bytes(tex, 0);
					if (a > z) exceso += a - z;
				}
				c_cercas_protegidas.fetch_add(1, std::memory_order_relaxed);
			} else {
				int nuevo = static_cast<int>(g.deseado) - 1; // lejana: un trozo, no todo de golpe
				if (nuevo < r[0x14]) nuevo = r[0x14];
				if (nuevo < 0) nuevo = 0;
				r[0x12] = static_cast<uint8_t>(nuevo);
				c_lejanas_bajadas.fetch_add(1, std::memory_order_relaxed);
			}
		}
		g_exceso_bytes.store(exceso, std::memory_order_relaxed);
		t_p2n = 0;
	}
	if (g_npend != 0) { // cercanas que ya tienen su mip (o dejaron de ser cercanas)
		const uint32_t ahora = AhoraMs();
		uint32_t       w     = 0;
		for (uint32_t k = 0; k < g_npend; k++) {
			const uint16_t i = g_pend[k];
			const uint8_t* r = Req(mgr, i);
			const bool     ya = *reinterpret_cast<const int32_t*>(r) >= r[0x12];
			if (ya || !Cerca(r) || ahora - g_ini[i] > 60000) {
				if (ya) {
					const uint64_t d = ahora - g_ini[i];
					c_esp_n.fetch_add(1, std::memory_order_relaxed);
					c_esp_suma.fetch_add(d, std::memory_order_relaxed);
					uint64_t mx = c_esp_max.load(std::memory_order_relaxed);
					while (d > mx && !c_esp_max.compare_exchange_weak(mx, d)) {}
				}
				g_ini[i] = 0;
			} else {
				g_pend[w++] = i;
			}
		}
		g_npend = w;
	}
	HacerSitio(mgr);
	t_mgr = nullptr;
}

#if KYTY_TEXSTREAM_OK
inline bool Desviar(uint64_t rva, const uint8_t* pro, size_t pro_len, size_t copiar, uint64_t destino, void** tramp_out,
                    bool salta_si_vacio) {
	auto* at = reinterpret_cast<uint8_t*>(kBase + rva);
	if (IsBadReadPtr(at, 16) != 0 || std::memcmp(at, pro, pro_len) != 0) return false;
	auto* tramp = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, 0x3000, 0x40));
	if (tramp == nullptr) return false;
	// Trampolin: prologo copiado (sin rip-relativo) + jmp [rip+0] a rva+copia. Para 0xacc070 se salta el "cmp/jz"
	// (b == e lo trata GanchoSort) y se copia desde el push rbp.
	const size_t desde = salta_si_vacio ? 9 : 0;
	std::memcpy(tramp, at + desde, copiar - desde);
	uint8_t* j = tramp + (copiar - desde);
	j[0] = 0xff, j[1] = 0x25;
	std::memset(j + 2, 0, 4);
	const uint64_t vuelta = kBase + rva + copiar;
	std::memcpy(j + 6, &vuelta, 8);
	FlushInstructionCache(GetCurrentProcess(), tramp, 64);
	*tramp_out = tramp;
	alignas(16) uint8_t nuevo[16];
	nuevo[0] = 0xff, nuevo[1] = 0x25;
	std::memset(nuevo + 2, 0, 4);
	std::memcpy(nuevo + 6, &destino, 8);
	nuevo[14] = at[14], nuevo[15] = at[15];
	unsigned long viejo = 0;
	if (VirtualProtect(at, 16, 0x40, &viejo) == 0) return false;
	alignas(16) long long esperado[2];
	std::memcpy(esperado, at, 16);
	long long nv[2];
	std::memcpy(nv, nuevo, 16);
	const bool ok = _InterlockedCompareExchange128(reinterpret_cast<volatile long long*>(at), nv[1], nv[0], esperado) != 0;
	unsigned long tmp = 0;
	VirtualProtect(at, 16, viejo, &tmp);
	FlushInstructionCache(GetCurrentProcess(), at, 16);
	return ok;
}
#endif

// Hilo de render, cuando el eboot ya esta cargado. Primero el sort (sin mgr aun no hace nada), despues la actualizacion.
inline bool Instalar() {
#if KYTY_TEXSTREAM_OK
	static bool probado = false;
	if (probado) return g_instalado.load();
	probado = true;
	void* ts = nullptr;
	void* tu = nullptr;
	// 0xacc070: cmp rdi,rsi(3) jz rel32(6) push rbp(1) mov rbp,rsp(3) push r15(2) = 15 B; trampolin desde 0xacc079.
	const bool s = Desviar(kSortRva, kSortPro, sizeof(kSortPro), 15, reinterpret_cast<uint64_t>(&GanchoSort), &ts, true);
	if (s) g_sort = reinterpret_cast<FnSort>(ts);
	// 0xac9ea0: push rbp .. push rbx (13 B) + and rsp,-0x20 (4 B) = 17 B, sin rip-relativo.
	const bool u = s && Desviar(kUpdRva, kUpdPro, sizeof(kUpdPro), 17, reinterpret_cast<uint64_t>(&GanchoUpd), &tu, false);
	if (u) g_upd = reinterpret_cast<FnUpd>(tu);
	g_instalado.store(s && u);
	std::memset(TexStream::g_cerca_tope, 0xff, sizeof(TexStream::g_cerca_tope));
	TexStream::g_cerca_on.store(s && u && TexStream::Instalar()); // gancho de 0xac5b70 (topes de las lejanas)
	std::printf("[tex-cerca] ganchos eboot+0xacc070 %s, eboot+0xac9ea0 %s\n", s ? "PUESTO" : "NO (eboot distinto?)", u ? "PUESTO" : "NO");
	std::fflush(stdout);
	return s && u;
#else
	return false;
#endif
}

// Hilo de render, llamado a menudo: instala la primera vez y escribe la linea cada 5 s.
inline void Tick(uint64_t now_ms) {
	if (!On()) return;
	Instalar();
	static uint64_t last = 0;
	if (last == 0) last = now_ms;
	if (now_ms - last < 5000) return;
	last = now_ms;
	const uint64_t en = c_esp_n.exchange(0), es = c_esp_suma.exchange(0);
	std::printf("[tex-cerca] 5 s: gancho %s; cercanas protegidas %llu (subidas primero %llu), lejanas bajadas 1 trozo %llu, "
	            "pasadas 2 del juego %llu; exceso sobre el pool por las cercanas %llu MiB; espera de las cercanas hasta su mip media %llu ms, max %llu ms (%llu, %u esperando); sitio hecho bajando lejanas %llu trozos (%llu MiB), topes reaplicados %llu\n",
	            g_instalado.load() ? "puesto" : "NO", static_cast<unsigned long long>(c_cercas_protegidas.exchange(0)),
	            static_cast<unsigned long long>(c_cercas_primero.exchange(0)), static_cast<unsigned long long>(c_lejanas_bajadas.exchange(0)),
	            static_cast<unsigned long long>(c_pasadas2.exchange(0)), static_cast<unsigned long long>(g_exceso_bytes.load() >> 20u),
	            static_cast<unsigned long long>(en != 0 ? es / en : 0), static_cast<unsigned long long>(c_esp_max.exchange(0)),
	            static_cast<unsigned long long>(en), g_npend, static_cast<unsigned long long>(c_sitio_n.exchange(0)),
	            static_cast<unsigned long long>(c_sitio_bytes.exchange(0) >> 20u), static_cast<unsigned long long>(TexStream::c_cerca_topadas.exchange(0)));
	std::fflush(stdout);
}

} // namespace TexCerca
