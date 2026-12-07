#pragma once
// (cull-flush, KYTY_CULL_FLUSH: ENCENDIDO por defecto, =0 lo apaga; KYTY_CULL_FLUSH_MAX=<n> envios por fotograma, 24; KYTY_CULL_FLUSH_EDAD=<n> fotogramas de vida de un granulo caliente, 2, =0 sin enfriado)
//
// Log 20261207-211259-185: el 78 % de los picos >= 25 ms son esperas del juego en 0xa1f290 (lee los bits de visibilidad
// del cull XPRPreRender). [cull-razon]: ~100 % de las lecturas "aun detras de la cola grafica" tienen el ultimo escritor
// de sus paginas en el command buffer ABIERTO, y casi siempre es OTRO escritor pequeno (0x1c / 0x4 bytes: etiquetas)
// en las mismas paginas, no el cull (cull-envio ya manda el cull al traducirlo; esas etiquetas van despues, en un buffer
// cuyo envio DeferrableFlush deja abierto mientras la GPU lleva >= 2 envios). La copia va entonces al final de ese buffer
// y espera todo lo traducido hasta la lectura.
//
// Que hace: los granulos de 64 KiB de las paginas de esas lecturas lentas quedan "calientes" (tabla pequena). Una
// escritura de la GPU en un granulo caliente (NoteGpuWrite) pide un envio; en el siguiente punto de envio del hilo de
// render (DeferrableFlush / CompleteDispatch / CompleteDraws, entre comandos, sin grabador) el buffer abierto se envia
// YA (con sus escrituras fechadas en su tick) en vez de quedarse abierto. Cuando el juego lee, el escritor esta en un tick
// cerrado: cull-bits manda la copia por la cola de transferencia esperando solo ese tick, no lo traducido despues.
// No cambia ningun byte (la regla de que bytes se copian es la de siempre); solo adelanta un envio que ya se iba a hacer.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace CullFlush {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_FLUSH");
		const bool  r = !(v != nullptr && v[0] == '0' && v[1] == '\0');
		std::printf("[cull-flush] %s\n", r ? "encendido por defecto (KYTY_CULL_FLUSH=0 lo apaga): el buffer con un escritor de las "
		                                     "paginas de los bits del cull se envia en el siguiente punto de envio"
		                                   : "apagado");
		std::fflush(stdout);
		return r;
	}();
	return on;
}
[[nodiscard]] inline uint32_t MaxPerFrame() noexcept {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CULL_FLUSH_MAX");
		const long  r = v != nullptr ? std::strtol(v, nullptr, 10) : 24;
		return static_cast<uint32_t>(r > 0 ? r : 24);
	}();
	return n;
}

// Granulos (64 KiB) calientes: tabla directa de 256 entradas (hilo de render: BeginGuestReadback y NoteGpuWrite).
// (enfriado, KYTY_CULL_FLUSH_EDAD=<n>, 2 por defecto, 0 lo apaga) Log 20261207-221056-385: ~2.000 envios/s, tope agotado
// 7.700-24.600 veces cada 5 s y solo 2-944 lecturas rapidas: un granulo marcado no se enfriaba nunca, asi que cualquier
// escritura pequena (etiquetas) en el pedia envio y gastaba el tope antes del escritor que importa. Ahora cada granulo
// guarda el fotograma de su ultima lectura lenta y caduca si en N fotogramas no hubo otra.
inline std::atomic<uint64_t> g_frame_epoch {0};
[[nodiscard]] inline uint64_t Edad() noexcept {
	static const uint64_t n = [] {
		const char* v = std::getenv("KYTY_CULL_FLUSH_EDAD");
		const long  r = v != nullptr ? std::strtol(v, nullptr, 10) : 2;
		return static_cast<uint64_t>(r >= 0 ? r : 2);
	}();
	return n;
}
inline uint64_t              g_hot[256] {};
inline uint64_t              g_hot_frame[256] {};
inline std::atomic<uint64_t> g_caducados {0};
[[nodiscard]] inline uint32_t Slot(uint64_t granule) noexcept { return static_cast<uint32_t>((granule ^ (granule >> 8u)) & 255u); }
inline void Heat(uint64_t granule) noexcept {
	const auto i   = Slot(granule);
	g_hot[i]       = granule + 1;
	g_hot_frame[i] = g_frame_epoch.load(std::memory_order_relaxed);
}
// Caliente y no caducado; *age = fotogramas desde su ultima lectura lenta. Uno caducado se borra (y se cuenta).
[[nodiscard]] inline bool Hot(uint64_t granule, uint64_t* age) noexcept {
	const auto i = Slot(granule);
	if (g_hot[i] != granule + 1) return false;
	const uint64_t a = g_frame_epoch.load(std::memory_order_relaxed) - g_hot_frame[i];
	if (Edad() != 0 && a > Edad()) {
		g_hot[i] = 0;
		g_caducados.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	*age = a;
	return true;
}
[[nodiscard]] inline uint32_t Vivos() noexcept {
	const uint64_t now = g_frame_epoch.load(std::memory_order_relaxed);
	uint32_t       n   = 0;
	for (uint32_t i = 0; i < 256; ++i)
		if (g_hot[i] != 0 && (Edad() == 0 || now - g_hot_frame[i] <= Edad())) ++n;
	return n;
}

// Pedido de envio y envios HECHOS en este fotograma. Log 20261207-214547-080 (f5ae53d): 48 envios en los primeros 5 s
// y despues 0 con 10-22 mil "sin hacer por el tope": el reinicio solo estaba en FlipPreparation, que en partida no llega
// (el juego hace submit+flip en la DCB; ver tej.h / live-census.h), asi que g_this_frame se quedaba en 24 para siempre.
// Ahora se reinicia en FrameBoundary (cada fotograma traducido) y en FlipPreparation; atomicos por si lo tocan hilos
// distintos. Las peticiones que llegan con otra ya pendiente se agrupan (un solo envio por punto de envio).
inline std::atomic<bool>     g_want {false};
inline std::atomic<uint32_t> g_this_frame {0};
// Edad (fotogramas) del granulo mas reciente entre las peticiones pendientes: el envio se cuenta por ella.
inline std::atomic<uint64_t> g_want_age {UINT64_MAX};
inline void                  OnFrame() noexcept {
	g_this_frame.store(0, std::memory_order_relaxed);
	g_frame_epoch.fetch_add(1, std::memory_order_relaxed);
}

// Ticks enviados por adelantado (los ultimos 32), para reconocer una lectura que gracias a ellos fue a la cola rapida.
inline uint64_t g_ticks[32] {};
inline uint32_t g_ticks_n = 0;
inline void     NoteTick(uint64_t t) noexcept { g_ticks[g_ticks_n++ & 31u] = t; }
[[nodiscard]] inline bool EarlyTick(uint64_t t) noexcept {
	for (const auto v: g_ticks)
		if (v == t && t != 0) return true;
	return false;
}

// Antes del envio: fechar las escrituras ya anotadas en el tick que se envia (lo registra BufferCache).
inline void (*g_stamp)(void*) = nullptr;
inline void* g_stamp_ctx      = nullptr;

// Contadores para la linea de 5 s.
inline std::atomic<uint64_t> g_envios {0}, g_tope {0}, g_agrupadas {0}, g_frames {0}, g_rapidas {0}, g_rapidas_ns {0}, g_lentas {0}, g_lentas_ns {0};
inline std::atomic<uint64_t> g_envios_edad[3] {}; // envios por edad del granulo: 0, 1, 2+ fotogramas

// Escritura en un granulo caliente (NoteGpuWrite): pide envio; si ya habia uno pendiente, se agrupa con el.
inline void Want(uint64_t age) noexcept {
	uint64_t prev = g_want_age.load(std::memory_order_relaxed);
	while (age < prev && !g_want_age.compare_exchange_weak(prev, age, std::memory_order_relaxed)) {}
	if (g_want.exchange(true, std::memory_order_acq_rel)) g_agrupadas.fetch_add(1, std::memory_order_relaxed);
}
// Envio hecho: cuenta su edad y deja la edad pendiente vacia.
inline void NoteSent() noexcept {
	const uint64_t a = g_want_age.exchange(UINT64_MAX, std::memory_order_relaxed);
	g_envios_edad[a >= 2 ? 2 : a].fetch_add(1, std::memory_order_relaxed);
}

// Hilo del juego, tras la copia de una lectura: rapida gracias a un envio anticipado, o detras de la cola grafica.
inline void NoteWait(bool early, bool graphics, uint64_t ns) noexcept {
	if (early) {
		g_rapidas.fetch_add(1, std::memory_order_relaxed);
		g_rapidas_ns.fetch_add(ns, std::memory_order_relaxed);
	} else if (graphics) {
		g_lentas.fetch_add(1, std::memory_order_relaxed);
		g_lentas_ns.fetch_add(ns, std::memory_order_relaxed);
	}
	static std::atomic<int64_t> last {0};
	const int64_t now  = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	const uint64_t e = g_envios.exchange(0), t = g_tope.exchange(0), r = g_rapidas.exchange(0), rn = g_rapidas_ns.exchange(0),
	               l = g_lentas.exchange(0), ln = g_lentas_ns.exchange(0),
	               a = g_agrupadas.exchange(0), f = g_frame_epoch.load(std::memory_order_relaxed), fp = g_frames.exchange(f),
	               e0 = g_envios_edad[0].exchange(0), e1 = g_envios_edad[1].exchange(0), e2 = g_envios_edad[2].exchange(0),
	               cad = g_caducados.exchange(0);
	std::printf("[cull-flush] 5 s: envios anticipados %llu (%.1f/s; sin hacer por el tope de %u/fotograma %llu; peticiones agrupadas %llu; reinicios del tope %llu) | lecturas a la cola "
	            "rapida gracias a ellos %llu, espera media %.3f ms | aun detras de la cola grafica %llu, espera media %.3f ms | edad %llu: envios con granulo de 0/1/2+ fotogramas %llu/%llu/%llu, calientes vivos %u, "
	            "caducados %llu, lecturas rapidas por envio %.3f\n",
	            static_cast<unsigned long long>(e), static_cast<double>(e) / 5.0, MaxPerFrame(), static_cast<unsigned long long>(t),
	            static_cast<unsigned long long>(a), static_cast<unsigned long long>(f - fp),
	            static_cast<unsigned long long>(r), r != 0 ? static_cast<double>(rn) / static_cast<double>(r) / 1e6 : 0.0,
	            static_cast<unsigned long long>(l), l != 0 ? static_cast<double>(ln) / static_cast<double>(l) / 1e6 : 0.0,
	            static_cast<unsigned long long>(Edad()), static_cast<unsigned long long>(e0), static_cast<unsigned long long>(e1),
	            static_cast<unsigned long long>(e2), Vivos(), static_cast<unsigned long long>(cad),
	            e != 0 ? static_cast<double>(r) / static_cast<double>(e) : 0.0);
	std::fflush(stdout);
}

} // namespace CullFlush
