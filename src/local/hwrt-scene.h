#ifndef EMULATOR_SRC_LOCAL_HWRT_SCENE_H_
#define EMULATOR_SRC_LOCAL_HWRT_SCENE_H_
// (fork-weave-rt2, trozo 1) Ray tracing por hardware: la captura de la escena del juego y su BVH (BLAS por malla, un
// TLAS por fotograma), portada de kyty-base-multihilo (src/local/hwrt-scene.cpp), SIN efectos todavia: nada se dibuja
// con ella. Todo detras de RtWeave::CapturaGbuffer() (KYTY_HWRT=1 + la grafica lo soporta + algun efecto RT pedido):
// apagado, Active() es false, ningun sitio que la llama hace nada mas que esa lectura, y ninguna pipeline cambia.
//
//  Donde se captura: los draws de estado G-buffer (>= 3 colores, un depth de una capa >= 1280 px que escribe o compara
//  igual, o un VS de G-buffer conocido; triangle list sin restart) que dibuja el HILO DE GPU por el camino de tabla
//  (con KYTY_HWRT y un efecto, la fase 2a los saca del weave: weave-turn.inc). Nunca un worker del weave ni una
//  especulacion (contados aparte en el log). Su pipeline es una variante cuyo vertex shader (el SPIR-V traducido,
//  parcheado) guarda ademas gl_Position en capture[rec.base + instance * rec.window + (gl_VertexIndex - gl_BaseVertex)],
//  rec = records[pc[31] + gl_DrawID] (dword 31 de push constants: fuera de los datos de todo programa, comprobado por
//  draw). Las posiciones son el clip del propio juego; la inversa de la view-projection de la camara (SRT, palabras
//  29..44) da el mundo. Una malla nueva copia sus indices (memoria del guest, una vez) y tiene su buffer de vertices en
//  mundo + BLAS. Una estatica se recaptura cada ~32-64 fotogramas para comparar; si se movio pasa a dinamica (refit).
//  El TLAS se reconstruye cada fotograma, tras el dispatch del TAA del juego (camino normal, hilo de GPU).
#include "graphics/host_gpu/graphicContext.h" // (vulkanCommon.h primero: despachador dinamico para las funciones KHR)

#include <array>
#include <cstdint>
#include <span>
#include <vector>

// (<windows.h>, por vk_mem_alloc.h, define MemoryBarrier; aqui siempre es vk::MemoryBarrier.)
#ifdef MemoryBarrier
#undef MemoryBarrier
#endif

namespace Libs::Graphics {
class TextureCache;
struct TextureBinding;
namespace HwScene {

// El dword de push constants con el primer registro del draw (ningun programa llega a el: se comprueba por draw).
constexpr uint32_t CursorDword = 31;

// RtWeave::CapturaGbuffer() (KYTY_HWRT=1, soporte, un efecto RT) y la captura no se apago por un fallo.
[[nodiscard]] bool Active();

// La variante que captura de un modulo de vertex (una vez por modulo; null si no se puede: se registra en el log).
vk::ShaderModule CaptureModule(GraphicContext& graphics, vk::ShaderModule original);
// El id de clave de pipeline de la variante (las direcciones de los buffers grabadas en su SPIR-V mezcladas).
[[nodiscard]] uint64_t VariantId(uint64_t program_id);

// Por que un draw no se capturo (el log de 5 s).
enum class Skip : uint32_t {
	NoVariant,   // su pipeline de captura aun no esta (compilando, o el shader no se pudo parchear)
	Speculation, // lo dibuja una especulacion (KYTY_SPECULATE) o un hilo que no es el de GPU
	PushData,    // los datos de push de un programa llegan al dword 31
	Records,     // el anillo de registros / vertices del fotograma esta lleno
	Topology,    // indices ilegibles / no es lista de triangulos / demasiados vertices
	Budget,      // malla nueva dejada para otro fotograma (presupuesto de construccion)
	Entries,     // la tabla de mallas esta llena
	GpuWritten,  // sus argumentos indirectos o indices los escribio la GPU (la memoria del guest no vale)
	Count
};
void NoteSkip(Skip why, uint32_t draws = 1);
// Un estado de G-buffer visto en el store de la tabla (una vez por estado).
void NoteSceneState(bool capturable);
// (Cualquier hilo) draws de un estado de captura que dibujo otro hilo, no capturados: un worker del weave (weave) o una
// especulacion (Skip::Speculation). NoteSkip y lo demas son solo del hilo de GPU.
void NoteOffThread(bool weave, uint32_t draws);

// Un draw de G-buffer (un gl_DrawID de una llamada de draw).
struct Draw {
	uint64_t vs = 0, ps = 0;
	uint64_t index_address  = 0; // direccion guest del primer indice (base + primer indice * tamano)
	uint32_t index_size     = 2; // 2 o 4
	uint32_t index_count    = 0;
	uint32_t instance_count = 1;
	int32_t  vertex_offset  = 0;
};
// Hilo de GPU, antes de una llamada de draw de pipeline de captura con `count` draws: el cursor a empujar (siempre
// valido: un registro que no captura nada si el anillo esta lleno), y luego Note por draw (registro = cursor + i).
[[nodiscard]] uint32_t Reserve(uint32_t count);
// True: este draw se captura en este fotograma (si no, su registro no captura nada).
bool                   Note(uint32_t record, const Draw& draw);
// El SRT aplanado de un VS de G-buffer conocido (palabras 29..44: view-projection, clip = M * mundo).
void NoteCamera(uint64_t vs_hash, std::span<const uint32_t> flattened_srt);

// Tras el dispatch del TAA del juego (renderCompute.cpp, fuera de rendering, hilo de GPU): el gather a mundo, BLAS
// nuevos y refits, el TLAS. Los comandos van en orden con los del renderer (un paquete con KYTY_VULKAN_RECORDING).
void AfterTaa(GraphicContext& graphics, vk::CommandBuffer command);

// (Para los efectos de los trozos siguientes) La escena del fotograma: el TLAS y un storage buffer con RayInfo
// (hwrt-scene.cpp: filas clip <-> mundo, la camara, la direccion de los materiales). False: sin escena este fotograma.
struct RayScene {
	uint64_t       tlas = 0;
	vk::Buffer     info = nullptr;
	vk::DeviceSize size = 0;
};
[[nodiscard]] bool CurrentRayScene(RayScene& out);
[[nodiscard]] vk::AccelerationStructureKHR SceneTlas(bool* built_now);
// (fork-weave-rt3) La view-projection (clip = M * mundo, fila mayor) del ultimo fotograma capturado con camara.
bool SceneCamera(std::array<float, 16>& vp);

} // namespace HwScene
} // namespace Libs::Graphics

#endif
