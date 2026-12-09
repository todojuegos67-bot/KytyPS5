#pragma once
// (mundo-retiro, 12-08) KYTY_MUNDO_RETIRO (ENCENDIDO por defecto; =0 lo apaga, =2 sin los bda_read).
// Log 20261208-111729-334 (build 1d5de08): Boletaria (W1) -> Nexo (W2) -> Boletaria (W3). Al volver, con la misma carga
// de escena (~150 lecturas del cull 0xa1f290 por fotograma), por FOTOGRAMA: fallos de ventana 244-260 -> 373-430,
// cambios de proteccion de los hilos del juego 490-503 -> 702-918, paginas devueltas por el hilo de la GPU 750-860 ->
// 1080-2000, paginas de la GPU repuestas (distintas) 300 -> 650-835; VirtualProtect del sistema igual (2,2 us por llamada:
// no se hizo mas lento, se hace MAS). Nada del mundo anterior se suelta: bufferes vivos 3464 al final de W1 -> 6089 a los
// 30 s de W3 (787 expulsados en ese tiempo), bda_read 301 MiB (W1) -> 362 (W2) -> 465 -> 481 MiB (no baja nunca) y
// bufferes con bytes de la GPU 1001 -> 1152 MiB (tampoco). Causa (codigo): RetireStaleBuffers deja para siempre los
// bda_read y los escritos por la GPU (los "toca" en la LRU cada vez que salen viejos), el juego NO desmapea su memoria al
// cambiar de mundo (la reutiliza), y cada preparacion BDA sobre una region de 4 MiB ensuciada sube y RE-PROTEGE las paginas
// de TODOS los bufferes registrados en ella (SynchronizeDirtyBdaRegions -> SynchronizeRegionRequest ->
// SynchronizeBuffersInRange), usados o no: el juego escribe esa memoria cada fotograma para el mundo nuevo -> fallo ->
// subida -> re-proteccion -> fallo (ping-pong) sobre bufferes de un mundo que ya no existe. Los escritos por la GPU del
// mundo anterior dejan ademas paginas sin acceso que el juego toca: lectura de vuelta SINCRONA en su hilo
// (HandleFault -> ReadMemory -> SendCommandSync, en las pilas de los tirones de W3).
// Arreglo: en cada cambio de mundo (agc.cpp CullNativoReiniciarMundo -> NuevoMundo) se apunta el tick del recolector;
// pasados GraciaMs y GraciaTicks, el hilo de la GPU (BufferCache::RunGarbageCollector) retira, poco a poco por fotograma,
// los bufferes sin NINGUN uso real desde el cambio (BufferCache::TouchBufferNow, registro, cabeza BDA): los limpios se
// borran (sin vigilancia: sus paginas vuelven a RW), los que tienen bytes de la GPU se descargan antes a la memoria del
// juego (como el recolector en nivel critico) y se borran. Lo que el mundo nuevo vuelva a leer crea su bufer como
// siempre. El toque del recolector ya no cuenta como uso (RetireStaleBuffers guarda el sello).
// Riesgo conocido (el mismo que el recolector normal y BDA-RETIRO): una lectura por puntero MAS ALLA de los primeros 64 KiB
// de un rango BDA en memoria que solo cubria un bufer retirado lee ceros una vez y su fallo crea el bufer (FaultManager);
// la linea cuenta esas lecturas sin bufer por segundo ("lecturas BDA sin bufer"): deben quedar ~0.
// Lineas: "[mundo-retiro] cambio de mundo" (en el hilo de la GPU, al ver el cambio) y "[mundo-retiro] 5 s" con bufferes
// vigilados, los sin uso desde el cambio, paginas protegidas, fallos/s y ms/s de fallos en los hilos del juego.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace MundoRetiro {

// 0 apagado; 1 encendido (todos los bufferes sin uso desde el cambio); 2 encendido sin los bda_read.
inline int Modo() {
	static const int modo = [] {
		const char* v = std::getenv("KYTY_MUNDO_RETIRO");
		const int   m = v == nullptr || v[0] == '\0' ? 1 : v[0] == '0' ? 0 : v[0] == '2' ? 2 : 1;
		std::printf("[mundo-retiro] KYTY_MUNDO_RETIRO=%d: %s\n", m,
		            m == 0   ? "apagado (los bufferes del mundo anterior siguen vigilados, como antes)"
		            : m == 2 ? "encendido sin los bda_read: al cambiar de mundo se retiran los bufferes sin uso desde el cambio"
		                     : "encendido: al cambiar de mundo se retiran los bufferes sin uso desde el cambio (=0 lo apaga)");
		std::fflush(stdout);
		return m;
	}();
	return modo;
}

constexpr int64_t  GraciaMs        = 20000; // tras el cambio (la carga y la llegada usan lo suyo antes)
constexpr uint64_t GraciaTicks     = 600;   // y al menos estos fotogramas
constexpr uint32_t LimpiosPorFot   = 32;    // bufferes sin bytes de la GPU borrados por fotograma
constexpr uint32_t SuciosPorFot    = 8;     // con bytes de la GPU (descarga + borrado) por fotograma
constexpr uint64_t BytesGpuPorFot  = uint64_t {4} << 20u; // bytes descargados por fotograma como mucho (antes de mundo-retiro2)

// (mundo-retiro2, 12-09) KYTY_MUNDO_RETIRO_TROZOS (ENCENDIDO por defecto; =0 como antes). El tope de bytes por fotograma
// se miraba ANTES de cada bufer: un bufer escrito por la GPU de 100 MiB se descargaba entero en un fotograma. Logs
// 20261209-023615-230 y 021125-633: el fotograma de la retirada (20 s tras el cambio de mundo) es el unico pico jugando
// de esos logs y su coste sigue a los MiB descargados: n.o 1 109 MiB -> render cpu=63.3 y 55.6 ms (pico del juego 65.6 /
// 57.8 ms), n.o 2 64 MiB -> cpu=49.5 ms (pico 49.9), n.o 3 23 MiB y n.o 4 6 MiB repartidos -> ningun fotograma lento.
// Ahora: el bufer sucio se descarga por ventanas alineadas a 64 KiB, cada fotograma hasta KYTY_MUNDO_RETIRO_KIB
// (1024 por defecto: ~0,5-0,7 ms del render por fotograma con el coste medido de ~0,5-0,75 ms/MiB), se desmarca cada
// ventana tras su descarga y el bufer se borra al acabar (si la GPU volvio a escribirlo, se repasa o se queda).
inline bool Trozos() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MUNDO_RETIRO_TROZOS");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}
inline uint64_t BytesPorFot() {
	static const uint64_t b = [] {
		if (!Trozos()) return BytesGpuPorFot;
		const char* v = std::getenv("KYTY_MUNDO_RETIRO_KIB");
		long        k = v != nullptr && v[0] != '\0' ? std::strtol(v, nullptr, 10) : 1024;
		if (k < 64) k = 64;
		if (k > 65536) k = 65536;
		return static_cast<uint64_t>(k) << 10u;
	}();
	return b;
}

inline std::atomic<uint32_t> g_mundo {0};
// Desde el hilo que pide la carga del mapa (agc.cpp CullNativoReiniciarMundo).
inline void NuevoMundo() { g_mundo.fetch_add(1, std::memory_order_acq_rel); }

// Acumulados (hilo de la GPU).
struct Cuentas {
	uint64_t limpios = 0, limpios_bytes = 0, sucios = 0, sucios_bytes = 0, descargado = 0, bda = 0, bda_bytes = 0;
	uint64_t usados_despues = 0; // candidatos que se usaron antes de llegarles el turno (se quedan)
};
inline Cuentas g_mundo_actual;

} // namespace MundoRetiro
