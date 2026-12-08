#pragma once
// (decal-tabla) KYTY_DECAL_TABLA (ENCENDIDO por defecto; =0 lo apaga y vuelve a KYTY_DECAL_SAFE tal cual).
//
// KYTY_DECAL_SAFE (a1337ea2a, des-candle-1111) manda al camino normal todo draw con mezcla + prueba de profundidad sin
// escritura (decals, cera de velas, translucidos). Motivo escrito en aquel commit: los registros XPR nativos, los draws
// de tabla continuados (TableContinue) y las tiradas "clean" identifican un draw por su par, su estado y su N-esimo uso
// en el fotograma y SOLO parchean palabras de datos; un pase de decals dibuja muchos objetos pequenos del mismo par en
// un orden que cambia cada fotograma, asi que un registro podia reproducirse para otro objeto (el decal aparecia y
// desaparecia entero con la camara quieta; TAA lo dejaba medio transparente).
//
// Con KYTY_DECAL_TABLA esos draws van SOLO por TableTry, que no tiene nada de eso:
//   - el estado se evalua en cada draw: clave de estado recalculada desde TODO el contexto (sin la cache por bits de
//     cambio, sin "clean", sin TableContinue, sin huecos de gancho2);
//   - el SRT (V#/T#/S# y ranuras) se lee de la memoria del juego en cada draw (TablePlan), igual que el camino normal;
//     el conjunto de imagenes se elige por las palabras T#/S# leidas;
//   - nunca un registro XPR nativo (ni guardado como sustituto ni reproducido): si la tabla no lo dibuja, camino normal.
// La tabla emite el draw sin volver a escribir pipeline/estado dinamico si son los mismos (sin repetir registros).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace DecalTabla {

inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_DECAL_TABLA");
		const bool  is = v != nullptr && v[0] == '1'; // (estable) apagado por defecto hasta validarlo con un log
		std::printf("[decal-tabla] KYTY_DECAL_TABLA=%d: %s\n", is ? 1 : 0,
		            is ? "decals (mezcla + profundidad sin escritura) por la TABLA con estado y SRT evaluados en cada draw "
		                 "(sin registro nativo, sin continuar tirada); si la tabla no lo toma, camino normal"
		               : "decals al camino normal (KYTY_DECAL_SAFE como antes)");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

// Puesto por el llamador (graphicsRun.cpp) mientras dura el intento de un draw tipo decal: NativeXprTry recalcula la
// clave de estado entera y solo deja la tabla.
inline thread_local bool t_only_table = false;

struct Scope {
	bool prev;
	explicit Scope(bool on): prev(t_only_table) { t_only_table = on; }
	~Scope() { t_only_table = prev; }
	Scope(const Scope&)            = delete;
	Scope& operator=(const Scope&) = delete;
};

// Medida: cada 5 s, draws tipo decal por segundo dibujados por la tabla y los que acabaron en el camino normal (la tabla
// no los tomo: store, sin variante, compilando...). Dibujados por la tabla = lo que antes costaba el camino normal.
inline std::atomic<uint64_t> g_tabla {0}, g_normal {0};
inline void Note(bool drawn) {
	(drawn ? g_tabla : g_normal).fetch_add(1, std::memory_order_relaxed);
	static std::atomic<int64_t> last {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	const double s = static_cast<double>(now - prev) / 1000.0;
	std::printf("[decal-tabla] 5 s: draws decal por la tabla %.1f/s, al camino normal %.1f/s (tabla no los tomo)\n",
	            static_cast<double>(g_tabla.exchange(0)) / s, static_cast<double>(g_normal.exchange(0)) / s);
	std::fflush(stdout);
}

} // namespace DecalTabla
