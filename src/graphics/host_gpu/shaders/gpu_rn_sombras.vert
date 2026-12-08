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
	precise float wx, wy, wz;
	if (floatBitsToUint(draw.pad.x) == 1u) {
		// (12-08f) bdce6da36e0d4c87 (142 dwords, llvm-mc -mcpu=gfx1013 del volcado VS-ENTERO del log 20261208-081312-400):
		// instancia en el V# de lista[2]+0x30 (no +0x10), fila (s10 + instancia): +0 posicion (3 float), +16 cuaternion
		// (3 half, bits bajos de cada dword), +32 escala (3 half); el hilo del juego pasa los half ya en float (exacto):
		// r0 = posicion, r1 = cuaternion, r2 = escala. Mismas operaciones y orden que el VS (v_mul/v_mac/v_mad sin fusionar).
		precise float qa = draw.r1.x, qb = draw.r1.y, qc = draw.r1.z;
		precise float sx = draw.r2.x, sy = draw.r2.y, sz = draw.r2.z;
		precise float n = qa * qa;           // v_mul v15, v12, v12
		precise float m1 = qb * qb;          // v_mac v15, v13, v13
		n = m1 + n;
		precise float m2 = qc * qc;          // v_mac v15, v14, v14
		n = m2 + n;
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
		precise float p0 = a19 * (-Y);       // v_mac_e64 v24, v19, -v4
		a24 = p0 + a24;
		precise float a14 = 2.0 * Z;
		precise float a27 = a16 * a19;
		precise float p1 = a17 * (-Y);       // v_mac_e64 v21, v17, -v4
		a21 = p1 + a21;
		precise float p2 = a19 * Z;          // v_mac v22, v19, v12
		a22 = p2 + a22;
		precise float a25 = 1.0 + a24;
		precise float p3 = a13 * (-X);       // v_mac_e64 v23, v13, -v9
		a23 = p3 + a23;
		precise float a20 = a16 * a14;
		precise float b19 = a21 * sz;        // v_mul v19, v21, v11
		a22 = a22 * sy;                      // v_mul v22, v22, v10
		a25 = a25 * sz;                      // v_mul v25, v25, v11
		a23 = 1.0 + a23;
		precise float b16 = a16 * a17;       // v_mul v16, v16, v17
		precise float p4 = a14 * X;          // v_mac v26, v14, v9
		a26 = p4 + a26;
		precise float p5 = a18 * (-Z);       // v_mac_e64 v27, v18, -v12
		a27 = p5 + a27;
		precise float t0 = a25 * z;          // v_mad v18, v25, v2, v8
		wz = t0 + draw.r0.z;
		precise float b8 = Y * a15;          // v_mul v8, v4, v15
		precise float b17 = a23 * sy;        // v_mul v17, v23, v10
		precise float b11 = a26 * sz;        // v_mul v11, v26, v11
		precise float t1 = z * a22;          // v_mac v7, v2, v22
		wy = t1 + draw.r0.y;
		precise float t2 = y * b19;          // v_mac v18, v1, v19
		wz = t2 + wz;
		precise float p6 = a15 * (-X);       // v_mac_e64 v20, v15, -v9
		a20 = p6 + a20;
		precise float b15 = a27 * sx;        // v_mul v15, v27, v5
		precise float p7 = a13 * Y;          // v_mac v16, v13, v4
		b16 = p7 + b16;
		precise float p8 = a14 * (-Z);       // v_mac_e64 v8, v14, -v12
		b8 = p8 + b8;
		precise float t3 = b17 * y;          // v_mad v12, v17, v1, v7
		wy = t3 + wy;
		precise float b9 = a20 * sy;         // v_mul v9, v20, v10
		precise float t4 = b15 * z;          // v_mad v2, v15, v2, v6
		wx = t4 + draw.r0.x;
		precise float t5 = x * b11;          // v_mac v18, v0, v11
		wz = t5 + wz;
		precise float c11 = b16 * sx;        // v_mul v11, v16, v5
		b8 = 1.0 + b8;
		precise float t6 = x * b9;           // v_mac v12, v0, v9
		wy = t6 + wy;
		precise float c9 = b8 * sx;          // v_mul v9, v8, v5
		precise float t7 = y * c11;          // v_mac v2, v1, v11
		wx = t7 + wx;
		precise float t8 = c9 * x;           // v_mad v0, v9, v0, v2
		wx = t8 + wx;
	} else {
		wx = draw.r0.z * z;
		wx = draw.r0.w + wx;
		precise float t0 = draw.r0.y * y;
		wx = wx + t0;
		precise float t1 = draw.r0.x * x;
		wx = wx + t1;
		wy = draw.r1.z * z;
		wy = draw.r1.w + wy;
		precise float t2 = draw.r1.y * y;
		wy = wy + t2;
		precise float t3 = draw.r1.x * x;
		wy = wy + t3;
		wz = draw.r2.z * z;
		wz = draw.r2.w + wz;
		precise float t4 = draw.r2.y * y;
		wz = wz + t4;
		precise float t5 = draw.r2.x * x;
		wz = wz + t5;
	}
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
