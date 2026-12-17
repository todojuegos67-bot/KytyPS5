#pragma once
// wolv-weave-b camino 2, pieza (2a): busqueda de pipelines graficos SIN CREAR para los workers del weave.
// Modelo de seguridad del weave (local/weave.h, copiado/adaptado de DevList1454/KytyPS5 weave-base, GPL-2):
//  - el worker solo lee el mapa dentro de un Weave::DrawScope;
//  - el hilo GPU hace toda escritura estructural (insertar en el mapa, terminar un pipeline pendiente) dentro de un
//    Weave::Hold, que espera a que ningun worker este dentro de un draw y los deja fuera hasta cerrar.
// Un worker nunca crea: si el pipeline falta o aun compila, devuelve nullptr con el motivo y la parcela se desconfia
// (la hace el hilo GPU, que si crea). Sin Weave::Active() el Hold no hace nada: apagado = identico.

#include "local/weave.h"

#include <cstdint>
#include <utility>

namespace Libs::Graphics::WeavePipeline {

enum class Miss : uint8_t { None = 0, Absent, Pending };

[[nodiscard]] inline const char* MissName(Miss miss) noexcept {
	switch (miss) {
		case Miss::None: return "ninguno";
		case Miss::Absent: return "pipeline-no-creado";
		case Miss::Pending: return "pipeline-compilando";
	}
	return "?";
}

// Lo que pide un worker a TryGetGraphicsPipeline: no crear y el motivo si no hay pipeline.
struct Lookup {
	Miss miss = Miss::None;
};

// Worker (dentro de un DrawScope): el pipeline ya hecho y terminado, o nullptr y el motivo. No escribe nada compartido.
template <class Map, class Key>
[[nodiscard]] auto* FindNoCreate(const Map& map, const Key& key, Lookup& lookup) {
	using Pipeline = typename Map::mapped_type::element_type;
	const auto iter = map.find(key);
	if (iter == map.end()) {
		lookup.miss = Miss::Absent;
		return static_cast<Pipeline*>(nullptr);
	}
	auto& found = *iter->second;
	if (found.pending != nullptr || !found.pipeline) {
		lookup.miss = Miss::Pending;
		return static_cast<Pipeline*>(nullptr);
	}
	lookup.miss = Miss::None;
	return &found;
}

// Hilo GPU: insertar en el mapa (puede rehacer sus cubos) con los workers fuera.
template <class Map, class Key, class Value>
auto Publish(Map& map, Key&& key, Value&& value) {
	const Weave::Hold hold;
	return map.emplace(std::forward<Key>(key), std::forward<Value>(value));
}

// Hilo GPU: un pipeline que compilaba pasa a terminado (pipeline puesto, pending soltado) con los workers fuera.
template <class Pipeline, class Handle>
void Finish(Pipeline& pipeline, Handle handle) {
	const Weave::Hold hold;
	pipeline.pipeline = handle;
	pipeline.pending.reset();
}

} // namespace Libs::Graphics::WeavePipeline
