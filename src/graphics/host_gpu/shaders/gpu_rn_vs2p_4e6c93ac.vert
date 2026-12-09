#version 450
// GENERADO por tools/rn/vs2/gen.py (NO EDITAR A MANO). VS2 de sombras-puras: 4e6c93aca34d7bbf (231 dwords), el mismo cuerpo que
// gpu_rn_vs2_4e6c93ac.vert (rn_vs2_4e6c93ac.glsl, traducido operacion por operacion con llvm-mc -mcpu=gfx1013); recursos: 0 camara de
// la cascada (0x720 B), 3 UBO por draw (36 dwords), 4.. un SSBO por flujo (su VkBuffer de MallasPuras; desplazamiento en
// bytes en el registro del flujo). Solo profundidad (PS nulo o fundido apagado): sin salidas al PS.
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_spirv_intrinsics : require
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 32);
#define VS2_FLUJOS 1

layout(std140, set = 0, binding = 0) uniform Camera {
	uvec4 c[114];
} camera;
layout(std140, set = 0, binding = 3) uniform Dr {
	uvec4 u[9];
} dr;
layout(std430, set = 0, binding = 4) readonly buffer F0 {
	uint w[];
} f0;
layout(std430, set = 0, binding = 5) readonly buffer F1 {
	uint w[];
} f1;
layout(std430, set = 0, binding = 6) readonly buffer F2 {
	uint w[];
} f2;
layout(std430, set = 0, binding = 7) readonly buffer F3 {
	uint w[];
} f3;


out gl_PerVertex {
	vec4 gl_Position;
};

int vs2_flujo = 0;
uint camu(int off) {
	int i = off >> 2;
	return camera.c[i >> 2][i & 3];
}
uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint meshw(uint i) {
	if (vs2_flujo == 16) return f0.w[i];
	if (vs2_flujo == 20) return f1.w[i];
	if (vs2_flujo == 24) return f2.w[i];
	if (vs2_flujo == 28) return f3.w[i];
	return 0u;
}


#include "rn_vs2_comun.glsl"

void vs2_out(vec4 p, uint p0) { gl_Position = p; }
void vs2_out4(vec4 p, uvec4 p0v, uvec4 p1v) { gl_Position = p; }

#include "rn_vs2_4e6c93ac.glsl"

void main() { vs2_main(uint(gl_VertexIndex)); }
