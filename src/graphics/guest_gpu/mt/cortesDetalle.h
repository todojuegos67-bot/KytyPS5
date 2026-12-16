#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_CORTESDETALLE_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_CORTESDETALLE_H_
// (int-cachet, docs §41) Desglose de los dos cortes grandes de T ("textura sin publicar" y "fallo de bufer") por su causa
// real, y "creados por T". Solo lo escribe el extractor T (mt/extractorKyty.cpp, medidas 1 de 8) con KYTY_MT=1; la serie
// lo imprime en [mt-3a]. Con KYTY_MT=0 nadie lo incluye fuera de esos dos sitios y nadie lo escribe.
#include <atomic>
#include <cstdint>

namespace Libs::Graphics::Mt::CortesDetalle {

// Textura sin publicar (desc-mt): por que T no encontro la entrada del T#.
enum Tex : uint32_t {
	TexSinEstado = 0, // desc-mt aun sin crear (la serie no ha resuelto ninguna textura por ResolveTexture)
	TexHuecoVacio,    // el hueco del T# esta vacio: la serie NUNCA resolvio ese T# por ResolveTexture (ruta de tabla)
	TexOtraClave,     // el hueco lo ocupa otro T# (colision de los 65536 huecos o T# cambiado)
	TexCarrera,       // la entrada ya esta (la serie la publico entre la busqueda y el diagnostico)
	TexNum
};
// Fallo de bufer (LookupBufferMh): la primera comprobacion que falla, en su orden.
enum Buf : uint32_t {
	BufSinIndice = 0, // indice mh sin crear
	BufRango,         // rango invalido / vacio
	BufSeccion,       // sin ranura de lector (EBR)
	BufLecturaVuelta, // lectura de vuelta pendiente sobre el rango
	BufPaginaVacia,   // ningun bufer registrado en la pagina (la serie no lo creo / no lo registro en el indice)
	BufFuera,         // el bufer de la pagina no cubre el rango (o el slot ya no vive)
	BufSucio,         // §13: escritura de la CPU sin subir (sello != epoca + 1)
	BufCarrera,       // acierta al repetir (cambio entre medias)
	BufNum
};

struct Contadores {
	std::atomic<uint64_t> tex[TexNum] {};
	std::atomic<uint64_t> buf[BufNum] {};
	std::atomic<uint64_t> creados_t {0}; // objetos de cache creados por T (0: T no crea; ver docs §41)
};
inline Contadores& C() {
	static Contadores c;
	return c;
}

inline void Anota(uint32_t tex) noexcept {
	if (tex < TexNum) C().tex[tex].fetch_add(1, std::memory_order_relaxed);
}

[[nodiscard]] inline const char* NombreTex(uint32_t k) noexcept {
	switch (k) {
		case TexSinEstado: return "desc-mt sin crear";
		case TexHuecoVacio: return "T# nunca resuelto por la serie (ruta de tabla)";
		case TexOtraClave: return "hueco con otro T#";
		case TexCarrera: return "publicado entre medias";
		default: return "?";
	}
}
[[nodiscard]] inline const char* NombreBuf(uint32_t k) noexcept {
	switch (k) {
		case BufSinIndice: return "indice mh sin crear";
		case BufRango: return "rango no valido";
		case BufSeccion: return "sin ranura EBR";
		case BufLecturaVuelta: return "lectura de vuelta pendiente";
		case BufPaginaVacia: return "pagina sin bufer registrado";
		case BufFuera: return "bufer de la pagina no cubre el rango";
		case BufSucio: return "paginas sucias de la CPU (sello 13)";
		case BufCarrera: return "acierta al repetir";
		default: return "?";
	}
}

} // namespace Libs::Graphics::Mt::CortesDetalle

#endif
