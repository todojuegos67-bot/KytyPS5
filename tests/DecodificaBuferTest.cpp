// (kyty-base-multihilo, paso 5b.2b) Igualdad de la decodificacion de un V#: decodificaBufer.h frente a la COPIA LITERAL de
// las lineas anteriores de RenderExecutor::FindBuffers (c0bf14a96), sobre muchos V# sinteticos (direccion, stride, records,
// dwords al azar y casos limite). Control: un campo cambiado a proposito.
//   (mismas -I del emulador) clang++ -std=c++20 -DFMT_HEADER_ONLY tests/DecodificaBuferTest.cpp tests/DecodificaColorApoyo.cpp
//   (+ los .o de DecodificaColorApoyo: tile, gpu_format, textureCommon, vulkanCommon) && ./a.out 2000000 <semilla>
#include "graphics/host_gpu/renderer/pipeline/decodificaBufer.h"

#include <cstdio>
#include <random>

namespace viejo {
using namespace Libs::Graphics;
std::pair<uint64_t, uint64_t> Decod(const ShaderRecompiler::IR::DescriptorValue& value) {
	const ShaderRecompiler::IR::DescriptorValue* v = &value;
	struct { const ShaderRecompiler::IR::DescriptorValue* b; const ShaderRecompiler::IR::DescriptorValue& operator[](int) const { return *b; } } buffers {v};
	const struct { decltype(buffers) buffers; } snapshot {buffers};
	const int i = 0;
		auto descriptor = DecodeNativeDescriptor<ShaderBufferResource>(snapshot.buffers[i]);
		const auto address = descriptor.Base48();
		const auto stride  = descriptor.Stride();
		const auto records = descriptor.NumRecords();
		// The descriptor has a 14-bit stride and 32-bit record count, so the product fits u64.
		const auto requested_size = stride != 0 ? static_cast<uint64_t>(stride) * records : records;
		return {address, requested_size};
}
} // namespace viejo

using namespace Libs::Graphics;

int main(int argc, char** argv) {
	const uint64_t casos   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	uint64_t       dif = 0, dif_control = 0, nulos = 0;
	for (int control = 0; control < 2; ++control) {
		std::mt19937_64 r(semilla);
		for (uint64_t c = 0; c < casos; ++c) {
			ShaderRecompiler::IR::DescriptorValue v;
			v.dword_count = (r() % 2) ? 4 : 8;
			for (auto& d: v.dwords) d = static_cast<uint32_t>(r());
			switch (r() % 6) {
				case 0: v.dwords[0] = 0, v.dwords[1] &= 0xffff0000u; break; // (direccion 0)
				case 1: v.dwords[2] = 0; break;                          // (sin records)
				case 2: v.dwords[1] &= 0xc000ffffu; break;              // (stride 0)
				case 3: v.dwords[1] |= 0x3fff0000u, v.dwords[2] = 0xffffffffu; break; // (producto maximo)
				default: break;
			}
			const auto a = viejo::Decod(v);
			auto       b = DecodificaBufer(v);
			if (control == 1 && b.second != 0) b.second ^= 4u;
			if (control == 0 && (a.first == 0 || a.second == 0)) ++nulos;
			if (a != b) ++(control == 0 ? dif : dif_control);
		}
	}
	std::printf("[decodifica-bufer] semilla %llu: %llu V# (nulos %llu): DIFERENCIAS %llu; control (campo cambiado): %llu -> %s\n",
	            (unsigned long long)semilla, (unsigned long long)casos, (unsigned long long)nulos, (unsigned long long)dif,
	            (unsigned long long)dif_control, dif_control != 0 ? "DETECTADO" : "NO DETECTADO");
	const bool ok = dif == 0 && dif_control != 0;
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
