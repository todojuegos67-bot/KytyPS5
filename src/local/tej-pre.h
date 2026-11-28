#pragma once
// (tej-cose B2, KYTY_TEJ=4) Estado de barrera de las imagenes ANTES del draw PM4 en curso del trabajador.
// Image::SpeculativeEntry apunta aqui (solo en el hilo del trabajador, con t_log puesto) el estado de su entrada del
// overlay la primera vez que se toca desde el ultimo draw PM4. Si el paquete se corta antes de ese draw (hubo trabajo
// no-draw durante o despues de el), el estado que el paquete cosido asume es el de antes: lo que el render debe tener.
#include <cstdint>
#include <vector>

#include "graphics/host_gpu/graphicContext.h"

namespace TejPre {

struct E {
	const void*                                   image = nullptr;
	Libs::Graphics::VulkanImageState              state;
	std::vector<Libs::Graphics::VulkanImageState> sub;
	uint64_t                                      group    = 0;
	bool                                          inserted = false; // entrada creada desde el ultimo draw (no la usa lo que se queda)
};
inline thread_local std::vector<E>* t_log = nullptr;

inline void Note(const void* image, const Libs::Graphics::VulkanImageState& state,
                 const std::vector<Libs::Graphics::VulkanImageState>& sub, uint64_t group, bool inserted) {
	auto* const log = t_log;
	if (log == nullptr) return;
	for (const auto& e: *log)
		if (e.image == image) return;
	log->push_back({image, state, sub, group, inserted});
}

} // namespace TejPre
