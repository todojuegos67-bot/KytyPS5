# (escena-pura =2) Genera, desde el codigo de los VS/PS del G-buffer que vuelca KYTY_ESCENA_PURA=1 ("[escena-pura] VS/PS
# codigo"), los shaders GLSL propios y la tabla C++ que el hilo del juego usa por draw:
#   src/graphics/host_gpu/shaders/escena_<vs|ps>_<h8>.glsl  cuerpo por carril (tre.py)
#   src/graphics/host_gpu/shaders/gpu_escena_vs_<h8>.vert / gpu_escena_ps_<h8>.frag  recursos, entradas/salidas y main
#   src/native/rn/rn-escena-pura-tablas.h  punteros, datos, V#, T#/S# de cada programa y los pares admitidos
# Uso: python3 gen.py <repo> <log .out.log> [carpeta de trabajo]
#
# Enlace PS <- VS (SPI_PS_INPUT_CNTL, deducido del codigo de TODOS los pares de la lista 5 del log 20261209-113849-693):
#   attr0 = param0 (xyz f32: v_interp_p1/p2, interpolado), attr1 = param1 (z/w y a veces y: medias f16 empaquetadas que el
#   PS interpola a mano con v_interp_mov p0/p10/p20 + v_fma_mix: atributo "custom", crudo), attr2 = param1 (x/y planos: solo
#   p0; x = indice de fila (s10 + instancia) en los VS que lo exportan), attr3 = param2 (medias f16, custom).
import sys, os, re, struct, subprocess, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tre import TrE

REPO = sys.argv[1]
LOGS = sys.argv[2].split(',')  # (uno o varios logs separados por comas: codigo y semanticas unidos, draws sumados)
LOG = ','.join(os.path.basename(x) for x in LOGS)
WORK = sys.argv[3] if len(sys.argv) > 3 else '/tmp/escena-se'
ENLACE = {0: 0, 1: 1, 2: 1, 3: 2}
MAX_PARES = int(os.environ.get("MAX_PARES", "1000"))  # (12-10m: todos los que se traducen)
os.makedirs(WORK, exist_ok=True)
SH = os.path.join(REPO, 'src/graphics/host_gpu/shaders')

# ---- codigo y pares del log
cod = {}
sem = {}  # (stage, h) -> (entradas, salidas): semanticas del sce::Agc::Shader (rn-escena-pura.cpp Semanticas)
pares = []
_suma = {}
for _log in LOGS:
    _ult = []
    _ult6 = []
    for line in open(_log, errors='replace'):
        m = re.search(r'\[escena-pura\] (VS|PS) semanticas ([0-9a-f]{16}) entradas \d+:([0-9a-f ]*)\| salidas \d+:([0-9a-f ]*)', line)
        if m:
            sem[(m.group(1).lower(), m.group(2))] = ([int(x, 16) for x in m.group(3).split()], [int(x, 16) for x in m.group(4).split()])
        m = re.search(r'\[escena-pura\] (VS|PS) codigo ([0-9a-f]{16}) \((\d+) dwords\): ([0-9a-f ]*)$', line.rstrip('\r\n'))
        if m:
            cod[(m.group(1).lower(), m.group(2))] = [int(x, 16) for x in m.group(4).split()]
        m = re.search(r'\[escena-pura\] pares VS/PS de los CANDIDATOS.*?:\s+(.*) \| fuera', line)
        if m:
            _ult = [(a, b, int(bits, 16), int(n)) for a, b, bits, n in re.findall(r'([0-9a-f]{16})/([0-9a-f]{16})\(b([0-9a-f]+)\)=(\d+)', m.group(1))]
        # (lista 6: todas sus entradas, n = total; [e/p/a/t] = estatica/piel/animada/teselado; el DIBUJO decide por entrada)
        m = re.search(r'\[escena-pura\] pares VS/PS de la LISTA 6.*?\]\):\s+(.*) \| fuera', line)
        if m:
            _ult6 = [(a, b, int(bits, 16), int(n)) for a, b, bits, n in re.findall(r'([0-9a-f]{16})/([0-9a-f]{16})\(b([0-9a-f]+)\)=(\d+)', m.group(1))]
    for a, b, bits, n in _ult + _ult6:  # (la ultima linea de cada log es la acumulada de su partida)
        k = (a, b, bits)
        _suma[k] = _suma.get(k, 0) + n
pares = sorted([(a, b, bits, n) for (a, b, bits), n in _suma.items()], key=lambda x: -x[3])
assert pares, 'sin pares en el log'


def fnv(ws):
    h = 0xcbf29ce484222325
    for w in ws:
        for b in range(4):
            h = ((h ^ ((w >> (8 * b)) & 0xff)) * 0x100000001b3) & ((1 << 64) - 1)
    return h


def se(stage, h):
    ws = cod[(stage, h)]
    assert '%016x' % fnv(ws) == h, 'FNV %s' % h
    p = os.path.join(WORK, '%s_%s.se' % (stage, h))
    if not os.path.exists(p):
        txt = ' '.join('0x%02x' % ((w >> (8 * b)) & 0xff) for w in ws for b in range(4))
        out = subprocess.run(['llvm-mc', '--triple=amdgcn', '--mcpu=gfx1013', '-mattr=+wavefrontsize64', '-disassemble', '-show-encoding'],
                             input=txt, capture_output=True, text=True).stdout
        open(p, 'w').write(out)
    return p, len(ws)


# ---- traduccion
progs = {}  # (stage, h) -> dict(t=TrE, body, dw, ...)
def traducir(stage, h, row_attr=()):
    k = (stage, h, tuple(row_attr))
    if k in progs: return progs[k]
    p, dw = se(stage, h)
    try:
        t = TrE(p, h, stage, row_attr=row_attr)
        body = t.emit('esc_main')
        progs[k] = dict(t=t, body=body, dw=dw, err=None)
    except Exception as e:
        progs[k] = dict(t=None, body=None, dw=dw, err=str(e)[:160])
    return progs[k]


def enlace(vs, ps):
    # AgcCreateInterpolantMapping (src/local/static-seeds.cpp InterpolantMapping): la entrada i del PS (attr i) lee el
    # parametro ((salida del VS con la misma semantica, byte bajo) >> 8) & 0x1f. Sin semanticas en el log: ENLACE.
    if ('vs', vs) not in sem or ('ps', ps) not in sem: return dict(ENLACE)
    e = {}
    for i, pw in enumerate(sem[('ps', ps)][0]):
        for vw in sem[('vs', vs)][1]:
            if (vw & 0xff) == (pw & 0xff):
                e[i] = (vw >> 8) & 0x1f
                break
    return e


enl_ps = {}
admit = []
rech = []
for vs, ps, bits, n in pares:
    ENL = enlace(vs, ps)
    if (('vs', vs) not in cod) or (('ps', ps) not in cod):
        rech.append((vs, ps, n, 'sin codigo en el log')); continue
    V = traducir('vs', vs)
    if V['err']:
        rech.append((vs, ps, n, 'VS: ' + V['err'])); continue
    tv = V['t']
    row = [(p, c, m) for (p, c, m) in tv.row_exports]
    ra = [(a, c) for a, P in ENL.items() for (p, c, m) in row if P == p and a == 2]
    P = traducir('ps', ps, ra)
    if P['err']:
        rech.append((vs, ps, n, 'PS: ' + P['err'])); continue
    tp = P['t']
    # el PS solo puede leer componentes que el VS exporta (por el enlace)
    vexp = {}
    for x in tv.ins:
        if x.op == 'exp' and x.ops[0].split()[0].startswith('param'):
            pi = int(x.ops[0].split()[0][5:])
            srcs = [x.ops[0].split()[1]] + x.ops[1:]
            vexp[pi] = [q != 'off' for q in srcs[:4]]
    bad = None
    for a, cs in tp.attr_use.items():
        if a not in ENL: bad = 'attr%d sin enlace' % a; break
        pp = ENL[a]
        for c in cs:
            if pp not in vexp or not vexp[pp][c]: bad = 'attr%d.%d no exportado por el VS' % (a, c)
    # PS con lectura de fila: el VS tiene que exportar el indice de fila en param1.x
    if any(v['kind'] == 'row' for v in tp.vs) and not ra: bad = 'fila sin indice del VS'
    if set(tp.mrts) - set(range(6)): bad = 'MRT fuera de 0..5'
    # (12-10m) VS hasta 8 flujos (enlaces 2..9, rn-escena-pura.cpp kMaxFlujos); PS hasta 6 (26..31): 2 + 8 + 16 + 6 = 32
    # descriptores empujados (maxPushDescriptors minimo). Texturas en el VS: sin enlace (al juego).
    if len(tp.tex) > 16: bad = bad or 'recursos: %d texturas en el PS' % len(tp.tex)
    if len(tv.streams) > 8: bad = bad or 'recursos: %d flujos en el VS' % len(tv.streams)
    if len(tp.streams) > 6: bad = bad or 'recursos: %d flujos en el PS' % len(tp.streams)
    if tv.tex: bad = bad or 'recursos: texturas en el VS (%s)' % ','.join('%dD' % t[4] for t in tv.tex)
    if not tp.entradas_v() <= {0, 1, 2, 3, 4}: bad = bad or 'entradas del PS %r' % sorted(tp.entradas_v())
    # entradas del PS: solo baricentricas (v0/v1) y FragCoord x/y (v2/v3)
    usados_ps = {a: ENL[a] for a in tp.attr_use if a in ENL}
    if not bad and ps in enl_ps and enl_ps[ps] != usados_ps: bad = 'el mismo PS con otro enlace %r / %r' % (enl_ps[ps], usados_ps)
    if bad:
        rech.append((vs, ps, n, bad)); continue
    enl_ps[ps] = usados_ps
    admit.append((vs, ps, bits, n, V, P, ra))
    if len(admit) >= MAX_PARES: break

print('admitidos %d, rechazados %d' % (len(admit), len(rech)))
for r in rech: print('  rechazado %s/%s (%d): %s' % r)

# ---- escritura de shaders
cabecera = '''#version 450
// GENERADO por tools/rn/escena/gen.py (NO EDITAR A MANO) desde el codigo volcado por KYTY_ESCENA_PURA=1 (log %s),
// desensamblado con llvm-mc --mcpu=gfx1013 y traducido operacion por operacion (tools/rn/escena/tre.py).
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_spirv_intrinsics : require
#extension GL_KHR_shader_subgroup_vote : require
#extension GL_KHR_shader_subgroup_ballot : require
%s
// (como el emulador, spirvEmitterModule.cpp: SignedZeroInfNanPreserve 32)
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 32);
'''
hechos = set()
for vs, ps, bits, n, V, P, ra in admit:
    tv, tp = V['t'], P['t']
    if ('vs', vs) not in hechos:
        hechos.add(('vs', vs))
        open(os.path.join(SH, 'escena_vs_%s.glsl' % vs[:8]), 'w').write(V['body'])
        outs = '\n'.join('layout(location = %d) out vec4 o_p%d;' % (p, p) for p in sorted(tv.params))
        ss = '\n'.join('layout(std430, set = 0, binding = %d) readonly buffer M%d { uint w[]; } m%d;' % (2 + k, k, k) for k in range(len(tv.streams)))
        mw = ' '.join('if (g_ms == %du) return m%d.w[i];' % (k, k) for k in range(len(tv.streams)))
        src = cabecera % (LOG, '') + '''// VS %s (%d dwords). Recursos (rn-escena-pura.cpp): 0 UBO por draw (%d dwords: datos escalares, fila de la instancia,
// registros de los flujos, s10), 2.. flujos de vertices (VkBuffer de MallasPuras, palabras). Sin atributos de vertice: v5 =
// gl_VertexIndex (indice del IB), v8 = 0 (una instancia), s10 = 0.
%s
layout(std140, set = 0, binding = 0) uniform Dr {
	uvec4 u[%d];
} dr;
%s
// (12-10 pos) SIN 'invariant': el emulador declara gl_PerVertex solo con BuiltIn Position (spirvEmitterModule.cpp
// PerVertexType, sin Invariant); el prepaso de profundidad (DepthPrePass, emulador) se compila asi y la prueba EQUAL
// del G-buffer exige el mismo codigo de posicion.
out gl_PerVertex {
	vec4 gl_Position;
};
uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint g_ms = 0u;
uint meshw(uint i) { %s return 0u; }
vec4  pos = vec4(0.0, 0.0, 0.0, 1.0);
uvec4 par[4];
#include "rn_vs2_comun.glsl"
#include "escena_comun.glsl"
#include "escena_vs_%s.glsl"
void main() {
	esc_main();
	gl_Position = pos;
%s
}
''' % (vs, V['dw'], tv.ubo_dw, outs, tv.ubo_dw // 4, ss, mw, vs[:8], '\n'.join('\to_p%d = uintBitsToFloat(par[%d]);' % (p, p) for p in sorted(tv.params)))
        open(os.path.join(SH, 'gpu_escena_vs_%s.vert' % vs[:8]), 'w').write(src)
    if ('ps', ps) not in hechos:
        hechos.add(('ps', ps))
        open(os.path.join(SH, 'escena_ps_%s.glsl' % ps[:8]), 'w').write(P['body'])
        EP = enl_ps[ps]
        usados = sorted(set(EP[a] for a in tp.attr_use))
        # (como ShaderInfoCollection.cpp del emulador: un parametro va por vertice si algun atributo suyo se lee con
        # v_interp_mov; si solo con v_interp_p2, es una entrada interpolada normal)
        pv = sorted(set(EP[a] for a, cs in tp.attr_use.items() if any(m in ('p0', 'p10', 'p20') for ms in cs.values() for m in ms)))
        ins = '\n'.join(('layout(location = %d) pervertexEXT in vec4 i_p%d[3];' % (p, p)) if p in pv else
                        ('layout(location = %d) in vec4 s_p%d;' % (p, p)) for p in usados)
        tex = '\n'.join('layout(set = 0, binding = %d) uniform sampler%dD tx%d;' % (10 + k, t[4], k) for k, t in enumerate(tp.tex))
        # atributos: custom (leidos con p10/p20), planos (solo p0)
        custom = sorted(a for a, cs in tp.attr_use.items() if any(m in ('p10', 'p20') for ms in cs.values() for m in ms))
        flat = sorted(a for a, cs in tp.attr_use.items() if all(ms <= {'p0'} for ms in cs.values()))
        cases_v = []
        cases_s = []
        for a in sorted(tp.attr_use):
            if EP[a] in pv: cases_v.append('\tif (a == %d) return i_p%d[v][c];' % (a, EP[a]))
            else: cases_s.append('\tif (a == %d) return s_p%d[c];' % (a, EP[a]))
        fmov = '''float aval(int a, int v, int c) {
%s
	return 0.0;
}
float asmooth(int a, int c) {
%s
	return 0.0;
}
bool apv(int a) { return %s; }
bool acustom(int a) { return %s; }
bool aflat(int a) { return %s; }
// v_interp_mov: p10 (0) -> vertice 1, p20 (1) -> vertice 2, p0 (2) -> vertice 0; restando el vertice 0 si no es custom
uint imov(int a, int c, int mode) {
	int   vx = (mode + 1) %% 3;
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
}''' % ('\n'.join(cases_v), '\n'.join(cases_s), ' || '.join('a == %d' % a for a in sorted(tp.attr_use) if EP[a] in pv) or 'false',
         ' || '.join('a == %d' % a for a in custom) or 'false', ' || '.join('a == %d' % a for a in flat) or 'false')
        outs = []
        conv = []
        for t, m in sorted(tp.mrts.items()):
            if t < 4 and not m['compr']:
                outs.append('layout(location = %d) out uint o%d;' % (t, t))
                conv.append('\to%d = mrt%d.x;' % (t, t))
            elif t == 4 and m['compr']:
                outs.append('layout(location = 4) out vec2 o4;')
                conv.append('\to4 = unpackHalf2x16(mrt4.x);')
            elif t == 5 and m['compr']:
                outs.append('layout(location = 5) out vec4 o5;')
                conv.append('\to5 = vec4(unpackHalf2x16(mrt5.x), unpackHalf2x16(mrt5.y));')
            else:
                raise Exception('MRT %d con formato inesperado en %s' % (t, ps))
        # flujos del PS (SSBO 26.., VkBuffer de MallasPuras como los del VS; p. ej. 43169f2c: tabla indexada por un atributo plano)
        pss = '\n'.join('layout(std430, set = 0, binding = %d) readonly buffer P%d { uint w[]; } m%d;' % (26 + k, k, k) for k in range(len(tp.streams)))
        pmw = ' '.join('if (g_ms == %du) return m%d.w[i];' % (k, k) for k in range(len(tp.streams)))
        src = cabecera % (LOG, '#extension GL_EXT_fragment_shader_barycentric : require') + '''// PS %s (%d dwords). Recursos: 1 UBO por draw (%d dwords), 26.. flujos (SSBO), 10.. texturas (T#/S# del juego -> VkImageView + VkSampler).
// Entradas: param0..2 del VS por vertice (pervertexEXT), enlace attr -> param %s. Salidas: MRT0..3 R32_UINT, MRT4 RG16F,
// MRT5 RGBA16F (exp compr: medias f16 empaquetadas; registros CB_COLORn_INFO del log).
%s
layout(std140, set = 0, binding = 1) uniform Dp {
	uvec4 u[%d];
} dr;
%s
%s
%s
uint ubo(int i) { return dr.u[i >> 2][i & 3]; }
uint g_ms = 0u;
uint meshw(uint i) { %s return 0u; }
uvec4 mrt0, mrt1, mrt2, mrt3, mrt4, mrt5;
vec4  pos;
uvec4 par[4];
#include "rn_vs2_comun.glsl"
#include "escena_comun.glsl"
%s
#include "escena_ps_%s.glsl"
void main() {
	esc_main();
%s
}
''' % (ps, P['dw'], tp.ubo_dw, json.dumps(dict(sorted(EP.items()))), ins, tp.ubo_dw // 4, tex, '\n'.join(outs), pss, pmw, fmov, ps[:8], '\n'.join(conv))
        open(os.path.join(SH, 'gpu_escena_ps_%s.frag' % ps[:8]), 'w').write(src)

# ---- tabla C++
def tab(T, nm):
    L = []
    L.append('inline constexpr Ptr kP_%s[] = {%s};' % (nm, ', '.join('{%d, 0x%x}' % (p[0], p[1]) for p in T['ptrs']) or '{0, 0}'))
    L.append('inline constexpr Dato kD_%s[] = {%s};' % (nm, ', '.join('{%d, 0x%x, %d}' % tuple(d) for d in T['data']) or '{0, 0, 0}'))
    sidx = 0
    vv = []
    for v in T['vs']:
        s_ = 0xff
        if v['kind'] != 'row':
            s_ = sidx; sidx += 1
        vv.append('{%d, 0x%x, %d, %d, %d, %d, %d, %d}' % (v['ptr'], v['off'], 1 if v['kind'] == 'row' else 0, 1 if v['mode'] == 'w0' else 0,
                                                    v['ubo'], v['rowbytes'] if v['kind'] == 'row' else v['maxb'],
                                                    1 if v['kind'] != 'row' and v['fmt'] else 0, s_))
    L.append('inline constexpr Vsh kV_%s[] = {%s};' % (nm, ', '.join(vv) or '{0, 0, 0, 0, 0, 0, 0, 0}'))
    L.append('inline constexpr Tsh kT_%s[] = {%s};' % (nm, ', '.join('{%d, 0x%x, %d, 0x%x, %d}' % tuple(t) for t in T['tex']) or '{0, 0, 0, 0, 0}'))
    return L, len(T['ptrs']), len(T['data']), len(T['vs']), len(T['tex']), sidx

L = ['#pragma once', '// GENERADO por tools/rn/escena/gen.py (NO EDITAR A MANO) desde el log %s.' % LOG,
     '// Por programa: punteros (0 = la tabla de usuario del draw), datos al UBO, V# (fila / flujo), T#/S#. Ver rn-escena-pura.cpp.',
     '#include <cstdint>', '#if __has_include("gpu_blit_shaders/gpu_escena_vs_%s_spv.h")' % admit[0][0][:8]]
inc = []
for k in sorted(hechos):
    st, h = k
    nm = 'gpu_escena_%s_%s' % (st, h[:8])
    L.append('#include "gpu_blit_shaders/%s_spv.h"' % nm)
L.append('#define ESCENA_PURA_SPV 1')
L.append('#endif')
L.append('namespace EscenaPuraT {')
L.append('struct Ptr { uint8_t base; uint16_t off; };')
L.append('struct Dato { uint8_t ptr; uint16_t off; uint16_t ubo; };')
L.append('struct Vsh { uint8_t ptr; uint16_t off; uint8_t fila; uint8_t w0; uint16_t ubo; uint16_t bytes; uint8_t fmt; uint8_t flujo; };')
L.append('struct Tsh { uint8_t tptr; uint16_t toff; uint8_t sptr; uint16_t soff; uint8_t dim; };')
L.append('struct Prog { uint64_t fnv; uint32_t dw; const Ptr* p; uint8_t np; const Dato* d; uint8_t nd; const Vsh* v; uint8_t nv; const Tsh* t; uint8_t nt; uint16_t ubo_dw, ubo_s10; uint8_t flujos; const uint32_t* spv; uint32_t spv_bytes; uint8_t mrt; };')
progl = []
for k in sorted(hechos):
    st, h = k
    T = [p for kk, p in progs.items() if kk[0] == st and kk[1] == h and p['t'] is not None][0]['t']
    nm = '%s_%s' % (st, h[:8])
    tl, np_, nd, nv, nt, ns = tab(T.table(), nm)
    L += ['// %s %s' % (st.upper(), h)] + tl
    mrt = sum(1 << t for t in T.mrts) if st == 'ps' else 0
    sym = 'GPU_ESCENA_%s_%s_SPV' % (st.upper(), h[:8].upper())
    progl.append((st, h, '{0x%sull, %d, kP_%s, %d, kD_%s, %d, kV_%s, %d, kT_%s, %d, %d, %d, %d, SPV_(%s), SPVB_(%s), 0x%x}' % (
        h, [p for kk, p in progs.items() if kk[0] == st and kk[1] == h][0]['dw'], nm, np_, nm, nd, nm, nv, nm, nt, T.ubo_dw, T.ubo_s10, ns, sym, sym, mrt)))
L.append('#if defined(ESCENA_PURA_SPV)')
L.append('#define SPV_(x) x')
L.append('#define SPVB_(x) static_cast<uint32_t>(sizeof(x))')
L.append('#else')
L.append('#define SPV_(x) nullptr')
L.append('#define SPVB_(x) 0u')
L.append('#endif')
L.append('inline constexpr Prog kProgs[] = {')
idx = {}
for i, (st, h, s_) in enumerate(progl):
    idx[(st, h)] = i
    L.append('    ' + s_ + ', // %s %s' % (st, h))
L.append('};')
L.append('inline constexpr uint32_t ProgsN = %d;' % len(progl))
L.append('struct Par { uint64_t vs, ps; uint8_t vi, pi; };')
L.append('inline constexpr Par kPares[] = {')
for vs, ps, bits, n, V, P, ra in admit:
    L.append('    {0x%sull, 0x%sull, %d, %d}, // b%03x, %d draws en el log' % (vs, ps, idx[('vs', vs)], idx[('ps', ps)], bits, n))
L.append('};')
L.append('inline constexpr uint32_t ParesN = %d;' % len(admit))
L.append('#undef SPV_')
L.append('#undef SPVB_')
L.append('} // namespace EscenaPuraT')
open(os.path.join(REPO, 'src/native/rn/rn-escena-pura-tablas.h'), 'w').write('\n'.join(L) + '\n')
# lista de shaders para CMake
with open(os.path.join(WORK, 'shaders.txt'), 'w') as f:
    for st, h in sorted(hechos):
        f.write('gpu_escena_%s_%s.%s\n' % (st, h[:8], 'vert' if st == 'vs' else 'frag'))
print('programas', len(progl), 'pares', len(admit), 'draws de los pares admitidos', sum(a[3] for a in admit), 'de', sum(p[3] for p in pares))
