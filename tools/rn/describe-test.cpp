// Prueba local: replica del estado de pagina real (lectura "limpia" que FALLA, como la region del arena marcada GPU) y una
// DCB de sombras sintetica con los paquetes que escribe el juego: Describe debe dar COMPLETA.
#include "native/rn/render-nativo.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
namespace Libs::Graphics { bool HostMemoryRangeIsReadable(uint64_t, uint64_t) { return false; } }
namespace Libs::LibKernel::Memory {
bool TryReadGpuCleanBackingToHost(uint64_t, void*, uint64_t) { return false; }
bool TryReadBackingToHost(uint64_t a, void* o, uint64_t n) { std::memcpy(o, reinterpret_cast<const void*>(a), n); return true; }
}
namespace RnSombras {
bool Activo() { return false; }
void OnOpen(uint32_t, const char*, const uint32_t*) {}
void OnDraw(uint32_t, const RenderNativo::Rec&, const uint32_t*) {}
void OnClose(uint32_t, const uint32_t*, uint32_t, const uint32_t*) {}
void OnAbort(uint32_t) {}
}
namespace P = Libs::Graphics::Pm4;
static std::vector<uint8_t> leer(const char* f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
alignas(256) static uint8_t vs_code[4096], ps_code[4096];
alignas(16) static uint64_t lista[8], ps_lista[8];
alignas(16) static uint32_t vsharp_pos[8], vsharp_inst[8], ps_l2[16], ps_l3[32];
alignas(16) static float inst[4][64];
alignas(16) static float camara_vista[0x720 / 4], camara_fija[0x720 / 4];
alignas(16) static uint32_t params[4] = {0x720 / 4, 0x720 / 4, 0, 0};
alignas(16) static uint16_t idx[64];
alignas(16) static float lod[4][4] = {{2.0f, 2.0f, 2.0f, 2.0f}};
alignas(16) static float pos[64 * 3];
static void vsharp(uint32_t* v, const void* base, uint32_t stride, uint32_t n) {
	const auto a = reinterpret_cast<uint64_t>(base);
	v[0] = static_cast<uint32_t>(a), v[1] = static_cast<uint32_t>((a >> 32) & 0xffff) | (stride << 16), v[2] = n, v[3] = 0;
}
int main(int argc, char** argv) {
	auto vs = leer(argv[1]), ps = leer(argv[2]);
	std::memcpy(vs_code, vs.data(), vs.size());
	std::memcpy(ps_code, ps.data(), ps.size());
	// lista del VS: [0] V# posicion en +0x10, [1] camara fija, [2] V# instancias en +0x10
	vsharp(vsharp_pos + 4, pos, 12, 64);
	vsharp(vsharp_inst + 4, inst, 256, 4);
	lista[0] = reinterpret_cast<uint64_t>(vsharp_pos);
	lista[1] = reinterpret_cast<uint64_t>(camara_fija);
	lista[2] = reinterpret_cast<uint64_t>(vsharp_inst);
	for (int i = 0; i < 12; ++i) inst[0][i] = float(i + 1);
	std::vector<uint32_t> d;
	const auto sh = [&](uint32_t reg, std::initializer_list<uint32_t> v) {
		d.push_back(0xC0000000u | (uint32_t(v.size()) << 16) | (P::IT_SET_SH_REG << 8));
		d.push_back(reg);
		for (auto x: v) d.push_back(x);
	};
	const auto a = [](const void* p) { return reinterpret_cast<uint64_t>(p); };
	// copia lineal de la vista de la cascada a la camara fija (V# origen / destino / parametros, como 0x912e60)
	const uint64_t src = a(camara_vista), dst = a(camara_fija), par = a(params);
	sh(P::COMPUTE_USER_DATA_0, {uint32_t(src), uint32_t(src >> 32) | 0x00040000u, 0x720 / 4, 0x00014004u, uint32_t(dst),
	                            uint32_t(dst >> 32) | 0x00040000u, 0x720 / 4, 0x00014004u, uint32_t(par),
	                            uint32_t(par >> 32) | 0x00100000u, 1, 0x0004dfacu});
	d.push_back(0xC0030000u | (P::IT_DISPATCH_DIRECT << 8)); d.push_back(29); d.push_back(1); d.push_back(1); d.push_back(0x41);
	sh(P::SPI_SHADER_PGM_LO_ES, {uint32_t(a(vs_code) >> 8), uint32_t(a(vs_code) >> 40)});
	sh(P::SPI_SHADER_PGM_LO_PS, {uint32_t(a(ps_code) >> 8), uint32_t(a(ps_code) >> 40)});
	sh(P::SPI_SHADER_USER_DATA_GS_0, {uint32_t(a(lista)), uint32_t(a(lista) >> 32)});
	ps_lista[1] = a(camara_fija), ps_lista[2] = a(ps_l2), ps_lista[3] = a(ps_l3);
	vsharp(ps_l2 + 4, inst, 256, 4);
	vsharp(ps_l2 + 8, lod, 16, 4);
	sh(P::SPI_SHADER_USER_DATA_PS_0, {uint32_t(a(ps_lista)), uint32_t(a(ps_lista) >> 32)});
	d.push_back(0xC0012600u); d.push_back(uint32_t(a(idx))); d.push_back(uint32_t(a(idx) >> 32)); // INDEX_BASE
	d.push_back(0xC0017A00u); d.push_back(0x20000243u); d.push_back(0x400u); // VGT_INDEX_TYPE 16 bits
	const size_t draw_at = d.size();
	d.push_back(0xC0033500u); d.push_back(36); d.push_back(0); d.push_back(36); d.push_back(0); // DRAW_INDEX_OFFSET_2
	RenderNativo::g_mode.store(1);
	RenderNativo::Cap c;
	c.pass = 0;
	RenderNativo::g_pass_shadow[0] = true;
	c.s.Reset();
	RenderNativo::ScanRange(c, d.data(), d.data() + d.size());
	RenderNativo::Rec out;
	const int got = RenderNativo::Lookup(d.data() + draw_at, 5, out);
	std::printf("lookup %d desc %s vs %u obj0 %g cam_src %s ibase %s icount %u copias %llu directas %llu\n", got,
	            RenderNativo::DescNames[out.desc], out.vs, double(out.obj[0]), out.cam_src == src ? "OK" : "MAL",
	            out.ibase == a(idx) ? "OK" : "MAL", out.icount,
	            (unsigned long long)RenderNativo::g_copias_lineales.load(), (unsigned long long)RenderNativo::g_lee_directas.load());
	{ uint64_t h=0; uint32_t dw=0; bool ok=RenderNativo::ProgramHash(a(ps_code),h,dw); std::printf("ps hash ok=%d %llx %u clase %u\n",ok,(unsigned long long)h,dw,(unsigned)RenderNativo::ClaseDePs(h,dw)); }
	return out.desc == RenderNativo::DOk ? 0 : 1;
}
