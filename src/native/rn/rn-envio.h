#pragma once
// (RENDER-NATIVO, el envio, 12-03) KYTY_RN_ENVIO=1 (APAGADO por defecto; "KYTY_RN_ENVIO_AB=1" en una ventana de
// KYTY_CONVAR_AB lo enciende solo ahi). La infraestructura para que cada pase nativo (F2 sombras, F3 profundidad/G-buffer,
// F6 compute, ...) grabe su Vulkan EN SU PROPIO HILO (el del job del juego) y un UNICO hilo lo envie en el orden del juego,
// como los recomp (RT64 / Unleashed Recompiled): el hilo de render deja de recorrer el PM4 de esos pases.
//
// Ghidra (projelf_par1, eboot 01.007.000):
//  - 0xa04ed0 RunFunctionAsRenderJob: cada job grafico (flags & 2) / de compute (flags & 4) tiene su contexto (0x148 B) y
//    su DCB/ACB propio; el contador del job va en la ranura params[2]+0xa8, indice +0x9c creciente (= orden de envio).
//  - 0xa08ae0 KickoffSubmitJob(params, modo): reserva un SubmitJobParams de 0x5f8 B (0x80a510); copia los contadores de
//    los jobs [+0xa0, +0x9c) a su +0x10 (lista a esperar), los contextos DCB a +0x208 y los ACB a +0x400; si
//    ctx+0xc9f == 0 llama a SubmitJob en linea, si no lanza el job "SubmitJob" (0x834c40) DEPENDIENTE del SubmitJob
//    anterior (+0xd8[+0xd0 - 1]): los envios del juego estan encadenados, uno detras de otro.
//  - 0xa18840 SubmitJob: espera CADA contador de job (0x8351b0) => todas las grabaciones terminadas; despues
//    0x911c90 Submit de cada DCB en orden (menos el ultimo si modo == 1), 0x915540 de cada ACB (cola ctx[0x16] % 7,
//    0x1d0a090 AgcDriverSubmitAcb), y con modo == 1 0x911d60 SubmitAndFlip del ultimo DCB.
//  - 0x911c90 CRenderContext::Submit: si el DCB tiene palabras, 0x1d09fb0 = sce::Agc::submitGraphics(kNormal, ...).
// => El orden de envio es el de las llamadas a 0x911c90/0x915540 (serializadas por la cadena de SubmitJob). Este modulo
//    reproduce exactamente eso: las listas se graban en paralelo; el que envia espera a que esten cerradas (como 0xa18840
//    espera los contadores) y las ejecuta en el orden en que se las dan.
//
// QUE HAY AQUI (todo en este archivo, solo cabecera; nada se activa sin KYTY_RN_ENVIO):
//  (1) HILOS DE GRABACION: cada hilo que graba tiene su "ranura" (hasta 64) con un VkCommandPool POR FOTOGRAMA EN VUELO
//      (K = 3) y un ANILLO DE SUBIDA propio (bufer visible por la CPU, mapeado, con direccion de GPU) partido en K trozos.
//      Sin cerrojos: el pool y el anillo solo los toca su hilo; se reciclan cuando la GPU termino lo que se envio de ellos
//      (contador de listas pendientes + marca de GPU por ranura y fotograma). Opcional, KYTY_RN_ENVIO_HILOS=N: N hilos
//      propios para pases que no se quieran grabar en el hilo del job (Encargar).
//  (2) CACHES: `Cache` = clave de 64 bits -> Valor (2 x u64: VkPipeline, VkDescriptorSet, VkImageView, bufer+offset...).
//      Lectura SIN CERROJO desde una INSTANTANEA inmutable que se publica una vez por fotograma; lo que crea un hilo va a
//      las ALTAS DE SU LISTA (visibles para esa lista al momento) y el que envia las FUSIONA en el orden de envio; un
//      duplicado (dos listas crearon lo mismo) se queda el primero y el otro se destruye cuando la GPU acaba (K fotogramas).
//  (3) EL QUE ENVIA: `Enviar(lista)` en el orden del juego (0xa18840 -> 0x911c90). Por cada lista: espera a que este
//      cerrada, fusiona sus altas, y recorre sus PASOS en orden: barreras (calculadas con lo que declara cada tramo:
//      RT, profundidad, texturas, bufferes; estado por recurso de una lista a otra), comandos, y las etiquetas / esperas
//      del juego EN SU SITIO: WRITE_DATA (al llegar), RELEASE_MEM (cuando la GPU termina lo de delante, como E1
//      9a566d8bc), WAIT_REG_MEM (el que envia espera la memoria del juego). Dos modos:
//        - HIBRIDO (con el emulador, por defecto si hay gancho `ejecutar`): las listas son bufferes SECUNDARIOS y el hilo
//          de render del emulador los ejecuta (vkCmdExecuteCommands) en el sitio del DCB del pase; etiquetas y esperas
//          por los ganchos (E1 DeferLabelWrite, WaitRegMem con su sombra). Cero envios extra a la cola.
//        - PROPIO (sin emulador en el medio): bufferes PRIMARIOS enviados con vkQueueSubmit2 por el hilo de envio
//          (`Encolar` desde el gancho de 0x911c90, o `Enviar` directo); semaforo de linea de tiempo propio; las
//          RELEASE_MEM se escriben al llegar la GPU a su valor (Sondear).
//  (4) LA API (abajo, "API PARA LOS PASES"). Ejemplo de un pase (F2, en el hilo del job de 0xa04ed0):
//        auto* l = RnEnvio::Abrir("RenderShadowCascade 0");
//        RnEnvio::Usa(l, {.clave = rt_guest, .imagen = img, .rango = r, .uso = RnEnvio::UsoDepthEscritura()});
//        VkCommandBuffer cb = RnEnvio::Comandos(l);       // grabar draws aqui
//        auto s = RnEnvio::Subir(l, 256, 16);             // constantes: s.cpu (escribir), s.bufer/s.offset/s.bda (GPU)
//        if (!g_pipes.Buscar(k, l, &v)) { v = Crear(); RnEnvio::Alta(l, g_pipes, k, v); }
//        RnEnvio::Etiqueta(l, addr, 1, 4);                // RELEASE_MEM del juego, en su sitio
//        RnEnvio::Cerrar(l);
//      y el que envia (hilo de render en hibrido, en el sitio de su DCB): RnEnvio::Enviar(l).
//
// INTEGRACION HIBRIDA (ya hecha, graphics/guest_gpu/graphicsRun.cpp, namespace RnEnvioGlue; apagada sin KYTY_RN_ENVIO):
//  - Iniciar en el primer flip del hilo de render (CommandProcessor::Flip*), con el dispositivo del emulador y los ganchos:
//    ejecutar = EndRendering + vkCmdExecuteCommands en scheduler.Current() + InvalidateGraphicsState; barrera = directo
//    en el primario; etiqueta = el camino de RELEASE_MEM (E1 DeferLabelWrite(allow_e1) / P7 / WriteGuestMemory);
//    escribir = WriteGuestMemory; esperar = ReadGuestMemory (sombra E1) sin bloquear; marca/completada = MasterSemaphore
//    CurrentTick / IsFree; leer/fijar_estado = VulkanImage::state de Recurso::emu.
//  - NuevoFotograma() en cada flip.
//  - ProcessPm4, en cada paquete mientras haya tramos asociados: TomarTramo(paquete) -> Enviar(lista) y salta el tramo;
//    si Enviar devuelve false (WAIT_REG_MEM no cumplido) el DCB se suspende (SuspendPm4) y se reanuda en ese paquete.
//    Sin tramo asociado: como siempre.
// PARA LOS PASES (F2b sombras, F3, F6), en el hilo del job, con la captura de render-nativo.h:
//    l = Abrir(nombre) al abrirse el ambito del pase (OnReleaseMem, ScopeBegin 0x999220) ... grabar con Vk() en
//    Comandos(l) ... Cerrar(l) y AsociarTramo(l, inicio, dw) al cerrarse el ambito (ScopeEnd 0x999420), con [inicio,
//    inicio + dw) = los paquetes de la DCB que la lista sustituye ENTERA (contiguos en un bloque; los RELEASE_MEM /
//    WRITE_DATA / WAIT_REG_MEM de dentro como Etiqueta / Escribir / Esperar; los del perfilador incluidos si caen dentro).
//    Si el pase no puede (estado heredado, otro bloque...): Descartar(l) y el PM4 se traduce como siempre.
// Linea "[rn-envio]" cada 5 s: hilos (ranuras) activos, ms de grabacion por hilo (lista abierta -> cerrada), ms del que
// envia, esperas (lista sin cerrar, WAIT_REG_MEM, reciclado de pools), fusiones (altas, duplicados, descartes destruidos),
// barreras, listas, bufferes de comandos, MB subidos y desbordes del anillo.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include <x86intrin.h>

#include "graphics/host_gpu/vulkanCommon.h" // (VK_NO_PROTOTYPES + VULKAN_HPP_DEFAULT_DISPATCHER del emulador)
#include "local/vulkan-recording.h"         // (DirectDispatch: sin la grabadora de vkCmd del hilo de render)
#include "local/ab-interruptores.h"

#include <vk_mem_alloc.h>

namespace RnEnvio {

// ======================================================================================================================
// Interruptor
// ======================================================================================================================
inline std::atomic<int>  g_modo {-1};
inline std::atomic<int>* g_ab_slot = nullptr;
inline bool              g_ab      = false;
inline uint32_t          g_hilos_propios = 0;          // KYTY_RN_ENVIO_HILOS (0: se graba en el hilo del job)
inline uint64_t          g_anillo_bytes  = 8ull << 20; // KYTY_RN_ENVIO_ANILLO_MB por ranura y fotograma

[[gnu::noinline]] inline int LeerModo() {
	const char* v  = std::getenv("KYTY_RN_ENVIO");
	const char* ab = std::getenv("KYTY_CONVAR_AB");
	int         m  = (v != nullptr && v[0] == '1') ? 1 : 0;
	g_ab           = ab != nullptr && std::strstr(ab, "KYTY_RN_ENVIO_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	if (const char* sp = std::getenv("KYTY_SOMBRAS_PURAS"); m == 0 && sp != nullptr && sp[0] == '2') m = 1; // (sombras puras =2: sus listas)
	if (const char* ep = std::getenv("KYTY_ESCENA_PURA"); m == 0 && ep != nullptr && ep[0] == '2') m = 1;    // (escena pura =2: sus listas)
	if (const char* esc = std::getenv("KYTY_ESCENA_NATIVA"); m == 0 && esc != nullptr && esc[0] >= '1' && esc[0] <= '9') m = 1; // (escena nativa fase 0)
	for (const char* lp: {"KYTY_LIMPIEZA_Z_PURA", "KYTY_LIMPIEZA_COLOR_PURA"}) // (limpieza-pura: sus listas)
		if (const char* v2 = std::getenv(lp); m == 0 && v2 != nullptr && v2[0] == '1') m = 1;
	if (const char* h = std::getenv("KYTY_RN_ENVIO_HILOS"); h != nullptr && *h != '\0')
		g_hilos_propios = static_cast<uint32_t>(std::clamp(std::strtol(h, nullptr, 10), 0L, 16L));
	if (const char* a = std::getenv("KYTY_RN_ENVIO_ANILLO_MB"); a != nullptr && *a != '\0')
		g_anillo_bytes = static_cast<uint64_t>(std::clamp(std::strtol(a, nullptr, 10), 1L, 256L)) << 20u;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, m, std::memory_order_relaxed)) {
		if (m != 0) {
			std::printf("[rn-envio] KYTY_RN_ENVIO=1: grabacion por hilo (pool por hilo y fotograma, anillo de subida %llu MiB) "
			            "+ un hilo que envia en el orden del juego (0xa18840); hilos propios %u%s\n",
			            static_cast<unsigned long long>(g_anillo_bytes >> 20u), g_hilos_propios,
			            g_ab ? "; solo en las ventanas KYTY_RN_ENVIO_AB de KYTY_CONVAR_AB" : "");
			std::fflush(stdout);
		}
		return m;
	}
	return esperado;
}
[[nodiscard]] inline int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? LeerModo() : m;
}

// ======================================================================================================================
// Recursos y barreras
// ======================================================================================================================
struct Uso {
	VkPipelineStageFlags2 etapa   = VK_PIPELINE_STAGE_2_NONE;
	VkAccessFlags2        acceso  = VK_ACCESS_2_NONE;
	VkImageLayout         layout  = VK_IMAGE_LAYOUT_UNDEFINED;
	bool                  escribe = false;
};
// Usos tipicos (para no repetir mascaras en cada pase).
[[nodiscard]] inline Uso UsoColorEscritura() {
	return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
	        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true};
}
[[nodiscard]] inline Uso UsoDepthEscritura() {
	return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
	        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
	        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, true};
}
[[nodiscard]] inline Uso UsoMuestreo(VkImageLayout l = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
	return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
	            VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
	        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, l, false};
}
[[nodiscard]] inline Uso UsoStorage(bool escribe, VkImageLayout l = VK_IMAGE_LAYOUT_GENERAL) {
	return {VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
	            VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
	        escribe ? (VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT)
	                : VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
	        l, escribe};
}
[[nodiscard]] inline Uso UsoIndirecto() {
	return {VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT,
	        VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT, VK_IMAGE_LAYOUT_UNDEFINED, false};
}

// Lo que un tramo de una lista usa. `imagen` nula = un bufer o memoria del juego (barrera de memoria global).
// `salida`: el estado en que lo deja el tramo si no es `uso` (un pase que pinta y luego lo deja para muestreo).
struct Recurso {
	uint64_t                clave  = 0; // identidad estable: direccion del juego del RT/bufer, o el VkImage
	VkImage                 imagen = VK_NULL_HANDLE;
	VkImageSubresourceRange rango  = {VK_IMAGE_ASPECT_COLOR_BIT, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
	Uso                     uso;
	bool                    con_salida = false;
	Uso                     salida;
	void*                   emu = nullptr; // (hibrido) el VulkanImage del emulador: su `state` lleva el layout entre pases
	// (limpieza-pura) La transicion la hace el EMULADOR (Ganchos::transitar, su maquina de estados, tambien por subrecurso)
	// en vez de una barrera de aqui; `clave` = direccion del juego de la imagen. Si no puede (imagen ya destruida), el
	// tramo que la declara NO se ejecuta (nunca una VkImage muerta).
	bool                    transito_emu = false;
	// (sombras-puras) con transito_emu: 0 = imagen por direccion (`clave`, limpieza-pura); 1 = textura FIJADA de la cache
	// (sombras-tex: `clave` = ImageId, indice | generacion << 32) a SHADER_READ_ONLY.
	uint8_t                 emu_tipo = 0;
};

// ======================================================================================================================
// Ganchos del integrador (el emulador en hibrido). Todos opcionales; nulo = lo de este modulo (modo PROPIO).
// ======================================================================================================================
struct Ganchos {
	void* u = nullptr;
	// HIBRIDO: ejecuta estos bufferes SECUNDARIOS en el primario del emulador, en su sitio (vkCmdExecuteCommands, fuera
	// de una instancia de render: el integrador cierra la suya antes). Nulo: modo PROPIO (primarios + vkQueueSubmit2).
	void (*ejecutar)(void* u, const VkCommandBuffer* cbs, uint32_t n) = nullptr;
	// HIBRIDO, opcional: graba las barreras entre pases DIRECTAMENTE en el primario del emulador (vkCmdPipelineBarrier2,
	// fuera de una instancia de render), sin un secundario por tramo. Nulo: un secundario de barreras del que envia.
	void (*barrera)(void* u, const VkDependencyInfo* d) = nullptr;
	// RELEASE_MEM del juego (etiqueta de fin de pipe): escribir `valor` (size 4/8) cuando la GPU termine lo de delante.
	// Hibrido: E1 (DeferLabelWrite con allow_e1). Nulo en PROPIO: se escribe al llegar la GPU (Sondear).
	void (*etiqueta)(void* u, uint64_t addr, uint64_t valor, uint32_t size) = nullptr;
	// WRITE_DATA del juego (al llegar el CP, sin esperar a la GPU). Nulo: memcpy en su sitio.
	void (*escribir)(void* u, uint64_t addr, uint64_t valor, uint32_t size) = nullptr;
	// WAIT_REG_MEM del juego: devolver cuando (mem & mask) func ref. Hibrido: la sombra de E1. Nulo: espera en memoria.
	// true = cumplida; false = aun no: en HIBRIDO Enviar devuelve false (el DCB se suspende como en un WAIT_REG_MEM y se
	// reanuda en ese paso), en PROPIO se vuelve a preguntar.
	bool (*esperar)(void* u, uint64_t addr, uint64_t ref, uint64_t mask, uint32_t func, uint32_t size) = nullptr;
	// GPU: una marca que, completada, implica todo lo ejecutado/enviado hasta ahora (hibrido: scheduler.CurrentTick()),
	// si ya se completo, y esperar a ella. Nulos: la linea de tiempo propia.
	uint64_t (*marca)(void* u)                   = nullptr;
	bool     (*completada)(void* u, uint64_t m)  = nullptr;
	void     (*esperar_gpu)(void* u, uint64_t m) = nullptr;
	// Estado de un recurso entre pases (hibrido: VulkanImage::state del emulador, para que las barreras casen con las del
	// traductor). Devuelve false si no lo conoce (se usa el seguimiento propio). Nulos: seguimiento propio.
	bool (*leer_estado)(void* u, const Recurso& r, Uso* out)      = nullptr;
	void (*fijar_estado)(void* u, const Recurso& r, const Uso* in) = nullptr;
	// (limpieza-pura) Recurso::transito_emu: transicion de la imagen al layout/acceso de r.uso en el primario del emulador.
	bool (*transitar)(void* u, const Recurso& r) = nullptr;
	// PROPIO: cerrojo de la cola (GraphicContext::queue_mutex) y semaforos extra del envio (p. ej. MasterSemaphore).
	void (*cola)(void* u, bool bloquear)                                                    = nullptr;
	uint32_t (*semaforos)(void* u, VkSemaphoreSubmitInfo* esperas, VkSemaphoreSubmitInfo* senal) = nullptr; // (bits 0-7 esperas, 8-15 senales)
};

// El dispositivo (lo pone el integrador una vez, desde GraphicContext: device, allocator, queue_family, queue).
struct Dispositivo {
	VkDevice     device    = VK_NULL_HANDLE;
	VmaAllocator allocator = nullptr;
	uint32_t     familia   = 0;
	VkQueue      cola      = VK_NULL_HANDLE;
};

// ======================================================================================================================
// Contadores y medida
// ======================================================================================================================
enum Cuenta : uint32_t {
	CListas,          // listas enviadas
	CTramos,          // bufferes de comandos (tramos) ejecutados/enviados
	CBarreras,        // barreras de imagen + memoria emitidas
	CBarrerasCb,      // bufferes de barreras grabados por el que envia
	CEtiquetas,       // RELEASE_MEM ejecutadas en su sitio
	CEscrituras,      // WRITE_DATA
	CEsperas,         // WAIT_REG_MEM
	CEsperaListaNs,   // el que envia esperando a que una lista se cierre (grabacion sin terminar)
	CEsperaMemNs,     // ... en WAIT_REG_MEM
	CEsperaRecicNs,   // hilos de grabacion esperando a la GPU para reciclar su pool
	CEnviarNs,        // ns dentro de Enviar (el hilo que envia)
	CAltas,           // altas fusionadas en las caches
	CDuplicados,      // altas repetidas (otra lista ya lo tenia): descartadas
	CDestruidos,      // descartes destruidos (GPU terminada)
	CPublicaciones,   // instantaneas publicadas
	CSubidaBytes,     // bytes subidos por el anillo
	CDesbordes,       // peticiones que no cabian en el anillo
	CEnvios,          // vkQueueSubmit2 (modo propio)
	CSalvaguardas,    // esperas que pasaron de 50 ms (siguen, pero se cuentan)
	CSuspensiones,    // (hibrido) Enviar parado en un WAIT_REG_MEM no cumplido (se reanuda)
	CTramosDcb,       // (hibrido) tramos de DCB sustituidos por su lista (TomarTramo)
	CTramosRech,      // ... asociados pero rechazados (palabras distintas / no cabe en el bloque)
	CTramosViejos,    // ... asociados y nunca llegados (DCB no enviado): descartados al pasar 2 fotogramas
	Cuentas
};
inline std::atomic<uint64_t> g_c[Cuentas] {};
inline void Suma(Cuenta c, uint64_t n = 1) { g_c[c].fetch_add(n, std::memory_order_relaxed); }
inline uint64_t AhoraNs() noexcept {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
	                                 std::chrono::steady_clock::now().time_since_epoch())
	                                 .count());
}

// ======================================================================================================================
// Estado global
// ======================================================================================================================
constexpr uint32_t K         = 3;  // fotogramas en vuelo (pools y anillos)
constexpr uint32_t MaxRanuras = 64;

inline Dispositivo           g_dev;
inline Ganchos               g_g;
inline std::atomic<bool>     g_listo {false};
// (12-12) desglose de lo que rodea a una Llamada (ancla de sombras puras): 0 cb nuevo, 1 fin de cb, 2 EndRendering del
// emulador, 3 vkCmdExecuteCommands, 4 InvalidateGraphicsState (2..4 los suma el pegamento del emulador con t_en_llamada)
constexpr int                kAnclaPartes = 5;
inline std::atomic<uint64_t> g_ancla_ns[kAnclaPartes] {};
inline thread_local bool     t_en_llamada = false;
inline std::atomic<uint64_t> g_fot {K}; // fotograma del que envia (empieza en K: ningun reciclado espera al principio)
inline std::atomic<uint64_t> g_fin_fot[K] {}; // marca de GPU al acabar cada fotograma (por indice)

// Linea de tiempo propia (modo PROPIO).
inline VkSemaphore           g_tl = VK_NULL_HANDLE;
inline std::atomic<uint64_t> g_tl_valor {0};      // ultimo valor senalado (enviado)
inline std::mutex            g_cola_propia;       // si no hay gancho `cola`

// Las llamadas de este modulo (y las de los pases sobre SUS bufferes) van DIRECTAS al driver: los vkCmd* del dispatcher
// por defecto pasan por KYTY_VULKAN_RECORDING (local/vulkan-recording.h) cuando el hilo tiene productor (el de render),
// y un secundario propio no es de ese flujo. Solo `ejecutar` / `barrera` (sobre el primario del emulador) usan el normal.
[[nodiscard]] inline const vk::detail::DispatchLoaderDynamic& D() { return LocalVulkanRecording::DirectDispatch(); }
// Para los pases: el dispatcher con que grabar en Comandos(l).
[[nodiscard]] inline const vk::detail::DispatchLoaderDynamic& Vk() { return D(); }

[[nodiscard]] inline uint64_t Marca() {
	if (g_g.marca != nullptr) return g_g.marca(g_g.u);
	return g_tl_valor.load(std::memory_order_acquire);
}
[[nodiscard]] inline bool Completada(uint64_t m) {
	if (m == 0) return true;
	if (g_g.completada != nullptr) return g_g.completada(g_g.u, m);
	uint64_t v = 0;
	if (g_tl == VK_NULL_HANDLE || D().vkGetSemaphoreCounterValue(g_dev.device, g_tl, &v) != VK_SUCCESS) return false;
	return v >= m;
}
inline void EsperarGpu(uint64_t m) {
	if (m == 0 || Completada(m)) return;
	if (g_g.esperar_gpu != nullptr) {
		g_g.esperar_gpu(g_g.u, m);
		return;
	}
	VkSemaphoreWaitInfo w {};
	w.sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
	w.semaphoreCount = 1;
	w.pSemaphores    = &g_tl;
	w.pValues        = &m;
	(void)D().vkWaitSemaphores(g_dev.device, &w, UINT64_MAX);
}
[[nodiscard]] inline bool Hibrido() { return g_g.ejecutar != nullptr; }
struct Lote;
inline bool LoteVacio();
// La marca que, completada, cubre todo lo ejecutado hasta ahora: hibrido = el tick abierto del emulador
// (CommandScheduler::CurrentTick, el del buffer que graba ahora); propio = el ultimo enviado, o el siguiente si hay lote.
[[nodiscard]] inline uint64_t MarcaEjecutado() { return Marca() + (Hibrido() || LoteVacio() ? 0u : 1u); }

// ======================================================================================================================
// (1) Ranuras de grabacion: un VkCommandPool por hilo y por fotograma en vuelo + anillo de subida por hilo
// ======================================================================================================================
struct PorFot {
	VkCommandPool                pool = VK_NULL_HANDLE;
	std::vector<VkCommandBuffer> cbs;      // reutilizados tras vkResetCommandPool
	uint32_t                     usados = 0;
	std::atomic<uint64_t>        sello {0}; // fotograma del que envia con que se uso por ultima vez (sombras17: atomico, lo lee TodoHecho desde otro hilo)
	std::atomic<uint32_t>        pendientes {0}; // listas de este trozo abiertas o sin enviar
	std::atomic<uint64_t>        marca_gpu {0};  // la mayor marca de GPU de lo enviado desde aqui
	uint64_t                     cursor = 0;     // anillo: bytes usados de este trozo
	// (12-08) Lo que las listas de este trozo tomaron prestado (p. ej. VkBuffer de MALLA-NATIVA fijados por LeerListo): se
	// devuelve al reciclar el trozo, con sus listas enviadas/descartadas y la GPU pasada de marca_gpu. Con cerrojo: una
	// lista puede grabarse en un hilo distinto del dueno del trozo (rn-sombras cierra el ambito en otro hilo).
	std::mutex                                       sueltas_mx;
	std::vector<std::pair<void (*)(void*), void*>>   sueltas;
};
struct Ranura {
	std::atomic<bool>     viva {false};
	std::thread::id       hilo;
	PorFot                f[K];
	// anillo de subida (K trozos de g_anillo_bytes)
	VkBuffer              anillo     = VK_NULL_HANDLE;
	VmaAllocation         anillo_mem = nullptr;
	uint8_t*              anillo_cpu = nullptr;
	VkDeviceAddress       anillo_bda = 0;
	bool                  anillo_ok  = false;
	// medida (la escribe su hilo, la lee el informe)
	std::atomic<uint64_t> ns_grab {0}, listas {0}, cbs_n {0};
	uint64_t              prev_ns = 0, prev_listas = 0;
};
inline Ranura                g_ran[MaxRanuras];
inline std::atomic<uint32_t> g_ran_n {0};
inline thread_local int      t_ran = -1;

inline void CrearAnillo(Ranura& r) {
	if (g_dev.allocator == nullptr) return;
	VkBufferCreateInfo b {};
	b.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	b.size  = g_anillo_bytes * K;
	b.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
	          VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
	          VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
	b.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	VmaAllocationCreateInfo a {};
	// (vram2, 12-07) En RAM del sistema, no en ReBAR: 10 hilos x 3 x 8 MiB = 240 MiB de VRAM "sin dueno" para ~0.01 MB/fot
	// de subida (log 20261207-194541-324). KYTY_RN_ENVIO_ANILLO_VRAM=1 vuelve a dejar elegir a VMA (ReBAR).
	static const bool en_vram = [] { const char* e = std::getenv("KYTY_RN_ENVIO_ANILLO_VRAM"); return e != nullptr && e[0] == '1'; }();
	a.usage = en_vram ? VMA_MEMORY_USAGE_AUTO : VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
	a.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VmaAllocationInfo info {};
	if (vmaCreateBuffer(g_dev.allocator, &b, &a, &r.anillo, &r.anillo_mem, &info) != VK_SUCCESS) return;
	r.anillo_cpu = static_cast<uint8_t*>(info.pMappedData);
	VkBufferDeviceAddressInfo d {};
	d.sType      = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
	d.buffer     = r.anillo;
	r.anillo_bda = D().vkGetBufferDeviceAddress(g_dev.device, &d);
	r.anillo_ok  = r.anillo_cpu != nullptr;
}

// Ranuras de hilos que terminaron (las reusa otro hilo: sus pools solo los toca su dueno, y el dueno ya no existe).
inline std::mutex            g_ran_libres_mx;
inline std::vector<uint32_t> g_ran_libres;
struct SueltaRanura {
	~SueltaRanura() {
		if (t_ran < 0) return;
		std::lock_guard lk(g_ran_libres_mx);
		g_ran_libres.push_back(static_cast<uint32_t>(t_ran));
	}
};
inline thread_local SueltaRanura t_suelta;

// La ranura del hilo que llama (se crea al primer uso: pools K + anillo; una vez por hilo).
[[nodiscard]] inline Ranura* MiRanura() {
	if (t_ran >= 0) return &g_ran[t_ran];
	if (!g_listo.load(std::memory_order_acquire)) return nullptr;
	{
		std::lock_guard lk(g_ran_libres_mx);
		if (!g_ran_libres.empty()) {
			t_ran = static_cast<int>(g_ran_libres.back());
			g_ran_libres.pop_back();
			(void)&t_suelta; // (registra el destructor del hilo)
			g_ran[t_ran].hilo = std::this_thread::get_id();
			return &g_ran[t_ran];
		}
	}
	const uint32_t i = g_ran_n.fetch_add(1, std::memory_order_relaxed);
	if (i >= MaxRanuras) return nullptr;
	Ranura& r = g_ran[i];
	r.hilo    = std::this_thread::get_id();
	for (auto& f: r.f) {
		VkCommandPoolCreateInfo p {};
		p.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		p.flags            = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
		p.queueFamilyIndex = g_dev.familia;
		(void)D().vkCreateCommandPool(g_dev.device, &p, nullptr, &f.pool);
	}
	CrearAnillo(r);
	r.viva.store(true, std::memory_order_release);
	t_ran = static_cast<int>(i);
	(void)&t_suelta;
	return &r;
}

inline std::atomic<uint64_t> g_c_salv_trozo {0};
// El trozo del fotograma actual de la ranura; al cambiar de fotograma lo recicla (espera a que se hayan enviado sus
// listas y a que la GPU las haya acabado: normalmente ya, K = 3 fotogramas despues).
// sin_esperar (sombras puras): si el trozo aun tiene listas sin enviar o la GPU no acabo con el, nulo (sin esperar).
[[nodiscard]] inline PorFot* TrozoSiListo(Ranura& r, uint32_t* idx_out, bool sin_esperar);
[[nodiscard]] inline PorFot& Trozo(Ranura& r, uint32_t* idx_out) { return *TrozoSiListo(r, idx_out, false); }
[[nodiscard]] inline PorFot* TrozoSiListo(Ranura& r, uint32_t* idx_out, bool sin_esperar) {
	const uint64_t fot = g_fot.load(std::memory_order_acquire);
	const uint32_t idx = static_cast<uint32_t>(fot % K);
	PorFot&        f   = r.f[idx];
	*idx_out           = idx;
	if (f.sello.load(std::memory_order_relaxed) != fot) {
		if (sin_esperar && (f.pendientes.load(std::memory_order_acquire) != 0 || !Completada(f.marca_gpu.load(std::memory_order_acquire))))
			return nullptr;
		const uint64_t t0 = AhoraNs();
		bool salv = false;
		while (f.pendientes.load(std::memory_order_acquire) != 0) { // (listas de hace K fotogramas sin enviar: raro)
			if (!salv && AhoraNs() - t0 > 50'000'000) {
				salv = true;
				g_c_salv_trozo.fetch_add(1, std::memory_order_relaxed);
			}
			std::this_thread::yield();
		}
		EsperarGpu(f.marca_gpu.load(std::memory_order_acquire));
		{ // (12-08) la GPU ya acabo todo lo de este trozo: lo prestado vuelve
			std::vector<std::pair<void (*)(void*), void*>> v;
			{
				std::lock_guard lk(f.sueltas_mx);
				v.swap(f.sueltas);
			}
			for (const auto& [fn, p]: v) fn(p);
		}
		const uint64_t dt = AhoraNs() - t0;
		if (dt > 2000) Suma(CEsperaRecicNs, dt);
		if (f.pool != VK_NULL_HANDLE) (void)D().vkResetCommandPool(g_dev.device, f.pool, 0);
		f.usados = 0;
		f.cursor = 0;
		f.sello.store(fot, std::memory_order_release);
	}
	return &f;
}

[[nodiscard]] inline VkCommandBuffer NuevoCb(PorFot& f, bool secundario) {
	if (f.usados == f.cbs.size()) {
		VkCommandBufferAllocateInfo a {};
		a.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		a.commandPool        = f.pool;
		a.level              = secundario ? VK_COMMAND_BUFFER_LEVEL_SECONDARY : VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		a.commandBufferCount = 1;
		VkCommandBuffer cb   = VK_NULL_HANDLE;
		if (D().vkAllocateCommandBuffers(g_dev.device, &a, &cb) != VK_SUCCESS) return VK_NULL_HANDLE;
		f.cbs.push_back(cb);
	}
	VkCommandBuffer                cb = f.cbs[f.usados++];
	VkCommandBufferInheritanceInfo h {};
	h.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
	VkCommandBufferBeginInfo b {};
	b.sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	b.flags            = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	b.pInheritanceInfo = secundario ? &h : nullptr;
	if (D().vkBeginCommandBuffer(cb, &b) != VK_SUCCESS) return VK_NULL_HANDLE; // (sin grabar: el pase va por su camino)
	return cb;
}
// (Un hibrido y un propio no se mezclan: el nivel lo decide el modo al arrancar; un cambio de modo vacia los pools en
// el siguiente reciclado. Los bufferes de un pool son todos del mismo nivel porque el modo no cambia en marcha.)

// ======================================================================================================================
// (2) Caches con instantanea por fotograma
// ======================================================================================================================
struct Valor {
	uint64_t a = 0, b = 0;
};
class Cache;
struct AltaCache {
	Cache*   cache;
	uint64_t clave;
	Valor    v;
};

// ======================================================================================================================
// Listas (una por job / pase) y sus pasos
// ======================================================================================================================
// (12-10zd) Llamada: en el hilo que ENVIA (hibrido: el de render, en el sitio de la lista en la DCB) se graba un secundario
// nuevo con fn(arg, cb) y se ejecuta ahi (true = grabo algo). Para lo que solo el hilo de render puede resolver (cache).
enum class TipoPaso : uint8_t { Comandos, Etiqueta, Escribir, Esperar, Llamada };
struct Paso {
	TipoPaso        tipo = TipoPaso::Comandos;
	uint32_t        size = 4, func = 3;
	VkCommandBuffer cb   = VK_NULL_HANDLE;
	uint32_t        rec_ini = 0, rec_n = 0; // recursos que declara este tramo (antes de sus comandos)
	uint64_t        addr = 0, valor = 0, mask = ~0ull;
};
struct Lista {
	const char*           nombre = "";
	Ranura*               ran    = nullptr;
	uint32_t              idx    = 0;
	std::vector<Paso>     pasos;
	std::vector<Recurso>  recursos;
	std::vector<AltaCache> altas;
	uint32_t              rec_pend = 0;          // primer recurso aun sin tramo
	VkCommandBuffer       abierto  = VK_NULL_HANDLE; // tramo en grabacion
	uint64_t              t_abierta = 0;
	std::atomic<int>      estado {0};            // 0 grabando, 1 cerrada, 2 enviada
	bool                  secundario = true;
	uint32_t              siguiente  = 0;     // (el que envia) primer paso sin ejecutar: Enviar se reanuda aqui
	bool                  fusionada  = false;
	uint64_t              t_envio_ns = 0;
	uint32_t              garantia   = 0; // (12-09m) draws que el juego ya NO emite: si la lista no se ejecuta, se pierden
	// (escena-pura 10) VARIOS TRAMOS EN UNA LISTA: cortes[i] = primer paso DESPUES del segmento i (Segmento). Cada segmento
	// se asocia a su sitio de la DCB (AsociarTramos) y el hilo de render ejecuta SOLO sus pasos al llegar ahi (TomarTramo
	// fija [siguiente, hasta)). La lista vuelve a la reserva cuando todos sus segmentos se ejecutaron o se soltaron.
	std::vector<uint32_t> cortes;
	uint32_t              hasta      = ~0u;
	bool                  segmentada = false;
	std::atomic<uint32_t> seg_pend {0};
};
// (12-09m) DRAWS PERDIDOS: listas con garantia (el juego dejo de emitir esos draws) que no se ejecutaron entera (descartada
// tras el ancla, tramo rechazado/viejo, recurso que no se pudo transitar). Tiene que ser 0; quien pone la garantia lo
// lee y, si sube, devuelve todo al juego.
inline std::atomic<uint64_t> g_draws_perdidos {0}, g_listas_perdidas {0};
inline void Perdida(Lista* l) {
	if (l == nullptr || l->garantia == 0) return;
	g_draws_perdidos.fetch_add(l->garantia, std::memory_order_relaxed);
	g_listas_perdidas.fetch_add(1, std::memory_order_relaxed);
	l->garantia = 0;
}

class Cache {
public:
	using Destruir = void (*)(void* u, uint64_t clave, Valor v);
	explicit Cache(const char* nombre, Destruir destruir = nullptr, void* u = nullptr)
	    : m_nombre(nombre), m_destruir(destruir), m_u(u) {}
	Cache(const Cache&)            = delete;
	Cache& operator=(const Cache&) = delete;

	// Cualquier hilo, SIN CERROJO: la instantanea publicada (inmutable hasta el siguiente fotograma) y, si se da la
	// lista, sus propias altas (lo que este mismo pase creo).
	[[nodiscard]] bool Buscar(uint64_t clave, const Lista* l, Valor* out) const {
		if (clave == 0) return false;
		if (const Tabla* t = m_pub.load(std::memory_order_acquire); t != nullptr) {
			for (uint32_t i = Hash(clave) & t->mask;; i = (i + 1) & t->mask) {
				const Entrada& e = t->e[i];
				if (e.clave == clave) {
					*out = e.v;
					return true;
				}
				if (e.clave == 0) break;
			}
		}
		if (l != nullptr)
			for (const AltaCache& a: l->altas)
				if (a.cache == this && a.clave == clave) {
					*out = a.v;
					return true;
				}
		return false;
	}
	[[nodiscard]] const char* Nombre() const { return m_nombre; }

	// --- solo el hilo que envia ---
	void Fusionar(uint64_t clave, Valor v, uint64_t fot) {
		Valor ya {};
		bool  dup = Buscar(clave, nullptr, &ya);
		if (!dup)
			for (const auto& n: m_nuevas)
				if (n.clave == clave) {
					dup = true;
					ya  = n.v;
					break;
				}
		if (dup) {
			Suma(CDuplicados);
			if (ya.a != v.a || ya.b != v.b) m_descartes.push_back({clave, v, fot});
			return;
		}
		m_nuevas.push_back({clave, v});
		Suma(CAltas);
	}
	void Publicar(uint64_t fot) {
		// descartes y tablas viejas: cuando la GPU acabo el fotograma en que se usaron (K atras)
		while (!m_descartes.empty() && m_descartes.front().fot + K <= fot &&
		       Completada(g_fin_fot[m_descartes.front().fot % K].load(std::memory_order_acquire))) {
			if (m_destruir != nullptr) m_destruir(m_u, m_descartes.front().clave, m_descartes.front().v);
			m_descartes.pop_front();
			Suma(CDestruidos);
		}
		while (!m_viejas.empty() && m_viejas.front().fot + K <= fot) {
			std::free(m_viejas.front().t);
			m_viejas.pop_front();
		}
		if (m_nuevas.empty()) return;
		const Tabla*   vieja = m_pub.load(std::memory_order_relaxed);
		const uint32_t n     = (vieja != nullptr ? vieja->n : 0) + static_cast<uint32_t>(m_nuevas.size());
		uint32_t       cap   = 64;
		while (cap < n * 2) cap <<= 1u;
		auto* t = static_cast<Tabla*>(std::calloc(1, sizeof(Tabla) + sizeof(Entrada) * cap));
		if (t == nullptr) return;
		t->mask = cap - 1;
		t->n    = n;
		auto meter = [t](uint64_t c, Valor v) {
			for (uint32_t i = Hash(c) & t->mask;; i = (i + 1) & t->mask)
				if (t->e[i].clave == 0) {
					t->e[i] = {c, v};
					return;
				}
		};
		if (vieja != nullptr)
			for (uint32_t i = 0; i <= vieja->mask; ++i)
				if (vieja->e[i].clave != 0) meter(vieja->e[i].clave, vieja->e[i].v);
		for (const auto& e: m_nuevas) meter(e.clave, e.v);
		m_nuevas.clear();
		m_pub.store(t, std::memory_order_release);
		if (vieja != nullptr) m_viejas.push_back({const_cast<Tabla*>(vieja), fot});
		Suma(CPublicaciones);
	}
	[[nodiscard]] uint32_t Tamano() const {
		const Tabla* t = m_pub.load(std::memory_order_acquire);
		return t != nullptr ? t->n : 0;
	}

private:
	struct Entrada {
		uint64_t clave;
		Valor    v;
	};
	struct Tabla {
		uint32_t mask, n;
		Entrada  e[1];
	};
	struct Nueva {
		uint64_t clave;
		Valor    v;
	};
	struct Descarte {
		uint64_t clave;
		Valor    v;
		uint64_t fot;
	};
	struct Vieja {
		Tabla*   t;
		uint64_t fot;
	};
	[[nodiscard]] static uint32_t Hash(uint64_t c) { return static_cast<uint32_t>((c * 0x9E3779B97F4A7C15ull) >> 32u); }
	const char*          m_nombre;
	Destruir             m_destruir;
	void*                m_u;
	std::atomic<Tabla*>  m_pub {nullptr};
	std::vector<Nueva>   m_nuevas;
	std::deque<Descarte> m_descartes;
	std::deque<Vieja>    m_viejas;
};
inline std::vector<Cache*> g_caches; // (las registra Registrar; solo el que envia las recorre)
inline void Registrar(Cache& c) { g_caches.push_back(&c); }

// ======================================================================================================================
// API PARA LOS PASES (hilo del job que graba la lista; sin cerrojos salvo el alta/baja de listas)
// ======================================================================================================================
inline std::mutex          g_libres_mx;
inline std::vector<Lista*> g_libres;

// Abre una lista para el pase `nombre` (cadena estatica) en el hilo actual. Nulo: apagado o sin dispositivo (el pase
// sigue por el camino de siempre).
[[nodiscard]] inline Lista* Abrir(const char* nombre, bool sin_esperar = false) {
	if (Modo() == 0 || !g_listo.load(std::memory_order_acquire)) return nullptr;
	Ranura* r = MiRanura();
	if (r == nullptr) return nullptr;
	uint32_t idx = 0;
	PorFot*  fp  = TrozoSiListo(*r, &idx, sin_esperar);
	if (fp == nullptr) return nullptr; // (sin_esperar: el pase va por el camino de siempre)
	PorFot&  f   = *fp;
	Lista*   l   = nullptr;
	{
		std::lock_guard lk(g_libres_mx);
		if (!g_libres.empty()) {
			l = g_libres.back();
			g_libres.pop_back();
		}
	}
	if (l == nullptr) l = new Lista;
	l->nombre = nombre;
	l->ran    = r;
	l->idx    = idx;
	l->pasos.clear();
	l->recursos.clear();
	l->altas.clear();
	l->rec_pend   = 0;
	l->garantia   = 0;
	l->siguiente  = 0;
	l->cortes.clear();
	l->hasta      = ~0u;
	l->segmentada = false;
	l->seg_pend.store(0, std::memory_order_relaxed);
	l->fusionada  = false;
	l->t_envio_ns = 0;
	l->abierto    = VK_NULL_HANDLE;
	l->secundario = Hibrido();
	l->t_abierta  = AhoraNs();
	l->estado.store(0, std::memory_order_relaxed);
	f.pendientes.fetch_add(1, std::memory_order_acq_rel);
	return l;
}

// Declara un recurso que usa el SIGUIENTE tramo de comandos (las barreras las pone el que envia, antes de ese tramo).
inline void Usa(Lista* l, const Recurso& r) {
	if (l == nullptr) return;
	if (l->abierto != VK_NULL_HANDLE) { // (declarado a mitad de tramo: cierra el tramo para ponerle su barrera delante)
		(void)D().vkEndCommandBuffer(l->abierto);
		l->abierto = VK_NULL_HANDLE;
	}
	l->recursos.push_back(r);
}

// El buffer de comandos donde grabar ahora (abre un tramo nuevo si hace falta). Secundario en hibrido, primario en propio.
[[nodiscard]] inline VkCommandBuffer Comandos(Lista* l) {
	if (l == nullptr) return VK_NULL_HANDLE;
	if (l->abierto != VK_NULL_HANDLE) return l->abierto;
	PorFot& f = l->ran->f[l->idx];
	VkCommandBuffer cb = NuevoCb(f, l->secundario);
	if (cb == VK_NULL_HANDLE) return VK_NULL_HANDLE;
	Paso p;
	p.tipo    = TipoPaso::Comandos;
	p.cb      = cb;
	p.rec_ini = l->rec_pend;
	p.rec_n   = static_cast<uint32_t>(l->recursos.size()) - l->rec_pend;
	l->rec_pend = static_cast<uint32_t>(l->recursos.size());
	l->pasos.push_back(p);
	l->abierto = cb;
	l->ran->cbs_n.fetch_add(1, std::memory_order_relaxed);
	return cb;
}

inline void CerrarTramo(Lista* l) {
	if (l->abierto != VK_NULL_HANDLE) {
		(void)D().vkEndCommandBuffer(l->abierto);
		l->abierto = VK_NULL_HANDLE;
	}
}
// (12-10zd) paso Llamada (ver TipoPaso): fn(arg, cb) en el hilo que envia, en este punto de la lista.
using FnLlamada = bool (*)(void* arg, VkCommandBuffer cb);
inline void Llamada(Lista* l, FnLlamada fn, void* arg) {
	if (l == nullptr || fn == nullptr) return;
	CerrarTramo(l);
	Paso p;
	p.tipo = TipoPaso::Llamada, p.addr = reinterpret_cast<uint64_t>(fn), p.valor = reinterpret_cast<uint64_t>(arg);
	l->pasos.push_back(p);
}
// RELEASE_MEM del juego (etiqueta de fin de pipe) en este punto de la lista.
inline void Etiqueta(Lista* l, uint64_t addr, uint64_t valor, uint32_t size) {
	if (l == nullptr) return;
	CerrarTramo(l);
	Paso p;
	p.tipo = TipoPaso::Etiqueta, p.addr = addr, p.valor = valor, p.size = size;
	l->pasos.push_back(p);
}
// WRITE_DATA del juego en este punto.
inline void Escribir(Lista* l, uint64_t addr, uint64_t valor, uint32_t size) {
	if (l == nullptr) return;
	CerrarTramo(l);
	Paso p;
	p.tipo = TipoPaso::Escribir, p.addr = addr, p.valor = valor, p.size = size;
	l->pasos.push_back(p);
}
// WAIT_REG_MEM del juego en este punto (func como el PM4: 0 siempre, 1 <, 2 <=, 3 ==, 4 !=, 5 >=, 6 >).
inline void Esperar(Lista* l, uint64_t addr, uint64_t ref, uint64_t mask, uint32_t func, uint32_t size) {
	if (l == nullptr) return;
	CerrarTramo(l);
	Paso p;
	p.tipo = TipoPaso::Esperar, p.addr = addr, p.valor = ref, p.mask = mask, p.func = func, p.size = size;
	l->pasos.push_back(p);
}

// Subida por el anillo del hilo (valido hasta que la GPU acabe este fotograma). cpu == nullptr: no cabe (el pase usa su
// camino de siempre o trocea).
struct Subida {
	void*           cpu    = nullptr;
	VkBuffer        bufer  = VK_NULL_HANDLE;
	VkDeviceSize    offset = 0;
	VkDeviceAddress bda    = 0;
};
[[nodiscard]] inline Subida Subir(Lista* l, uint64_t bytes, uint64_t alin = 16) {
	Subida s;
	if (l == nullptr || !l->ran->anillo_ok || bytes == 0) return s;
	PorFot&        f   = l->ran->f[l->idx];
	const uint64_t a   = alin < 16 ? 16 : alin;
	const uint64_t ini = (f.cursor + a - 1) & ~(a - 1);
	if (ini + bytes > g_anillo_bytes) {
		Suma(CDesbordes);
		return s;
	}
	f.cursor             = ini + bytes;
	const uint64_t total = g_anillo_bytes * l->idx + ini;
	s.cpu                = l->ran->anillo_cpu + total;
	s.bufer              = l->ran->anillo;
	s.offset             = total;
	s.bda                = l->ran->anillo_bda + total;
	Suma(CSubidaBytes, bytes);
	return s;
}

// Alta en una cache de algo que este pase creo (visible al instante para esta lista; para todos desde el siguiente
// fotograma, tras la fusion en el orden de envio).
inline void Alta(Lista* l, Cache& c, uint64_t clave, Valor v) {
	if (l == nullptr || clave == 0) return;
	l->altas.push_back({&c, clave, v});
}

// Fin de la grabacion de la lista (= el contador del job de 0xa04ed0 que espera 0xa18840).
inline void Cerrar(Lista* l) {
	if (l == nullptr) return;
	CerrarTramo(l);
	l->ran->ns_grab.fetch_add(AhoraNs() - l->t_abierta, std::memory_order_relaxed);
	l->ran->listas.fetch_add(1, std::memory_order_relaxed);
	l->estado.store(1, std::memory_order_release);
}

// (escena-pura 10) Cierra el segmento en curso de la lista: lo grabado desde el corte anterior es el segmento N (devuelve
// N). El siguiente Comandos(l) abre un buffer nuevo (cada segmento se ejecuta en su sitio de la DCB).
inline uint32_t Segmento(Lista* l) {
	if (l == nullptr) return 0;
	CerrarTramo(l);
	l->cortes.push_back(static_cast<uint32_t>(l->pasos.size()));
	return static_cast<uint32_t>(l->cortes.size() - 1);
}

inline void Liberar(Lista* l);
// (12-08) `fn(p)` se llamara cuando la GPU ya no pueda usar nada de la lista `l` (al reciclar su trozo: K fotogramas
// despues, con la lista enviada o descartada y su marca de GPU completada). Sin lista/ranura: la lista no se puede
// enviar nunca, se devuelve ya.
inline void AlReciclar(Lista* l, void (*fn)(void*), void* p) {
	if (fn == nullptr) return;
	if (l == nullptr || l->ran == nullptr || l->idx >= K) {
		fn(p);
		return;
	}
	PorFot&         f = l->ran->f[l->idx];
	std::lock_guard lk(f.sueltas_mx);
	f.sueltas.emplace_back(fn, p);
}
// (sombras17) ¿Ya no queda en la GPU nada grabado en los fotogramas <= `fot`? Cada trozo de cada ranura usado por ultima
// vez en un fotograma <= fot: todas sus listas enviadas o descartadas (pendientes 0) y su marca de GPU completada; un trozo
// ya reciclado para un fotograma posterior lo cumplio al reciclarse (Trozo espera lo mismo). No espera ni bloquea nada: se
// pregunta otra vez mas tarde. Para soltar recursos compartidos por muchas listas (cache de mallas de rn-sombras) sin
// depender de que el hilo dueno de cada ranura vuelva a grabar (AlReciclar solo llega al reciclar el trozo).
[[nodiscard]] inline bool TodoHecho(uint64_t fot) {
	const uint32_t n = std::min<uint32_t>(g_ran_n.load(std::memory_order_acquire), MaxRanuras);
	for (uint32_t i = 0; i < n; ++i) {
		Ranura& r = g_ran[i];
		for (auto& f: r.f) {
			const uint64_t s = f.sello.load(std::memory_order_acquire);
			if (s == 0 || s > fot) continue;
			if (f.pendientes.load(std::memory_order_acquire) != 0) return false;
			if (!Completada(f.marca_gpu.load(std::memory_order_acquire))) return false;
		}
	}
	return true;
}
// Una lista que NO se va a enviar (el pase volvio al camino de siempre a mitad): libera su trozo. Sus bufferes no se
// ejecutan nunca; el pool se recicla igual.
inline void SoltarSeg(Lista* l);
inline void Descartar(Lista* l) {
	if (l == nullptr) return;
	if (l->segmentada) return SoltarSeg(l); // (un segmento que no se ejecuta: el emulador traduce su PM4; los demas siguen)
	Perdida(l);
	CerrarTramo(l);
	l->estado.store(2, std::memory_order_relaxed);
	Liberar(l);
}

// ======================================================================================================================
// (3) EL QUE ENVIA
// ======================================================================================================================
struct Seguimiento { // estado por recurso (si el integrador no da leer_estado/fijar_estado)
	uint64_t clave;
	Uso      uso;
};
inline std::vector<Seguimiento> g_seg; // (solo el que envia)
inline Uso* SegBuscar(uint64_t clave) {
	for (auto& s: g_seg)
		if (s.clave == clave) return &s.uso;
	g_seg.push_back({clave, Uso {}});
	return &g_seg.back().uso;
}

[[nodiscard]] inline bool CumpleFunc(uint64_t v, uint64_t ref, uint64_t mask, uint32_t func) {
	v &= mask;
	switch (func) {
		case 0: return true;
		case 1: return v < ref;
		case 2: return v <= ref;
		case 3: return v == ref;
		case 4: return v != ref;
		case 5: return v >= ref;
		case 6: return v > ref;
		default: return true;
	}
}

// Etiquetas pendientes de la GPU (modo PROPIO).
struct EtiqPend {
	uint64_t addr, valor, marca;
	uint32_t size;
};
inline std::deque<EtiqPend> g_etiq;
inline void EscribirMem(uint64_t addr, uint64_t valor, uint32_t size) {
	if (addr < 0x10000 || (size != 4 && size != 8)) return;
	std::atomic_thread_fence(std::memory_order_release);
	std::memcpy(reinterpret_cast<void*>(addr), &valor, size);
}
// Escribe las etiquetas cuya GPU ya termino (en orden). Lo llama el que envia (y sus esperas).
inline void Sondear() {
	while (!g_etiq.empty() && Completada(g_etiq.front().marca)) {
		EscribirMem(g_etiq.front().addr, g_etiq.front().valor, g_etiq.front().size);
		g_etiq.pop_front();
	}
}

// El lote del envio (modo PROPIO): bufferes primarios acumulados hasta un paso que obliga a enviar.
struct Lote {
	std::vector<VkCommandBufferSubmitInfo> cbs;
};
inline Lote g_lote;
inline bool LoteVacio() { return g_lote.cbs.empty(); }
inline void EnviarLote() {
	if (g_lote.cbs.empty()) return;
	VkSemaphoreSubmitInfo esperas[8] {}, senales[9] {};
	uint32_t              nw = 0, ns = 0;
	if (g_g.semaforos != nullptr) {
		const uint32_t r = g_g.semaforos(g_g.u, esperas, senales);
		nw               = std::min<uint32_t>(r & 0xffu, 8u);
		ns               = std::min<uint32_t>((r >> 8u) & 0xffu, 8u);
	}
	const uint64_t v = g_tl_valor.load(std::memory_order_relaxed) + 1;
	senales[ns]       = {};
	senales[ns].sType     = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
	senales[ns].semaphore = g_tl;
	senales[ns].value     = v;
	senales[ns].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
	++ns;
	VkSubmitInfo2 s {};
	s.sType                    = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	s.waitSemaphoreInfoCount   = nw;
	s.pWaitSemaphoreInfos      = esperas;
	s.commandBufferInfoCount   = static_cast<uint32_t>(g_lote.cbs.size());
	s.pCommandBufferInfos      = g_lote.cbs.data();
	s.signalSemaphoreInfoCount = ns;
	s.pSignalSemaphoreInfos    = senales;
	if (g_g.cola != nullptr) g_g.cola(g_g.u, true);
	else g_cola_propia.lock();
	(void)D().vkQueueSubmit2(g_dev.cola, 1, &s, VK_NULL_HANDLE);
	if (g_g.cola != nullptr) g_g.cola(g_g.u, false);
	else g_cola_propia.unlock();
	g_tl_valor.store(v, std::memory_order_release);
	g_lote.cbs.clear();
	Suma(CEnvios);
}
inline void Ejecutar(VkCommandBuffer cb) {
	if (Hibrido()) {
		g_g.ejecutar(g_g.u, &cb, 1);
	} else {
		VkCommandBufferSubmitInfo i {};
		i.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
		i.commandBuffer = cb;
		g_lote.cbs.push_back(i);
	}
	Suma(CTramos);
}

inline std::atomic<uint64_t> g_tramos_sin_transito {0}; // (limpieza-pura) tramos no ejecutados: su imagen ya no estaba
// Las barreras que necesita un tramo segun lo que declara (y el estado de cada recurso que dejo lo de delante).
// false: un recurso con transito_emu no se pudo transitar (el tramo no se ejecuta).
inline bool Barreras(const Lista* l, const Paso& p) {
	if (p.rec_n == 0) return true;
	bool ok = true;
	VkImageMemoryBarrier2 img[32];
	uint32_t              ni = 0;
	VkMemoryBarrier2      mem {};
	mem.sType   = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
	bool hay_mem = false;
	for (uint32_t k = 0; k < p.rec_n; ++k) {
		const Recurso& r = l->recursos[p.rec_ini + k];
		if (r.transito_emu) {
			if (g_g.transitar == nullptr || !g_g.transitar(g_g.u, r)) ok = false;
			continue;
		}
		Uso            prev {};
		Uso*           seg = nullptr;
		if (g_g.leer_estado == nullptr || !g_g.leer_estado(g_g.u, r, &prev)) {
			seg  = SegBuscar(r.clave);
			prev = *seg;
		}
		const bool layout_cambia = r.imagen != VK_NULL_HANDLE && prev.layout != r.uso.layout;
		const bool riesgo        = prev.escribe || r.uso.escribe || layout_cambia;
		Uso        nuevo         = r.con_salida ? r.salida : r.uso;
		if (!riesgo) { // lectura tras lectura en el mismo layout: sin barrera, se suman las etapas (para el WAR de despues)
			nuevo.etapa |= prev.etapa;
			nuevo.acceso |= prev.acceso;
		} else {
			const VkPipelineStageFlags2 src_et = prev.etapa != VK_PIPELINE_STAGE_2_NONE ? prev.etapa
			                                                                            : VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
			const VkAccessFlags2        src_ac = prev.escribe ? prev.acceso : VK_ACCESS_2_NONE;
			if (r.imagen != VK_NULL_HANDLE && ni < 32) {
				VkImageMemoryBarrier2& b = img[ni++];
				b                        = {};
				b.sType                  = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
				b.srcStageMask           = src_et;
				b.srcAccessMask          = src_ac;
				b.dstStageMask           = r.uso.etapa;
				b.dstAccessMask          = r.uso.acceso;
				b.oldLayout              = prev.layout;
				b.newLayout              = r.uso.layout;
				b.srcQueueFamilyIndex    = VK_QUEUE_FAMILY_IGNORED;
				b.dstQueueFamilyIndex    = VK_QUEUE_FAMILY_IGNORED;
				b.image                  = r.imagen;
				b.subresourceRange       = r.rango;
			} else {
				mem.srcStageMask |= src_et;
				mem.srcAccessMask |= src_ac;
				mem.dstStageMask |= r.uso.etapa;
				mem.dstAccessMask |= r.uso.acceso;
				hay_mem = true;
			}
		}
		if (seg != nullptr) *seg = nuevo;
		if (g_g.fijar_estado != nullptr) g_g.fijar_estado(g_g.u, r, &nuevo);
	}
	if (ni == 0 && !hay_mem) return ok;
	VkDependencyInfo d {};
	d.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	d.memoryBarrierCount      = hay_mem ? 1u : 0u;
	d.pMemoryBarriers         = &mem;
	d.imageMemoryBarrierCount = ni;
	d.pImageMemoryBarriers    = img;
	Suma(CBarreras, ni + (hay_mem ? 1u : 0u));
	if (Hibrido() && g_g.barrera != nullptr) {
		g_g.barrera(g_g.u, &d);
		return ok;
	}
	// buffer de barreras del que envia (su propia ranura: pool por fotograma como cualquier otro hilo)
	Ranura* yo = MiRanura();
	if (yo == nullptr) return ok;
	uint32_t        idx = 0;
	PorFot&         f   = Trozo(*yo, &idx);
	VkCommandBuffer cb  = NuevoCb(f, Hibrido());
	if (cb == VK_NULL_HANDLE) return ok;
	D().vkCmdPipelineBarrier2(cb, &d);
	(void)D().vkEndCommandBuffer(cb);
	Ejecutar(cb);
	f.marca_gpu.store(std::max(f.marca_gpu.load(std::memory_order_relaxed), MarcaEjecutado()), std::memory_order_release);
	Suma(CBarrerasCb);
	return ok;
}

inline void InformeSiToca();
// (la lista deja de estar pendiente en su trozo y vuelve a la reserva; el llamador ya no la toca)
inline void Liberar(Lista* l) {
	l->ran->f[l->idx].pendientes.fetch_sub(1, std::memory_order_acq_rel);
	std::lock_guard lk(g_libres_mx);
	g_libres.push_back(l);
}

// Envia la lista `l` AHORA, en su sitio del orden del juego (el del DCB de su pase en 0xa18840 -> 0x911c90). Llamar
// siempre desde el mismo hilo (hibrido: el hilo de render del emulador al llegar a ese DCB; propio: el hilo de envio).
// true: enviada entera (la lista vuelve a la reserva: no tocarla mas). false (solo HIBRIDO): parada en un WAIT_REG_MEM
// no cumplido; volver a llamar con la misma lista cuando el emulador reanude ese DCB (sigue en el paso donde se paro).
inline bool Enviar(Lista* l) {
	if (l == nullptr) return true;
	const uint64_t t0 = AhoraNs();
	// 1) la grabacion terminada (como 0xa18840 espera el contador del job)
	if (l->estado.load(std::memory_order_acquire) != 1) {
		while (l->estado.load(std::memory_order_acquire) != 1) {
			Sondear();
			std::this_thread::yield();
		}
		const uint64_t dt = AhoraNs() - t0;
		Suma(CEsperaListaNs, dt);
		if (dt > 50'000'000) Suma(CSalvaguardas);
	}
	// 2) fusion de sus altas, en el orden de envio (una vez)
	if (!l->fusionada) {
		const uint64_t fot = g_fot.load(std::memory_order_relaxed);
		for (const AltaCache& a: l->altas) a.cache->Fusionar(a.clave, a.v, fot);
		l->fusionada = true;
	}
	// 3) sus pasos en orden (desde donde se quedo)
	const uint32_t fin_pasos = std::min<uint32_t>(l->hasta, static_cast<uint32_t>(l->pasos.size()));
	for (; l->siguiente < fin_pasos; ++l->siguiente) {
		const Paso& p = l->pasos[l->siguiente];
		switch (p.tipo) {
			case TipoPaso::Comandos:
				if (Barreras(l, p)) {
					Ejecutar(p.cb);
				} else {
					g_tramos_sin_transito.fetch_add(1, std::memory_order_relaxed);
					Perdida(l); // (12-09m: un tramo sin ejecutar de una lista con garantia)
				}
				break;
			case TipoPaso::Llamada: {
				// (12-10zd) secundario del que envia (su ranura, como Barreras), grabado y ejecutado aqui mismo
				Ranura* yo = MiRanura();
				if (yo == nullptr) break;
				uint32_t        idx = 0;
				PorFot&         f   = Trozo(*yo, &idx);
				const uint64_t  c0  = AhoraNs();
				VkCommandBuffer cb  = NuevoCb(f, Hibrido());
				g_ancla_ns[0].fetch_add(AhoraNs() - c0, std::memory_order_relaxed);
				if (cb == VK_NULL_HANDLE) break;
				const bool     hay = reinterpret_cast<FnLlamada>(p.addr)(reinterpret_cast<void*>(p.valor), cb);
				const uint64_t c1  = AhoraNs();
				(void)D().vkEndCommandBuffer(cb);
				g_ancla_ns[1].fetch_add(AhoraNs() - c1, std::memory_order_relaxed);
				if (hay) {
					t_en_llamada = true;
					Ejecutar(cb);
					t_en_llamada = false;
					f.marca_gpu.store(std::max(f.marca_gpu.load(std::memory_order_relaxed), MarcaEjecutado()), std::memory_order_release);
				}
				break;
			}
			case TipoPaso::Etiqueta:
				Suma(CEtiquetas);
				if (g_g.etiqueta != nullptr) {
					g_g.etiqueta(g_g.u, p.addr, p.valor, p.size);
				} else if (Hibrido()) {
					EscribirMem(p.addr, p.valor, p.size); // (sin gancho en hibrido: como hoy sin E1, al traducir)
				} else {
					EnviarLote(); // (la marca de lo de delante)
					g_etiq.push_back({p.addr, p.valor, g_tl_valor.load(std::memory_order_relaxed), p.size});
				}
				break;
			case TipoPaso::Escribir:
				Suma(CEscrituras);
				if (g_g.escribir != nullptr) g_g.escribir(g_g.u, p.addr, p.valor, p.size);
				else EscribirMem(p.addr, p.valor, p.size);
				break;
			case TipoPaso::Esperar: {
				if (!Hibrido()) EnviarLote(); // (lo de delante tiene que llegar a la GPU antes de esperar)
				const uint64_t w0   = AhoraNs();
				bool           salv = false;
				for (;;) {
					bool ok = false;
					if (g_g.esperar != nullptr) {
						ok = g_g.esperar(g_g.u, p.addr, p.valor, p.mask, p.func, p.size);
					} else {
						uint64_t v = 0;
						if (p.addr >= 0x10000)
							std::memcpy(&v, reinterpret_cast<const void*>(p.addr), p.size == 8 ? 8u : 4u);
						ok = p.addr < 0x10000 || CumpleFunc(v, p.valor, p.mask, p.func);
					}
					if (ok) break;
					if (Hibrido()) { // (el DCB se suspende aqui; el emulador lo reanuda y se vuelve a llamar)
						Suma(CSuspensiones);
						Suma(CEnviarNs, AhoraNs() - t0);
						return false;
					}
					Sondear();
					if (!salv && AhoraNs() - w0 > 50'000'000) {
						salv = true;
						Suma(CSalvaguardas);
					}
					_mm_pause();
					std::this_thread::yield();
				}
				Suma(CEsperas);
				Suma(CEsperaMemNs, AhoraNs() - w0);
				break;
			}
		}
	}
	// 4) su trozo de pool/anillo: lo usa la GPU hasta esta marca; ya no esta pendiente
	PorFot& f = l->ran->f[l->idx];
	const uint64_t m = MarcaEjecutado();
	uint64_t prev = f.marca_gpu.load(std::memory_order_relaxed);
	while (m > prev && !f.marca_gpu.compare_exchange_weak(prev, m, std::memory_order_acq_rel)) {}
	if (l->segmentada) { // (un segmento hecho; la lista se libera con el ultimo)
		Suma(CEnviarNs, AhoraNs() - t0);
		SoltarSeg(l);
		return true;
	}
	l->garantia = 0;
	l->estado.store(2, std::memory_order_relaxed);
	Liberar(l);
	Suma(CListas);
	Sondear();
	Suma(CEnviarNs, AhoraNs() - t0);
	InformeSiToca();
	return true;
}

// ======================================================================================================================
// (HIBRIDO) Tramos de DCB sustituidos por una lista: el pase (hilo del juego) asocia su lista al tramo [inicio, inicio +
// dw) de su DCB que la lista reproduce ENTERO (draws, estado, etiquetas y esperas incluidos); el hilo de render, al
// llegar su recorrido del PM4 a `inicio`, la envia en su sitio y salta el tramo. Lo que el tramo deja en los registros
// del CP para lo de detras NO se aplica: un tramo solo vale si lo de detras no hereda nada de el (el pase lo garantiza,
// p. ej. cerrando en el fin de su ambito del perfilador, tras el que el juego vuelve a fijar todo su estado).
// ======================================================================================================================
struct Tramo {
	std::atomic<uint64_t> clave {0}; // direccion del primer paquete; 0 libre, 1 ocupado (escribiendo / tomando)
	Lista*                l   = nullptr;
	uint32_t              dw  = 0, w0 = 0, wfin = 0;
	uint64_t              fot = 0;
	bool                  ancla = false; // (sombras puras: punto en el cursor de la DCB, aun sin escribir: sin cotejo de palabras)
	uint32_t              seg   = ~0u;   // (escena-pura 10) segmento de una lista con varios; ~0u: la lista entera
};
constexpr uint32_t           TramosN = 1024; // (12-08d: varios tramos por cascada de sombras)
inline Tramo                 g_tramos[TramosN];
inline std::atomic<uint32_t> g_tramos_n {0};
[[nodiscard]] inline uint32_t TramoSlot(uint64_t a) { return static_cast<uint32_t>(((a >> 2u) * 0x9E3779B97F4A7C15ull) >> 54u); }

// Alta de un tramo en el registro (sin descartar nada si no cabe).
inline bool RegistrarTramo(Lista* l, const uint32_t* inicio, uint32_t dw, bool ancla, uint32_t seg) {
	const auto a = reinterpret_cast<uint64_t>(inicio);
	for (uint32_t k = 0, i = TramoSlot(a); k < 16; ++k, i = (i + 1) & (TramosN - 1)) {
		uint64_t libre = 0;
		if (!g_tramos[i].clave.compare_exchange_strong(libre, 1, std::memory_order_acquire)) continue;
		Tramo& t = g_tramos[i];
		t.l      = l;
		t.dw     = dw;
		t.ancla  = ancla && dw == 0;
		t.seg    = seg;
		t.w0     = t.ancla ? 0u : inicio[0];
		t.wfin   = t.ancla ? 0u : inicio[dw != 0 ? dw - 1 : 0];
		t.fot    = g_fot.load(std::memory_order_relaxed);
		g_tramos_n.fetch_add(1, std::memory_order_relaxed);
		t.clave.store(a, std::memory_order_release);
		return true;
	}
	return false;
}
// (escena-pura 10) Un segmento de una lista con varios ya ejecutado o soltado: con el ultimo, la lista vuelve a la reserva
// (su marca de GPU ya la subio cada segmento ejecutado en Enviar). Cualquier hilo.
inline void SoltarSeg(Lista* l) {
	if (l->seg_pend.fetch_sub(1, std::memory_order_acq_rel) != 1) return;
	l->garantia   = 0;
	l->segmentada = false;
	l->estado.store(2, std::memory_order_relaxed);
	Liberar(l);
	Suma(CListas);
}

// (Hilo del juego, tras Cerrar) La lista `l` sustituye al tramo de `dw` palabras que empieza en `inicio` (en su DCB,
// contiguo en un bloque). false: no cabe en el registro (la lista se descarta; el tramo se traduce como siempre).
// (F2b) dw == 0: un PUNTO: la lista se ejecuta justo antes del paquete `inicio` y ese paquete se traduce despues como
// siempre (no se salta nada: para listas que ANADEN trabajo, p. ej. la verificacion de las sombras nativas).
inline bool AsociarTramo(Lista* l, const uint32_t* inicio, uint32_t dw, bool ancla = false) {
	if (l == nullptr) return false;
	if (inicio == nullptr || !Hibrido()) {
		l->garantia = 0; // (el llamador devuelve sus draws al juego: no se pierden)
		Descartar(l);
		return false;
	}
	if (RegistrarTramo(l, inicio, dw, ancla, ~0u)) return true;
	Suma(CTramosRech);
	l->garantia = 0; // (idem)
	Descartar(l);
	return false;
}
// (escena-pura 10) VARIOS TRAMOS de una sola lista (ya Cerrar-ada, con n == cortes.size() segmentos): el segmento i
// sustituye al tramo [s[i].inicio, +s[i].dw) de la DCB. Se ejecutan en el orden de la DCB, cada uno en su sitio, sin
// reordenar nada. ok[i]: asociado (si no, el emulador traduce ese tramo como siempre). Devuelve cuantos se asociaron;
// con 0 la lista ya se devolvio. La lista se libera sola cuando el ultimo segmento se ejecuta o se suelta.
struct TramoDcb {
	const uint32_t* inicio = nullptr;
	uint32_t        dw     = 0;
};
inline uint32_t AsociarTramos(Lista* l, const TramoDcb* s, uint32_t n, bool* ok) {
	for (uint32_t i = 0; i < n; ++i) ok[i] = false;
	if (l == nullptr) return 0;
	if (!Hibrido() || n == 0 || n != l->cortes.size()) {
		l->garantia = 0;
		Descartar(l);
		return 0;
	}
	l->segmentada = true;
	l->seg_pend.store(n + 1u, std::memory_order_release); // (+1: guarda de este hilo mientras asocia)
	uint32_t hechos = 0;
	for (uint32_t i = 0; i < n; ++i) {
		if (s[i].inicio != nullptr && s[i].dw != 0 && RegistrarTramo(l, s[i].inicio, s[i].dw, false, i)) {
			ok[i] = true;
			++hechos;
		} else {
			Suma(CTramosRech);
			(void)l->seg_pend.fetch_sub(1, std::memory_order_acq_rel); // (nunca el ultimo: queda la guarda)
		}
	}
	SoltarSeg(l); // (la guarda)
	return hechos;
}
// Un punto (dw = 0): ver AsociarTramo.
inline bool AsociarPunto(Lista* l, const uint32_t* paquete) { return AsociarTramo(l, paquete, 0); }
// (sombras puras =2) Un punto en `cursor`: la direccion donde el juego escribira su SIGUIENTE paquete (cursor_up de la DCB
// al volver de 0xa13e60). Aun no hay palabras que cotejar: la lista se ejecuta antes del paquete que caiga ahi.
inline bool AsociarAncla(Lista* l, const uint32_t* cursor) { return AsociarTramo(l, cursor, 0, true); }
// (Hilo de render, en cada paquete mientras haya tramos: una carga relajada si no) La lista del tramo que empieza en
// `paquete`, con `quedan` palabras en su bloque; nulo: ninguno (o no vale: se descarta y se traduce como siempre).
[[nodiscard]] inline Lista* TomarTramo(const uint32_t* paquete, uint32_t quedan, uint32_t* dw_out) {
	if (g_tramos_n.load(std::memory_order_relaxed) == 0) return nullptr;
	const auto a = reinterpret_cast<uint64_t>(paquete);
	for (uint32_t k = 0, i = TramoSlot(a); k < 16; ++k, i = (i + 1) & (TramosN - 1)) {
		Tramo&   t = g_tramos[i];
		uint64_t c = a;
		if (t.clave.load(std::memory_order_relaxed) != a) continue;
		if (!t.clave.compare_exchange_strong(c, 1, std::memory_order_acquire)) continue;
		Lista*         l    = t.l;
		const uint32_t dw   = t.dw;
		const uint32_t seg  = t.seg;
		const bool     vale = t.ancla ? quedan != 0
		                              : dw <= quedan && quedan != 0 && paquete[0] == t.w0 && paquete[dw != 0 ? dw - 1 : 0] == t.wfin;
		t.l                 = nullptr;
		g_tramos_n.fetch_sub(1, std::memory_order_relaxed);
		t.clave.store(0, std::memory_order_release);
		if (!vale) {
			Suma(CTramosRech);
			Descartar(l);
			return nullptr;
		}
		Suma(CTramosDcb);
		if (seg != ~0u && seg < l->cortes.size()) { // (solo los pasos de ese segmento)
			l->siguiente = seg == 0 ? 0u : l->cortes[seg - 1];
			l->hasta     = l->cortes[seg];
		}
		*dw_out = dw;
		return l;
	}
	return nullptr;
}
// (NuevoFotograma) Tramos asociados hace mas de 2 fotogramas que nunca llegaron: su lista se descarta (su pool no se
// queda esperando).
inline void BarrerTramos(uint64_t fot) {
	if (g_tramos_n.load(std::memory_order_relaxed) == 0) return;
	for (auto& t: g_tramos) {
		const uint64_t c = t.clave.load(std::memory_order_acquire);
		if (c <= 1 || t.fot + 2 > fot) continue;
		uint64_t esp = c;
		if (!t.clave.compare_exchange_strong(esp, 1, std::memory_order_acquire)) continue;
		Lista* l = t.l;
		t.l      = nullptr;
		g_tramos_n.fetch_sub(1, std::memory_order_relaxed);
		t.clave.store(0, std::memory_order_release);
		Suma(CTramosViejos);
		Descartar(l);
	}
}

// PROPIO con Enviar directo: manda a la cola lo acumulado (el hilo de envio propio lo hace solo al vaciarse su cola).
inline void Vaciar() {
	if (!Hibrido()) EnviarLote();
	Sondear();
}

// Fin del fotograma del que envia (en el flip, 0x911d60, despues de su ultima lista): guarda la marca de fin, publica
// las instantaneas de las caches y avanza el fotograma (los hilos reciclan su pool K fotogramas despues).
inline void NuevoFotograma() {
	if (!g_listo.load(std::memory_order_acquire)) return;
	const uint64_t fot = g_fot.load(std::memory_order_relaxed);
	if (!Hibrido()) EnviarLote();
	g_fin_fot[fot % K].store(MarcaEjecutado(), std::memory_order_release);
	for (Cache* c: g_caches) c->Publicar(fot + 1);
	BarrerTramos(fot);
	g_fot.store(fot + 1, std::memory_order_release);
	Sondear();
}

// ---- hilo de envio propio (modo PROPIO): Encolar desde el gancho de 0x911c90 / 0x915540 (ya en el orden del juego,
// serializado por la cadena de SubmitJob de 0xa08ae0); el hilo envia en ese mismo orden. ----
inline std::mutex              g_fifo_mx;
inline std::condition_variable g_fifo_cv;
inline std::deque<Lista*>      g_fifo; // (nullptr = fin de fotograma)
inline std::thread             g_hilo_envio;
inline std::atomic<bool>       g_parar {false};
inline void Encolar(Lista* l, bool fin_de_fotograma = false) {
	if (l == nullptr && !fin_de_fotograma) return;
	{
		std::lock_guard lk(g_fifo_mx);
		if (l != nullptr) g_fifo.push_back(l);
		if (fin_de_fotograma) g_fifo.push_back(nullptr);
	}
	g_fifo_cv.notify_one();
}
inline void BucleEnvio() {
	while (!g_parar.load(std::memory_order_relaxed)) {
		Lista* l = nullptr;
		{
			std::unique_lock lk(g_fifo_mx);
			if (g_fifo.empty()) { // (nada mas en cola: lo acumulado va a la GPU ya, un envio por tanda y no por lista)
				lk.unlock();
				EnviarLote();
				lk.lock();
				if (g_fifo.empty()) g_fifo_cv.wait_for(lk, std::chrono::microseconds(200));
			}
			if (g_fifo.empty()) {
				lk.unlock();
				Sondear();
				continue;
			}
			l = g_fifo.front();
			g_fifo.pop_front();
		}
		if (l == nullptr) NuevoFotograma();
		else Enviar(l);
	}
}

// ---- hilos de grabacion propios (KYTY_RN_ENVIO_HILOS): para pases que no se graban en el hilo del job ----
inline std::mutex                                     g_tareas_mx;
inline std::condition_variable                        g_tareas_cv;
inline std::deque<std::function<void()>>              g_tareas;
inline std::vector<std::thread>                       g_grabadores;
// Graba `f(lista)` en un hilo propio; la lista se cierra al acabar. Devuelve la lista (para Enviar/Encolar en orden).
// Sin hilos propios se graba aqui mismo.
[[nodiscard]] inline Lista* Encargar(const char* nombre, std::function<void(Lista*)> f) {
	if (g_grabadores.empty()) {
		Lista* l = Abrir(nombre);
		if (l != nullptr) {
			f(l);
			Cerrar(l);
		}
		return l;
	}
	// La lista se abre en el hilo que graba; aqui solo un punto de encuentro.
	struct Cita {
		std::atomic<Lista*> l {nullptr};
		std::atomic<bool>   lista {false};
	};
	auto cita = std::make_shared<Cita>();
	{
		std::lock_guard lk(g_tareas_mx);
		g_tareas.emplace_back([cita, nombre, f = std::move(f)] {
			Lista* l = Abrir(nombre);
			cita->l.store(l, std::memory_order_release);
			cita->lista.store(true, std::memory_order_release);
			if (l != nullptr) {
				f(l);
				Cerrar(l);
			}
		});
	}
	g_tareas_cv.notify_one();
	while (!cita->lista.load(std::memory_order_acquire)) _mm_pause(); // (solo hasta que se abre: microsegundos)
	return cita->l.load(std::memory_order_acquire);
}
inline void BucleGrabador() {
	while (!g_parar.load(std::memory_order_relaxed)) {
		std::function<void()> t;
		{
			std::unique_lock lk(g_tareas_mx);
			g_tareas_cv.wait_for(lk, std::chrono::milliseconds(5), [] { return !g_tareas.empty(); });
			if (g_tareas.empty()) continue;
			t = std::move(g_tareas.front());
			g_tareas.pop_front();
		}
		t();
	}
}

// ======================================================================================================================
// Arranque (una vez, desde el integrador, cuando el dispositivo existe)
// ======================================================================================================================
inline void Iniciar(const Dispositivo& d, const Ganchos& g, bool hilo_de_envio_propio = false) {
	if (Modo() == 0 || g_listo.load(std::memory_order_acquire) || d.device == VK_NULL_HANDLE) return;
	g_dev = d;
	g_g   = g;
	if (g.marca == nullptr) {
		VkSemaphoreTypeCreateInfo t {};
		t.sType         = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
		t.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
		VkSemaphoreCreateInfo s {};
		s.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		s.pNext = &t;
		(void)D().vkCreateSemaphore(d.device, &s, nullptr, &g_tl);
	}
	g_listo.store(true, std::memory_order_release);
	for (uint32_t i = 0; i < g_hilos_propios; ++i) g_grabadores.emplace_back(BucleGrabador);
	if (hilo_de_envio_propio && !Hibrido()) g_hilo_envio = std::thread(BucleEnvio);
	std::printf("[rn-envio] listo: modo %s, %u hilos de grabacion propios, hilo de envio %s, K=%u fotogramas en vuelo\n",
	            Hibrido() ? "HIBRIDO (secundarios ejecutados por el hilo de render del emulador)"
	                      : "PROPIO (primarios + vkQueueSubmit2)",
	            g_hilos_propios, g_hilo_envio.joinable() ? "propio" : "el que llame a Enviar", K);
	std::fflush(stdout);
}

// ======================================================================================================================
// Informe "[rn-envio]" cada 5 s (lo llama Enviar, en el hilo que envia)
// ======================================================================================================================
inline uint64_t g_inf_t = 0;
inline uint64_t g_inf_prev[Cuentas] {};
inline uint64_t g_inf_fot = 0;
inline void InformeSiToca() {
	const uint64_t now = AhoraNs();
	if (g_inf_t == 0) {
		g_inf_t   = now;
		g_inf_fot = g_fot.load(std::memory_order_relaxed);
		return;
	}
	if (now - g_inf_t < 5'000'000'000ull) return;
	const double   s   = static_cast<double>(now - g_inf_t) / 1e9;
	const uint64_t fot = g_fot.load(std::memory_order_relaxed);
	const double   nf  = std::max<double>(1.0, static_cast<double>(fot - g_inf_fot));
	g_inf_t   = now;
	g_inf_fot = fot;
	uint64_t d[Cuentas];
	for (uint32_t k = 0; k < Cuentas; ++k) {
		const uint64_t v = g_c[k].load(std::memory_order_relaxed);
		d[k]             = v - g_inf_prev[k];
		g_inf_prev[k]    = v;
	}
	const auto ms = [&](Cuenta c) { return static_cast<double>(d[c]) / 1e6 / nf; };
	const auto u  = [&](Cuenta c) { return static_cast<unsigned long long>(d[c]); };
	const uint32_t nr = std::min<uint32_t>(g_ran_n.load(std::memory_order_relaxed), MaxRanuras);
	uint32_t       activos = 0;
	for (uint32_t i = 0; i < nr; ++i)
		if (g_ran[i].listas.load(std::memory_order_relaxed) != g_ran[i].prev_listas) ++activos;
	std::printf("[rn-envio] %.1f fot/s | hilos de grabacion %u (activos %u) | listas %llu (%.1f/fot), tramos %llu, "
	            "barreras %llu en %llu bufferes | el que envia %.3f ms/fot | ESPERAS: lista sin cerrar %.3f ms/fot, "
	            "WAIT_REG_MEM %llu (%.3f ms/fot), reciclado de pools %.3f ms/fot, salvaguardas %llu | etiquetas %llu, "
	            "escrituras %llu | FUSIONES: altas %llu, duplicados %llu, destruidos %llu, publicaciones %llu | subida "
	            "%.2f MB/fot, desbordes %llu | envios a la cola %llu\n",
	            nf / s, nr, activos, u(CListas), static_cast<double>(d[CListas]) / nf, u(CTramos), u(CBarreras),
	            u(CBarrerasCb), ms(CEnviarNs), ms(CEsperaListaNs), u(CEsperas), ms(CEsperaMemNs), ms(CEsperaRecicNs),
	            u(CSalvaguardas), u(CEtiquetas), u(CEscrituras), u(CAltas), u(CDuplicados), u(CDestruidos),
	            u(CPublicaciones), static_cast<double>(d[CSubidaBytes]) / 1e6 / nf, u(CDesbordes), u(CEnvios));
	std::printf("[rn-envio] tramos de DCB sustituidos %llu, rechazados %llu, viejos descartados %llu | suspensiones en "
	            "WAIT_REG_MEM %llu\n",
	            u(CTramosDcb), u(CTramosRech), u(CTramosViejos), u(CSuspensiones));
	if (const uint64_t st = g_c_salv_trozo.load(std::memory_order_relaxed); st != 0)
		std::printf("[rn-envio] SALVAGUARDA: %llu reciclados de pool esperaron mas de 50 ms a listas sin enviar (acumulado)\n",
		            static_cast<unsigned long long>(st));
	if (nr != 0) {
		std::printf("[rn-envio] grabacion por hilo (ms/fot, listas):");
		for (uint32_t i = 0; i < nr; ++i) {
			Ranura&        r  = g_ran[i];
			const uint64_t ns = r.ns_grab.load(std::memory_order_relaxed);
			const uint64_t nl = r.listas.load(std::memory_order_relaxed);
			if (nl == r.prev_listas) continue;
			std::printf(" h%u=%.3f/%llu", i, static_cast<double>(ns - r.prev_ns) / 1e6 / nf,
			            static_cast<unsigned long long>(nl - r.prev_listas));
			r.prev_ns     = ns;
			r.prev_listas = nl;
		}
		std::printf(" | caches:");
		for (const Cache* c: g_caches) std::printf(" %s=%u", c->Nombre(), c->Tamano());
		std::printf("\n");
	}
	std::fflush(stdout);
}

} // namespace RnEnvio
