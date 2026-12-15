#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PROHIBIDOGRABAR_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PROHIBIDOGRABAR_H_
// (kyty-base-multihilo, modo "PROHIBIDO GRABAR", docs/DISENO-MULTIHILO.md §24)
//
// La fase en orden prevalida un segmento SIN efectos: con el modo activo (Ambito en el hilo), todo punto que tendria que
// grabar algo en el primario (barrera, EndRendering, subida, copia, Flush, limpieza) llama a Necesita(p) ANTES de tocar
// estado; si devuelve true sale sin efectos y el segmento entero ira a serie antes de materializar nada.
//
// KYTY_MT=0: nadie crea un Ambito, t_activo es false siempre y Necesita() solo lee un thread_local y devuelve false.
// Sin tipos de Kyty: la simulacion lo incluye tal cual.
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace Kyty::Libs::Graphics::Mt::Prohibido {

enum class Punto : uint8_t { Barrera, EndRendering, Subida, Copia, Flush, Limpieza, Otro, Count };

inline thread_local bool  t_activo   = false;
inline thread_local bool  t_necesita = false;
inline thread_local Punto t_primero  = Punto::Otro;

// Contadores globales (todos los hilos) de veces que un punto pidio grabar con el modo activo.
inline std::array<std::atomic<uint64_t>, static_cast<size_t>(Punto::Count)> g_contadores {};

inline std::atomic<uint64_t>& Contador(Punto p)
{
	auto i = static_cast<size_t>(p);
	return g_contadores[i < g_contadores.size() ? i : static_cast<size_t>(Punto::Otro)];
}
inline uint64_t LeeContador(Punto p) { return Contador(p).load(std::memory_order_relaxed); }

inline const char* Nombre(Punto p)
{
	switch (p)
	{
		case Punto::Barrera: return "Barrera";
		case Punto::EndRendering: return "EndRendering";
		case Punto::Subida: return "Subida";
		case Punto::Copia: return "Copia";
		case Punto::Flush: return "Flush";
		case Punto::Limpieza: return "Limpieza";
		default: return "Otro";
	}
}

inline bool Activo() { return t_activo; }

// Llamar ANTES de tocar estado. Si devuelve true, el llamante sale SIN efectos.
inline bool Necesita(Punto p)
{
	if (!t_activo)
	{
		return false;
	}
	if (!t_necesita)
	{
		t_necesita = true;
		t_primero  = p;
	}
	Contador(p).fetch_add(1, std::memory_order_relaxed);
	return true;
}

// Activa el modo en este hilo durante su vida; al salir restaura el estado anterior (anidable).
struct Ambito
{
	Ambito(): m_activo(t_activo), m_necesita(t_necesita), m_primero(t_primero)
	{
		t_activo   = true;
		t_necesita = false;
		t_primero  = Punto::Otro;
	}
	~Ambito()
	{
		t_activo   = m_activo;
		t_necesita = m_necesita;
		t_primero  = m_primero;
	}
	Ambito(const Ambito&)            = delete;
	Ambito& operator=(const Ambito&) = delete;

	[[nodiscard]] bool  necesita() const { return t_necesita; }
	[[nodiscard]] Punto primero() const { return t_primero; }

private:
	bool  m_activo;
	bool  m_necesita;
	Punto m_primero;
};

} // namespace Kyty::Libs::Graphics::Mt::Prohibido

// El emulador vive en Libs::Graphics (sin Kyty::): mismo espacio con los dos nombres.
namespace Libs::Graphics::Mt {
namespace Prohibido = ::Kyty::Libs::Graphics::Mt::Prohibido;
} // namespace Libs::Graphics::Mt

#endif /* EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PROHIBIDOGRABAR_H_ */
