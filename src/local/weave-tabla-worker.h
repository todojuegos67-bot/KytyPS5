// Copiado/adaptado de DevList1454/KytyPS5-DSW (weave-base, GPL-2): src/local/table-xpr.inc, TableTry<Weave::Worker>
// (ganchos H1-H14). Copyright de sus autores; se distribuye bajo GPL-2 (ver LICENSE).
//
// (int-traslado-worker) La busqueda de la draw de tabla de un worker del weave, sacada a una plantilla para que la
// ejecuten tal cual TableTryT<Weave::Worker> (table-xpr.inc) y la simulacion (tests/WeaveAceptacionSim.cpp):
//  - la tabla (sus memos found_key/found_pair/pair_cache) y las claves (state_key, last_state) son las del worker;
//  - los pares y los estados de dibujo del executor se reciben const: esta funcion no puede escribirlos (ni used_frame,
//    ni generation, ni variant_hint, ni try_emplace de un par nuevo, ni TableReset): lo comprueba el compilador;
//  - los shaders se prueban con `prove` (ShaderHashAtNoFault: sin fallo de pagina) solo si la generacion del par no es
//    la de ahora, y la generacion probada se devuelve para que el turno la selle (made.pair_proved);
//  - lo que el hilo de GPU haria (un par nuevo, un store, un reset) es un hueco (Paso distinto de Ok).
// El llamador sostiene el cerrojo de lectura del catalogo (CatalogRead) mientras use lo hallado.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace WeaveTabla {

enum class Paso : uint8_t { Ok, ParNuevo, ClavePar, Shaders, Par, Variante, Estado };

template <class Pair, class State>
struct Hallado {
	const Pair*  pair    = nullptr;
	std::size_t  variant = 0;
	const State* state   = nullptr;
	uint64_t     proved  = 0; // la generacion del mapa de shaders a la que se probaron (0: no hizo falta)
	uint8_t      var_why = 0; // (Paso::Variante) 0 sin programa, 1 no esta, 2 rechazada, 3 sin pipeline
};

template <class Table, class Pairs, class States, class Keys, class Prove>
[[nodiscard]] Paso Busca(Table& table, const Pairs& pairs, const States& states, Keys& keys,
                         const std::array<uint64_t, 3>& pair_key, uint64_t pair_hash, std::size_t cache_entries,
                         uint64_t generation, Prove&& prove,
                         Hallado<typename Pairs::mapped_type, typename States::mapped_type::element_type>& out) {
	using Pair  = typename Pairs::mapped_type;
	const Pair* known = table.found_key == pair_key ? table.found_pair : nullptr;
	if (known == nullptr) {
		auto& cached = table.pair_cache[pair_hash & (cache_entries - 1)];
		known        = cached.first == pair_hash ? cached.second : nullptr;
		if (known == nullptr) {
			const auto it = pairs.find(pair_hash);
			if (it == pairs.end()) return Paso::ParNuevo; // H5 (un par nuevo: del hilo de GPU)
			known  = &it->second;
			cached = {pair_hash, const_cast<Pair*>(known)}; // (memo del worker; nada se escribe por el)
		}
		table.found_key  = pair_key;
		table.found_pair = const_cast<Pair*>(known);
	}
	const Pair& pair = *known;
	// H6: used_frame no se escribe (el sello es del turno).
	if (pair.vs != pair_key[0] || pair.ps != pair_key[1] ||
	    uint64_t {static_cast<uint32_t>(pair.start_instance)} != pair_key[2])
		return Paso::ClavePar;
	// H7: los shaders, probados solo leyendo; la generacion probada, para el turno.
	out.proved = 0;
	if (pair.programs[0] != nullptr &&
	    generation != std::atomic_ref<uint64_t>(const_cast<uint64_t&>(pair.generation[0])).load(std::memory_order_relaxed)) {
		if (!prove(pair)) return Paso::Shaders;
		out.proved = generation;
	}
	if (pair.respecialize || pair.refused) return Paso::Par;
	// H11-H13: la variante, buscada (variant_hint es del hilo de GPU: ni se lee ni se escribe).
	const auto variant = std::find_if(pair.variants.begin(), pair.variants.end(),
	                                  [&](const auto& v) { return v.state == keys.state_key; });
	if (pair.programs[0] == nullptr || variant == pair.variants.end() || variant->refused || variant->pipeline == nullptr) {
		out.var_why = pair.programs[0] == nullptr ? 0 : variant == pair.variants.end() ? 1 : variant->refused ? 2 : 3;
		return Paso::Variante; // H9 (un store: hueco)
	}
	// H14: el estado de dibujo, del mapa del executor; el ultimo hallado, el del worker.
	if (keys.last_state == nullptr || keys.last_state_key != keys.state_key) {
		const auto state_it = states.find(keys.state_key);
		if (state_it == states.end()) return Paso::Estado;
		keys.last_state_key = keys.state_key;
		keys.last_state     = state_it->second.get();
	}
	out.pair    = &pair;
	out.variant = static_cast<std::size_t>(variant - pair.variants.begin());
	out.state   = keys.last_state;
	return Paso::Ok;
}

} // namespace WeaveTabla
