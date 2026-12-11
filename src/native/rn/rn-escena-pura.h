#pragma once
// (escena-pura =2) Lo que el dibujo nativo del G-buffer (native/rn-escena-pura.cpp, hilo del juego) comparte con el hilo de
// render del emulador:
//  - Buscar: la VkImage de un destino del G-buffer (RT de color o profundidad) por DIRECCION del juego (CB_COLOR0_BASE /
//    DB_Z_READ_BASE del objeto que 0x912080 pone en 0xa05430). La publica TextureCache al construirse.
//  - El REGISTRO de listas: por cada lista grabada (clave = el paquete de la DCB donde empieza su tramo), las texturas de
//    RnSombras::g_tex que usa (bit por entrada) y sus destinos. Antes de ejecutarla (graphicsRun.cpp, tramo de rn-envio) el
//    hilo de render llama a RenderExecutor::EscenaPuraAntes: vuelve a resolver cada textura (tiene que ser la misma vista y
//    el mismo muestreador que se grabaron), las pasa a lectura y los destinos a adjunto con la maquina de estados del
//    emulador. Si algo no vale, la lista se descarta y el emulador traduce el PM4 del tramo (el juego lo emitio igual): nunca
//    un hueco.
//  - g_servir: el hilo del juego pidio texturas nuevas (RnSombras::BuscarTex); el hilo de render las resuelve en el
//    siguiente paquete "raro" (sin esperar a una lista).
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace EscenaPuraReg {

struct Imagen {
	uint64_t imagen  = 0; // (VkImage)
	uint64_t serial  = 0; // (12-10) Image::serial del emulador: unico por objeto imagen (cache de vistas por imagen viva)
	uint32_t formato = 0, ancho = 0, alto = 0, capas = 0, mips = 0;
	// (entrada) lo que pide el pase, de sus registros: formato de Vulkan (0: profundidad D32 o D32S8), capas minimas (las
	// vistas por capa del G-buffer -RT0..3, SLICE_START 0..3- son UNA imagen array de 4) y el area de dibujo (ATTRIB2 / la
	// resolucion 3D de ese momento: la imagen tiene que cubrirla). 0 = sin exigir.
	uint32_t pide_formato = 0, pide_capas = 0, pide_ancho = 0, pide_alto = 0;
	// (salida si no se encuentra) motivo (FalloBusca) y lo mas parecido que hay en la cache en esa direccion
	uint32_t fallo = 0;
	char     diag[256] {};
};
enum FalloBusca : uint32_t { BOk = 0, BOcupada, BSinInicio, BNada, BSinAdjunto, BFormato, BCapas, BTamano, BFallosN };
using FnBuscar = bool (*)(void* tc, uint64_t direccion, bool profundidad, Imagen* out);
inline std::atomic<FnBuscar> g_buscar {nullptr};
inline std::atomic<void*>    g_tc {nullptr};
[[nodiscard]] inline bool Buscar(uint64_t direccion, bool profundidad, Imagen* out) {
	const FnBuscar f  = g_buscar.load(std::memory_order_acquire);
	void*          tc = g_tc.load(std::memory_order_acquire);
	return f != nullptr && tc != nullptr && f(tc, direccion, profundidad, out);
}

// Un destino de la lista y como lo deja la lista (layout / acceso de Vulkan).
struct Destino {
	uint64_t dir = 0, imagen = 0;
	uint32_t layout = 0;
	uint64_t acceso = 0;
};
struct Info {
	std::vector<uint64_t> tex;     // (mascara de RnSombras::g_tex: TexW palabras; vacia = sin texturas)
	Destino               dst[8] {};
	uint32_t              ndst = 0;
	// (12-11j, KYTY_NATIVO_LIMPIO) ANCLA: lo que el hilo de render hace en este punto, DESPUES de transitar texturas y
	// destinos y ANTES de ejecutar la lista: releer lo que el juego escribe por draw y resolver vertices / indices en la
	// cache del emulador. false = el segmento no se ejecuta y el emulador traduce el PM4 del juego (nunca un hueco).
	bool (*prep)(void*) = nullptr;
	void* prep_arg      = nullptr;
};
inline std::mutex&                                           g_mx    = *new std::mutex;
inline std::unordered_map<uint64_t, std::unique_ptr<Info>>& g_info  = *new std::unordered_map<uint64_t, std::unique_ptr<Info>>;
inline std::atomic<uint32_t>                                 g_n {0};
inline std::atomic<uint32_t>                                 g_servir {0};
inline std::atomic<uint64_t>                                 g_antes_ok {0}, g_antes_tex {0}, g_antes_dst {0}, g_antes_ahora {0}, g_antes_prep {0};

inline void Registrar(const uint32_t* paquete, std::unique_ptr<Info> i) {
	std::lock_guard lk(g_mx);
	if (g_info.size() > 4096u) g_info.clear(); // (paquetes que nunca llegaron: tramos viejos ya descartados)
	g_info[reinterpret_cast<uint64_t>(paquete)] = std::move(i);
	g_n.store(static_cast<uint32_t>(g_info.size()), std::memory_order_release);
}
inline void Quitar(const uint32_t* paquete) {
	std::lock_guard lk(g_mx);
	g_info.erase(reinterpret_cast<uint64_t>(paquete));
	g_n.store(static_cast<uint32_t>(g_info.size()), std::memory_order_release);
}
[[nodiscard]] inline std::unique_ptr<Info> Tomar(const uint32_t* paquete) {
	if (g_n.load(std::memory_order_acquire) == 0) return nullptr;
	std::lock_guard lk(g_mx);
	auto it = g_info.find(reinterpret_cast<uint64_t>(paquete));
	if (it == g_info.end()) return nullptr;
	auto r = std::move(it->second);
	g_info.erase(it);
	g_n.store(static_cast<uint32_t>(g_info.size()), std::memory_order_release);
	return r;
}

} // namespace EscenaPuraReg
