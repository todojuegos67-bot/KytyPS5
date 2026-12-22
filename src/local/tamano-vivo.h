#ifndef EMULATOR_SRC_LOCAL_TAMANO_VIVO_H_
#define EMULATOR_SRC_LOCAL_TAMANO_VIVO_H_

// (menu-22) La resolucion (salida y 3D) cambiada con el juego en marcha, como maquina de estados sin el juego: cualquier hilo
// pide, y el hilo de render del juego toma lo ultimo pedido al empezar un fotograma (demonsSoulsRenderSize.cpp, el gancho de
// FUN_0090a600, le da las escrituras de verdad; tools/local/menu-vivo/prueba.cpp, unas simuladas que fallan al azar).
//
// Lo pedido se escribe entero o no se escribe: si una escritura falla a medias se vuelve a escribir lo de antes, entero. Un
// pedido no se pierde aunque el juego tarde (carga, video): queda pedido. Los intermedios de una rafaga no se hacen.
//
// (parpadeo-23) El primero, el del arranque, no tiene nada a lo que volver: si no entra se repite en los fotogramas siguientes
// (ReintentosInicio como mucho; los alias ya hechos se guardan, no se hacen otra vez). Log 20261222-200949-871: fallo una vez,
// se dio por hecho y el juego compuso toda la partida en buferes de 3840x2160.

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace TamanoVivo {

struct Tamano {
	uint32_t salida = 0, ancho = 0, alto = 0; // alto de la salida (16:9); ancho y alto de la 3D
	bool     operator==(const Tamano&) const = default;
};

// Lo mayor que el juego hizo al arrancar (sus buferes de pantalla).
constexpr uint32_t SalidaMax = 2160;
constexpr uint32_t AnchoDe(uint32_t alto) { return (alto * 16u + 9u) / 18u * 2u; } // 16:9, par

// (rev-22) El juego toma el tamano en su hilo; el de la GPU acaba despues uno o dos fotogramas del anterior, que tocan otra vez
// las imagenes viejas. Un uso hasta `Gracia` flips tras el cambio es de esos; uno mas tarde, de verdad: la imagen se queda.
constexpr uint64_t Gracia = 8;
constexpr bool     SigueEnUso(uint64_t ultimo_uso, uint64_t cambio) { return ultimo_uso > cambio + Gracia; }

constexpr uint32_t ReintentosInicio = 120; // fotogramas

enum class Paso : uint8_t { Nada, Hecho, Rechazado, RechazadoSinVuelta, Reintento };

// Ops:
//   bool Buferes(uint64_t (&dos)[2]);                          los dos del juego, de SalidaMax
//   bool Alias(uint32_t ancho, uint32_t alto, uint64_t (&dos)[2]);  los mismos a otro tamano (nunca se destruyen)
//   bool Escribir(const Tamano&, const uint64_t (&dos)[2]);    todo lo que depende del tamano; false: alguna no entro
class Maquina {
public:
	// Cualquier hilo.
	uint64_t Pedir(const Tamano& tamano) {
		std::lock_guard lock(m_mutex);
		m_pedido = tamano;
		return m_seq.fetch_add(1, std::memory_order_release) + 1;
	}
	[[nodiscard]] bool     Pendiente() const { return m_seq.load(std::memory_order_acquire) != m_hecho.load(std::memory_order_acquire); }
	[[nodiscard]] uint32_t Fallos() const { return m_fallos.load(std::memory_order_acquire); }
	// Lo que tiene el juego de verdad (0: aun nada).
	[[nodiscard]] Tamano   Aplicado() {
        std::lock_guard lock(m_mutex);
        return m_aplicado;
	}
	// Sin nada pendiente: si lo ultimo pedido es lo que quedo.
	[[nodiscard]] bool     Cumplido() {
        std::lock_guard lock(m_mutex);
        return m_pedido == m_aplicado;
	}
	[[nodiscard]] size_t   Alias() const { return m_alias.size(); } // (hilo del juego)

	// El hilo de render del juego, cada fotograma. `antes`: lo que habia (si Hecho).
	template <typename Ops>
	Paso Fotograma(Ops& ops, Tamano* antes) {
		if (m_seq.load(std::memory_order_acquire) == m_hecho.load(std::memory_order_relaxed)) return Paso::Nada;
		Tamano   quiere, hay;
		uint64_t seq = 0;
		{
			std::lock_guard lock(m_mutex);
			quiere = m_pedido, hay = m_aplicado;
			seq = m_seq.load(std::memory_order_relaxed);
		}
		*antes = hay;
		if (Poner(ops, quiere)) {
			Acabar(seq, quiere);
			return Paso::Hecho;
		}
		if (hay.salida == 0 && m_reintentos < ReintentosInicio) {
			++m_reintentos;
			return Paso::Reintento; // (sigue pendiente)
		}
		const bool vuelta = hay.salida == 0 || Poner(ops, hay);
		m_fallos.fetch_add(1, std::memory_order_release);
		Acabar(seq, hay);
		return vuelta ? Paso::Rechazado : Paso::RechazadoSinVuelta;
	}

private:
	struct AliasDe {
		uint32_t salida = 0;
		uint64_t dos[2] {};
	};
	void Acabar(uint64_t seq, const Tamano& tamano) {
		std::lock_guard lock(m_mutex);
		m_aplicado = tamano;
		m_hecho.store(seq, std::memory_order_release); // (uno pedido mientras tanto sigue pendiente)
	}
	template <typename Ops>
	bool Poner(Ops& ops, const Tamano& tamano) {
		if (m_buferes[0] == 0 && !ops.Buferes(m_buferes)) {
			m_buferes[0] = m_buferes[1] = 0;
			return false;
		}
		if (tamano.salida == SalidaMax) return ops.Escribir(tamano, m_buferes);
		for (const auto& a: m_alias)
			if (a.salida == tamano.salida) return ops.Escribir(tamano, a.dos);
		AliasDe a {tamano.salida, {}};
		if (!ops.Alias(AnchoDe(tamano.salida), tamano.salida, a.dos)) return false;
		m_alias.push_back(a);
		return ops.Escribir(tamano, m_alias.back().dos);
	}

	std::mutex            m_mutex;
	std::atomic<uint64_t> m_seq {0}, m_hecho {0};
	std::atomic<uint32_t> m_fallos {0};
	Tamano                m_pedido, m_aplicado; // bajo m_mutex
	uint64_t              m_buferes[2] {};      // solo el hilo del juego
	uint32_t              m_reintentos = 0;     // (el del arranque)
	std::vector<AliasDe>  m_alias;
};

} // namespace TamanoVivo

#endif // EMULATOR_SRC_LOCAL_TAMANO_VIVO_H_
