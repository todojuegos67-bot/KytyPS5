#ifndef EMULATOR_SRC_LOCAL_MH_GEN_PAGINA_H_
#define EMULATOR_SRC_LOCAL_MH_GEN_PAGINA_H_
// (int-cachet, docs §41, arreglo 2) Sello §13 POR PAGINA en vez de por region de 4 MiB. La epoca de CPU de una region
// (RegionManager::m_cpu_epoch) se mueve ANTES de que cualquier pagina de la region quede sucia o escribible, o cambien sus
// bytes (devuelta por la GPU, escritura del emulador, proteccion aplicada): una escritura en cualquier sitio de la region
// invalidaba el sello de sus 256 paginas de 16 KiB y T cortaba por "paginas sucias" en paginas limpias. Aqui cada pagina
// del tracker (4 KiB) lleva su generacion, que se mueve en EL MISMO SITIO que la epoca de la region (justo antes), solo
// para las paginas del cambio; un cambio sin rango conocido mueve `todo` (todas). El valor de un rango es
// todo * 2^40 + suma de las generaciones de sus paginas: monotono y estrictamente creciente con cualquier cambio de una de
// ellas, asi que "valor igual" == "ninguna de esas paginas cambio" (lo mismo que probaba la epoca, pagina a pagina).
// Solo con KYTY_MT=1 o KYTY_WEAVE=1 (On()); apagado, nadie reserva ni mueve nada. Generico: lo usa tests/GenPaginaSim.cpp tal cual.
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <memory>

namespace MhGenPagina {

[[nodiscard]] inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MT");
		const char* g = std::getenv("KYTY_MT_SELLO_PAGINA"); // (=0: el sello por region de antes)
		const char* w = std::getenv("KYTY_WEAVE"); // [MT-WEAVE] (int-traslado-worker: el worker busca con LookupBufferMh)
		if (w != nullptr && w[0] == '1' && w[1] == '\0' && !(g != nullptr && g[0] == '0')) return true; // [MT-WEAVE]
		return v != nullptr && v[0] == '1' && v[1] == '\0' && !(g != nullptr && g[0] == '0');
	}();
	return on;
}

// Controles de la simulacion (errores a proposito). Apagados en el emulador.
struct Controles {
	bool mover_despues = false; // la generacion se mueve DESPUES del cambio (el lector puede ver bytes nuevos con sello viejo)
	bool sin_mover     = false; // un sitio de cambio no mueve su pagina
};

template <size_t Paginas>
class Gen {
public:
	// Mueve las paginas [first, last) (antes del cambio; quien cambia tiene el cerrojo de la region, como con la epoca).
	void Mueve(size_t first, size_t last) noexcept {
		if (last > Paginas) last = Paginas;
		for (size_t p = first; p < last; ++p) m_gen[p].fetch_add(1, std::memory_order_release);
	}
	void MueveTodo() noexcept { m_todo.fetch_add(1, std::memory_order_release); }
	// Sin cerrojo, cualquier hilo: el valor del rango de paginas [first, last).
	[[nodiscard]] uint64_t Valor(size_t first, size_t last) const noexcept {
		uint64_t v = m_todo.load(std::memory_order_acquire) << 40u;
		if (last > Paginas) last = Paginas;
		for (size_t p = first; p < last; ++p) v += m_gen[p].load(std::memory_order_acquire);
		return v;
	}

private:
	std::atomic<uint64_t> m_todo {1};
	std::atomic<uint32_t> m_gen[Paginas] {};
};

} // namespace MhGenPagina

#endif
