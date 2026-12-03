#pragma once
// (cull-nativo, 12-03) KYTY_CULL_NATIVO_VERIFICAR=1 (APAGADO por defecto; solo mide, no cambia nada de lo que se dibuja).
// Primer paso para sacar de la GPU el cull del XPR (la causa n.o 1 de tirones del hilo del juego: "bits 0xa1f290", 45-57
// tirones por partida y 218 en la pelea del Penetrador): el mismo calculo hecho en la CPU, de forma nativa, al traducir
// el dispatch, y comparado bit a bit con lo que la GPU escribio cuando el juego lo lee.
//
// GHIDRA (projelf_par1) + ISA (E:\dsdump\cs_f133d4a008c3259d.rdna2):
//   - 0xa1f930 (por objeto XPR, desde 0xa0b020 <- job 0xa0a980 "XPRPreRender"): 4 buffers de bits de
//     ceil(trozos/32) u32 del arena 0x2f64408 (V# 0x909460 flags 0x805), un CB de 0x160 bytes (arena 0x2f643f0):
//       +0 trozos (malla+100), +4 mascara de pase (0x1e | (vista+0x24 != 0) << 5), +8 n.o de planos (param_4),
//       +12 vista (0..4), +16.. planos (16 B cada uno, signo invertido con 0x237e7ec), +272/+276 ancho/alto de la HiZ
//       (0x900e10/0x900e20 de param_2[7]+0xe8), +280 modo (iStack_320: (vista+0xce3)*4+2 en juego normal), +288 matriz
//       4x4 (filas X,Y,Z,W ya en UV de la HiZ); entradas: malla+0x48 (LOD por instancia, 2 floats), +0x70 (trozo, 64 B:
//       caja orientada 3x4 en +0/+16/+32, instancia/LOD en +48, mascaras en +56/+60), la tabla global
//       (0x2f0a5f8+0x578)+0xa0 (instancia: valor por vista en +vista*4, fundido en +24) y la HiZ (T# param_2[7]+0xe8
//       +0xbc). Dispatch (ceil(trozos/32), 1, 1) de 32 hilos; los punteros quedan en param_2[0xb] + objeto*0x2d0 + 0..0x18.
//   - El shader (pc 0x0..0x97c): trozo vivo si i < trozos, (+56 & cb4), (+60 & cb280), LOD (fundido < 1 y lod_prev ==
//     lod_trozo, o lod_act == lod_trozo); segmento de la caja recortado contra los planos (|n.c1| + |n.c2|); valor de la
//     instancia en la vista > 0.01; 8 esquinas proyectadas: si alguna con W < 0 -> visible sin HiZ; si no, HiZ (4 muestras
//     del mip ceil(log2(max lado en texeles))) y visible si z max > min de la HiZ. Salidas (una palabra por grupo, bit =
//     carril): 0 = visible, 1 = visible y valor > 0.99 y sin fundido, 2 = visible y ((valor <= 0.99 y sin fundido) o
//     (fundido y lod_prev != lod)), 3 = visible y fundido y lod_prev == lod.
//   - Lectores: 0xa1f290 -> 0xad8bc0 (un draw indirecto por bit, args fijos del trozo) y 0xad92f0 (dos mascaras: draw
//     por bit de A y B con indice = rango en A: AHI una mascara distinta de la de la GPU descuadraria los args).
//
// Lo que hace (solo con KYTY_CULL_NATIVO_VERIFICAR=1):
//   - al traducir cada dispatch del shader del cull (aprendido por su hash f133d4a008c3259d), lee de la memoria del juego
//     la tabla, el CB, los trozos, el LOD y las instancias SOLO si la GPU no los escribio (TryReadGpuCleanBackingToHost:
//     sin esperar a nada) y calcula en la CPU las 4 mascaras tal cual el shader, SIN la prueba de HiZ (la HiZ es un
//     resultado de la GPU): donde el shader haria la HiZ, la CPU da "visible";
//   - cuando el juego lee los bits (0xa1f290, tras el asentado), compara los de la GPU con los de la CPU:
//       iguales / sobran por HiZ (CPU 1, GPU 0, con HiZ: lo que quita la oclusion) / sobran otros (CPU 1, GPU 0, sin HiZ:
//       error de la replica) / FALTAN (GPU 1, CPU 0: error de la replica; agujeros si se usara).
//   - Linea "[cull-nativo]" cada 5 s: dispatches calculados y rechazados (por que entrada era de la GPU), tiempo de CPU
//     por dispatch y por fotograma, y la comparacion por salida. Es la medida que decide si el cull puede ir nativo
//     (FALTAN = 0, entradas de CPU, coste de los bits de mas).
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace CullNativo {

constexpr uint64_t HashCull = 0xf133d4a008c3259dull; // 01.007.000 (E:\dsdump)

[[nodiscard]] inline bool Verificar() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_NATIVO_VERIFICAR");
		const bool  r = v != nullptr && v[0] == '1';
		if (r) {
			std::printf("[cull-nativo] KYTY_CULL_NATIVO_VERIFICAR: encendido (solo mide: cull del XPR calculado en la CPU sin HiZ "
			            "y comparado con la GPU; no cambia lo que se dibuja)\n");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}

// Direcciones de codigo del shader del cull (aprendidas en la ruta normal, donde se conoce el hash).
inline std::array<std::atomic<uint64_t>, 8> g_dirs {};
inline void Aprender(uint64_t data_addr, uint64_t hash) noexcept {
	if (hash != HashCull || data_addr == 0 || !Verificar()) return;
	for (auto& d: g_dirs) {
		uint64_t v = d.load(std::memory_order_relaxed);
		if (v == data_addr) return;
		if (v == 0 && d.compare_exchange_strong(v, data_addr, std::memory_order_relaxed)) return;
	}
}
[[nodiscard]] inline bool EsCull(uint64_t data_addr) noexcept {
	for (auto& d: g_dirs) {
		const uint64_t v = d.load(std::memory_order_relaxed);
		if (v == 0) return false;
		if (v == data_addr) return true;
	}
	return false;
}

struct Vs {
	uint32_t f[4] {};
	[[nodiscard]] uint64_t Base() const { return (f[0] | (uint64_t {f[1]} << 32u)) & 0xFFFFFFFFFFFFull; }
	[[nodiscard]] uint32_t Stride() const { return (f[1] >> 16u) & 0x3FFFu; }
	[[nodiscard]] uint32_t Records() const { return f[2]; }
};

// Resultado de un dispatch: 4 salidas, una palabra por grupo de 32 trozos, mas los trozos en que el shader haria la HiZ.
struct Resultado {
	uint64_t              seq = 0;
	int64_t               ns  = 0; // cuando se calculo (una entrada vieja de un arena reutilizado no cuenta)
	uint32_t              palabras = 0;
	std::vector<uint32_t> bits[4];
	std::vector<uint32_t> hiz;
};

enum Rechazo : int { RForma, RTabla, RCb, RTrozos, RLod, RInst, RSalidas, RN };
inline const char* const kRechazo[RN] = {"forma", "tabla", "CB", "trozos", "LOD", "instancias", "salidas"};

struct Estado {
	std::mutex                                   m;
	std::unordered_map<uint64_t, std::pair<std::shared_ptr<Resultado>, int>> por_dir; // salida -> (resultado, n.o salida)
	uint64_t                                     seq = 0;
};
inline Estado g_e;

struct Cont {
	std::atomic<uint64_t> calc {0}, ns {0}, trozos {0}, rech[RN] {};
	std::atomic<uint64_t> cmp {0}, sin_entrada {0}, ilegible {0}, iguales {0}, sobran_hiz {0}, sobran_otros {0}, faltan {0};
	std::atomic<uint64_t> vis_gpu {0}, vis_cpu {0}, por_salida_faltan[4] {}, por_salida_sobran[4] {};
	std::atomic<uint64_t> hiz_base {0}, hiz_gpu {0};
	std::atomic<int64_t>  ultimo {0};
	std::atomic<uint64_t> frames0 {0};
};
inline Cont g_c;

inline float F(uint32_t u) noexcept {
	float f;
	std::memcpy(&f, &u, 4);
	return f;
}

// Lectura de un dword de un V# por indice (idxen) y desplazamiento; fuera de rango = 0 (como el hardware).
template <typename Leer>
inline bool Dword(const Vs& v, uint64_t index, uint32_t offset, uint32_t* out, Leer&& leer) {
	const uint32_t stride = v.Stride();
	if (stride != 0 ? index >= v.Records() : uint64_t {offset} + 4u > v.Records()) {
		*out = 0;
		return true;
	}
	return leer(v.Base() + index * stride + offset, out, 4);
}

// Replica del shader sin la HiZ. `leer(addr, out, bytes)`: false si la GPU escribio esos bytes.
// (v2, log 20261203-085035-340: los 5.415 dispatches rechazados por "CB escrito por la GPU": el arena por fotograma
// 0x2f643f0 reutiliza paginas que la GPU escribio antes, y la marca de la cache es por region, no por byte.) Ghidra:
// 0xa1f930 pide el CB al arena (0x7f9cf0(0x160, 0x2f643f0)) y lo llena con memcpy (Q3VBxCXhUHs) desde la pila ANTES de
// grabar el dispatch: solo la CPU lo escribe. Se lee directo de la memoria del juego. Las demas entradas: primero sin
// GPU; si la marca dice GPU, directo tambien, contado por entrada ("directas": si la replica coincide al bit con ellas,
// la marca era de paginas compartidas; si no, esa entrada la escribe de verdad la GPU).
inline std::atomic<uint64_t> g_directas[8] {};
// (v3) Motivo exacto de cada rechazo (log 20261203-093059-404: 2.638 "CB" con el CB ya leido directo). La causa: el V#
// del CB lo hace 0xa1f930 con FUN_00909460(&v, 0x1e, 0x160, 1, 0x800, cb, 0) = stride 0x160 y 1 registro: NumRecords = 1,
// no 352 bytes (la comprobacion "Records() < 352" lo rechazaba siempre). El tamano es stride * registros si stride != 0.
enum Motivo : int {
	MSgpr, MGrupos0, MTablaDir, MTablaLeer, MCbDir, MCbTam, MCbLeer, MTrozos0, MGrupos, MTroStride, MTroDir, MPlanos, MTroLeer,
	MLodLeer, MInstLeer, MHilos, MSalidaDir, MN
};
inline const char* const kMotivo[MN] = {"sgpr<14", "grupos=0", "tabla dir", "tabla lectura", "CB dir", "CB tamano", "CB lectura",
                                        "trozos=0", "grupos!=trozos/32", "stride trozo<64", "trozos dir", "planos>16",
                                        "trozos lectura", "LOD lectura", "instancias lectura", "hilos/indirecto", "salida dir"};
inline std::atomic<uint64_t> g_motivo[MN] {};
inline std::atomic<uint32_t> g_cb_stride {0}, g_cb_regs {0};
inline int Rech(int r, int m) noexcept {
	g_motivo[m].fetch_add(1, std::memory_order_relaxed);
	return r;
}
template <typename Leer, typename Crudo>
[[nodiscard]] inline int Calcular(const uint32_t* sgpr, uint32_t nsgpr, uint32_t grupos, Resultado* r, Vs salidas[4], Leer&& limpio,
                                  Crudo&& crudo) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
	if (nsgpr < 14) return Rech(RForma, MSgpr);
	if (grupos == 0) return Rech(RForma, MGrupos0);
	bool       marcado[RN] {};
	const auto leer_k = [&](int k, uint64_t at, void* out, uint64_t n) {
		if (limpio(at, out, n)) return true;
		if (!crudo(at, out, n)) return false;
		if (!marcado[k]) {
			marcado[k] = true;
			g_directas[k].fetch_add(1, std::memory_order_relaxed);
		}
		return true;
	};
	const auto leer_lod  = [&](uint64_t at, void* out, uint64_t n) { return leer_k(RLod, at, out, n); };
	const auto leer_inst = [&](uint64_t at, void* out, uint64_t n) { return leer_k(RInst, at, out, n); };
	Vs inst;
	std::memcpy(inst.f, sgpr + 8, 16);
	const uint64_t tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 8> t {};
	if (tabla_at < 0x10000) return Rech(RTabla, MTablaDir);
	if (!leer_k(RTabla, tabla_at, t.data(), sizeof(t))) return Rech(RTabla, MTablaLeer);
	const Vs& lod = t[0];
	const Vs& tro = t[1];
	const Vs& cbv = t[7];
	for (int k = 0; k < 4; ++k) salidas[k] = t[2 + k];
	std::array<uint32_t, 88> cb {};
	g_cb_stride.store(cbv.Stride(), std::memory_order_relaxed);
	g_cb_regs.store(cbv.Records(), std::memory_order_relaxed);
	const uint64_t cb_tam = cbv.Stride() != 0 ? uint64_t {cbv.Stride()} * cbv.Records() : uint64_t {cbv.Records()};
	if (cbv.Base() < 0x10000) return Rech(RCb, MCbDir);
	if (cb_tam < 352) return Rech(RCb, MCbTam);
	if (!crudo(cbv.Base(), cb.data(), sizeof(cb))) return Rech(RCb, MCbLeer);
	const uint32_t trozos = cb[0];
	if (trozos == 0) return Rech(RForma, MTrozos0);
	if ((trozos + 31u) / 32u != grupos) return Rech(RForma, MGrupos);
	if (tro.Stride() < 64) return Rech(RForma, MTroStride);
	if (tro.Base() < 0x10000) return Rech(RForma, MTroDir);
	if (cb[2] > 16) return Rech(RForma, MPlanos);
	// Los trozos, de una vez.
	thread_local std::vector<uint32_t> td;
	const uint64_t n_leer = std::min<uint64_t>(trozos, tro.Records());
	td.assign(n_leer * tro.Stride() / 4u, 0);
	if (n_leer != 0 && !leer_k(RTrozos, tro.Base(), td.data(), n_leer * tro.Stride())) return Rech(RTrozos, MTroLeer);
	const uint32_t sw = tro.Stride() / 4u;
	const float*   m  = reinterpret_cast<const float*>(&cb[72]); // +288
	r->palabras       = grupos;
	for (auto& b: r->bits) b.assign(grupos, 0);
	r->hiz.assign(grupos, 0);
	uint64_t ult_idx = ~uint64_t {0};
	uint32_t l0 = 0, l1 = 0, fundido = 0, valor = 0;
	for (uint32_t i = 0; i < trozos; ++i) {
		if (i >= n_leer) break; // fuera de rango: dwords 0 -> mascaras 0 -> no vivo
		const uint32_t* c = td.data() + uint64_t {i} * sw;
		if ((c[14] & cb[1]) == 0 || (c[15] & cb[70]) == 0) continue; // +56 & cb4, +60 & cb280
		const uint32_t ii = c[12], lodt = c[13];
		if (ii != ult_idx) {
			if (!Dword(lod, ii, 0, &l0, leer_lod) || !Dword(lod, ii, 4, &l1, leer_lod)) return Rech(RLod, MLodLeer);
			if (!Dword(inst, ii, 24, &fundido, leer_inst) || !Dword(inst, ii, cb[3] << 2u, &valor, leer_inst)) return Rech(RInst, MInstLeer);
			ult_idx = ii;
		}
		const float v16 = static_cast<float>(lodt);
		const bool  s34 = F(l1) == v16;
		const bool  fund = 1.0f > F(fundido);
		if (!((fund && s34) || F(l0) == v16)) continue;
		// Caja: filas (a0..a3), (b0..b3), (c0..c3) = 3 ejes + centro.
		const float a0 = F(c[0]), a1 = F(c[1]), a2 = F(c[2]), a3 = F(c[3]);
		const float b0 = F(c[4]), b1 = F(c[5]), b2 = F(c[6]), b3 = F(c[7]);
		const float c0 = F(c[8]), c1 = F(c[9]), c2 = F(c[10]), c3 = F(c[11]);
		float px = a0 + a3, py = b0 + b3, pz = c0 + c3, pw = 1.0f;
		float qx = a3 - a0, qy = b3 - b0, qz = c3 - c0, qw = 1.0f;
		bool dentro = true;
		for (uint32_t k = 0; k < cb[2]; ++k) {
			const float nx = F(cb[4 + 4 * k]), ny = F(cb[5 + 4 * k]), nz = F(cb[6 + 4 * k]), nw = F(cb[7 + 4 * k]);
			const float ox = qx, oy = qy, oz = qz, ow = qw; // v7, v8, v11, v24
			float d   = nx * (px - qx);
			float e2  = nx * a2;
			float e1  = nx * a1;
			e2        = ny * b2 + e2;
			e1        = ny * b1 + e1;
			d         = d + ny * (py - qy);
			e2        = e2 + nz * c2;
			e1        = e1 + nz * c1;
			d         = d + nz * (pz - qz);
			const float rr = std::fabs(e1) + std::fabs(e2);
			d              = d + nw * (pw - qw);
			float dq       = nx * qx + rr;
			float dp       = rr + nx * px;
			dq             = dq + ny * qy;
			dp             = ny * py + dp;
			dq             = nz * qz + dq;
			dp             = dp + nz * pz;
			dq             = dq + nw * qw;
			dp             = dp + nw * pw;
			const bool q_in = 0.0f <= dq, p_in = 0.0f <= dp;
			float      tt   = (1.0f / d) * dp;
			tt              = std::isnan(tt) ? 0.0f : std::min(1.0f, std::max(0.0f, tt));
			const bool cruza = p_in != q_in;
			const bool keep_p = cruza && dp >= dq;
			dentro         = dentro && (p_in || q_in);
			tt             = (cruza ? 1.0f : 0.0f) * tt;
			qx             = tt * (qx - px) + px;
			qy             = tt * (qy - py) + py;
			qz             = tt * (qz - pz) + pz;
			qw             = tt * (qw - pw) + pw;
			px             = keep_p ? px : ox;
			py             = keep_p ? py : oy;
			pz             = keep_p ? pz : oz;
			pw             = keep_p ? pw : ow;
		}
		if (!dentro) continue;
		if (!(0.01f < F(valor))) continue;
		// Las 8 esquinas T +- e0 +- e1 +- e2 (solo para saber si el shader haria la HiZ: W >= 0 en todas; NaN pasa).
		bool hiz = true;
		for (int e = 0; e < 8 && hiz; ++e) {
			const float s0 = (e & 1) ? 1.0f : -1.0f, s1 = (e & 2) ? 1.0f : -1.0f, s2 = (e & 4) ? 1.0f : -1.0f;
			const float x = a3 + s0 * a0 + s1 * a1 + s2 * a2, y = b3 + s0 * b0 + s1 * b1 + s2 * b2,
			            z = c3 + s0 * c0 + s1 * c1 + s2 * c2;
			const float w = m[14] * z + m[15] + m[13] * y + m[12] * x;
			if (w < 0.0f) hiz = false;
		}
		const bool vis = true; // sin HiZ: visible
		const bool alto = 0.99f < F(valor);
		const uint32_t bit = 1u << (i & 31u), w = i >> 5u;
		if (hiz) r->hiz[w] |= bit;
		if (vis) r->bits[0][w] |= bit;
		if (vis && alto && !fund) r->bits[1][w] |= bit;
		if (vis && ((!alto && !fund) || (fund && F(l1) != v16))) r->bits[2][w] |= bit;
		if (vis && fund && s34) r->bits[3][w] |= bit;
	}
	return -1;
}

inline int64_t AhoraNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Hilo de render, al traducir un dispatch. `leer(addr, out, bytes)` = lectura sin GPU.
template <typename Leer, typename Crudo>
inline void AlTraducir(uint64_t data_addr, const uint32_t* sgpr, uint32_t nsgpr, uint32_t hilos_x, uint32_t gx, uint32_t gy,
                       uint32_t gz, uint64_t indirecto, Leer&& leer, Crudo&& crudo) {
	if (!Verificar() || !EsCull(data_addr)) return;
	if (indirecto != 0 || hilos_x != 32 || gy != 1 || gz != 1) {
		g_c.rech[RForma].fetch_add(1, std::memory_order_relaxed);
		g_motivo[MHilos].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	const int64_t t0 = AhoraNs();
	auto          r  = std::make_shared<Resultado>();
	Vs            sal[4];
	const int     rc = Calcular(sgpr, nsgpr, gx, r.get(), sal, leer, crudo);
	if (rc >= 0) {
		g_c.rech[rc].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	for (const auto& s: sal)
		if (s.Base() < 0x10000) {
			g_c.rech[RSalidas].fetch_add(1, std::memory_order_relaxed);
			g_motivo[MSalidaDir].fetch_add(1, std::memory_order_relaxed);
			return;
		}
	g_c.calc.fetch_add(1, std::memory_order_relaxed);
	g_c.trozos.fetch_add(uint64_t {gx} * 32u, std::memory_order_relaxed);
	g_c.ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
	std::lock_guard lock(g_e.m);
	r->seq = ++g_e.seq;
	r->ns  = AhoraNs();
	if (g_e.por_dir.size() > 65536) g_e.por_dir.clear();
	for (int k = 0; k < 4; ++k) g_e.por_dir[sal[k].Base()] = {r, k};
}

// HiZ: base del T# (s0..s7) y si la GPU la escribio (lo dice el que llama).
inline void NotaHiz(uint64_t base, bool gpu) noexcept {
	g_c.hiz_base.store(base, std::memory_order_relaxed);
	if (gpu) g_c.hiz_gpu.fetch_add(1, std::memory_order_relaxed);
}

// Hilo del juego, tras el asentado de 0xa1f290: `bytes` de bits (palabras de 64) en `at`, ya legibles.
template <typename LeerJuego>
inline void Comparar(uint64_t at, uint64_t bytes, LeerJuego&& leer_juego) {
	if (!Verificar() || at < 0x10000 || bytes == 0 || bytes > 8192) return;
	std::shared_ptr<Resultado> r;
	int                        k = 0;
	{
		std::lock_guard lock(g_e.m);
		const auto      it = g_e.por_dir.find(at);
		if (it == g_e.por_dir.end()) {
			g_c.sin_entrada.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		r = it->second.first;
		k = it->second.second;
	}
	if (AhoraNs() - r->ns > 200'000'000ll) { // > 200 ms: de otro fotograma (la direccion la reutilizo el arena)
		g_c.sin_entrada.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	thread_local std::array<uint32_t, 2048> g {};
	if (!leer_juego(at, g.data(), bytes)) {
		g_c.ilegible.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	g_c.cmp.fetch_add(1, std::memory_order_relaxed);
	const uint32_t n = std::min<uint32_t>(r->palabras, static_cast<uint32_t>(bytes / 4u));
	uint64_t       igual = 0, s_hiz = 0, s_otro = 0, falta = 0, vg = 0, vc = 0;
	for (uint32_t w = 0; w < n; ++w) {
		const uint32_t gpu = g[w], cpu = r->bits[k][w], h = r->hiz[w];
		const uint32_t sobra = cpu & ~gpu;
		s_hiz += std::popcount(sobra & h);
		s_otro += std::popcount(sobra & ~h);
		falta += std::popcount(gpu & ~cpu);
		igual += std::popcount(~(gpu ^ cpu));
		vg += std::popcount(gpu);
		vc += std::popcount(cpu);
	}
	g_c.iguales.fetch_add(igual, std::memory_order_relaxed);
	g_c.sobran_hiz.fetch_add(s_hiz, std::memory_order_relaxed);
	g_c.sobran_otros.fetch_add(s_otro, std::memory_order_relaxed);
	g_c.faltan.fetch_add(falta, std::memory_order_relaxed);
	g_c.vis_gpu.fetch_add(vg, std::memory_order_relaxed);
	g_c.vis_cpu.fetch_add(vc, std::memory_order_relaxed);
	g_c.por_salida_faltan[k].fetch_add(falta, std::memory_order_relaxed);
	g_c.por_salida_sobran[k].fetch_add(s_hiz + s_otro, std::memory_order_relaxed);
}

// Cada 5 s (hilo del juego). `frames` = contador de fotogramas del que llama (o 0).
inline void Informe(uint64_t frames) {
	if (!Verificar()) return;
	const int64_t now  = AhoraNs();
	int64_t       last = g_c.ultimo.load(std::memory_order_relaxed);
	if (last == 0) {
		g_c.ultimo.compare_exchange_strong(last, now, std::memory_order_relaxed);
		g_c.frames0.store(frames, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5'000'000'000ll || !g_c.ultimo.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	const uint64_t f0 = g_c.frames0.exchange(frames, std::memory_order_relaxed);
	const double   fot = frames > f0 ? static_cast<double>(frames - f0) : 0.0;
	auto           x   = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const uint64_t calc = x(g_c.calc), ns = x(g_c.ns), trozos = x(g_c.trozos);
	uint64_t       rech[RN];
	for (int i = 0; i < RN; ++i) rech[i] = x(g_c.rech[i]);
	const uint64_t cmp = x(g_c.cmp), sin = x(g_c.sin_entrada), ile = x(g_c.ilegible), ig = x(g_c.iguales), sh = x(g_c.sobran_hiz),
	               so = x(g_c.sobran_otros), fa = x(g_c.faltan), vg = x(g_c.vis_gpu), vc = x(g_c.vis_cpu), hg = x(g_c.hiz_gpu);
	uint64_t dir[RN];
	for (int i = 0; i < RN; ++i) dir[i] = g_directas[i].exchange(0, std::memory_order_relaxed);
	uint64_t pf[4], ps[4];
	for (int k = 0; k < 4; ++k) pf[k] = x(g_c.por_salida_faltan[k]), ps[k] = x(g_c.por_salida_sobran[k]);
	std::printf("[cull-nativo] 5 s%s%.0f fot: CPU calcula %llu dispatches (%.1f/fot, %llu trozos), %.3f ms/fot (%.1f us/dispatch) | "
	            "rechazados: forma %llu, tabla %llu, CB %llu, trozos %llu, LOD %llu, instancias %llu, salidas %llu (= escritos por la GPU) | "
	            "HiZ 0x%llx escrita por la GPU en %llu | comparados %llu (sin entrada %llu, ilegibles %llu): bits iguales %llu, "
	            "SOBRAN por HiZ %llu, sobran otros %llu, FALTAN %llu | visibles GPU %llu CPU %llu (+%.1f%%) | por salida faltan "
	            "%llu/%llu/%llu/%llu sobran %llu/%llu/%llu/%llu | entradas marcadas GPU leidas directas: tabla %llu, trozos %llu, LOD %llu, "
	            "instancias %llu (CB siempre directo: solo lo escribe la CPU)\n",
	            fot > 0 ? ", " : "", fot, static_cast<unsigned long long>(calc), fot > 0 ? calc / fot : 0.0,
	            static_cast<unsigned long long>(trozos), fot > 0 ? ns / 1e6 / fot : 0.0, calc ? ns / 1e3 / calc : 0.0,
	            static_cast<unsigned long long>(rech[RForma]), static_cast<unsigned long long>(rech[RTabla]),
	            static_cast<unsigned long long>(rech[RCb]), static_cast<unsigned long long>(rech[RTrozos]),
	            static_cast<unsigned long long>(rech[RLod]), static_cast<unsigned long long>(rech[RInst]),
	            static_cast<unsigned long long>(rech[RSalidas]), static_cast<unsigned long long>(g_c.hiz_base.load()),
	            static_cast<unsigned long long>(hg), static_cast<unsigned long long>(cmp), static_cast<unsigned long long>(sin),
	            static_cast<unsigned long long>(ile), static_cast<unsigned long long>(ig), static_cast<unsigned long long>(sh),
	            static_cast<unsigned long long>(so), static_cast<unsigned long long>(fa), static_cast<unsigned long long>(vg),
	            static_cast<unsigned long long>(vc), vg ? 100.0 * (static_cast<double>(vc) - static_cast<double>(vg)) / vg : 0.0,
	            static_cast<unsigned long long>(pf[0]), static_cast<unsigned long long>(pf[1]), static_cast<unsigned long long>(pf[2]),
	            static_cast<unsigned long long>(pf[3]), static_cast<unsigned long long>(ps[0]), static_cast<unsigned long long>(ps[1]),
	            static_cast<unsigned long long>(ps[2]), static_cast<unsigned long long>(ps[3]),
	            static_cast<unsigned long long>(dir[RTabla]), static_cast<unsigned long long>(dir[RTrozos]),
	            static_cast<unsigned long long>(dir[RLod]), static_cast<unsigned long long>(dir[RInst]));
	std::string mot;
	for (int i = 0; i < MN; ++i)
		if (const uint64_t v = g_motivo[i].exchange(0, std::memory_order_relaxed); v != 0) {
			char b[64];
			std::snprintf(b, sizeof(b), "%s%s %llu", mot.empty() ? "" : ", ", kMotivo[i], static_cast<unsigned long long>(v));
			mot += b;
		}
	std::printf("[cull-nativo] motivos de rechazo: %s | V# del CB: stride %u, registros %u\n", mot.empty() ? "ninguno" : mot.c_str(),
	            g_cb_stride.load(std::memory_order_relaxed), g_cb_regs.load(std::memory_order_relaxed));
	std::fflush(stdout);
}

} // namespace CullNativo
