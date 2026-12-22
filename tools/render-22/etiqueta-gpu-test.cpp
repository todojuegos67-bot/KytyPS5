// KYTY_ETIQUETA_GPU: que escrituras se toman por etiquetas que solo lee la GPU, y los valores del interruptor.
#include "local/etiqueta-gpu.h"

#include <random>

using namespace EtiquetaGpu;
static int g_mal = 0;
#define DEBE(x) \
	do { \
		if (!(x)) ++g_mal, std::printf("MAL %d: %s\n", __LINE__, #x); \
	} while (0)

int main() {
	const uint32_t uno[2] {1, 0}, dos[2] {2, 0}, alto[2] {1, 1}, cero[2] {0, 0};
	DEBE(SoloLaLeeLaGpu(true, 4, false, 0x1000, 2, uno));
	DEBE(!SoloLaLeeLaGpu(false, 4, false, 0x1000, 2, uno)); // cola de graficos
	DEBE(!SoloLaLeeLaGpu(true, 5, false, 0x1000, 2, uno));
	DEBE(!SoloLaLeeLaGpu(true, 0, false, 0x1000, 2, uno));  // registro
	DEBE(!SoloLaLeeLaGpu(true, 4, true, 0x1000, 2, uno));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0x1004, 2, uno));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0, 2, uno));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0x1000, 1, uno));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0x1000, 4, uno));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0x1000, 2, dos));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0x1000, 2, alto));
	DEBE(!SoloLaLeeLaGpu(true, 4, false, 0x1000, 2, cero));
	DEBE(ModoDe(nullptr) == Encendido && ModoDe("") == Encendido && ModoDe("1") == Encendido);
	DEBE(ModoDe("0") == Apagado && ModoDe("2") == Medir && ModoDe("3") == Apagado && ModoDe("01") == Apagado);
	DEBE(VersionComprobada("PPSA01341", "01.007.000"));
	DEBE(!VersionComprobada("PPSA01341", "01.005.000") && !VersionComprobada("PPSA01342", "01.007.000"));
	// Al azar: solo la forma exacta.
	std::mt19937_64 azar(1);
	uint64_t        si = 0;
	for (int i = 0; i < 5'000'000; ++i) {
		const bool     cola = azar() & 1, una = (azar() & 7) == 0;
		const uint32_t sel = azar() % 7, n = 1 + azar() % 3;
		const uint64_t dir = (azar() % 64) * 4;
		const uint32_t d[4] {static_cast<uint32_t>(azar() % 3), static_cast<uint32_t>(azar() % 2), 7, 7};
		const bool     debe = cola && sel == 4 && !una && dir != 0 && dir % 8 == 0 && n == 2 &&
		                  (d[0] | uint64_t {d[1]} << 32u) == 1;
		si += debe;
		if (SoloLaLeeLaGpu(cola, sel, una, dir, n, d) != debe) ++g_mal;
	}
	std::printf("etiqueta-gpu-test: %d errores (%llu si)\n", g_mal, static_cast<unsigned long long>(si));
	return g_mal != 0;
}
