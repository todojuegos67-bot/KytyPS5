# (escena-pura =2) Traductor operacion por operacion de los VS / PS del G-buffer (listas 5 / 6) de Demon's Souls
# 01.007.000 (gfx1013, llvm-mc --show-encoding -mattr=+wavefrontsize64) a GLSL por carril. Base: tools/rn/vs2/tr.py
# (mismo modelo y mismas funciones de rn_vs2_comun.glsl, que reproducen lo que hace el traductor del emulador).
#
# Modelo por carril (un vertice / un pixel = un carril):
#   - VGPR: uint vN; SGPR de datos: uint sN (vcc_lo = s106, vcc_hi = s107); mascaras de 64 bits (vcc, s[a:b], exec): un bool
#     por carril (mN, ex). v_cmp escribe ex && cond. Las VALU solo escriben con ex; las SALU siempre (uniformes).
#   - s_cbranch_execz: no-op por carril (la region solo tiene VALU enmascaradas, cargas escalares y SALU de datos).
#   - s_load: datos -> UBO por draw (los lee el hilo del juego con la tabla); punteros y descriptores (V#, T#, S#) no se
#     emiten: los resuelve el hilo del juego.
#   - buffer_load con indice de fila (s10 + instancia; en el PS el atributo plano que el VS exporta con ese indice): la fila
#     la lee el hilo del juego -> UBO; con el indice de vertice u otro: flujo (SSBO propio por V#, con su formato).
#   - PS: v0/v1 = gl_BaryCoordEXT.x/.y y v2/v3 = gl_FragCoord.x/.y (como Translate.cpp del emulador); v_interp_mov p0/p10/p20
#     = el vertice 0/1/2 del atributo (crudo: atributo "custom"; p10/p20 restan el vertice 0 si no lo es), v_interp_p2 = la
#     suma (v0*b0 + v1*b1) + v2*b2 (EmitAttribute del emulador, spirvEmitterFlow.cpp); el plano (solo p0), el vertice 0.
import sys, re, json, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vs2'))
from asm import parse, branch_target, reg, const_bits

SALU_DATA = ('s_mov_b32', 's_lshr_b32', 's_lshl_b32', 's_mul_i32', 's_bfm_b32', 's_and_b32', 's_or_b32', 's_add_u32', 's_sub_i32',
             's_add_i32', 's_bfe_u32', 's_cselect_b32')
SKIP_OPS = ('s_cbranch_vccz', 's_waitcnt', 's_endpgm', 's_inst_prefetch', 's_nop', 's_sendmsg', 's_branch')


class TrE:
    def __init__(s, path, name, stage, row_attr=(), row_mode='w0'):
        s.ins = parse(path)
        s.name = name
        s.stage = stage
        s.row_attr = set(row_attr)
        s.row_attr_mode = row_mode
        s.params, s.mrts, s.attr_use = set(), {}, {}
        s.analyze()
        s.lee_v4 = stage == 'ps' and 4 in s.entradas_v()
        s.mata = stage == 'ps' and s.vm_puede_matar()

    # ---------------------------------------------------------------- estructura
    def analyze(s):
        I = s.ins
        if s.stage == 'vs':
            n = 0
            s.start = None
            for i, x in enumerate(I):
                if x.op == 's_lshr_b64' and x.ops[0] == 'exec':
                    n += 1
                    if n == 2:
                        s.start = i + 1
                        break
            assert s.start is not None
        else:
            s.start = 0
        s.skip = {}
        s.vccz = {}  # i -> destino: if uniforme (vcc de un v_cmp de dos escalares)
        s.vccz_carril = set()  # vccz con condicion por carril: rama de la ola (emulador: AnyLane = Ballot != 0)
        for i, x in enumerate(I):
            if i < s.start: continue
            if x.op == 's_cbranch_execz':
                s.skip[i] = branch_target(I, i)
            elif x.op == 's_cbranch_vccz':
                t = branch_target(I, i)
                k = i - 1
                mreg = 106
                while k >= 0 and not (I[k].op.startswith('v_cmp') and not I[k].op.startswith('v_cmpx') and reg(I[k].ops[0]) and reg(I[k].ops[0])[1] == mreg):
                    d_ = reg(I[k].ops[0]) if I[k].ops else None
                    if mreg == 106 and I[k].op == 's_mov_b64' and d_ and d_[1] == 106 and reg(I[k].ops[1]) and reg(I[k].ops[1])[0] == 's' \
                            and reg(I[k].ops[1])[1] < 106 and reg(I[k].ops[1])[1] % 2 == 0:
                        # (12-10m) vcc = copia de la mascara de un v_cmp (s_mov_b64 vcc, s[a:a+1]): la condicion es la de ese
                        # v_cmp; en la traduccion m106 = mA (s_mov_b64) y la rama lee m106 como el emulador (AnyLane(vcc))
                        mreg = reg(I[k].ops[1])[1]
                        k -= 1
                        continue
                    if mreg == 106 and d_ and d_[0] == 's' and d_[1] in (106, 107) and not I[k].op.startswith('s_load'):
                        raise Exception('vcc tocado antes de vccz %r' % I[k])
                    if mreg != 106 and d_ and d_[0] == 's' and d_[1] in (mreg, mreg + 1):
                        raise Exception('vcc tocado antes de vccz %r' % I[k])
                    k -= 1
                assert k >= 0, 'vccz sin v_cmp %r' % x
                c = I[k]
                for q in c.ops[1:]:
                    q2 = q.replace('-', '').replace('|', '')
                    r = reg(q2)
                    if r and r[0] == 'v': s.vccz_carril.add(i)
                for k2 in range(i + 1, t):
                    if I[k2].op.startswith('s_cbranch_vccz') or I[k2].op == 's_branch': raise Exception('vccz anidado %r' % I[k2])
                s.vccz[i] = t
            elif x.op.startswith('s_cbranch') or x.op == 's_branch':
                raise Exception('rama no soportada %r' % x)
        s.check_skips()
        s.loads()
        s.vtags()

    def check_skips(s):
        # En una region execz que el hardware SALTA (ningun carril activo) nada cambia; por carril se ejecuta con ex = false.
        # Igual mientras ninguna instruccion de la region pueda volver a encender un carril con una mascara de ANTES de la
        # region (s_mov_b64 exec / s_or_b64 exec con una mascara definida fuera): eso no se admite.
        I = s.ins
        for i, t in s.skip.items():
            dentro = set()
            for k in range(i + 1, t):
                x = I[k]
                if not x.op.startswith('s_') or x.op.startswith('s_load') or x.op in SALU_DATA or x.op in SKIP_OPS or x.op == 's_cbranch_execz':
                    if x.op.startswith('v_cmp') and not x.op.startswith('v_cmpx'):
                        dentro.add(reg(x.ops[0])[1])
                    continue
                if x.op == 's_wqm_b64' and x.ops[0] == 'exec' and x.ops[1] == 'exec':
                    # (12-10m) WQM del exec de la region: solo enciende carriles de un quad con algun carril vivo DE LA
                    # REGION; sin ninguno (lo que el hardware salta) wqm(0) = 0: igual que saltar
                    continue
                if x.op in ('s_mov_b64', 's_and_saveexec_b64', 's_andn2_b64', 's_or_b64', 's_and_b64', 's_nor_b64'):
                    d = reg(x.ops[0])
                    srcs = [reg(q)[1] for q in x.ops[1:]]
                    if d[1] == 126 and x.op not in ('s_and_saveexec_b64', 's_and_b64', 's_andn2_b64'):  # (AND no enciende)
                        for r_ in srcs:
                            if r_ != 126 and r_ not in dentro:
                                raise Exception('region execz %d->%d vuelve a encender con una mascara de fuera %r' % (i + 1, t + 1, x))
                        if x.op in ('s_mov_b64', 's_or_b64', 's_nor_b64') and x.op != 's_and_b64':
                            pass
                    dentro.add(d[1])
                    continue
                raise Exception('region execz %d->%d con SALU %r' % (i + 1, t + 1, x))

    # ---------------------------------------------------------------- cargas escalares
    def loads(s):
        I = s.ins
        s.ptrs = [(None, None)]
        s.ld = {}
        base = 8 if s.stage == 'vs' else 0
        cur = {base: ('ptr', 0, 0), base + 1: ('ptr', 0, 1)}
        sdef_at = {}
        s.copias = set()
        for i, x in enumerate(I):
            sdef_at[i] = dict(cur)
            if i < s.start: continue
            if x.op.startswith('s_load_dword'):
                d = reg(x.ops[0]); b = reg(x.ops[1])
                off = 0 if x.ops[2] == 'null' else int(x.ops[2], 16) if x.ops[2].startswith('0x') else int(x.ops[2])
                assert b[0] == 's' and b[2] == 2
                lo, hi = cur.get(b[1]), cur.get(b[1] + 1)
                assert lo and hi, 'base sin definir %r' % x
                if lo[0] == 'ptr':
                    assert hi == ('ptr', lo[1], 1), 'base rara %r' % x
                    pid = lo[1]
                else:
                    assert lo[0] == 'ld' and hi == ('ld', lo[1], lo[2] + 1) and lo[2] % 2 == 0, 'base rara %r' % x
                    j = lo[1]
                    key = (s.ld[j]['ptr'], s.ld[j]['off'] + 4 * lo[2])
                    if key not in s.ptrs: s.ptrs.append(key)
                    pid = s.ptrs.index(key)
                    s.ld[j].setdefault('as_ptr', set()).add(lo[2])
                s.ld[i] = dict(dst=d[1], n=d[2], ptr=pid, off=off, uses={})
                for k in range(d[2]):
                    cur[d[1] + k] = ('ld', i, k)
            elif x.op == 's_mov_b32' and reg(x.ops[1]) and reg(x.ops[1])[0] == 's' and cur.get(reg(x.ops[1])[1], ('x',))[0] == 'ld':
                # copia de un dword cargado (p. ej. T# armado con s_mov desde dos s_load contiguos): misma direccion
                cur[reg(x.ops[0])[1]] = cur[reg(x.ops[1])[1]]
                s.copias.add(i)
            elif x.op in SALU_DATA:
                d = reg(x.ops[0])
                cur[d[1]] = ('alu', i, 0)
            elif x.op in ('s_mov_b64', 's_and_saveexec_b64', 's_andn2_b64', 's_or_b64', 's_and_b64', 's_nor_b64', 's_wqm_b64'):
                d = reg(x.ops[0])
                if d[1] < 126:
                    cur[d[1]] = ('mask', i, 0); cur[d[1] + 1] = ('mask', i, 1)
            elif x.op.startswith('v_cmp') and not x.op.startswith('v_cmpx'):
                d = reg(x.ops[0])
                cur[d[1]] = ('mask', i, 0); cur[d[1] + 1] = ('mask', i, 1)
        s.sdef_at = sdef_at
        for i, x in enumerate(I):
            if i < s.start or i in s.copias: continue
            for kind, r in s.sgpr_uses(x):
                for k in range(r[2]):
                    dd = sdef_at[i].get(r[1] + k)
                    if dd is None or dd[0] != 'ld': continue
                    s.ld[dd[1]]['uses'].setdefault(dd[2], set()).add(kind)
        # un dato escalar definido dentro de una region execz no puede usarse detras de la region
        for i, x in enumerate(I):
            if i < s.start: continue
            for kind, r in s.sgpr_uses(x):
                for k in range(r[2]):
                    dd = sdef_at[i].get(r[1] + k)
                    if dd is None or dd[0] not in ('ld', 'alu'): continue
                    for a, t in s.skip.items():
                        if a < dd[1] < t and not (dd[1] < i < t):
                            raise Exception('dato de region execz usado fuera: %r -> %r' % (I[dd[1]], I[i]))
        for j, L in s.ld.items():
            for k in L.get('as_ptr', ()):
                L['uses'].setdefault(k, set()).add('ptr')
                L['uses'].setdefault(k + 1, set()).add('ptr')
            for k, u in L['uses'].items():
                if len(u) > 1: raise Exception('uso mixto %r %r %r' % (I[j], k, u))

    def sgpr_uses(s, x):
        out = []
        op = x.op
        if op.startswith('s_load') or op in SKIP_OPS or op.startswith('s_cbranch') or op.startswith('exp') or op.startswith('v_interp'):
            return out
        if op.startswith('buffer_load'):
            out.append(('vsharp', reg(x.ops[2])))
            if reg(x.ops[1]) and reg(x.ops[1])[0] == 's': out.append(('data', reg(x.ops[1])))
            return out
        if op.startswith('image_sample'):
            out.append(('tsharp', reg(x.ops[2])))
            out.append(('ssharp', reg(x.ops[3])))
            return out
        if op in ('s_mov_b64', 's_and_saveexec_b64', 's_andn2_b64', 's_or_b64', 's_and_b64', 's_nor_b64', 's_wqm_b64'):
            return out
        if op == 's_mov_b32' and x.ops[0] == 'm0':
            return out
        if op in SALU_DATA:
            srcs = x.ops[1:]
        elif op.startswith('v_cndmask'):
            srcs = x.ops[1:3]
        elif op.startswith('v_cmpx'):
            srcs = x.ops
        elif op.startswith('v_cmp'):
            srcs = x.ops[1:]
        else:
            srcs = x.ops[1:]
        for o in srcs:
            o2 = o.replace('-', '').replace('|', '')
            r = reg(o2)
            if r and r[0] == 's' and r[1] < 126:
                out.append(('data', r))
        return out

    # ---------------------------------------------------------------- etiquetas de VGPR (fila / vertice)
    def vtags(s):
        I = s.ins
        if s.stage == 'vs':
            tag = {5: ('vid',), 8: ('iid',)}
        else:
            tag = {}
        s.bl = {}
        s.row_exports = set()  # (VS) (param, comp) que exportan el indice de fila
        for i, x in enumerate(I):
            if i < s.start: continue
            op = x.op
            if op.startswith('buffer_load'):
                t = tag.get(reg(x.ops[1])[1], ('x',))
                s.bl[i] = dict(kind='row' if t[0] == 'row' else 'stream', mode=t[1] if t[0] == 'row' else None, itag=t[0])
            if op == 'exp':
                tgt = x.ops[0].split()[0]
                if tgt.startswith('param'):
                    p = int(tgt[5:])
                    srcs = [x.ops[0].split()[1]] + x.ops[1:]
                    for c, o in enumerate(srcs[:4]):
                        r = reg(o)
                        if r and tag.get(r[1], ('x',))[0] == 'row':
                            s.row_exports.add((p, c, tag[r[1]][1]))
            if s.stage == 'vs' and op.startswith('v_add_nc_u32'):
                a, b = reg(x.ops[1]), reg(x.ops[2])
                d = reg(x.ops[0])
                if a and b and a[0] == 's' and a[1] == 10 and b == ('v', 8, 1):
                    tag[d[1]] = ('row', 'w0' if x.mod('src0_sel') == 'WORD_0' else 'full')
                    continue
            if s.stage == 'ps' and op.startswith('v_interp_mov'):
                d = reg(x.ops[0])
                at = x.ops[2]
                m = re.match(r'attr(\d+)\.([xyzw])', at)
                key = (int(m.group(1)), 'xyzw'.index(m.group(2)))
                if x.ops[1] == 'p0' and key in s.row_attr:
                    tag[d[1]] = ('row', s.row_attr_mode)
                    continue
            d = s.vdst(x)
            if d:
                for k in range(d[2]): tag[d[1] + k] = ('x',)

    def entradas_v(s):
        """VGPR (<8) que se leen antes de escribirse: las entradas del PS"""
        w, r = set(), set()
        for x in s.ins:
            if x.op.startswith('image_sample') or x.op.startswith('buffer_load'): srcs = [x.ops[1]]
            elif x.op.startswith('v_cmpx') or x.op.startswith('exp'): srcs = x.ops
            elif x.op.startswith('v_interp'): srcs = []
            else: srcs = x.ops[1:]
            for o in srcs:
                o = o.replace('-', '').replace('|', '')
                qs = [q.strip() for q in o[1:-1].split(',')] if o.startswith('[') else [o.split()[-1] if ' ' in o else o]
                for q in qs:
                    rr = reg(q)
                    if rr and rr[0] == 'v':
                        for k in range(rr[2]):
                            if rr[1] + k < 8 and rr[1] + k not in w: r.add(rr[1] + k)
            d = s.vdst(x)
            if d and d[0] == 'v':
                for k in range(d[2]): w.add(d[1] + k)
        return r

    def vdst(s, x):
        op = x.op
        if op.startswith('v_cmp') or op.startswith('s_') or op.startswith('exp'): return None
        if op.startswith('buffer_load') or op.startswith('image_sample') or op.startswith('v_'):
            return reg(x.ops[0])
        return None

    # ---------------------------------------------------------------- reparto del UBO por draw
    def layout(s):
        I = s.ins
        s.data_slots = {}
        s.data_list = []
        for j in sorted(s.ld):
            L = s.ld[j]
            for k, u in sorted(L['uses'].items()):
                if 'data' not in u: continue
                key = (L['ptr'], L['off'] + 4 * k)
                if key not in s.data_slots:
                    s.data_slots[key] = len(s.data_list)
                    s.data_list.append(key)
        n = len(s.data_list)
        s.vs = []
        vkey = {}
        for i, b in sorted(s.bl.items()):
            x = I[i]
            r = reg(x.ops[2])
            dd = s.sdef_at[i][r[1]]
            assert dd[0] == 'ld'
            for k in range(4): assert s.sdef_at[i][r[1] + k] == ('ld', dd[1], dd[2] + k)
            L = s.ld[dd[1]]
            key = (L['ptr'], L['off'] + 4 * dd[2])
            off = int(x.mod('offset')) if x.mod('offset') else 0
            nd = s.load_dwords(x)
            if key not in vkey:
                vkey[key] = len(s.vs)
                s.vs.append(dict(ptr=key[0], off=key[1], kind=b['kind'], mode=b['mode'], rowbytes=0, fmt=False, raw=False, maxb=0))
            v = s.vs[vkey[key]]
            if v['kind'] != b['kind']: raise Exception('V# con fila y flujo %r' % x)
            if b['kind'] == 'row':
                if v['mode'] != b['mode']: raise Exception('V# de fila con dos modos %r' % x)
                if x.op.startswith('buffer_load_format'): raise Exception('fila con formato %r' % x)
                v['rowbytes'] = max(v['rowbytes'], off + 4 * nd)
            else:
                v['fmt'] = v['fmt'] or x.op.startswith('buffer_load_format')
                v['raw'] = v['raw'] or not x.op.startswith('buffer_load_format')
                v['maxb'] = max(v['maxb'], off + (4 * nd if not x.op.startswith('buffer_load_format') else 0))
            b['v'] = vkey[key]
            b['off'] = off
        for v in s.vs:
            if v['kind'] == 'row':
                v['ubo'] = n
                n += (v['rowbytes'] + 3) // 4
        s.streams = []
        for v in s.vs:
            if v['kind'] == 'stream':
                n = (n + 3) & ~3
                v['ubo'] = n
                v['sidx'] = len(s.streams)
                s.streams.append(v)
                n += 4
        s.ubo_s10 = n
        n += 1
        s.ubo_dw = (n + 3) & ~3
        s.tex = []
        tkey = {}
        for i, x in enumerate(I):
            if not x.op.startswith('image_sample'): continue
            dim = 3 if 'IMG_3D' in x.mod('dim') else 2 if x.mod('dim').endswith('IMG_2D') else None
            assert dim, 'dimension %r' % x
            rt, rs = reg(x.ops[2]), reg(x.ops[3])
            dt, ds = s.sdef_at[i][rt[1]], s.sdef_at[i][rs[1]]
            # T#/S# por direccion: dwords contiguos en memoria aunque vengan de varias cargas (como lee el emulador)
            for k in range(8): assert s.dir_ld(s.sdef_at[i].get(rt[1] + k)) == s.dir_ld(dt, k), x
            for k in range(4): assert s.dir_ld(s.sdef_at[i].get(rs[1] + k)) == s.dir_ld(ds, k), x
            tk = (s.ld[dt[1]]['ptr'], s.ld[dt[1]]['off'] + 4 * dt[2], s.ld[ds[1]]['ptr'], s.ld[ds[1]]['off'] + 4 * ds[2], dim)
            if tk not in tkey:
                tkey[tk] = len(s.tex)
                s.tex.append(tk)
            s.bl[i] = dict(tex=tkey[tk])

    def dir_ld(s, d, k=0):
        if not d or d[0] != 'ld': return None
        return (s.ld[d[1]]['ptr'], s.ld[d[1]]['off'] + 4 * (d[2] + k))

    def load_dwords(s, x):
        op = x.op
        if op.startswith('buffer_load_format_'):
            return len(op.split('_')[-1])
        m = re.match(r'buffer_load_dword(x(\d))?$', op)
        return int(m.group(2)) if m.group(1) else 1

    # ---------------------------------------------------------------- operandos
    def fsrc(s, o, sel=None):
        neg = o.startswith('-') and reg(o[1:].strip('|')) is not None
        if neg: o = o[1:]
        ab = o.startswith('|')
        if ab: o = o[1:-1]
        r = reg(o)
        if r:
            e = 'F(v%d)' % r[1] if r[0] == 'v' else 'F(s%d)' % r[1]
        else:
            c = const_bits(o)
            assert c is not None, 'operando %r' % o
            e = 'F(0x%08xu)' % c
        assert sel in (None, 'DWORD'), 'sel float %r' % sel
        if ab: e = 'abs(%s)' % e
        if neg: e = '(-%s)' % e
        return e

    def usrc(s, o, sel=None):
        assert not (o.startswith('-') and reg(o[1:].strip('|')) is not None) and not o.startswith('|'), o
        r = reg(o)
        if r: e = 'v%d' % r[1] if r[0] == 'v' else 's%d' % r[1]
        else:
            c = const_bits(o)
            assert c is not None, o
            e = '0x%08xu' % c
        if sel in (None, 'DWORD'): return e
        m = re.match(r'(BYTE|WORD)_(\d)', sel)
        assert m, sel
        if m.group(1) == 'BYTE': return '((%s >> %du) & 0xffu)' % (e, 8 * int(m.group(2)))
        return '((%s >> %du) & 0xffffu)' % (e, 16 * int(m.group(2)))

    def mix_src(s, o, k, x):
        """operando k de v_fma_mix: f32 o f16 (op_sel_hi) de la mitad baja/alta (op_sel)"""
        osel = [int(t) for t in (x.mod('op_sel') or '[0,0,0]')[1:-1].split(',')]
        ohi = [int(t) for t in (x.mod('op_sel_hi') or '[0,0,0]')[1:-1].split(',')]
        neg = o.startswith('-') and reg(o[1:].strip('|')) is not None
        if neg: o = o[1:]
        ab = o.startswith('|')
        if ab: o = o[1:-1]
        if ohi[k]:
            assert reg(o) is not None, 'constante f16 en v_fma_mix %r' % x
            u = s.usrc(o)
            e = 'f16tof32(%s)' % (('(%s >> 16u)' % u) if osel[k] else u)
        else:
            e = s.fsrc(o)
        if ab: e = 'abs(%s)' % e
        if neg: e = '(-%s)' % e
        return e

    # ---------------------------------------------------------------- emision GLSL
    def emit(s, fn):
        s.layout()
        I = s.ins
        L = []
        w = L.append
        w('// GENERADO por tools/rn/escena/gen.py desde %s (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.' % s.name)
        w('void %s() {' % fn)
        w('\tuint ' + ', '.join('v%d = 0u' % k for k in range(80)) + ';')
        w('\tuint ' + ', '.join('s%d = 0u' % k for k in range(108)) + ';')
        w('\tbool ex = esc_exec_vivo();' if s.stage == 'vs' else '\tbool ex = true;')
        w('\tbool ' + ', '.join('m%d = false' % k for k in range(0, 108, 2)) + ';')
        if s.stage == 'vs':
            w('\tv5 = uint(gl_VertexIndex);')
            w('\tv8 = 0u;')
            w('\ts10 = ubo(%d);' % s.ubo_s10)
        else:
            # (Translate.cpp: PERSP_CENTER -> BaryCoordSmooth .x/.y, POS_X/POS_Y -> FragCoord, FRONT_FACE -> 1/0)
            w('\tv0 = U(gl_BaryCoordEXT.x); v1 = U(gl_BaryCoordEXT.y); v2 = U(gl_FragCoord.x); v3 = U(gl_FragCoord.y);')
            if s.lee_v4: w('\tv4 = gl_FrontFacing ? 1u : 0u;')
        ind = 1
        cierres = {}
        for a, t in s.vccz.items(): cierres[t] = cierres.get(t, 0) + 1
        for i in range(s.start, len(I)):
            for _ in range(cierres.get(i, 0)):
                ind -= 1
                w('\t' * ind + '}')
            if i in s.vccz and i in s.vccz_carril:
                # (Translate.cpp VccZero = !AnyLane(vcc); spirvEmitterFlow AnyLane = Ballot(vcc) != 0 en el subgrupo: la
                # region se ejecuta en todos los carriles si alguno tiene vcc, con su exec sin cambiar)
                w('\t' * ind + 'bool c%d = subgroupAny(m106); // %d: %s (por carril: de la ola, como el emulador)' % (i, i + 1, I[i].text))
                w('\t' * ind + 'if (c%d) {' % i)
                ind += 1
                continue
            if i in s.vccz:
                w('\t' * ind + 'bool c%d = m106; // %d: %s (uniforme: vcc de dos escalares)' % (i, i + 1, I[i].text))
                w('\t' * ind + 'if (c%d) {' % i)
                ind += 1
                continue
            for line in s.ins_glsl(i, I[i]):
                w('\t' * ind + line)
        assert ind == 1
        w('}')
        return '\n'.join(L) + '\n'

    def vop(s, x, pre, dst, result):
        omod = x.mod('mul') or (x.mod('div') and '0.5')
        clamp = x.mod('clamp') is not None
        lines = list(pre)
        r = result
        if omod:
            lines.append('float om = esc_fmul(%s, %s);' % (r, {'2': '2.0', '4': '4.0', '0.5': '0.5'}[omod]))
            r = 'om'
        if clamp:
            lines.append('float cl = clamp(%s, 0.0, 1.0);' % r)
            r = 'cl'
        return s.store(x, dst, 'U(%s)' % r, lines)

    def store(s, x, D, val, lines=()):
        dsel = x.mod('dst_sel')
        cms = [l for l in lines if l.startswith('//')]
        lines = [l for l in lines if not l.startswith('//')]
        if dsel in (None, 'DWORD'):
            lines.append('v%d = %s;' % (D, val))
        else:
            m = re.match(r'(BYTE|WORD)_(\d)', dsel)
            bits = 8 if m.group(1) == 'BYTE' else 16
            sh = bits * int(m.group(2))
            mask = ((1 << bits) - 1) << sh
            pres = x.mod('dst_unused') == 'UNUSED_PRESERVE'
            keep = '(v%d & 0x%08xu)' % (D, (~mask) & 0xffffffff) if pres else '0u'
            if not pres and x.mod('dst_unused') == 'UNUSED_SEXT':
                raise Exception('SEXT %r' % x)
            lines.append('v%d = %s | ((%s & 0x%xu) << %du);' % (D, keep, val, (1 << bits) - 1, sh))
        return cms + ['if (ex) { ' + ' '.join(lines) + ' }']

    def _escribe_exec(s, x):
        if x.op.startswith('v_cmpx'): return True
        if x.op.startswith('s_') and x.ops and x.ops[0] == 'exec' and not x.op.startswith('s_cbranch'): return True
        return False

    def vm_puede_matar(s):
        """(12-10m) PS: el exec del exp con 'vm' (valid mask) puede no ser el de la entrada -> el emulador mata esos pixeles
        (pixel_valid_mask = exec en el exp vm, OpKill al volver: spirvEmitterFlow.cpp EmitExport / spirvEmitterProgram.cpp
        EmitReturn). Probado igual a la entrada solo si el ultimo que escribe exec es s_mov_b64 exec, s[a:b] con s[a:b] =
        copia del exec de la entrada (s_mov_b64 s[a:b], exec antes de tocarlo) sin reescribir."""
        I = s.ins
        vm = [i for i, x in enumerate(I) if x.op == 'exp' and x.mod('vm') is not None]
        if not vm: return False
        i = vm[0]
        k = i - 1
        while k >= 0 and not s._escribe_exec(I[k]): k -= 1
        if k < 0: return False
        x = I[k]
        if x.op == 's_wqm_b64':
            return True  # (helper de WQM vivo en el exp: puede no ser la entrada)
        if x.op != 's_mov_b64' or not reg(x.ops[1]) or reg(x.ops[1])[0] != 's': return True
        a = reg(x.ops[1])[1]
        # copia de la entrada: s_mov_b64 s[a:a+1], exec sin ningun exec escrito antes, y s[a:a+1] sin escribir despues
        for j in range(k - 1, -1, -1):
            y = I[j]
            d = reg(y.ops[0]) if y.ops else None
            if d and d[0] == 's' and (d[1] in (a, a + 1) or (d[2] == 2 and d[1] + 1 == a)) and not y.op.startswith('s_cbranch'):
                if y.op == 's_mov_b64' and y.ops[1] == 'exec' and d[1] == a:
                    return any(s._escribe_exec(z) for z in I[:j])
                return True
        return True

    def mask_name(s, o):
        r = reg(o)
        assert r and r[0] == 's', o
        return 'ex' if r[1] == 126 else 'm%d' % r[1]

    def ins_glsl(s, i, x):
        op = x.op
        o = x.ops
        cm = '// %d: %s' % (i + 1, x.text)
        if op in SKIP_OPS or op == 's_cbranch_execz':
            return []
        if op == 's_mov_b32' and o[0] == 'm0':
            return []
        if i in s.copias:
            return [cm + ' (copia de un dword cargado: se resuelve por direccion)']
        if op.startswith('s_load'):
            L = s.ld[i]
            lines = []
            for k in range(L['n']):
                u = L['uses'].get(k, set())
                if 'data' not in u: continue
                lines.append('s%d = ubo(%d);' % (L['dst'] + k, s.data_slots[(L['ptr'], L['off'] + 4 * k)]))
            return [cm] + lines if lines else []
        if op in SALU_DATA:
            d = reg(o[0])[1]
            U_ = lambda q: s.usrc(q)
            if op == 's_mov_b32': e = U_(o[1])
            elif op == 's_lshr_b32': e = '(%s >> (%s & 31u))' % (U_(o[1]), U_(o[2]))
            elif op == 's_lshl_b32': e = '(%s << (%s & 31u))' % (U_(o[1]), U_(o[2]))
            elif op == 's_mul_i32': e = 'uint(int(%s) * int(%s))' % (U_(o[1]), U_(o[2]))
            elif op == 's_bfm_b32': e = '(((1u << (%s & 31u)) - 1u) << (%s & 31u))' % (U_(o[1]), U_(o[2]))
            elif op == 's_and_b32': e = '(%s & %s)' % (U_(o[1]), U_(o[2]))
            elif op == 's_or_b32': e = '(%s | %s)' % (U_(o[1]), U_(o[2]))
            elif op in ('s_add_u32', 's_add_i32'): e = '(%s + %s)' % (U_(o[1]), U_(o[2]))
            elif op == 's_sub_i32': e = '(%s - %s)' % (U_(o[1]), U_(o[2]))
            elif op == 's_bfe_u32': e = 'bitfieldExtract(%s, int(%s & 31u), int((%s >> 16u) & 0x7fu))' % (U_(o[1]), U_(o[2]), U_(o[2]))
            else: raise Exception('salu %r' % x)
            return ['s%d = %s; %s' % (d, e, cm)]
        if op == 's_mov_b64':
            return ['%s = %s; %s' % (s.mask_name(o[0]), s.mask_name(o[1]), cm)]
        if op == 's_wqm_b64':
            assert o[0] == 'exec' and o[1] == 'exec'
            # (12-10m) emulador: exec = ThreadBit(WqmU64(exec_lo/hi)), exec_lo/hi = Ballot del exec vigente. Antes de tocar el
            # exec es Ballot(true) (esc_exec_vivo, igual que antes); despues (region execz tras v_cmpx) el exec de ese momento.
            if any(s._escribe_exec(I_) for I_ in s.ins[s.start:i]):
                return ['ex = esc_wqm(ex); %s' % cm]
            return ['ex = esc_exec_vivo(); %s' % cm]
        if op == 's_and_saveexec_b64':
            return ['%s = ex; ex = ex && %s; %s' % (s.mask_name(o[0]), s.mask_name(o[1]), cm)]
        if op == 's_andn2_b64':
            return ['%s = %s && !%s; %s' % (s.mask_name(o[0]), s.mask_name(o[1]), s.mask_name(o[2]), cm)]
        if op == 's_or_b64':
            return ['%s = %s || %s; %s' % (s.mask_name(o[0]), s.mask_name(o[1]), s.mask_name(o[2]), cm)]
        if op == 's_and_b64':
            return ['%s = %s && %s; %s' % (s.mask_name(o[0]), s.mask_name(o[1]), s.mask_name(o[2]), cm)]
        if op == 's_nor_b64':
            return ['%s = !(%s || %s); %s' % (s.mask_name(o[0]), s.mask_name(o[1]), s.mask_name(o[2]), cm)]
        if op == 'exp':
            tgt, first = o[0].split()
            srcs = [first] + o[1:]
            if tgt == 'prim': return []
            comp = x.mod('compr') is not None
            if tgt == 'pos0':
                return ['pos = vec4(%s, %s, %s, %s); %s' % tuple([s.fsrc(q) for q in srcs[:4]] + [cm])]
            if tgt.startswith('param'):
                p = int(tgt[5:])
                vals = ['0u' if q == 'off' else s.usrc(q) for q in srcs[:4]]
                s.params.add(p)
                return ['par[%d] = uvec4(%s); %s' % (p, ', '.join(vals), cm)]
            pre_vm = []
            if s.stage == 'ps' and x.mod('vm') is not None and s.mata:
                pre_vm = ['pvm = ex; // (valid mask: el emulador mata el pixel si exec es 0 aqui)']
            if tgt.startswith('mrt') and tgt != 'mrtz':
                t = int(tgt[3:])
                s.mrts[t] = dict(compr=comp, en=[q != 'off' for q in srcs[:4]])
                if comp:
                    a = s.usrc(srcs[0]) if srcs[0] != 'off' else '0u'
                    b = s.usrc(srcs[2]) if srcs[2] != 'off' else '0u'
                    return pre_vm + ['if (ex) mrt%d = uvec4(%s, %s, 0u, 0u); %s' % (t, a, b, cm)]
                vals = ['0u' if q == 'off' else s.usrc(q) for q in srcs[:4]]
                return pre_vm + ['if (ex) mrt%d = uvec4(%s); %s' % (t, ', '.join(vals), cm)]
            raise Exception('exp %r' % x)
        if op.startswith('v_interp'):
            d = reg(o[0])[1]
            if op.startswith('v_interp_mov'):
                m = re.match(r'attr(\d+)\.([xyzw])', o[2])
                a, c = int(m.group(1)), 'xyzw'.index(m.group(2))
                mode = {'p10': 0, 'p20': 1, 'p0': 2}[o[1]]
                s.attr_use.setdefault(a, {}).setdefault(c, set()).add(o[1])
                return ['if (ex) v%d = imov(%d, %d, %d); %s' % (d, a, c, mode, cm)]
            if op.startswith('v_interp_p1'):
                m = re.match(r'attr(\d+)\.([xyzw])', o[2])
                s.attr_use.setdefault(int(m.group(1)), {}).setdefault('xyzw'.index(m.group(2)), set()).add('p1')
                return [cm + '  (v_interp_p1: nada, como el emulador)']
            if op.startswith('v_interp_p2'):
                m = re.match(r'attr(\d+)\.([xyzw])', o[2])
                a, c = int(m.group(1)), 'xyzw'.index(m.group(2))
                s.attr_use.setdefault(a, {}).setdefault(c, set()).add('p2')
                return ['if (ex) v%d = iattr(%d, %d); %s' % (d, a, c, cm)]
        if op.startswith('buffer_load'):
            b = s.bl[i]
            v = s.vs[b['v']]
            d = reg(o[0])
            nd = s.load_dwords(x)
            idx = s.usrc(o[1])
            lines = [cm]
            if v['kind'] == 'row':
                for k in range(nd):
                    lines.append('if (ex) v%d = ubo(%d);' % (d[1] + k, v['ubo'] + (b['off'] // 4) + k))
                return lines
            if op.startswith('buffer_load_format'):
                lines.append('if (ex) { g_ms = %d; uvec4 t = bfmt(%d, %s, %du); %s }' % (
                    v['sidx'], v['ubo'], idx, b['off'], ' '.join('v%d = t[%d];' % (d[1] + k, k) for k in range(nd))))
            else:
                lines.append('if (ex) { g_ms = %d; uint ix = %s; %s }' % (v['sidx'], idx, ' '.join(
                    'v%d = bdw(%d, ix, %du);' % (d[1] + k, v['ubo'], b['off'] + 4 * k) for k in range(nd))))
            return lines
        if op.startswith('image_sample'):
            b = s.bl[i]
            t = s.tex[b['tex']]
            d = reg(o[0])
            dm = int(x.mod('dmask'), 16)
            if op not in ('image_sample', 'image_sample_lz', 'image_sample_l'):
                raise Exception('muestreo %r' % x)
            if o[1].startswith('['):
                cs = [q.strip() for q in o[1][1:-1].split(',')]
            else:
                a = reg(o[1])
                cs = ['v%d' % (a[1] + k) for k in range(a[2])]
            dim = t[4]
            coord = 'vec%d(%s)' % (dim, ', '.join('F(%s)' % c for c in cs[:dim]))
            comps = [k for k in range(4) if dm >> k & 1]
            if op == 'image_sample':
                call = 'texture(tx%d, %s)' % (b['tex'], coord)
            elif op == 'image_sample_lz':
                call = 'textureLod(tx%d, %s, 0.0)' % (b['tex'], coord)
            else:
                call = 'textureLod(tx%d, %s, F(%s))' % (b['tex'], coord, cs[dim])
            asg = ' '.join('v%d = U(r[%d]);' % (d[1] + j, k) for j, k in enumerate(comps))
            # (muestra fuera del if: las derivadas son las de la cuadricula entera, como el hardware en WQM)
            return [cm, '{ vec4 r = %s; if (ex) { %s } }' % (call, asg)]
        # ---------------- VALU
        if op.startswith('v_cmpx') or op.startswith('v_cmp'):
            cmpx = op.startswith('v_cmpx')
            srcs = o if cmpx else o[1:]
            m = re.match(r'v_cmpx?_(\w+?)_(f32|u32|i32)', op)
            cc, ty = m.group(1), m.group(2)
            s0, s1 = x.mod('src0_sel'), x.mod('src1_sel')
            if cc == 'class':
                cond = 'class_e(%s, %s)' % (s.fsrc(srcs[0], s0), s.usrc(srcs[1], s1))
            else:
                if ty == 'f32':
                    a, bb = s.fsrc(srcs[0], s0), s.fsrc(srcs[1], s1)
                elif ty == 'u32':
                    a, bb = s.usrc(srcs[0], s0), s.usrc(srcs[1], s1)
                else:
                    a, bb = 'int(%s)' % s.usrc(srcs[0], s0), 'int(%s)' % s.usrc(srcs[1], s1)
                ops = {'lt': '<', 'gt': '>', 'le': '<=', 'ge': '>=', 'eq': '==', 'lg': '!=', 'ne': '!='}
                if cc in ops:
                    cond = '(%s %s %s)' % (a, ops[cc], bb)
                elif cc in ('nlt', 'ngt', 'nle', 'nge'):
                    cond = '!(%s %s %s)' % (a, {'nlt': '<', 'ngt': '>', 'nle': '<=', 'nge': '>='}[cc], bb)
                elif cc == 'neq':
                    cond = '!(%s == %s)' % (a, bb)
                else:
                    raise Exception('cmp %r' % x)
            if cmpx:
                return ['ex = ex && %s; %s' % (cond, cm)]
            return ['%s = ex && %s; %s' % (s.mask_name(o[0]), cond, cm)]
        d = reg(o[0])
        assert d and d[0] == 'v', x
        D = d[1]
        F = s.fsrc
        s0, s1 = x.mod('src0_sel'), x.mod('src1_sel')
        e = None
        pre = []
        # (exactitud) LAS MISMAS reglas de fusion que el emulador (que pinta el PREPASO de profundidad contra el que este pase
        # compara con ZFUNC EQUAL): v_mul/v_add/v_sub sin NoContraction (OpFMul/OpFAdd, spirvEmitterAlu.cpp:589-591: el driver
        # puede fusionarlos igual que alli); v_mac/v_mad (y v_fmac_f32, que su decodificador lee como V_MAC_F32:
        # VectorAluOps.cpp:68 {0x2b, V_MAC_F32}) producto y suma con NoContraction (FPMad32, spirvEmitterAlu.cpp:604-610);
        # v_fma_f32 / v_fma_mix fusionados (GlslFma).
        # (12-10 pos) v_mul/v_add/v_sub y omod via esc_fmul/esc_fadd/esc_fsub (spirv_instruction OpFMul/OpFAdd/OpFSub):
        # con '*'/'+' de GLSL el 'precise' de los v_mac/v_mad se propagaba (glslang propagateNoContraction, por los
        # registros globales) y decoraba NoContraction 154 de 155 operaciones; el emulador solo decora las de FPMad32.
        # omod: el emulador lo emite como FPMul32 sin decorar (Translate.cpp ApplyF32ResultModifiers), no 'precise'.
        if op.startswith('v_mul_f32'):
            pre = ['float r0 = esc_fmul(%s, %s);' % (F(o[1], s0), F(o[2], s1))]; e = 'r0'
        elif op.startswith('v_add_f32'):
            pre = ['float r0 = esc_fadd(%s, %s);' % (F(o[1], s0), F(o[2], s1))]; e = 'r0'
        elif op.startswith('v_sub_f32'):
            pre = ['float r0 = esc_fsub(%s, %s);' % (F(o[1], s0), F(o[2], s1))]; e = 'r0'
        elif op.startswith('v_subrev_f32'):
            pre = ['float r0 = esc_fsub(%s, %s);' % (F(o[2], s1), F(o[1], s0))]; e = 'r0'
        elif op.startswith('v_mac_f32'):
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + F(v%d);' % D]; e = 'r1'
        elif op.startswith('v_fmac_f32'):
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + F(v%d);' % D]; e = 'r1'
        elif op in ('v_mad_f32', 'v_madak_f32', 'v_madmk_f32'):
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + %s;' % F(o[3])]; e = 'r1'
        elif op == 'v_fma_f32':
            pre = ['float r0 = fma(%s, %s, %s);' % (F(o[1]), F(o[2]), F(o[3]))]; e = 'r0'
        elif op == 'v_fma_mix_f32':
            pre = ['float r0 = fma(%s, %s, %s);' % (s.mix_src(o[1], 0, x), s.mix_src(o[2], 1, x), s.mix_src(o[3], 2, x))]; e = 'r0'
        elif op.startswith('v_max_f32'):
            e = 'fmax_e(%s, %s)' % (F(o[1], s0), F(o[2], s1))
        elif op.startswith('v_min_f32'):
            e = 'fmin_e(%s, %s)' % (F(o[1], s0), F(o[2], s1))
        elif op == 'v_min3_f32':
            e = 'fmin_e(fmin_e(%s, %s), %s)' % (F(o[1]), F(o[2]), F(o[3]))
        elif op == 'v_med3_f32':
            e = 'fmed3_e(%s, %s, %s)' % (F(o[1]), F(o[2]), F(o[3]))
        elif op.startswith('v_floor_f32'):
            e = 'floor(%s)' % F(o[1], s0)
        elif op.startswith('v_fract_f32'):
            e = 'fract(%s)' % F(o[1], s0)
        elif op.startswith('v_sqrt_f32'):
            e = 'sqrt(flush(%s))' % F(o[1], s0)
        elif op.startswith('v_rsq_f32'):
            e = 'inversesqrt(flush(%s))' % F(o[1], s0)
        elif op.startswith('v_rcp_f32'):
            e = '(1.0 / flush(%s))' % F(o[1], s0)
        elif op.startswith('v_exp_f32'):
            e = 'exp2(flush(%s))' % F(o[1], s0)
        elif op.startswith('v_log_f32'):
            e = 'log2(flush(%s))' % F(o[1], s0)
        elif op.startswith('v_cvt_f32_f16'):
            e = 'f16tof32(%s)' % s.usrc(o[1], s0)
        elif op.startswith('v_cvt_f32_u32'):
            e = 'float(%s)' % s.usrc(o[1], s0)
        elif op.startswith('v_cvt_f32_i32'):
            e = 'float(int(%s))' % s.usrc(o[1], s0)
        elif re.match(r'v_cvt_f32_ubyte(\d)', op):
            k = int(re.match(r'v_cvt_f32_ubyte(\d)', op).group(1))
            e = 'float((%s >> %du) & 0xffu)' % (s.usrc(o[1]), 8 * k)
        elif op.startswith('v_cvt_u32_f32'):
            return s.store(x, D, 'cvt_u32(%s)' % F(o[1], s0), [cm])
        elif op.startswith('v_cvt_i32_f32'):
            return s.store(x, D, 'cvt_i32(%s)' % F(o[1], s0), [cm])
        elif op == 'v_cvt_pk_u8_f32':
            return s.store(x, D, 'cvt_pk_u8(%s, %s, %s)' % (F(o[1]), s.usrc(o[2]), s.usrc(o[3])), [cm])
        elif op.startswith('v_cvt_pkrtz_f16_f32'):
            return s.store(x, D, 'pkrtz(%s, %s)' % (F(o[1]), F(o[2])), [cm])
        elif op == 'v_cvt_pknorm_u16_f32':
            return s.store(x, D, 'pknorm_u16(%s, %s)' % (F(o[1]), F(o[2])), [cm])
        elif op.startswith('v_mov_b32'):
            return s.store(x, D, s.usrc(o[1], s0), [cm])
        elif op.startswith('v_cndmask_b32'):
            mk = 'm106' if (len(o) < 4 or o[3] in ('vcc_lo', 'vcc')) else s.mask_name(o[3])
            a, b = s.csrc(o[1], s0), s.csrc(o[2], s1)
            return s.store(x, D, '(%s ? %s : %s)' % (mk, b, a), [cm])
        elif op.startswith('v_and_b32'):
            return s.store(x, D, '(%s & %s)' % (s.usrc(o[1], s0), s.usrc(o[2], s1)), [cm])
        elif op.startswith('v_or_b32'):
            return s.store(x, D, '(%s | %s)' % (s.usrc(o[1], s0), s.usrc(o[2], s1)), [cm])
        elif op == 'v_or3_b32':
            return s.store(x, D, '(%s | %s | %s)' % (s.usrc(o[1]), s.usrc(o[2]), s.usrc(o[3])), [cm])
        elif op == 'v_and_or_b32':
            return s.store(x, D, '((%s & %s) | %s)' % (s.usrc(o[1]), s.usrc(o[2]), s.usrc(o[3])), [cm])
        elif op == 'v_lshl_or_b32':
            return s.store(x, D, '((%s << (%s & 31u)) | %s)' % (s.usrc(o[1]), s.usrc(o[2]), s.usrc(o[3])), [cm])
        elif op == 'v_bfi_b32':
            return s.store(x, D, '((%s & %s) | (~%s & %s))' % (s.usrc(o[1]), s.usrc(o[2]), s.usrc(o[1]), s.usrc(o[3])), [cm])
        elif op.startswith('v_lshlrev_b32'):
            return s.store(x, D, '(%s << (%s & 31u))' % (s.usrc(o[2], s1), s.usrc(o[1], s0)), [cm])
        elif op.startswith('v_add_nc_u32'):
            return s.store(x, D, '(%s + %s)' % (s.usrc(o[1], s0), s.usrc(o[2], s1)), [cm])
        elif op.startswith('v_sub_nc_u32'):
            return s.store(x, D, '(%s - %s)' % (s.usrc(o[1], s0), s.usrc(o[2], s1)), [cm])
        else:
            raise Exception('no soportada: %r' % x)
        return [cm] + s.vop(x, pre, D, e)

    def csrc(s, o, sel):
        """operando de v_cndmask: crudo, o con -/|.| (modificadores de coma flotante: el emulador los aplica como f32)"""
        if (o.startswith('-') and reg(o[1:].strip('|')) is not None) or o.startswith('|'):
            return 'U(%s)' % s.fsrc(o, sel)
        return s.usrc(o, sel)

    def table(s):
        return dict(name=s.name, ptrs=s.ptrs[1:], data=[(p, o, k) for k, (p, o) in enumerate(s.data_list)],
                    vs=[dict(ptr=v['ptr'], off=v['off'], kind=v['kind'], mode=v['mode'], ubo=v['ubo'], rowbytes=v['rowbytes'],
                             maxb=v['maxb'], fmt=v['fmt']) for v in s.vs],
                    tex=s.tex, ubo_dw=s.ubo_dw, ubo_s10=s.ubo_s10)
