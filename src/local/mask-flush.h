#pragma once
// (mask-flush, KYTY_MASK_FLUSH: ENCENDIDO por defecto, =0 lo apaga; KYTY_MASK_FLUSH_EDAD=<n> fotogramas de vida de un
// granulo de la mascara, 8)
//
// Log 20261208-013319-986: 26 de 64 picos jugando son un hilo del juego parado 12-113 ms en un fallo de lectura en
// eboot+0xadac62. Ghidra (projelf_par1): 0xadabb0(obj, mask, pass, ctx), unico llamador 0xa20ca0 (llamada en 0xa20cce):
// mask = *(ctx[0x58] + 0x160 + pase[0x198] * 0x2d0) (un buffer por pase, la misma direccion fotograma a fotograma), n =
// dword [obj]; recorre los qwords de la mascara entre los bits [obj + 0x50 + pase*4] y [obj + 0x80 + pase*4] y por cada bit
// llama a 0xadad90 con la entrada obj[8] + bit * 0x10. La mascara la escribe la GPU (pagina vigilada): la lectura falla.
// El gancho OnChunkMask (READ-HOOK2) esta APAGADO por defecto (KYTY_DS_READ_HOOK2=1): en ese log "mascara 0xadabb0 0"
// y "bits de chunks 39-88" fallos por 5 s, asi que la lectura va por el fallo -> ReadMemory -> BeginGuestReadback.
// Alli cull-flush ya marca los granulos cuando el escritor esta en el CB abierto, pero se enfrian en 2 fotogramas
// (KYTY_CULL_FLUSH_EDAD) y la linea [cull-flush] de ese log da TODOS los envios con granulo de 2+ fotogramas y 62-109
// caducados por 5 s: el escritor de la mascara llega cuando su granulo ya caduco y la lectura vuelve a ir detras de la
// cola grafica ([rb-compartida]: fase "tick" max 79.94 ms).
//
// Que hace: el fallo cuya instruccion esta dentro de 0xadabb0 marca el hilo (t_mask). Si su lectura de vuelta va detras
// de la cola grafica con el escritor en el CB abierto, sus granulos de 64 KiB entran en una tabla PROPIA con vida de
// KYTY_MASK_FLUSH_EDAD fotogramas (no la de cull-flush). La siguiente escritura de la GPU en uno de ellos pide el envio
// del buffer abierto (el mismo mecanismo de cull-flush: CullFlush::Want -> CommandScheduler::CullFlushNow), y la siguiente
// lectura de la mascara espera en la cola de transferencia SOLO el tick de su escritor (cull-bits).
// No cambia ningun byte: la regla de que bytes se copian y cuando es la de siempre (cull-bits: solo lo que es definitivo
// cuando acaba el ultimo escritor); solo adelanta un envio que ya se iba a hacer.
#include "local/cull-flush.h"
#include "local/mascara-cull.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace MaskFlush {

constexpr uint64_t kEbootBase = 0x900000000ull;
constexpr uint64_t kFnBegin   = 0xadabb0; // (0xadabb0 .. 0xadad90: la funcion que recorre la mascara)
constexpr uint64_t kFnEnd     = 0xadad90;

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MASK_FLUSH");
		// (08/12 c) APAGADO por defecto: en 025925-814/032537-732 solo 46-60 de ~330 lecturas/5 s salen rapidas por el envio
		// anticipado (espera media 0,58-1,3 ms, igual que sin el) y una espera llego a 227,8 ms. =1 lo enciende.
		const bool  r = (v != nullptr && v[0] == '1');
		std::printf("[mask-flush] %s\n", r ? "encendido (KYTY_MASK_FLUSH=1): el buffer con el escritor de la mascara "
		                                     "de 0xadabb0 se envia en el siguiente punto de envio; linea [mask-flush] cada 5 s"
		                                   : "apagado por defecto (KYTY_MASK_FLUSH=1 lo enciende; solo se mide: linea [mask-flush] cada 5 s)");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
[[nodiscard]] inline uint64_t Edad() noexcept {
	static const uint64_t n = [] {
		const char* v = std::getenv("KYTY_MASK_FLUSH_EDAD");
		const long  r = v != nullptr ? std::strtol(v, nullptr, 10) : 8;
		return static_cast<uint64_t>(r > 0 ? r : 8);
	}();
	return n;
}

// Hilo del juego: el fallo en curso es una lectura de 0xadabb0 (lo pone el manejador de fallos).
inline thread_local bool     t_mask = false;
// Camino de su lectura de vuelta (BufferCache::ReadMemory): 0 ninguna, 1 cola grafica, 2 transferencia, 3 rapida por envio anticipado.
inline thread_local uint32_t t_path = 0;
[[nodiscard]] inline bool IsMaskRip(uint64_t rip) noexcept { return rip >= kEbootBase + kFnBegin && rip < kEbootBase + kFnEnd; }

// Granulos de la mascara (tabla directa de 64; escribe el hilo del juego, mira el de render: como la de cull-flush).
inline uint64_t g_hot[64] {};
inline uint64_t g_hot_frame[64] {};
[[nodiscard]] inline uint32_t Slot(uint64_t granule) noexcept { return static_cast<uint32_t>((granule ^ (granule >> 6u)) & 63u); }
inline std::atomic<uint64_t> g_marcas {0}, g_pedidos {0};
inline void Heat(uint64_t granule) noexcept {
	const auto i   = Slot(granule);
	g_hot[i]       = granule + 1;
	g_hot_frame[i] = CullFlush::g_frame_epoch.load(std::memory_order_relaxed);
	g_marcas.fetch_add(1, std::memory_order_relaxed);
}
[[nodiscard]] inline bool Hot(uint64_t granule, uint64_t* age) noexcept {
	const auto i = Slot(granule);
	if (g_hot[i] != granule + 1) return false;
	const uint64_t a = CullFlush::g_frame_epoch.load(std::memory_order_relaxed) - g_hot_frame[i];
	if (a > Edad()) {
		g_hot[i] = 0;
		return false;
	}
	*age = a;
	return true;
}

// Medida (hilo del juego, tras cada fallo de la mascara): tiempo entero del fallo y su camino.
inline std::atomic<uint64_t> g_n {0}, g_esperaron {0}, g_ns {0}, g_max_ns {0}, g_path_n[4] {}, g_path_ns[4] {};
inline void Note(uint64_t ns) noexcept {
	const uint32_t p = t_path < 4 ? t_path : 0;
	t_path           = 0;
	g_n.fetch_add(1, std::memory_order_relaxed);
	if (ns >= 500000) g_esperaron.fetch_add(1, std::memory_order_relaxed);
	g_ns.fetch_add(ns, std::memory_order_relaxed);
	uint64_t m = g_max_ns.load(std::memory_order_relaxed);
	while (ns > m && !g_max_ns.compare_exchange_weak(m, ns, std::memory_order_relaxed)) {}
	g_path_n[p].fetch_add(1, std::memory_order_relaxed);
	g_path_ns[p].fetch_add(ns, std::memory_order_relaxed);
	static std::atomic<int64_t> last {0};
	const int64_t now  = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	const uint64_t n = g_n.exchange(0), w = g_esperaron.exchange(0), t = g_ns.exchange(0), mx = g_max_ns.exchange(0),
	               hm = g_marcas.exchange(0), pd = g_pedidos.exchange(0);
	uint64_t pn[4], pt[4];
	for (int i = 0; i < 4; ++i) pn[i] = g_path_n[i].exchange(0), pt[i] = g_path_ns[i].exchange(0);
	const auto ms = [](uint64_t s, uint64_t c) { return c != 0 ? static_cast<double>(s) / static_cast<double>(c) / 1e6 : 0.0; };
	std::printf("[mask-flush] 5 s (%s): lecturas de la mascara 0xadabb0 por fallo %llu, esperaron >= 0,5 ms %llu, espera media %.3f ms, "
	            "maxima %.2f ms | camino: cola grafica %llu (media %.3f ms), transferencia %llu (%.3f ms), rapidas por envio anticipado "
	            "%llu (%.3f ms), sin copia %llu (%.3f ms) | granulos marcados %llu, envios pedidos por ellos %llu\n",
	            On() ? "encendido" : "apagado: ANTES", static_cast<unsigned long long>(n), static_cast<unsigned long long>(w), ms(t, n),
	            static_cast<double>(mx) / 1e6, static_cast<unsigned long long>(pn[1]), ms(pt[1], pn[1]),
	            static_cast<unsigned long long>(pn[2]), ms(pt[2], pn[2]), static_cast<unsigned long long>(pn[3]), ms(pt[3], pn[3]),
	            static_cast<unsigned long long>(pn[0]), ms(pt[0], pn[0]), static_cast<unsigned long long>(hm),
	            static_cast<unsigned long long>(pd));
	std::fflush(stdout);
}

// Ambito del fallo (runtimeLinker): marca el hilo y mide.
struct FaultScope {
	bool                                  on = false;
	bool                                  mascara = false; // (mascara-cull) one of the mask's three reads
	std::chrono::steady_clock::time_point t0;
	explicit FaultScope(uint64_t rip) noexcept: on(IsMaskRip(rip)) {
		if (!on) return;
		t_mask = true;
		mascara = MascaraCull::EsLecturaMascara(rip);
		MascaraCull::t_mascara = mascara;
		t_path = 0;
		t0     = std::chrono::steady_clock::now();
	}
	~FaultScope() {
		if (!on) return;
		t_mask = false;
		MascaraCull::t_mascara = false;
		const auto ns = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
		if (mascara) MascaraCull::NotaFallo(ns); // (mascara-cull: los fallos que quedan, linea [mascara-cull])
		Note(ns);
	}
	FaultScope(const FaultScope&)            = delete;
	FaultScope& operator=(const FaultScope&) = delete;
};

} // namespace MaskFlush
