// Prueba en la CPU de la familia VS2 (sombras16): el MISMO cuerpo GLSL (rn_vs2_comun.glsl + rn_vs2_<h8>.glsl) compilado
// como C++ y RnVs2::Describir (native/rn/rn-vs2.h, el codigo de produccion) sobre la memoria de mentira de casos.py,
// comparado bit a bit con el interprete del frente de onda (wave.py: el desensamblado con exec de verdad).
//   clang++ -std=c++20 -O1 -ffp-contract=off -I<repo>/src -I<repo>/src/graphics/host_gpu/shaders prueba.cpp -o prueba
//   ./prueba casos-<h8>.txt <h8>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "native/rn/rn-vs2.h"

typedef unsigned int uint;
struct vec2 {
	float v[2];
	float x, y;
	vec2(float a, float b): v {a, b}, x(a), y(b) {}
	float operator[](int i) const { return v[i]; }
};
struct vec3 {
	float v[3];
	vec3(float a, float b, float c): v {a, b, c} {}
	float operator[](int i) const { return v[i]; }
};
struct vec4 {
	float v[4];
	vec4(float a, float b, float c, float d): v {a, b, c, d} {}
	float operator[](int i) const { return v[i]; }
};
struct uvec4 {
	uint v[4];
	uvec4(uint a, uint b, uint c, uint d): v {a, b, c, d} {}
	explicit uvec4(uint a): v {a, a, a, a} {}
	uint operator[](int i) const { return v[i]; }
};

// ---- memoria de mentira y recursos de un caso
struct Bloque {
	uint64_t             a;
	std::vector<uint8_t> d;
};
static std::vector<Bloque> g_mem;
static bool                LeeMem(uint64_t a, void* out, uint64_t n) {
	for (const auto& b: g_mem)
		if (a >= b.a && a + n <= b.a + b.d.size()) {
			std::memcpy(out, b.d.data() + (a - b.a), n);
			return true;
		}
	return false;
}
static uint8_t               g_cam[0x720];
static uint32_t              g_ubo[64];
static std::vector<uint32_t> g_mesh;
static int                   g_rangos = 0; // (sombras17: flujos copiados con rango, RANGO=1)
static float                 g_pos[4];
static uint                  g_p0;

static uint64_t SplitMix(uint64_t z) {
	z = (z ^ (z >> 30u)) * 0xBF58476D1CE4E5B9ull;
	z = (z ^ (z >> 27u)) * 0x94D049BB133111EBull;
	return z ^ (z >> 31u);
}
static vec4 TexFake(int k, const uint* bits, int n) {
	uint64_t h = 0x9E3779B97F4A7C15ull * uint64_t(k + 1);
	for (int i = 0; i < n; ++i) h = (h ^ bits[i]) * 0x100000001b3ull;
	float o[4];
	for (int i = 0; i < 4; ++i) o[i] = float((SplitMix(h + 0x9E3779B97F4A7C15ull * uint64_t(i + 1)) >> 40u) & 0xffffffu) / 16777216.0f;
	// (12-09p) 3D (viento): a = exponente (el VS hace exp2(255 a - 127)); como en la textura del juego, cerca de 127 / 255
	if (n == 3) o[3] = (123.0f + o[3] * 8.0f) / 255.0f;
	return vec4(o[0], o[1], o[2], o[3]);
}

// (12-09n) modo P (sombras-puras, gpu_rn_vs2p_*): un SSBO por flujo, como Vs2Draw. vs2_flujo = registro del flujo
// (lo pone rn_vs2_comun.glsl con VS2_FLUJOS); g_pmap[registro] = indice del SSBO (el mismo orden que FlujoUbo y que gen.py).
static bool                               g_modo_p = false;
static int                                vs2_flujo = 0;
static int                                g_pmap[64];
static std::vector<std::vector<uint32_t>> g_fl;
static uint MeshW(uint i) {
	if (!g_modo_p) return i < g_mesh.size() ? g_mesh[i] : 0xdeadbeefu;
	const int k = vs2_flujo >= 0 && vs2_flujo < 64 ? g_pmap[vs2_flujo] : -1;
	if (k < 0 || k >= static_cast<int>(g_fl.size())) return 0xbadf1d0u; // (registro sin SSBO: en la GPU, 0 u otro flujo)
	return i < g_fl[k].size() ? g_fl[k][i] : 0xdeadbeefu;
}

// ---- lo que da el shader GLSL (aqui, de la CPU)
#define precise
#define SHIM                                                                                                             \
	inline float uintBitsToFloat(uint x) {                                                                               \
		float f;                                                                                                         \
		std::memcpy(&f, &x, 4);                                                                                          \
		return f;                                                                                                        \
	}                                                                                                                    \
	inline uint floatBitsToUint(float f) {                                                                               \
		uint x;                                                                                                          \
		std::memcpy(&x, &f, 4);                                                                                          \
		return x;                                                                                                        \
	}                                                                                                                    \
	inline float  floor(float x) { return std::floor(x); }                                                               \
	inline float  fract(float x) { return x - std::floor(x); }                                                           \
	inline float  sqrt(float x) { return std::sqrt(x); }                                                                 \
	inline float  inversesqrt(float x) { return float(1.0 / std::sqrt(double(x))); }                                     \
	inline float  exp2(float x) { return float(std::pow(2.0, double(x))); }                                              \
	inline float  log2(float x) { return float(std::log2(double(x))); }                                                  \
	inline float  sin(float x) { return float(std::sin(double(x))); }                                                    \
	inline float  cos(float x) { return float(std::cos(double(x))); }                                                    \
	inline float  fma(float a, float b, float c) { return std::fma(a, b, c); }                                           \
	inline float  abs(float x) { return std::fabs(x); }                                                                  \
	inline float  max(float a, float b) { return a < b ? b : a; }                                                        \
	inline float  clamp(float x, float lo, float hi) {                                                                   \
		float m = x < lo ? lo : x;                                                                                       \
		return hi < m ? hi : m;                                                                                          \
	}                                                                                                                    \
	inline vec2 unpackHalf2x16(uint h) {                                                                                 \
		auto one = [](uint b) {                                                                                          \
			uint s = (b & 0x8000u) << 16u, e = (b >> 10u) & 0x1fu, m = b & 0x3ffu, r = 0;                              \
			if (e == 0) {                                                                                                \
				float f = float(m) * (1.0f / 16777216.0f);                                                               \
				std::memcpy(&r, &f, 4);                                                                                  \
				r |= s;                                                                                                  \
			} else if (e == 31)                                                                                          \
				r = s | 0x7f800000u | (m << 13u);                                                                        \
			else                                                                                                         \
				r = s | ((e + 112u) << 23u) | (m << 13u);                                                                \
			float f;                                                                                                     \
			std::memcpy(&f, &r, 4);                                                                                      \
			return f;                                                                                                    \
		};                                                                                                               \
		return vec2(one(h & 0xffffu), one(h >> 16u));                                                                    \
	}                                                                                                                    \
	inline void umulExtended(uint a, uint b, uint& hi, uint& lo) {                                                     \
		const unsigned long long p = (unsigned long long)a * b;                                                              \
		hi = uint(p >> 32), lo = uint(p);                                                                                    \
	}                                                                                                                    \
	inline uint bitfieldExtract(uint v, int o, int b) { return b == 32 ? (v >> o) : ((v >> o) & ((1u << b) - 1u)); }    \
	inline int  bitfieldExtract(int v, int o, int b) { return b == 32 ? (v >> o) : int(uint(v << (32 - o - b))) >> (32 - b); } \
	inline uint camu(int off) {                                                                                          \
		uint x;                                                                                                          \
		std::memcpy(&x, g_cam + off, 4);                                                                                 \
		return x;                                                                                                        \
	}                                                                                                                    \
	inline uint ubo(int i) { return g_ubo[i]; }                                                                          \
	inline uint meshw(uint i) { return MeshW(i); }                                                                       \
	inline vec4 tex0(vec3 c) { uint b[3] {floatBitsToUint(c[0]), floatBitsToUint(c[1]), floatBitsToUint(c[2])}; return TexFake(0, b, 3); } \
	inline vec4 tex1(vec3 c) { uint b[3] {floatBitsToUint(c[0]), floatBitsToUint(c[1]), floatBitsToUint(c[2])}; return TexFake(1, b, 3); } \
	inline vec4 tex2(vec3 c) { uint b[3] {floatBitsToUint(c[0]), floatBitsToUint(c[1]), floatBitsToUint(c[2])}; return TexFake(2, b, 3); } \
	inline vec4 tex2(vec2 c) { uint b[2] {floatBitsToUint(c[0]), floatBitsToUint(c[1])}; return TexFake(2, b, 2); }  \
	inline vec4 tex3(vec2 c) { uint b[2] {floatBitsToUint(c[0]), floatBitsToUint(c[1])}; return TexFake(3, b, 2); }  \
	void vs2_out(vec4 p, uint p0);                                                                                       \
	void vs2_out4(vec4 p, uvec4 p0v, uvec4 p1v);

#define VS2_OUT                                                                                                          \
	void vs2_out(vec4 p, uint p0) {                                                                                      \
		for (int i = 0; i < 4; ++i) g_pos[i] = p[i];                                                                     \
		g_p0 = p0;                                                                                                       \
	}                                                                                                                    \
	void vs2_out4(vec4 p, uvec4 p0v, uvec4 p1v) {                                                                        \
		for (int i = 0; i < 4; ++i) g_pos[i] = p[i];                                                                     \
		g_p0 = p0v[0];                                                                                                   \
		(void)p1v;                                                                                                       \
	}

namespace P62823ff6 {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_62823ff6.glsl"
} // namespace P62823ff6
namespace P7e272ed2 {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_7e272ed2.glsl"
} // namespace P7e272ed2
namespace Pfd43f583 {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_fd43f583.glsl"
} // namespace Pfd43f583
namespace P4e6c93ac { // (12-09k)
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_4e6c93ac.glsl"
} // namespace P4e6c93ac

namespace P01e5b430 { // (12-09n)
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_01e5b430.glsl"
} // namespace P01e5b430
namespace P51962496 { // (12-09n)
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_51962496.glsl"
} // namespace P51962496
// (12-09n) los mismos cuerpos con VS2_FLUJOS (lo que compila gpu_rn_vs2p_*.vert): meshw por flujo
#define VS2_FLUJOS 1
namespace Qfd43f583 {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_fd43f583.glsl"
} // namespace Qfd43f583
namespace Q4e6c93ac {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_4e6c93ac.glsl"
} // namespace Q4e6c93ac
namespace Q01e5b430 {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_01e5b430.glsl"
} // namespace Q01e5b430
namespace Q51962496 {
SHIM
#include "rn_vs2_comun.glsl"
VS2_OUT
#include "rn_vs2_51962496.glsl"
} // namespace Q51962496
#undef VS2_FLUJOS

int main(int argc, char** argv) {
	if (argc < 3) return 2;
	const std::string h8 = argv[2];
	int               pi = -1;
	for (uint32_t i = 0; i < RnVs2::ProgsN; ++i) {
		char b[32];
		std::snprintf(b, sizeof(b), "%016llx", static_cast<unsigned long long>(RnVs2::kProgs[i].fnv));
		if (h8 == std::string(b).substr(0, 8)) pi = static_cast<int>(i);
	}
	// (12-09n) MODO=P: gpu_rn_vs2p_* con los registros y SSBO que pone Vs2Draw (rn-sombras-puras.cpp)
	g_modo_p = [] { const char* v = std::getenv("MODO"); return v != nullptr && v[0] == 'P'; }();
	void (*vs)(uint) = nullptr;
	if (g_modo_p)
		vs = h8 == "4e6c93ac" ? Q4e6c93ac::vs2_main : h8 == "01e5b430" ? Q01e5b430::vs2_main : h8 == "51962496" ? Q51962496::vs2_main
		   : h8 == "fd43f583" ? Qfd43f583::vs2_main : nullptr;
	else
		vs = h8 == "62823ff6" ? P62823ff6::vs2_main : h8 == "7e272ed2" ? P7e272ed2::vs2_main : h8 == "4e6c93ac" ? P4e6c93ac::vs2_main
		   : h8 == "01e5b430" ? P01e5b430::vs2_main : h8 == "51962496" ? P51962496::vs2_main : h8 == "fd43f583" ? Pfd43f583::vs2_main : nullptr;
	if (vs == nullptr || pi < 0) return 2;
	int saltados = 0; // (MODO=P: casos que Vs2Draw manda al juego -indices negativos, flujo grande-: no se comparan)
	bool saltar = false;
	std::ifstream f(argv[1]);
	std::string   line;
	uint64_t      lista = 0, cam_src = 0;
	uint32_t      s10 = 0;
	std::vector<uint32_t> vids;
	int lane = 0, casos = 0, carriles = 0, malos = 0, malos_p0 = 0, nan_lanes = 0;
	bool listo = false;
	while (std::getline(f, line)) {
		std::istringstream is(line);
		std::string        k;
		is >> k;
		if (k == "caso") {
			int c, nb;
			is >> c >> std::hex >> lista >> cam_src >> std::dec >> s10 >> nb;
			g_mem.clear();
			listo = false;
			++casos;
		} else if (k == "bloque") {
			Bloque      b;
			size_t      n;
			std::string hex;
			is >> std::hex >> b.a >> std::dec >> n >> hex;
			b.d.resize(n);
			for (size_t i = 0; i < n; ++i) b.d[i] = static_cast<uint8_t>(std::stoul(hex.substr(2 * i, 2), nullptr, 16));
			g_mem.push_back(std::move(b));
		} else if (k == "vids") {
			vids.clear();
			std::string v;
			while (is >> v) vids.push_back(static_cast<uint32_t>(std::stoul(v, nullptr, 16)));
			// lo de produccion: Describir + cache de mallas (todos los flujos, tambien los de la camara, para probar el
			// camino del indice negativo) + camara de la cascada
			RnVs2::Desc d {};
			uint32_t    motivo = 0;
			if (!RnVs2::Describir(static_cast<uint32_t>(pi), LeeMem, lista, cam_src, 0x720u, s10, d, motivo)) {
				std::printf("caso %d: Describir fallo, motivo %s\n", casos, RnVs2::MotivoNombre[motivo]);
				return 1;
			}
			saltar = false;
			if (g_modo_p) {
				// lo mismo que Vs2Draw + AnotarDraw: camara con registros 0 (sin SSBO propio), negativos al juego, flujos
				// grandes al juego, y cada flujo en su VkBuffer con un resto de desplazamiento (vv.offset - alineado a 256)
				bool neg = false;
				for (const uint32_t v: vids) neg = neg || (v & 0x80000000u) != 0;
				if (RnVs2::kProgs[pi].cam != 0xff && neg) saltar = true;
				std::fill(std::begin(g_pmap), std::end(g_pmap), -1);
				g_fl.assign(d.nv, {});
				for (uint32_t f = 0; f < d.nv && !saltar; ++f) {
					const uint32_t rec = RnVs2::FlujoUbo(d, f);
					g_pmap[rec] = static_cast<int>(f);
					if (d.vol[f] != 0) {
						d.ubo[rec + 0] = 0, d.ubo[rec + 2] = 0;
						g_fl[f].assign(0x720 / 4, 0x7fc0dead); // (la camara ligada como SSBO: no se lee con nrec 0)
						continue;
					}
					const uint64_t fb = RnVs2::FlujoBytes(d, f);
					if (d.grande[f] != 0 || fb == 0 || fb > RnVs2::MaxFlujo) {
						saltar = true;
						break;
					}
					const uint32_t resto = ((static_cast<uint32_t>(casos) * 52u + f * 20u) & 0xffu) & ~3u;
					g_fl[f].assign(resto / 4u, 0x0badc0deu);
					g_fl[f].resize(resto / 4u + (fb + 3u) / 4u, 0u);
					if (!LeeMem(RnVs2::FlujoBase(d, f), reinterpret_cast<uint8_t*>(g_fl[f].data()) + resto, fb)) {
						std::printf("caso %d: flujo %u ilegible\n", casos, f);
						return 1;
					}
					g_fl[f].resize(g_fl[f].size() + 64u, 0xcafef00du); // (lo que siga en el VkBuffer: otra malla)
					d.ubo[rec + 0] = resto;
				}
				if (saltar) ++saltados;
				std::memcpy(g_ubo, d.ubo, sizeof(g_ubo));
				if (!LeeMem(cam_src, g_cam, 0x720)) return 1;
				lane  = 0;
				listo = true;
				continue;
			}
			g_mesh.assign(16, 0x12345678u);
			// (sombras17) RANGO=1: cada flujo que no sea de la camara se copia como un flujo GRANDE de produccion (OnClose): solo
			// los registros [min, max] de los indices de los carriles, con el desplazamiento corrido -min x stride (32 bits).
			static const bool rango = [] { const char* v = std::getenv("RANGO"); return v != nullptr && v[0] == '1'; }();
			uint32_t vlo = ~0u, vhi = 0;
			for (const uint32_t v: vids) vlo = v < vlo ? v : vlo, vhi = v > vhi ? v : vhi;
			for (uint32_t s = 0; s < d.nv; ++s) {
				uint64_t       base = RnVs2::FlujoBase(d, s), bytes = RnVs2::FlujoBytes(d, s);
				uint32_t       lo   = 0;
				const uint32_t nrec = d.vsh[s][2];
				if (rango && d.vol[s] == 0 && RnVs2::FlujosPorVertice(static_cast<uint32_t>(pi)) && vlo <= vhi && nrec != 0) {
					if (vlo >= nrec) {
						bytes = 0;
					} else {
						lo    = vlo;
						bytes = RnVs2::FlujoBytesRango(d, s, vlo, vhi < nrec ? vhi : nrec - 1u);
						base += uint64_t {lo} * RnVs2::FlujoStride(d, s);
						++g_rangos;
					}
				}
				const uint32_t off  = static_cast<uint32_t>(g_mesh.size() * 4u);
				g_mesh.resize(g_mesh.size() + (bytes + 15u) / 16u * 4u + 4u, 0xcafef00du);
				if (bytes != 0 && !LeeMem(base, reinterpret_cast<uint8_t*>(g_mesh.data()) + off, bytes)) {
					std::printf("caso %d: flujo %u ilegible\n", casos, s);
					return 1;
				}
				d.ubo[RnVs2::FlujoUbo(d, s)] = static_cast<uint32_t>(off - uint64_t {lo} * RnVs2::FlujoStride(d, s));
			}
			std::memcpy(g_ubo, d.ubo, sizeof(g_ubo));
			if (!LeeMem(cam_src, g_cam, 0x720)) return 1;
			lane  = 0;
			listo = true;
		} else if (k == "esperado") {
			if (!listo) return 1;
			uint32_t e[5];
			is >> std::hex >> e[0] >> e[1] >> e[2] >> e[3] >> e[4];
			if (saltar) {
				++lane;
				continue;
			}
			vs(vids[lane]);
			uint32_t got[4];
			std::memcpy(got, g_pos, 16);
			++carriles;
			// (NaN con NaN: el signo/carga de un NaN lo pone la FPU -x86 0xffc00000, numpy 0x7fc00000-; en la GPU, el mismo
			// para el emulador y el nativo)
			const auto igual = [](uint32_t a, uint32_t b) { return a == b || ((a & 0x7fffffffu) > 0x7f800000u && (b & 0x7fffffffu) > 0x7f800000u); };
			const bool pos_ok = igual(got[0], e[0]) && igual(got[1], e[1]) && igual(got[2], e[2]) && igual(got[3], e[3]);
			nan_lanes += (got[0] & 0x7fffffffu) > 0x7f800000u ? 1 : 0;
			if (!pos_ok) {
				if (malos < 10)
					std::printf("caso %d carril %d (vid %x): pos %08x %08x %08x %08x esperado %08x %08x %08x %08x\n", casos, lane, vids[lane], got[0],
					            got[1], got[2], got[3], e[0], e[1], e[2], e[3]);
				++malos;
			}
			// (12-09n) param0 = dos f16 (pkrtz): un NaN con NaN, igual que en la posicion (el signo lo pone la FPU)
			const auto nan16 = [](uint32_t h) { return (h & 0x7c00u) == 0x7c00u && (h & 0x3ffu) != 0; };
			const auto igual16 = [&](uint32_t a, uint32_t b) {
				for (int q = 0; q < 2; ++q) {
					const uint32_t x = (a >> (16 * q)) & 0xffffu, y = (b >> (16 * q)) & 0xffffu;
					if (x != y && !(nan16(x) && nan16(y))) return false;
				}
				return true;
			};
			if (!g_modo_p && !igual16(g_p0, e[4])) { // (los vs2p solo dan la posicion)
				if (malos_p0 < 10) std::printf("caso %d carril %d: p0 %08x esperado %08x\n", casos, lane, g_p0, e[4]);
				++malos_p0;
			}
			++lane;
		}
	}
	std::printf("%s%s: %d casos (%d al juego), %d carriles: posicion distinta %d, param0 distinto %d (carriles con NaN en ambos %d; flujos con rango %d)\n",
	            g_modo_p ? "vs2p " : "", h8.c_str(), casos, saltados, carriles, malos, malos_p0, nan_lanes, g_rangos);
	return malos == 0 && malos_p0 == 0 ? 0 : 1;
}
