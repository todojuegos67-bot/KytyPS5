#pragma once
// (veto-preciso) KYTY_VETO_PRECISO=1 (apagado por defecto hasta validar).
// Causa (log 20261207-094709-661, lineas [veto-origen]): las paginas que escriben 0xab4939, 0xabe3c1, 0xabac64, 0x7cebe1,
// 0x9a4521, 0x7f4a2a, 0x15dae88... las veto un "uso GPU" de 0x4000 alineado a 16 KiB, o de 0x1c000/0x60000/0x284000: el
// tamano de un Buffer de la cache (CreateBuffer redondea a CACHING_PAGESIZE = 16 KiB y une vecinos), no el del dato que
// lee la GPU (CBuffers de 0xb4/0x48 B). Quien lo pide: BufferCache::CpuModificationEpoch -> PolicyBeforeUse(rango
// entero, lectura) desde la sincronia de region (SynchronizeRegion: start/finish de cada Buffer de m_sync_buffers) y
// SynchronizeRegionRequest (peticiones por region de 4 MiB de los rangos mapeados). Eso no es una lectura de la GPU: es
// la pregunta "cambio algo la CPU aqui?". Las lecturas reales ya pasan por su sitio con el rango exacto: ObtainBuffer
// (V#, PolicyBeforeUse exacto) y PolicyBdaRead (buffers leidos por direccion, que si pueden leer cualquier byte).
// Arreglo: con el interruptor, en esa pregunta las paginas sin vigilancia NO se vetan (no vuelven a vigilarse para
// siempre): se marcan CPU-modificadas (MarkNoWatchDirty, mueve la epoca), asi la sincronia sube sus bytes actuales
// (correcto) y la CPU sigue escribiendolas sin fallo. Una pagina con bytes que la GPU lee de verdad la veta su uso
// exacto (ObtainBuffer/BDA) igual que antes.
// RETIRADO (log 20261207-100132-881): con =1 VETADA subio a 14-24K/s, VirtualProtect a 100-128K/s y las sombras c0/c1 se
// rompieron. Motivo (codigo): la sincronia de region decide subir o no por la epoca CPU (SynchronizeRegion: stamp->epoch ==
// epoch -> continue); una pagina sin vigilancia escrita por la CPU no mueve la epoca, asi que sin veto la sincronia se
// salta datos nuevos (datos viejos a la GPU). El veto ahi es necesario. KYTY_VETO_PRECISO ya no cambia nada; solo queda la linea.
// Linea "[veto-preciso]" cada ~5 s (tambien apagado, para comparar): paginas vetadas/s, evitadas/s, escrituras VETADA/s.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace VetoPreciso {

inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_VETO_PRECISO");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[veto-preciso] KYTY_VETO_PRECISO=%d: %s\n", r ? 1 : 0,
		            r ? "RETIRADO (no cambia nada; ver veto-preciso.h)"
		              : "apagado (como antes)");
		return r;
	}();
	return on;
}

inline thread_local bool t_sin_veto = false;
struct Scope {
	bool prev;
	Scope() noexcept: prev(t_sin_veto) { t_sin_veto = On(); }
	~Scope() { t_sin_veto = prev; }
};

inline std::atomic<uint64_t> g_vetadas {0}, g_evitadas {0}, g_rechazos {0};
inline std::atomic<int64_t>  g_last_ns {0};
inline uint64_t g_prev[3] {};

inline void Tick() noexcept {
	const int64_t now  = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t       last = g_last_ns.load(std::memory_order_relaxed);
	if (last == 0) {
		g_last_ns.compare_exchange_strong(last, now, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5'000'000'000LL || !g_last_ns.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	const double   s  = static_cast<double>(now - last) / 1e9;
	const uint64_t v  = g_vetadas.load(std::memory_order_relaxed), e = g_evitadas.load(std::memory_order_relaxed),
	               r  = g_rechazos.load(std::memory_order_relaxed);
	std::printf("[veto-preciso] %s: paginas vetadas %.0f/s, vetos evitados (marcadas CPU-modificadas) %.0f/s, escrituras VETADA "
	            "antes %.0f/s\n",
	            On() ? "ACTIVO" : "apagado", static_cast<double>(v - g_prev[0]) / s, static_cast<double>(e - g_prev[1]) / s,
	            static_cast<double>(r - g_prev[2]) / s);
	g_prev[0] = v;
	g_prev[1] = e;
	g_prev[2] = r;
}

inline void NotaVetadas(uint64_t pages) noexcept {
	g_vetadas.fetch_add(pages, std::memory_order_relaxed);
	Tick();
}
inline void NotaEvitadas(uint64_t pages) noexcept {
	g_evitadas.fetch_add(pages, std::memory_order_relaxed);
}
inline void NotaRechazo() noexcept {
	if ((g_rechazos.fetch_add(1, std::memory_order_relaxed) & 63u) == 0) Tick();
}

} // namespace VetoPreciso
