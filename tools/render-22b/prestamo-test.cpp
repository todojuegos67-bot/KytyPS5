// Prueba de KYTY_PRESTAMO: planes al azar con tablas indirectas de imagenes (densas, por registros y por bufer), memoria al
// azar con lecturas que fallan, y todo lo que devuelve MaterializeResources (exito o fallo) en un resumen de 64 bits. El
// mismo programa se enlaza con el codigo de antes y con el nuevo (pruebas.sh): los resumenes tienen que ser iguales.
// Uso: prestamo-test <casos> [semilla]   -> "resumen <hex> hechas N falladas M"; por stderr, peticiones de memoria y tiempo.
#include "graphics/shader/recompiler/ir/ShaderIR.h"
#include "graphics/shader/recompiler/ir/passes/ResourceMaterialization.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <random>
#include <thread>
#include <unordered_map>

static std::atomic<uint64_t> g_news {0};
void* operator new(size_t n) { g_news.fetch_add(1, std::memory_order_relaxed); if (void* p = std::malloc(n ? n : 1)) return p; std::abort(); }
void  operator delete(void* p) noexcept { std::free(p); }
void  operator delete(void* p, size_t) noexcept { std::free(p); }

namespace Common { // (lo que assert.h pide)
int DbgExitIfHandler(const char* expr, const char* file, int line) { std::printf("EXIT_IF %s %s:%d\n", expr, file, line); return 1; }
int DbgExitHandler(const char* file, int line, std::string_view t) { std::printf("EXIT %s:%d %.*s\n", file, line, int(t.size()), t.data()); return 1; }
void DbgExit(int) { std::fflush(stdout); std::abort(); }
}
using namespace Libs::Graphics;
using namespace Libs::Graphics::ShaderRecompiler::IR;
using Dim = ShaderRecompiler::Decoder::ImageDimension;

// SOLO_VALORES: sin materializaciones anidadas ni cuenta de lecturas, para el modo 2 (que lee tres veces). Anidadas no se
// puede: los tramos `thread_local` de siempre (table_span) los pisa la de dentro, segun en que lectura caiga; comparado con
// el codigo de antes cae en la misma y da igual, entre las tres pasadas del modo 2 no.
static const bool g_solo_valores = std::getenv("SOLO_VALORES") != nullptr;

namespace {

struct Memoria {
	static constexpr uint64_t Base = 0x100000, Palabras = 0x8000;
	std::vector<uint32_t>     w = std::vector<uint32_t>(Palabras);
	uint32_t                  falla_cada = 0; // (una palabra de cada tantas no se lee)
	uint32_t                  tramos     = 1; // (0: ninguna lectura por tramos)
	uint64_t                  lecturas = 0, sincronias = 0;
	int                       anidada = 0; // (otra materializacion dentro de una lectura)
	const ResourcePlan*       otra = nullptr;
	const SrtRuntime*         otra_runtime = nullptr;
	uint64_t                  resumen_anidado = 0;
	bool Vale(uint64_t a) const {
		return a >= Base && a + 4 <= Base + Palabras * 4 && (a & 3) == 0 && (falla_cada == 0 || (a / 4 * 2654435761u >> 7) % falla_cada != 0);
	}
	static bool Leer(void* u, uint64_t a, uint32_t* v);
	static bool Tramo(void* u, uint64_t a, uint32_t* v, uint32_t n, bool) {
		auto& m = *static_cast<Memoria*>(u);
		if (m.tramos == 0 || n > 1024) return false;
		for (uint32_t i = 0; i < n; ++i) if (!m.Vale(a + i * 4)) return false;
		for (uint32_t i = 0; i < n; ++i) v[i] = m.w[(a - Base) / 4 + i];
		return true;
	}
	static bool     Sinc(void* u, uint64_t, uint64_t) { ++static_cast<Memoria*>(u)->sincronias; return true; }
	static uint64_t Fin(void*, uint64_t) { return Base + Palabras * 4; }
};

struct Resumen {
	uint64_t h = 0x9e3779b97f4a7c15ull;
	void     Mete(uint64_t v) { h = (h ^ v) * 0xff51afd7ed558ccdull; h ^= h >> 33; }
	void     Mete(const std::vector<uint32_t>& v) { Mete(v.size()); for (auto x: v) Mete(x); }
	void     Mete(const std::vector<DescriptorValue>& v) { Mete(v.size()); for (auto& d: v) { Mete(d.dword_count); for (auto x: d.dwords) Mete(x); } }
	void     Mete(const std::string& s) { Mete(s.size()); for (unsigned char c: s) Mete(c); }
	void     Mete(const ResourceSpecialization& s) {
		Mete(s.buffers.size());
		for (auto& b: s.buffers) Mete(b.packed_stride), Mete(uint64_t(b.descriptor_format)), Mete(b.descriptor_swizzle), Mete(b.byte_base_offset);
		Mete(s.images.size());
		for (auto& i: s.images)
			for (uint64_t x: {uint64_t(i.numeric_class), uint64_t(i.dimension), uint64_t(i.mip_count), uint64_t(i.conversion_format), uint64_t(i.shader_swizzle),
			                  uint64_t(i.indirect_root), uint64_t(i.indirect_mapping_offset), uint64_t(i.indirect_search_iterations), uint64_t(i.cube), uint64_t(i.fmask)}) Mete(x);
	}
};

// Los destinos se quedan de un caso al siguiente (como los del emulador): un fallo no los toca.
struct Destino { ResourceSnapshot s; ResourceSpecialization e; MaterializeReport r; };

bool Materializa(const ResourcePlan& plan, const SrtRuntime& rt, ResourceSpecializationGuard* guarda, Destino& d, Resumen& out) {
	const ResourceSpecialization* prestada = nullptr;
	const bool ok = MaterializeResources(plan, rt, d.s, d.e, &d.r, guarda, guarda ? &prestada : nullptr);
	out.Mete(ok); out.Mete(d.r.reason); out.Mete(d.r.dropped_candidates); out.Mete(d.r.dropped_shapes); out.Mete(d.r.dropped_summary); out.Mete(d.r.fmask_changed);
	out.Mete(d.s.buffers); out.Mete(d.s.images); out.Mete(d.s.samplers); out.Mete(d.s.flattened_srt); out.Mete(d.s.user_data);
	out.Mete(uint64_t(d.s.uniform_fill.kind)); out.Mete(d.s.uniform_fill.value);
	if (ok) out.Mete(prestada ? *prestada : d.e);
	return ok;
}

bool Memoria::Leer(void* u, uint64_t a, uint32_t* v) {
	auto& m = *static_cast<Memoria*>(u);
	++m.lecturas;
	if (m.otra != nullptr && m.anidada == 0 && m.lecturas % 37 == 0) {
		m.anidada = 1;
		Destino d; Resumen r;
		Materializa(*m.otra, *m.otra_runtime, nullptr, d, r);
		m.resumen_anidado ^= r.h;
		m.anidada = 0;
	}
	if (!m.Vale(a)) return false;
	*v = m.w[(a - Base) / 4];
	return true;
}

struct Caso { ResourcePlan plan; std::vector<uint32_t> ud; };

Caso Crea(std::mt19937_64& g) {
	const auto R = [&](uint64_t n) { return uint32_t(g() % n); };
	Program    p;
	p.stage = R(3) ? ShaderType::Compute : ShaderType::Pixel;
	p.shader_hash = g();
	p.srt_plan_complete = p.resource_tracking_complete = true;
	auto  b  = std::make_unique<Block>();
	auto& vb = *b;
	p.blocks.push_back(b.get()); p.block_info.push_back({.id = 0}); p.block_storage.push_back(std::move(b));
	Caso c;
	const auto Usuario = [&](uint32_t valor) {
		const auto reg = uint32_t(c.ud.size());
		c.ud.push_back(valor);
		return Value(&vb.AppendNewInst(ValueOpcode::GetUserData, {Value(static_cast<ScalarReg>(reg))}));
	};
	MemoryInfo mi; mi.kind = ResourceKind::ScalarAddress; mi.planning_only = true;
	p.memory_info.push_back(mi);
	const auto Lee = [&](uint32_t direccion) { // una palabra de memoria por su direccion en user data, con una cadena de operaciones delante
		auto dir = Usuario(direccion);
		for (uint32_t i = R(12); i-- > 0;) dir = Value(&vb.AppendNewInst(ValueOpcode::IAdd32, {dir, Value(0u)}));
		auto& h = vb.AppendNewInst(ValueOpcode::GetAddressResource, {dir, Value(0u)});
		auto& l = vb.AppendNewInst(ValueOpcode::LoadAddressU32, {Value(&h), Value(0u), Value(0u), Value(true)});
		l.SetFlags(MemoryFlags {.index = 0, .pc = 0x40});
		const auto slot = uint32_t(p.srt_reads.size());
		p.srt_reads.push_back({Value(&l), slot});
		auto& srt = vb.AppendNewInst(ValueOpcode::GetSrtResource);
		return Value(&vb.AppendNewInst(ValueOpcode::ReadConst, {Value(&srt), Value(slot)}));
	};
	const auto Fuente = [&](std::initializer_list<Value> d) {
		DescriptorSource s; s.dword_count = uint32_t(d.size());
		std::copy(d.begin(), d.end(), s.dwords.begin());
		p.descriptor_sources.push_back(s);
		return uint32_t(p.descriptor_sources.size() - 1);
	};
	const auto Dir  = [&](uint32_t lim) { return uint32_t(Memoria::Base + R(lim) * 4); };
	const auto Dims = [&] { constexpr Dim d[] {Dim::Dim2D, Dim::Dim2D, Dim::Dim3D, Dim::Dim2DArray}; return d[R(4)]; };
	for (uint32_t n = R(3); n-- > 0;) {
		const auto s = Fuente({R(2) ? Lee(Dir(64)) : Usuario(uint32_t(g())), Usuario(uint32_t(g())), Usuario(R(4096)), Usuario(uint32_t(g()))});
		p.info.buffers.push_back({.source = s});
	}
	for (uint32_t n = 1 + R(4); n-- > 0;) {
		ImageResource im;
		im.resource_class = ImageResourceClass::Sampled; im.numeric_class = Prospero::TextureNumericClass::Float; im.dimension = Dims();
		im.read = true;
		if (R(4) == 0) {
			im.source = Fuente({Usuario(uint32_t(g())), Usuario(uint32_t(Prospero::BufferFormat::k8_8_8_8UNorm) << 20), Usuario(0), Usuario(uint32_t(Prospero::ImageType::kColor2D) << 28 | 0xfac),
			                    Usuario(0), Usuario(0), Usuario(0), Usuario(0)});
		} else {
			DescriptorSource::IndirectImage t;
			const auto forma = R(3);
			t.table_offset = R(64) * 32;
			if (forma == 2) { // por bufer
				const auto paso = 4u << R(4);
				t.selector_stride = paso; t.selector_offset = R(paso / 4) * 4;
				t.material_source = Fuente({Usuario(Dir(4096)), Usuario(paso << 16), Usuario(1 + R(48)), Usuario(0)});
				t.heap_source     = Fuente({Usuario(uint32_t(Memoria::Base + 0x8000)), Usuario(0), Usuario(R(5) ? 32u * 200 : 32u * R(20)), Usuario(0)});
			} else {
				t.heap_source = Fuente({R(2) ? Lee(uint32_t(Memoria::Base + 16)) : Usuario(uint32_t(Memoria::Base + 0x8000)), Value(0u)});
				if (forma == 0) {
					t.key_bound = 1 + R(40);
					if (R(2)) t.bound_source = Fuente({R(2) ? Lee(Dir(8)) : Usuario(R(t.key_bound + 2))}), t.bound_signed = R(2);
				} else {
					t.item_bound = 1 + R(40); t.selector_stride = 4 * (1 + R(40)); t.selector_offset = R(32) * 4;
					t.material_source = Fuente({Usuario(Dir(4096)), Value(0u)});
				}
			}
			im.source = R(2) ? t.heap_source : Fuente({Value(0u)});
			if (im.source == t.heap_source && p.descriptor_sources[im.source].indirect_image) im.source = Fuente({Value(0u)});
			p.descriptor_sources[im.source].indirect_image = t;
		}
		p.info.images.push_back(im);
	}
	for (uint32_t n = R(3); n-- > 0;) p.info.samplers.push_back({.source = Fuente({Usuario(uint32_t(g())), Usuario(0), Usuario(0), Usuario(0)})});
	for (uint32_t i = 0; i < p.info.samplers.size(); ++i) p.info.sampled_pairs.push_back({.image = R(p.info.images.size()), .sampler = i});
	c.plan = ExtractResourcePlan(p);
	return c;
}

void Rellena(Memoria& m, std::mt19937_64& g) {
	const auto R = [&](uint64_t n) { return uint32_t(g() % n); };
	for (uint32_t i = 0; i < 0x2000; ++i) m.w[i] = R(6) == 0 ? uint32_t(g()) : R(40); // claves (algunas viejas) y punteros
	for (uint32_t i = 0; i < 8; ++i) m.w[i] = R(20);
	m.w[4] = uint32_t(Memoria::Base + 0x8000);
	const uint32_t clases = 1 + R(3), distintas = 1 + R(20), nulas = 2 + R(8);
	for (uint32_t t = 0x2000 / 8; t < 0x3000 / 8 + 64; ++t) {
		uint32_t* d = &m.w[t * 8];
		std::fill_n(d, 8, 0u);
		if (R(nulas) == 0) continue;
		constexpr Prospero::BufferFormat f[] {Prospero::BufferFormat::k8_8_8_8UNorm, Prospero::BufferFormat::k32UInt, Prospero::BufferFormat::k16_16_16_16Float};
		constexpr Prospero::ImageType    k[] {Prospero::ImageType::kColor2D, Prospero::ImageType::kColor3D, Prospero::ImageType::kCube};
		d[0] = 0x40 + R(distintas);
		d[1] = uint32_t(f[R(clases)]) << 20;
		d[3] = uint32_t(k[R(clases)]) << 28 | 0xfac;
		if (R(60) == 0) d[4] = 7u << 16 | 3;     // capa base fuera de rango
		if (R(60) == 0) d[2] = 0xf0003000u;      // bits reservados
	}
}

uint64_t Corre(uint32_t casos, uint64_t semilla, uint64_t* hechas, uint64_t* falladas) {
	std::mt19937_64 g(semilla);
	Resumen         r;
	Destino         d;
	Memoria         m;
	for (uint32_t i = 0; i < casos; ++i) {
		const auto c = Crea(g), otra = Crea(g);
		m.falla_cada = g() % 3 == 0 ? 50 + uint32_t(g() % 5000) : 0;
		m.tramos     = g() % 4 != 0;
		SrtRuntime rt {.user_data = c.ud, .read_memory = Memoria::Leer, .userdata = &m, .read_specialization_memory = Memoria::Leer, .sync_memory = Memoria::Sinc,
		               .try_read_memory_span = Memoria::Tramo, .mapping_end = g() % 2 ? Memoria::Fin : nullptr};
		SrtRuntime rt2 = rt; rt2.user_data = otra.ud;
		m.otra = g() % 4 == 0 && !g_solo_valores ? &otra.plan : nullptr; m.otra_runtime = &rt2;
		ResourceSpecializationGuard guarda;
		const bool con_guarda = g() % 2;
		for (uint32_t v = 0; v < 4; ++v) {
			if (v != 1) Rellena(m, g);
			(Materializa(c.plan, rt, con_guarda ? &guarda : nullptr, d, r) ? *hechas : *falladas)++;
			if (!g_solo_valores) r.Mete(m.lecturas), r.Mete(m.sincronias); // (y las mismas lecturas, en el mismo numero)
			r.Mete(m.resumen_anidado);
		}
	}
	return r.h;
}

} // namespace

int main(int argc, char** argv) {
	const uint32_t casos   = argc > 1 ? uint32_t(std::atoi(argv[1])) : 2000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 0) : 22;
	uint64_t       hechas = 0, falladas = 0;
	const auto     h = Corre(casos, semilla, &hechas, &falladas);
	// Varios hilos a la vez (los obreros del tejido materializan tambien): cada uno su monton.
	uint64_t                 hilos[4] {}, hh[4] {}, hf[4] {};
	std::vector<std::thread> t;
	for (int i = 0; i < 4; ++i) t.emplace_back([&, i] { hilos[i] = Corre(casos / 8 + 1, semilla + 1 + i, &hh[i], &hf[i]); });
	for (auto& x: t) x.join();
	Resumen total; total.Mete(h);
	for (auto x: hilos) total.Mete(x);
	std::printf("resumen %016llx hechas %llu falladas %llu\n", (unsigned long long)total.h, (unsigned long long)hechas, (unsigned long long)falladas);
	// Coste de un plan como el de las luces: una tabla de 32 registros, la misma memoria.
	std::mt19937_64 g(7);
	Memoria         m;
	Caso            c;
	Destino         d;
	Rellena(m, g);
	SrtRuntime rt;
	for (;;) { // (el primero con dos tablas que materializa)
		c  = Crea(g);
		rt = {.user_data = c.ud, .read_memory = Memoria::Leer, .userdata = &m, .read_specialization_memory = Memoria::Leer, .sync_memory = Memoria::Sinc,
		      .try_read_memory_span = Memoria::Tramo, .mapping_end = Memoria::Fin};
		if (c.plan.requires_specialization_memory && c.plan.info.images.size() >= 2 && MaterializeResources(c.plan, rt, d.s, d.e, &d.r) && d.e.images.size() > 6) break;
	}
	const auto     n0 = g_news.load();
	const auto     t0 = std::chrono::steady_clock::now();
	constexpr int  N  = 100000;
	for (int i = 0; i < N; ++i) MaterializeResources(c.plan, rt, d.s, d.e, &d.r);
	std::fprintf(stderr, "   por materializacion: %.2f peticiones de memoria, %.0f ns\n", double(g_news.load() - n0) / N,
	             std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / N);
}

#include "graphics/shader/recompiler/ir/Block.cpp"
#include "graphics/shader/recompiler/ir/Program.cpp"
#include "graphics/shader/recompiler/ir/Type.cpp"
#include "graphics/shader/recompiler/ir/Value.cpp"
#include "graphics/shader/recompiler/ir/opcodes/ValueOpcodes.cpp"
