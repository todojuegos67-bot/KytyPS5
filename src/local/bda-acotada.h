#pragma once
// (pingpong-bda, 12-07) ENCENDIDO POR DEFECTO (KYTY_BDA_ACOTADA=0 lo apaga). Log 20261207-041957-026: ~40K paginas/s de
// ping-pong (fallo -> subida -> re-proteccion), 45 % de eboot+0xab4939 (FUN_00ab4882: floats de LOD/fundido en obj+0x174..
// +0x188, datos de escena de CPU). Logs 20261203 [vigilancia-viva]: 29 MB/fot subidos = 28 de sincronia de region BDA (19-20
// de bufferes que NO son bda_read) + <1 de usos directos: la sincronia de region sube y RE-PROTEGE paginas de la region de
// 4 MiB que el shader no lee; el juego las vuelve a escribir y fallan otra vez. Acotada: lo de fuera queda sucio y sin
// proteger (sin fallo al reescribirlo) hasta que algo lo lea de verdad.
// (bda-acotada, 12-03) KYTY_BDA_ACOTADA=1 (antes APAGADO por defecto; =2 VERIFICAR; KYTY_BDA_ACOTADA_AB=1 en una ventana de
// KYTY_CONVAR_AB). La sincronia de region de la lectura por puntero (BDA) sube SOLO lo que el shader va a leer.
//
// Causa (log 20261203-083713-846, build d28a9f9): cada preparacion BDA acotada (PrepareBdaReadRanges: los rangos que da el
// plan de lecturas del shader, BdaReadPlan, base de user data / SRT + desplazamiento acotado por el IR, conservador) con una
// region de 4 MiB marcada subia las paginas sucias de TODOS los bufferes registrados de esa region
// (SynchronizeDirtyBdaRegions -> SynchronizeRegionRequest -> SynchronizeBuffersInRange) y re-vetaba con PolicyBdaRead todas
// sus piezas bda_read, no solo los bytes que el draw lee: 12,86 (bda_read) + 11,95 (otros) MB/fot de sincronia de region
// frente a 0,83 de usos directos; region_sync_us hasta 7,4 ms en los fotogramas lentos (SLOW Frame).
// Con esto: en una region marcada, una peticion entera dentro del rango leido sigue igual (con su prueba); la parte de una
// peticion que cae dentro del rango se sincroniza sola (SynchronizeBuffersInRange de esa interseccion: solo sus paginas
// sucias, PolicyBdaRead solo ahi); lo de fuera NO se sube y la region se vuelve a marcar, para que la siguiente lectura
// que caiga ahi lo suba entonces. Una lectura sin plan acotado (PrepareBda) lo sube todo como antes.
// VERIFICAR (=2): acotada como =1 y, en 1 de cada 8 visitas, tras la sincronia acotada se pasa la de antes por la misma region y se cuenta lo que subiria DENTRO del
// rango leido: debe ser 0 (DIFERENCIAS); lo que sube fuera es lo que el arreglo se ahorra.
// Linea [bda-acotada] cada 5 s.
#include "local/ab-interruptores.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace BdaAcotada {

// -1 sin leer; 0 apagado; 1 encendido; 2 verificar; 3 lo deciden las ventanas de KYTY_CONVAR_AB.
inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_slot = nullptr;

[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_BDA_ACOTADA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 0; // (07/12) APAGADO otra vez por defecto: log 20261207-043701-360 no bajo el ping-pong (partes acotadas 7-9/fot); =1 lo enciende
	if (v != nullptr && (v[0] == '0' || v[0] == '1' || v[0] == '2')) modo = v[0] - '0';
	else if (ab != nullptr && std::strstr(ab, "KYTY_BDA_ACOTADA_AB") != nullptr) modo = 3;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[bda-acotada] KYTY_BDA_ACOTADA=%d: %s\n", modo,
		            modo == 1   ? "ENCENDIDO: la sincronia de region BDA sube solo los rangos que lee el shader"
		            : modo == 2 ? "VERIFICAR: acotada y, en 1 de cada 8 regiones, la de antes detras contando lo que faltaria dentro del rango leido"
		            : modo == 3 ? "lo deciden las ventanas de KYTY_CONVAR_AB (KYTY_BDA_ACOTADA_AB)"
		                        : "apagado (como antes; sin poner o =1 lo enciende, =2 verifica)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
// 0 apagado, 1 acotada, 2 acotada + verificar.
[[nodiscard]] inline int Modo() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) modo = Leer();
	if (modo != 3) return modo;
	if (g_slot == nullptr) {
		if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return 0;
		g_slot = AbInterruptores::Slot("KYTY_BDA_ACOTADA_AB");
	}
	return g_slot->load(std::memory_order_relaxed) != 0 ? 1 : 0;
}

// Contadores (hilo de la GPU; atomicos por si sube un carril).
inline std::atomic<uint64_t> g_region_bytes {0};     // subido por la sincronia de region (cualquier modo)
inline std::atomic<uint64_t> g_region_calls {0};     // regiones marcadas visitadas
inline std::atomic<uint64_t> g_partes {0};           // intersecciones sincronizadas solas
inline std::atomic<uint64_t> g_partes_limpias {0};   // de ellas, sin pagina sucia (ni recorridas)
inline std::atomic<uint64_t> g_fuera_bytes {0};      // bytes de peticiones fuera del rango leido, no visitados
inline std::atomic<uint64_t> g_remarcadas {0};       // regiones vueltas a marcar por lo que quedo fuera
inline std::atomic<uint64_t> g_ver_dentro {0};       // VERIFICAR: bytes que la de antes subio DENTRO del rango (DIFERENCIA)
inline std::atomic<uint64_t> g_ver_dentro_n {0};
inline std::atomic<uint64_t> g_ver_fuera {0};        // VERIFICAR: bytes que la de antes subio fuera (ahorro)
inline std::atomic<uint64_t> g_reveto {0};           // paginas re-vetadas por PolicyBdaRead en la sincronia de region

// Hilo actual dentro de la sincronia de region; en VERIFICAR, la ventana [lo, hi) leida.
inline thread_local bool     t_region = false;
inline thread_local bool     t_verif  = false;
inline thread_local uint64_t t_lo = 0, t_hi = 0;

struct ScopeRegion {
	bool old;
	ScopeRegion() noexcept: old(t_region) { t_region = true; }
	~ScopeRegion() { t_region = old; }
	ScopeRegion(const ScopeRegion&)            = delete;
	ScopeRegion& operator=(const ScopeRegion&) = delete;
};

// Desde BufferCache::UploadCopies, por copia.
inline void NoteUploadCopy(uint64_t address, uint64_t size) noexcept {
	if (!t_region || size == 0) return;
	g_region_bytes.fetch_add(size, std::memory_order_relaxed);
	if (!t_verif) return;
	const uint64_t a = address > t_lo ? address : t_lo, b = address + size < t_hi ? address + size : t_hi;
	const uint64_t in = b > a ? b - a : 0;
	if (in != 0) {
		g_ver_dentro.fetch_add(in, std::memory_order_relaxed);
		if (g_ver_dentro_n.fetch_add(1, std::memory_order_relaxed) < 16)
			std::printf("[bda-acotada] DIFERENCIA: la sincronia de antes subio 0x%llx+0x%llx dentro del rango leido [0x%llx, 0x%llx)\n",
			            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size),
			            static_cast<unsigned long long>(t_lo), static_cast<unsigned long long>(t_hi));
	}
	g_ver_fuera.fetch_add(size - in, std::memory_order_relaxed);
}
inline void NoteReveto(uint64_t pages) noexcept {
	if (t_region && pages != 0) g_reveto.fetch_add(pages, std::memory_order_relaxed);
}
// La linea se imprime si el interruptor se leyo con valor distinto de "sin poner" (tambien =0 explicito: medida de antes).
[[nodiscard]] inline bool Medir() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_BDA_ACOTADA");
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		if (v != nullptr && v[0] == 'n') return false; // KYTY_BDA_ACOTADA=n: sin linea (encendido)
		(void)ab;
		return v != nullptr; // (07/12) linea solo si se pone el interruptor
	}();
	return on;
}

// Cobertura (solo con la linea): granulos de 64 KiB que algun rango BDA acotado leyo en los ultimos 5 s (rangos de hasta
// 64 MiB; uno mayor cuenta como "amplio"). Con ella, cuanto de cada bufer bda_read lee de verdad la GPU (para decidir si
// partir los gigantes que deja JoinOverlap). 2 MiB de mapa (direcciones de 40 bits), reservado al primer uso.
constexpr uint64_t GranBits = 16;
inline std::atomic<uint64_t>* g_gran = nullptr;
inline std::atomic<uint64_t>  g_amplios {0};
inline void NoteRead(uint64_t address, uint64_t size) noexcept {
	if (size == 0 || address + size > (uint64_t {1} << 40u)) return;
	if (size > (uint64_t {64} << 20u)) {
		g_amplios.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (g_gran == nullptr) return;
	for (uint64_t g = address >> GranBits; g <= (address + size - 1) >> GranBits; ++g) {
		auto& w = g_gran[g >> 6u];
		const uint64_t bit = uint64_t {1} << (g & 63u);
		if ((w.load(std::memory_order_relaxed) & bit) == 0) w.fetch_or(bit, std::memory_order_relaxed);
	}
}
inline void InitGran() {
	if (g_gran == nullptr) g_gran = new std::atomic<uint64_t>[(uint64_t {1} << (40u - GranBits)) / 64] {};
}
[[nodiscard]] inline bool GranRead(uint64_t g) noexcept {
	return g_gran != nullptr && (g_gran[g >> 6u].load(std::memory_order_relaxed) >> (g & 63u) & 1u) != 0;
}
inline void ClearGran() noexcept {
	if (g_gran == nullptr) return;
	for (uint64_t i = 0; i < (uint64_t {1} << (40u - GranBits)) / 64; ++i) g_gran[i].store(0, std::memory_order_relaxed);
}

} // namespace BdaAcotada
