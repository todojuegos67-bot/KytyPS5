#pragma once
// (vigila-ab) Interruptores de KYTY_CONVAR_AB para la vigilancia por write-watch del hilo de render (KYTY_RAIZ_WB_GUARD:
// ResetWriteWatch tras cada escritura del emulador, GetWriteWatch antes de cada write-back). Apagados = igual que antes.
//   KYTY_VIGILA_ASIG_AB=1  los rangos se parten por las asignaciones de Windows ya conocidas (cache aprendida del
//                          VirtualQuery del camino lento): una llamada por asignacion, sin la llamada entera que falla ni
//                          el VirtualQuery region a region (las regiones las parte la proteccion de Raiz). Una entrada
//                          vieja solo hace fallar su llamada (Windows la rechaza entera) y se vuelve al camino de siempre.
//   KYTY_VIGILA_DEDUP_AB=1 WriteBacking no repite el ResetWriteWatch de su rango cuando la ventana de escritura de dentro
//                          (mismo hilo, ninguna otra escritura del emulador en medio) ya lo reseteo entero.
#include "local/ab-interruptores.h"

#include <atomic>

namespace VigilaAb {

[[nodiscard]] inline int Get(std::atomic<std::atomic<int>*>& cache, const char* name) {
	std::atomic<int>* slot = cache.load(std::memory_order_relaxed);
	if (slot == nullptr) {
		if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return 0;
		slot = AbInterruptores::Slot(name);
		cache.store(slot, std::memory_order_relaxed);
	}
	return slot->load(std::memory_order_relaxed);
}
[[nodiscard]] inline bool Asig() {
	static std::atomic<std::atomic<int>*> c {nullptr};
	return Get(c, "KYTY_VIGILA_ASIG_AB") != 0;
}
[[nodiscard]] inline bool Dedup() {
	static std::atomic<std::atomic<int>*> c {nullptr};
	return Get(c, "KYTY_VIGILA_DEDUP_AB") != 0;
}

} // namespace VigilaAb
