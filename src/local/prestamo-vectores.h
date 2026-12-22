#ifndef EMULATOR_SRC_LOCAL_PRESTAMO_VECTORES_H_
#define EMULATOR_SRC_LOCAL_PRESTAMO_VECTORES_H_

// KYTY_PRESTAMO (render-22b): los vectores de trabajo de la ruta normal se prestan de un monton por hilo en vez de pedirse
// y soltarse en cada llamada.
//
// Que pasaba. Los shaders sin modo tabla (tablas indirectas de imagenes: los bucles de luces 6be32a28a3623a8b y
// compania, 6 de pixel y 32 de computo) evaluan sus recursos en cada dibujo o despacho: MaterializeResources, 0,355 ms por
// fotograma del hilo de render en el perfil 20261222-001148-755, de los que ~0,13 son operator new / delete de vectores que
// viven una llamada.
//
// Que se reutiliza: SOLO la capacidad. Un vector prestado llega vacio, y quien lo pide lo llena como a uno nuevo; los
// valores no pasan de una llamada a otra. Cada peticion viva tiene el suyo (llamadas anidadas incluidas) y no sale del hilo.
// Lo que se guarda por hilo esta acotado: PorTipo vectores de cada tipo, de BytesPorVector como mucho.
//
// KYTY_PRESTAMO: 1 (por defecto) encendido; 0 exactamente como antes; 2 encendido y comprobado: cada materializacion se
// hace tambien sin prestamos, antes y despues, y se comparan (ResourceMaterialization.cpp).

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

namespace Prestamo {

constexpr uint32_t ModoDe(const char* valor) {
	if (valor == nullptr || valor[0] == '\0') return 1;
	if (valor[1] == '\0' && valor[0] >= '0' && valor[0] <= '2') return static_cast<uint32_t>(valor[0] - '0');
	return 0; // (algo que no se entiende: como antes)
}

inline std::atomic<uint32_t> g_modo {ModoDe(std::getenv("KYTY_PRESTAMO"))};
inline thread_local bool     t_apagado = false; // (modo 2: la pasada de referencia de este hilo)

[[nodiscard]] inline uint32_t Modo() { return g_modo.load(std::memory_order_relaxed); }
[[nodiscard]] inline bool     Encendido() { return Modo() != 0 && !t_apagado; }

constexpr size_t PorTipo        = 16;
constexpr size_t BytesPorVector = 64 * 1024;

template <typename T>
inline std::vector<std::vector<T>>& Monton() {
	thread_local std::vector<std::vector<T>> libres;
	return libres;
}

// Un vector vacio, con la capacidad de uno devuelto si lo hay.
template <typename T>
[[nodiscard]] inline std::vector<T> Pedir() {
	if (!Encendido()) return {};
	auto& libres = Monton<T>();
	if (libres.empty()) return {};
	auto v = std::move(libres.back());
	libres.pop_back();
	return v;
}

// `v` queda vacio. Sin prestamos, o si no cabe, su memoria se suelta donde se soltaba.
template <typename T>
inline void Devolver(std::vector<T>& v) {
	if (v.capacity() == 0 || v.capacity() * sizeof(T) > BytesPorVector || !Encendido()) return;
	auto& libres = Monton<T>();
	if (libres.size() >= PorTipo) return;
	if (libres.capacity() == 0) libres.reserve(PorTipo);
#if !defined(KYTY_PRUEBA_PRESTAMO_FALLO) || KYTY_PRUEBA_PRESTAMO_FALLO != 1 // (la prueba comprueba que se ve si falta)
	v.clear();
#endif
	libres.push_back(std::move(v));
}

// std::vector<T> x;  ->  Prestamo::Vector<T> x_prestado; auto& x = x_prestado.v;
template <typename T>
struct Vector {
	std::vector<T> v = Pedir<T>();
	Vector()         = default;
	~Vector() { Devolver(v); }
	Vector(const Vector&)            = delete;
	Vector& operator=(const Vector&) = delete;
};

// (modo 2) Lo comprobado y lo distinto; los imprime el hilo de las lineas [ram].
inline std::atomic<uint64_t> g_comprobadas {0}, g_distintas {0}, g_movidas {0};

} // namespace Prestamo

#endif
