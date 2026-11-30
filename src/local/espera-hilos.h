#pragma once
// (espera-hilos, 11-30) Detector barato de esperas entre hilos. Tras dos bloqueos (logs 20261130-082148-779 y
// 20261130-095637-842: Kyty.Gpu esperando al grabador dentro de VMA o con el cerrojo del pool de imagenes, Kyty.Record
// esperando ese mismo cerrojo) cada espera entre hilos que puede alargarse (vaciar el grabador, sus envios diferidos,
// la GPU, las subidas) y los cerrojos que el grabador toma se anotan aqui: por hilo, que espera y desde cuando, y que
// cerrojos tiene. El hilo de la caja negra (blackbox-run.h, una vez por segundo) mira la tabla: si un hilo lleva mas de
// 5 s en una espera, escribe UNA vez en el log "[espera-hilos]" con cada hilo anotado (su espera, sus cerrojos) y la
// pila simbolizada de los que esperan o tienen cerrojos. Coste: dos stores atomicos por espera / cerrojo anotado.
// KYTY_ESPERA_HILOS=0: sin anotar.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "local/local-platform.h"

namespace EsperaHilos {

constexpr int kHilos = 64, kCerrojos = 6;

struct Hilo {
	std::atomic<uint32_t>    tid {0};
	std::atomic<const char*> espera {nullptr};
	std::atomic<int64_t>     desde {0};
	std::atomic<const char*> cerrojos[kCerrojos] {};
	std::atomic<int>         n {0};
};
inline Hilo             g_hilos[kHilos];
inline std::atomic<int> g_usados {0};

inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_ESPERA_HILOS");
		return v == nullptr || *v != '0';
	}();
	return on;
}
inline int64_t AhoraNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline Hilo* Yo() {
	thread_local Hilo* yo = [] () -> Hilo* {
		if (!On()) return nullptr;
		const int i = g_usados.fetch_add(1, std::memory_order_relaxed);
		if (i >= kHilos) return nullptr;
		g_hilos[i].tid.store(LocalPlatform::ThreadId(), std::memory_order_release);
		return &g_hilos[i];
	}();
	return yo;
}

// Una espera de este hilo mientras dura el objeto (las anidadas: la de fuera se recupera al salir).
struct Espera {
	Hilo*       h     = nullptr;
	const char* antes = nullptr;
	int64_t     desde = 0;
	explicit Espera(const char* que) {
		h = Yo();
		if (h == nullptr) return;
		antes = h->espera.load(std::memory_order_relaxed);
		desde = h->desde.load(std::memory_order_relaxed);
		h->desde.store(AhoraNs(), std::memory_order_relaxed);
		h->espera.store(que, std::memory_order_release);
	}
	~Espera() {
		if (h == nullptr) return;
		h->espera.store(antes, std::memory_order_release);
		h->desde.store(desde, std::memory_order_relaxed);
	}
	Espera(const Espera&)            = delete;
	Espera& operator=(const Espera&) = delete;
};

// Un cerrojo tomado por este hilo mientras dura el objeto.
struct Cerrojo {
	Hilo* h = nullptr;
	explicit Cerrojo(const char* nombre) {
		h = Yo();
		if (h == nullptr) return;
		const int n = h->n.load(std::memory_order_relaxed);
		if (n < kCerrojos) h->cerrojos[n].store(nombre, std::memory_order_release);
		h->n.store(n + 1, std::memory_order_release);
	}
	~Cerrojo() {
		if (h == nullptr) return;
		const int n = h->n.load(std::memory_order_relaxed) - 1;
		if (n >= 0 && n < kCerrojos) h->cerrojos[n].store(nullptr, std::memory_order_release);
		h->n.store(n < 0 ? 0 : n, std::memory_order_release);
	}
	Cerrojo(const Cerrojo&)            = delete;
	Cerrojo& operator=(const Cerrojo&) = delete;
};

// Toma `m` anotando la espera por el (si tarda) y el cerrojo mientras se tiene (como std::scoped_lock).
template<typename M>
struct Toma {
	M&      m;
	Cerrojo c;
	static M& Tomar(M& mutex, const char* nombre) {
		Espera e(nombre);
		mutex.lock();
		return mutex;
	}
	Toma(M& mutex, const char* nombre) : m(Tomar(mutex, nombre)), c(nombre) {}
	~Toma() { m.unlock(); }
	Toma(const Toma&)            = delete;
	Toma& operator=(const Toma&) = delete;
};

} // namespace EsperaHilos
