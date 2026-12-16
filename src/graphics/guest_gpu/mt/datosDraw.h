#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_DATOSDRAW_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_DATOSDRAW_H_
// (kyty-base-multihilo, hito 1 de 3c, docs §34) Los datos PROPIOS de cada draw que T graba en un segmento, para la
// prevalidacion en el hilo de render (EjecutaSegmento, hito 3): rangos de bufer (V# por etapa, vertices, indices, args de
// la indirecta), los usos de imagen de la DrawT (serial, layout, rol y acceso: lo mismo que pone el PlanLayouts del
// segmento), los PreparedBindings de VS/PS y la epoca de flips leida al decidir. Antes solo existian en thread_local de
// extractorKyty.cpp (t_ultima, GrabaUltimaDeFoto) y la draw siguiente los pisaba.
// Almacen por DCB, en el hilo de la foto (unico escritor); el hilo de render solo lee la entrada de una foto PUBLICADA (la
// publicacion `publicadas` release/acquire cubre estos datos: se escriben antes). La pasada de la DCB siguiente empieza
// cuando la serie acabo la anterior (como las fotos), y solo entonces NuevaDcb reutiliza las entradas.
// Memoria acotada: Tope entradas por DCB (por encima: la draw no se graba, corta) y al empezar cada DCB se liberan las
// entradas por encima de Recorte (las capacidades grandes de una DCB grande no se quedan).
// Generico (B = PreparedBindings en el emulador; la simulacion usa el suyo).
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace Libs::Graphics::Mt::DatosDraw {

constexpr uint32_t Ninguno = UINT32_MAX;

enum class Clase : uint8_t { VsharpVs = 0, VsharpPs = 1, Vertices = 2, Indices = 3, Args = 4 };
struct Rango {
	uint64_t dir = 0, tam = 0;
	Clase    clase   = Clase::VsharpVs;
	bool     escribe = false; // (T no graba draws con escrituras de shader: siempre false hoy)
	bool     operator==(const Rango&) const = default;
};
struct Uso { // (Grabacion::UsoImagen)
	uint64_t serial = 0;
	uint32_t layout = 0;
	uint8_t  rol    = 0;
	uint64_t acceso = 0;
	bool     operator==(const Uso&) const = default;
};

struct Nada { void Limpia() {} };

// (hito 6) X: lo propio del emulador (Kyty: ids y descripciones de las imagenes de destino; la prueba: Nada).
template <class B, class X = Nada>
struct Datos {
	const uint32_t*    paquete = nullptr; // el draw de la DCB (comprobacion: la foto y sus datos son del mismo paquete)
	uint64_t           seg     = 0;       // Foto::seg
	uint64_t           epoca_flips = 0;   // (mt/flips.h) la leida al decidir; la M descarta si cambio
	std::vector<Rango> rangos;
	std::vector<Uso>   usos;
	B                  v {}, px {};
	bool               ps = false;
	// (hito 6, mt/ejecutaSeg.h) Leidas por T ANTES de buscar nada para la draw: si al ejecutar el segmento alguna cambio
	// (algo retirado con EBR: programas, vistas, planes; o el conjunto de imagenes), los punteros e ids guardados pueden no
	// valer: el segmento vuelve a la serie.
	uint64_t                epoca_retiro   = 0; // TexMt::g_epoca
	uint64_t                epoca_imagenes = 0; // TextureCache::ImageMtEpoch
	std::array<uint64_t, 4> firma {};           // (verificador) pipeline, vertices, indices, pase (Firma::Parte)
	X                       extra {};
	void Limpia() {
		paquete = nullptr, seg = 0, epoca_flips = 0, ps = false;
		rangos.clear(), usos.clear();
		epoca_retiro = epoca_imagenes = 0, firma = {};
		extra.Limpia();
	}
};

template <class D>
class Almacen {
public:
	static constexpr size_t Tope    = 8192; // entradas por DCB
	static constexpr size_t Recorte = 1024; // entradas que se conservan al empezar una DCB

	// Tabla de punteros FIJA (Tope, nunca se mueve): el lector no toca nada que el escritor cambie a la vez salvo la
	// entrada ya publicada.
	Almacen() : m_d(Tope) {}

	// Hilo de la foto. Una entrada nueva (limpia) o nullptr si la DCB ya tiene Tope (la draw no se graba).
	[[nodiscard]] D* Nueva(uint32_t& idx) {
		if (m_n >= Tope) {
			++m_sobre_tope;
			idx = Ninguno;
			return nullptr;
		}
		if (!m_d[m_n]) m_d[m_n] = std::make_unique<D>(), ++m_reservadas;
		D* d = m_d[m_n].get();
		d->Limpia();
		idx = static_cast<uint32_t>(m_n++);
		return d;
	}
	// Hilo de la foto: la ultima Nueva no se uso (la draw no se grabo).
	void Deshace(uint32_t idx) {
		if (idx != Ninguno && idx + 1u == m_n) --m_n;
	}
	// Hilo de render: la entrada de una foto PUBLICADA (escrita antes de la publicacion). No lee m_n (lo cambia el escritor).
	[[nodiscard]] const D* Lee(uint32_t idx) const { return idx < Tope ? m_d[idx].get() : nullptr; }
	// Hilo de la foto, al empezar la pasada de una DCB (nadie lee: la serie acabo la DCB anterior).
	void NuevaDcb() {
		for (size_t i = Recorte; i < Tope && m_d[i]; ++i) m_d[i].reset(), --m_reservadas;
		m_n = 0;
	}
	[[nodiscard]] size_t   Usadas() const noexcept { return m_n; }
	[[nodiscard]] size_t   Reservadas() const noexcept { return m_reservadas.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t SobreTope() const noexcept { return m_sobre_tope.load(std::memory_order_relaxed); }

private:
	std::vector<std::unique_ptr<D>> m_d; // (Tope punteros desde el principio)
	size_t                          m_n = 0;
	std::atomic<size_t>             m_reservadas {0};
	std::atomic<uint64_t>           m_sobre_tope {0};
};

} // namespace Libs::Graphics::Mt::DatosDraw

#endif
