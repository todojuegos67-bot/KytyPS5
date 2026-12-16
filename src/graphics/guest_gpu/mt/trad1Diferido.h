#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TRAD1DIFERIDO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TRAD1DIFERIDO_H_
// (int-weave2-b2, docs §44) trad1 como EFECTO DIFERIDO del worker (antes: hueco Obtener; ~1 383 V# escritos por frame).
// El worker NO llama a BufferCache::Trad1EnableCoverage ni a Trad1RenoteWritten (escriben la cache: son de la serie).
// Lee, sin bloquear, la entrada trad1 del rango en la tabla de la SERIE (TableXpr::Trad1Range), usa su direccion de GPU
// para el bloque y ANOTA el efecto con la prueba que vio. La serie, al reproducir la draw EN ORDEN, aplica la nota:
//   Trad1EnableCoverage; la entrada del rango sigue siendo LA MISMA (direccion, tamano, device, bufer, registro, cobertura);
//   registro por region, bufer vivo y cobertura sin moverse (las pruebas de TableBlocks); Trad1RenoteWritten.
// Si algo falla la draw es hueco y la hace la serie en su sitio (Motivo Invalida). Como en tests/TablaWorkerSim.cpp:
// la marca de escritura es un efecto con la orden, no una escritura del worker.
#include <atomic>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace Libs::Graphics::Mt::Trad1Dif {

// La prueba que el worker vio (los campos de TableXpr::Trad1Range) y el V# al que pertenece.
struct Nota {
	uint64_t    address = 0, size = 0, device = 0;
	uint64_t    owner = 0; // BufferId (su indice)
	const void* owner_buffer = nullptr;
	uint64_t    registration = 0, coverage = 0;
	uint32_t    llamada = 0; // la llamada (hecho) de la parcela que la lleva
};

// Lectura sin bloquear de una entrada que la serie escribe entera (`*range = {...}`): campo a campo relajado y la
// direccion/tamano otra vez al final. Rota = la serie la rechaza al aplicar (compara todo): solo cuesta un hueco.
template <class Range, class IdBits>
[[nodiscard]] bool LeeEntrada(const Range& r, uint64_t address, uint64_t size, Nota& n, IdBits id_bits) {
	auto ld = [](const auto& campo) {
		using T = std::remove_cv_t<std::remove_reference_t<decltype(campo)>>;
		return std::atomic_ref<T>(const_cast<T&>(campo)).load(std::memory_order_relaxed);
	};
	if (ld(r.address) != address || ld(r.size) != size) return false;
	n.address      = address;
	n.size         = size;
	n.device       = ld(r.device);
	n.owner        = id_bits(r.owner);
	n.owner_buffer = ld(r.owner_buffer);
	n.registration = ld(r.registration);
	n.coverage     = ld(r.coverage);
	std::atomic_thread_fence(std::memory_order_acquire);
	return n.device != 0 && ld(r.address) == address && ld(r.size) == size;
}

// Un rango de V# que la draw del worker usa (Hecho: Lee sus paginas; escrito: Escribe).
struct Uso {
	uint64_t address = 0, size = 0;
	bool     escrito = false;
};

// Las notas de una parcela (las del worker que la hizo; la serie las aplica al empalmar sus hechos, en orden).
struct Notas {
	std::vector<Nota> v;
	void              Limpia() { v.clear(); }
};

// Contadores ([mt-weave] trad1 diferido).
inline std::atomic<uint64_t> g_anotadas {0}, g_aplicadas {0}, g_rechazadas {0}, g_sin_prueba {0};

// La serie, en orden: ¿la nota sigue valiendo? `Ent`: Entrada(address,size) -> const Range* (la de la serie),
// IdBits(owner), Vivo(owner) -> buffer, Registro(...), CoberturaMovida(address,size,coverage), Renota(nota) -> bool.
template <class Ent>
[[nodiscard]] bool Aplica(Ent& ent, const Nota& n) {
	if (!ent.AplicaNota(n)) {
		g_rechazadas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	g_aplicadas.fetch_add(1, std::memory_order_relaxed);
	return true;
}

} // namespace Libs::Graphics::Mt::Trad1Dif

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TRAD1DIFERIDO_H_
