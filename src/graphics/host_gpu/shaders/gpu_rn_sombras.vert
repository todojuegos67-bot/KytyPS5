#version 450
// (RENDER-NATIVO F2a/F2b, native/rn/rn-sombras.h) Los VS de profundidad de las sombras de Demon's Souls 01.007.000
// recompilados operacion por operacion (log 20261203-095710-310: el 93 % de los draws indexados de las cascadas):
//   e4c165dcd83b4abc (93 dwords), 616745d3501f6db6 (95 dwords), 9c5f1fe2d67ef309 (75 dwords), sacados de
//   materials/!cookedshaders/version99/pbr/*/_ps5/bundledshaders_*.csdr (crudos, sin comprimir) y desensamblados con
//   llvm-mc -mcpu=gfx1013. Los tres calculan la MISMA posicion con el mismo orden de operaciones (los dos primeros ademas
//   exportan param0 con la UV para un PS de recorte; aqui no hay PS: solo profundidad).
// Entradas (s[8:9] = lista del draw):
//   lista[0] +0x10: V# de posicion (buffer_load_format_xyz, 32_32_32_FLOAT) -> location 0;
//   lista[1]: la camara de la cascada (0x720 B): s[0:15] = +0xc0, s16/s17 = +0x1c0 -> UBO;
//   lista[2] +0x10: V# del bufer de instancias; indice = (s10 & 0xffff) + instance_id; filas r0 (+0), r1 (+16), r2 (+32)
//   (buffer_load_dwordx4) -> push constants (las lee el hilo del juego al grabar).
// Cada v_mad/v_mac de GFX10 es multiplicacion redondeada y luego suma (no fusionadas): `precise`.
layout(location = 0) in vec3 position;

layout(std140, set = 0, binding = 0) uniform Camera {
	vec4 c[114]; // (0x720 bytes)
} camera;

layout(push_constant) uniform Draw {
	vec4 r0;
	vec4 r1;
	vec4 r2;
	vec4 pad;
} draw;

out gl_PerVertex {
	vec4 gl_Position;
};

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
}
