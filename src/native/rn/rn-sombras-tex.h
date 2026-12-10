#pragma once
// (sombras-puras =2, texturas) Lo que el hilo del juego pide a la cache de texturas y a la de samplers para dibujar en
// nativo los PS de sombra que muestrean (recorte alfa, tramado de LOD, fundido con ruido), sin aprender nada de los draws
// del emulador:
//  - Buscar (hilo del juego, SIN esperar: m_lock por try_lock): la VkImage VIVA que muestrea el T# (8 dwords) como la
//    resolveria descriptors.cpp (ResolveTextureUncached / TextureViewInfo / SelectSampledColorView): la imagen registrada
//    que EMPIEZA en Base40, 2D (o 3D -12-09p, viento en el VS-, con la misma profundidad) de 1 muestra, sin metadatos, del mismo formato del juego, ancho y alto; su formato de
//    vista (TextureGetSurfaceFormatInfo, sin conversion en el shader), niveles BaseLevel..min(LastLevel, MaxMip) y el
//    mapeo de componentes (TextureGetComponentMapping del DST_SEL). La deja FIJADA (pin): no se destruye (EraseRetired)
//    hasta Soltar, asi al ejecutar la lista la VkImage existe siempre (si se desregistra entre medias, sigue viva).
//  - Transitar (hilo de render, al ejecutar la lista): la transicion a SHADER_READ_ONLY con la maquina de estados del
//    emulador (Image::Transit), con la subida previa si la imagen aun tiene datos de la CPU (InitializeImage).
//  - Sampler: SamplerCache::FindSamplerMt (solo acierto, cualquier hilo, nunca crea) del S# como NativeSamplerDescriptor.
// Lo publican TextureCache y SamplerCache al construirse.
#include <atomic>
#include <cstdint>
#include <cstddef>

namespace SombrasTex {
enum Fallo : uint32_t {
	FNulo = 0,    // T# nulo / fuera de la memoria del juego
	FTipo,        // no es 2D, capa base != 0, metadatos, profundidad o MSAA
	FNiveles,     // niveles del T# imposibles
	FConversion,  // formato con conversion en el shader (o sin formato de Vulkan)
	FOcupada,     // m_lock ocupado (try_lock)
	FSinImagen,   // ninguna imagen registrada empieza ahi
	FNoCasa,      // hay imagenes ahi, pero ninguna con ese formato / tamano / niveles / uso de muestreo
	FAmbigua,     // mas de una candidata
	FFormato,     // la VkImage tiene otro formato que la vista
	FSwizzle,     // DST_SEL no valido
	FSampler,     // el sampler no esta en la cache (lo crea el hilo de render al primer draw del emulador)
	FallosN
};
inline constexpr const char* kFallo[FallosN] = {"nulo",      "tipo",      "niveles", "conversion", "ocupada", "sin-imagen",
                                               "no-casa",   "ambigua",   "formato", "swizzle",    "sampler"};
struct Textura {
	uint64_t imagen  = 0; // (VkImage)
	uint32_t id      = 0, gen = 0; // (ImageId de la cache: indice y generacion; fijada hasta Soltar)
	uint32_t formato = 0;          // (VkFormat de la vista)
	uint32_t nivel   = 0, niveles = 1;
	uint8_t  mapeo[4] {};          // (VkComponentSwizzle r, g, b, a)
	bool     lod_ok  = false;      // (la imagen pasa LodBiasImageReason: con un S# de escena, sampler con sesgo de LOD)
	bool     vol     = false;      // (12-09p) T# kColor3D (texturas de viento de los VS 01e5b430 / 51962496): vista 3D
};
using FnBuscar    = bool (*)(void* tc, const uint32_t* t, Textura* out, uint32_t* fallo);
using FnSoltar    = void (*)(void* tc, uint32_t id);
using FnRefijar   = bool (*)(void* tc, uint32_t id);
using FnTransitar = bool (*)(void* tc, uint32_t id, uint32_t gen, uint64_t imagen, void* cmd);
using FnSampler   = uint64_t (*)(void* sc, const uint32_t* s, bool lod_ok);
inline std::atomic<FnBuscar>    g_buscar {nullptr};
inline std::atomic<FnSoltar>    g_soltar {nullptr};
inline std::atomic<FnRefijar>   g_refijar {nullptr};
inline std::atomic<FnTransitar> g_transitar {nullptr};
inline std::atomic<void*>       g_tc {nullptr};
inline std::atomic<FnSampler>   g_sampler {nullptr};
inline std::atomic<void*>       g_sc {nullptr};
inline std::atomic<uint64_t>    g_huecos {0}; // (12-10e) texturas dispersas con huecos en la vista (al juego), para el log
[[nodiscard]] inline bool Buscar(const uint32_t* t, Textura* out, uint32_t* fallo) {
	const FnBuscar f  = g_buscar.load(std::memory_order_acquire);
	void*          tc = g_tc.load(std::memory_order_acquire);
	if (f == nullptr || tc == nullptr) {
		*fallo = FOcupada;
		return false;
	}
	return f(tc, t, out, fallo);
}
inline void Soltar(uint32_t id) {
	const FnSoltar f  = g_soltar.load(std::memory_order_acquire);
	void*          tc = g_tc.load(std::memory_order_acquire);
	if (f != nullptr && tc != nullptr) f(tc, id);
}
// (parpadeo 12-09i) Una fijacion mas de una imagen que SIGUE fijada (por una lista en vuelo): sin m_lock, nunca espera.
[[nodiscard]] inline bool Refijar(uint32_t id) {
	const FnRefijar f  = g_refijar.load(std::memory_order_acquire);
	void*           tc = g_tc.load(std::memory_order_acquire);
	return f != nullptr && tc != nullptr && f(tc, id);
}
[[nodiscard]] inline bool Transitar(uint32_t id, uint32_t gen, uint64_t imagen, void* cmd) {
	const FnTransitar f  = g_transitar.load(std::memory_order_acquire);
	void*             tc = g_tc.load(std::memory_order_acquire);
	return f != nullptr && tc != nullptr && f(tc, id, gen, imagen, cmd);
}
// VkSampler (0 si no esta en la cache)
[[nodiscard]] inline uint64_t Sampler(const uint32_t* s, bool lod_ok) {
	const FnSampler f  = g_sampler.load(std::memory_order_acquire);
	void*           sc = g_sc.load(std::memory_order_acquire);
	return f != nullptr && sc != nullptr ? f(sc, s, lod_ok) : 0;
}
// ---- (12-10m) TEXTURAS AL MOMENTO: tabla de lectura SIN cerrojo de las vistas muestreadas que ya existen ----
// Log 20261210-065741 (escena): 'textura' recien pedida 8678 / pedida sin resolver 7025: el hilo del juego pedia la vista a
// RnSombras::g_tex y la resolvia el hilo de render (ResolveTexture + FindTexture bajo su cerrojo) en un tramo POSTERIOR. La
// imagen ya existe en la cache: el draw del juego la muestrea en ese mismo fotograma (o el anterior). TextureCache::FindTexture
// (hilo de render, m_lock tomado) publica aqui cada vista 2D muestreada: clave (direccion, formato del juego, ancho, alto,
// teselado, niveles de la vista, formato y mapeo de la vista: lo que ResolveTexture + TextureViewInfo sacan del T#) ->
// VkImageView. El hilo del juego calcula la misma clave del T# (g_clave, sin cerrojo) y la lee aqui (par secuencial por hueco)
// en el mismo fotograma. ~Image -> RnSombras::VistasMuertas -> VistasQuitar ANTES de destruir sus vistas. Al ejecutar la
// lista el hilo de render sigue comprobando vista == la que resuelve el emulador (RnSombrasTexturas): una distinta, descartada.
constexpr uint32_t VistasN = 8192;
struct VistaPub {
	std::atomic<uint64_t> seq {0}; // (impar: escribiendose)
	std::atomic<uint64_t> clave {0}, vista {0};
};
inline VistaPub              g_vistas[VistasN];
inline std::atomic<uint64_t> g_vistas_pub {0}, g_vistas_ok {0}, g_vistas_no {0}, g_vistas_quitadas {0};
using FnClave = bool (*)(const uint32_t* t, uint64_t* clave);
inline std::atomic<FnClave> g_clave {nullptr};
[[nodiscard]] inline uint32_t VistaHueco(uint64_t c) { return static_cast<uint32_t>((c * 0x9E3779B97F4A7C15ull) >> 51u) & (VistasN - 1u); }
inline bool VistaEscribir(VistaPub& e, uint64_t clave, uint64_t vista) {
	uint64_t q = e.seq.load(std::memory_order_acquire);
	if ((q & 1u) != 0 || !e.seq.compare_exchange_strong(q, q + 1u, std::memory_order_acq_rel)) return false;
	e.clave.store(clave, std::memory_order_relaxed);
	e.vista.store(vista, std::memory_order_relaxed);
	e.seq.store(q + 2u, std::memory_order_release);
	return true;
}
// (hilo de render, FindTexture) publica; 4 huecos por clave (el primero libre, el suyo o el mas viejo: el de la clave)
inline void VistaPublicar(uint64_t clave, uint64_t vista) {
	if (clave == 0 || vista == 0) return;
	const uint32_t h = VistaHueco(clave);
	for (uint32_t k = 0; k < 4; ++k) {
		VistaPub& e = g_vistas[(h + k) & (VistasN - 1u)];
		const uint64_t c = e.clave.load(std::memory_order_relaxed);
		if (c == clave && e.vista.load(std::memory_order_relaxed) == vista) return;
		if (c == clave || c == 0) {
			if (VistaEscribir(e, clave, vista)) g_vistas_pub.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	if (VistaEscribir(g_vistas[(h + (static_cast<uint32_t>(clave) & 3u)) & (VistasN - 1u)], clave, vista))
		g_vistas_pub.fetch_add(1, std::memory_order_relaxed);
}
// (cualquier hilo, sin cerrojo) la vista de `clave`; `hueco`/`seq` para VistaSigue
[[nodiscard]] inline uint64_t VistaLeer(uint64_t clave, uint32_t* hueco, uint64_t* seq) {
	const uint32_t h = VistaHueco(clave);
	for (uint32_t k = 0; k < 4; ++k) {
		const uint32_t i = (h + k) & (VistasN - 1u);
		VistaPub&      e = g_vistas[i];
		const uint64_t q = e.seq.load(std::memory_order_acquire);
		if ((q & 1u) != 0) continue;
		const uint64_t c = e.clave.load(std::memory_order_relaxed), v = e.vista.load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (e.seq.load(std::memory_order_relaxed) != q || c != clave || v == 0) continue;
		*hueco = i, *seq = q;
		return v;
	}
	return 0;
}
// true: el hueco no se ha tocado desde VistaLeer (la vista no se ha quitado)
[[nodiscard]] inline bool VistaSigue(uint32_t hueco, uint64_t seq) {
	return g_vistas[hueco & (VistasN - 1u)].seq.load(std::memory_order_seq_cst) == seq;
}
// (~Image, via RnSombras::VistasMuertas) las vistas que se van a destruir salen de la tabla
inline void VistasQuitar(const uint64_t* v, size_t n) {
	for (auto& e: g_vistas) {
		const uint64_t x = e.vista.load(std::memory_order_relaxed);
		if (x == 0) continue;
		for (size_t i = 0; i < n; ++i)
			if (v[i] == x) {
				for (uint32_t r = 0; r < 1000000u; ++r) {
					uint64_t q = e.seq.load(std::memory_order_acquire);
					if ((q & 1u) == 0 && e.seq.compare_exchange_strong(q, q + 1u, std::memory_order_seq_cst)) {
						if (e.vista.load(std::memory_order_relaxed) == x) e.clave.store(0, std::memory_order_relaxed), e.vista.store(0, std::memory_order_relaxed);
						e.seq.store(q + 2u, std::memory_order_seq_cst);
						break;
					}
				}
				g_vistas_quitadas.fetch_add(1, std::memory_order_relaxed);
				break;
			}
	}
}
// (hilo del juego) la VkImageView viva del T# (2D muestreado) sin cerrojo; 0 si no esta publicada
[[nodiscard]] inline uint64_t VistaYa(const uint32_t* t, uint32_t* hueco, uint64_t* seq) {
	const FnClave f = g_clave.load(std::memory_order_acquire);
	uint64_t      c = 0;
	if (f == nullptr || !f(t, &c) || c == 0) return 0;
	const uint64_t v = VistaLeer(c, hueco, seq);
	(v != 0 ? g_vistas_ok : g_vistas_no).fetch_add(1, std::memory_order_relaxed);
	return v;
}
} // namespace SombrasTex
