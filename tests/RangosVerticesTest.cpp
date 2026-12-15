// (kyty-base-multihilo, paso 5-1) Igualdad de los rangos de los buferes de vertices: rangosVertices.h frente a la COPIA
// LITERAL de VertexBufferDescriptorSize y de la recogida/orden/union de AcquireVertexBuffers (189272975), sobre muchos
// ShaderVertexInputInfo sinteticos (direcciones que se solapan, se tocan o no, stride 0, OOB 2, tamanos 0, rangos
// invalidos: salida fatal recuperable comparada por su texto). Control: un campo cambiado a proposito. (En la copia, la
// funcion de tamano se llama ...Viejo: con el mismo nombre la busqueda por argumentos la haria ambigua.)
// Enlazar con tests/DecodificaColorApoyo.cpp (+ sus .o).
#include "graphics/host_gpu/renderer/rangosVertices.h"

#include <csetjmp>
#include <cstdio>
#include <random>
#include <string>
#include <utility>

namespace viejo {
using Libs::Graphics::ShaderVertexInputBuffer;
using Libs::Graphics::ShaderVertexInputInfo;
namespace ShaderRecompiler = Libs::Graphics::ShaderRecompiler;
namespace Prospero         = Libs::Graphics::Prospero;
static uint64_t VertexBufferDescriptorSizeViejo(const ShaderVertexInputBuffer& buffer,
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

struct VertexBufferRange {
	uint64_t                     base_address  = 0;
	uint64_t                     requested_end = 0;
	uint64_t                     acquired_end  = 0;
	std::pair<void*, uint64_t> binding;

	[[nodiscard]] uint64_t RequestedSize() const { return requested_end - base_address; }
};

uint32_t Plan(const ShaderVertexInputInfo& vs_input_info, std::array<VertexBufferRange, ShaderVertexInputInfo::RES_MAX>& out) {
	// Collect the non-empty guest vertex ranges.
	std::array<VertexBufferRange, ShaderVertexInputInfo::RES_MAX> ranges {};
	uint32_t                                                      range_count = 0;
	for (int i = 0; i < vs_input_info.buffers_num; i++) {
		const auto& vertex = vs_input_info.buffers[i];
		const auto  size   = VertexBufferDescriptorSizeViejo(vertex, vs_input_info);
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
	          [](const VertexBufferRange& left, const VertexBufferRange& right) {
		          return left.base_address < right.base_address;
	          });

	// Merge overlapping or touching ranges before acquiring host buffers.
	std::array<VertexBufferRange, ShaderVertexInputInfo::RES_MAX> merged_ranges {};
	uint32_t                                                      merged_count = 0;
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

	out = merged_ranges;
	return merged_count;
}
} // namespace viejo

extern std::jmp_buf* g_salida;
extern std::string   g_texto;

using namespace Libs::Graphics;

int main(int argc, char** argv) {
	const uint64_t casos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 500000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	uint64_t       dif = 0, dif_control = 0, fatales = 0, unidos = 0;
	for (int control = 0; control < 2; ++control) {
		std::mt19937_64 r(semilla);
		for (uint64_t c = 0; c < casos; ++c) {
			static ShaderVertexInputInfo vs;
			vs                = ShaderVertexInputInfo {};
			vs.buffers_num    = static_cast<int>(r() % (ShaderVertexInputInfo::RES_MAX + 1));
			vs.resources_num  = ShaderVertexInputInfo::RES_MAX;
			for (int i = 0; i < ShaderVertexInputInfo::RES_MAX; ++i)
				for (auto& f: vs.resources[i].fields) f = static_cast<uint32_t>(r());
			const uint64_t base = (r() % (uint64_t {1} << 36)) & ~uint64_t {0xf};
			for (int i = 0; i < vs.buffers_num; ++i) {
				auto& b       = vs.buffers[i];
				b.addr        = (r() % 16) == 0 ? 0 : base + (r() % 0x40000);
				b.stride      = (r() % 4) == 0 ? 0 : static_cast<uint32_t>(r() % 128);
				b.num_records = (r() % 6) == 0 ? 0 : static_cast<uint32_t>(r() % 4096);
				b.attr_num    = static_cast<int>(r() % 4);
				for (int a = 0; a < b.attr_num; ++a) {
					b.attr_indices[a] = static_cast<int>(r() % ShaderVertexInputInfo::RES_MAX);
					b.attr_offsets[a] = static_cast<uint32_t>(r() % 64);
				}
				if ((r() % 200) == 0) b.addr = ~uint64_t {0} - 8; // (rango invalido: salida fatal)
			}
			std::array<viejo::VertexBufferRange, ShaderVertexInputInfo::RES_MAX> a {};
			std::array<RangoVertices, ShaderVertexInputInfo::RES_MAX>             b {};
			uint32_t    na = 0, nb = 0;
			bool        fa = false, fb = false;
			std::string ta, tb;
			{
				std::jmp_buf jb;
				g_salida = &jb;
				if (setjmp(jb) == 0) na = viejo::Plan(vs, a);
				else fa = true, ta = g_texto;
				g_salida = nullptr;
			}
			{
				std::jmp_buf jb;
				g_salida = &jb;
				if (setjmp(jb) == 0) nb = PlanificaRangosVertices(vs, b);
				else fb = true, tb = g_texto;
				g_salida = nullptr;
			}
			if (control == 1 && !fb && nb > 0) b[0].requested_end ^= 1u;
			bool igual = fa == fb && ta == tb && (fa || na == nb);
			if (igual && !fa)
				for (uint32_t i = 0; i < na; ++i)
					igual = igual && a[i].base_address == b[i].base_address && a[i].requested_end == b[i].requested_end;
			if (control == 0) {
				if (fa) ++fatales;
				else if (static_cast<int>(na) < vs.buffers_num) ++unidos;
			}
			if (!igual) ++(control == 0 ? dif : dif_control);
		}
	}
	std::printf("[rangos-vertices] semilla %llu: %llu draws (con rangos unidos %llu, salida fatal igual %llu): DIFERENCIAS %llu; "
	            "control (campo cambiado): %llu -> %s\n",
	            (unsigned long long)semilla, (unsigned long long)casos, (unsigned long long)unidos,
	            (unsigned long long)fatales, (unsigned long long)dif, (unsigned long long)dif_control,
	            dif_control != 0 ? "DETECTADO" : "NO DETECTADO");
	const bool ok = dif == 0 && dif_control != 0;
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
