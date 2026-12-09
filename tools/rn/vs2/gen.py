# Genera, desde los volcados VS-ENTERO desensamblados (vs-<hash>.se), los shaders GLSL de la familia VS2 y la tabla C++:
#   src/graphics/host_gpu/shaders/rn_vs2_<h8>.glsl      (cuerpo por carril, comun a GLSL y a la prueba en C++)
#   src/graphics/host_gpu/shaders/gpu_rn_vs2_<h8>.vert  (recursos, salida y main)
#   src/native/rn/rn-vs2-tablas.h                       (lo que el hilo del juego lee por draw)
import sys, os, json, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tr import Tr

REPO = sys.argv[1]
SE = sys.argv[2]  # carpeta con vs-<hash>.se (llvm-mc --disassemble -mcpu=gfx1013 --show-encoding del volcado VS-ENTERO)
PROGS = [  # (hash, lo que exporta param0: 'uv' = pkrtz de la UV de lista[0]+0x40, comprobado a mano; None = solo posicion)
    ('62823ff67d74aee2', 'uv'),
    ('7e272ed27b8eb7f0', 'uv'),
    ('fd43f5833e2ec699', None),
    # (12-09k) del log 20261209-130829-348 (lineas "VS codigo" de sombras-puras): desplazamiento como fd43f583 y viento con
    # texturas 3D (01e5b430 / 51962496: exportan 4 componentes -rel, UV, instancia-: 'm', p0v / p1v)
    ('4e6c93aca34d7bbf', None),
    ('01e5b430ffd4ec1d', 'm'),
    ('51962496351ceb3e', 'm'),
]

SH = os.path.join(REPO, 'src/graphics/host_gpu/shaders')
tabs = []
for h, lay in PROGS:
    # (los bytes del programa, de las codificaciones del desensamblado: el FNV-1a tiene que dar el hash del log)
    import re as _re
    b = bytes(int(x, 16) for line in open(os.path.join(SE, 'vs-%s.se' % h))
              for m in [_re.search(r'; encoding: \[(.*)\]', line)] if m for x in m.group(1).split(','))
    ws = struct.unpack('<%dI' % (len(b) // 4), b)
    dw = ws.index(0xbf810000) + 1
    hh = 0xcbf29ce484222325
    for x in b[:4 * dw]:
        hh = ((hh ^ x) * 0x100000001b3) & ((1 << 64) - 1)
    assert '%016x' % hh == h, 'FNV %016x != %s' % (hh, h)
    t = Tr(os.path.join(SE, 'vs-%s.se' % h), h)
    body = t.emit()
    T = t.table()
    T['dw'] = dw
    T['lay'] = lay
    has_p0 = any(x.op == 'exp' and x.ops[0].startswith('param0') for x in t.ins)
    assert lay == 'm' or (lay is not None) == has_p0
    h8 = h[:8]
    open(os.path.join(SH, 'rn_vs2_%s.glsl' % h8), 'w').write(body)
    texd = '\n'.join('layout(set = 0, binding = %d) uniform sampler%dD tx%d;' % (5 + k, tk[4], k) for k, tk in enumerate(T['tex']))
    texf = '\n'.join('vec4 tex%d(vec%d c) { return textureLod(tx%d, c, 0.0); }' % (k, tk[4], k) for k, tk in enumerate(T['tex']))
    wrap = '''#version 450
// GENERADO por tools/rn/vs2/gen.py (NO EDITAR A MANO). VS2 de las sombras: %s (%d dwords), traducido operacion por operacion
// desde el volcado VS-ENTERO del log 20261208-081312-400 (llvm-mc -mcpu=gfx1013) a rn_vs2_%s.glsl.
// Recursos (rn-sombras.h, VS2): 0 camara de la cascada (0x720 B, la de gpu_rn_sombras_ps.frag), 1/2 los del PS (no aqui),
// 3 UBO por draw (%d dwords: datos escalares, filas de instancia, registros de flujo, s10), 4 bufer de mallas (palabras),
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
	uvec4 u[%d];
} dr;
layout(std430, set = 0, binding = 4) readonly buffer Mesh {
	uint w[];
} mesh;
%s

out gl_PerVertex {
	vec4 gl_Position;
};

uint camu(int off) {
	int i = off >> 2;
	return camera.c[i >> 2][i & 3];
}
uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint meshw(uint i) { return mesh.w[i]; }
%s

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

#include "rn_vs2_%s.glsl"

void main() { vs2_main(uint(gl_VertexIndex)); }
''' % (h, dw, h8, T['ubo_dw'], T['ubo_dw'] // 4, texd, texf, h8)
    open(os.path.join(SH, 'gpu_rn_vs2_%s.vert' % h8), 'w').write(wrap)
    # (12-09k) sombras-puras: sin bufer de mallas comun; cada flujo en su SSBO (VkBuffer de MallasPuras), enlaces 4.. por
    # orden de la tabla; rn_vs2_comun.glsl deja en vs2_flujo el registro del flujo (VS2_FLUJOS). Solo la posicion.
    recs = [v['ubo'] for v in T['vs'] if v['kind'] != 'row']
    # (texturas del VS detras de los SSBO: 4 + MaxV(8) = 12..; sombras-puras aun no las liga -3D-, solo tienen que compilar)
    texdp = '\n'.join('layout(set = 0, binding = %d) uniform sampler%dD tx%d;' % (12 + k, tk[4], k) for k, tk in enumerate(T['tex']))
    ssbos = '\n'.join('layout(std430, set = 0, binding = %d) readonly buffer F%d {\n\tuint w[];\n} f%d;' % (4 + k, k, k) for k in range(len(recs)))
    sw = '\n'.join('\tif (vs2_flujo == %d) return f%d.w[i];' % (r, k) for k, r in enumerate(recs))
    wp = '''#version 450
// GENERADO por tools/rn/vs2/gen.py (NO EDITAR A MANO). VS2 de sombras-puras: %s (%d dwords), el mismo cuerpo que
// gpu_rn_vs2_%s.vert (rn_vs2_%s.glsl, traducido operacion por operacion con llvm-mc -mcpu=gfx1013); recursos: 0 camara de
// la cascada (0x720 B), 3 UBO por draw (%d dwords), 4.. un SSBO por flujo (su VkBuffer de MallasPuras; desplazamiento en
// bytes en el registro del flujo). Solo profundidad (PS nulo o fundido apagado): sin salidas al PS.
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_spirv_intrinsics : require
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 32);
#define VS2_FLUJOS 1

layout(std140, set = 0, binding = 0) uniform Camera {
	uvec4 c[114];
} camera;
layout(std140, set = 0, binding = 3) uniform Dr {
	uvec4 u[%d];
} dr;
%s
%s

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
%s
	return 0u;
}
%s

#include "rn_vs2_comun.glsl"

void vs2_out(vec4 p, uint p0) { gl_Position = p; }
void vs2_out4(vec4 p, uvec4 p0v, uvec4 p1v) { gl_Position = p; }

#include "rn_vs2_%s.glsl"

void main() { vs2_main(uint(gl_VertexIndex)); }
''' % (h, dw, h8, h8, T['ubo_dw'], T['ubo_dw'] // 4, ssbos, texdp, sw, texf, h8)
    if h not in ('62823ff67d74aee2', '7e272ed27b8eb7f0'):  # (los de vegetacion 2D/3D del hibrido: no en sombras-puras)
        open(os.path.join(SH, 'gpu_rn_vs2p_%s.vert' % h8), 'w').write(wp)
    tabs.append(T)

# ---- tabla C++
L = []
w = L.append
w('#pragma once')
w('// GENERADO por tools/rn/vs2/gen.py (NO EDITAR A MANO): lo que el hilo del juego tiene que leer por draw para cada VS2.')
w('// Ver native/rn/rn-vs2.h (Ptr / Dato / Vsh / Tsh / Prog).')
w('namespace RnVs2 {')
for T in tabs:
    h8 = T['name'][:8]
    w('// %s (%d dwords)' % (T['name'], T['dw']))
    w('inline constexpr Ptr kP_%s[] = {%s};' % (h8, ', '.join('{%d, 0x%x}' % (p[0], p[1]) for p in T['ptrs']) or '{0, 0}'))
    w('inline constexpr Dato kD_%s[] = {%s};' % (h8, ', '.join('{%d, 0x%x, %d}' % tuple(d) for d in T['data']) or '{0, 0, 0}'))
    w('inline constexpr Vsh kV_%s[] = {%s};' % (h8, ', '.join('{%d, 0x%x, %d, %d, %d, %d, %d}' % (
        v['ptr'], v['off'], 1 if v['kind'] == 'row' else 0, 1 if v['mode'] == 'w0' else 0, v['ubo'], v['rowbytes'] if v['kind'] == 'row' else v['maxb'],
        1 if v['kind'] != 'row' and v['fmt'] else 0)
        for v in T['vs'])))
    w('inline constexpr Tsh kT_%s[] = {%s};' % (h8, ', '.join('{%d, 0x%x, %d, 0x%x, %d}' % tuple(t) for t in T['tex']) or '{0, 0, 0, 0, 0}'))
w('inline constexpr Prog kProgs[] = {')
for k, T in enumerate(tabs):
    h8 = T['name'][:8]
    w('    {0x%sull, %d, %d, kP_%s, %d, kD_%s, %d, kV_%s, %d, kT_%s, %d, %d, %d, %d},' % (
        T['name'], T['dw'], 1 if T['lay'] == 'uv' else 0, h8, len(T['ptrs']), h8, len(T['data']), h8, len(T['vs']), h8, len(T['tex']),
        T['ubo_dw'], T['ubo_s10'], T['cam_ptr'] if T['cam_ptr'] >= 0 else 0xff))
w('};')
w('inline constexpr uint32_t ProgsN = %d;' % len(tabs))
w('} // namespace RnVs2')
open(os.path.join(REPO, 'src/native/rn/rn-vs2-tablas.h'), 'w').write('\n'.join(L) + '\n')
json.dump(tabs, open(os.path.join(SE, 'tablas.json'), 'w'), indent=1)
print('ok', [(T['name'], T['ubo_dw'], len(T['vs']), len(T['tex'])) for T in tabs])
