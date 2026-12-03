#pragma once
// (faltas3) KYTY_FALTAS_RECICLADO (sin variable o 1: encendido desde faltas3b; 0 apagado; 2 A/B dentro de la partida, cambia cada
// ventana de 5 s de KYTY_TECHO). Log T50 20261127-111950-777: la falta de escritura normal en DefaultTagg cuesta
// ~430 us en el hilo de envio, casi todo BufferCache::InvalidateMemory -> ReadMemory: lee de vuelta lo que la GPU
// escribio en la pagina para no perderlo, antes de que la CPU escriba (10.9 ms/fot en 25 faltas).
// Ghidra (eboot 01.007.000) FUN_00811f60, TaggedFrameAllocator::Allocate (this, bytes, align): asignador "bump" por
// hueco (this+0xb8+i*0x30, i = FUN_00832c80() < 0x14; si no, this+0x478 con cerrojo): [+0] cursor, [+8] lo que queda;
// devuelve el cursor alineado (uVar5) y lo avanza. Al acabarse el trozo, el resto (> 0x17 B) va a la lista libre del
// hueco (nodo escrito DENTRO de la memoria libre: 0x812046) y toma otro de la lista (LAB_0081209f) o uno nuevo
// (vtable +0xf8). Lo que devuelve es memoria que nadie usa desde ese momento: su contenido anterior esta muerto (el
// nuevo dueno lo escribe antes de que nada lo lea).
// La regla: cada reserva (gancho ya instalado de 0x811f60, OnFrameAllocAfter) marca muertos los granulos de 8 B que
// cubre ENTEROS; cada escritura de la GPU que el seguimiento anota (MemoryTracker::MarkRegionAsGpuModified y la subida
// con is_written) borra las marcas de los granulos que toca (aunque sea en parte). Una pagina con los 512 granulos
// marcados tiene TODO lo que la GPU escribio en ella reservado de nuevo despues: muerto. Solo entonces su falta de
// escritura no lee de vuelta: BufferCache::InvalidateMemoryForWrite de la pagina entera (descarta lo de la GPU, sin
// esperarla). Cualquier otra pagina (sin entrada, con un granulo sin marcar, sin escritura de GPU vista) sigue igual.
// Una carrera solo puede quitar marcas (mas lecturas de vuelta), nunca ponerlas sobre bytes vivos: la GPU solo escribe
// rangos vivos, y el juego no vuelve a reservar lo que la GPU aun escribe.
// Verificacion (siempre que esta encendido): 1 de cada 16 candidatas hace la lectura de vuelta normal y cuenta los
// bytes que trajo (lo que se habria descartado). Es informativo: esos bytes son de reservas muertas. Lo que si apaga
// todo para siempre: una candidata cuya pagina tiene bytes de la GPU que la tabla nunca vio escribir (g_miss).
#include <algorithm>
#include <atomic>
#include <new>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <x86intrin.h>
#endif
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "common/guardedCopy.h" // (faltas-envio2: LibresAhora)

namespace FaltasReciclado {

// (sync2, KYTY_TECHO) Reparto del tramo "buffers" de la falta de escritura: la falta pone t_medir y
// MemoryTracker::InvalidateRegion suma la espera de los cerrojos de region y el on_flush (lectura de vuelta /
// descarte, con su SendCommandSync); el resto es trabajo propio. Ciclos.
inline thread_local bool     t_medir = false;
inline std::atomic<uint64_t> g_inv_lock {0}, g_inv_flush {0}, g_inv_regions {0};
// (sync3) Dentro de on_flush (BufferCache::ReadMemory en el hilo del juego): espera a la GPU (cola de lecturas de vuelta /
// semaforo maestro y operaciones prioritarias), copia a la memoria del juego (WriteBackGpuOwned), put-in de bytes
// guardados (PageManager::ApplyDeferredReleases). Ciclos y lecturas de vuelta asincronas.
inline std::atomic<uint64_t> g_rb_wait {0}, g_rb_copy {0}, g_rb_release {0}, g_rb_n {0};
// (sync6) Paginas de la ventana de la lectura de vuelta de una falta: muertas segun la tabla / vivas. Solo mide.
inline std::atomic<uint64_t> g_win_dead {0}, g_win_live {0};

inline std::atomic<int>  g_mode {-1};
inline std::atomic<bool> g_now {false}, g_off {false};
[[nodiscard]] inline int Mode() noexcept {
	int m = g_mode.load(std::memory_order_relaxed);
	if (m >= 0) return m;
	const char* v = std::getenv("KYTY_FALTAS_RECICLADO");
	// (faltas3b) Encendido por defecto: T52 (log 20261127-120905-287, Boletaria hasta el pabellon) A/B en la misma
	// partida 10.93 -> 9.40 ms/fot de faltas en el hilo de envio (-1.53), 13094 faltas sin lectura de vuelta, 0 fallos de
	// seguridad. =0 lo apaga; =2 A/B.
	m             = (v != nullptr && v[0] == '0') ? 0 : (v != nullptr && v[0] == '2') ? 2 : 1;
	g_now.store(m == 1, std::memory_order_relaxed);
	g_mode.store(m, std::memory_order_relaxed);
	std::printf("[faltas-reciclado] KYTY_FALTAS_RECICLADO=%d: %s\n", m,
	            m == 1 ? "encendido: falta de escritura en memoria de frame reservada de nuevo entera tras la GPU sin lectura de vuelta"
	                   : m == 2 ? "A/B cada 5 s (necesita KYTY_TECHO=1)" : "apagado (como antes)");
	std::fflush(stdout);
	return m;
}

constexpr size_t Slots = size_t {1} << 17u; // 128 Ki paginas (512 MiB de memoria de frame), 72 B cada una
struct Entry {
	std::atomic<uint64_t> key {0};      // pagina + 1
	std::atomic<uint64_t> gen {0};      // escrituras de GPU vistas
	std::atomic<uint64_t> bits[8] {};   // 512 granulos de 8 B: muerto
};
inline std::atomic<Entry*> g_table {nullptr};
inline std::atomic<uint64_t> g_full_lost {0};

// ---- (faltas-envio) KYTY_SIN_FALTAS_ENVIO (por defecto 0 = como antes; 1 encendido; 2 A/B cada 5 s con KYTY_TECHO=1) ----
// Log 20261203-105318-531 (8cf97bc, KYTY_TECHO=1, Boletaria + Boss Rush): el hilo de envio pierde 7,4 ms/fot (mediana de 64
// ventanas) en faltas; "escritura" 4,7 ms con 10-13 faltas/fot (~0,4 ms cada una): todo BufferCache::InvalidateMemory ->
// ReadMemory (lectura/descarte 4,6 ms: espera a la GPU 0,95, copia 0,94, put-in de la ventana de 512 KiB 2,1 ms, turnos).
// La tabla de arriba (hash de 128 Ki paginas, claves que nunca se borran, 32 sondas) SE LLENA: "tabla llena" 0 hasta la
// ventana 20 (~100 s) y 287 millones al final ([reservas-frame]: 92 711 paginas de frame a los 60 s, 124 395 a los 120 s,
// 156 941 a los 180 s: mas que sus 131 072 huecos). Desde ahi (1) ninguna pagina nueva puede quedar muerta: las faltas
// de escritura en memoria de frame reciclada vuelven a la lectura de vuelta entera (sin lectura: ~3 000-4 000/5 s antes ->
// 40-700/5 s despues), y (2) cada pagina de cada reserva paga 32 sondas fallidas en el hilo del juego (~1,2 M/s).
// Ghidra (eboot 01.007.000): las escrituras que fallan son de memoria recien entregada por TaggedFrameAllocator
// (FUN_00811f60): 0x812046 `mov %rdx,0x10(%rcx)` escribe el nodo {sig, ant, tamano} de la lista libre DENTRO del resto
// libre del trozo (rcx = resto, rdx = su tamano); 0x9f411f `movl $1,(%rax)` primera palabra de un objeto recien reservado
// (FUN_00805aa0); 0x90d6b6 `vmovsd %xmm1,(%rcx)` vec3 a un flujo de vertices de frame (+0x258, paso 12 B); '?' = memcpy/
// memset del emulador llamado por el juego sobre una reserva nueva. La pagina falla "viva" porque su resto (lo que el
// asignador aun no ha entregado) no esta marcado: muerto de verdad, pero la tabla no lo sabe.
// Con el interruptor:
//  (a) Tabla directa (radix: 1 GiB -> 2 MiB -> pagina) en vez del hash: O(1), sin sondas, NUNCA llena (bloques de 2 MiB
//      de 40 KiB que se crean al reservar en ellos; tope 1024 bloques = 2 GiB de memoria de frame, 40 MiB; pasado el
//      tope, sin entrada = como antes). Las entradas nunca cambian de pagina: un puntero guardado sigue valiendo.
//  (b) El resto del trozo del hilo: tras cada reserva, [cursor, cursor + lo que queda) del hueco del hilo (this+0xb8 +
//      i*0x30, i < 0x14, sin cerrojo: solo lo toca su hilo; el hueco compartido this+0x478 no se mira) es memoria que el
//      asignador aun no ha entregado en este frame: su contenido anterior esta muerto (misma regla que las reservas:
//      el juego no vuelve a usar un trozo que la GPU aun escribe). Se marca una vez por trozo (fin del trozo recordado
//      por hilo). Solo se toma el hueco cuyo cursor es exactamente el fin de ESTA reserva ((dir + bytes + 7) & ~7),
//      leido dos veces igual. Una escritura de la GPU que llegue despues borra las marcas (como siempre): solo puede
//      haber MAS lecturas de vuelta, nunca menos sobre bytes vivos.
// KYTY_SIN_FALTAS_ENVIO_VERIFICAR=1: las marcas del resto se guardan aparte; una escritura de la GPU sobre un granulo
// marcado como resto y aun no entregado (la GPU escribiendo memoria libre: la regla no se cumple) se cuenta y APAGA (b)
// para el resto de la partida. Ademas la verificacion de siempre (1 de cada 16 candidatas con la lectura normal).
inline std::atomic<int>  g_envio_modo {-1};
inline std::atomic<bool> g_envio_now {false}, g_resto_off {false};
inline std::atomic<int>  g_resto_modo {-1}; // (faltas-envio2: KYTY_RESTO_FALTA, mas abajo)
inline std::atomic<bool> g_resto_now {false};

[[nodiscard]] inline int EnvioModo() noexcept {
	int m = g_envio_modo.load(std::memory_order_relaxed);
	if (m >= 0) return m;
	const char* v = std::getenv("KYTY_SIN_FALTAS_ENVIO");
	// (faltas-envio2) Encendido por defecto: log 20261203-112607-328 (70d0f20, A/B en la misma partida) hilo de envio
	// -0,84 a -0,98 ms/fot en todas las ventanas, tabla directa 430 bloques = 16,8 MiB, 0 cierres. =0 lo apaga; =2 A/B.
	m             = (v != nullptr && v[0] == '0') ? 0 : (v != nullptr && v[0] == '2') ? 2 : 1;
	g_envio_now.store(m == 1, std::memory_order_relaxed);
	g_envio_modo.store(m, std::memory_order_relaxed);
	std::printf("[faltas-envio] KYTY_SIN_FALTAS_ENVIO=%d: %s\n", m,
	            m == 1   ? "encendido (por defecto): tabla de paginas muertas directa, sin llenarse (=0 la apaga)"
	            : m == 2 ? "A/B cada 5 s (necesita KYTY_TECHO=1): A = tabla hash de antes, B = tabla directa"
	                     : "apagado con =0 (tabla hash de antes)");
	std::fflush(stdout);
	return m;
}
[[nodiscard]] inline bool Verificar() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SIN_FALTAS_ENVIO_VERIFICAR");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
// La decision de PageDead sale de la tabla directa (B) o del hash (A).
[[nodiscard]] inline bool UsaRadix() noexcept {
	const int m = EnvioModo();
	return m == 1 || (m == 2 && g_envio_now.load(std::memory_order_relaxed));
}

constexpr uint64_t kRadixL1 = 1024; // GiB de direccion (direcciones < 1 TiB)
constexpr uint64_t kRadixMaxBloques = 1024;
struct Bloque {
	Entry e[512];
};
struct BloqueResto { // (VERIFICAR) granulos que una falta dio por libres y aun no entregados, y la hora de la falta
	std::atomic<uint64_t> bits[512][8] {};
	std::atomic<uint64_t> hora[512] {};
};
struct Nivel2 {
	std::atomic<Bloque*>      b[512] {};
	std::atomic<BloqueResto*> r[512] {};
};
inline std::atomic<Nivel2*>  g_l1[kRadixL1] {};
inline std::atomic<uint64_t> g_bloques {0}, g_radix_lleno {0};
inline std::atomic<uint64_t> g_resto_gpu {0}, g_resto_viejo {0};

[[nodiscard]] inline Nivel2* RadixL2(uint64_t addr, bool create) noexcept {
	const uint64_t i1 = addr >> 30u;
	if (i1 >= kRadixL1) return nullptr;
	Nivel2* l2 = g_l1[i1].load(std::memory_order_acquire);
	if (l2 != nullptr || !create) return l2;
	auto* nuevo = new (std::nothrow) Nivel2;
	if (nuevo == nullptr) return nullptr;
	if (!g_l1[i1].compare_exchange_strong(l2, nuevo, std::memory_order_acq_rel)) {
		delete nuevo;
		return l2;
	}
	return nuevo;
}
[[nodiscard]] inline Entry* FindRadix(uint64_t page, bool create) noexcept {
	const uint64_t addr = page << 12u;
	Nivel2*        l2   = RadixL2(addr, create);
	if (l2 == nullptr) return nullptr;
	auto&   slot = l2->b[(addr >> 21u) & 511u];
	Bloque* b    = slot.load(std::memory_order_acquire);
	if (b == nullptr) {
		if (!create) return nullptr;
		if (g_bloques.load(std::memory_order_relaxed) >= kRadixMaxBloques) {
			g_radix_lleno.fetch_add(1, std::memory_order_relaxed);
			return nullptr;
		}
		auto* nuevo = new (std::nothrow) Bloque;
		if (nuevo == nullptr) return nullptr;
		if (slot.compare_exchange_strong(b, nuevo, std::memory_order_acq_rel)) {
			g_bloques.fetch_add(1, std::memory_order_relaxed);
			b = nuevo;
		} else {
			delete nuevo;
		}
	}
	return &b->e[page & 511u];
}
[[nodiscard]] inline BloqueResto* FindResto(uint64_t page, bool create) noexcept {
	const uint64_t addr = page << 12u;
	Nivel2*        l2   = RadixL2(addr, create);
	if (l2 == nullptr) return nullptr;
	auto&        slot = l2->r[(addr >> 21u) & 511u];
	BloqueResto* b    = slot.load(std::memory_order_acquire);
	if (b != nullptr || !create) return b;
	auto* nuevo = new (std::nothrow) BloqueResto;
	if (nuevo == nullptr) return nullptr;
	if (!slot.compare_exchange_strong(b, nuevo, std::memory_order_acq_rel)) {
		delete nuevo;
		return b;
	}
	return nuevo;
}

// Las tablas que se mantienen: bit 0 hash (modo 0 y A/B), bit 1 directa (modos 1 y 2).
[[nodiscard]] inline bool ConHash() noexcept {
	return EnvioModo() != 1;
}
[[nodiscard]] inline bool ConRadix() noexcept {
	return EnvioModo() != 0;
}

[[nodiscard]] inline Entry* Table() noexcept {
	Entry* t = g_table.load(std::memory_order_acquire);
	if (t != nullptr || Mode() == 0 || !ConHash()) return t;
	static std::atomic<bool> once {false};
	if (once.exchange(true)) return g_table.load(std::memory_order_acquire);
	t = new (std::nothrow) Entry[Slots];
	g_table.store(t, std::memory_order_release);
	return t;
}
[[nodiscard]] inline Entry* FindHash(uint64_t page, bool create) noexcept {
	Entry* t = Table();
	if (t == nullptr) return nullptr;
	const uint64_t key = page + 1;
	size_t         i   = static_cast<size_t>((key * 0x9E3779B97F4A7C15ull) >> 40u) % Slots;
	for (size_t p = 0; p < 32; ++p, i = (i + 1) % Slots) {
		uint64_t cur = t[i].key.load(std::memory_order_acquire);
		if (cur == key) return &t[i];
		if (cur == 0) {
			if (!create) return nullptr;
			if (t[i].key.compare_exchange_strong(cur, key, std::memory_order_acq_rel) || cur == key) return &t[i];
		}
	}
	if (create) g_full_lost.fetch_add(1, std::memory_order_relaxed);
	return nullptr;
}
[[nodiscard]] inline Entry* Find(uint64_t page, bool create, bool radix) noexcept {
	return radix ? FindRadix(page, create) : FindHash(page, create);
}

// Granulos [lo, hi) de la pagina: set o clear.
inline void Apply(Entry* e, uint64_t lo, uint64_t hi, bool set) noexcept {
	while (lo < hi) {
		const uint64_t w = lo >> 6u, b = lo & 63u, n = std::min<uint64_t>(64 - b, hi - lo);
		const uint64_t mask = (n == 64 ? ~uint64_t {0} : ((uint64_t {1} << n) - 1u)) << b;
		if (set) e->bits[w].fetch_or(mask, std::memory_order_acq_rel);
		else e->bits[w].fetch_and(~mask, std::memory_order_acq_rel);
		lo += n;
	}
}

// (VERIFICAR) Granulos [lo, hi) de la pagina en las marcas del resto: set, o clear (entregados) devolviendo si alguno
// estaba puesto.
inline bool ApplyResto(BloqueResto* r, uint64_t page, uint64_t lo, uint64_t hi, bool set) noexcept {
	bool  habia = false;
	auto& bits  = r->bits[page & 511u];
	while (lo < hi) {
		const uint64_t w = lo >> 6u, b = lo & 63u, n = std::min<uint64_t>(64 - b, hi - lo);
		const uint64_t mask = (n == 64 ? ~uint64_t {0} : ((uint64_t {1} << n) - 1u)) << b;
		if (set) bits[w].fetch_or(mask, std::memory_order_acq_rel);
		else if ((bits[w].load(std::memory_order_relaxed) & mask) != 0) habia |= (bits[w].fetch_and(~mask, std::memory_order_acq_rel) & mask) != 0;
		lo += n;
	}
	return habia;
}
// (VERIFICAR) Lo entregado deja de ser resto.
inline void RestoEntregado(uint64_t address, uint64_t bytes) noexcept {
	const uint64_t lo_g = address >> 3u, hi_g = (address + bytes + 7u) >> 3u;
	for (uint64_t g = lo_g; g < hi_g;) {
		const uint64_t page = g >> 9u, end = std::min<uint64_t>(hi_g, (page + 1u) << 9u);
		if (BloqueResto* r = FindResto(page, false); r != nullptr) (void)ApplyResto(r, page, g & 511u, ((end - 1u) & 511u) + 1u, false);
		g = end;
	}
}

inline void ReservedEn(bool radix, uint64_t address, uint64_t bytes) noexcept {
	const uint64_t lo_g = (address + 7u) >> 3u, hi_g = (address + bytes) >> 3u; // granulos enteros
	if (lo_g >= hi_g) return;
	for (uint64_t g = lo_g; g < hi_g;) {
		const uint64_t page = g >> 9u, end = std::min<uint64_t>(hi_g, (page + 1u) << 9u);
		if (Entry* e = Find(page, true, radix); e != nullptr) Apply(e, g & 511u, ((end - 1u) & 511u) + 1u, true);
		g = end;
	}
}

// OnFrameAllocAfter (hilo del juego): [address, address + bytes) acaba de entregarse.
inline void Reserved(uint64_t address, uint64_t bytes) noexcept {
	if (Mode() == 0 || g_off.load(std::memory_order_relaxed) || bytes == 0) return;
	if (ConHash()) ReservedEn(false, address, bytes);
	if (ConRadix()) ReservedEn(true, address, bytes);
	if (g_resto_modo.load(std::memory_order_relaxed) > 0 && Verificar()) RestoEntregado(address, bytes);
}

// (cpu5, KYTY_RESERVA_BARATA: local/reserva-barata.h) Lo mismo que Reserved, mas barato: una palabra que ya tiene todos
// los bits que pide no se escribe; una palabra entera que no los tiene se escribe con store(~0) sin lock (equivale al
// fetch_or(~0): su resultado no depende del valor de antes, en cualquier orden con el fetch_and de GpuWrite); una en parte
// sigue con fetch_or. La ultima pagina de cada hilo recuerda su entrada (las claves nunca se borran: el puntero vale).
// Devuelve las paginas que encontro en la cache del hilo (para la medida).
inline thread_local uint64_t t_ultima_pagina = ~uint64_t {0};
inline thread_local Entry*   t_ultima_entrada = nullptr;
inline thread_local uint64_t t_ultima_pagina_r  = ~uint64_t {0}; // (faltas-envio: la de la tabla directa)
inline thread_local Entry*   t_ultima_entrada_r = nullptr;
inline uint64_t ReservedBaratoEn(bool radix, uint64_t address, uint64_t bytes) noexcept {
	const uint64_t lo_g = (address + 7u) >> 3u, hi_g = (address + bytes) >> 3u; // granulos enteros
	if (lo_g >= hi_g) return 0;
	uint64_t& ultima_pagina  = radix ? t_ultima_pagina_r : t_ultima_pagina;
	Entry*&   ultima_entrada = radix ? t_ultima_entrada_r : t_ultima_entrada;
	uint64_t  aciertos       = 0;
	for (uint64_t g = lo_g; g < hi_g;) {
		const uint64_t page = g >> 9u, end = std::min<uint64_t>(hi_g, (page + 1u) << 9u);
		Entry*         e    = nullptr;
		if (page == ultima_pagina && ultima_entrada != nullptr) {
			e = ultima_entrada;
			aciertos++;
		} else {
			e = Find(page, true, radix);
			if (e != nullptr) {
				ultima_pagina  = page;
				ultima_entrada = e;
			}
		}
		if (e != nullptr) {
			uint64_t lo = g & 511u;
			const uint64_t hi = ((end - 1u) & 511u) + 1u;
			while (lo < hi) {
				const uint64_t w = lo >> 6u, b = lo & 63u, n = std::min<uint64_t>(64 - b, hi - lo);
				if (n == 64) {
					if (e->bits[w].load(std::memory_order_relaxed) != ~uint64_t {0}) e->bits[w].store(~uint64_t {0}, std::memory_order_release);
				} else {
					const uint64_t mask = ((uint64_t {1} << n) - 1u) << b;
					if ((e->bits[w].load(std::memory_order_relaxed) & mask) != mask) e->bits[w].fetch_or(mask, std::memory_order_acq_rel);
				}
				lo += n;
			}
		}
		g = end;
	}
	return aciertos;
}
inline uint64_t ReservedBarato(uint64_t address, uint64_t bytes) noexcept {
	if (Mode() == 0 || g_off.load(std::memory_order_relaxed) || bytes == 0) return 0;
	uint64_t aciertos = 0;
	if (ConHash()) aciertos += ReservedBaratoEn(false, address, bytes);
	if (ConRadix()) aciertos += ReservedBaratoEn(true, address, bytes);
	if (g_resto_modo.load(std::memory_order_relaxed) > 0 && Verificar()) RestoEntregado(address, bytes);
	return aciertos;
}

// ---- (faltas-envio2) KYTY_RESTO_FALTA (por defecto 0; 1 encendido; 2 A/B cada 5 s con KYTY_TECHO=1) ------------------
// La parte (b) de la primera version (marcar el resto del trozo de antemano, una vez por trozo) se apago sola en el log
// 20261203-112607-328: "VERIFICAR ... GPU sobre memoria libre 1" en 0x3aea00000+0x380038. Esa direccion era del rango
// DefaultTagg 0x3a8a00000+120 MiB ([memmap] linea 10101), que el juego SOLTO al cambiar de mapa (Penetrador ->
// Boletaria; en la linea 11274 ya no esta: 0x404d00000 y 0x426b00000 en su lugar) y que otro asignador volvio a dar a
// la GPU (un bufer de 3,5 MiB). No era el resto vivo de un trozo: eran marcas de un arena muerto que sobrevivieron a su
// arena. Seguro de todos modos (la escritura de la GPU borra las marcas), pero marcas de antemano que duran mas que su
// dueno no se pueden verificar. Ahora no se marca nada de antemano: el resto se mira EN LA FALTA, en ese instante.
// Regla: en una falta de escritura del hilo H sobre una pagina escrita por la GPU, los granulos de la pagina que estan
// ahora mismo dentro del resto libre [cursor, cursor + lo que queda) de un hueco DE H (TaggedFrameAllocator, this+0xb8 +
// i*0x30, i < 0x14: lo escribe solo H, sin cerrojo; H esta en la falta, asi que nadie lo cambia mientras se lee) son
// memoria que el asignador aun no ha entregado: su contenido es de reservas anteriores, muerto (misma regla que las
// reservas de RECICLADO). Con esos granulos y los marcados por reservas, si la pagina queda entera, no se lee de vuelta.
// Los huecos de H se aprenden en el gancho de reservas (el hueco cuyo cursor es el fin de la reserva de H).
// Incluye el nodo de la lista libre de 0x812046: se escribe con el hueco aun apuntando al resto que lo contiene.
// KYTY_SIN_FALTAS_ENVIO_VERIFICAR=1: los granulos que una falta dio por libres se apuntan con su hora; una escritura de
// la GPU sobre uno aun no entregado en menos de ~1 s (no un arena soltado y reutilizado segundos despues) se cuenta y
// APAGA esta parte para el resto de la partida.
[[nodiscard]] inline int RestoModo() noexcept {
	int m = g_resto_modo.load(std::memory_order_relaxed);
	if (m >= 0) return m;
	const char* v = std::getenv("KYTY_RESTO_FALTA");
	m             = (v == nullptr) ? 1 : (v[0] == '0') ? 0 : (v[0] == '2') ? 2 : 1; // encendido por defecto (03/12: -0,8/-1,0 ms/fot en el hilo de envio, VERIFICAR 0); =0 como antes
	g_resto_now.store(m == 1, std::memory_order_relaxed);
	g_resto_modo.store(m, std::memory_order_relaxed);
	std::printf("[faltas-envio] KYTY_RESTO_FALTA=%d: %s\n", m,
	            m == 1   ? "ENCENDIDO: en la falta, lo que el asignador de frame del hilo aun no ha entregado cuenta como muerto"
	            : m == 2 ? "A/B cada 5 s (necesita KYTY_TECHO=1)"
	                     : "apagado (como antes)");
	std::fflush(stdout);
	return m;
}
[[nodiscard]] inline bool RestoActivo() noexcept {
	const int m = RestoModo();
	return (m == 1 || (m == 2 && g_resto_now.load(std::memory_order_relaxed))) && !g_resto_off.load(std::memory_order_relaxed);
}
inline std::atomic<uint64_t> g_rf_paginas[2] {}, g_rf_mirar[2] {}, g_rf_huecos {0};
// Los huecos del hilo: (objeto, direccion del hueco). Pocos asignadores por hilo.
struct HuecoHilo {
	uint64_t object = 0, hueco = 0;
};
inline thread_local HuecoHilo t_huecos[8];
inline thread_local uint32_t  t_huecos_sig = 0;
// Gancho de reservas (hilo del juego), tras la reserva [address, address + bytes) de `object`: aprende el hueco del hilo.
inline void AprenderHueco(uint64_t object, uint64_t address, uint64_t bytes) noexcept {
	if (object < 0x10000 || address < 0x10000 || bytes == 0) return;
	for (const auto& h: t_huecos)
		if (h.object == object) return;
	const uint64_t cursor = (address + 7u + bytes) & ~uint64_t {7};
	for (uint64_t i = 0; i < 0x14; ++i) {
		const uint64_t h = object + 0xb8 + i * 0x30;
		if (*reinterpret_cast<const volatile uint64_t*>(h) == cursor) {
			t_huecos[t_huecos_sig++ & 7u] = {object, h};
			g_rf_huecos.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	t_huecos[t_huecos_sig++ & 7u] = {object, 0}; // (no reconocido: este hilo no lo mira en este asignador)
}
// (VERIFICAR) Granulos dados por libres en una falta: los bits en BloqueResto y la hora (rdtsc) por pagina.
// Las mascaras de granulos de `page` dentro del resto libre de los huecos del hilo, ahora.
inline bool LibresAhora(uint64_t page, uint64_t libre[8]) noexcept {
	bool           alguno = false;
	const uint64_t base = page << 12u, fin_pag = base + 4096u;
	for (const auto& h: t_huecos) {
		if (h.hueco == 0) continue;
		// (Dentro del manejador de faltas: una copia que se para sin fallar si la pagina del asignador no se puede leer.)
		uint64_t q[2];
		if (Common::GuardedCopy(q, reinterpret_cast<const void*>(h.hueco), sizeof(q)) != 0) continue;
		const uint64_t c = q[0], r = q[1];
		if (c < 0x10000 || r == 0 || r > (uint64_t {64} << 20u)) continue;
		const uint64_t lo = std::max(c, base), hi = std::min(c + r, fin_pag);
		if (lo >= hi) continue;
		uint64_t g0 = (lo - base + 7u) >> 3u, g1 = (hi - base) >> 3u; // granulos enteros
		while (g0 < g1) {
			const uint64_t w = g0 >> 6u, b = g0 & 63u, n = std::min<uint64_t>(64 - b, g1 - g0);
			libre[w] |= (n == 64 ? ~uint64_t {0} : ((uint64_t {1} << n) - 1u)) << b;
			g0 += n;
			alguno = true;
		}
	}
	return alguno;
}

// Escritura de la GPU anotada por el seguimiento (cualquier hilo).
inline void GpuWriteEn(bool radix, uint64_t vaddr, uint64_t size) noexcept {
	const uint64_t lo_g = vaddr >> 3u, hi_g = (vaddr + size + 7u) >> 3u; // granulos tocados
	for (uint64_t g = lo_g; g < hi_g;) {
		const uint64_t page = g >> 9u, end = std::min<uint64_t>(hi_g, (page + 1u) << 9u);
		if (Entry* e = Find(page, false, radix); e != nullptr) {
			Apply(e, g & 511u, ((end - 1u) & 511u) + 1u, false);
			e->gen.fetch_add(1, std::memory_order_acq_rel);
		}
		g = end;
	}
}
inline void GpuWrite(uint64_t vaddr, uint64_t size) noexcept {
	if (size == 0) return;
	if (g_table.load(std::memory_order_relaxed) != nullptr) GpuWriteEn(false, vaddr, size);
	if (g_envio_modo.load(std::memory_order_relaxed) > 0) GpuWriteEn(true, vaddr, size);
	// (faltas-envio2, VERIFICAR) La GPU escribiendo granulos que una falta dio por libres hace menos de ~1 s y que nadie ha
	// entregado desde entonces: la regla no se cumple -> KYTY_RESTO_FALTA apagado. Mas tarde (un arena soltado y
	// reutilizado) solo se cuenta como "viejo".
	if (g_resto_modo.load(std::memory_order_relaxed) > 0 && Verificar()) {
		const uint64_t lo_g = vaddr >> 3u, hi_g = (vaddr + size + 7u) >> 3u;
		const uint64_t ahora = __rdtsc();
		bool           mal = false, viejo = false;
		for (uint64_t g = lo_g; g < hi_g;) {
			const uint64_t page = g >> 9u, end = std::min<uint64_t>(hi_g, (page + 1u) << 9u);
			if (BloqueResto* r = FindResto(page, false); r != nullptr && ApplyResto(r, page, g & 511u, ((end - 1u) & 511u) + 1u, false)) {
				if (ahora - r->hora[page & 511u].load(std::memory_order_relaxed) < (uint64_t {1} << 32u)) mal = true;
				else viejo = true;
			}
			g = end;
		}
		if (viejo) g_resto_viejo.fetch_add(1, std::memory_order_relaxed);
		if (mal) {
			g_resto_gpu.fetch_add(1, std::memory_order_relaxed);
			if (!g_resto_off.exchange(true)) {
				std::printf("[faltas-envio] VERIFICAR: la GPU escribio memoria que una falta dio por libre (0x%llx +0x%llx) hace menos de ~1 s: "
				            "KYTY_RESTO_FALTA APAGADO para el resto de la partida\n",
				            static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size));
				std::fflush(stdout);
			}
		}
	}
}

// Contadores: candidatas, saltadas, verificadas, bytes que trajo la verificacion, fallos (apagan), no candidatas.
inline std::atomic<uint64_t> g_cand {0}, g_skip {0}, g_verify {0}, g_verify_bytes {0}, g_miss {0}, g_partial {0};

[[nodiscard]] inline bool Active() noexcept {
	return Mode() != 0 && g_now.load(std::memory_order_relaxed) && !g_off.load(std::memory_order_relaxed);
}
// La pagina de `vaddr`: todo lo que la GPU escribio en ella esta reservado de nuevo despues (y la GPU la escribio).
[[nodiscard]] inline bool PageDead(uint64_t vaddr) noexcept {
	Entry* e = Find(vaddr >> 12u, false, UsaRadix());
	if (e == nullptr) return false;
	if (e->gen.load(std::memory_order_acquire) == 0) {
		g_partial.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	for (auto& w: e->bits)
		if (w.load(std::memory_order_acquire) != ~uint64_t {0}) {
			g_partial.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	return true;
}
// (faltas-envio2) Como PageDead, para la falta de escritura del hilo que escribe: con KYTY_RESTO_FALTA, los granulos que
// faltan pueden estar ahora en el resto libre de un hueco del propio hilo (LibresAhora). En la ventana A de =2 solo se
// cuenta lo que habria hecho.
[[nodiscard]] inline bool PageDeadFalta(uint64_t vaddr) noexcept {
	const uint64_t page = vaddr >> 12u;
	Entry*         e    = Find(page, false, UsaRadix());
	if (e == nullptr) return false;
	if (e->gen.load(std::memory_order_acquire) == 0) {
		g_partial.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	uint64_t falta[8];
	bool     entera = true;
	for (int w = 0; w < 8; ++w) {
		falta[w] = ~e->bits[w].load(std::memory_order_acquire);
		entera &= falta[w] == 0;
	}
	if (entera) return true;
	g_partial.fetch_add(1, std::memory_order_relaxed);
	const int modo = RestoModo();
	if (modo == 0 || g_resto_off.load(std::memory_order_relaxed)) return false;
	uint64_t libre[8] {};
	if (!LibresAhora(page, libre)) return false;
	for (int w = 0; w < 8; ++w)
		if ((falta[w] & ~libre[w]) != 0) return false;
	const bool activo = RestoActivo();
	g_rf_paginas[activo ? 1 : 0].fetch_add(1, std::memory_order_relaxed); // [0]: habria (ventana A)
	if (!activo) return false;
	if (Verificar())
		if (BloqueResto* r = FindResto(page, true); r != nullptr) {
			for (int w = 0; w < 8; ++w)
				if ((falta[w] & libre[w]) != 0) r->bits[page & 511u][w].fetch_or(falta[w] & libre[w], std::memory_order_acq_rel);
			r->hora[page & 511u].store(__rdtsc(), std::memory_order_relaxed);
		}
	return true;
}
[[nodiscard]] inline bool VerifyThis() noexcept {
	return (g_cand.fetch_add(1, std::memory_order_relaxed) & 15u) == 0;
}
inline void Miss() noexcept {
	g_miss.fetch_add(1, std::memory_order_relaxed);
	if (!g_off.exchange(true)) {
		std::printf("[faltas-reciclado] SEGURIDAD: bytes de la GPU no vistos por la tabla en una candidata: APAGADO para el resto de la partida\n");
		std::fflush(stdout);
	}
}

// Desde TechoFaltas::Report.
inline void Report(char* out, size_t size) noexcept {
	static uint64_t l[6] {};
	const uint64_t  v[6] = {g_cand.load(), g_skip.load(), g_verify.load(), g_verify_bytes.load(), g_miss.load(), g_partial.load()};
	uint64_t        d[6];
	for (int i = 0; i < 6; ++i) d[i] = v[i] - l[i], l[i] = v[i];
	std::snprintf(out, size,
	              " | reciclado (modo %d%s): candidatas %llu, sin lectura %llu, verificadas %llu (bytes traidos %llu: de reservas muertas),"
	              " no candidatas %llu, SEGURIDAD fallos %llu, tabla llena %llu",
	              Mode(), g_off.load() ? ", APAGADO por seguridad" : "", static_cast<unsigned long long>(d[0]),
	              static_cast<unsigned long long>(d[1]), static_cast<unsigned long long>(d[2]), static_cast<unsigned long long>(d[3]),
	              static_cast<unsigned long long>(d[5]), static_cast<unsigned long long>(d[4]),
	              static_cast<unsigned long long>(g_full_lost.load()));
}

// (faltas-envio) Desde TechoFaltas::Report: la tabla directa y el resto en la falta, cada 5 s.
inline void ReportEnvio(char* out, size_t size) noexcept {
	out[0] = '\0';
	const int m = g_envio_modo.load(std::memory_order_relaxed), rm = g_resto_modo.load(std::memory_order_relaxed);
	if (m <= 0 && rm <= 0) return;
	static uint64_t l[2] {};
	const uint64_t  v[2] = {g_rf_paginas[0].load(), g_rf_paginas[1].load()};
	uint64_t        d[2];
	for (int i = 0; i < 2; ++i) d[i] = v[i] - l[i], l[i] = v[i];
	const uint64_t bloques = g_bloques.load();
	std::snprintf(out, size,
	              " | faltas-envio (KYTY_SIN_FALTAS_ENVIO=%d%s): tabla directa %llu bloques de 2 MiB (%.1f MiB), sin sitio por el tope %llu%s;"
	              " KYTY_RESTO_FALTA=%d%s: paginas sin lectura gracias al resto %llu (en ventanas A, habrian sido %llu), huecos de hilo "
	              "aprendidos %llu; VERIFICAR %s: GPU sobre lo dado por libre <1 s %llu (despues, arena reutilizado %llu)%s",
	              m, m == 2 ? (g_envio_now.load() ? ", ventana B" : ", ventana A") : "", static_cast<unsigned long long>(bloques),
	              static_cast<double>(bloques) * sizeof(Bloque) / (1024.0 * 1024.0), static_cast<unsigned long long>(g_radix_lleno.load()),
	              g_table.load() == nullptr ? " (sin tabla hash)" : "", rm < 0 ? 0 : rm,
	              rm == 2 ? (g_resto_now.load() ? ", ventana B" : ", ventana A") : "", static_cast<unsigned long long>(d[1]),
	              static_cast<unsigned long long>(d[0]), static_cast<unsigned long long>(g_rf_huecos.load()), Verificar() ? "si" : "no",
	              static_cast<unsigned long long>(g_resto_gpu.load()), static_cast<unsigned long long>(g_resto_viejo.load()),
	              g_resto_off.load() ? " (RESTO APAGADO por VERIFICAR)" : "");
}

} // namespace FaltasReciclado
