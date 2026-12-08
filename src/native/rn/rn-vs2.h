#pragma once
// (RENDER-NATIVO sombras16) VS2: la segunda familia de VS de profundidad de las cascadas de sombras, los "complejos"
// (vegetacion con viento 62823ff67d74aee2 / 7e272ed27b8eb7f0: texturas 3D y 2D muestreadas en el VS, sin/cos, exp, ramas;
// descompresion de geometria fd43f5833e2ec699). En vez de una transcripcion a mano por VS, cada uno se TRADUCE operacion por
// operacion desde su codigo (volcado VS-ENTERO del log 20261208-081312-400, llvm-mc -mcpu=gfx1013) con tools/rn/vs2/tr.py:
//   - el cuerpo por carril (shaders/rn_vs2_<h8>.glsl + gpu_rn_vs2_<h8>.vert): exec por carril, if/else uniformes, cada
//     instruccion como la traduce el emulador (rn_vs2_comun.glsl);
//   - la TABLA (rn-vs2-tablas.h) con lo que el VS lee de memoria con s_load: punteros (lista del draw -> lista[k] -> ...),
//     datos escalares (al UBO por draw; los de la camara < 0x720 salen del UBO de la camara, la vista de la cascada),
//     V# (fila de la instancia: la lee el hilo del juego y va en el UBO; flujo de vertices: copiado ENTERO a la cache de
//     mallas -bufer de mallas, SSBO- con su V#: formato, dst_sel y fuera de rango = 0 en el shader), T#/S# (texturas del VS:
//     g_tex con su dimension, resueltas por el hilo de render como las del PS).
// Este archivo: Describir (hilo del juego, en Describe de render-nativo.h): con la tabla, lee lo de un draw y deja el UBO
// por draw (sin los desplazamientos del bufer de mallas, que pone OnClose al tener las mallas) y los descriptores.
// Sin dependencias del emulador: la prueba en la CPU (tools/rn/vs2/prueba.cpp) lo compila con una memoria de mentira.
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace RnVs2 {
struct Ptr {
	uint8_t  base; // puntero del que se lee (0 = la lista del draw, USER_DATA_GS_0/1; k = kP[k-1])
	uint16_t off;
};
struct Dato {
	uint8_t  ptr;
	uint16_t off;
	uint16_t ubo; // dword del UBO por draw
};
struct Vsh {
	uint8_t  ptr;
	uint16_t off;
	uint8_t  fila;  // 1: fila de instancia (indice s10 + instancia) -> UBO; 0: flujo (indice de vertice u otro) -> bufer de mallas
	uint8_t  w0;    // fila: indice (s10 & 0xffff) (1) o s10 entero (0)
	uint16_t ubo;   // fila: dword donde va; flujo: su registro (4 dwords: desplazamiento, stride, registros, palabra 3)
	uint16_t bytes; // fila: bytes de la fila que lee el VS; flujo: lo mas lejos que lee en crudo (buffer_load_dword)
	uint8_t  fmt;   // flujo: lo lee con buffer_load_format (formato y dst_sel soportados)
};
struct Tsh {
	uint8_t  tptr;
	uint16_t toff;
	uint8_t  sptr;
	uint16_t soff;
	uint8_t  dim; // 2 / 3
};
struct Prog {
	uint64_t    fnv;
	uint32_t    dw;
	uint8_t     uv; // exporta param0 = la UV a 16 bits (LayUv: va con los PS de solo recorte alfa)
	const Ptr*  p;
	uint8_t     np;
	const Dato* d;
	uint8_t     nd;
	const Vsh*  v;
	uint8_t     nv;
	const Tsh*  t;
	uint8_t     nt;
	uint16_t    ubo_dw, ubo_s10;
	uint8_t     cam; // puntero de la camara (lista[1]); 0xff sin el
};
} // namespace RnVs2

#include "native/rn/rn-vs2-tablas.h"

namespace RnVs2 {
constexpr uint32_t MaxUbo = 64, MaxV = 8, MaxT = 4, MaxP = 8;
constexpr uint64_t MaxFlujo = 16ull << 20u; // (un flujo mas grande no se copia: el draw lo hace el emulador)
constexpr uint64_t Mask48   = 0xffffffffffffull;
static_assert(sizeof(kProgs) / sizeof(kProgs[0]) == ProgsN, "tabla");

// KYTY_RN_SOMBRAS_VS2 (ENCENDIDO; =0 lo apaga entero: interruptor de emergencia).
[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RN_SOMBRAS_VS2");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}
// El programa VS2 de un ES por su FNV-1a de 64 bits hasta s_endpgm y su longitud (-1: no es VS2).
[[nodiscard]] inline int ProgDe(uint64_t fnv, uint32_t dw) {
	for (uint32_t i = 0; i < ProgsN; ++i)
		if (kProgs[i].fnv == fnv && kProgs[i].dw == dw) return static_cast<int>(i);
	return -1;
}

enum Motivo : uint32_t {
	MOk,
	MPuntero,   // un puntero ilegible o nulo
	MDato,      // datos escalares ilegibles
	MVsharp,    // un V# ilegible
	MStride,    // stride 0, base sin alinear o ADD_TID
	MFormato,   // formato de flujo no soportado (o sus dst_sel)
	MTamano,    // flujo de mas de 16 MiB o elemento mas grande que el stride
	MFila,      // fila de instancia ilegible
	MTsharp,    // T#/S# ilegibles
	MotivosN
};
inline constexpr const char* MotivoNombre[MotivosN] = {"ok", "puntero", "dato", "V#", "stride/alineacion", "formato", "tamano", "fila", "T#/S#"};

// Lo de un draw (hilo del juego -> OnDraw -> OnClose).
struct Desc {
	uint8_t  prog = 0xff;
	uint8_t  nv = 0, nt = 0;
	uint32_t ubo[MaxUbo] {};
	uint32_t vsh[MaxV][4] {}; // (V# de los flujos, por orden de la tabla; las filas no)
	uint8_t  vol[MaxV] {};    // flujo con base en la camara: no se copia (registros 0); solo vale si no hay indices negativos
	uint32_t tsh[MaxT][8] {}, ssh[MaxT][4] {};
	uint8_t  dim[MaxT] {};
};

// Formatos de bufer (gpu_defs.h BufferFormat / BufferFormat.h GetFormatInfo): los de 1..77 con tipo conocido.
[[nodiscard]] inline uint32_t FmtBytes(uint32_t f) {
	if (f == 0 || f > 77) return 0;
	if (f <= 6) return 1;
	if (f <= 13) return 2;
	if (f <= 19) return 2;
	if (f <= 22) return 4;
	if (f <= 29) return 4;
	if (f <= 55) return 4;
	if (f <= 61) return 4;
	if (f <= 64) return 8;
	if (f <= 71) return 8;
	if (f <= 74) return 12;
	return 16;
}

// Lee lo del draw. `lee(direccion, destino, bytes)`: memoria del juego (RenderNativo::Lee). `cam_src`/`cam_bytes`: la copia
// de la vista de la cascada a lista[1] (lo que la GPU ve en lista[1] al ejecutar: [0, cam_bytes) es de la vista).
template <typename Lee>
[[nodiscard]] inline bool Describir(uint32_t pi, Lee&& lee, uint64_t lista, uint64_t cam_src, uint32_t cam_bytes, uint32_t s10, Desc& d,
                                    uint32_t& motivo) {
	if (pi >= ProgsN) return motivo = MPuntero, false;
	const Prog& pr = kProgs[pi];
	if (pr.np > MaxP || pr.nv > MaxV || pr.nt > MaxT || pr.ubo_dw > MaxUbo) return motivo = MPuntero, false;
	d.prog = static_cast<uint8_t>(pi);
	d.nv = d.nt = 0;
	std::memset(d.ubo, 0, sizeof(d.ubo));
	uint64_t ptr[MaxP + 1] {};
	ptr[0] = lista & Mask48;
	// a traves del puntero p (desplazamiento off): por la camara, lo de antes de cam_bytes sale de la vista de la cascada
	const auto leer = [&](uint32_t p, uint32_t off, void* out, uint32_t n) -> bool {
		auto* o = static_cast<uint8_t*>(out);
		if (p == pr.cam && cam_src != 0 && off < cam_bytes) {
			const uint32_t a = n < cam_bytes - off ? n : cam_bytes - off;
			if (!lee(cam_src + off, o, a)) return false;
			o += a, off += a, n -= a;
			if (n == 0) return true;
		}
		return lee(ptr[p] + off, o, n);
	};
	for (uint32_t k = 0; k < pr.np; ++k) {
		uint64_t v = 0;
		if (pr.p[k].base > k || !leer(pr.p[k].base, pr.p[k].off, &v, 8) || (v & Mask48) == 0) return motivo = MPuntero, false;
		ptr[k + 1] = v & Mask48;
	}
	// datos escalares: un tramo por puntero
	for (uint32_t p = 0; p <= pr.np; ++p) {
		uint32_t lo = ~0u, hi = 0;
		for (uint32_t k = 0; k < pr.nd; ++k)
			if (pr.d[k].ptr == p) lo = pr.d[k].off < lo ? pr.d[k].off : lo, hi = pr.d[k].off + 4u > hi ? pr.d[k].off + 4u : hi;
		if (lo > hi) continue;
		uint32_t buf[256];
		if (hi - lo > sizeof(buf)) {
			for (uint32_t k = 0; k < pr.nd; ++k)
				if (pr.d[k].ptr == p && !leer(p, pr.d[k].off, &d.ubo[pr.d[k].ubo], 4)) return motivo = MDato, false;
			continue;
		}
		if (!leer(p, lo, buf, hi - lo)) return motivo = MDato, false;
		for (uint32_t k = 0; k < pr.nd; ++k)
			if (pr.d[k].ptr == p) std::memcpy(&d.ubo[pr.d[k].ubo], reinterpret_cast<const uint8_t*>(buf) + (pr.d[k].off - lo), 4);
	}
	// V#
	for (uint32_t k = 0; k < pr.nv; ++k) {
		const Vsh& v = pr.v[k];
		uint32_t   w[4];
		if (!leer(v.ptr, v.off, w, sizeof(w))) return motivo = MVsharp, false;
		const uint64_t base   = (w[0] | uint64_t {w[1] & 0xffffu} << 32u);
		const uint32_t stride = (w[1] >> 16u) & 0x3fffu, nrec = w[2];
		if (stride == 0 || (w[3] >> 23u & 1u) != 0 || (w[1] >> 31u & 1u) != 0) return motivo = MStride, false; // (stride, ADD_TID, swizzle)
		if (v.fila != 0) {
			const uint32_t idx = v.w0 != 0 ? (s10 & 0xffffu) : s10;
			if (stride < v.bytes || v.bytes > 4u * (MaxUbo - v.ubo)) return motivo = MTamano, false;
			if (idx < nrec) {
				if (!lee(base + uint64_t {idx} * stride, &d.ubo[v.ubo], v.bytes)) return motivo = MFila, false;
			} // (fuera del V#: la fila a 0, como el buffer_load del emulador)
			continue;
		}
		if ((base & 3u) != 0) return motivo = MStride, false;
		if (v.bytes > stride) return motivo = MTamano, false;
		if (v.fmt != 0) {
			const uint32_t f = (w[3] >> 12u) & 0x7fu, fb = FmtBytes(f);
			if (fb == 0) return motivo = MFormato, false;
			if (fb > stride) return motivo = MTamano, false;
			for (uint32_t o = 0; o < 4; ++o) {
				const uint32_t sel = (w[3] >> (3u * o)) & 7u;
				if (sel == 2u || sel == 3u) return motivo = MFormato, false;
			}
		}
		if (uint64_t {nrec} * stride > MaxFlujo) return motivo = MTamano, false;
		std::memcpy(d.vsh[d.nv], w, sizeof(w));
		d.vol[d.nv] = v.ptr == pr.cam ? 1u : 0u;
		d.ubo[v.ubo + 0] = 0; // (desplazamiento en el bufer de mallas: OnClose)
		d.ubo[v.ubo + 1] = stride;
		d.ubo[v.ubo + 2] = nrec;
		d.ubo[v.ubo + 3] = w[3];
		++d.nv;
	}
	// T# / S#
	for (uint32_t k = 0; k < pr.nt; ++k) {
		const Tsh& t = pr.t[k];
		if (!leer(t.tptr, t.toff, d.tsh[k], 32) || !leer(t.sptr, t.soff, d.ssh[k], 16)) return motivo = MTsharp, false;
		d.dim[k] = t.dim;
	}
	d.nt = pr.nt;
	d.ubo[pr.ubo_s10] = s10;
	motivo = MOk;
	return true;
}
// La base y los bytes del flujo k (para la cache de mallas).
[[nodiscard]] inline uint64_t FlujoBase(const Desc& d, uint32_t k) { return d.vsh[k][0] | uint64_t {d.vsh[k][1] & 0xffffu} << 32u; }
[[nodiscard]] inline uint64_t FlujoBytes(const Desc& d, uint32_t k) {
	return uint64_t {d.vsh[k][2]} * ((d.vsh[k][1] >> 16u) & 0x3fffu);
}
// El registro del flujo k en el UBO (el k-esimo Vsh de flujo de la tabla).
[[nodiscard]] inline uint32_t FlujoUbo(const Desc& d, uint32_t k) {
	const Prog& pr = kProgs[d.prog];
	for (uint32_t i = 0, n = 0; i < pr.nv; ++i)
		if (pr.v[i].fila == 0 && n++ == k) return pr.v[i].ubo;
	return 0;
}
} // namespace RnVs2
