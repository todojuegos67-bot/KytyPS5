#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_DECODIFICABUFER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_DECODIFICABUFER_H_
// (kyty-base-multihilo, paso 5b.2b) La decodificacion de un V# (pura: solo sus dwords), sacada de RenderExecutor::FindBuffers
// sin cambios. Despues, el camino de siempre recorta con Memory::ClampRangeSize (puede tomar el cerrojo) y busca el bufer
// (M); el traductor usa Memory::FullyCommittedMt (sin cerrojo; si no, corte) y LookupBufferMh.
// tests/DecodificaBuferTest.cpp la compara con la copia literal.
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/shader/shaderBindings.h"

#include <cstdint>
#include <utility>

namespace Libs::Graphics {

// (direccion, tamano pedido). Cualquiera de los dos 0: bufer nulo.
[[nodiscard]] inline std::pair<uint64_t, uint64_t> DecodificaBufer(const ShaderRecompiler::IR::DescriptorValue& value) {
	auto descriptor = DecodeNativeDescriptor<ShaderBufferResource>(value);
	const auto address = descriptor.Base48();
	const auto stride  = descriptor.Stride();
	const auto records = descriptor.NumRecords();
	// The descriptor has a 14-bit stride and 32-bit record count, so the product fits u64.
	const auto requested_size = stride != 0 ? static_cast<uint64_t>(stride) * records : records;
	return {address, requested_size};
}

} // namespace Libs::Graphics

#endif
