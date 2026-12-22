// (ram-duenos, 12-21) De quien es la RAM del juego segun las caches del emulador: la linea [ram-desglose] "por dueno".
//
// Por que: la cifra "con acceso de GPU" de [ram-desglose] solo mira los bits de proteccion del mapeo (PROT_GPU_READ /
// PROT_GPU_WRITE), y el juego mapea asi casi toda su memoria directa (log 20261221-193814-207: 6547 de 6637 MiB): no
// dice cuanto vive ADEMAS en la grafica. Lo que si lo dice es lo que las caches del emulador tienen subido: cada imagen
// registrada de la cache de texturas y cada bufer de la cache de buferes cubre un rango de la memoria del juego cuyos
// bytes estan tambien en la VRAM (dos copias). Aqui se guarda una foto de esos rangos, por clase.
//
// Coste: el hilo de la GPU publica la foto cada 10 s (las imagenes, en el recorrido que ya hace la linea [vram-cache];
// los buferes, un recorrido de su tabla en su recolector): un vector de rangos, sin leer memoria del juego. El hilo de
// [ram-desglose] la copia y clasifica sus muestras. Solo con KYTY_RAM_DESGLOSE=1.
#ifndef EMULATOR_SRC_LOCAL_RAM_DUENOS_H_
#define EMULATOR_SRC_LOCAL_RAM_DUENOS_H_

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <utility>
#include <vector>

namespace RamDuenos {

// Por orden de prioridad (una muestra con varios duenos cuenta en el primero): lo que la GPU escribe antes que lo que
// solo muestrea, y las imagenes antes que los buferes.
enum Dueno : uint8_t {
	RenderTarget = 0, // objetivos de color (y video-out)
	Profundidad,      // profundidad / mapas de sombras
	Storage,          // imagenes que escribe un compute
	ArrayJuego,       // arrays de texturas del juego (pools de 1024x1024, etc.)
	TexComprimida,    // texturas BC muestreadas
	TexSinComprimir,  // texturas sin comprimir muestreadas
	Bufer,            // buferes del juego en la cache de buferes (mallas, indices, constantes, lo que lee un shader)
	Duenos
};
inline const char* Nombre(int d) {
	static const char* n[Duenos] = {"render targets", "profundidad",          "storage (compute)", "arrays del juego",
	                                "texturas BC",    "texturas sin comprimir", "buferes (mallas...)"};
	return d >= 0 && d < Duenos ? n[d] : "?";
}

// La zona de direcciones donde el motor pone la memoria que en la PS5 es de video (VirtualMemoryGPU: texturas del
// streaming, arrays; Ghidra 01.007.000, 0x8fe750 / 0x901030, como en tex-nativa.h del fork antiguo).
constexpr uint64_t ZonaVideoB = 0x1000000000ull, ZonaVideoE = 0x1400000000ull;
inline bool EnZonaVideo(uint64_t dir) {
	return dir >= ZonaVideoB && dir < ZonaVideoE;
}

struct Rango {
	uint64_t b = 0, e = 0;
	uint8_t  d = 0;
};

constexpr uint64_t Granulo = uint64_t {64} << 10u; // el paso de las muestras de [ram-desglose]

inline bool Encendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM_DESGLOSE");
		return v != nullptr && v[0] == '1'; // (mem-22: como RamDesglose::Encendido, apagado sin poner)
	}();
	return on;
}

struct Foto {
	std::mutex         mutex;
	std::vector<Rango> imagenes, buferes;
	uint64_t           imagenes_n = 0, buferes_n = 0; // fotos publicadas (0: aun ninguna)
};
inline Foto& F() {
	static auto* f = new Foto; // (nunca se destruye)
	return *f;
}

// (Hilo de la GPU) La foto nueva sustituye a la anterior.
inline void PublicarImagenes(std::vector<Rango>& rangos) {
	auto&           f = F();
	std::lock_guard lock(f.mutex);
	f.imagenes.swap(rangos);
	f.imagenes_n++;
}
inline void PublicarBuferes(std::vector<Rango>& rangos) {
	auto&           f = F();
	std::lock_guard lock(f.mutex);
	f.buferes.swap(rangos);
	f.buferes_n++;
}

// Un granulo de 64 KiB y la mascara de sus duenos (bit = Dueno).
struct Celda {
	uint64_t g = 0;
	uint8_t  m = 0;
};

// (Hilo de [ram]) La foto como celdas ordenadas por granulo, una por granulo. False: aun no hay foto de imagenes.
inline bool Celdas(std::vector<Celda>& celdas, uint64_t* imagenes_n = nullptr, uint64_t* buferes_n = nullptr) {
	celdas.clear();
	static std::vector<Rango> copia;
	copia.clear();
	uint64_t ni = 0, nb = 0;
	{
		auto&           f = F();
		std::lock_guard lock(f.mutex);
		copia.insert(copia.end(), f.imagenes.begin(), f.imagenes.end());
		copia.insert(copia.end(), f.buferes.begin(), f.buferes.end());
		ni = f.imagenes_n;
		nb = f.buferes_n;
	}
	if (imagenes_n != nullptr) *imagenes_n = ni;
	if (buferes_n != nullptr) *buferes_n = nb;
	if (ni == 0) return false;
	for (const auto& r: copia) {
		if (r.e <= r.b || r.d >= Duenos) continue;
		// (Un tope por rango: 4 GiB. Ningun recurso del juego llega; evita un bucle largo con un rango roto.)
		const uint64_t fin = std::min(r.e, r.b + (uint64_t {4} << 30u));
		for (uint64_t g = r.b / Granulo; g <= (fin - 1) / Granulo; g++) celdas.push_back({g, static_cast<uint8_t>(1u << r.d)});
	}
	std::sort(celdas.begin(), celdas.end(), [](const Celda& a, const Celda& b) { return a.g < b.g; });
	size_t n = 0;
	for (size_t i = 0; i < celdas.size(); i++) {
		if (n != 0 && celdas[n - 1].g == celdas[i].g) celdas[n - 1].m |= celdas[i].m;
		else celdas[n++] = celdas[i];
	}
	celdas.resize(n);
	return true;
}

// El dueno (el de mas prioridad) del granulo de `dir`; -1: ninguna cache lo tiene.
inline int DuenoDe(const std::vector<Celda>& celdas, uint64_t dir) {
	const uint64_t g  = dir / Granulo;
	const auto     it = std::lower_bound(celdas.begin(), celdas.end(), g, [](const Celda& c, uint64_t v) { return c.g < v; });
	if (it == celdas.end() || it->g != g) return -1;
	for (int d = 0; d < Duenos; d++)
		if ((it->m >> d) & 1u) return d;
	return -1;
}

} // namespace RamDuenos

#endif // EMULATOR_SRC_LOCAL_RAM_DUENOS_H_
