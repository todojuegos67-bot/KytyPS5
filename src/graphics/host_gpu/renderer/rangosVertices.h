#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_RANGOSVERTICES_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_RANGOSVERTICES_H_
// (kyty-base-multihilo, paso 5-1) Los rangos de los buferes de vertices de una draw (puro: solo el ShaderVertexInputInfo),
// sacados de AcquireVertexBuffers sin cambios: tamano por descriptor, recogida, orden y union de rangos que se tocan.
// Despues, el camino de siempre recorta (ClampRangeSize) y pide cada rango (ObtainBuffer, M); el traductor usa
// Memory::FullyCommittedMt y LookupBufferMh. tests/RangosVerticesTest.cpp lo compara con la copia literal.
#include "common/assert.h"
#include "graphics/shader/recompiler/BufferFormat.h"
#include "graphics/shader/shader.h"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdint>

namespace Libs::Graphics {

[[nodiscard]] inline uint64_t VertexBufferDescriptorSize(const ShaderVertexInputBuffer& buffer,
                                           const ShaderVertexInputInfo& info) {
	if (buffer.stride != 0 || buffer.num_records == 0) {
		return static_cast<uint64_t>(buffer.stride) * buffer.num_records;
	}

	uint64_t size = 0;
	for (int i = 0; i < buffer.attr_num; i++) {
		const auto& resource = info.resources[buffer.attr_indices[i]];
		// RDNA2 OOB_SELECT=2 only checks NumRecords != 0. A constant attribute still
		// fetches its entire format; NumRecords is not a byte count in this mode.
		const uint64_t extent = resource.OutOfBounds() == 2
		                            ? static_cast<uint64_t>(buffer.attr_offsets[i]) +
		                                  ShaderRecompiler::Format::GetFormatInfo(resource.Format()).byte_size
		                            : buffer.num_records;
		size = std::max(size, extent);
	}
	return size;
}

struct RangoVertices {
	uint64_t base_address  = 0;
	uint64_t requested_end = 0;
};

// Los rangos unidos, ordenados por direccion; devuelve cuantos.
[[nodiscard]] inline uint32_t PlanificaRangosVertices(const ShaderVertexInputInfo& vs_input_info,
                                                      std::array<RangoVertices, ShaderVertexInputInfo::RES_MAX>& merged_ranges) {
	// Collect the non-empty guest vertex ranges.
	std::array<RangoVertices, ShaderVertexInputInfo::RES_MAX> ranges {};
	uint32_t                                                      range_count = 0;
	for (int i = 0; i < vs_input_info.buffers_num; i++) {
		const auto& vertex = vs_input_info.buffers[i];
		const auto  size   = VertexBufferDescriptorSize(vertex, vs_input_info);
		if (size == 0) {
			continue;
		}
		if (vertex.addr == 0 || size > UINT64_MAX - vertex.addr) {
			EXIT("invalid vertex buffer range: addr=0x%016" PRIx64 " size=0x%016" PRIx64 "\n",
			     vertex.addr, size);
		}
		ranges[range_count++] = {vertex.addr, vertex.addr + size};
	}

	std::sort(ranges.begin(), ranges.begin() + range_count,
	          [](const RangoVertices& left, const RangoVertices& right) {
		          return left.base_address < right.base_address;
	          });

	// Merge overlapping or touching ranges before acquiring host buffers.
	uint32_t merged_count = 0;
	for (uint32_t i = 0; i < range_count; i++) {
		const auto& range = ranges[i];
		if (merged_count != 0 &&
		    merged_ranges[merged_count - 1].requested_end >= range.base_address) {
			merged_ranges[merged_count - 1].requested_end =
			    std::max(merged_ranges[merged_count - 1].requested_end, range.requested_end);
			continue;
		}
		merged_ranges[merged_count++] = {range.base_address, range.requested_end};
	}

	return merged_count;
}

} // namespace Libs::Graphics

#endif
