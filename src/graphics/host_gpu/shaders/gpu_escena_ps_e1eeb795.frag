#version 450
// GENERADO por tools/rn/escena/gen.py (NO EDITAR A MANO) desde el codigo volcado por KYTY_ESCENA_PURA=1 (log 20261209-111926-104.out.log,20261209-113849-693.out.log,20261209-124112-177.out.log,20261209-130829-348.out.log,20261209-132025-404.out.log,20261209-202452-679.out.log,20261209-204827-290.out.log,20261209-220012-713.out.log,20261209-223126-014.out.log,20261210-012219-459.out.log,20261210-015554-218.out.log,20261210-020700-042.out.log,20261210-025755-668.out.log,20261210-044324-770.out.log,20261210-054430-611.out.log,20261210-062234-521.out.log,20261210-065741-709.out.log),
// desensamblado con llvm-mc --mcpu=gfx1013 y traducido operacion por operacion (tools/rn/escena/tre.py).
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_spirv_intrinsics : require
#extension GL_KHR_shader_subgroup_vote : require
#extension GL_KHR_shader_subgroup_ballot : require
#extension GL_EXT_fragment_shader_barycentric : require
// (como el emulador, spirvEmitterModule.cpp: SignedZeroInfNanPreserve 32)
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 32);
// PS e1eeb7950eabbc83 (972 dwords). Recursos: 1 UBO por draw (84 dwords), 26.. flujos (SSBO), 10.. texturas (T#/S# del juego -> VkImageView + VkSampler).
// Entradas: param0..2 del VS por vertice (pervertexEXT), enlace attr -> param {"0": 0, "1": 1, "2": 1, "3": 2}. Salidas: MRT0..3 R32_UINT, MRT4 RG16F,
// MRT5 RGBA16F (exp compr: medias f16 empaquetadas; registros CB_COLORn_INFO del log).
layout(location = 0) in vec4 s_p0;
layout(location = 1) pervertexEXT in vec4 i_p1[3];
layout(location = 2) pervertexEXT in vec4 i_p2[3];
layout(std140, set = 0, binding = 1) uniform Dp {
	uvec4 u[21];
} dr;
layout(set = 0, binding = 10) uniform sampler2D tx0;
layout(set = 0, binding = 11) uniform sampler2D tx1;
layout(set = 0, binding = 12) uniform sampler2D tx2;
layout(set = 0, binding = 13) uniform sampler2D tx3;
layout(set = 0, binding = 14) uniform sampler2D tx4;
layout(set = 0, binding = 15) uniform sampler2D tx5;
layout(set = 0, binding = 16) uniform sampler2D tx6;
layout(set = 0, binding = 17) uniform sampler2D tx7;
layout(set = 0, binding = 18) uniform sampler2D tx8;
layout(set = 0, binding = 19) uniform sampler2D tx9;
layout(set = 0, binding = 20) uniform sampler2D tx10;
layout(set = 0, binding = 21) uniform sampler2D tx11;
layout(set = 0, binding = 22) uniform sampler2D tx12;
layout(set = 0, binding = 23) uniform sampler2D tx13;
layout(set = 0, binding = 24) uniform sampler2D tx14;
layout(location = 0) out uint o0;
layout(location = 1) out uint o1;
layout(location = 2) out uint o2;
layout(location = 3) out uint o3;
layout(location = 4) out vec2 o4;
layout(location = 5) out vec4 o5;

uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint g_ms = 0u;
uint meshw(uint i) {  return 0u; }
uvec4 mrt0, mrt1, mrt2, mrt3, mrt4, mrt5;
vec4  pos;
uvec4 par[4];
#include "rn_vs2_comun.glsl"
#include "escena_comun.glsl"
float aval(int a, int v, int c) {
	if (a == 1) return i_p1[v][c];
	if (a == 2) return i_p1[v][c];
	if (a == 3) return i_p2[v][c];
	return 0.0;
}
float asmooth(int a, int c) {
	if (a == 0) return s_p0[c];
	return 0.0;
}
bool apv(int a) { return a == 1 || a == 2 || a == 3; }
bool acustom(int a) { return a == 1 || a == 3; }
bool aflat(int a) { return a == 2; }
// v_interp_mov: p10 (0) -> vertice 1, p20 (1) -> vertice 2, p0 (2) -> vertice 0; restando el vertice 0 si no es custom
uint imov(int a, int c, int mode) {
	int   vx = (mode + 1) % 3;
	float x  = aval(a, vx, c);
	if (!acustom(a) && mode < 2) { precise float d = x - aval(a, 0, c); x = d; }
	return U(x);
}
// v_interp_p2: plano = vertice 0; si no (v0 * b0 + v1 * b1) + v2 * b2 (EmitAttribute)
uint iattr(int a, int c) {
	if (!apv(a)) return U(asmooth(a, c)); // (entrada interpolada normal, como el emulador)
	if (aflat(a)) return U(aval(a, 0, c));
	float s0 = aval(a, 0, c) * gl_BaryCoordEXT.x;
	float s1 = aval(a, 1, c) * gl_BaryCoordEXT.y;
	float s01 = s0 + s1;
	float s2 = aval(a, 2, c) * gl_BaryCoordEXT.z;
	float r = s01 + s2;
	return U(r);
}
#include "escena_ps_e1eeb795.glsl"
void main() {
	esc_main();
	o0 = mrt0.x;
	o1 = mrt1.x;
	o2 = mrt2.x;
	o3 = mrt3.x;
	o4 = unpackHalf2x16(mrt4.x);
	o5 = vec4(unpackHalf2x16(mrt5.x), unpackHalf2x16(mrt5.y));
}
