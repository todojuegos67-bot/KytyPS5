#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ENGANCHE_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ENGANCHE_H_
// (kyty-base-multihilo, paso 3) Enganche del orquestador en el hilo de render (GuestGpu::Process).
//
// KYTY_MT=0 (por defecto): `Activo()` es false; GuestGpu::Process no llama a nada de aqui (camino actual, byte a byte).
// KYTY_MT=1: cada envio se clasifica UNA vez (primer trozo) y se cuenta con su motivo. En este paso ningun envio entra al
// orquestador: el traductor Kyty no puede grabar ninguna draw con seguridad (docs/DISENO-MULTIHILO.md §13, motivo
// "imagen sin vista hasta materializar"), asi que todo sigue por el camino actual y el log [mt] dice por que.
// Sin tipos de Kyty: la simulacion lo incluye tal cual.
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/guest_gpu/mt/orquestador.h"
#include "graphics/guest_gpu/mt/fotoStats.h" // [MT-FOTO]

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace Libs::Graphics::Mt::Enganche {

// Por que un envio va por el camino actual. Indices fijos de los contadores.
enum class Camino : uint8_t {
	Orquestador = 0, // (no se da en este paso)
	DcbSinTraductor,  // DCB grafica: el traductor no puede grabar draws (ticket de imagen opaco)
	DcbConCcb,        // DCB con constant commands (CE): no particionable aun
	Acb,              // cola de computo
	Especulacion,     // KYTY_SPECULATE (modos 1/3/4) activo: su propio camino
	Tej,              // KYTY_TEJ activo
	Otro,             // flip, frontera de fotograma
	Num
};

[[nodiscard]] inline const char* Nombre(Camino c) noexcept {
	switch (c) {
		case Camino::Orquestador: return "orquestador";
		case Camino::DcbSinTraductor: return "dcb: sin materializacion sin grabar (5c)";
		case Camino::DcbConCcb: return "dcb con CE";
		case Camino::Acb: return "acb";
		case Camino::Especulacion: return "especulacion (modo 1/3/4)";
		case Camino::Tej: return "tej";
		case Camino::Otro: return "flip/frontera";
		default: return "?";
	}
}

struct Envio {
	bool     graficos   = false; // SubmissionType::Graphics
	bool     computo    = false; // SubmissionType::Compute
	uint32_t cola       = 0;     // queue_id (0 = grafica)
	bool     con_ccb    = false; // constant_commands no vacio
	uint32_t modo_spec  = 0;     // kyty_local_speculate_mode
	uint32_t modo_tej   = 0;     // Tej::Mode()
};

// Pura y determinista. Lo que no se sabe hacer seguro va por el camino actual con su motivo.
[[nodiscard]] inline Camino Clasifica(const Envio& e) noexcept {
	if (e.computo || e.cola != 0) return Camino::Acb;
	if (!e.graficos) return Camino::Otro;
	if (e.modo_spec != 0) return Camino::Especulacion;
	if (e.modo_tej != 0) return Camino::Tej;
	if (e.con_ccb) return Camino::DcbConCcb;
	return Camino::DcbSinTraductor;
}

// Estado del enganche: solo lo toca el hilo de render (sin atomicos: un hilo).
struct Estado {
	Config                                                       cfg;
	std::array<uint64_t, static_cast<size_t>(Camino::Num)>       envios {};
	std::array<uint64_t, static_cast<size_t>(Trad::Motivo::Num)> cortes {};
	uint64_t trozos = 0, descartes = 0, verificados = 0, diferencias = 0;
	uint64_t draws_orq = 0, draws_total = 0; // (draws_total: lo cuenta quien sepa; 0 = no medido)
	uint64_t render_ns = 0, render_n = 0;
	// (5c, mt/backendMt.h) draws que fueron en serie (cortes, descartes, en orden, todas con el verificador), segmentos
	// ejecutados, y el tiempo: T en los hilos traductores (suma), y en el hilo de render espera de trozos, union
	// (Ejecuta y comprobaciones) y serie (camino de siempre de las draws no compuestas).
	uint64_t draws_serie = 0, segmentos = 0, en_orden = 0;
	uint64_t t_ns = 0, espera_ns = 0, union_ns = 0, serie_ns = 0;
	// (PROHIBIDO GRABAR, fase en orden de backendMt.h, docs §24) segmentos enteros a serie ANTES de materializar: por un
	// punto que pidio grabar en la prevalidacion (y cual fue el primero), por un recurso repetido entre draws con un uso que
	// la consulta no asegura, y por una draw que termina (m.termina); prevalidaciones incoherentes (materializar grabo o
	// termino tras prevalidar sin aviso: 0 siempre).
	uint64_t prohibido_seg = 0, repetido_seg = 0, termina_seg = 0, incoherentes = 0;
	std::array<uint64_t, 8> prohibido_punto {};
	std::chrono::steady_clock::time_point ultimo = std::chrono::steady_clock::now();
	bool                                  anunciado = false;
};

[[nodiscard]] inline Estado& G() {
	static Estado s {Config::DesdeEntorno()};
	return s;
}

// Leido una vez: con KYTY_MT=0 el render no entra aqui.
[[nodiscard]] inline bool Activo() {
	static const bool on = G().cfg.activo;
	static const bool dicho = [] { // (una vez al arrancar: que modos MT ven de verdad el proceso, tal cual el entorno) // [MT-FOTO]
		const auto v = [](const char* n) { const char* x = std::getenv(n); return x != nullptr ? x : "(sin poner)"; }; // [MT-FOTO]
		std::printf("[mt-modos] KYTY_MT=%s KYTY_MT_VERIFICA=%s KYTY_MT_3A=%s KYTY_MT_BINDT=%s KYTY_CACHE_MT=%s -> multihilo %s\n", v("KYTY_MT"), // [MT-FOTO]
		            v("KYTY_MT_VERIFICA"), v("KYTY_MT_3A"), v("KYTY_MT_BINDT"), v("KYTY_CACHE_MT"), G().cfg.activo ? "ACTIVO" : "apagado"); // [MT-FOTO]
		// (16/12) KYTY_MT=1 enciende por si solo lo que leen los hilos: desc-mt y programas (CacheMt modo 1 si KYTY_CACHE_MT no // [MT-FOTO]
		// esta puesto) y el indice de buferes sin cerrojo con sus sellos §13 (BcMh::IndexOn). Solo avisa si algo lo apaga. // [MT-FOTO]
		if (G().cfg.activo) { // [MT-FOTO]
			const char* c  = std::getenv("KYTY_CACHE_MT"); // [MT-FOTO]
			const bool  ok = c == nullptr || std::atoi(c) == 1 || std::atoi(c) == 2; // [MT-FOTO]
			std::printf("[mt-modos] publicacion para los hilos T: texturas y programas (desc-mt, cache-mt) %s; indice de buferes y sellos (mh) SI\n", // [MT-FOTO]
			            ok ? "SI" : "NO"); // [MT-FOTO]
			if (!ok) std::printf("[mt-modos] AVISO: KYTY_CACHE_MT=%s la apaga: quitalo (con KYTY_MT=1 se pone solo) o todas las draws cortan en 'textura/programa sin publicar'\n", c); // [MT-FOTO]
		} // [MT-FOTO]
		std::fflush(stdout); // [MT-FOTO]
		return true; // [MT-FOTO]
	}(); // [MT-FOTO]
	(void)dicho; // [MT-FOTO]
	return on;
}

// (hilo de render) Escribe [mt] si pasaron 5 s; `forzar` para la simulacion.
inline void Log(bool forzar = false) {
	Estado&    s   = G();
	const auto now = std::chrono::steady_clock::now();
	if (!s.anunciado) {
		s.anunciado = true;
		std::printf("[mt] KYTY_MT=1 hilos=%u trozo=%u verifica=%d: paso 5c, el orquestador (mt/backendMt.h) aun no recibe "
		            "envios del juego (falta la materializacion sin grabar de DrawIndex): todo va por el camino actual\n",
		            s.cfg.hilos, s.cfg.tam_trozo, s.cfg.verifica ? 1 : 0);
	}
	const double seg = std::chrono::duration<double>(now - s.ultimo).count();
	if (!forzar && seg < 5.0) return;
	uint64_t total = 0;
	for (auto n: s.envios) total += n;
	std::printf("[mt] %.1f s: envios %llu (orquestador %llu", seg, static_cast<unsigned long long>(total),
	            static_cast<unsigned long long>(s.envios[0]));
	for (size_t i = 1; i < s.envios.size(); ++i)
		if (s.envios[i] != 0)
			std::printf(", %s %llu", Nombre(static_cast<Camino>(i)), static_cast<unsigned long long>(s.envios[i]));
	std::printf("); trozos %llu, cortes", static_cast<unsigned long long>(s.trozos));
	for (size_t i = 1; i < s.cortes.size(); ++i)
		std::printf(" %s=%llu", Trad::Nombre(static_cast<Trad::Motivo>(i)), static_cast<unsigned long long>(s.cortes[i]));
	const double pct = s.draws_total != 0 ? 100.0 * static_cast<double>(s.draws_orq) / static_cast<double>(s.draws_total) : 0.0;
	const auto ms = [&](uint64_t ns) { return seg > 0 ? static_cast<double>(ns) / 1e6 / seg : 0.0; };
	std::printf("; descartes %llu, draws en serie %llu, segmentos %llu, en orden %llu, verificados %llu, diferencias %llu; "
	            "draws por el orquestador %.1f %% (%llu de %llu); render %.2f ms/s (%.3f ms por pasada de envio grafico); "
	            "hilo de render ms/s: espera T %.2f, union %.2f, serie %.2f; T en los traductores %.2f ms/s\n",
	            static_cast<unsigned long long>(s.descartes), static_cast<unsigned long long>(s.draws_serie),
	            static_cast<unsigned long long>(s.segmentos), static_cast<unsigned long long>(s.en_orden),
	            static_cast<unsigned long long>(s.verificados), static_cast<unsigned long long>(s.diferencias), pct,
	            static_cast<unsigned long long>(s.draws_orq), static_cast<unsigned long long>(s.draws_total), ms(s.render_ns),
	            s.render_n != 0 ? static_cast<double>(s.render_ns) / 1e6 / static_cast<double>(s.render_n) : 0.0,
	            ms(s.espera_ns), ms(s.union_ns), ms(s.serie_ns), ms(s.t_ns));
	std::printf("[mt] prohibido grabar: segmentos a serie por punto %llu (barrera %llu, EndRendering %llu, subida %llu, "
	            "copia %llu, Flush %llu, limpieza %llu, otro %llu), por recurso repetido %llu, por draw que termina %llu, "
	            "incoherentes %llu\n",
	            static_cast<unsigned long long>(s.prohibido_seg), static_cast<unsigned long long>(s.prohibido_punto[0]),
	            static_cast<unsigned long long>(s.prohibido_punto[1]), static_cast<unsigned long long>(s.prohibido_punto[2]),
	            static_cast<unsigned long long>(s.prohibido_punto[3]), static_cast<unsigned long long>(s.prohibido_punto[4]),
	            static_cast<unsigned long long>(s.prohibido_punto[5]), static_cast<unsigned long long>(s.prohibido_punto[6]),
	            static_cast<unsigned long long>(s.repetido_seg), static_cast<unsigned long long>(s.termina_seg),
	            static_cast<unsigned long long>(s.incoherentes));
	Foto::Log(seg, s.cfg.verifica); // (paso 6b: la foto de estado por draw) // [MT-FOTO]
	std::fflush(stdout);
	s.envios = {};
	s.cortes = {};
	s.trozos = s.descartes = s.verificados = s.diferencias = s.draws_orq = s.draws_total = 0;
	s.render_ns = s.render_n = 0;
	s.draws_serie = s.segmentos = s.en_orden = s.t_ns = s.espera_ns = s.union_ns = s.serie_ns = 0;
	s.prohibido_seg = s.repetido_seg = s.termina_seg = s.incoherentes = 0;
	s.prohibido_punto = {};
	s.ultimo                 = now;
}

// (hilo de render, primer trozo de un envio) Cuenta el envio. Devuelve si va por el orquestador (en este paso: nunca).
[[nodiscard]] inline bool Nota(const Envio& e) {
	const Camino c = Clasifica(e);
	++G().envios[static_cast<size_t>(c)];
	return c == Camino::Orquestador;
}

// (hilo de render) Mide el tiempo de cada trozo de un envio grafico de la cola 0 (todo GuestGpu::Process).
class Tiempo {
public:
	explicit Tiempo(bool medir): m_on(medir) {
		if (m_on) m_t0 = std::chrono::steady_clock::now();
	}
	~Tiempo() {
		if (!m_on) return;
		G().render_ns += static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - m_t0).count());
		++G().render_n;
		Log();
	}
	Tiempo(const Tiempo&)            = delete;
	Tiempo& operator=(const Tiempo&) = delete;

private:
	bool                                  m_on;
	std::chrono::steady_clock::time_point m_t0 {};
};

} // namespace Libs::Graphics::Mt::Enganche

#endif
