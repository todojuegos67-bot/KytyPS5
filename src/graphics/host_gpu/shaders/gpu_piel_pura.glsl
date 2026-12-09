// (piel-pura modo 2, KYTY_PIEL_PURA=2; renderer/pielPura.inc) El CS de skinning del juego cs_4c68b8a405db2693
// (CS 0x269d90e00, 7 V#) escrito a mano desde su ISA (cabecera de src/native/rn-piel-pura.cpp). Un hilo por vertice
// (grupo de 64, como el original: i = grupo*64 + lane; sale si i >= nverts).
// Los 7 buferes son la misma memoria de GPU del emulador (BufferCache, mismas VkBuffer), atados con el desplazamiento
// alineado; pc.v[b] trae lo que dice el V# que el juego escribio en su RAM (ShaderBufferResource, igual que el emulador):
//   x = desplazamiento en bytes dentro de lo atado, y = stride, z = num_records, w = formato (7 bits) | dst_sel << 8.
// Las cargas BUFFER_LOAD_FORMAT se hacen con el formato del V# (ruta generica de abajo); fuera de num_records -> 0.
// b: 0 indices (const+0x10), 1 pesos (const+0x20), 2 huesos (*(ud+8)+0x20, 3 float4 por hueso, paso 0x30),
//    3 posicion de entrada (*(ud+0)+0x10), 4 marco tangente de entrada (*(ud+0)+0x80),
//    5 posicion de salida (const+0x50, STORE_FORMAT_XYZ), 6 marco tangente de salida (const+0x70, STORE_FORMAT_XYZW).
layout(local_size_x = 64) in;

layout(std430, set = 0, binding = 0) buffer B0 { uint d[]; } b0;
layout(std430, set = 0, binding = 1) buffer B1 { uint d[]; } b1;
layout(std430, set = 0, binding = 2) readonly buffer B2 { uint d[]; } b2; // (huesos: dwords; base/stride solo alineados a 4)
layout(std430, set = 0, binding = 3) buffer B3 { uint d[]; } b3;
layout(std430, set = 0, binding = 4) buffer B4 { uint d[]; } b4;
layout(std430, set = 0, binding = 5) buffer B5 { uint d[]; } b5;
layout(std430, set = 0, binding = 6) buffer B6 { uint d[]; } b6;
#ifdef PIEL_MORPH
// Variante de 10 V# (cs_abf2e4efdcec565c, mezcla de formas): b7 lista de formas (V# *(ud+8)+0x10, S_BUFFER_LOAD_DWORD
// en m*4; nmorph = dword *(ud+8)+4), b8 mascaras por grupo de 32 vertices (V# const+0x30, DWORDX2 idxen),
// b9 deltas empaquetados (V# const+0x40, DWORDX2 offen). En .z de estos tres: num_records ya en BYTES si stride == 0.
layout(std430, set = 0, binding = 7) readonly buffer B7 { uint d[]; } b7;
layout(std430, set = 0, binding = 8) readonly buffer B8 { uint d[]; } b8;
layout(std430, set = 0, binding = 9) readonly buffer B9 { uint d[]; } b9;
#define PIEL_NV 10
#else
#define PIEL_NV 7
#endif
// (12-09b) Alarma: una palabra por clave de formatos (pc.slot); se pone a 1 si una posicion sale NaN/Inf. El lado C++
// mete esa clave en la lista negra (al emulador el resto de la sesion). Binding = PIEL_NV.
layout(std430, set = 0, binding = PIEL_NV) buffer BA { uint d[]; } alarma;

layout(push_constant) uniform P {
	uvec4 v[PIEL_NV];
	uint  nverts;
	uint  flags;  // (sin uso: la ISA usa el indice crudo)
	uint  nmorph; // (solo variante de 10 V#)
	uint  slot;   // (palabra de alarma de esta clave)
} pc;

// Lectura de un dword en una direccion de bytes cualquiera (alineada a 1, 2 o 4).
#define DEF_RD(N)                                                                                                    \
	uint rd32_##N(uint a) {                                                                                         \
		uint n  = uint(b##N.d.length());                                                                            \
		uint k  = a >> 2u;                                                                                          \
		uint lo = k < n ? b##N.d[k] : 0u;                                                                           \
		uint s  = (a & 3u) * 8u;                                                                                    \
		return s == 0u ? lo : ((lo >> s) | ((k + 1u < n ? b##N.d[k + 1u] : 0u) << (32u - s)));                     \
	}                                                                                                               \
	uvec4 fetch_##N(uint idx) {                                                                                     \
		uvec4 r = uvec4(0u);                                                                                        \
		uvec4 vv = pc.v[N];                                                                                         \
		if (idx >= vv.z) return r;                                                                                  \
		uint a = vv.x + idx * vv.y;                                                                                 \
		uint w0 = rd32_##N(a), w1 = rd32_##N(a + 4u), w2 = rd32_##N(a + 8u), w3 = rd32_##N(a + 12u);               \
		return decode(vv.w & 0x7fu, (vv.w >> 8u) & 0xfffu, w0, w1, w2, w3);                                        \
	}

float unorm8(uint x, uint s) { return float((x >> s) & 0xffu) / 255.0; }
float snorm8(uint x, uint s) { return max(float(int(x << (24u - s)) >> 24) / 127.0, -1.0); }
float unorm16(uint x, uint s) { return float((x >> s) & 0xffffu) / 65535.0; }
float snorm16(uint x, uint s) { return max(float(int(x << (16u - s)) >> 16) / 32767.0, -1.0); }
uint  sext8(uint x, uint s) { return uint(int(x << (24u - s)) >> 24); }
uint  sext16(uint x, uint s) { return uint(int(x << (16u - s)) >> 16); }
uint  f2u(float f) { return floatBitsToUint(f); }

// dst_sel como el emulador (recompiler/BufferFormat.h ResolveFormattedSource, la referencia de la verificacion):
// 4..7 = componente (s-4) % numero de componentes del formato; 1 = uno; resto 0.
uint sel(uvec4 c, uint s, bool is_int, uint nc) {
	if (s == 1u) return is_int ? 1u : f2u(1.0);
	if (s < 4u || s > 7u || nc == 0u) return 0u;
	uint k = (s - 4u) % nc;
	return k == 0u ? c.x : k == 1u ? c.y : k == 2u ? c.z : c.w;
}
uint ncomp(uint f) {
	switch (f) {
		case 1u: case 2u: case 3u: case 5u: case 6u: case 7u: case 8u: case 9u: case 11u: case 12u: case 13u:
		case 20u: case 21u: case 22u: return 1u;
		case 14u: case 15u: case 16u: case 18u: case 19u: case 23u: case 24u: case 25u: case 27u: case 28u: case 29u:
		case 62u: case 63u: case 64u: return 2u;
		case 72u: case 73u: case 74u: return 3u;
		default: return 4u;
	}
}

// Como la unidad de texturas de RDNA2 con un V# de buffer (formato unificado de GFX10): bits de resultado por canal
// (flotante -> bits del float; entero -> el entero), canales que faltan 0 y w = 1, luego dst_sel.
uvec4 decode(uint f, uint ds, uint w0, uint w1, uint w2, uint w3) {
	uvec4 c   = uvec4(0u, 0u, 0u, 0xffffffffu);
	bool  ent = false;
	switch (f) {
		case 22u: c.x = w0; break;                                          // 32 float
		case 64u: c.xy = uvec2(w0, w1); break;                              // 32_32 float
		case 74u: c.xyz = uvec3(w0, w1, w2); break;                         // 32_32_32 float
		case 77u: c = uvec4(w0, w1, w2, w3); break;                         // 32_32_32_32 float
		case 20u: case 21u: c.x = w0; ent = true; break;                    // 32 uint/sint
		case 62u: case 63u: c.xy = uvec2(w0, w1); ent = true; break;
		case 72u: case 73u: c.xyz = uvec3(w0, w1, w2); ent = true; break;
		case 75u: case 76u: c = uvec4(w0, w1, w2, w3); ent = true; break;
		case 13u: c.x = f2u(unpackHalf2x16(w0).x); break;                   // 16 float
		case 29u: c.xy = floatBitsToUint(unpackHalf2x16(w0)); break;
		case 71u: c = floatBitsToUint(vec4(unpackHalf2x16(w0), unpackHalf2x16(w1))); break;
		case 7u: c.x = f2u(unorm16(w0, 0u)); break;                         // 16 unorm
		case 23u: c.xy = uvec2(f2u(unorm16(w0, 0u)), f2u(unorm16(w0, 16u))); break;
		case 65u: c = uvec4(f2u(unorm16(w0, 0u)), f2u(unorm16(w0, 16u)), f2u(unorm16(w1, 0u)), f2u(unorm16(w1, 16u))); break;
		case 8u: c.x = f2u(snorm16(w0, 0u)); break;                         // 16 snorm
		case 24u: c.xy = uvec2(f2u(snorm16(w0, 0u)), f2u(snorm16(w0, 16u))); break;
		case 66u: c = uvec4(f2u(snorm16(w0, 0u)), f2u(snorm16(w0, 16u)), f2u(snorm16(w1, 0u)), f2u(snorm16(w1, 16u))); break;
		case 11u: c.x = w0 & 0xffffu; ent = true; break;                    // 16 uint
		case 27u: c.xy = uvec2(w0 & 0xffffu, w0 >> 16u); ent = true; break;
		case 69u: c = uvec4(w0 & 0xffffu, w0 >> 16u, w1 & 0xffffu, w1 >> 16u); ent = true; break;
		case 12u: c.x = sext16(w0, 0u); ent = true; break;                  // 16 sint
		case 28u: c.xy = uvec2(sext16(w0, 0u), sext16(w0, 16u)); ent = true; break;
		case 70u: c = uvec4(sext16(w0, 0u), sext16(w0, 16u), sext16(w1, 0u), sext16(w1, 16u)); ent = true; break;
		case 1u: c.x = f2u(unorm8(w0, 0u)); break;                          // 8 unorm
		case 14u: c.xy = uvec2(f2u(unorm8(w0, 0u)), f2u(unorm8(w0, 8u))); break;
		case 56u: c = uvec4(f2u(unorm8(w0, 0u)), f2u(unorm8(w0, 8u)), f2u(unorm8(w0, 16u)), f2u(unorm8(w0, 24u))); break;
		case 2u: c.x = f2u(snorm8(w0, 0u)); break;                          // 8 snorm
		case 15u: c.xy = uvec2(f2u(snorm8(w0, 0u)), f2u(snorm8(w0, 8u))); break;
		case 57u: c = uvec4(f2u(snorm8(w0, 0u)), f2u(snorm8(w0, 8u)), f2u(snorm8(w0, 16u)), f2u(snorm8(w0, 24u))); break;
		case 5u: c.x = w0 & 0xffu; ent = true; break;                       // 8 uint
		case 18u: c.xy = uvec2(w0 & 0xffu, (w0 >> 8u) & 0xffu); ent = true; break;
		case 60u: c = uvec4(w0 & 0xffu, (w0 >> 8u) & 0xffu, (w0 >> 16u) & 0xffu, w0 >> 24u); ent = true; break;
		case 6u: c.x = sext8(w0, 0u); ent = true; break;                    // 8 sint
		case 19u: c.xy = uvec2(sext8(w0, 0u), sext8(w0, 8u)); ent = true; break;
		case 61u: c = uvec4(sext8(w0, 0u), sext8(w0, 8u), sext8(w0, 16u), sext8(w0, 24u)); ent = true; break;
		case 3u: c.x = f2u(float(w0 & 0xffu)); break;                       // 8 uscaled
		case 16u: c.xy = uvec2(f2u(float(w0 & 0xffu)), f2u(float((w0 >> 8u) & 0xffu))); break;
		case 58u: c = uvec4(f2u(float(w0 & 0xffu)), f2u(float((w0 >> 8u) & 0xffu)), f2u(float((w0 >> 16u) & 0xffu)), f2u(float(w0 >> 24u))); break;
		case 50u: c = uvec4(f2u(float(w0 & 0x3ffu) / 1023.0), f2u(float((w0 >> 10u) & 0x3ffu) / 1023.0), f2u(float((w0 >> 20u) & 0x3ffu) / 1023.0), f2u(float(w0 >> 30u) / 3.0)); break; // 10_10_10_2 unorm
		case 9u: c.x = f2u(float(w0 & 0xffffu)); break;                     // 16 uscaled
		case 25u: c.xy = uvec2(f2u(float(w0 & 0xffffu)), f2u(float(w0 >> 16u))); break;
		case 67u: c = uvec4(f2u(float(w0 & 0xffffu)), f2u(float(w0 >> 16u)), f2u(float(w1 & 0xffffu)), f2u(float(w1 >> 16u))); break;
		default: break; // (formatos no listados: el lado C++ no despacha nativo; ver PielPuraFormatoCarga)
	}
	if (c.w == 0xffffffffu) c.w = ent ? 1u : f2u(1.0);
	uint nc = ncomp(f);
	return uvec4(sel(c, ds & 7u, ent, nc), sel(c, (ds >> 3u) & 7u, ent, nc), sel(c, (ds >> 6u) & 7u, ent, nc),
	             sel(c, (ds >> 9u) & 7u, ent, nc));
}

DEF_RD(0)
DEF_RD(1)
DEF_RD(2)
DEF_RD(3)
DEF_RD(4)

// Fila r del hueso h: ISA pc 0xd8/0xe0/0xe8 (10 V#: 0x3a0/0x3a8/0x3b0) BUFFER_LOAD_DWORDX4 idxen (RAW) desplazamientos
// 0/16/32: direccion = base + h * stride + 16r. Limites como el emulador (byte exacto sobre stride*num_records, cada
// dword por separado) y como la GPU con idxen (h >= num_records -> 0): una fila fuera da 0, nunca memoria ajena.
vec4 hueso(uint h, uint r) {
	uvec4 vv = pc.v[2];
	uint  rel;
	uint  lim;
	if (vv.y != 0u) {
		if (h >= vv.z) return vec4(0.0);
		rel = h * vv.y + r * 16u;
		lim = vv.z * vv.y;
	} else {
		rel = r * 16u;
		lim = vv.z;
	}
	uvec4 o = uvec4(0u);
	if (rel + 4u <= lim) o.x = rd32_2(vv.x + rel);
	if (rel + 8u <= lim) o.y = rd32_2(vv.x + rel + 4u);
	if (rel + 12u <= lim) o.z = rd32_2(vv.x + rel + 8u);
	if (rel + 16u <= lim) o.w = rd32_2(vv.x + rel + 12u);
	return uintBitsToFloat(o);
}

// float -> UNORM como la GPU: NaN -> 0, clamp 0..1, * (2^n-1), redondeo al mas cercano.
uint unorm_q(float x, float m) { return isnan(x) ? 0u : uint(clamp(x, 0.0, 1.0) * m + 0.5); }

// STORE_FORMAT con el formato del V# de salida (solo los admitidos en pielPura.inc: 74/77/71 posicion; 50/56/65/71/77 marco).
// (En escritura el dst_sel no reordena: los componentes van x,y,z,w en el orden del formato; el juego usa 0xfac = identidad.)
void store5(uint i, vec3 p) {
	uvec4 vv = pc.v[5];
	if (i >= vv.z) return;
	uint a = (vv.x + i * vv.y) >> 2u;
	uint f = vv.w & 0x7fu;
	if (f == 74u || f == 77u) {
		b5.d[a] = floatBitsToUint(p.x);
		b5.d[a + 1u] = floatBitsToUint(p.y);
		b5.d[a + 2u] = floatBitsToUint(p.z);
	} else if (f == 71u) {
		b5.d[a] = packHalf2x16(p.xy);
		b5.d[a + 1u] = (b5.d[a + 1u] & 0xffff0000u) | (packHalf2x16(vec2(p.z, 0.0)) & 0xffffu);
	}
}

void store6(uint i, vec4 q) {
	uvec4 vv = pc.v[6];
	if (i >= vv.z) return;
	uint a = (vv.x + i * vv.y) >> 2u;
	uint f = vv.w & 0x7fu;
	if (f == 50u) { // 10_10_10_2 UNORM: x bits 0-9, y 10-19, z 20-29, w 30-31
		b6.d[a] = unorm_q(q.x, 1023.0) | (unorm_q(q.y, 1023.0) << 10u) | (unorm_q(q.z, 1023.0) << 20u) | (unorm_q(q.w, 3.0) << 30u);
	} else if (f == 56u) {
		b6.d[a] = unorm_q(q.x, 255.0) | (unorm_q(q.y, 255.0) << 8u) | (unorm_q(q.z, 255.0) << 16u) | (unorm_q(q.w, 255.0) << 24u);
	} else if (f == 65u) {
		b6.d[a] = unorm_q(q.x, 65535.0) | (unorm_q(q.y, 65535.0) << 16u);
		b6.d[a + 1u] = unorm_q(q.z, 65535.0) | (unorm_q(q.w, 65535.0) << 16u);
	} else if (f == 71u) {
		b6.d[a] = packHalf2x16(q.xy);
		b6.d[a + 1u] = packHalf2x16(q.zw);
	} else if (f == 77u) {
		b6.d[a] = floatBitsToUint(q.x);
		b6.d[a + 1u] = floatBitsToUint(q.y);
		b6.d[a + 2u] = floatBitsToUint(q.z);
		b6.d[a + 3u] = floatBitsToUint(q.w);
	}
}

// Final comun de las dos ISA (7 V# pc 0x2bc-0x44c, 10 V# pc 0x480-0x64c): t y n girados -> normalizados,
// b = n x t normalizado, t' = b x n normalizado, cuaternion de [t' b n] por la diagonal (omod x0.5), signos con
// V_AND_OR_B32 0x80000000 (x de b.z-n.y, y de n.x-t'.z, z de t'.y-b.x), w == 0 -> se niega, salida q.xyz/sqrt(1+w),
// 0.5x+0.5 saturado; w = (c.w > 0.5) ? 1 : 0.
// V_MAX_F32 0, x de la GPU: con NaN devuelve el otro operando (0). V_MAD .clamp: NaN -> 0.
float gmax0(float x) { return x > 0.0 ? x : 0.0; }
float sat(float x) { return x > 0.0 ? min(x, 1.0) : 0.0; }
vec4 marco_salida(vec3 Tm, vec3 Nm, float cw) {
	vec3 t  = Tm * inversesqrt(dot(Tm, Tm));
	vec3 n  = Nm * inversesqrt(dot(Nm, Nm));
	vec3 bq = cross(n, t);
	bq      = bq * inversesqrt(dot(bq, bq));
	vec3 tq = cross(bq, n);
	tq      = tq * inversesqrt(dot(tq, tq));
	float w2 = sqrt(gmax0((bq.y + n.z) + (tq.x + 1.0)));
	float ax = 0.5 * sqrt(gmax0((-n.z - bq.y) + (tq.x + 1.0)));
	float ay = 0.5 * sqrt(gmax0((bq.y - n.z) + (1.0 - tq.x)));
	float az = 0.5 * sqrt(gmax0((n.z - bq.y) + (1.0 - tq.x)));
	bool  wpos = 0.0 < w2;
	float aw   = 0.5 * w2;
	float ox = uintBitsToFloat((floatBitsToUint(bq.z - n.y) & 0x80000000u) | floatBitsToUint(ax));
	float oy = uintBitsToFloat((floatBitsToUint(n.x - tq.z) & 0x80000000u) | floatBitsToUint(ay));
	float oz = uintBitsToFloat((floatBitsToUint(tq.y - bq.x) & 0x80000000u) | floatBitsToUint(az));
	if (!wpos) { aw = -aw; ox = -ox; oy = -oy; oz = -oz; }
	float k = inversesqrt(1.0 + aw);
	return vec4(sat(0.5 * (k * ox) + 0.5), sat(0.5 * (k * oy) + 0.5), sat(0.5 * (k * oz) + 0.5), cw > 0.5 ? 1.0 : 0.0);
}

#ifdef PIEL_MORPH
// Lectura cruda de un dword en bytes (S_BUFFER_LOAD / offen: fuera de num_records en bytes -> 0).
// (12-09h) Base sin alinear a 4 (la GPU lee dwords en cualquier byte): dos dwords desplazados. vv.x = desplazamiento en
// bytes dentro del rango atado (el rango lleva +15 bytes de margen, ver pielPura.inc).
uint raw7(uint a) {
	uvec4 vv = pc.v[7];
	if (a + 4u > vv.z) return 0u;
	uint x = vv.x + a, s = (x & 3u) * 8u, lo = b7.d[x >> 2u];
	return s == 0u ? lo : (lo >> s) | (((x >> 2u) + 1u < uint(b7.d.length()) ? b7.d[(x >> 2u) + 1u] : 0u) << (32u - s));
}
uint raw9(uint a) {
	uvec4 vv = pc.v[9];
	if (a + 4u > vv.z) return 0u;
	uint x = vv.x + a, s = (x & 3u) * 8u, lo = b9.d[x >> 2u];
	return s == 0u ? lo : (lo >> s) | (((x >> 2u) + 1u < uint(b9.d.length()) ? b9.d[(x >> 2u) + 1u] : 0u) << (32u - s));
}
uvec2 idx8(uint r) {
	uvec4 vv = pc.v[8];
	if (vv.y != 0u) {
		if (r >= vv.z) return uvec2(0u);
		uint a = (vv.x + r * vv.y) >> 2u;
		return uvec2(b8.d[a], b8.d[a + 1u]);
	}
	uint a = r * 8u; // (stride 0: idxen sin paso, lee el primero)
	return uvec2(a + 4u <= vv.z ? b8.d[vv.x >> 2u] : 0u, a + 8u <= vv.z ? b8.d[(vv.x >> 2u) + 1u] : 0u);
}
#endif

void main() {
	uint i = gl_GlobalInvocationID.x;
	if (i >= pc.nverts) return;
	vec4  c  = uintBitsToFloat(fetch_4(i));
	precise vec3 P3 = uintBitsToFloat(fetch_3(i)).xyz;
	// Cuaternion de entrada: v = 2c.xyz-1, L = |v|^2, q = (sqrt(2-L) v, 1-L); T = columna 0, N = columna 2.
	float vx = 2.0 * c.x - 1.0, vy = 2.0 * c.y - 1.0, vz = 2.0 * c.z - 1.0;
	float L  = vx * vx + vy * vy + vz * vz;
	float sq = (2.0 - L) >= 0.0 ? sqrt(2.0 - L) : uintBitsToFloat(0x7fc00000u); // (V_SQRT_F32 de negativo: NaN)
	float qa = sq * vx, qb = sq * vy, qc = sq * vz, qw = 1.0 - L;
	vec3 T = vec3(1.0 - 2.0 * qb * qb - 2.0 * qc * qc, 2.0 * qw * qc + 2.0 * qa * qb, 2.0 * qa * qc - 2.0 * qw * qb);
	vec3 N = vec3(2.0 * qw * qb + 2.0 * qa * qc, 2.0 * qb * qc - 2.0 * qw * qa, 1.0 - 2.0 * qa * qa - 2.0 * qb * qb);
#ifdef PIEL_MORPH
	// ISA 10 V# pc 0x128-0x29c: B0 = N x T; formas: por cada m < nmorph, s21 = lista[m]; fila = (s21>>16)*((nverts+31)>>5)
	// + i/32; (d0,d1) = mascaras[fila]; si el bit i&31 de d1: rango = popcount(d1 bajo i&31), tam = d0 > 0x7fffffff ? 12 : 8,
	// peso = u16(s21)*0x38800080 - 2; (e0,e1) = deltas[(d0<<2) + rango*tam]; e = 2^(e0>>27 - 15);
	// P += (campo9 * e/255 - e) * peso (bits 0/9/18 de e0); N += (campo10 * 0x3b804020 - 2) * peso (bits 0/10/20 de e1).
	// (12-09c) Todo en 'precise' (NoContraction): la ISA usa V_MAD/V_MAC_F32 sin fusion (producto redondeado y luego
	// suma); si el driver fusiona en FMA cambia 1 ulp, y con w ~ 0 eso invierte el signo del cuaternion de salida.
	// Mapa de registros (pc 0xc4-0x144): v12/v19/v13 = N.x/N.y/N.z, v10/v8/v16 = T.x/T.y/T.z, B0 = v15/v14/v17.
	precise vec3 Nf = N;
	precise vec3 B0;
	B0.x = Nf.y * T.z - T.y * Nf.z; // v15 = v19*v16; v15 += v8*-v13
	B0.y = Nf.z * T.x - T.z * Nf.x; // v14 = v13*v10; v14 += v16*-v12
	B0.z = Nf.x * T.y - T.x * Nf.y; // v17 = v12*v8;  v17 += v10*-v19
	uint grupos = (pc.nverts + 31u) >> 5u;
	uint bit    = 1u << (i & 31u);
	for (uint m = 0u; m < pc.nmorph; ++m) {
		uint  s21 = raw7(m * 4u);
		uvec2 d   = idx8((s21 >> 16u) * grupos + (i >> 5u));
		if ((d.y & bit) == 0u) continue;
		uint  tam  = d.x > 0x7fffffffu ? 12u : 8u;
		uint  rng  = uint(bitCount(d.y & (bit - 1u)));
		precise float wt = float(s21 & 0xffffu) * uintBitsToFloat(0x38800080u) - 2.0; // pc 0x1b8 V_MAD
		uint  a    = (d.x << 2u) + rng * tam;
		uint  e0   = raw9(a), e1 = raw9(a + 4u);
		precise float e  = exp2(float(e0 >> 27u) - 15.0);
		precise float sc = uintBitsToFloat(0x3b808081u) * e;
		float K    = uintBitsToFloat(0x3b804020u);
		precise float dx = float(e1 & 0x3ffu) * K - 2.0;          // v10 (bits 0)  -> v12 = N.x
		precise float dy = float((e1 >> 10u) & 0x3ffu) * K - 2.0; // v11 (bits 10) -> v19 = N.y
		precise float dz = float((e1 >> 20u) & 0x3ffu) * K - 2.0; // v8  (bits 20) -> v13 = N.z
		Nf.y = Nf.y + dy * wt;
		Nf.x = Nf.x + dx * wt;
		Nf.z = Nf.z + dz * wt;
		precise float px = float(e0 & 0x1ffu) * sc - e;
		precise float py = float((e0 >> 9u) & 0x1ffu) * sc - e;
		precise float pz = float((e0 >> 18u) & 0x1ffu) * sc - e;
		P3.x = P3.x + px * wt;
		P3.y = P3.y + py * wt;
		P3.z = P3.z + pz * wt;
	}
	// pc 0x2a0-0x354: L = (Nx*Nx + Ny*Ny) + Nz*Nz; n = N*rsq; t = B0 x n con L = (tx*tx + ty*ty) + tz*tz.
	precise float ln = (Nf.x * Nf.x + Nf.y * Nf.y) + Nf.z * Nf.z;
	precise float rn = inversesqrt(ln);
	precise vec3 nn = vec3(rn * Nf.x, rn * Nf.y, rn * Nf.z);
	precise vec3 tt;
	tt.x = B0.y * nn.z - nn.y * B0.z; // v12 = v14*v40; v12 += v38*-v17
	tt.y = B0.z * nn.x - nn.z * B0.x; // v18 = v17*v37; v18 += v40*-v15
	tt.z = B0.x * nn.y - nn.x * B0.y; // v13 = v15*v38; v13 += v37*-v14
	precise float lt = (tt.x * tt.x + tt.y * tt.y) + tt.z * tt.z; // v15 = x*x; += y*y; += z*z
	precise float rt = inversesqrt(lt);
	N = nn;
	T = vec3(rt * tt.x, rt * tt.y, rt * tt.z);
#endif
	// Huesos (7 V# pc 0x90-0x128 / 10 V# pc 0x358-0x3f0): indice = registro crudo, 4 influencias, filas +0/+16/+32.
	uvec4 h  = fetch_0(i);
	vec4  w  = uintBitsToFloat(fetch_1(i));
	vec4  r0 = vec4(0.0), r1 = vec4(0.0), r2 = vec4(0.0);
	for (int k = 0; k < 4; ++k) {
		r0 += w[k] * hueso(h[k], 0u);
		r1 += w[k] * hueso(h[k], 1u);
		r2 += w[k] * hueso(h[k], 2u);
	}
	// Posicion: w + z*pz + y*py + x*px (orden de la ISA)
	vec3 pos = vec3(r0.x * P3.x + (r0.y * P3.y + (r0.z * P3.z + r0.w)), r1.x * P3.x + (r1.y * P3.y + (r1.z * P3.z + r1.w)),
	                r2.x * P3.x + (r2.y * P3.y + (r2.z * P3.z + r2.w)));
	// (12-09b) Proteccion: una posicion NaN/Inf no se escribe (queda la del fotograma anterior: sin basura que envenene
	// vectores de movimiento/TAA) y se avisa al C++, que manda esta clave al emulador el resto de la sesion.
	if (any(isnan(pos)) || any(isinf(pos))) {
		atomicOr(alarma.d[pc.slot], 1u);
	} else {
		store5(i, pos);
	}
	vec3 Tm = vec3(dot(r0.xyz, T), dot(r1.xyz, T), dot(r2.xyz, T));
	vec3 Nm = vec3(dot(r0.xyz, N), dot(r1.xyz, N), dot(r2.xyz, N));
	store6(i, marco_salida(Tm, Nm, c.w));
}
