// (ram-emulador, 12-21) La linea [ram-emulador] (cada pasada de [ram-desglose], 30 s): de quien es la RAM PRIVADA del
// emulador y del driver (lo que no es memoria del juego), y el tope de las pipelines especulativas del precalentado por
// ruta (KYTY_RUTA_TOPE).
//
// Por que (log 20261221-193814-207, 16 GB de RAM / 8 GB de VRAM simulados, build 60cdfcaa4, 133 s de sesion): proceso en
// RAM 12431 MiB = privado 5218 + compartido 7213. Del privado nadie sabia el reparto. Lo que dan el log y el codigo:
//  - Tres asignaciones privadas de ~1 GiB (0x8b70000000 1017, 0x9372000000 1016, 0x8c20000000 782 MiB): no las reserva
//    el emulador (no hay ninguna reserva de ese tamano en el codigo, ni mimalloc en el exe del port: ds-main.cpp usa el
//    monton de Windows). Son los pools del driver de la grafica (upstream, EvictIdlePipelines: "the driver's pools 0.87 ->
//    2.01 GB", ~220 KB de RAM por pipeline). En este log crecen 1913 -> 2995 MiB (+1082) entre dos lineas [ram-desglose]
//    mientras el precalentado por ruta pasa de 2570 a 5959 pipelines (+3389) y el hilo de render hace ~240: como mucho
//    0,30 MiB por pipeline (en los pools crece algo mas que pipelines).
//  - El precalentado por ruta (KYTY_RUTA=1, lo ponia PROBAR-16GB.cmd) hizo 5959 pipelines en segundo plano y el juego
//    ligo 2066 por primera vez (699 de ellas las hizo el hilo de render): al menos 4592 hechas y nunca ligadas, ~1,0-1,4
//    GB de RAM del driver. En Boletaria, 20 s despues de entrar ya habia hecho ~5000 de las 7099 del mundo: cada receta
//    ligada pide 352 vecinas (256 adelante + 96 atras) y los centros cubren enseguida todo el orden.
//  - Memoria visible por la GPU (anillos de subida y descarga de la cache de buferes): 496 MiB, sin dato de cuanto se usa.
//
// Que hace:
//  1. Anillos: cada StreamBuffer mapeado se apunta aqui (nombre, direccion, tamano); cuenta sus vueltas y su mayor
//     reserva (dos sumas en la vuelta y un maximo: nada por reserva). La linea dice de cada uno cuanto esta en RAM y cuantas
//     vueltas dio: un anillo que no da una vuelta en minutos sobra en su mayor parte.
//  2. Ruta: contadores exactos de las pipelines que hizo la ruta (hechas, ligadas por primera vez, sin ligar vivas) y el
//     tope KYTY_RUTA_TOPE (por defecto 1536; 0 = como antes): con mas sin ligar que el tope + 256, las mas antiguas
//     salen por el mismo camino que ya usa upstream para las pipelines sin uso (EvictIdlePipelines: destruye el handle,
//     conserva como rehacerla; si un draw la liga despues se rehace del almacen estatico, como en un PC de 16 GB sin
//     ruta). Solo las que NUNCA se ligaron y tienen 20 s o mas. Si una de cada cuatro expulsadas vuelve, el tope se
//     apaga solo para el resto de la sesion. Y mientras hay mas sin ligar que el tope + 256 la ruta no pide lotes
//     especulativos nuevos (RutaLoop; el lote de entrada de cada mundo, lo que se ligo al llegar, se hace siempre): asi
//     el pico tras cargar un mundo (cuando menos RAM queda) tambien baja, no solo lo que queda despues.
//  3. Otros duenos que el emulador conoce (caches de pipelines del driver cargadas, grabacion de la ruta...): un numero
//     cada uno, puesto por su dueno cuando cambia.
// Nada de esto toca texturas, weave ni frame generation. KYTY_RAM_EMULADOR=0 quita la linea (los contadores siguen: son
// sumas relajadas en caminos frios).
#ifndef EMULATOR_SRC_LOCAL_RAM_EMULADOR_H_
#define EMULATOR_SRC_LOCAL_RAM_EMULADOR_H_

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace RamEmulador {

inline bool Encendido() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RAM_EMULADOR");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}

// ---------------------------------------------------------------------------------------------------------------------
// 1. Anillos visibles por la GPU (StreamBuffer mapeados).
constexpr size_t MaxAnillos = 64;
struct Anillo {
	std::atomic<uint64_t> base {0}, bytes {0}; // bytes 0: sin publicar o retirado
	std::atomic<uint64_t> vueltas {0}, mayor {0};
	bool                  video = false; // (mem-22) memoria de video visible por la CPU: no es RAM
	char                  nombre[24] {};
};
struct Anillos {
	std::array<Anillo, MaxAnillos> a {};
	std::atomic<uint32_t>          n {0};
};
inline Anillos& TablaAnillos() {
	static Anillos* const t = new Anillos(); // (nunca destruida: el hilo de las lineas puede leerla al salir)
	return *t;
}
// Devuelve su indice, o -1 (tabla llena, o nada mapeado). `bytes` se publica lo ultimo.
inline int RegistraAnillo(const char* nombre, const void* base, uint64_t bytes, bool video = false) {
	if (base == nullptr || bytes == 0) return -1;
	auto&          t  = TablaAnillos();
	const uint32_t id = t.n.fetch_add(1, std::memory_order_relaxed);
	if (id >= MaxAnillos) {
		t.n.store(MaxAnillos, std::memory_order_relaxed);
		return -1;
	}
	auto& a = t.a[id];
	std::strncpy(a.nombre, nombre != nullptr ? nombre : "?", sizeof(a.nombre) - 1);
	a.video = video;
	a.base.store(reinterpret_cast<uint64_t>(base), std::memory_order_relaxed);
	a.bytes.store(bytes, std::memory_order_release);
	return static_cast<int>(id);
}
inline void QuitaAnillo(int id) {
	if (id >= 0 && static_cast<size_t>(id) < MaxAnillos) TablaAnillos().a[static_cast<size_t>(id)].bytes.store(0, std::memory_order_release);
}
// (El hilo que usa el anillo; una vuelta es rara: cada cientos o miles de reservas.)
inline void VueltaAnillo(int id) {
	if (id >= 0) TablaAnillos().a[static_cast<size_t>(id)].vueltas.fetch_add(1, std::memory_order_relaxed);
}
// (Un solo escritor por anillo: carga y guarda relajadas, sin prefijo lock.)
inline void ReservaAnillo(int id, uint64_t size) {
	if (id < 0) return;
	auto& mayor = TablaAnillos().a[static_cast<size_t>(id)].mayor;
	if (size > mayor.load(std::memory_order_relaxed)) mayor.store(size, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------------------------------------------------
// 2. Pipelines especulativas del precalentado por ruta.
struct Ruta {
	std::atomic<int64_t>  vivas {0};                // hechas por la ruta (del almacen estatico), con handle y nunca ligadas
	std::atomic<uint64_t> hechas {0}, ligadas {0};  // hechas por la ruta (en total) y ligadas por primera vez despues
	std::atomic<uint64_t> fuera {0}, rehechas {0};  // expulsadas por el tope, y de esas las que un draw ligo despues
	std::atomic<uint64_t> fuera_otros {0};          // sin ligar que se llevo otro barrido (mundo dejado, VRAM)
	std::atomic<uint64_t> aplazados {0};            // lotes especulativos que la ruta no pidio por estar sobre el tope
	std::atomic<uint64_t> sin_rehacer {0};          // hechas por la ruta sin como rehacerse (no del almacen): fuera del tope
	std::atomic<uint32_t> apagado {0};              // el tope se apago solo (vuelven demasiadas)
};
inline Ruta& R() {
	static Ruta* const r = new Ruta();
	return *r;
}
constexpr uint32_t RutaMargen     = 256; // se barre al pasar del tope en esto (no en cada pipeline de mas)
constexpr uint64_t RutaMinMuestra = 256; // expulsadas antes de juzgar cuantas vuelven
// KYTY_RUTA_TOPE=<n>: cuantas pipelines hechas por la ruta y nunca ligadas se dejan vivas (0 = sin tope, como antes).
// Por defecto 1536: cuatro vecindarios de 352 (lo que la ruta pide alrededor de una receta) y unas ~340-460 MiB de RAM
// del driver (0,22-0,30 MiB cada una) en vez de los ~1,0-1,4 GB del log.
inline uint32_t RutaTope() {
	static const uint32_t tope = [] {
		const char* v = std::getenv("KYTY_RUTA_TOPE");
		if (v == nullptr || *v == '\0') return 1536u;
		char*               fin = nullptr;
		const unsigned long n   = std::strtoul(v, &fin, 10);
		return fin == v || *fin != '\0' || n > 1000000ul ? 1536u : static_cast<uint32_t>(n);
	}();
	return tope;
}
// Toca barrer: hay tope, no se apago y las vivas sin ligar lo pasan en el margen.
inline bool RutaToca(int64_t vivas, uint32_t tope, bool apagado) {
	return tope != 0 && !apagado && vivas > static_cast<int64_t>(tope) + static_cast<int64_t>(RutaMargen);
}
// Vuelven demasiadas: con RutaMinMuestra expulsadas o mas, una de cada cuatro o mas se rehizo.
inline bool RutaVuelven(uint64_t fuera, uint64_t rehechas) {
	return fuera >= RutaMinMuestra && rehechas * 4 >= fuera;
}

// Que candidatas salen: las `cupo` mas antiguas (menor fotograma de creacion). `flips`: el fotograma de cada candidata
// (sin ligar, con como rehacerse y con la edad minima); `vivas`: todas las sin ligar vivas (candidatas o no); `max`: lo
// mas que se expulsa en una pasada. Sale la que tenga flip < `flip`, y `iguales` de las que tengan flip == `flip`.
struct Corte {
	uint32_t flip    = 0;
	size_t   menores = 0, iguales = 0;
	[[nodiscard]] size_t Cupo() const { return menores + iguales; }
};
inline Corte CorteRuta(std::vector<uint32_t>& flips, size_t vivas, size_t tope, size_t max) {
	Corte c;
	if (vivas <= tope || flips.empty() || max == 0) return c;
	const size_t cupo = std::min({vivas - tope, flips.size(), max});
	std::nth_element(flips.begin(), flips.begin() + static_cast<std::ptrdiff_t>(cupo - 1), flips.end());
	c.flip = flips[cupo - 1];
	for (size_t i = 0; i < cupo; ++i) c.menores += flips[i] < c.flip ? 1 : 0;
	c.iguales = cupo - c.menores;
	return c;
}
// La candidata con fotograma `flip` sale? (Gasta de `c.iguales` las que empatan con el corte.)
inline bool SaleRuta(Corte& c, uint32_t flip) {
	if (c.Cupo() == 0) return false;
	if (flip < c.flip) {
		if (c.menores == 0) return false; // (no puede pasar con las mismas candidatas: defensa)
		c.menores--;
		return true;
	}
	if (flip == c.flip && c.iguales != 0) {
		c.iguales--;
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------------------------------------------------
// 3. Otros duenos que el emulador conoce (bytes, puestos por su dueno cuando cambian).
enum Dueno : uint8_t {
	CacheDriver = 0, // caches de pipelines de Vulkan cargadas enteras por el driver (PPSA01341.bin + .table.bin)
	GrabacionRuta,   // la grabacion releida por la ruta (registros y recetas), mientras esta cargada
	IndiceDisco,     // el indice de la cache de disco de shaders que la ruta deja en memoria
	EntradasPrefetch, // los registros de entrada del prefetch de shaders (hasta que acaba)
	Duenos
};
inline const char* NombreDueno(int d) {
	static const char* n[Duenos] = {"caches de pipelines del driver", "grabacion de la ruta", "indice de la cache de shaders",
	                                "entradas del prefetch"};
	return d >= 0 && d < Duenos ? n[d] : "?";
}
inline std::array<std::atomic<uint64_t>, Duenos>& Bytes() {
	static auto* const b = new std::array<std::atomic<uint64_t>, Duenos>();
	return *b;
}
inline void Pon(Dueno d, uint64_t bytes) {
	Bytes()[d].store(bytes, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------------------------------------------------
// Reparto de las asignaciones privadas del emulador/driver (lo calcula [ram-desglose] con VirtualQuery y
// QueryWorkingSetEx). Clases por lo que se sabe de cada una: los anillos apuntados arriba; los bloques privados de 256
// MiB o mas que no son anillos (los pools de ~1 GiB del driver); el resto por tamano.
// (mem-22) ClAnillosVideo: los anillos en video visible por la CPU (Windows da sus paginas por presentes; no son RAM).
enum Clase : uint8_t { ClAnillos = 0, ClPools, ClGrandes, ClMedianas, ClPequenas, ClAnillosVideo, Clases };
inline const char* NombreClase(int c) {
	static const char* n[Clases] = {"anillos visibles por la GPU", "pools del driver (bloques de 256 MiB o mas)",
	                                "otros de 64 a 256 MiB", "de 1 a 64 MiB (monton C++, driver, VMA en RAM)", "menores de 1 MiB",
	                                "anillos en video visible por la CPU (no es RAM)"};
	return c >= 0 && c < Clases ? n[c] : "?";
}
constexpr uint64_t PoolMin = uint64_t {256} << 20u;
// (mem-22) De que tipo es una asignacion privada de 1 MiB o mas, por su primera region y su cabecera: segmento del monton de
// Windows (el C++ del emulador y el del driver; firma en base + 0x10: 0xFFEEFFEE, o 0xDDEEDDEE el monton por segmentos),
// combinada en escritura (visible por la GPU), ejecutable (codigo generado), y el resto (bloques sueltos y pools del driver).
enum Tipo : uint8_t { TiMonton = 0, TiGpu, TiCodigo, TiResto, Tipos };
inline const char* NombreTipo(int t) {
	static const char* n[Tipos] = {"monton de Windows", "visibles por la GPU (WC)", "codigo generado", "resto (bloques sueltos, driver)"};
	return t >= 0 && t < Tipos ? n[t] : "?";
}
inline Tipo TipoDe(uint32_t proteccion, uint32_t firma) {
	if ((proteccion & 0x400u) != 0) return TiGpu;    // PAGE_WRITECOMBINE
	if ((proteccion & 0xF0u) != 0) return TiCodigo;  // PAGE_EXECUTE*
	return firma == 0xFFEEFFEEu || firma == 0xDDEEDDEEu ? TiMonton : TiResto;
}
inline Clase ClaseDe(uint64_t comprometido, bool es_anillo, bool video = false) {
	if (es_anillo) return video ? ClAnillosVideo : ClAnillos;
	if (comprometido >= PoolMin) return ClPools;
	if (comprometido >= (uint64_t {64} << 20u)) return ClGrandes;
	if (comprometido >= (uint64_t {1} << 20u)) return ClMedianas;
	return ClPequenas;
}

} // namespace RamEmulador

#endif // EMULATOR_SRC_LOCAL_RAM_EMULADOR_H_
