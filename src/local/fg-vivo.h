#ifndef EMULATOR_SRC_LOCAL_FG_VIVO_H_
#define EMULATOR_SRC_LOCAL_FG_VIVO_H_

// (menu-22) El cambio de frame generation (y de VSync / cola de presentacion) con el juego en marcha, como maquina de
// estados sin Vulkan: el presentador (swapchain.cpp) le da las operaciones reales y tools/local/menu-vivo/prueba.cpp unas
// simuladas (fallos y tiempos al azar, cuenta de recursos). Todo en el hilo de presentacion, entre dos presentaciones.
//
// Orden (guia de DLSS-G 18 y de FidelityFX): parar de generar -> la GPU acaba -> swapchain viejo fuera -> contextos y
// ganchos del motor viejo fuera -> motor nuevo -> swapchain nuevo. Si algo no se puede crear, se vuelve a lo que habia, y
// si tampoco, a una presentacion simple (FIFO, sin FG). Si la ventana no tiene superficie (minimizada) se espera sin tocar
// nada; si se minimiza a mitad, queda "sin swapchain" y se termina cuando vuelve.

#include <cstdint>

namespace FgVivo {

enum class Motor : uint8_t { Ninguno, Ffx, Dlssg };

struct Modo {
	Motor motor      = Motor::Ninguno;
	int   generados  = 0;     // por fotograma real
	bool  dinamico   = false; // AMD: el multiplicador lo elige DynMultiplier
	int   presentar  = 0;     // 0 FIFO, 1 mailbox, 2 inmediato
	bool  cola_corta = false; // KYTY_FLIP_WHEN_READY: 2 imagenes
	bool  operator==(const Modo&) const = default;
};

// DLSS-G cambia de multiplicador con sus opciones; todo lo demas necesita otro swapchain (la DLL de AMD reserva sus
// fotogramas al crearlo; el modo de presentacion y el numero de imagenes son del swapchain).
constexpr bool RehaceSwapchain(const Modo& a, const Modo& b) {
	return !(a.motor == Motor::Dlssg && b.motor == Motor::Dlssg && a.presentar == b.presentar && a.cola_corta == b.cola_corta);
}

enum class Resultado : uint8_t {
	Igual,      // nada que hacer
	Aplazado,   // ventana sin superficie: se vuelve a intentar
	Hecho,      // lo pedido
	Vuelto,     // no se pudo: lo que habia
	Basico,     // ni eso: FIFO sin FG
	SinVentana, // se minimizo a mitad: sin swapchain todavia (Reanudar)
	Fatal,      // ni el swapchain mas simple
};

enum class Creado : uint8_t { Si, No, SinVentana };

// Ops:
//   bool   VentanaLista();
//   void   Parar(const Modo&);        el motor deja de generar y suelta lo suyo, con su swapchain aun vivo
//   void   DestruirSwapchain();       espera a la GPU (tambien limpia uno a medio crear)
//   void   Soltar(Motor);             contextos y ganchos, sin swapchain
//   bool   Preparar(const Modo&);     el motor listo para su swapchain; false: este equipo no puede (sin dejar nada)
//   Creado CrearSwapchain(const Modo&);
//   bool   Ajustar(const Modo&);      sin rehacer el swapchain (multiplicador de DLSS-G)
template <typename Ops>
class Cambiador {
public:
	explicit Cambiador(const Modo& inicial): m_activo(inicial) {}

	[[nodiscard]] const Modo& Activo() const { return m_activo; }
	[[nodiscard]] bool        SinSwapchain() const { return m_sin; }

	Resultado Paso(Ops& ops, const Modo& pedido) {
		if (m_sin) return Entrar(ops, pedido);
		if (pedido == m_activo) return Resultado::Igual;
		if (!ops.VentanaLista()) return Resultado::Aplazado;
		if (!RehaceSwapchain(m_activo, pedido)) {
			if (!ops.Ajustar(pedido)) return Resultado::Vuelto;
			m_activo = pedido;
			return Resultado::Hecho;
		}
		ops.Parar(m_activo);
		ops.DestruirSwapchain();
		ops.Soltar(m_activo.motor);
		m_anterior = m_activo;
		m_sin      = true;
		return Entrar(ops, pedido);
	}

private:
	Resultado Entrar(Ops& ops, const Modo& pedido) {
		if (!ops.VentanaLista()) return Resultado::SinVentana;
		const Modo basico {};
		const Modo intentos[] = {pedido, m_anterior, basico};
		for (int i = 0; i < 3; ++i) {
			const Modo& modo = intentos[i];
			if (i > 0 && (modo == pedido || (i == 2 && modo == m_anterior))) continue; // (ya fallo)
			if (!ops.Preparar(modo)) continue;
			const Creado creado = ops.CrearSwapchain(modo);
			if (creado == Creado::Si) {
				m_activo = modo;
				m_sin    = false;
				return i == 0 ? Resultado::Hecho : i == 1 ? Resultado::Vuelto : Resultado::Basico;
			}
			ops.DestruirSwapchain();
			ops.Soltar(modo.motor);
			if (creado == Creado::SinVentana) return Resultado::SinVentana;
		}
		return Resultado::Fatal;
	}

	Modo m_activo;
	Modo m_anterior {};
	bool m_sin = false;
};

} // namespace FgVivo

#endif // EMULATOR_SRC_LOCAL_FG_VIVO_H_
