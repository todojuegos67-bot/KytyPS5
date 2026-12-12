#version 450
// (12-12 F1b GPU-driven) gpu_rn_sombras_uv.vert con posicion y UV por DIRECCION; la UV con el formato del pipeline
// (constante 1: 0 R16G16 SFLOAT, 1 UNORM, 2 SNORM, 3 R32G32 SFLOAT, como kUvFmt). Indice del registro al PS (plano).
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
// (RENDER-NATIVO F2c, native/rn/rn-sombras.h) gpu_rn_sombras.vert (la misma posicion, operacion por operacion) MAS lo que
// e4c165dcd83b4abc y 616745d3501f6db6 exportan en param0 para los PS de fundido / tramado de LOD / recorte alfa de las
// sombras (gpu_rn_sombras_ps.frag), llvm-mc -mcpu=gfx1013:
//   v_subrev_f32 v5, s32, v3 ; v_subrev_f32 v1, s33, v1 ; v_subrev_f32 v0, vcc_lo, v13   (mundo - camara+0x2d0/0x2d4/0x2d8)
//   buffer_load_format_xy v[4:5], v5, s[28:31] (lista[0]+0x40: la UV del vertice)
//   v_cvt_pkrtz_f16_f32 ... (los cinco a media precision REDONDEANDO HACIA CERO) ; exp param0
// El PS los interpola en 32 bits desde esos valores de 16 (v_interp_mov p0/p10/p20 + v_fma_mix): aqui la salida es el
// valor de 16 bits ya cuantizado (RtzHalf), interpolado en 32.
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Reg {
	uint64_t ia;  // indices (con offset)
	uint64_t va;  // posiciones (con offset, paso 12)
	uint64_t uva; // UV (con offset; 0 sin PS)
	uint     isz; // 2 / 4
	uint     uvs; // paso de la UV
	vec4     r0, r1, r2, pad;
	vec4     f0, f1, f2; // (los del PS)
};
layout(buffer_reference, std430, buffer_reference_align = 4) readonly buffer U32 { uint v; };
layout(location = 2) flat out uint reg;
layout(constant_id = 1) const int UVFMT = 0;
layout(location = 0) out vec3 rel;     // (mundo - camara+0x2d0, en 16 bits hacia cero)
layout(location = 1) out vec2 uv;      // (UV en 16 bits hacia cero)

layout(std140, set = 0, binding = 0) uniform Camera {
	vec4 c[114]; // (0x720 bytes)
} camera;

layout(push_constant) uniform Pc {
	uint64_t regs; // registros de esta lista (paso 144 B)
} pc;

out gl_PerVertex {
	vec4 gl_Position;
};

// v_cvt_pkrtz_f16_f32: a media precision redondeando hacia cero (normales: se quitan los 13 bits bajos de la mantisa;
// subnormales de 16 bits: multiplos de 2^-24 hacia cero; fuera de rango: el maximo finito 65504 con su signo).
float RtzHalf(float x) {
	if (isnan(x)) return x;
	const float a = abs(x);
	if (a >= 65520.0) return sign(x) * 65504.0;
	if (a < 6.103515625e-05) return sign(x) * (trunc(a * 16777216.0) / 16777216.0);
	return uintBitsToFloat(floatBitsToUint(x) & 0xFFFFE000u);
}

// (12-11c) v_mad/v_mac como los traduce el EMULADOR para el draw del juego: FUSED (spec 0) = la traduccion usa fma (almacen
// de pipelines hecho sin TranslatorFeatureUnfusedMad); si no, producto redondeado y suma, sin fusionar. Asi la posicion
// sale bit a bit igual que la del juego (verificacion: [sombras-verifica] 0 distintos).
layout(constant_id = 0) const bool FUSED = false;
float M(float a, float b, float c) {
	if (FUSED) {
		precise float f = fma(a, b, c);
		return f;
	}
	precise float p = a * b;
	precise float r = p + c;
	return r;
}

float C(int byte_offset) {
	int i = byte_offset >> 2;
	return camera.c[i >> 2][i & 3];
}

void main() {
	Reg draw = Reg(pc.regs + uint64_t(gl_InstanceIndex) * 144ul);
	uint idx;
	if (draw.isz == 4u) {
		idx = U32(draw.ia + uint64_t(gl_VertexIndex) * 4ul).v;
	} else {
		const uint64_t a = draw.ia + uint64_t(gl_VertexIndex) * 2ul;
		const uint     w = U32(a & ~3ul).v;
		idx = ((a & 2ul) != 0ul) ? (w >> 16u) : (w & 0xffffu);
	}
	const uint64_t pa = draw.va + uint64_t(idx) * 12ul;
	precise float x = uintBitsToFloat(U32(pa).v), y = uintBitsToFloat(U32(pa + 4ul).v), z = uintBitsToFloat(U32(pa + 8ul).v);
	reg = uint(gl_InstanceIndex);
	const uint64_t ta = draw.uva + uint64_t(idx) * uint64_t(draw.uvs);
	vec2 texcoord;
	if (UVFMT == 3) texcoord = vec2(uintBitsToFloat(U32(ta).v), uintBitsToFloat(U32(ta + 4ul).v));
	else if (UVFMT == 1) texcoord = unpackUnorm2x16(U32(ta).v);
	else if (UVFMT == 2) texcoord = unpackSnorm2x16(U32(ta).v);
	else texcoord = unpackHalf2x16(U32(ta).v);
	// Mundo: cada fila = ((w + z*c) + y*b) + x*a  (v_mac v13, v16, v12 ... ; la suma es conmutativa)
	precise float wx, wy, wz;
	if (floatBitsToUint(draw.pad.x) == 1u) {
		// (12-08f) bdce6da36e0d4c87 (142 dwords, llvm-mc -mcpu=gfx1013 del volcado VS-ENTERO del log 20261208-081312-400):
		// instancia en el V# de lista[2]+0x30 (no +0x10), fila (s10 + instancia): +0 posicion (3 float), +16 cuaternion
		// (3 half, bits bajos de cada dword), +32 escala (3 half); el hilo del juego pasa los half ya en float (exacto):
		// r0 = posicion, r1 = cuaternion, r2 = escala. Mismas operaciones y orden que el VS (v_mul/v_mac/v_mad sin fusionar).
		precise float qa = draw.r1.x, qb = draw.r1.y, qc = draw.r1.z;
		precise float sx = draw.r2.x, sy = draw.r2.y, sz = draw.r2.z;
		precise float n = qa * qa;           // v_mul v15, v12, v12
		n = M(qb, qb, n);          // v_mac v15, v13, v13
		n = M(qc, qc, n);          // v_mac v15, v14, v14
		precise float d2 = 2.0 - n;          // v_sub v4, 2.0, v15
		precise float a16 = 1.0 - n;         // v_sub v16, 1.0, v15
		precise float r15 = sqrt(d2);        // v_sqrt v15, v4
		precise float X = qa * r15;          // v9
		precise float Y = qb * r15;          // v4
		precise float Z = qc * r15;          // v12
		precise float a18 = -2.0 * X;
		precise float a19 = 2.0 * Y;
		precise float a13 = 2.0 * X;
		precise float a17 = -2.0 * Z;
		precise float a15 = -2.0 * Y;
		precise float a24 = X * a18;
		precise float a22 = a16 * a18;
		precise float a21 = a16 * a13;
		precise float a23 = Z * a17;
		precise float a26 = a16 * a15;
		a24 = M(a19, (-Y), a24);       // v_mac_e64 v24, v19, -v4
		precise float a14 = 2.0 * Z;
		precise float a27 = a16 * a19;
		a21 = M(a17, (-Y), a21);       // v_mac_e64 v21, v17, -v4
		a22 = M(a19, Z, a22);          // v_mac v22, v19, v12
		precise float a25 = 1.0 + a24;
		a23 = M(a13, (-X), a23);       // v_mac_e64 v23, v13, -v9
		precise float a20 = a16 * a14;
		precise float b19 = a21 * sz;        // v_mul v19, v21, v11
		a22 = a22 * sy;                      // v_mul v22, v22, v10
		a25 = a25 * sz;                      // v_mul v25, v25, v11
		a23 = 1.0 + a23;
		precise float b16 = a16 * a17;       // v_mul v16, v16, v17
		a26 = M(a14, X, a26);          // v_mac v26, v14, v9
		a27 = M(a18, (-Z), a27);       // v_mac_e64 v27, v18, -v12
		wz = M(a25, z, draw.r0.z);          // v_mad v18, v25, v2, v8
		precise float b8 = Y * a15;          // v_mul v8, v4, v15
		precise float b17 = a23 * sy;        // v_mul v17, v23, v10
		precise float b11 = a26 * sz;        // v_mul v11, v26, v11
		wy = M(z, a22, draw.r0.y);          // v_mac v7, v2, v22
		wz = M(y, b19, wz);          // v_mac v18, v1, v19
		a20 = M(a15, (-X), a20);       // v_mac_e64 v20, v15, -v9
		precise float b15 = a27 * sx;        // v_mul v15, v27, v5
		b16 = M(a13, Y, b16);          // v_mac v16, v13, v4
		b8 = M(a14, (-Z), b8);       // v_mac_e64 v8, v14, -v12
		wy = M(b17, y, wy);          // v_mad v12, v17, v1, v7
		precise float b9 = a20 * sy;         // v_mul v9, v20, v10
		wx = M(b15, z, draw.r0.x);          // v_mad v2, v15, v2, v6
		wz = M(x, b11, wz);          // v_mac v18, v0, v11
		precise float c11 = b16 * sx;        // v_mul v11, v16, v5
		b8 = 1.0 + b8;
		wy = M(x, b9, wy);           // v_mac v12, v0, v9
		precise float c9 = b8 * sx;          // v_mul v9, v8, v5
		wx = M(y, c11, wx);          // v_mac v2, v1, v11
		wx = M(c9, x, wx);           // v_mad v0, v9, v0, v2
	} else {
		wx = M(draw.r0.z, z, draw.r0.w);
		wx = M(draw.r0.y, y, wx);
		wx = M(draw.r0.x, x, wx);
		wy = M(draw.r1.z, z, draw.r1.w);
		wy = M(draw.r1.y, y, wy);
		wy = M(draw.r1.x, x, wy);
		wz = M(draw.r2.z, z, draw.r2.w);
		wz = M(draw.r2.y, y, wz);
		wz = M(draw.r2.x, x, wz);
	}
	// Camara: s[0:15] = +0xc0, s16/s17 = +0x1c0.
	float s0 = C(0xc0), s1 = C(0xc4), s2 = C(0xc8), s3 = C(0xcc);
	float s4 = C(0xd0), s5 = C(0xd4), s6 = C(0xd8), s7 = C(0xdc);
	float s8 = C(0xe0), s9 = C(0xe4), s10 = C(0xe8), s11 = C(0xec);
	float s12 = C(0xf0), s13 = C(0xf4), s14 = C(0xf8), s15 = C(0xfc);
	float k0 = C(0x1c0), k1 = C(0x1c4);
	// X = ((s2*wz + s3) + s1*wy) + s0*wx ; W, Y, Z igual con s12..15, s4..7, s8..11
	precise float X = M(s2, wz, s3);
	X = M(s1, wy, X);
	X = M(s0, wx, X);
	precise float W = M(s14, wz, s15);
	W = M(s13, wy, W);
	W = M(s12, wx, W);
	precise float Y = M(s6, wz, s7);
	Y = M(s5, wy, Y);
	Y = M(s4, wx, Y);
	precise float Z = M(s10, wz, s11);
	Z = M(s9, wy, Z);
	Z = M(s8, wx, Z);
	// v_mac X, k0, W ; v_mac Y, k1, W
	X = M(k0, W, X);
	Y = M(k1, W, Y);
	gl_Position = vec4(X, Y, Z, W); // exp pos0 X, Y, Z, W
	precise float rx = wx - C(0x2d0);
	precise float ry = wy - C(0x2d4);
	precise float rz = wz - C(0x2d8);
	rel = vec3(RtzHalf(rx), RtzHalf(ry), RtzHalf(rz));
	uv  = vec2(RtzHalf(texcoord.x), RtzHalf(texcoord.y));
}
