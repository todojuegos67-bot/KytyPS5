#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTASEG_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTASEG_H_
// (kyty-base-multihilo, hito 6 de 3c, docs §36) EjecutaSegmento: el hilo de render ejecuta el secundario de un segmento de
// T en la posicion de su PRIMERA draw, todo o nada. Generico (sin tipos de Kyty): lo usa graphicsRun.cpp con la politica
// Kyty y tests/EjecutaSegSim.cpp tal cual.
//
// Orden (Segmento):
//   1. Datos(d) de TODAS las draws (sin efectos): datos propios de su paquete y segmento, epoca de flips, cabecera que no
//      sea XPR/tabla ni run directo (CorteT ya las corta: esto lo asegura en la serie), epoca de retiro (TexMt::g_epoca:
//      programas, vistas y planes guardados siguen vivos e iguales) y de imagenes (ids guardados = las mismas imagenes).
//   2. Prevalida(d) de TODAS (Mt::Prohibido::Ambito; sin efectos): buferes (ObtainBuffer puro, args indirectos incluidos),
//      adjuntos (subida/limpieza pendiente, Transit con layout y acceso), texturas (Transit de CommitBindings). Los usos de
//      todas las draws pasan la regla de recursos repetidos (la de backendMt.h).
//   3. Union(): CompruebaUnion (I-a/I-b/I-c) y SeDescartaria (pase que reabre con limpieza, globales, generacion de
//      pipelines). Sin efectos salvo la promocion.
//   4. Solo si 1-3 pasan: Ejecuta(barrera_indirecta) (EjecutaEnFlujo: barrera de lectura indirecta si alguna draw la lee,
//      EndRendering, efectos en orden, el secundario, Invalidate, Resume). Si el flujo lo descarta, no se ejecuto nada.
//   Cualquier fallo ANTES de 4: el segmento entero vuelve a la serie (el llamador desmarca sus draws: la serie las graba
//   como siempre). Nunca a medias.
// Despues, la serie sigue paquete a paquete: cada draw del segmento hace en SU sitio MaterializaDraw (con los registros
// reales; no graba nada: lo probo 2, y entre dos draws de un SEGMENTO solo hay paquetes de estado: la pasada corta o parte en
// cualquier otro) y los Transit de texturas de CommitBindings (anotan, sin barrera), sin GrabaDraw, y los ganchos de
// despues de la draw (FrameGen::AfterDraw, TableStore) en su orden (ejecuta.h / MtEjecutaGanchos).
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Libs::Graphics::Mt::EjecutaSeg {

enum class Motivo : uint8_t {
	Ninguno = 0, // ejecutado entero
	NoTomado,    // el tramo no estaba Tomado / segmento no encontrado
	DatosMal,    // datos propios de otro paquete/segmento o epoca de flips cambiada
	XprRun,      // una draw con cabecera de XPR/tabla o run directo (las trata la serie)
	Retiro,      // algo retirado (programas/vistas/planes) desde que T grabo
	Imagenes,    // el conjunto de imagenes cambio (ids guardados) o una imagen ya no es la misma
	Bufer,       // un bufer pide subida/copia/barrera
	Indirecta,   // los argumentos de una indirecta piden algo
	Adjunto,     // un adjunto pide subida, limpieza o barrera
	Textura,     // una textura pide algo (Transit, subida, limpieza, adjunto de la misma draw)
	Repetidos,   // la regla de recursos repetidos entre draws del segmento
	Union,       // CompruebaUnion
	Descarte,    // SeDescartaria o el flujo descarto (pase con limpieza, globales, pipeline cambiado)
	Num
};

[[nodiscard]] inline const char* Nombre(Motivo m) noexcept {
	switch (m) {
		case Motivo::Ninguno: return "ejecutado";
		case Motivo::NoTomado: return "no tomado";
		case Motivo::DatosMal: return "datos";
		case Motivo::XprRun: return "XPR/run";
		case Motivo::Retiro: return "programa/vista retirados";
		case Motivo::Imagenes: return "imagenes cambiadas";
		case Motivo::Bufer: return "bufer";
		case Motivo::Indirecta: return "indirecta";
		case Motivo::Adjunto: return "adjunto";
		case Motivo::Textura: return "textura";
		case Motivo::Repetidos: return "repetidos";
		case Motivo::Union: return "union";
		case Motivo::Descarte: return "descarte";
		default: return "?";
	}
}

// La regla de recursos repetidos (copia literal de BackendMt::ReglaRepetidos, sin sus cabeceras de Kyty).
struct UsoDraw {
	uint64_t id;
	bool     asegurado;
	bool     adjunto;
	size_t   draw;
};
inline bool ReglaRepetidos(std::vector<UsoDraw>& usos) {
	if (usos.size() < 2) return true;
	std::sort(usos.begin(), usos.end(), [](const UsoDraw& a, const UsoDraw& b) { return a.id != b.id ? a.id < b.id : a.draw < b.draw; });
	for (size_t i = 0; i < usos.size();) {
		size_t j = i + 1;
		bool   todos = usos[i].asegurado, adj = usos[i].adjunto, dos = false;
		for (; j < usos.size() && usos[j].id == usos[i].id; ++j) {
			todos = todos && usos[j].asegurado;
			adj   = adj && usos[j].adjunto;
			dos   = dos || usos[j].draw != usos[i].draw;
		}
		if (dos && !todos && !adj) return false;
		i = j;
	}
	return true;
}

// SOLO controles de la simulacion (errores metidos a proposito). En el emulador todo false.
struct Controles {
	bool sin_prevalidar        = false; // ejecuta sin los pasos 1-3
	bool solo_primera          = false; // prevalida solo la primera draw
	bool a_medias              = false; // si falla la draw k, ejecuta igual (el llamador devuelve solo desde k)
	bool sin_retiro            = false; // no mira la epoca de retiro (programa cambiado sin comprobar)
	bool sin_barrera_indirecta = false; // no pide la barrera de lectura indirecta
	bool sin_xpr               = false; // no mira la cabecera XPR/run en la serie
};

// Politica P:
//   size_t Draws() const;
//   Motivo Datos(size_t d, bool mira_retiro, bool mira_xpr);          // sin efectos
//   Motivo Prevalida(size_t d, std::vector<UsoDraw>& usos, bool& indirecta); // sin efectos (Prohibido::Ambito dentro)
//   Motivo Union();                                                   // sin efectos salvo la promocion
//   bool   Ejecuta(bool barrera_indirecta);                           // false: el flujo lo descarto (nada ejecutado)
// Resultado: Ninguno = ejecutado entero; si no, nada ejecutado y el motivo. `fallo`: draw que fallo (o Draws()).
template <class P>
[[nodiscard]] Motivo Segmento(P& p, std::vector<UsoDraw>& usos, size_t& fallo, const Controles& c = {}) {
	usos.clear();
	const size_t n   = p.Draws();
	bool         ind = false;
	fallo            = n;
	Motivo primero   = Motivo::Ninguno;
	if (!c.sin_prevalidar) {
		const size_t hasta = c.solo_primera ? std::min<size_t>(n, 1) : n;
		for (size_t d = 0; d < hasta && primero == Motivo::Ninguno; ++d)
			if (const Motivo m = p.Datos(d, !c.sin_retiro, !c.sin_xpr); m != Motivo::Ninguno) primero = m, fallo = d;
		for (size_t d = 0; d < hasta && primero == Motivo::Ninguno; ++d)
			if (const Motivo m = p.Prevalida(d, usos, ind); m != Motivo::Ninguno) primero = m, fallo = d;
		if (primero == Motivo::Ninguno && !ReglaRepetidos(usos)) primero = Motivo::Repetidos, fallo = 0;
		if (primero == Motivo::Ninguno) primero = p.Union();
		if (primero != Motivo::Ninguno && !c.a_medias) return primero;
	}
	if (!p.Ejecuta(ind && !c.sin_barrera_indirecta)) return Motivo::Descarte;
	return primero; // (a_medias: ejecuto aunque fallo: el control lo detecta)
}

// ----------------------------------------------------------------------------------------- verificador (firma)
// Resumen normalizado de lo que la draw liga, en 4 partes; T lo calcula con su DrawT al grabar y la serie con lo que deja
// MaterializaDraw (las mismas piezas reales) en su sitio. Distinta = DIFERENCIA (la primera se informa con su parte).
enum Parte : uint32_t { Pipeline = 0, Vertices = 1, Indices = 2, Pase = 3, NumPartes = 4 };
[[nodiscard]] inline const char* NombreParte(uint32_t p) noexcept {
	return p == Pipeline ? "pipeline" : p == Vertices ? "vertices" : p == Indices ? "indices" : p == Pase ? "pase" : "?";
}
inline void Mezcla(uint64_t& h, uint64_t v) noexcept {
	h ^= v + 0x9e3779b97f4a7c15ull + (h << 6u) + (h >> 2u);
	h *= 0xff51afd7ed558ccdull;
	h ^= h >> 33u;
}
// -1: iguales; si no, la primera parte distinta.
[[nodiscard]] inline int Compara(const std::array<uint64_t, 4>& t, const std::array<uint64_t, 4>& s) noexcept {
	for (uint32_t i = 0; i < NumPartes; ++i)
		if (t[i] != s[i]) return static_cast<int>(i);
	return -1;
}

} // namespace Libs::Graphics::Mt::EjecutaSeg

#endif
