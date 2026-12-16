#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEPARCELA_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEPARCELA_H_
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Este archivo se distribuye bajo GPL-2 como el resto del repo.
// Origen: src/local/weave-parcel.h (Parcel, Strand, Range, RegisterLog), src/local/weave.cpp (NoteFreed, FreedClock,
// FreedHits: registro de liberados de 65 536), src/local/weave-turn.inc (WeaveTest con prefix_end; parte tardia con
// comparacion de registros; aplicar solo la ultima escritura de cada bloque de 64 B), src/local/weave-reader.inc
// (parcelas de hasta 128 llamadas, minimo, cortes de stretch cada 1024 draws) y el reloj de escrituras del scout.
//
// (int-weave2-c, docs §43) Weave propio, parte C: reparto en PARCELAS y EMPALME en el hilo de render. Es la INTERFAZ
// entre las tres partes:
//   A (hilo lector + salto): lee la DCB por delante del render, clasifica cada paquete (Clase), abre y cierra parcelas
//     y publica cada una (Parcela::estado = Cortada, release). En el render: salto del cursor a Hecho::fin.
//   B (worker, ruta de tabla): toma una parcela (CAS Cortada -> Tomada), lee Anillo::Reloj y Liberados::Reloj ANTES de
//     leer memoria u objetos (Resultado::Empieza), deja un Hecho por llamada con el Constructor y publica tramo a tramo.
//   C (esto, render): PruebaTramo (prefijo), ImagenEn/AplicaLog (registros), Anillo, Liberados, Contadores.
// Generico (sin tipos de Kyty): tests/WeaveParcelaSim.cpp lo usa tal cual.
//
// Reglas:
//  - Parcela: de LlamadasMin (16) a LlamadasMax (128) llamadas de tabla (draws y dispatch de tabla); con menos, el
//    render la hace entera (el coste fijo de abrir/probar/empalmar no compensa).
//  - Solo CORTAN la parcela los paquetes que nada mas puede ejecutar el render (Clase::SoloRender). Los de Clase::Hueco
//    (el render los hace en su sitio) solo parten el TRAMO.
//  - Tramo (strand): hechos seguidos de hueco a hueco, cortado ademas cada TramoDraws (1024) draws.
//  - Prueba por tramo CON PREFIJO: valido hasta el primer hecho que lee una pagina escrita por la GPU o usa un objeto
//    liberado despues de los relojes del worker. El prefijo se empalma; el hecho que falla lo hace el render; el resto
//    se intenta en turnos posteriores (EMPALME TARDIO) con una prueba NUEVA desde ese punto y los registros comparados.
//  - Espera del render a un tramo aun no publicado: como mucho EsperaNs (20 us), una vez por tramo.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace Libs::Graphics::Mt::Weave {

inline constexpr uint32_t LlamadasMax       = 128;
inline constexpr uint32_t LlamadasMin       = 16;
inline constexpr uint32_t TramoDraws        = 1024;
inline constexpr uint64_t EsperaNs          = 20000;
inline constexpr uint32_t AnilloEntradas    = 16384; // escrituras de la GPU (potencia de 2)
inline constexpr uint32_t LiberadosEntradas = 65536; // objetos liberados (potencia de 2)
inline constexpr uint32_t Ninguno           = UINT32_MAX;

// ---- Clases de paquete (A) ----
enum class Clase : uint8_t {
	Llamada,    // draw o dispatch de la ruta de tabla: la hace el worker (cuenta para LlamadasMax)
	Estado,     // registros (0x63/0x64/0x9f incluidos: su tabla es una LECTURA del hecho siguiente)
	Accion,     // orden con efecto en la GPU que el worker graba en su sitio; sus escrituras van al Anillo al empalmar
	Espera,     // WAIT_REG_MEM (0x3c): el worker la anota en el hecho siguiente; el render la evalua AL EMPALMAR, en orden
	            // (una lectura): cumplida, sigue; si no, el prefijo acaba en ese hecho y el render lo hace (y espera) el
	Hueco,      // el render lo hace en su sitio: parte el tramo, NO la parcela
	SoloRender, // corta la parcela
};
[[nodiscard]] constexpr bool CortaParcela(Clase c) noexcept { return c == Clase::SoloRender; }
[[nodiscard]] constexpr bool CortaTramo(Clase c) noexcept { return c == Clase::Hueco || c == Clase::SoloRender; }

// Por que acaba un tramo. Memoria = el hecho lee algo que escribe un hecho anterior de la misma parcela aun no ejecutado
// (hueco de memoria GPU: el criterio de la parte C no lo cuenta).
enum class Motivo : uint8_t { Paquete, Memoria, Objeto, Otro, Tope, Fin, N };
inline constexpr const char* NombreMotivo[] = {"paquete", "memoria-gpu", "objeto", "otro", "tope-1024", "fin-parcela"};

// ---- Almacen de solo anadir con direcciones estables (B escribe; C lee lo ya publicado) ----
template <typename T, uint32_t BitsTrozo = 12, uint32_t Trozos = 256>
class Pila {
public:
	static constexpr uint32_t TamTrozo = 1u << BitsTrozo;
	void                      Vacia() noexcept { m_n = 0; }
	[[nodiscard]] uint32_t    Tam() const noexcept { return m_n; }
	[[nodiscard]] bool        Mete(const T& v) {
		const uint32_t t = m_n >> BitsTrozo;
		if (t >= Trozos) return false;
		if (!m_t[t]) m_t[t] = std::make_unique<T[]>(TamTrozo);
		m_t[t][m_n & (TamTrozo - 1)] = v;
		++m_n;
		return true;
	}
	[[nodiscard]] const T& operator[](uint32_t i) const noexcept { return m_t[i >> BitsTrozo][i & (TamTrozo - 1)]; }

private:
	std::array<std::unique_ptr<T[]>, Trozos> m_t;
	uint32_t                                 m_n = 0;
};

// ---- Registro con reloj (escrituras de la GPU y objetos liberados). SOLO el render escribe. ----
// El worker lee Reloj() (acquire) ANTES de leer. El render cambia el dato y DESPUES publica el reloj (release): toda
// escritura/liberacion que el worker no vio tiene reloj >= el suyo, y la prueba la encuentra.
template <uint32_t Entradas>
class Registro {
public:
	static_assert((Entradas & (Entradas - 1)) == 0);
	[[nodiscard]] uint64_t Reloj() const noexcept { return m_reloj.load(std::memory_order_acquire); }
	void                   Nota(uint64_t clave) noexcept {
		const uint64_t c = m_reloj.load(std::memory_order_relaxed);
		m_e[c & (Entradas - 1)] = clave;
		m_reloj.store(c + 1, std::memory_order_release);
	}
	// Render: claves de [desde, Reloj()); false si ya no estan (desborde).
	template <typename F>
	[[nodiscard]] bool Recorre(uint64_t desde, F&& f) const {
		const uint64_t hasta = m_reloj.load(std::memory_order_relaxed);
		if (hasta - desde > Entradas) return false;
		for (uint64_t c = desde; c < hasta; ++c) f(m_e[c & (Entradas - 1)]);
		return true;
	}

private:
	std::atomic<uint64_t>        m_reloj {0};
	std::array<uint64_t, Entradas> m_e {};
};
using Anillo    = Registro<AnilloEntradas>;    // paginas (direccion >> 12) escritas por la GPU
using Liberados = Registro<LiberadosEntradas>; // objetos (puntero o id+generacion) liberados

// ---- Lo que deja el worker (B) ----
struct Hecho {
	uint32_t seg = 0, fin = 0;         // su segmento en el flujo [seg, fin): el render salta de seg a fin
	uint32_t log_fin = 0;              // fin de sus bloques en Resultado::log
	uint32_t esc_ini = 0, esc_fin = 0; // sus escrituras de la GPU
	uint32_t esp_ini = 0, esp_fin = 0; // sus esperas (Clase::Espera) en Resultado::esperas, en orden
	bool     draw    = false;
	uint64_t salida  = 0; // B: sus comandos (rango en su secundario); en la simulacion, el resultado
};
struct Uso {
	uint64_t clave = 0;
	uint32_t hecho = 0; // hecho que la usa (indice en Resultado::hechos); un Uso por (clave, hecho)
	bool     operator<(const Uso& o) const noexcept { return clave != o.clave ? clave < o.clave : hecho < o.hecho; }
};
struct Escritura {
	uint64_t pagina = 0, valor = 0;
};
struct EsperaMem {
	uint64_t direccion = 0;
	uint32_t paquete   = 0; // su paquete en el flujo
	uint32_t dato      = 0; // lo que B necesite (referencia, mascara...)
};
struct BloqueLog {
	uint32_t bloque = 0, datos = 0;
};
struct Tramo {
	uint32_t hecho_ini = 0, hecho_fin = 0;
	uint32_t lect_ini = 0, lect_fin = 0; // ordenadas (clave, hecho), una por clave
	uint32_t obj_ini = 0, obj_fin = 0;
	uint32_t imagen = 0, log_ini = 0;
	Motivo   motivo = Motivo::Paquete;
};

template <uint32_t BytesImagen>
struct Resultado {
	static_assert(BytesImagen % 64 == 0 && BytesImagen / 64 <= 256);
	static constexpr uint32_t Bloques = BytesImagen / 64;
	using Imagen                      = std::array<uint8_t, BytesImagen>;
	struct Bytes64 {
		uint8_t b[64];
	};
	uint64_t             reloj_esc = 0, reloj_lib = 0;
	Pila<Hecho>          hechos;
	Pila<Uso>            lecturas, objetos;
	Pila<Escritura>      escrituras;
	Pila<EsperaMem>      esperas;
	Pila<BloqueLog>      log;
	Pila<Bytes64>        bytes_log;
	Pila<Imagen, 4, 512> imagenes;
	Pila<Tramo, 8, 64>   tramos;
	std::atomic<uint32_t> listos {0};      // tramos publicados (release)
	std::atomic<bool>     acabado {false}; // B no publicara mas

	void Empieza(const Anillo& a, const Liberados& l) {
		reloj_esc = a.Reloj(), reloj_lib = l.Reloj(); // ANTES de leer nada
		hechos.Vacia(), lecturas.Vacia(), objetos.Vacia(), escrituras.Vacia(), esperas.Vacia(), log.Vacia(), bytes_log.Vacia();
		imagenes.Vacia(), tramos.Vacia();
		listos.store(0, std::memory_order_relaxed);
		acabado.store(false, std::memory_order_relaxed);
	}
};

// B: arma y publica los tramos. Abre(imagen antes del segmento) / Registra(bloque cambiado) / Lee / Usa / Escribe /
// Hecho / Descarta (el hecho en curso no se hace) / CierraTramo(motivo). Todo false = sin sitio: dejar la parcela.
template <uint32_t BytesImagen>
class Constructor {
public:
	using R = Resultado<BytesImagen>;
	explicit Constructor(R& r) : m_r(r) {}
	[[nodiscard]] bool     Abierto() const noexcept { return m_abierto; }
	[[nodiscard]] uint32_t DrawsTramo() const noexcept { return m_draws; }
	bool                   Abre(const typename R::Imagen& img) {
		m_abierto = true, m_draws = 0, m_t = {};
		m_t.hecho_ini = m_r.hechos.Tam(), m_t.imagen = m_r.imagenes.Tam(), m_t.log_ini = m_r.log.Tam();
		m_lect.clear(), m_obj.clear(), m_esc_ini = Ninguno, m_esp_ini = Ninguno;
		return m_r.imagenes.Mete(img);
	}
	bool Registra(uint32_t bloque, const uint8_t* bytes64) {
		typename R::Bytes64 b;
		std::memcpy(b.b, bytes64, 64);
		const uint32_t d = m_r.bytes_log.Tam();
		return m_r.bytes_log.Mete(b) && m_r.log.Mete({bloque, d});
	}
	void Lee(uint64_t pagina) { m_lect.push_back({pagina, m_r.hechos.Tam()}); }
	void Usa(uint64_t objeto) { m_obj.push_back({objeto, m_r.hechos.Tam()}); }
	bool Escribe(uint64_t pagina, uint64_t valor) {
		if (m_esc_ini == Ninguno) m_esc_ini = m_r.escrituras.Tam();
		return m_r.escrituras.Mete({pagina, valor});
	}
	bool Espera(const EsperaMem& e) {
		if (m_esp_ini == Ninguno) m_esp_ini = m_r.esperas.Tam();
		return m_r.esperas.Mete(e);
	}
	void Descarta() {
		const uint32_t h = m_r.hechos.Tam();
		while (!m_lect.empty() && m_lect.back().hecho == h) m_lect.pop_back();
		while (!m_obj.empty() && m_obj.back().hecho == h) m_obj.pop_back();
		m_esc_ini = Ninguno, m_esp_ini = Ninguno;
	}
	bool Hecho(uint32_t seg, uint32_t fin, bool draw, uint64_t salida) {
		Weave::Hecho h;
		h.seg = seg, h.fin = fin, h.draw = draw, h.salida = salida, h.log_fin = m_r.log.Tam();
		h.esc_ini = m_esc_ini == Ninguno ? m_r.escrituras.Tam() : m_esc_ini;
		h.esc_fin = m_r.escrituras.Tam();
		h.esp_ini = m_esp_ini == Ninguno ? m_r.esperas.Tam() : m_esp_ini;
		h.esp_fin = m_r.esperas.Tam();
		m_esc_ini = Ninguno, m_esp_ini = Ninguno;
		if (draw) ++m_draws;
		return m_r.hechos.Mete(h);
	}
	bool CierraTramo(Motivo m) {
		if (!m_abierto) return true;
		m_abierto     = false;
		m_t.hecho_fin = m_r.hechos.Tam();
		if (m_t.hecho_fin == m_t.hecho_ini) return true;
		m_t.motivo = m;
		if (!Guarda(m_lect, m_r.lecturas, m_t.lect_ini, m_t.lect_fin) || !Guarda(m_obj, m_r.objetos, m_t.obj_ini, m_t.obj_fin))
			return false;
		const uint32_t n = m_r.tramos.Tam();
		if (!m_r.tramos.Mete(m_t)) return false;
		m_r.listos.store(n + 1, std::memory_order_release);
		return true;
	}

private:
	static bool Guarda(std::vector<Uso>& v, Pila<Uso>& p, uint32_t& ini, uint32_t& fin) {
		std::sort(v.begin(), v.end());
		ini = p.Tam();
		for (size_t i = 0; i < v.size(); ++i)
			if ((i == 0 || v[i].clave != v[i - 1].clave || v[i].hecho != v[i - 1].hecho) && !p.Mete(v[i])) return false;
		fin = p.Tam();
		return true;
	}
	R&               m_r;
	bool             m_abierto = false;
	uint32_t         m_draws = 0, m_esc_ini = Ninguno, m_esp_ini = Ninguno;
	Tramo            m_t;
	std::vector<Uso> m_lect, m_obj;
};

// ---- C: prueba con prefijo (prefix_end) ----
// Fin del prefijo valido desde el hecho `desde`: el primer hecho >= desde del tramo que usa algo escrito/liberado despues
// de los relojes del worker. Un valor leido antes de `desde` que siga vivo en los registros lo cubre la comparacion de
// la imagen entera en `desde` (ImagenEn). Desborde: corta en `desde`.
struct Prueba {
	uint32_t fin = 0;
	bool     desborde = false;
	uint32_t por_mem = 0, por_obj = 0;
};
template <uint32_t BytesImagen>
[[nodiscard]] Prueba PruebaTramo(const Resultado<BytesImagen>& r, const Tramo& t, uint32_t desde, const Anillo& anillo,
                                 const Liberados& lib) {
	Prueba p;
	p.fin      = t.hecho_fin;
	auto corta = [&](const Pila<Uso>& usos, uint32_t lo, uint32_t hi, uint64_t clave) -> uint32_t {
		const uint32_t fin = hi;
		while (lo < hi) {
			const uint32_t m = lo + (hi - lo) / 2;
			if (usos[m].clave < clave || (usos[m].clave == clave && usos[m].hecho < desde)) lo = m + 1; else hi = m;
		}
		if (lo == fin || usos[lo].clave != clave) return 0;
		p.fin = std::min(p.fin, usos[lo].hecho);
		return 1;
	};
	if (!anillo.Recorre(r.reloj_esc, [&](uint64_t k) { p.por_mem += corta(r.lecturas, t.lect_ini, t.lect_fin, k); }) ||
	    !lib.Recorre(r.reloj_lib, [&](uint64_t k) { p.por_obj += corta(r.objetos, t.obj_ini, t.obj_fin, k); })) {
		p.desborde = true;
		p.fin      = desde;
	}
	return p;
}

// Imagen de registros del worker justo antes del segmento del hecho h.
template <uint32_t BytesImagen>
void ImagenEn(const Resultado<BytesImagen>& r, const Tramo& t, uint32_t h, typename Resultado<BytesImagen>::Imagen& img) {
	img              = r.imagenes[t.imagen];
	const uint32_t f = h == t.hecho_ini ? t.log_ini : r.hechos[h - 1].log_fin;
	for (uint32_t i = t.log_ini; i < f; ++i) std::memcpy(img.data() + r.log[i].bloque * 64u, r.bytes_log[r.log[i].datos].b, 64);
}
// Registros del render tras los hechos [desde, hasta) (iguales en `desde`): solo la ULTIMA escritura de cada bloque.
template <uint32_t BytesImagen>
void AplicaLog(const Resultado<BytesImagen>& r, const Tramo& t, uint32_t desde, uint32_t hasta, uint8_t* regs) {
	const uint32_t i0 = desde == t.hecho_ini ? t.log_ini : r.hechos[desde - 1].log_fin;
	const uint32_t i1 = r.hechos[hasta - 1].log_fin;
	std::array<uint8_t, Resultado<BytesImagen>::Bloques> visto {};
	uint32_t quedan = Resultado<BytesImagen>::Bloques;
	for (uint32_t i = i1; i > i0 && quedan != 0; --i) {
		const auto& b = r.log[i - 1];
		if (visto[b.bloque]) continue;
		visto[b.bloque] = 1, --quedan;
		std::memcpy(regs + b.bloque * 64u, r.bytes_log[b.datos].b, 64);
	}
}

// ---- C: contadores ([mt-weave], cada 5 s) ----
struct Contadores {
	uint64_t draws = 0, draws_empalmadas = 0, partes = 0, tramos = 0;
	uint64_t prefijos = 0, draws_tras_prefijo = 0, tardios = 0, draws_tardias = 0;
	uint64_t esperas_no_cumplidas = 0, registros_distintos = 0, desbordes = 0, esperas = 0, espera_ns = 0, esperas_vanas = 0;
	uint64_t huecos[static_cast<int>(Motivo::N)] {};
	uint64_t parcelas = 0, parcelas_cortas = 0, parcelas_soltadas = 0;
	uint64_t ns_lector = 0, ns_worker = 0, ns_prueba = 0, ns_empalme = 0;
	int      Linea(char* s, size_t n) const {
        const double pd = draws ? 100.0 * double(draws_empalmadas) / double(draws) : 0.0;
        const double pp = partes ? 1.0 / double(partes) : 0.0;
        int k = std::snprintf(s, n, "[mt-weave] draws empalmadas %.1f %% (%llu de %llu), %.1f draws/parte, partes %llu, tramos %llu | huecos:",
                              pd, (unsigned long long)draws_empalmadas, (unsigned long long)draws,
                              double(draws_empalmadas) * pp, (unsigned long long)partes, (unsigned long long)tramos);
        for (int i = 0; i < static_cast<int>(Motivo::N) && k > 0 && size_t(k) < n; ++i)
            k += std::snprintf(s + k, n - k, " %s %llu", NombreMotivo[i], (unsigned long long)huecos[i]);
        if (k > 0 && size_t(k) < n)
            k += std::snprintf(s + k, n - k,
                               " | prefijos %llu (%llu draws al render), esperas 0x3c sin cumplir %llu | empalme tardio %llu partes %llu draws | registros distintos %llu,"
                               " desbordes %llu | esperas %llu (%.1f us, vanas %llu) | parcelas %llu (cortas %llu, soltadas %llu) |"
                               " ns por parte: lector %.0f worker %.0f prueba %.0f empalme %.0f",
                               (unsigned long long)prefijos, (unsigned long long)draws_tras_prefijo,
                               (unsigned long long)esperas_no_cumplidas, (unsigned long long)tardios,
                               (unsigned long long)draws_tardias, (unsigned long long)registros_distintos,
                               (unsigned long long)desbordes, (unsigned long long)esperas, double(espera_ns) / 1000.0,
                               (unsigned long long)esperas_vanas, (unsigned long long)parcelas,
                               (unsigned long long)parcelas_cortas, (unsigned long long)parcelas_soltadas,
                               double(ns_lector) * pp, double(ns_worker) * pp, double(ns_prueba) * pp, double(ns_empalme) * pp);
        return k;
	}
};

[[nodiscard]] inline uint64_t AhoraNs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// ---- Parcela: Libre -> Llenando (A) -> Cortada (A, release) -> Tomada (B, CAS) -> Hecha (B). El render la pasa una
// vez (`pasada`, B deja de trabajar); `refs` (2: render y B) la suelta quien llegue el ultimo. ----
template <uint32_t BytesImagen>
struct Parcela {
	enum Estado : uint32_t { Libre, Llenando, Cortada, Tomada, Hecha };
	std::atomic<uint32_t>                  estado {Libre};
	std::atomic<uint32_t>                  refs {0};
	std::atomic<bool>                      pasada {false};
	uint64_t                               serie = 0;
	uint32_t                               ini = 0, fin = 0; // paquetes [ini, fin) del flujo
	uint32_t                               llamadas = 0, draws = 0;
	typename Resultado<BytesImagen>::Imagen inicio {}; // registros antes de `ini` segun el lector
	Resultado<BytesImagen>                 r;
};

} // namespace Libs::Graphics::Mt::Weave

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEPARCELA_H_
