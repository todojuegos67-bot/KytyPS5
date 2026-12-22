// KYTY_COPIA_UNICA (IsUniqueGuestBackingRangeAcrossMappings): preguntar antes por un solo mapeo (IsUniqueRange, que
// recuerda por hilo si el mapeo entero es unico) da la misma respuesta que recorrer siempre. Las funciones son las del
// emulador (recorta.py); mapeos y liberaciones al azar, con memoria fisica compartida por dos direcciones.
//   copia-unica-test [pasos] [mutante]   mutante 1: el mapeo recordado no se olvida al cambiar los alias (tiene que fallar)
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <shared_mutex>

#define EXIT_IF(x) \
	do { \
		if (x) std::printf("EXIT_IF %s\n", #x), std::abort(); \
	} while (0)
namespace VirtualMemory {
enum class Mode { NoAccess };
}
static bool GuestFreeRangeContains(uint64_t base, uint64_t range_size, uint64_t candidate, uint64_t size) {
	if (UINT64_MAX - base < range_size || candidate < base) return false;
	const auto range_end = base + range_size;
	return candidate <= range_end && size <= range_end - candidate;
}
struct GuestBackingStore {
	std::map<uint64_t, uint32_t> m_coverage;
	uint64_t                     m_alias_epoch = 1, m_mapping_epoch = 1;
	std::shared_mutex            m_mutex;
	std::shared_lock<std::shared_mutex> MapReadLock() { return std::shared_lock(m_mutex); }
#include "recorte.inc"
	std::map<uint64_t, MapEntry> m_maps;
};

int main(int argc, char** argv) {
	const uint64_t pasos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1'000'000;
	const int      mutante = argc > 2 ? std::atoi(argv[2]) : 0;
	GuestBackingStore t;
	std::mt19937_64   azar(3);
	const uint64_t    base = 0x1000000000ull, G = 0x10000;
	// (64 granulos en cada una de 16 zonas de 64 MiB: un cambio en una zona no mueve la cuenta de las demas, RegionEpoch.)
	const auto        donde = [&] { return base + (azar() % 16 << 26u) + azar() % 64 * G; };
	uint64_t          mal = 0, si = 0, corto = 0, preguntas = 0, cambios = 0;
	for (uint64_t i = 0; i < pasos; ++i) {
		const auto r = azar() % 100;
		if (r < 4) { // mapear 1-32 granulos de 64 KiB en 16 zonas, sobre 128 MiB fisicos
			const uint64_t v = donde(), n = (1 + azar() % 32) * G, f = azar() % 2048 * G;
			auto           it = t.m_maps.upper_bound(v);
			if (it != t.m_maps.end() && it->first < v + n) continue;
			if (it != t.m_maps.begin() && std::prev(it)->second.vaddr + std::prev(it)->second.size > v) continue;
			t.MapsEmplace({v, n, f}), ++cambios;
		} else if (r < 8) {
			if (t.m_maps.size() < 12) continue;
			auto it = t.m_maps.begin();
			std::advance(it, azar() % t.m_maps.size());
			t.MapsErase(it), ++cambios;
		} else {
			const uint64_t v = donde() + azar() % G, n = azar() % 64 == 0 ? 0 : azar() % 3 == 0 ? 1 + azar() % (4 * G) : 4 * (1 + azar() % 1024);
			const auto     alias = t.m_alias_epoch;
			if (mutante == 1) t.m_alias_epoch = 1; // (los alias cambian sin que se note)
			const bool uno = t.IsUniqueRange(v, n);
			t.m_alias_epoch  = alias;
			const bool antes = t.IsUniqueRangeAcrossMappings(v, n);
			mal += (uno || antes) != antes;
			si += antes, corto += uno, ++preguntas;
		}
	}
	std::printf("copia-unica-test mutante %d: %llu cambios de mapeo, %llu preguntas, %llu si (%llu por el atajo), %llu distintas\n",
	            mutante, (unsigned long long)cambios, (unsigned long long)preguntas, (unsigned long long)si,
	            (unsigned long long)corto, (unsigned long long)mal);
	return mutante == 0 ? mal != 0 : mal == 0;
}
