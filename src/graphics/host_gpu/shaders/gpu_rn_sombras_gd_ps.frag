#version 450
// (12-12 F1b GPU-driven) gpu_rn_sombras_ps.frag con f0..f2 del registro del draw (indice plano del VS).
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
// (RENDER-NATIVO F2c, native/rn/rn-sombras.h; VS gpu_rn_sombras_uv.vert) Los PS de las sombras de Demon's Souls 01.007.000 que DESCARTAN, en uno,
// operacion por operacion (materials/!cookedshaders/version99/pbr/*/_ps5/*.csdr, llvm-mc -mcpu=gfx1013). Solo
// profundidad: `exp null ... done vm` (sin color); lo que el PS hace es matar pixeles. Tres pruebas, cada una con su bit
// en `flags` (el hilo del juego resuelve al grabar todo lo que el PS lee de sus tablas: render-nativo.h Describe):
//  1 FUNDIDO por distancia (8db9a746/f792fc4f por instancia, c490792e/a6f0b136 por objeto, y el bloque de fundido de
//    bb2e200a, 5595b3bc, b8807462, 8b353840; el mismo codigo):
//      w = camara+0x2d0.. + rel (v_add_f32) ; d = |w - centro| ((dx*dx + dy*dy) + dz*dz, v_mac sin fusionar; v_sqrt)
//      t = rcp(hi - lo) * (d - lo) ; uvf = s * uv + camara[0x300] * o (v_mul ; v_mad sin fusionar)
//      ruido = image_sample(T# camara+0xa00, S# lista[5]+0xb0, uvf).x ; v_cmp_gt ruido, t -> descarta
//  2 TRAMADO DE LOD (bb2e200a, 5595b3bc; sin interruptor):
//      e = |columna 0 de la instancia| (r0.x, r1.x, r2.x) ; ruido = image_sample(mismos T#/S#, (e*u)*2, (e*v)*2).x
//      v_cmp_ge ruido, umbral -> descarta (umbral = bufer de lista PS[2]+0x20, elemento de la instancia, dword camara[0x6ac])
//  2b (12-08f) SOLO TRAMADO DE LOD: 3d2033921df47dc2 (73) y 9697a2ad0e9761be (79), lo mismo que el bloque 2 sin fundido
//    (UV en attr0.y e instancia en attr1.x: con los VS 256bc396 / 801ac7ec, que exportan param0 = (instancia, UV)).
//  3b (12-08f) SOLO RECORTE ALFA (UV en attr0.x: con los VS 6eae0a36 / bdce6da3, param0 = UV): ead6f248 (44: T# [3]+0x40,
//    umbral [3]+0x10, ESTRICTO, bit 8), 1082e110 (+0xa0, +0x24), 81857665 (+0x90, +0x18), 1ee6d470 (+0x40, +0x14),
//    8e5cee2c (+0x50, +0x24) (49 dwords, v_cmp_ge); S# lista[5]+0x170.
//  3 RECORTE ALFA (b8807462: T# lista[3]+0x280, umbral [3]+0x54 ; 8b353840: T# [3]+0x140, umbral [3]+0x34; S# lista[5]+0x170):
//      a = image_sample(T#, S#, uv).x ; v_cmp_ge umbral, a -> descarta
//  4 (12-09h, sombras-puras) TRAMADO DE LOD + RECORTE ALFA COMBINADOS (18cd27fb87462cf1, 87 dwords; bit 16; con la UV de
//    attr0.y e instancia attr1.x: VS 256bc396 / 801ac7ec): a = image_sample(T# [3]+0x40, S# [5]+0x170, uv).x ;
//      n = ruido(e*u*2, e*v*2) ; v_cmp_lt n, umbral_lod ; v_cndmask a2 = vcc ? a : 0 ; v_cmp_ge umbral, a2 -> descarta
//    (4161e213be7a0cd2, 137: el recorte de b8807462 con T# [3]+0x2c0 y v_cmp_le a, 0.5*[3]+0x5c = v_cmp_ge 0.5*umbral, a:
//    el hilo del juego pasa el umbral ya multiplicado por 0.5, exacto)
// Las muestras van todas arriba (en el PS original el exec vuelve al de cuadricula entera antes de cada image_sample: las
// derivadas son las de los cuatro pixeles) y el descarte al final, como s_andn2 + exp ... vm.
layout(location = 0) in vec3 rel;
layout(location = 1) in vec2 uv;

layout(std140, set = 0, binding = 0) uniform Camera {
	vec4 c[114]; // (0x720 bytes)
} camera;
layout(set = 0, binding = 1) uniform sampler2D ruido; // (T# camara+0xa00, S# lista[5]+0xb0)
layout(set = 0, binding = 2) uniform sampler2D alfa;  // (recorte: su T# y S# lista[5]+0x170; sin recorte, el ruido)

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
layout(location = 2) flat in uint reg;
layout(push_constant) uniform Pc {
	uint64_t regs; // registros de esta lista (paso 144 B)
} pc;

float C(int byte_offset) {
	int i = byte_offset >> 2;
	return camera.c[i >> 2][i & 3];
}

void main() {
	Reg draw = Reg(pc.regs + uint64_t(reg) * 144ul);
	const uint flags = floatBitsToUint(draw.f2.z);
	bool mata = false;
	// (12-12 umbral-gpu) bit 32: el umbral del tramado de LOD (tabla b2 + 4*sel) se lee AQUI por direccion (pad.zw, del bufer
	// de la cache del emulador, el mismo que lee el PS traducido); bit 64: el bit 2 solo vale si !(umbral > 1), la decision
	// que antes hacia la CPU (PsParams).
	float umbral = draw.f1.w;
	if ((flags & 32u) != 0u) umbral = uintBitsToFloat(U32(packUint2x32(uvec2(floatBitsToUint(draw.pad.z), floatBitsToUint(draw.pad.w)))).v);
	const bool lod = (flags & 2u) != 0u && ((flags & 64u) == 0u || !(umbral > 1.0));
	// 1 fundido
	precise float wx = C(0x2d0) + rel.x;
	precise float wy = C(0x2d4) + rel.y;
	precise float wz = C(0x2d8) + rel.z;
	precise float o  = C(0x300) * draw.f1.z;
	precise float ux = draw.f1.y * uv.x;
	ux = ux + o;
	precise float uy = draw.f1.y * uv.y;
	uy = uy + o;
	const float n1 = texture(ruido, vec2(ux, uy)).x;
	// 2 LOD
	precise float lx = draw.f2.x * uv.x;
	lx = lx * 2.0;
	precise float ly = draw.f2.x * uv.y;
	ly = ly * 2.0;
	const float n2 = texture(ruido, vec2(lx, ly)).x;
	// 3 alfa
	const float a = texture(alfa, uv).x;
	if ((flags & 1u) != 0u) {
		precise float dx = wx - draw.f0.z;
		precise float dy = wy - draw.f0.w;
		precise float dz = wz - draw.f1.x;
		precise float d2 = dx * dx;
		precise float e1 = dy * dy;
		d2 = d2 + e1;
		precise float e2 = dz * dz;
		d2 = d2 + e2;
		precise float d  = sqrt(d2);
		precise float r  = 1.0 / (draw.f0.y - draw.f0.x);
		precise float dl = d - draw.f0.x;
		precise float t  = r * dl;
		mata = mata || n1 > t;
	}
	if (lod) mata = mata || n2 >= umbral;
	// (12-08f) bit 8: ead6f2482701774c compara ESTRICTO (v_cmp_gt umbral, a); los demas v_cmp_ge.
	if ((flags & 4u) != 0u) mata = mata || ((flags & 8u) != 0u ? draw.f2.y > a : draw.f2.y >= a);
	if ((flags & 16u) != 0u) {
		const float a2 = n2 < umbral ? a : 0.0;
		mata = mata || draw.f2.y >= a2;
	}
	if (mata) discard;
}
