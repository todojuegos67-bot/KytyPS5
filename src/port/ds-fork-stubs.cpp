// Traído de todojuegos67-bot/kytyps5 (GPL-2) - fork-weave-port.
// Funciones de nuestro emulador que el menú del port llama y que el fork no tiene (nuestra frame generation
// en vivo, partes de nuestro online en libNet, el cull nativo). Aquí: sin efecto, para que el port enlace sobre el fork.
// Cuando se traiga cada pieza nuestra, se borra su versión de aquí.
#include <cstdint>
#include <string>
#include <atomic>

namespace Libs::Graphics::FrameGen {
static std::atomic<bool> g_fg_user_off {false};
bool DlssLiveRenderSize(double, uint32_t*, uint32_t*, uint32_t, uint32_t) { return false; }
int  UpscalerKind() { return 0; }
void SetUpscalerLive(int) {}
void SetDlssPresetLive(const char*) {}
void SetFrameGenUserOff(bool off) { g_fg_user_off.store(off, std::memory_order_relaxed); }
bool FrameGenUserOff() { return g_fg_user_off.load(std::memory_order_relaxed); }
} // namespace Libs::Graphics::FrameGen

namespace Libs::Network::Online {
void        SetGameThreadHook(void (*)()) {}
uint32_t    LastGameBlock() { return 0; }
void        SetSalaVisit(bool, uint32_t) {}
std::string Token() { return {}; }
} // namespace Libs::Network::Online

void CullNativoReiniciarMundo(const char*) {}
