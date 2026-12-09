#version 450
// GENERADO por tools/rn/vs2/gen.py (NO EDITAR A MANO). VS2 de las sombras: 62823ff67d74aee2 (917 dwords), traducido operacion por operacion
// desde el volcado VS-ENTERO del log 20261208-081312-400 (llvm-mc -mcpu=gfx1013) a rn_vs2_62823ff6.glsl.
// Recursos (rn-sombras.h, VS2): 0 camara de la cascada (0x720 B, la de gpu_rn_sombras_ps.frag), 1/2 los del PS (no aqui),
// 3 UBO por draw (44 dwords: datos escalares, filas de instancia, registros de flujo, s10), 4 bufer de mallas (palabras),
// 5.. texturas del VS. Sin atributos de vertice: el indice es gl_VertexIndex (indice del IB + vertice base) = v5.
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_spirv_intrinsics : require
// (como el emulador, spirvEmitterModule.cpp: SignedZeroInfNanPreserve 32)
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 32);

layout(location = 0) out vec3 rel; // (gpu_rn_sombras_ps.frag: solo lo usa el fundido, que con estos VS no va)
layout(location = 1) out vec2 uv;  // (param0: la UV a 16 bits hacia cero, interpolada en 32 como gpu_rn_sombras_uv.vert)

layout(std140, set = 0, binding = 0) uniform Camera {
	uvec4 c[114];
} camera;
layout(std140, set = 0, binding = 3) uniform Dr {
	uvec4 u[11];
} dr;
layout(std430, set = 0, binding = 4) readonly buffer Mesh {
	uint w[];
} mesh;
layout(set = 0, binding = 5) uniform sampler3D tx0;
layout(set = 0, binding = 6) uniform sampler3D tx1;
layout(set = 0, binding = 7) uniform sampler3D tx2;
layout(set = 0, binding = 8) uniform sampler2D tx3;

out gl_PerVertex {
	vec4 gl_Position;
};

uint camu(int off) {
	int i = off >> 2;
	return camera.c[i >> 2][i & 3];
}
uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint meshw(uint i) { return mesh.w[i]; }
vec4 tex0(vec3 c) { return textureLod(tx0, c, 0.0); }
vec4 tex1(vec3 c) { return textureLod(tx1, c, 0.0); }
vec4 tex2(vec3 c) { return textureLod(tx2, c, 0.0); }
vec4 tex3(vec2 c) { return textureLod(tx3, c, 0.0); }

#include "rn_vs2_comun.glsl"

void vs2_out(vec4 p, uint p0) {
	gl_Position = p;
	rel         = vec3(0.0);
	uv          = vec2(f16tof32(p0 & 0xffffu), f16tof32(p0 >> 16u));
}
void vs2_out4(vec4 p, uvec4 p0v, uvec4 p1v) { // (12-09k: solo la posicion; sin PS que lea sus params)
	gl_Position = p;
	rel         = vec3(0.0);
	uv          = vec2(0.0);
}

#include "rn_vs2_62823ff6.glsl"

void main() { vs2_main(uint(gl_VertexIndex)); }
