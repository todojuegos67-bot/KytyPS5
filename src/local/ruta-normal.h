#ifndef EMULATOR_SRC_LOCAL_RUTA_NORMAL_H_
#define EMULATOR_SRC_LOCAL_RUTA_NORMAL_H_

// KYTY_RUTA_NORMAL (render-22b): linea [ruta-normal] cada 10 s con lo que no va por tabla: cuantos dibujos y despachos por
// fotograma llegan a la ruta normal, por motivo, y lo que cuestan. Es solo medida: no cambia nada de lo que se dibuja.
//
// En el hilo de render: una suma relajada por dibujo o despacho normal (un solo escritor: sin instruccion con bloqueo) y,
// uno de cada Paso, dos lecturas del reloj. Ni memoria ni texto ni cerrojos: la linea la escribe el hilo de las lineas [ram]
// (ds-metricas.h). El coste de un motivo es la media de sus muestras por su cuenta; las muestras de mas de LargaNs (una
// compilacion, una espera) se dicen aparte y no se multiplican.
// KYTY_RUTA_NORMAL: 1 (por defecto) la linea; 0 ni cuentas ni linea.

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "live-counters.h"

namespace RutaNormal {

enum Motivo : uint32_t {
	DibujoIndices,   // un dibujo con indices que la tabla no hizo
	DibujoSinIndices, // ... sin ellos
	DibujoGpu,       // ... con los argumentos escritos por la GPU
	DespachoRechazado, // un despacho cuyo programa o tablas no van por tabla
	DespachoNuevo,   // ... visto por primera vez, o sin nada aprendido aun
	DespachoCopia,   // la copia lineal (por su atajo o por su programa)
	DespachoMetadatos, // un borrado de metadatos consumido
	DespachoBorrado, // un borrado de imagen consumido
	DespachoSaltado, // sin grupos, o sus tablas no se evaluaron
	Motivos
};
constexpr const char* Nombre[Motivos] = {"dibujos con indices", "dibujos sin indices", "dibujos con argumentos de la GPU",
                                         "despachos sin tabla", "despachos nuevos", "copias lineales", "borrados de metadatos",
                                         "borrados de imagen", "despachos saltados"};

constexpr uint32_t Paso    = 61; // (primo: no cae siempre en el mismo despacho del fotograma)
constexpr uint64_t LargaNs = 1'000'000;

constexpr bool EncendidoCon(const char* valor) { return valor == nullptr || valor[0] == '\0' || (valor[0] == '1' && valor[1] == '\0'); }
inline bool Encendido() {
	static const bool on = EncendidoCon(std::getenv("KYTY_RUTA_NORMAL"));
	return on;
}

struct Cuenta {
	std::atomic<uint64_t> veces {0}, muestras {0}, ns {0}, largas {0}, ns_largas {0};
};
inline std::array<Cuenta, Motivos> g_cuentas; // (las escribe solo el hilo de render)
inline uint32_t                    g_para_muestra = Paso; // (solo el hilo de render)

inline void Suma(std::atomic<uint64_t>& a, uint64_t n) {
	a.store(a.load(std::memory_order_relaxed) + n, std::memory_order_relaxed);
}

inline void Apunta(Motivo motivo, bool muestra, uint64_t ns) {
	auto& c = g_cuentas[motivo];
	Suma(c.veces, 1);
	if (!muestra) return;
	if (ns > LargaNs) return Suma(c.largas, 1), Suma(c.ns_largas, ns);
	Suma(c.muestras, 1);
	Suma(c.ns, ns);
}

// Un dibujo o despacho normal, desde aqui hasta el final del bloque. `cuenta`: este hilo es el de render.
class Medida {
public:
	Medida(bool cuenta, Motivo motivo): m_motivo(motivo), m_cuenta(cuenta && Encendido()) {
		if (!m_cuenta || --g_para_muestra != 0) return;
		g_para_muestra = Paso;
		m_muestra      = true;
		m_desde        = std::chrono::steady_clock::now();
	}
	~Medida() {
		if (!m_cuenta) return;
		Apunta(m_motivo, m_muestra,
		       m_muestra ? static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - m_desde).count()) : 0);
	}
	void Es(Motivo motivo) { m_motivo = motivo; }
	Medida(const Medida&)            = delete;
	Medida& operator=(const Medida&) = delete;

private:
	std::chrono::steady_clock::time_point m_desde;
	Motivo                                m_motivo;
	bool                                  m_cuenta, m_muestra = false;
};

// Por que la tabla dejo dibujos a la ruta normal: contadores que ya existian (LiveCounters).
constexpr struct { LiveCounters::Id id; const char* nombre; } Porque[] = {
    {LiveCounters::TableNoSet, "sin conjunto"},
    {LiveCounters::TableRefusedSets, "conjunto rechazado"},
    {LiveCounters::TableDrawNative, "otra causa"},
    {LiveCounters::WeaveIndirectRefused, "indirectos rechazados"},
    {LiveCounters::WeaveIndirectCpu, "indirectos con argumentos de CPU"},
};

struct Foto {
	std::array<uint64_t, std::size(Porque)>      porque {};
	std::array<std::array<uint64_t, 5>, Motivos> v {};
	uint64_t                                     fotogramas = 0;
};
inline Foto Mira(uint64_t fotogramas) {
	Foto f;
	f.fotogramas = fotogramas;
	for (uint32_t i = 0; i < Motivos; ++i) {
		const auto& c = g_cuentas[i];
		f.v[i] = {c.veces.load(std::memory_order_relaxed), c.muestras.load(std::memory_order_relaxed), c.ns.load(std::memory_order_relaxed),
		          c.largas.load(std::memory_order_relaxed), c.ns_largas.load(std::memory_order_relaxed)};
	}
	for (size_t i = 0; i < f.porque.size(); ++i) f.porque[i] = LiveCounters::Value(Porque[i].id);
	return f;
}

// La linea de lo hecho entre dos fotos ("" si no hubo fotogramas o nada fue por la ruta normal).
inline std::string Linea(const Foto& antes, const Foto& ahora) {
	const uint64_t n = ahora.fotogramas - antes.fotogramas;
	if (ahora.fotogramas <= antes.fotogramas) return {};
	const double f     = static_cast<double>(n);
	double       total = 0.0, largas = 0.0;
	uint64_t     cuantas = 0;
	std::string  partes;
	char         texto[160];
	for (uint32_t i = 0; i < Motivos; ++i) {
		std::array<uint64_t, 5> d;
		for (size_t k = 0; k < d.size(); ++k) d[k] = ahora.v[i][k] - antes.v[i][k];
		if (d[0] == 0) continue;
		const double veces = static_cast<double>(d[0]);
		if (d[1] != 0) {
			const double ms = static_cast<double>(d[2]) / static_cast<double>(d[1]) * veces / f / 1e6;
			total += ms;
			std::snprintf(texto, sizeof(texto), "; %s %.1f (%.3f ms)", Nombre[i], veces / f, ms);
		} else {
			std::snprintf(texto, sizeof(texto), "; %s %.1f (sin muestras)", Nombre[i], veces / f);
		}
		partes += texto;
		cuantas += d[3];
		largas += static_cast<double>(d[4]) / 1e6;
	}
	if (partes.empty()) return {};
	std::snprintf(texto, sizeof(texto), "[ruta-normal] por fotograma (%llu): ~%.3f ms del hilo de render", static_cast<unsigned long long>(n), total);
	std::string linea = texto + partes;
	if (cuantas != 0) {
		std::snprintf(texto, sizeof(texto), "; muestras de mas de 1 ms, aparte: %llu (%.1f ms)", static_cast<unsigned long long>(cuantas), largas);
		linea += texto;
	}
	bool primero = true;
	for (size_t i = 0; i < ahora.porque.size(); ++i) {
		const uint64_t d = ahora.porque[i] - antes.porque[i];
		if (d == 0) continue;
		std::snprintf(texto, sizeof(texto), "%s%s %.1f", primero ? " | la tabla los dejo: " : ", ", Porque[i].nombre, static_cast<double>(d) / f);
		linea += texto;
		primero = false;
	}
	return linea;
}

// Cada 10 s, desde el hilo de las lineas [ram]. `fotogramas`: los del juego hasta ahora.
inline void Informe(uint64_t fotogramas) {
	if (!Encendido()) return;
	static Foto antes;
	const auto  ahora = Mira(fotogramas);
	const auto  linea = Linea(antes, ahora);
	antes             = ahora;
	if (!linea.empty()) std::printf("%s\n", linea.c_str());
}

} // namespace RutaNormal

#endif
