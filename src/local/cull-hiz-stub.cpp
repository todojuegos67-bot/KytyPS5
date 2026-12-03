// (cull-hiz) Stub debil: sin la copia de la HiZ enlazada, no hay HiZ en la CPU (nullptr). La definicion fuerte de la
// copia (otro modulo) lo sustituye al enlazar.
#include "local/cull-hiz.h"

#if defined(__clang__) || defined(__GNUC__)
__attribute__((weak))
#endif
const HizCpu* CullHiz_Obtener() {
	return nullptr;
}
