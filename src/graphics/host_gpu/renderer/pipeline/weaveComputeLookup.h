#pragma once
// wolv-weave-c (opcion B, paso 2): programa y pipeline de COMPUTO sin crear para los workers del weave.
// Mismo modelo que (2a)/(2d) (busqueda de pipelines y de programas sin crear):
//  - el worker solo lee, dentro de un Weave::DrawScope; el hilo GPU escribe lo que el worker lee dentro de un Weave::Hold.
//  - un worker nunca crea, traduce, expande, compila ni cuenta: si falta algo, el motivo, y el dispatch corta.
// La clave de un programa de computo lleva el codigo expandido de sus llamadas (ExpandShaderFunctions: lee la memoria
// del juego y escribe las caches del expansor). El worker no expande: solo toma shaders SIN LLAMADAS (clave con codigo
// expandido vacio) que el hilo GPU ya encontro con programa para la misma clave (shader, tamano, ola, cuenta de datos
// de usuario, estado estatico): ese conjunto (`ComputeReady`) lo escribe el hilo GPU en ProgramCache::Get. Si el hilo
// GPU cambia lo que hace saltar un shader entero (gave_up_shaders), vacia el conjunto: el worker vuelve a cortar hasta
// que el hilo GPU lo vuelva a encontrar.
// Sin Weave::Active() el Hold no hace nada: apagado = identico.

#include "local/weave.h"

#include <cstdint>
#include <unordered_set>

namespace Libs::Graphics::WeaveCompute {

enum class Miss : uint8_t {
	None = 0,
	NotReady,   // shader con llamadas, o el hilo GPU aun no lo encontro con programa (clave con expansion vacia)
	Rt,         // division de llamadas de trazado (KYTY_RT_CALLABLES) o pipeline de trazado: siempre corta
	Variant,    // variante de traduccion A/B (fuera de las caches)
	Absent,     // pipeline de computo aun no creado
	Pending,    // pipeline de computo compilando (KYTY_NO_STALL) o sin hacer
};

[[nodiscard]] inline const char* MissName(Miss miss) noexcept {
	switch (miss) {
		case Miss::None: return "ninguno";
		case Miss::NotReady: return "computo-sin-clave";
		case Miss::Rt: return "computo-rt";
		case Miss::Variant: return "computo-variante";
		case Miss::Absent: return "pipeline-computo-no-creado";
		case Miss::Pending: return "pipeline-computo-compilando";
	}
	return "?";
}

struct Lookup {
	Miss miss = Miss::None;
};

// Claves (hash de shader, tamano, ola, cuenta de datos de usuario y estado estatico) con programa sin llamadas.
class Ready {
public:
	// Hilo GPU: con los workers fuera (solo si la cache es la que leen los workers).
	void Mark(bool shared, uint64_t key) {
		if (!shared || m_keys.contains(key)) return; // (contains: lectura del propio escritor, sin Hold)
		const Weave::Hold hold;
		m_keys.insert(key);
	}
	void Clear(bool shared) {
		if (!shared || m_keys.empty()) return;
		const Weave::Hold hold;
		m_keys.clear();
	}
	// Worker (dentro de un DrawScope).
	[[nodiscard]] bool Contains(uint64_t key) const { return m_keys.contains(key); }
	[[nodiscard]] size_t Size() const { return m_keys.size(); }

private:
	std::unordered_set<uint64_t> m_keys;
};

// Worker (dentro de un DrawScope): el pipeline de computo hecho y terminado, o nullptr y el motivo. No escribe nada
// compartido (ni rt_dropped: un programa de trazado corta antes).
template <class Map, class Key>
[[nodiscard]] auto* FindPipelineNoCreate(const Map& map, const Key& key, Lookup& lookup) {
	using Pipeline = typename Map::mapped_type::element_type;
	const auto iter = map.find(key);
	if (iter == map.end()) {
		lookup.miss = Miss::Absent;
		return static_cast<Pipeline*>(nullptr);
	}
	auto& found = *iter->second;
	if (found.rt_ready != nullptr || found.rt_dropped != nullptr) {
		lookup.miss = Miss::Rt;
		return static_cast<Pipeline*>(nullptr);
	}
	if ((found.build_ready != nullptr && !found.build_ready->load(std::memory_order_acquire)) || !found.pipeline) {
		lookup.miss = Miss::Pending;
		return static_cast<Pipeline*>(nullptr);
	}
	lookup.miss = Miss::None;
	return &found;
}

// Hilo GPU: insertar en el mapa de pipelines de computo con los workers fuera (solo con el weave: Hold vacio si no).
template <class Map, class Key, class Value>
auto Publish(Map& map, Key&& key, Value&& value) {
	const Weave::Hold hold;
	return map.emplace(std::forward<Key>(key), std::forward<Value>(value));
}

} // namespace Libs::Graphics::WeaveCompute
