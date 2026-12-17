// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// Funciones de nuestro emulador que el menú del port llama y que el fork no tiene (nuestra frame generation
// en vivo, partes de nuestro online en libNet, el cull nativo). Aquí: sin efecto, para que el port enlace sobre el fork.
// Cuando se traiga cada pieza nuestra, se borra su versión de aquí.
#include <cstdint>
#include <string>
#include <atomic>

// (Libs::Graphics::FrameGen: ya reales en src/local/frame-gen.cpp, el reescalador y la FG nuestros en vivo.)

// Libs::Network::Online: ya es el nuestro (libs/network.cpp traído de todojuegos67-bot/kytyps5).

#include "local/vram-prop.h"
// (vram-prop) Cambio de mundo: el colector de texturas (hilo de la GPU) suelta lo que el mundo anterior deja.
void CullNativoReiniciarMundo(const char*) { VramProp::WorldCounter().fetch_add(1, std::memory_order_release); }
