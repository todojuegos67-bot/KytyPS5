// Traído de todojuegos67-bot/kytyps5 (GPL-2). (mem-22) Memoria del emulador que este juego no usa, o reservada de mas.
// Medido en el log 20261222-001148-755 (16 GB / 8 GB simulados, 1440p, FSR 4 + FG de AMD x2):
//  1. Anillo "flujo" (m_stream_buffer, 64 MiB): 0 vueltas en toda la sesion (menos de 64 MiB pasaron por el en ~14000
//     fotogramas, ninguna reserva de 0,05 MiB). Solo lo usan los indices que fabrica el emulador (PrepareIndexBuffer) y el
//     modo KYTY_STREAM_UPLOAD=0. Los anillos "flujo" estan en VIDEO (visible por la CPU): en el fotograma 0 la memoria
//     visible por la CPU en RAM es 272 MiB = 128+64+32+32+16, sin sitio para los dos de 64, y la de video (376) los lleva.
//     APAGADO (22/12, el usuario: parpadeos con la build nueva; 56 MiB de video no valen la duda): el de 64 de siempre.
//     KYTY_FLUJO_MB=<n> (0; 8 lo enciende): uno de n MiB (al arrancar, como antes el de 64); lo que no quepa en el sin esperar a la GPU va al
//     de 64 de siempre, que solo se hace entonces: nunca espera donde antes no esperaba. 0: como antes.
//  2. Bufer de copias entre formatos (m_device_buffer, 128 MiB de video): solo CopyImageWithBuffer (color <-> profundidad),
//     que ya copia por trozos de filas de lo que quepa. KYTY_COPIA_MB=<n> (0, APAGADO 22/12 como el 1; 32 lo enciende): de n MiB (al arrancar, como antes). Una capa de
//     3840x2160 a 4 bytes son 31,6 MiB: los mismos comandos que con 128 hasta 4K. 0: como antes.
//  3. Texturas comprimidas pasada la mitad del presupuesto (tarjetas de 8-12 GB): iban al pool por defecto de VMA del tipo
//     "simple" (bloques de 64 MiB, sin compactar): 1027 MiB en bloques para 467-816 vivos. KYTY_TEXTURA_BLOQUE_MB=<n>:
//     un pool propio con bloques fijos de n MiB (16), lo de mas de medio bloque con su propia memoria. Mismo tipo de memoria,
//     mismas imagenes. APAGADO si no se pone: con VMA real ahorra 104 MiB de media (37-144), pero pide memoria al driver ~5
//     veces mas a menudo en el hilo de la GPU, y lo que eso tarda en Windows con la tarjeta llena no esta medido.
//     Si que va siempre (salvo =0) el pool de las que van a video, en tarjetas de 8 GB: 64 MiB con 13 ocupados en todo el log,
//     hechos en el menu (pasada la mitad del presupuesto no recibe mas): bloques de 16.
//     APAGADO (22/12) en las de 12 GiB o mas hasta medir en Windows lo que tarda pedir los bloques; KYTY_TEXTURA_BLOQUE_MB=16
//     lo enciende. Alli, donde TODAS las comprimidas viven en el: log 20261221-192649-536 (4K, 16 GB),
//     697 MiB de huecos al final (hasta 1328): el juego suelta y pide ~25 MiB/s, un bloque de 64 casi nunca se vacia entero, y
//     la compactacion solo entra sobre el tope. Con VMA real (tests/TexturasSimplesVmaSim.cpp 4k) los de 16 dejan muchos
//     menos. Coste: ~5 veces mas vkAllocateMemory, cada uno 4 veces menor. En ese log las ventanas de 10 s que hicieron bloques
//     de 64 no tienen peor fotograma que las que no hicieron ninguno (17,2-39 frente a 17,2-46 ms), y al hilo de render le
//     sobran ~10 ms; los de 16 no estan medidos en Windows ([vram-duenos] "textura mas lenta de crear" lo dira). De 7,5 a
//     12 GiB de presupuesto: como antes, sin medir.
//  4. Caches de pipelines del driver (377 MiB, que el driver copia enteras a la RAM del proceso) con el almacen estatico al
//     lado: de 9802 pipelines de la sesion solo 179 no estaban en el. APAGADO (22/12, parpadeo-23): esas 179 son las que el
//     juego necesita y nadie mas tiene. En la primera sesion con el tope (20261222-200850) las dos (206 y 189 MB) empezaron
//     de cero y en la siguiente (20261222-200949) 47 pipelines de la luz de las particulas se compilaron otra vez, 43,7 s en
//     un hilo (de una en una, hasta 5 s cada una; con la cache, 0 en 20261222-001148), y mientras sus dispatches NO se hacen
//     (KYTY_FMASK_FONDO). KYTY_CACHE_DRIVER_MB=<n> (0; 64 lo enciende, PCs de menos de 20 GiB con almacen): pasada de n MiB una cache empieza de cero UNA vez (lo que upstream hace a 256); si vuelve a pasar es que
//     este PC las necesita: el limite se dobla cada vez (nombre.tope) hasta los 256 de antes. 0: como antes.
//  5. Imagen gemela de las sombras de cubo (102 MiB): KYTY_CUBO_GEMELA=<fotogramas> (1800, como antes). La linea dice el
//     mayor hueco con el que se reutilizo, para saber cuanto hace falta.
//  6. Buferes de trabajo del destile (guardados hasta 1/32 del presupuesto, sin plazo): KYTY_DESTILE_OCIO_S=<s> (0 = como
//     antes: aun sin medir cuanto guardan; la linea lo dice) suelta los que llevan s segundos sin uso, menos 64 MiB.
// (ram-23) Vuelven a como estaban antes de mem-22, por lo que ahorraban frente a lo que costaban:
//  - (4) KYTY_CACHE_DRIVER_MB, ahora 0. En la primera partida con la cache vaciada (log 20261222-200949-871) el hilo de render
//    espero al compilador del driver 5833 ms en 11 fotogramas lentos (7 de mas de 50 ms: 224-3328), contra 34-53 ms en los logs
//    20261222-001148-755 y 20261221-193814-207 con ella llena. Los tirones valen mas que sus 377 MiB.
//  - (3) los bloques de 16 MiB del pool de texturas de video en tarjetas de 8 GB, ahora los de 64: ahorraban como mucho 51 MiB de
//    video (0 en ese log, el pool ni se hizo) y piden memoria al driver mas a menudo.
// Lineas: [mem-22] al arrancar (los interruptores) y [vram-duenos] cada 10 s. Puro (sin Vulkan): tests/MemoriaAhorroTests.cpp.
#ifndef EMULATOR_SRC_LOCAL_MEMORIA_AHORRO_H_
#define EMULATOR_SRC_LOCAL_MEMORIA_AHORRO_H_

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace MemoriaAhorro {

constexpr uint64_t MiB = uint64_t {1} << 20u;

// Un numero de entorno entre `menor` y `mayor`; 0 vale (como antes); sin poner, vacio o malo: `defecto`.
inline uint64_t Numero(const char* texto, uint64_t defecto, uint64_t menor, uint64_t mayor) {
	if (texto == nullptr || *texto < '0' || *texto > '9') return defecto;
	char*          fin = nullptr;
	const uint64_t n   = std::strtoull(texto, &fin, 10);
	if (fin == texto || *fin != '\0') return defecto;
	return n == 0 ? 0 : std::clamp(n, menor, mayor);
}

inline uint64_t FlujoBytes() {
	static const uint64_t n = Numero(std::getenv("KYTY_FLUJO_MB"), 0, 1, 64) * MiB;
	return n;
}
inline uint64_t CopiaBytes() {
	static const uint64_t n = Numero(std::getenv("KYTY_COPIA_MB"), 0, 4, 128) * MiB;
	return n;
}
inline uint64_t TexturaBloque() {
	static const uint64_t n = Numero(std::getenv("KYTY_TEXTURA_BLOQUE_MB"), 0, 4, 256) * MiB;
	return n;
}
constexpr uint64_t VideoGrande = 12288 * MiB; // (por debajo, small_video_memory de vma.cpp)
// El bloque del pool de las que van a video (`antes`: el de siempre). `presupuesto`: el de la tarjeta; `texto`: el entorno.
inline uint64_t BloqueVideo(const char* texto, uint64_t antes, uint64_t /*presupuesto*/) {
	const uint64_t n = Numero(texto, 0, 4, 256) * MiB;
	return n == 0 ? antes : std::min(n, antes);
}
inline uint64_t CacheDriver() {
	static const uint64_t n = Numero(std::getenv("KYTY_CACHE_DRIVER_MB"), 0, 16, 256) * MiB;
	return n;
}
inline uint64_t CuboGemela() {
	static const uint64_t n = Numero(std::getenv("KYTY_CUBO_GEMELA"), 1800, 1, 100000);
	return n == 0 ? 1800 : n;
}
inline uint64_t DestileOcioMs() {
	static const uint64_t n = Numero(std::getenv("KYTY_DESTILE_OCIO_S"), 0, 5, 3600) * 1000u;
	return n;
}

// (1) Una copia de `bytes` al anillo pequeno (si no, al de siempre): como mucho medio anillo.
inline bool FlujoPequeno(uint64_t bytes, uint64_t anillo) {
	return anillo != 0 && bytes <= anillo / 2;
}

// (3) Lo que ocupa una imagen comprimida, por lo alto: cada nivel en bloques de 4x4 enteros, y un 1/8 mas por la
// colocacion del driver. `bloque_bytes`: 8 (BC1, BC4) o 16.
inline uint64_t BytesComprimida(uint32_t ancho, uint32_t alto, uint32_t fondo, uint32_t niveles, uint32_t capas, uint32_t bloque_bytes) {
	uint64_t total = 0;
	for (uint32_t l = 0; l < niveles && l < 32; ++l) {
		const uint64_t w = std::max(ancho >> l, 1u), h = std::max(alto >> l, 1u), d = std::max(fondo >> l, 1u);
		total += (w + 3) / 4 * ((h + 3) / 4) * d * bloque_bytes;
	}
	total *= capas;
	return total + total / 8;
}
// Con su propia memoria (exacta, sin huecos) y no en un bloque del pool.
inline bool MemoriaPropia(uint64_t bytes, uint64_t bloque) {
	return bytes > bloque / 2;
}

// (4) El limite de un archivo de cache del driver. `antes`: el de upstream; `veces`: cuantas veces empezo ya de cero.
inline uint64_t LimiteCache(uint64_t antes, uint64_t ram, bool almacen, uint64_t base, uint32_t veces) {
	if (base == 0 || !almacen || ram == 0 || ram >= (uint64_t {20} << 30u)) return antes;
	uint64_t limite = base;
	for (uint32_t i = 0; i < veces && limite < antes; ++i) limite *= 2;
	return std::min(limite, antes);
}

// (6) Cuantos bytes de los buferes guardados sobran: los que llevan `ocio` ms o mas, dejando siempre `minimo` guardado.
constexpr uint64_t DestileMinimo = 64 * MiB;
inline bool DestileSobra(uint64_t guardado, uint64_t capacidad, uint64_t ahora, uint64_t uso, uint64_t ocio) {
	return ocio != 0 && ahora >= uso + ocio && guardado >= capacidad + DestileMinimo;
}

// Lo que sabe cada dueno, para la linea [vram-duenos].
struct Cuentas {
	std::atomic<uint64_t> flujo {0}, copia {0}, destile_guardado {0}, destile_ocioso {0}, destile_soltado {0};
	std::atomic<uint64_t> gemela_hueco {0}, gemela_vueltas {0}; // (5) mayor hueco en fotogramas, y reutilizaciones
};
inline Cuentas& C() {
	static Cuentas* const c = new Cuentas();
	return *c;
}
inline void Maximo(std::atomic<uint64_t>& a, uint64_t v) {
	for (uint64_t x = a.load(std::memory_order_relaxed); v > x && !a.compare_exchange_weak(x, v, std::memory_order_relaxed);) {}
}

} // namespace MemoriaAhorro

#endif // EMULATOR_SRC_LOCAL_MEMORIA_AHORRO_H_
