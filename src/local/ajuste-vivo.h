#ifndef EMULATOR_SRC_LOCAL_AJUSTE_VIVO_H_
#define EMULATOR_SRC_LOCAL_AJUSTE_VIVO_H_

// (menu-22) Los ajustes que el menu cambia con el juego en marcha. Los interruptores KYTY_* del emulador se leian una vez
// (static const): el menu no podia cambiarlos sin reiniciar. Aqui hay una foto inmutable de los que el menu ha cambiado
// (clave -> valor, o "sin poner") y un numero de generacion: Env(clave) da la foto y, si la clave no esta, el entorno del
// arranque; Leer(cache, f) vuelve a calcular f() solo cuando cambia la generacion (en el camino normal: dos cargas).
//
// KYTY_MENU_VIVO=0: Publicar no hace nada, la generacion no cambia nunca y todo es como antes (leido una vez).
//
// Hilos: publica el hilo de presentacion (uno solo); leen todos. Los textos devueltos valen hasta el final del proceso
// (internados: uno por valor distinto, no por cambio, asi que cambiar mil veces entre dos valores no acumula memoria).

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace AjusteVivo {

using Cambios = std::map<std::string, std::optional<std::string>>; // nullopt: la variable no esta puesta

namespace detalle {
inline std::atomic<uint64_t> g_gen {1};
inline std::mutex            g_mutex;
inline std::map<std::string, const char*, std::less<>>& Foto() { // bajo g_mutex
	static std::map<std::string, const char*, std::less<>> foto;
	return foto;
}
inline const char* Internar(const std::string& texto) { // bajo g_mutex
	static std::set<std::string> textos;
	return textos.insert(texto).first->c_str();
}
} // namespace detalle

// KYTY_MENU_VIVO (1 por defecto): los ajustes del menu se aplican con el juego en marcha.
inline bool Vivo() {
	static const bool vivo = [] {
		const char* v = std::getenv("KYTY_MENU_VIVO");
		return v == nullptr || v[0] != '0';
	}();
	return vivo;
}

inline uint64_t Generacion() { return detalle::g_gen.load(std::memory_order_acquire); }

// Como std::getenv, con los cambios del menu encima.
inline const char* Env(const char* clave) {
	if (Generacion() == 1) return std::getenv(clave); // (nada cambiado: el camino de siempre)
	std::lock_guard lock(detalle::g_mutex);
	const auto      it = detalle::Foto().find(std::string_view(clave));
	return it != detalle::Foto().end() ? it->second : std::getenv(clave);
}

// Los cambios entran todos a la vez (una generacion). Devuelve cuantos valores son distintos de los que habia; si ninguno
// lo es, la generacion no cambia (nada se vuelve a calcular).
inline uint32_t Publicar(const Cambios& cambios) {
	if (!Vivo()) return 0;
	uint32_t        distintos = 0;
	std::lock_guard lock(detalle::g_mutex);
	auto&           foto = detalle::Foto();
	for (const auto& [clave, valor]: cambios) {
		const auto  it    = foto.find(clave);
		const char* antes = it != foto.end() ? it->second : std::getenv(clave.c_str());
		const bool  igual = antes == nullptr ? !valor.has_value() : valor.has_value() && *valor == antes;
		if (igual) continue;
		foto[clave] = valor.has_value() ? detalle::Internar(*valor) : nullptr;
		++distintos;
	}
	if (distintos != 0) detalle::g_gen.fetch_add(1, std::memory_order_acq_rel);
	return distintos;
}

// Un valor calculado de Env(...): `static AjusteVivo::Cache<int> c; return AjusteVivo::Leer(c, [] { ... });` en lugar de
// `static const int v = [] { ... }();`. f puede llamarse a la vez desde dos hilos la primera vez tras un cambio: gana la
// generacion mas nueva. (f no debe llamar a Leer con la misma cache.)
template <typename T>
struct Cache {
	std::atomic<uint64_t> gen {0};
	std::atomic<T>        valor {};
	std::mutex            mutex;
};

template <typename T, typename F>
inline T Leer(Cache<T>& cache, F&& f) {
	const uint64_t gen = Generacion();
	if (cache.gen.load(std::memory_order_acquire) == gen) return cache.valor.load(std::memory_order_relaxed);
	const T         nuevo = f(); // (tras leer gen: nunca mas viejo que ella)
	std::lock_guard lock(cache.mutex);
	if (cache.gen.load(std::memory_order_relaxed) < gen) {
		cache.valor.store(nuevo, std::memory_order_relaxed);
		cache.gen.store(gen, std::memory_order_release);
	}
	return nuevo;
}

// Para el estado que un hilo guarda entre fotogramas (una rejilla, una media): true la primera vez que ese hilo mira tras
// un cambio, para que lo empiece de nuevo. `vista`: de ese hilo.
inline bool Cambio(uint64_t& vista) {
	const uint64_t gen = Generacion();
	if (vista == gen) return false;
	const bool primera = vista == 0;
	vista              = gen;
	return !primera;
}

// El presentador (swapchain.cpp) aplica FG, VSync y cola en su siguiente fotograma: Pedir lo avisa despues de Publicar (el
// ultimo pedido manda, los intermedios no se hacen) y deja aqui como acabo.
struct Final {
	uint64_t    pedido    = 0;    // el que contesta
	bool        hecho     = true; // false: no se pudo; `motivo` lo dice y se quedo lo de antes (o sin FG)
	bool        sin_fg    = false;
	double      ms        = 0.0;
	std::string de, a;            // "AMD x2", "sin FG"...
	std::string soltado, motivo;
};
namespace detalle {
inline std::atomic<uint64_t> g_pedido {0};
inline std::atomic<uint64_t> g_contestado {0};
inline std::mutex            g_final_mutex;
inline Final                 g_final;
} // namespace detalle
inline uint64_t Pedir() { return detalle::g_pedido.fetch_add(1, std::memory_order_acq_rel) + 1; }
inline uint64_t Pedido() { return detalle::g_pedido.load(std::memory_order_acquire); }
inline void     Contestar(Final fin) {
    std::lock_guard lock(detalle::g_final_mutex);
    const uint64_t  pedido = fin.pedido;
    detalle::g_final       = std::move(fin);
    detalle::g_contestado.store(pedido, std::memory_order_release);
}
// true una vez por contestacion nueva (`visto`: del que pregunta).
inline bool Contestado(uint64_t& visto, Final* fin) {
	if (detalle::g_contestado.load(std::memory_order_acquire) == visto) return false;
	std::lock_guard lock(detalle::g_final_mutex);
	*fin  = detalle::g_final;
	visto = fin->pedido;
	return true;
}

} // namespace AjusteVivo

#endif // EMULATOR_SRC_LOCAL_AJUSTE_VIVO_H_
