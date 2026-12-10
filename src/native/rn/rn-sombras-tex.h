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
} // namespace SombrasTex
