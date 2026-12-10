#version 450
// GENERADO por tools/rn/escena/gen.py (NO EDITAR A MANO) desde el codigo volcado por KYTY_ESCENA_PURA=1 (log 20261209-111926-104.out.log,20261209-113849-693.out.log,20261209-124112-177.out.log,20261209-130829-348.out.log,20261209-132025-404.out.log,20261209-202452-679.out.log,20261209-204827-290.out.log,20261209-220012-713.out.log,20261209-223126-014.out.log,20261210-012219-459.out.log,20261210-015554-218.out.log,20261210-020700-042.out.log,20261210-025755-668.out.log,20261210-044324-770.out.log,20261210-054430-611.out.log,20261210-062234-521.out.log,20261210-065741-709.out.log),
// desensamblado con llvm-mc --mcpu=gfx1013 y traducido operacion por operacion (tools/rn/escena/tre.py).
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_spirv_intrinsics : require
#extension GL_KHR_shader_subgroup_vote : require
#extension GL_KHR_shader_subgroup_ballot : require

// (como el emulador, spirvEmitterModule.cpp: SignedZeroInfNanPreserve 32)
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 32);
// VS d92243f496d8876c (575 dwords). Recursos (rn-escena-pura.cpp): 0 UBO por draw (96 dwords: datos escalares, fila de la instancia,
// registros de los flujos, s10), 2.. flujos de vertices (VkBuffer de MallasPuras, palabras). Sin atributos de vertice: v5 =
// gl_VertexIndex (indice del IB), v8 = 0 (una instancia), s10 = 0.
layout(location = 0) out vec4 o_p0;
layout(location = 1) out vec4 o_p1;
layout(location = 2) out vec4 o_p2;
layout(location = 3) out vec4 o_p3;
layout(std140, set = 0, binding = 0) uniform Dr {
	uvec4 u[24];
} dr;
layout(std430, set = 0, binding = 2) readonly buffer M0 { uint w[]; } m0;
layout(std430, set = 0, binding = 3) readonly buffer M1 { uint w[]; } m1;
layout(std430, set = 0, binding = 4) readonly buffer M2 { uint w[]; } m2;
layout(std430, set = 0, binding = 5) readonly buffer M3 { uint w[]; } m3;
layout(std430, set = 0, binding = 6) readonly buffer M4 { uint w[]; } m4;
layout(std430, set = 0, binding = 7) readonly buffer M5 { uint w[]; } m5;
layout(std430, set = 0, binding = 8) readonly buffer M6 { uint w[]; } m6;
layout(std430, set = 0, binding = 9) readonly buffer M7 { uint w[]; } m7;
// (12-10 pos) SIN 'invariant': el emulador declara gl_PerVertex solo con BuiltIn Position (spirvEmitterModule.cpp
// PerVertexType, sin Invariant); el prepaso de profundidad (DepthPrePass, emulador) se compila asi y la prueba EQUAL
// del G-buffer exige el mismo codigo de posicion.
out gl_PerVertex {
	vec4 gl_Position;
};
uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint g_ms = 0u;
uint meshw(uint i) { if (g_ms == 0u) return m0.w[i]; if (g_ms == 1u) return m1.w[i]; if (g_ms == 2u) return m2.w[i]; if (g_ms == 3u) return m3.w[i]; if (g_ms == 4u) return m4.w[i]; if (g_ms == 5u) return m5.w[i]; if (g_ms == 6u) return m6.w[i]; if (g_ms == 7u) return m7.w[i]; return 0u; }
vec4  pos = vec4(0.0, 0.0, 0.0, 1.0);
uvec4 par[4];
#include "rn_vs2_comun.glsl"
#include "escena_comun.glsl"
#include "escena_vs_d92243f4.glsl"
void main() {
	esc_main();
	gl_Position = pos;
	o_p0 = uintBitsToFloat(par[0]);
	o_p1 = uintBitsToFloat(par[1]);
	o_p2 = uintBitsToFloat(par[2]);
	o_p3 = uintBitsToFloat(par[3]);
}
