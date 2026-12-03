#version 450
// (RENDER-NATIVO F2c, native/rn/rn-sombras.h) gpu_rn_sombras.vert (la misma posicion, operacion por operacion) MAS lo que
// e4c165dcd83b4abc y 616745d3501f6db6 exportan en param0 para los PS de fundido / tramado de LOD / recorte alfa de las
// sombras (gpu_rn_sombras_ps.frag), llvm-mc -mcpu=gfx1013:
//   v_subrev_f32 v5, s32, v3 ; v_subrev_f32 v1, s33, v1 ; v_subrev_f32 v0, vcc_lo, v13   (mundo - camara+0x2d0/0x2d4/0x2d8)
//   buffer_load_format_xy v[4:5], v5, s[28:31] (lista[0]+0x40: la UV del vertice)
//   v_cvt_pkrtz_f16_f32 ... (los cinco a media precision REDONDEANDO HACIA CERO) ; exp param0
// El PS los interpola en 32 bits desde esos valores de 16 (v_interp_mov p0/p10/p20 + v_fma_mix): aqui la salida es el
// valor de 16 bits ya cuantizado (RtzHalf), interpolado en 32.
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 texcoord; // (la UV del juego ya convertida a float en el anillo: rn-sombras.cpp)
layout(location = 0) out vec3 rel;     // (mundo - camara+0x2d0, en 16 bits hacia cero)
layout(location = 1) out vec2 uv;      // (UV en 16 bits hacia cero)

layout(std140, set = 0, binding = 0) uniform Camera {
	vec4 c[114]; // (0x720 bytes)
} camera;

layout(push_constant) uniform Draw {
	vec4 r0;
	vec4 r1;
	vec4 r2;
	vec4 pad;
	vec4 f0, f1, f2; // (los del PS: gpu_rn_sombras_ps.frag)
} draw;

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

float C(int byte_offset) {
	int i = byte_offset >> 2;
	return camera.c[i >> 2][i & 3];
}

void main() {
	precise float x = position.x, y = position.y, z = position.z;
	// Mundo: cada fila = ((w + z*c) + y*b) + x*a  (v_mac v13, v16, v12 ... ; la suma es conmutativa)
	precise float wx = draw.r0.z * z;
	wx = draw.r0.w + wx;
	precise float t0 = draw.r0.y * y;
	wx = wx + t0;
	precise float t1 = draw.r0.x * x;
	wx = wx + t1;
	precise float wy = draw.r1.z * z;
	wy = draw.r1.w + wy;
	precise float t2 = draw.r1.y * y;
	wy = wy + t2;
	precise float t3 = draw.r1.x * x;
	wy = wy + t3;
	precise float wz = draw.r2.z * z;
	wz = draw.r2.w + wz;
	precise float t4 = draw.r2.y * y;
	wz = wz + t4;
	precise float t5 = draw.r2.x * x;
	wz = wz + t5;
	// Camara: s[0:15] = +0xc0, s16/s17 = +0x1c0.
	float s0 = C(0xc0), s1 = C(0xc4), s2 = C(0xc8), s3 = C(0xcc);
	float s4 = C(0xd0), s5 = C(0xd4), s6 = C(0xd8), s7 = C(0xdc);
	float s8 = C(0xe0), s9 = C(0xe4), s10 = C(0xe8), s11 = C(0xec);
	float s12 = C(0xf0), s13 = C(0xf4), s14 = C(0xf8), s15 = C(0xfc);
	float k0 = C(0x1c0), k1 = C(0x1c4);
	// X = ((s2*wz + s3) + s1*wy) + s0*wx ; W, Y, Z igual con s12..15, s4..7, s8..11
	precise float X = s2 * wz;
	X = X + s3;
	precise float u0 = s1 * wy;
	X = X + u0;
	precise float u1 = s0 * wx;
	X = X + u1;
	precise float W = s14 * wz;
	W = W + s15;
	precise float u2 = s13 * wy;
	W = W + u2;
	precise float u3 = s12 * wx;
	W = W + u3;
	precise float Y = s6 * wz;
	Y = Y + s7;
	precise float u4 = s5 * wy;
	Y = Y + u4;
	precise float u5 = s4 * wx;
	Y = Y + u5;
	precise float Z = s10 * wz;
	Z = Z + s11;
	precise float u6 = s9 * wy;
	Z = Z + u6;
	precise float u7 = s8 * wx;
	Z = Z + u7;
	// v_mac X, k0, W ; v_mac Y, k1, W
	precise float u8 = k0 * W;
	X = X + u8;
	precise float u9 = k1 * W;
	Y = Y + u9;
	gl_Position = vec4(X, Y, Z, W); // exp pos0 X, Y, Z, W
	precise float rx = wx - C(0x2d0);
	precise float ry = wy - C(0x2d4);
	precise float rz = wz - C(0x2d8);
	rel = vec3(RtzHalf(rx), RtzHalf(ry), RtzHalf(rz));
	uv  = vec2(RtzHalf(texcoord.x), RtzHalf(texcoord.y));
}
