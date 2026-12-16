#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVESEH_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVESEH_H_
// (int-compila1-fix) Una llamada protegida con SEH (Windows) para los hilos del weave (workers Kyty.Weave<i> y el lector
// Kyty.Foto): si lanza una excepcion (acceso a memoria, C++ sin capturar...), no se cierra el juego: se devuelve false con
// el codigo, la direccion y el modulo (base y desplazamiento, para el .map) y quien llama pasa la draw a la serie y apaga el
// weave. La memoria del juego (paginas vigiladas, fallos de la GPU) la siguen resolviendo antes los manejadores de siempre:
// solo lo que ellos iban a informar y cerrar llega aqui (Common::HostException::t_seh_propio). Sin Windows: llamada normal.
// En su propio .cpp, sin Vulkan ni la cache: <windows.h> no se mezcla con vulkan.hpp, y la funcion con __try no tiene
// objetos con destructor (lo pide __try).
#include <cstddef>
#include <cstdint>

namespace Libs::Graphics::Mt::WeaveSeh {

struct Fallo {
	uint32_t codigo     = 0;  // codigo de la excepcion (0xC0000005 acceso, 0xE06D7363 C++...)
	uint64_t dir        = 0;  // donde salto
	uint64_t base       = 0;  // base del modulo que contiene `dir` (0: fuera de modulo)
	uint32_t acceso     = 0;  // (acceso) 0 lectura, 1 escritura, 8 ejecucion
	uint64_t acceso_dir = 0;  // (acceso) la direccion tocada
	char     modulo[128] {};  // nombre del modulo (sin ruta)
};

using Fn = void (*)(void*);

// fn(ctx) protegida. true: acabo normal. false: lanzo una excepcion (f rellenado). Desbordamiento de pila y ruptura
// (0xC00000FD, 0x80000003) no se recogen: siguen al informe de siempre.
[[nodiscard]] bool Llama(Fn fn, void* ctx, Fallo& f); // (sin noexcept: una excepcion de C++ se recoge en el __except, no en un terminate)

// La linea del log: "codigo 0x... en 0x... = modulo+0x... (base 0x...)[, escritura en 0x...]".
int Describe(const Fallo& f, char* s, size_t n) noexcept;

// Con la lambda (sin captura de C++ que deba destruirse dentro de __try: la lambda va por puntero).
template <class F>
[[nodiscard]] bool LlamaF(F& f, Fallo& fallo) {
	return Llama([](void* c) { (*static_cast<F*>(c))(); }, &f, fallo);
}

} // namespace Libs::Graphics::Mt::WeaveSeh

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVESEH_H_
