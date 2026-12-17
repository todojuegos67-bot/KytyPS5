// wolv-weave-b: definiciones de los interruptores que el nucleo del weave lee (weave.cpp, live-counters.h,
// mode-toggle.h, write-guard.h). En el fork de DevList1454/KytyPS5 (weave-base, GPL-2) viven en speculation.cpp,
// scout.cpp y performance-switches.h, que Wolverine aun no tiene: sin ellas weave.cpp no enlaza. Todos a 0
// (apagados), como en el fork sin variables de entorno. Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2).
#include <atomic>
#include <cstdint>

extern "C" {
volatile std::atomic_uint32_t kyty_local_speculate_mode {0};    // KYTY_SPECULATE: Wolverine no tiene speculation
volatile std::atomic_uint32_t kyty_local_scout_mode {0};        // KYTY_SCOUT: lo pone el lector (paso 2)
volatile std::atomic_uint32_t kyty_local_write_guard_mode {0};  // KYTY_WRITE_GUARD: 0 apagado
volatile std::atomic_uint32_t kyty_local_table_target_read {0}; // (mode-toggle.h)
}
