// (ram-margen, 12-21) Margen de RAM para Windows: las decisiones, sin llamadas al sistema (se simulan en
// tests/ram_margen_test.cpp con miles de PCs al azar y errores metidos a proposito).
//
// Por que: log 20261221-021153-372 (PC de 64 GB con 16 GB simulados). El lastre de la simulacion (47,5 GB con VirtualLock)
// mas el minimo duro del working set del emulador (KYTY_RESIDENT_MB=8192, QUOTA_LIMITS_HARDWS_MIN_ENABLE) dejaban 55,6 GB
// que Windows no podia tocar: a Windows y a todos los demas programas (13,6 GB antes de abrir el juego) les quedaban
// 8,1 GB, "disponible 0.0-0.8 GB" toda la partida, y al viajar al Nexo el PC se reinicio. El lastre solo miraba la RAM
// libre al llenarse; despues no devolvia nada.
//
// Dos reglas:
//  1. Lastre (solo con KYTY_SIMULATE_RAM_MB): si la RAM disponible del PC baja de `bajo`, suelta bloques hasta dejar
//     `alto` (lo "cedido" se dice en el log: es lo que le faltaria a ese PC real con estos programas abiertos). Vuelve a
//     crecer cuando sobra, nunca antes de `pausa` muestras desde la ultima cesion, y sin dejar menos de `reserva`.
//  2. Minimo duro (cualquier PC con KYTY_RESIDENT_MB): si la RAM disponible sigue bajo `min_bajo` durante `min_n`
//     muestras seguidas, el minimo pasa a blando (Windows puede recortar al emulador como a cualquier programa, en vez de
//     quedarse sin memoria el sistema entero); vuelve a duro tras `min_m` muestras seguidas por encima de `min_alto`.
// KYTY_RAM_SEGURA=0: nada de esto (como antes); 1, 2 y 4 se suman para dejar solo una parte (ver Encendido).
#ifndef EMULATOR_SRC_LOCAL_RAM_MARGEN_H_
#define EMULATOR_SRC_LOCAL_RAM_MARGEN_H_

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace RamMargen {

constexpr uint64_t MiB = uint64_t {1} << 20u;

// KYTY_RAM_SEGURA: por defecto todo encendido (7); 0: nada, como antes. Es una suma, para poder apagar una sola parte:
// 1 guardas de lectura segun la RAM de la sesion, 2 minimo en RAM (suelo segun la RAM de la sesion y vigia que lo
// ablanda), 4 el lastre de la simulacion cede. Cualquier otro texto: todo.
enum Parte : unsigned { Guardas = 1, Minimo = 2, Lastre = 4 };
inline bool Encendido(Parte parte) {
	static const unsigned partes = [] {
		const char* v = std::getenv("KYTY_RAM_SEGURA");
		if (v == nullptr || *v == '\0') return 7u;
		char*               fin = nullptr;
		const unsigned long n   = std::strtoul(v, &fin, 10);
		return fin != v && *fin == '\0' && n <= 7 ? static_cast<unsigned>(n) : 7u;
	}();
	return (partes & parte) != 0;
}

struct LastreCfg {
	uint64_t bloque  = 256 * MiB;  // tamano de un bloque del lastre
	uint64_t bajo    = 1024 * MiB; // por debajo de esto disponible: cede
	uint64_t alto    = 1536 * MiB; // cede hasta dejar al menos esto
	uint64_t reserva = 2048 * MiB; // crece solo si despues de crecer queda al menos esto
	uint32_t pausa   = 240;        // muestras sin crecer tras una cesion (240 x 250 ms = 60 s)
	uint32_t paso    = 8;          // bloques como mucho por paso de crecimiento
};

// Bloques que el lastre suelta ahora: 0 si hay margen; si no, los que hacen falta para llegar a `alto` (redondeo hacia
// arriba), sin pasar de los que tiene.
inline uint32_t BloquesACeder(const LastreCfg& c, uint64_t disponible, uint64_t bloques_tengo) {
	if (disponible >= c.bajo || bloques_tengo == 0) return 0;
	const uint64_t falta = c.alto - disponible;
	const uint64_t n     = (falta + c.bloque - 1) / c.bloque;
	return static_cast<uint32_t>(std::min<uint64_t>(n, bloques_tengo));
}

// Bloques que el lastre puede crecer ahora hacia su objetivo: solo los que dejan `reserva` disponible despues, a lo
// sumo `paso`, y ninguno mientras dura la pausa de la ultima cesion.
inline uint32_t BloquesACrecer(const LastreCfg& c, uint64_t disponible, uint64_t bloques_tengo, uint64_t bloques_objetivo,
                               uint32_t muestras_desde_cesion) {
	if (bloques_tengo >= bloques_objetivo) return 0;
	if (muestras_desde_cesion < c.pausa) return 0;
	if (disponible < c.reserva + c.bloque) return 0;
	const uint64_t caben = (disponible - c.reserva) / c.bloque;
	return static_cast<uint32_t>(std::min<uint64_t>({caben, bloques_objetivo - bloques_tengo, c.paso}));
}

// (mem-22) El lastre se mueve a trozos. Un VirtualFree o un VirtualLock de 256 MiB (65536 paginas) tiene cogida la memoria del
// proceso todo lo que dura, y los hilos del juego que piden un cambio de proteccion esperan: tirones de 155-602 ms (log
// 20261222-001148-755, t = 168.8, 212.5 y 284.4). Ahora cada llamada es de 1 MiB como mucho (la mitad, hasta 128 KiB, si paso
// de 200 us) con una siesta de 1 ms detras; solo sin siesta si a Windows le quedan menos de 512 MiB (lo primero es que el PC
// no se quede sin memoria). El lastre inicial, al arrancar, como siempre.
struct TrozoCfg {
	uint64_t mayor = 1 * MiB, menor = MiB / 8, urgente = 512 * MiB;
	uint64_t lento_us = 200, rapido_us = 80;
};
inline uint64_t TrozoSiguiente(const TrozoCfg& c, uint64_t trozo, uint64_t us) {
	if (us > c.lento_us) return std::max(c.menor, trozo / 2);
	if (us < c.rapido_us) return std::min(c.mayor, trozo * 2);
	return trozo;
}
// Se deja de ceder en cuanto hay `alto` disponible (la cuenta de bloques es de antes de empezar), y de crecer en cuanto
// quedaria menos de `alto` (el juego pidio mientras tanto).
inline bool SigueCediendo(const LastreCfg& c, uint64_t disponible) {
	return disponible < c.alto;
}
inline bool SigueCreciendo(const LastreCfg& c, uint64_t disponible) {
	return disponible >= c.alto + 64 * MiB;
}
// El movimiento, sin Windows (tests/RamVistasTests.cpp lo mueve con un PC de mentira). El lastre son bloques de `bloque`
// bytes reservados; todos enteros menos el ultimo, que puede estar a medias: se llena y se vacia por su final. `Sistema`:
//   uint64_t Disponible(); uint64_t Reserva(); void Libera(uint64_t base); // (la reserva de un bloque, ya sin paginas)
//   bool Pon(uint64_t dir, uint64_t bytes); void Quita(uint64_t dir, uint64_t bytes); // comprometer y bloquear / al reves
//   uint64_t Us(); void Siesta(); void Cambia(uint64_t base, uint64_t tiene, int64_t dif); // la cuenta nueva
template <class Sistema>
class LastreTrozos {
public:
	LastreTrozos(Sistema& s, uint64_t bloque): m_s(s), m_bloque(bloque) {}
	void                   Entero(uint64_t base) { m_bloques.push_back({base, m_bloque}); } // (el llenado del arranque)
	[[nodiscard]] size_t   Bloques() const { return m_bloques.size(); }
	[[nodiscard]] uint64_t Lento() const { return m_lento; }
	void                   OlvidaLento() { m_lento = 0; }
	// Suelta hasta `bytes`; para antes en cuanto hay `alto` disponible. Devuelve lo soltado.
	uint64_t Suelta(uint64_t bytes) {
		uint64_t trozo = m_c.menor, hecho = 0, disponible = 0;
		for (uint32_t paso = 0; hecho < bytes && !m_bloques.empty(); paso++) {
			if (paso % 8 == 0) {
				disponible = m_s.Disponible();
				if (hecho != 0 && !SigueCediendo(m_l, disponible)) break;
			}
			auto&          b     = m_bloques.back();
			const uint64_t quita = std::min({trozo, b.tiene, bytes - hecho});
			const uint64_t t0    = m_s.Us();
			m_s.Quita(b.base + b.tiene - quita, quita);
			Tardo(&trozo, m_s.Us() - t0);
			b.tiene -= quita;
			hecho += quita;
			m_s.Cambia(b.base, b.tiene, -static_cast<int64_t>(quita));
			if (b.tiene == 0) {
				m_s.Libera(b.base);
				m_bloques.pop_back();
			}
			if (disponible >= m_c.urgente) m_s.Siesta();
		}
		return hecho;
	}
	// Crece hasta `bytes`; con `vigila`, para en cuanto quedaria poca RAM. Devuelve lo crecido.
	uint64_t Crece(uint64_t bytes, bool vigila) {
		uint64_t trozo = m_c.menor, hecho = 0;
		for (uint32_t paso = 0; hecho < bytes; paso++) {
			if (vigila && paso % 8 == 0 && !SigueCreciendo(m_l, m_s.Disponible())) break;
			if (m_bloques.empty() || m_bloques.back().tiene == m_bloque) {
				const uint64_t base = m_s.Reserva();
				if (base == 0) break;
				m_bloques.push_back({base, 0});
				m_s.Cambia(base, 0, 0);
			}
			auto&          b   = m_bloques.back();
			const uint64_t pon = std::min({trozo, m_bloque - b.tiene, bytes - hecho});
			const uint64_t t0  = m_s.Us();
			const bool     ok  = m_s.Pon(b.base + b.tiene, pon);
			Tardo(&trozo, m_s.Us() - t0);
			if (!ok) {
				if (b.tiene == 0) {
					m_s.Libera(b.base);
					m_bloques.pop_back();
				}
				break;
			}
			b.tiene += pon;
			hecho += pon;
			m_s.Cambia(b.base, b.tiene, static_cast<int64_t>(pon));
			m_s.Siesta();
		}
		return hecho;
	}

private:
	struct Bloque {
		uint64_t base = 0, tiene = 0;
	};
	void Tardo(uint64_t* trozo, uint64_t us) {
		m_lento = std::max(m_lento, us);
		*trozo  = TrozoSiguiente(m_c, *trozo, us);
	}
	Sistema&            m_s;
	uint64_t            m_bloque = 0, m_lento = 0;
	std::vector<Bloque> m_bloques;
	TrozoCfg            m_c {};
	LastreCfg           m_l {};
};

// Lo que los demas programas de ESTE PC ocupan de mas respecto a un PC de juego corriente (`otros_tipicos`: Windows y lo
// que suele haber abierto, KYTY_SIMULATE_OTROS_MB, 4096 MiB por defecto; 0: no se mira, como antes). El lastre baja eso,
// para que al juego le quede lo mismo que en el PC simulado: RAM visible - otros_tipicos. Sin esto la simulacion dependia
// de lo que hubiera abierto en el PC de pruebas: log 20261221-021153-372, 16,4 GB en uso antes de abrir el juego (mas que
// todo el PC simulado de 15,9 GB), "disponible 1.2 GB" con el emulador en 1,9 GB, y el resto de la partida paginando a los
// demas programas. `propio`: el working set del emulador en ese momento (no es de los demas).
inline uint64_t ExcesoDeOtros(uint64_t total, uint64_t disponible, uint64_t propio, uint64_t otros_tipicos) {
	if (otros_tipicos == 0) return 0;
	const uint64_t en_uso = total - std::min(total, disponible);
	const uint64_t otros  = en_uso - std::min(en_uso, propio);
	return otros > otros_tipicos ? otros - otros_tipicos : 0;
}
// (metricas, 12-21) La RAM en uso del PC simulado: la de este PC sin el lastre, y los demas programas contados como mucho
// por lo que ocuparian alli (otros_tipicos): el exceso se le quito al lastre, no es RAM de ese PC. Contarlo dejaba el panel
// clavado en 16.0 / 16 GB (log 20261221-212316-986: 65186 - 33024 - 7,5 GB libres = 24 GB "en uso").
inline uint64_t UsoSimulado(uint64_t total, uint64_t disponible, uint64_t lastre, uint64_t propio, uint64_t otros_tipicos) {
	const uint64_t en_uso = total - std::min(total, disponible + lastre);
	return en_uso - std::min(en_uso, ExcesoDeOtros(total, disponible + lastre, propio, otros_tipicos));
}
inline uint64_t OtrosTipicos() {
	static const uint64_t bytes = [] {
		const char* v = std::getenv("KYTY_SIMULATE_OTROS_MB");
		return (v != nullptr && *v != '\0' ? std::strtoull(v, nullptr, 10) : uint64_t {4096}) * MiB;
	}();
	return bytes;
}

// Los bloques del lastre por su direccion base (las metricas descuentan del proceso las regiones que son lastre). Un solo
// hilo escribe (el del lastre); cualquiera lee. Un bloque soltado deja su hueco a 0 (ninguna direccion lo iguala) y el
// siguiente apuntado lo vuelve a usar: con cesiones y crecidas la tabla no se agota. Sin ninguna cesion se comporta como
// la tabla de siempre (se llena por orden).
class TablaBloques {
public:
	static constexpr uint32_t Capacidad = 1024; // (a lo sumo 256 GiB en bloques de 256 MiB)
	bool Apunta(uint64_t base) {
		const uint32_t n = m_n.load(std::memory_order_relaxed);
		for (uint32_t k = 0; k < n; k++)
			if (m_b[k].load(std::memory_order_relaxed) == 0) {
				m_b[k].store(base, std::memory_order_release);
				return true;
			}
		if (n >= Capacidad) return false;
		m_b[n].store(base, std::memory_order_relaxed);
		m_n.store(n + 1, std::memory_order_release);
		return true;
	}
	void Quita(uint64_t base) {
		const uint32_t n = m_n.load(std::memory_order_relaxed);
		for (uint32_t k = 0; k < n; k++)
			if (m_b[k].load(std::memory_order_relaxed) == base) {
				m_b[k].store(0, std::memory_order_release);
				return;
			}
	}
	[[nodiscard]] bool Es(uint64_t base) const {
		if (base == 0) return false;
		const uint32_t n = m_n.load(std::memory_order_acquire);
		for (uint32_t k = 0; k < n; k++)
			if (m_b[k].load(std::memory_order_acquire) == base) return true;
		return false;
	}

private:
	std::atomic<uint64_t> m_b[Capacidad] {};
	std::atomic<uint32_t> m_n {0};
};

struct MinimoCfg {
	uint64_t bajo = 512 * MiB;  // disponible por debajo: cuenta para ablandar
	uint64_t alto = 2048 * MiB; // disponible por encima: cuenta para endurecer
	uint32_t n    = 8;          // muestras seguidas bajo `bajo` para ablandar (8 x 250 ms = 2 s)
	uint32_t m    = 120;        // muestras seguidas sobre `alto` para volver a duro (30 s)
};

enum class Accion : uint8_t { Nada, Ablandar, Endurecer };

// El estado del minimo duro del working set: `duro` es lo que hay puesto ahora.
struct MinimoEstado {
	bool     duro    = true;
	uint32_t bajas   = 0; // muestras seguidas bajo `bajo` (con el minimo duro)
	uint32_t altas   = 0; // muestras seguidas sobre `alto` (con el minimo blando)
	uint32_t cambios = 0;
};

inline Accion PasoMinimo(const MinimoCfg& c, MinimoEstado& e, uint64_t disponible) {
	if (e.duro) {
		e.altas = 0;
		e.bajas = disponible < c.bajo ? e.bajas + 1 : 0;
		if (e.bajas >= c.n) {
			e.duro  = false;
			e.bajas = 0;
			e.cambios++;
			return Accion::Ablandar;
		}
		return Accion::Nada;
	}
	e.bajas = 0;
	e.altas = disponible >= c.alto ? e.altas + 1 : 0;
	if (e.altas >= c.m) {
		e.duro  = true;
		e.altas = 0;
		e.cambios++;
		return Accion::Endurecer;
	}
	return Accion::Nada;
}

// El minimo en RAM que KYTY_RESIDENT_MB puede pedir en un PC de `ram` bytes: a lo sumo 2/5 de su RAM (como siempre), y con
// KYTY_RAM_SEGURA la RAM es la de la sesion (la simulada si la hay), no la del PC anfitrion: un PC de 16 GB real daba
// 6522 MiB y el simulado 8192 (2/5 de los 64 GB del anfitrion no recortaban nada).
inline uint64_t SueloResidente(uint64_t pedido, uint64_t ram) {
	return std::min<uint64_t>(pedido, ram / 5 * 2);
}

// Guardas de lectura (KYTY_READ_GUARD sin poner): encendidas con 20 GiB o menos de RAM de la sesion.
inline bool GuardasPorRam(uint64_t ram) {
	return ram != 0 && ram <= (uint64_t {20} << 30u);
}

} // namespace RamMargen

#endif // EMULATOR_SRC_LOCAL_RAM_MARGEN_H_
