# Traductor operacion por operacion de los VS "complejos" de las sombras (gfx1013, llvm-mc) a GLSL por carril
# (gpu_rn_vs2_*.vert) + la tabla de lo que el hilo del juego tiene que leer por draw (rn-vs2-tablas.h).
#
# Modelo por carril (un vertice = un carril del frente de onda):
#   - VGPR: uint vN; SGPR de datos: uint sN (vcc_lo = s106, vcc_hi = s107); mascaras de 64 bits (vcc, s[a:b], exec):
#     un bool por carril (m_N, ex). v_cmp escribe ex && cond (los carriles inactivos dejan 0, como GFX10).
#   - Las VALU solo escriben con ex. Las SALU (cargas escalares, s_mov) siempre (son uniformes).
#   - s_cbranch_execz: en un carril es no-op (la region saltada solo tiene VALU enmascaradas y cargas escalares
#     muertas detras; el traductor lo comprueba). s_cbranch_scc0 + s_branch: if/else uniforme.
#   - s_load: datos de la camara (lista[1], < 0x720) -> UBO de la camara (la vista de la cascada); otros datos -> UBO
#     por draw; punteros y descriptores (V#, T#, S#) no se emiten: los resuelve el hilo del juego.
#   - buffer_load con indice de fila (s10 + instancia): la fila la lee el hilo del juego y va en el UBO por draw;
#     con indice de vertice u otro: flujo copiado entero en el bufer de mallas (SSBO) con su V# (formato, OOB = 0).
import sys, re, json, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from asm import parse, branch_target, reg, const_bits

CAM_LIMIT = 0x720


class Tr:
    def __init__(s, path, name):
        s.ins = parse(path)
        s.name = name
        s.err = []
        s.analyze()

    # ---------------------------------------------------------------- estructura
    def analyze(s):
        I = s.ins
        # prologo NGG hasta el segundo 's_lshr_b64 exec, -1, vcc_lo'
        n = 0
        s.start = None
        for i, x in enumerate(I):
            if x.op == 's_lshr_b64' and x.ops[0] == 'exec':
                n += 1
                if n == 2:
                    s.start = i + 1
                    break
        assert s.start is not None
        # ramas
        s.skip = {}   # execz: i -> destino (no-op)
        s.ifs = {}    # scc0 en i: (then_ini, then_fin(excl, el s_branch), else_ini, else_fin)
        s.branch_of_if = set()
        s.neg = set()
        for i, x in enumerate(I):
            if x.op == 's_cbranch_execz':
                s.skip[i] = branch_target(I, i)
            elif x.op == 's_cbranch_scc1':
                # (12-09k) if uniforme sin else: el bloque [i+1, destino) se ejecuta con scc == 0
                t = branch_target(I, i)
                s.ifs[i] = (i + 1, t, t, t)
                s.neg.add(i)
            elif x.op == 's_cbranch_scc0':
                t = branch_target(I, i)
                assert I[t - 1].op == 's_branch', 'scc0 sin s_branch antes del destino'
                e = branch_target(I, t - 1)
                s.ifs[i] = (i + 1, t - 1, t, e)
                s.branch_of_if.add(t - 1)
            elif x.op in ('s_branch',) and i not in s.branch_of_if:
                pass
        for i, x in enumerate(I):
            if x.op == 's_branch':
                assert any(i == v[1] for v in s.ifs.values()), 's_branch suelto %r' % x
            if x.op.startswith('s_cbranch') and x.op not in ('s_cbranch_execz', 's_cbranch_scc0', 's_cbranch_scc1'):
                raise Exception('rama no soportada %r' % x)
        # brazo de cada instruccion (para dominancia): lista de (if, 'then'/'else')
        s.arm = [()] * len(I)
        for b, (t0, t1, e0, e1) in s.ifs.items():
            for k in range(t0, t1):
                s.arm[k] = s.arm[k] + ((b, 't'),)
            for k in range(e0, e1):
                s.arm[k] = s.arm[k] + ((b, 'e'),)
        s.check_skips()
        s.loads()
        s.vtags()

    def check_skips(s):
        # una region execz no puede cambiar exec ni mascaras vivas (s_mov exec / andn2 / saveexec) salvo cargas.
        I = s.ins
        for i, t in s.skip.items():
            for k in range(i + 1, t):
                x = I[k]
                if x.op.startswith('s_') and not (x.op.startswith('s_load') or x.op in ('s_waitcnt', 's_mov_b32', 's_bitcmp1_b32',
                                                                                     's_cbranch_scc0', 's_cbranch_scc1', 's_branch', 's_cbranch_execz', 's_cmp_lg_u32', 's_cmp_eq_u32')):
                    raise Exception('region execz %d->%d con SALU %r' % (i + 1, t + 1, x))
                if x.op == 's_mov_b32':
                    # dato escalar redefinido en la region: tiene que estar muerto o recargado despues (se comprueba en usos)
                    pass

    # ---------------------------------------------------------------- cargas escalares
    def loads(s):
        I = s.ins
        s.ptrs = [(None, None)]   # puntero 0 = la lista del draw (USER_DATA_GS_0/1 = s[8:9])
        s.ld = {}                 # i -> dict(dst, n, ptr, off)
        s.sdef = {8: ('ptr', 0, 0), 9: ('ptr', 0, 1)}  # registro -> (tipo, carga|puntero, dword)
        sdef_at = {}              # i -> copia de sdef antes de la instruccion (para resolver usos)
        cur = dict(s.sdef)
        defs_by_reg = {}          # reg -> lista de (i, descripcion) para dominancia
        for i, x in enumerate(I):
            sdef_at[i] = dict(cur)
            if x.op.startswith('s_load_dword'):
                d = reg(x.ops[0]); b = reg(x.ops[1])
                off = 0 if x.ops[2] == 'null' else int(x.ops[2], 16) if x.ops[2].startswith('0x') else int(x.ops[2])
                assert b[0] == 's' and b[2] == 2
                lo, hi = cur.get(b[1]), cur.get(b[1] + 1)
                assert lo and hi, 'base sin definir %r' % x
                # la base: dos dwords seguidos de la misma carga (o el puntero de usuario)
                if lo[0] == 'ptr':
                    assert hi == ('ptr', lo[1], 1), 'base rara %r' % x
                    pid = lo[1]
                else:
                    assert lo[0] == 'ld' and hi == ('ld', lo[1], lo[2] + 1) and lo[2] % 2 == 0, 'base rara %r' % x
                    j = lo[1]
                    s.check_dom(j, i)
                    key = (s.ld[j]['ptr'], s.ld[j]['off'] + 4 * lo[2])
                    if key not in s.ptrs: s.ptrs.append(key)
                    pid = s.ptrs.index(key)
                    s.ld[j].setdefault('as_ptr', set()).add(lo[2])
                s.ld[i] = dict(dst=d[1], n=d[2], ptr=pid, off=off, uses={})
                for k in range(d[2]):
                    cur[d[1] + k] = ('ld', i, k)
            elif x.op == 's_mov_b32' or (x.op in ('s_and_b32', 's_or_b32') and i >= s.start):
                d = reg(x.ops[0])
                cur[d[1]] = ('mov', i, 0)
            else:
                # escrituras escalares de mascara / otras
                if x.op in ('s_mov_b64', 's_and_saveexec_b64', 's_andn2_b64'):
                    d = reg(x.ops[0])
                    if d[1] < 126:
                        cur[d[1]] = ('mask', i, 0); cur[d[1] + 1] = ('mask', i, 1)
                if x.op.startswith('v_cmp') and not x.op.startswith('v_cmpx'):
                    d = reg(x.ops[0]) if '_sdwa' in x.op else ('s', 106, 1)
                    cur[d[1]] = ('mask', i, 0); cur[d[1] + 1] = ('mask', i, 1)
        s.sdef_at = sdef_at
        # usos de cada dword de cada carga
        for i, x in enumerate(I):
            if i < s.start: continue
            for kind, r in s.sgpr_uses(x):
                for k in range(r[2]):
                    dd = sdef_at[i].get(r[1] + k)
                    if dd is None or dd[0] != 'ld': continue
                    s.check_dom(dd[1], i)
                    s.ld[dd[1]]['uses'].setdefault(dd[2], set()).add(kind)
        # un dato escalar definido dentro de una region execz (que en el hardware se puede saltar entera) no puede usarse
        # detras de la region: en un carril se ejecuta siempre
        for i, x in enumerate(I):
            if i < s.start: continue
            for kind, r in s.sgpr_uses(x):
                for k in range(r[2]):
                    dd = sdef_at[i].get(r[1] + k)
                    if dd is None or dd[0] not in ('ld', 'mov'): continue
                    for a, t in s.skip.items():
                        if a < dd[1] < t and not (dd[1] < i < t):
                            raise Exception('dato de region execz usado fuera: %r -> %r' % (I[dd[1]], I[i]))
        # punteros: ya marcados (as_ptr)
        for j, L in s.ld.items():
            for k in L.get('as_ptr', ()):
                L['uses'].setdefault(k, set()).add('ptr')
                L['uses'].setdefault(k + 1, set()).add('ptr')
            for k, u in L['uses'].items():
                if len(u) > 1: raise Exception('uso mixto %r %r %r' % (I[j], k, u))

    def check_dom(s, d, u):
        ad, au = s.arm[d], s.arm[u]
        if ad and au[:len(ad)] != ad:
            raise Exception('definicion %r no domina el uso %r' % (s.ins[d], s.ins[u]))

    def sgpr_uses(s, x):
        """(tipo, reg) de los SGPR que la instruccion LEE como datos / descriptores"""
        out = []
        op = x.op
        if op in ('s_cmp_lg_u32', 's_cmp_eq_u32'):
            for q in x.ops[:2]:
                if q.startswith('s'): out.append(('data', reg(q)))
            return out
        if op.startswith('s_load') or op in ('s_waitcnt', 's_endpgm', 's_branch', 's_cbranch_execz', 's_cbranch_scc0', 's_cbranch_scc1', 's_nop',
                                             's_inst_prefetch', 's_sendmsg'):
            return out
        if op.startswith('buffer_load'):
            out.append(('vsharp', reg(x.ops[2])))
            return out
        if op.startswith('image_sample'):
            out.append(('tsharp', reg(x.ops[2])))
            out.append(('ssharp', reg(x.ops[3])))
            return out
        if op == 's_bitcmp1_b32':
            out.append(('data', reg(x.ops[0])))
            return out
        if op in ('s_and_b32', 's_or_b32'):
            for q in x.ops[1:3]:
                if q.startswith('s'): out.append(('data', reg(q)))
            return out
        if op in ('s_mov_b64', 's_and_saveexec_b64', 's_andn2_b64', 's_mov_b32'):
            return out  # (mascaras / literales)
        if op.startswith('v_cndmask'):
            srcs = x.ops[1:3]
        elif op.startswith('v_cmp'):
            srcs = x.ops[1:] if not op.startswith('v_cmpx') else x.ops
            if '_sdwa' in op and not op.startswith('v_cmpx'): srcs = x.ops[1:]
        else:
            srcs = x.ops[1:]
        for o in srcs:
            o2 = o.replace('-', '').replace('|', '')
            r = reg(o2)
            if r and r[0] == 's':
                out.append(('data', r))
        return out

    # ---------------------------------------------------------------- etiquetas de VGPR (indice de fila / vertice)
    def vtags(s):
        I = s.ins
        tag = {5: ('vid',), 8: ('iid',)}
        s.bl = {}  # i -> dict(kind='row'|'stream', mode)
        for i, x in enumerate(I):
            if i < s.start: continue
            op = x.op
            if op.startswith('buffer_load'):
                t = tag.get(reg(x.ops[1])[1], ('x',))
                s.bl[i] = dict(kind='row' if t[0] == 'row' else 'stream', mode=t[1] if t[0] == 'row' else None, itag=t[0])
            if op.startswith('v_add_nc_u32'):
                a, b = reg(x.ops[1]), reg(x.ops[2])
                d = reg(x.ops[0])
                if a and b and a[0] == 's' and a[1] == 10 and b == ('v', 8, 1):
                    tag[d[1]] = ('row', 'w0' if x.mod('src0_sel') == 'WORD_0' else 'full')
                    continue
            # cualquier otra escritura de VGPR -> sin etiqueta
            d = s.vdst(x)
            if d:
                for k in range(d[2]): tag[d[1] + k] = ('x',)

    def vdst(s, x):
        op = x.op
        if op.startswith('v_cmp') or op.startswith('s_') or op.startswith('exp'): return None
        if op.startswith('buffer_load') or op.startswith('image_sample') or op.startswith('v_'):
            return reg(x.ops[0])
        return None

    # ---------------------------------------------------------------- reparto del UBO por draw
    def layout(s):
        I = s.ins
        s.cam_ptr = s.ptrs.index((0, 8)) if (0, 8) in s.ptrs else -1
        s.data_slots = {}   # (ptr, off) -> dword del UBO
        s.data_list = []
        for j in sorted(s.ld):
            L = s.ld[j]
            for k, u in sorted(L['uses'].items()):
                if 'data' not in u: continue
                off = L['off'] + 4 * k
                if L['ptr'] == s.cam_ptr and off + 4 <= CAM_LIMIT: continue
                key = (L['ptr'], off)
                if key not in s.data_slots:
                    s.data_slots[key] = len(s.data_list)
                    s.data_list.append(key)
        n = len(s.data_list)
        # descriptores de bufer
        s.vs = []  # dict(ptr, off, kind, mode, ubo, rowbytes)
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
                s.vs.append(dict(ptr=key[0], off=key[1], kind=b['kind'], mode=b['mode'], rowbytes=0, fmt=x.op.startswith('buffer_load_format'),
                                 raw=not x.op.startswith('buffer_load_format'), maxb=0))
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
        for v in s.vs:
            if v['kind'] == 'stream':
                n = (n + 3) & ~3
                v['ubo'] = n
                n += 4
        s.ubo_s10 = n
        n += 1
        s.ubo_dw = (n + 3) & ~3
        # texturas
        s.tex = []
        tkey = {}
        for i, x in enumerate(I):
            if not x.op.startswith('image_sample'): continue
            dim = 3 if 'IMG_3D' in x.mod('dim') else 2 if x.mod('dim').endswith('IMG_2D') else None
            assert dim, 'dimension %r' % x
            rt, rs = reg(x.ops[2]), reg(x.ops[3])
            dt, ds = s.sdef_at[i][rt[1]], s.sdef_at[i][rs[1]]
            for k in range(8): assert s.sdef_at[i][rt[1] + k] == ('ld', dt[1], dt[2] + k)
            for k in range(4): assert s.sdef_at[i][rs[1] + k] == ('ld', ds[1], ds[2] + k)
            tk = (s.ld[dt[1]]['ptr'], s.ld[dt[1]]['off'] + 4 * dt[2], s.ld[ds[1]]['ptr'], s.ld[ds[1]]['off'] + 4 * ds[2], dim)
            if tk not in tkey:
                tkey[tk] = len(s.tex)
                s.tex.append(tk)
            s.bl[i] = dict(tex=tkey[tk])

    def load_dwords(s, x):
        op = x.op
        if op.startswith('buffer_load_format_'):
            return len(op.split('_')[-1])
        m = re.match(r'buffer_load_dword(x(\d))?$', op)
        return int(m.group(2)) if m.group(1) else 1

    # ---------------------------------------------------------------- emision GLSL
    def fsrc(s, o):
        """operando de 32 bits como float (con -, |.|)"""
        neg = o.startswith('-')
        if neg: o = o[1:]
        ab = o.startswith('|')
        if ab: o = o[1:-1]
        r = reg(o)
        if r:
            if r[0] == 'v': e = 'F(v%d)' % r[1]
            else: e = 'F(%s)' % s.sname(r[1])
        else:
            c = const_bits(o)
            assert c is not None, 'operando %r' % o
            e = 'F(0x%08xu)' % c
        if ab: e = 'abs(%s)' % e
        if neg: e = '(-%s)' % e
        return e

    def usrc(s, o):
        assert not o.startswith('-') and not o.startswith('|')
        r = reg(o)
        if r: return 'v%d' % r[1] if r[0] == 'v' else s.sname(r[1])
        c = const_bits(o)
        assert c is not None, o
        return '0x%08xu' % c

    def sname(s, n):
        return 's%d' % n

    def emit(s):
        s.layout()
        I = s.ins
        L = []
        w = L.append
        w('// GENERADO por tr.py desde vs-%s (llvm-mc -mcpu=gfx1013): NO EDITAR A MANO.' % s.name)
        w('// Por carril, operacion por operacion (v_mad/v_mac sin fusionar: precise; v_fma: fma).')
        nv = 64
        w('void vs2_main(uint vid) {')
        w('\tuint ' + ', '.join('v%d = 0u' % k for k in range(nv)) + ';')
        w('\tuint ' + ', '.join('s%d = 0u' % k for k in range(108)) + ';')
        w('\tbool ex = true, scc = false;')
        w('\tbool ' + ', '.join('m%d = false' % k for k in range(0, 108, 2)) + ';')
        w('\tv5 = vid;')
        w('\tv8 = 0u;')
        w('\ts10 = ubo(%d);' % s.ubo_s10)
        s.multi = any(x.op == 'exp' and (x.ops[0].startswith('param1') or (x.ops[0].startswith('param0') and x.ops[1:4] != ['off', 'off', 'off']))
                      for x in I)
        if s.multi:
            w('\tuvec4 p0v = uvec4(0u), p1v = uvec4(0u);')
        else:
            w('\tuint p0 = 0u;')
        w('\tvec4 pos = vec4(0.0, 0.0, 0.0, 1.0);')
        ind = 1
        ends = {}
        for b, (t0, t1, e0, e1) in s.ifs.items():
            ends.setdefault(t1, []).append(('else', b))
            ends.setdefault(e1, []).append(('end', b))
        for i in range(s.start, len(I)):
            for kind, b in ends.get(i, []):
                if kind == 'else':
                    ind -= 1
                    w('\t' * ind + '} else {')
                    ind += 1
                else:
                    ind -= 1
                    w('\t' * ind + '}')
            x = I[i]
            for line in s.ins_glsl(i, x):
                if line in ('{IF}', '{IFN}'):
                    w('\t' * ind + ('if (scc) {' if line == '{IF}' else 'if (!scc) {'))
                    ind += 1
                    continue
                w('\t' * ind + line)
        assert ind == 1
        w('\tvs2_out4(pos, p0v, p1v);' if s.multi else '\tvs2_out(pos, p0);')
        w('}')
        return '\n'.join(L) + '\n'

    def vop(s, x, expr_lines, dst, result, omod=None, clamp=False):
        """VALU flotante con resultado `result` (expresion float); con modificadores de salida"""
        lines = list(expr_lines)
        r = result
        if omod:
            lines.append('precise float om = %s * %s;' % (r, {'2': '2.0', '4': '4.0', '0.5': '0.5'}[omod]))
            r = 'om'
        if clamp:
            lines.append('float cl = clamp(%s, 0.0, 1.0);' % r)
            r = 'cl'
        lines.append('v%d = U(%s);' % (dst, r))
        return ['if (ex) { ' + ' '.join(lines) + ' }']

    def ins_glsl(s, i, x):
        op = x.op
        o = x.ops
        omod = x.mod('mul') or (x.mod('div') and '0.5')
        clamp = x.mod('clamp') is not None
        cm = '// %d: %s' % (i + 1, x.text)
        out = []
        if op in ('s_waitcnt', 's_endpgm', 's_inst_prefetch', 's_nop'):
            return []
        if op == 's_cbranch_execz':
            return [cm + '  (por carril: no-op)']
        if op == 's_branch':
            return []
        if op == 's_cbranch_scc0':
            return [cm, '{IF}']
        if op == 's_cbranch_scc1':
            return [cm, '{IFN}']
        if op in ('s_cmp_lg_u32', 's_cmp_eq_u32'):
            a, b = s.usrc(x.ops[0]), s.usrc(x.ops[1])
            return ['scc = (%s %s %s); %s' % (a, '!=' if op == 's_cmp_lg_u32' else '==', b, cm)]
        if op.startswith('s_load'):
            L = s.ld[i]
            lines = []
            for k in range(L['n']):
                u = L['uses'].get(k, set())
                if 'data' not in u: continue
                off = L['off'] + 4 * k
                rn = s.sname(L['dst'] + k)
                if L['ptr'] == s.cam_ptr and off + 4 <= CAM_LIMIT:
                    lines.append('%s = camu(0x%x);' % (rn, off))
                else:
                    lines.append('%s = ubo(%d);' % (rn, s.data_slots[(L['ptr'], off)]))
            return [cm] + lines if lines else []
        if op == 's_mov_b32':
            d = reg(o[0]); c = const_bits(o[1])
            assert c is not None
            return ['%s = 0x%08xu; %s' % (s.sname(d[1]), c, cm)]
        if op in ('s_and_b32', 's_or_b32'):
            d = reg(o[0])
            a, b = s.usrc(o[1]), s.usrc(o[2])
            return ['%s = %s %s %s; scc = %s != 0u; %s' % (s.sname(d[1]), a, '&' if op == 's_and_b32' else '|', b, s.sname(d[1]), cm)]
        if op == 's_mov_b64':
            d, a = reg(o[0]), reg(o[1])
            dn = 'ex' if d[1] == 126 else 'm%d' % d[1]
            an = 'ex' if a[1] == 126 else 'm%d' % a[1]
            return ['%s = %s; %s' % (dn, an, cm)]
        if op == 's_and_saveexec_b64':
            d, a = reg(o[0]), reg(o[1])
            return ['m%d = ex; ex = ex && m%d; %s' % (d[1], a[1], cm)]
        if op == 's_andn2_b64':
            d, a, b = reg(o[0]), reg(o[1]), reg(o[2])
            assert d[1] == 126 and b[1] == 126
            return ['ex = m%d && !ex; %s' % (a[1], cm)]
        if op == 's_bitcmp1_b32':
            r = reg(o[0]); bit = int(o[1])
            return ['scc = ((%s >> %du) & 1u) != 0u; %s' % (s.sname(r[1]), bit, cm)]
        if op == 'exp':
            tgt, first = o[0].split()
            o = [tgt, first] + o[1:]
            if tgt == 'pos0':
                return ['pos = vec4(%s, %s, %s, %s); %s' % tuple([s.fsrc(q) for q in o[1:5]] + [cm])]
            if tgt == 'param0' and o[2:] == ['off', 'off', 'off'] and not s.multi:
                return ['p0 = %s; %s' % (s.usrc(o[1]), cm)]
            if tgt in ('param0', 'param1'):
                # (12-09k) export de 4 componentes (01e5b430 / 51962496: pk de rel y UV, instancia): p0v / p1v
                cs = ['0u' if q == 'off' else s.usrc(q) for q in o[1:5]]
                return ['p%sv = uvec4(%s); %s' % (tgt[-1], ', '.join(cs), cm)]
            raise Exception('exp %r' % x)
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
                lines.append('if (ex) { uvec4 t = bfmt(%d, %s, %du); %s }' % (
                    v['ubo'], idx, b['off'], ' '.join('v%d = t[%d];' % (d[1] + k, k) for k in range(nd))))
            else:
                lines.append('if (ex) { uint ix = %s; %s }' % (idx, ' '.join('v%d = bdw(%d, ix, %du);' % (d[1] + k, v['ubo'], b['off'] + 4 * k) for k in range(nd))))
            return lines
        if op.startswith('image_sample'):
            b = s.bl[i]
            t = s.tex[b['tex']]
            d = reg(o[0])
            dm = int(x.mod('dmask'), 16)
            if o[1].startswith('['):
                cs = [q.strip() for q in o[1][1:-1].split(',')]
            else:
                a = reg(o[1])
                cs = ['v%d' % (a[1] + k) for k in range(a[2])]
            dim = t[4]
            cs = cs[:dim]
            coord = 'vec%d(%s)' % (dim, ', '.join('F(%s)' % c for c in cs))
            comps = [k for k in range(4) if dm >> k & 1]
            asg = ' '.join('v%d = U(r[%d]);' % (d[1] + j, k) for j, k in enumerate(comps))
            return [cm, 'if (ex) { vec4 r = tex%d(%s); %s }' % (b['tex'], coord, asg)]
        # ---------------- VALU
        if op.startswith('v_cmpx') or op.startswith('v_cmp'):
            cmpx = op.startswith('v_cmpx')
            srcs = o if cmpx else o[1:]
            m = re.match(r'v_cmpx?_(\w+?)_(f32|u32|i32)', op)
            cc, ty = m.group(1), m.group(2)
            if cc == 'class':
                cond = 'class_e(%s, %s)' % (s.fsrc(srcs[0]), s.usrc(srcs[1]))
            else:
                if ty == 'f32':
                    a, bb = s.fsrc(srcs[0]), s.fsrc(srcs[1])
                elif ty == 'u32':
                    a, bb = s.usrc(srcs[0]), s.usrc(srcs[1])
                else:
                    a, bb = 'int(%s)' % s.usrc(srcs[0]), 'int(%s)' % s.usrc(srcs[1])
                ops = {'lt': '<', 'gt': '>', 'le': '<=', 'ge': '>=', 'eq': '==', 'lg': '!=', 'ne': '!='}
                if cc in ops:
                    cond = '(%s %s %s)' % (a, ops[cc], bb)
                elif cc == 'nlt':
                    cond = '!(%s < %s)' % (a, bb)
                elif cc == 'ngt':
                    cond = '!(%s > %s)' % (a, bb)
                elif cc == 'nle':
                    cond = '!(%s <= %s)' % (a, bb)
                elif cc == 'nge':
                    cond = '!(%s >= %s)' % (a, bb)
                else:
                    raise Exception('cmp %r' % x)
            if cmpx:
                return ['ex = ex && %s; %s' % (cond, cm)]
            d = reg(o[0]) if '_sdwa' in op else ('s', 106, 2)
            return ['m%d = ex && %s; %s' % (d[1], cond, cm)]
        d = reg(o[0])
        assert d and d[0] == 'v', x
        D = d[1]
        F = s.fsrc
        e = None
        pre = []
        if op.startswith('v_mul_f32'):
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2]))]; e = 'r0'
        elif op.startswith('v_add_f32'):
            pre = ['precise float r0 = %s + %s;' % (F(o[1]), F(o[2]))]; e = 'r0'
        elif op.startswith('v_sub_f32'):
            pre = ['precise float r0 = %s - %s;' % (F(o[1]), F(o[2]))]; e = 'r0'
        elif op.startswith('v_subrev_f32'):
            pre = ['precise float r0 = %s - %s;' % (F(o[2]), F(o[1]))]; e = 'r0'
        elif op.startswith('v_mac_f32'):
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + F(v%d);' % D]; e = 'r1'
        elif op == 'v_mad_f32':
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + %s;' % F(o[3])]; e = 'r1'
        elif op == 'v_madak_f32':
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + %s;' % F(o[3])]; e = 'r1'
        elif op == 'v_madmk_f32':
            pre = ['precise float r0 = %s * %s;' % (F(o[1]), F(o[2])), 'precise float r1 = r0 + %s;' % F(o[3])]; e = 'r1'
        elif op == 'v_fma_f32':
            pre = ['float r0 = fma(%s, %s, %s);' % (F(o[1]), F(o[2]), F(o[3]))]; e = 'r0'
        elif op.startswith('v_max_f32'):
            e = 'fmax_e(%s, %s)' % (F(o[1]), F(o[2]))
        elif op.startswith('v_min_f32'):
            e = 'fmin_e(%s, %s)' % (F(o[1]), F(o[2]))
        elif op == 'v_min3_f32':
            e = 'fmin_e(fmin_e(%s, %s), %s)' % (F(o[1]), F(o[2]), F(o[3]))
        elif op == 'v_med3_f32':
            e = 'fmed3_e(%s, %s, %s)' % (F(o[1]), F(o[2]), F(o[3]))
        elif op.startswith('v_floor_f32'):
            e = 'floor(%s)' % F(o[1])
        elif op.startswith('v_fract_f32'):
            e = 'fract(%s)' % F(o[1])
        elif op.startswith('v_sqrt_f32'):
            e = 'sqrt(flush(%s))' % F(o[1])
        elif op.startswith('v_rsq_f32'):
            e = 'inversesqrt(flush(%s))' % F(o[1])
        elif op.startswith('v_rcp_f32'):
            e = '(1.0 / flush(%s))' % F(o[1])
        elif op.startswith('v_exp_f32'):
            e = 'exp2(flush(%s))' % F(o[1])
        elif op.startswith('v_log_f32'):
            e = 'log2(flush(%s))' % F(o[1])
        elif op.startswith('v_sin_f32'):
            e = 'sin_e(%s)' % F(o[1])
        elif op.startswith('v_cos_f32'):
            e = 'cos_e(%s)' % F(o[1])
        elif op.startswith('v_cvt_f32_f16'):
            e = 'f16tof32(%s)' % s.usrc(o[1])
        elif op.startswith('v_cvt_f32_u32'):
            sel = x.mod('src0_sel')
            src = s.usrc(o[1])
            if sel == 'WORD_0': src = '(%s & 0xffffu)' % src
            elif sel == 'WORD_1': src = '(%s >> 16u)' % src
            else: assert sel in (None, 'DWORD'), x
            e = 'float(%s)' % src
        elif re.match(r'v_cvt_f32_ubyte(\d)', op):
            k = int(re.match(r'v_cvt_f32_ubyte(\d)', op).group(1))
            e = 'float((%s >> %du) & 0xffu)' % (s.usrc(o[1]), 8 * k)
        elif op.startswith('v_cvt_u32_f32'):
            # (12-09k) Convert.cpp V_CVT_U32_F32: NaN o <= 0 -> 0, >= 2^32 -> 0xffffffff, si no trunc
            return ['if (ex) v%d = cvt_u32_f32_e(%s); %s' % (D, F(o[1]), cm)]
        elif op.startswith('v_lshl_or_b32'):
            return ['if (ex) v%d = (%s << (%s & 31u)) | %s; %s' % (D, s.usrc(o[1]), s.usrc(o[2]), s.usrc(o[3]), cm)]
        elif op.startswith('v_cvt_pkrtz_f16_f32'):
            return ['if (ex) v%d = pkrtz(%s, %s); %s' % (D, F(o[1]), F(o[2]), cm)]
        elif op.startswith('v_mov_b32'):
            return ['if (ex) v%d = %s; %s' % (D, s.usrc(o[1]), cm)]
        elif op.startswith('v_cndmask_b32'):
            assert o[3] in ('vcc_lo', 'vcc')
            return ['if (ex) v%d = m106 ? %s : %s; %s' % (D, s.usrc(o[2]), s.usrc(o[1]), cm)]
        elif op.startswith('v_and_b32'):
            return ['if (ex) v%d = %s & %s; %s' % (D, s.usrc(o[1]), s.usrc(o[2]), cm)]
        elif op.startswith('v_add_nc_u32'):
            a = s.usrc(o[1])
            if x.mod('src0_sel') == 'WORD_0': a = '(%s & 0xffffu)' % a
            else: assert x.mod('src0_sel') in (None, 'DWORD')
            assert x.mod('src1_sel') in (None, 'DWORD')
            return ['if (ex) v%d = %s + %s; %s' % (D, a, s.usrc(o[2]), cm)]
        else:
            raise Exception('no soportada: %r' % x)
        for sel in ('src0_sel', 'src1_sel', 'dst_sel'):
            if x.mod(sel) not in (None, 'DWORD') and not op.startswith('v_cvt_f32_u32'):
                raise Exception('sdwa no soportado %r' % x)
        return [cm] + s.vop(x, pre, D, e, omod, clamp)

    # ---------------------------------------------------------------- tabla para el hilo del juego
    def table(s):
        cam = s.cam_ptr
        T = dict(name=s.name, ptrs=s.ptrs[1:], cam_ptr=cam,
                 data=[(p, o, k) for k, (p, o) in enumerate(s.data_list)],
                 vs=[dict(ptr=v['ptr'], off=v['off'], kind=v['kind'], mode=v['mode'], ubo=v['ubo'], rowbytes=v['rowbytes'], maxb=v['maxb'], fmt=v['fmt'])
                     for v in s.vs],
                 tex=s.tex, ubo_dw=s.ubo_dw, ubo_s10=s.ubo_s10)
        return T


if __name__ == '__main__':
    t = Tr(sys.argv[1], sys.argv[2])
    sys.stdout.write(t.emit())
    sys.stderr.write(json.dumps(t.table(), indent=1) + '\n')
