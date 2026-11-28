#ifndef EMULATOR_SRC_LOCAL_BLOQUES_CHK_EPOCH_H_
#define EMULATOR_SRC_LOCAL_BLOQUES_CHK_EPOCH_H_
// (bloques-chk) Se mueve cada vez que una pagina pasa a GPU-escrita (RegionManager::ChangeState<Gpu, true> con alguna
// pagina del rango aun no marcada). Junto con la epoca CPU de la region (que se mueve al ensuciar la CPU y al devolver
// paginas GPU a la CPU) prueba que la respuesta "CPU-sucio y no GPU-escrito" de una pagina no cambio.
#include <atomic>
#include <cstdint>
namespace BloquesChk {
inline std::atomic<uint64_t> g_gpu_set_epoch {1};
} // namespace BloquesChk
#endif
