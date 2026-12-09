# Interprete de referencia de un frente de onda de 64 carriles (gfx10, semantica del EMULADOR para lo que el emulador hace
# a su manera: v_mad sin fusionar, sin/cos con su reduccion, entradas subnormales a cero en sqrt/rsq/rcp/exp/log, min/max
# por bits, formatos de bufer y fuera de rango de NormalizeFormatComponent). Independiente de tr.py: ejecuta el desensamblado
# con exec de verdad (s_cbranch_execz salta si exec == 0 en TODO el frente de onda), registros escalares de 32 bits,
# mascaras de 64 bits y memoria del juego de mentira.
import math, struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from fractions import Fraction
from asm import parse, branch_target, reg, const_bits

N = 64
f32 = np.float32


def b2f(u):
    return np.frombuffer(np.asarray(u, dtype=np.uint32).tobytes(), dtype=np.float32).copy()


def f2b(f):
    return np.frombuffer(np.asarray(f, dtype=np.float32).tobytes(), dtype=np.uint32).copy()


def sb2f(u):
    return struct.unpack('<f', struct.pack('<I', u & 0xffffffff))[0]


def round_f32_exact(fr):
    """Fraction -> float32 redondeado al par mas cercano (exacto)"""
    if fr == 0: return 0.0
    neg = fr < 0
    a = -fr if neg else fr
    e = a.numerator.bit_length() - a.denominator.bit_length()
    while Fraction(2) ** e > a: e -= 1
    while Fraction(2) ** (e + 1) <= a: e += 1
    if e < -126: e = -126
    q = a / (Fraction(2) ** (e - 23))  # mantisa con 23 bits fraccionarios
    n = q.numerator // q.denominator
    r = q - n
    if r > Fraction(1, 2) or (r == Fraction(1, 2) and n % 2 == 1): n += 1
    v = Fraction(n) * Fraction(2) ** (e - 23)
    x = float(v)
    if x > 3.4028234663852886e38: x = math.inf
    return -x if neg else x


def flush(x):
    b = f2b(x)
    a = b & 0x7fffffff
    m = (a != 0) & (a < 0x00800000)
    b = np.where(m, b & 0x80000000, b).astype(np.uint32)
    return b2f(b)


def f64map(fn, x):
    return np.array([f32(fn(float(v))) if math.isfinite(float(v)) or True else f32(0) for v in x], dtype=np.float32)


def safe(fn):
    def g(v):
        try:
            return fn(v)
        except (ValueError, OverflowError):
            return math.nan
    return g


def rsq_d(v):
    if v != v or v < 0: return math.nan
    if v == 0: return math.copysign(math.inf, v)
    if math.isinf(v): return 0.0
    return 1.0 / math.sqrt(v)


def fmax_e(l, r):
    lb, rb = f2b(l), f2b(r)
    lz, rz = (lb & 0x7fffffff) == 0, (rb & 0x7fffffff) == 0
    ln, rn = (lb & 0x7fffffff) > 0x7f800000, (rb & 0x7fffffff) > 0x7f800000
    ordv = np.where(l >= r, lb, rb)
    num = np.where(lz & rz, lb & rb, ordv)
    res = np.where(rn, lb, num)
    res = np.where(ln, rb, res)
    return b2f(res.astype(np.uint32))


def fmin_e(l, r):
    lb, rb = f2b(l), f2b(r)
    lz, rz = (lb & 0x7fffffff) == 0, (rb & 0x7fffffff) == 0
    ln, rn = (lb & 0x7fffffff) > 0x7f800000, (rb & 0x7fffffff) > 0x7f800000
    ordv = np.where(l < r, lb, rb)
    num = np.where(lz & rz, lb | rb, ordv)
    res = np.where(rn, lb, num)
    res = np.where(ln, rb, res)
    return b2f(res.astype(np.uint32))


def trig(x, keep):
    fl = np.floor(x)
    fr = (x - fl).astype(np.float32)
    ab = f2b(x) & 0x7fffffff
    big = (ab >= 0x4b000000) & (ab < 0x7f800000)
    r = np.where(big, f32(0), fr).astype(np.float32)
    if keep: r = np.where(ab == 0, x, r).astype(np.float32)
    return (r * f32(sb2f(0x40c90fdb))).astype(np.float32)


def h2f(h):
    h = int(h) & 0xffff
    return float(np.frombuffer(struct.pack('<H', h), dtype=np.float16)[0])


def rtz16(x):
    # v_cvt_pkrtz: media precision hacia cero (normales: mantisa truncada; subnormales de 16: hacia cero; |x| grande: max)
    b = int(f2b(np.array([x], dtype=np.float32))[0])
    sg = (b >> 16) & 0x8000
    e = (b >> 23) & 0xff
    m = b & 0x7fffff
    if e == 255:
        return sg | 0x7c00 | ((m >> 13) | 0x200) if m else sg | 0x7c00
    if e >= 143: return sg | 0x7bff
    if e > 112: return sg | ((e - 112) << 10) | (m >> 13)
    if e < 103: return sg
    return sg | ((m | 0x800000) >> (126 - e))


# --------------------------------------------------------------------------- formatos (BufferFormat.h, independiente)
TYPES8 = ['unorm', 'snorm', 'uscaled', 'sscaled', 'uint', 'sint']
TYPES7 = TYPES8 + ['float']
FMT = {}
k = 1
for t in TYPES8: FMT[k] = ('8', t); k += 1
for t in TYPES7: FMT[k] = ('16', t); k += 1
for t in TYPES8: FMT[k] = ('8_8', t); k += 1
for t in ['uint', 'sint', 'float']: FMT[k] = ('32', t); k += 1
for t in TYPES7: FMT[k] = ('16_16', t); k += 1
for t in TYPES7: FMT[k] = ('11_11_10', t); k += 1
for t in TYPES7: FMT[k] = ('10_11_11', t); k += 1
for t in TYPES8: FMT[k] = ('2_10_10_10', t); k += 1
for t in TYPES8: FMT[k] = ('10_10_10_2', t); k += 1
for t in TYPES8: FMT[k] = ('8_8_8_8', t); k += 1
for t in ['uint', 'sint', 'float']: FMT[k] = ('32_32', t); k += 1
for t in TYPES7: FMT[k] = ('16_16_16_16', t); k += 1
for t in ['uint', 'sint', 'float']: FMT[k] = ('32_32_32', t); k += 1
for t in ['uint', 'sint', 'float']: FMT[k] = ('32_32_32_32', t); k += 1
assert k == 78


def fmt_layout(f):
    lay, t = FMT[f]
    bits = [int(x) for x in lay.split('_')]
    packed = lay in ('11_11_10', '10_11_11', '2_10_10_10', '10_10_10_2')
    offs = []
    o = 0
    for b in bits:
        offs.append(o); o += b
    return bits, offs, packed, t


def decode_comp(mem, a, f, c):
    bits, offs, packed, t = fmt_layout(f)
    nb = bits[c]
    sg = t in ('sint', 'snorm', 'sscaled')
    if packed:
        w = mem.rd32(a)
        raw = (w >> offs[c]) & ((1 << nb) - 1)
    elif nb == 32:
        raw = mem.rd32(a + offs[c] // 8)
    else:
        ab = a + offs[c] // 8
        w = mem.rd32(ab & ~3)
        raw = (w >> ((ab & 3) * 8)) & ((1 << nb) - 1)
    if sg and raw >> (nb - 1) & 1: sraw = raw - (1 << nb)
    else: sraw = raw
    if t in ('uint',): return raw & 0xffffffff
    if t in ('sint',): return sraw & 0xffffffff
    if t == 'uscaled': return int(f2b(np.array([raw], dtype=np.float32))[0])
    if t == 'sscaled': return int(f2b(np.array([sraw], dtype=np.float32))[0])
    if t == 'unorm':
        v = f32(f32(raw) / f32((1 << nb) - 1))
        return int(f2b(np.array([v]))[0])
    if t == 'snorm':
        v = f32(f32(sraw) / f32((1 << (nb - 1)) - 1))
        v = max(v, f32(-1.0))
        return int(f2b(np.array([v], dtype=np.float32))[0])
    # float
    if nb == 32: return raw
    if nb == 16: return int(f2b(np.array([h2f(raw)], dtype=np.float32))[0])
    mb = 6 if nb == 11 else 5
    man = raw & ((1 << mb) - 1)
    ex = (raw >> mb) & 0x1f
    if ex == 31: return 0x7f800000 | (man << (23 - mb))
    if ex == 0:
        v = f32(f32(man) * f32(2.0 ** (1 - 15 - mb)))
        return int(f2b(np.array([v], dtype=np.float32))[0])
    return ((ex + 112) << 23) | (man << (23 - mb))


class Mem:
    def __init__(s, blocks):
        s.blocks = blocks  # lista de (base, bytearray)

    def rd(s, a, n):
        for b, d in s.blocks:
            if b <= a and a + n <= b + len(d): return bytes(d[a - b:a - b + n])
        raise Exception('lectura fuera 0x%x %d' % (a, n))

    def rd32(s, a):
        return struct.unpack('<I', s.rd(a, 4))[0]


def tex_fake(k, coords_bits):
    """textura de mentira: 4 floats en [0,1) de un hash de los bits de la coordenada (identico en la prueba C++)"""
    h = (0x9E3779B97F4A7C15 * (k + 1)) & 0xffffffffffffffff
    for c in coords_bits:
        h = ((h ^ c) * 0x100000001b3) & 0xffffffffffffffff
    out = []
    for i in range(4):
        z = (h + 0x9E3779B97F4A7C15 * (i + 1)) & 0xffffffffffffffff
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & 0xffffffffffffffff
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & 0xffffffffffffffff
        z = z ^ (z >> 31)
        out.append(f32((z >> 40) & 0xffffff) / f32(16777216.0))
    if len(coords_bits) == 3: out[3] = f32(f32(f32(123.0) + f32(out[3] * f32(8.0))) / f32(255.0))  # (12-09p) igual que TexFake
    return out


class Wave:
    def __init__(s, path):
        s.ins = parse(path)
        s.trace = None

    def run(s, mem, lista, s10, vids, tex_ids):
        """tex_ids: (direccion del T#, direccion del S#) -> indice de textura de mentira"""
        I = s.ins
        V = np.zeros((128, N), dtype=np.uint32)
        S = [0] * 128
        exec_ = np.ones(N, dtype=bool)
        vcc = np.zeros(N, dtype=bool)
        masks = {}  # registro par -> mascara (cuando un SGPR guarda una mascara)
        scc = False
        V[5] = np.array(vids, dtype=np.uint32)
        V[8] = 0
        S[8] = lista & 0xffffffff
        S[9] = lista >> 32
        S[10] = s10
        pos = None
        p0 = None
        cover = set()
        # direcciones de los descriptores cargados por s_load (para T#/S# y V#)
        sl_addr = {}
        i = 0
        # saltar el prologo NGG (hasta la segunda s_lshr_b64 exec)
        nlsh = 0
        while True:
            if I[i].op == 's_lshr_b64' and I[i].ops[0] == 'exec':
                nlsh += 1
                if nlsh == 2:
                    i += 1
                    break
            i += 1

        def vf(o):
            """operando float (con -, |.|) -> array float32 de 64"""
            neg = o.startswith('-')
            if neg: o = o[1:]
            ab = o.startswith('|')
            if ab: o = o[1:-1]
            r = reg(o)
            if r and r[0] == 'v':
                x = b2f(V[r[1]])
            elif r:
                x = np.full(N, sb2f(S[r[1]]), dtype=np.float32)
            else:
                x = np.full(N, sb2f(const_bits(o)), dtype=np.float32)
            if ab: x = np.abs(x)
            if neg: x = -x
            return x.astype(np.float32)

        def vu(o):
            r = reg(o)
            if r and r[0] == 'v': return V[r[1]].copy()
            if r: return np.full(N, S[r[1]], dtype=np.uint32)
            return np.full(N, const_bits(o), dtype=np.uint32)

        def mask_of(o):
            r = reg(o)
            if r[1] == 126: return exec_.copy()
            if r[1] == 106: return vcc.copy()
            return masks[r[1]].copy()

        def wr(d, val, m=None):
            m = exec_ if m is None else m
            old = V[d].copy()
            V[d] = np.where(m, val, V[d]).astype(np.uint32)
            if s.trace is not None:
                nn = ((V[d] & 0x7fffffff) > 0x7f800000) & ~((old & 0x7fffffff) > 0x7f800000) & m
                for l in np.nonzero(nn)[0]:
                    s.trace.setdefault(int(l), i)

        steps = 0
        while i < len(I):
            steps += 1
            assert steps < 100000
            x = I[i]
            op, o = x.op, x.ops
            nxt = i + 1
            if exec_.any(): cover.add(i)
            if op in ('s_waitcnt', 's_inst_prefetch', 's_nop'):
                pass
            elif op == 's_endpgm':
                break
            elif op == 's_cbranch_execz':
                if not exec_.any(): nxt = branch_target(I, i)
            elif op == 's_cbranch_scc0':
                if not scc: nxt = branch_target(I, i)
            elif op == 's_branch':
                nxt = branch_target(I, i)
            elif op.startswith('s_load_dword'):
                d = reg(o[0]); b = reg(o[1])
                off = 0 if o[2] == 'null' else int(o[2], 16)
                base = (S[b[1]] | (S[b[1] + 1] << 32)) & 0xffffffffffff
                n = d[2]
                data = mem.rd(base + off, 4 * n)
                for k in range(n):
                    S[d[1] + k] = struct.unpack('<I', data[4 * k:4 * k + 4])[0]
                    sl_addr[d[1] + k] = base + off + 4 * k
                masks.pop(d[1], None)
            elif op == 's_mov_b32':
                d = reg(o[0])
                S[d[1]] = const_bits(o[1])
                sl_addr.pop(d[1], None)
            elif op == 's_mov_b64':
                d = reg(o[0]); m = mask_of(o[1])
                if d[1] == 126: exec_ = m
                elif d[1] == 106: vcc = m
                else: masks[d[1]] = m
            elif op == 's_and_saveexec_b64':
                d = reg(o[0]); src = mask_of(o[1])
                masks[d[1]] = exec_.copy()
                exec_ = exec_ & src
            elif op == 's_andn2_b64':
                a = mask_of(o[1]); b = mask_of(o[2])
                exec_ = a & ~b
            elif op in ('s_and_b32', 's_or_b32', 's_xor_b32', 's_lshr_b32', 's_lshl_b32', 's_add_u32', 's_sub_u32', 's_mul_i32',
                        's_andn2_b32', 's_bfe_u32', 's_sub_i32'):  # (12-09n: escalares de 32 bits de 01e5b430 / 51962496)
                d = reg(o[0])
                def sv(q):
                    r = reg(q)
                    return S[r[1]] if r else const_bits(q)
                a, b = sv(o[1]), sv(o[2])
                if op == 's_and_b32': r_ = a & b
                elif op == 's_or_b32': r_ = a | b
                elif op == 's_xor_b32': r_ = a ^ b
                elif op == 's_andn2_b32': r_ = a & ~b
                elif op == 's_lshr_b32': r_ = a >> (b & 31)
                elif op == 's_lshl_b32': r_ = a << (b & 31)
                elif op == 's_add_u32': r_ = a + b
                elif op in ('s_sub_u32', 's_sub_i32'): r_ = a - b
                elif op == 's_mul_i32': r_ = a * b
                else: r_ = (a >> (b & 31)) & ((1 << ((b >> 16) & 0x7f)) - 1) if ((b >> 16) & 0x7f) < 32 else a >> (b & 31)
                if op == 's_add_u32': scc = r_ > 0xffffffff
                elif op == 's_sub_u32': scc = b > a
                elif op == 's_sub_i32': scc = False  # (desbordamiento con signo: no se usa)
                elif op != 's_mul_i32': scc = (r_ & 0xffffffff) != 0
                S[d[1]] = r_ & 0xffffffff
                sl_addr.pop(d[1], None)
            elif op == 's_cbranch_scc1':
                if scc: nxt = branch_target(I, i)
            elif op == 's_cmp_eq_u32' or op == 's_cmp_lg_u32':
                def sv2(q):
                    r = reg(q)
                    return S[r[1]] if r else const_bits(q)
                scc = (sv2(o[0]) == sv2(o[1])) == (op == 's_cmp_eq_u32')
            elif op == 's_bitcmp1_b32':
                scc = ((S[reg(o[0])[1]] >> int(o[1])) & 1) == 1
            elif op == 'exp':
                tgt, first = o[0].split()
                regs = [first] + o[1:]
                if tgt == 'pos0':
                    pos = [b2f(V[reg(q)[1]]).copy() for q in regs]
                elif tgt == 'param0':
                    p0 = V[reg(regs[0])[1]].copy()
            elif op.startswith('buffer_load'):
                d = reg(o[0]); vi = reg(o[1]); rs = reg(o[2])
                w = [S[rs[1] + k] for k in range(4)]
                base = (w[0] | ((w[1] & 0xffff) << 32))
                stride = (w[1] >> 16) & 0x3fff
                nrec = w[2]
                offs = int(x.mod('offset')) if x.mod('offset') else 0
                idx = V[vi[1]]
                fmtd = op.startswith('buffer_load_format')
                if fmtd:
                    nc = len(op.split('_')[-1])
                else:
                    import re as _re
                    mm = _re.match(r'buffer_load_dword(x(\d))?$', op)
                    nc = int(mm.group(2)) if mm.group(1) else 1
                res = np.zeros((nc, N), dtype=np.uint32)
                # (sombras19) dentro / fuera como el emulador: palabra < palabras de [base, base + tamano), tamano =
                # stride x registros o registros (bytes) con stride 0 (spirvEmitterMemory.cpp / ScalarBufferSize)
                size = nrec if stride == 0 else stride * nrec
                def en(ix, rel):
                    a_rel = (0 if stride == 0 else ix * stride) + rel
                    return (a_rel & ~3) + 4 <= size
                for l in range(N):
                    if not exec_[l]: continue
                    ix = int(idx[l])
                    a = base + ix * stride + offs
                    if not fmtd:
                        for k in range(nc):
                            res[k, l] = mem.rd32(a + 4 * k) if en(ix, offs + 4 * k) else 0
                    else:
                        f = (w[3] >> 12) & 0x7f
                        bits, offsl, packed, t = fmt_layout(f)
                        ncomp = len(bits)
                        for oc in range(nc):
                            sel = (w[3] >> (3 * oc)) & 7
                            if sel == 0: v = 0
                            elif sel == 1: v = 1 if t in ('uint', 'sint') else 0x3f800000
                            elif en(ix, offs + (0 if packed else offsl[(sel - 4) % ncomp] // 8)): v = decode_comp(mem, a, f, (sel - 4) % ncomp)
                            else: v = 0
                            res[oc, l] = v
                for k in range(nc): wr(d[1] + k, res[k])
            elif op.startswith('image_sample'):
                d = reg(o[0])
                if o[1].startswith('['):
                    cs = [reg(q.strip())[1] for q in o[1][1:-1].split(',')]
                else:
                    a = reg(o[1]); cs = [a[1] + k for k in range(a[2])]
                dim = 3 if 'IMG_3D' in x.mod('dim') else 2
                cs = cs[:dim]
                rt, rsm = reg(o[2]), reg(o[3])
                tid = tex_ids[(sl_addr[rt[1]], sl_addr[rsm[1]])]
                dm = int(x.mod('dmask'), 16)
                comps = [k for k in range(4) if dm >> k & 1]
                outs = np.zeros((len(comps), N), dtype=np.uint32)
                for l in range(N):
                    if not exec_[l]: continue
                    t4 = tex_fake(tid, [int(V[c][l]) for c in cs])
                    for j, k in enumerate(comps):
                        outs[j, l] = int(f2b(np.array([t4[k]], dtype=np.float32))[0])
                for j in range(len(comps)): wr(d[1] + j, outs[j])
            elif op.startswith('v_cmp'):
                cmpx = op.startswith('v_cmpx')
                srcs = o if cmpx else o[1:]
                import re as _re
                m = _re.match(r'v_cmpx?_(\w+?)_(f32|u32|i32)', op)
                cc, ty = m.group(1), m.group(2)
                if cc == 'class':
                    xv = vf(srcs[0]); mk = const_bits(srcs[1])
                    cond = np.zeros(N, dtype=bool)
                    for l in range(N):
                        b = int(f2b(np.array([xv[l]], dtype=np.float32))[0])
                        sgn = b >> 31; a = b & 0x7fffffff
                        if a > 0x7f800000: cls = 1 if (a & 0x400000) else 0
                        elif a == 0x7f800000: cls = 2 if sgn else 9
                        elif a >= 0x800000: cls = 3 if sgn else 8
                        elif a != 0: cls = 4 if sgn else 7
                        else: cls = 5 if sgn else 6
                        cond[l] = (mk >> cls) & 1 == 1
                else:
                    if ty == 'f32':
                        a, b = vf(srcs[0]), vf(srcs[1])
                    elif ty == 'u32':
                        a, b = vu(srcs[0]).astype(np.int64), vu(srcs[1]).astype(np.int64)
                    else:
                        a, b = vu(srcs[0]).astype(np.int32), vu(srcs[1]).astype(np.int32)
                    with np.errstate(invalid='ignore'):
                        cond = {'lt': a < b, 'gt': a > b, 'le': a <= b, 'ge': a >= b, 'nlt': ~(a < b)}[cc]
                cond = cond & exec_
                if cmpx:
                    exec_ = cond
                else:
                    dr = reg(o[0]) if '_sdwa' in op else ('s', 106, 2)
                    if dr[1] == 106: vcc = cond
                    else: masks[dr[1]] = cond
            elif op.startswith('v_'):
                d = reg(o[0])[1]
                omod = x.mod('mul')
                clamp = x.mod('clamp') is not None
                isf = True
                with np.errstate(all='ignore'):
                    if op.startswith('v_mul_f32'):
                        r = vf(o[1]) * vf(o[2])
                    elif op.startswith('v_add_f32'):
                        r = vf(o[1]) + vf(o[2])
                    elif op.startswith('v_sub_f32'):
                        r = vf(o[1]) - vf(o[2])
                    elif op.startswith('v_subrev_f32'):
                        r = vf(o[2]) - vf(o[1])
                    elif op.startswith('v_mac_f32'):
                        r = (vf(o[1]) * vf(o[2])).astype(np.float32) + b2f(V[d])
                    elif op in ('v_mad_f32', 'v_madak_f32', 'v_madmk_f32'):
                        r = (vf(o[1]) * vf(o[2])).astype(np.float32) + vf(o[3])
                    elif op == 'v_fma_f32':
                        a, b, c = vf(o[1]), vf(o[2]), vf(o[3])
                        r = np.array([round_f32_exact(Fraction(float(a[l])) * Fraction(float(b[l])) + Fraction(float(c[l])))
                                      if all(math.isfinite(float(q[l])) for q in (a, b, c)) else float(a[l]) * float(b[l]) + float(c[l])
                                      for l in range(N)], dtype=np.float32)
                    elif op.startswith('v_max_f32'):
                        r = fmax_e(vf(o[1]), vf(o[2]))
                    elif op.startswith('v_min_f32'):
                        r = fmin_e(vf(o[1]), vf(o[2]))
                    elif op == 'v_min3_f32':
                        r = fmin_e(fmin_e(vf(o[1]), vf(o[2])), vf(o[3]))
                    elif op == 'v_med3_f32':
                        a, b, c = vf(o[1]), vf(o[2]), vf(o[3])
                        mn = fmin_e(a, b); mn3 = fmin_e(mn, c); mx = fmax_e(a, b); hm = fmin_e(mx, c); md = fmax_e(mn, hm)
                        anyn = np.isnan(a) | np.isnan(b) | np.isnan(c)
                        r = np.where(anyn, mn3, md)
                    elif op.startswith('v_floor_f32'):
                        r = np.floor(vf(o[1]))
                    elif op.startswith('v_fract_f32'):
                        a = vf(o[1]); r = (a - np.floor(a)).astype(np.float32)
                    elif op.startswith('v_sqrt_f32'):
                        r = np.sqrt(flush(vf(o[1])))
                    elif op.startswith('v_rsq_f32'):
                        r = np.array([f32(rsq_d(float(q))) for q in flush(vf(o[1]))], dtype=np.float32)
                    elif op.startswith('v_rcp_f32'):
                        r = (f32(1.0) / flush(vf(o[1]))).astype(np.float32)
                    elif op.startswith('v_exp_f32'):
                        r = np.array([f32(safe(lambda v: 2.0 ** v)(float(q))) for q in flush(vf(o[1]))], dtype=np.float32)
                    elif op.startswith('v_log_f32'):
                        r = np.array([f32(safe(lambda v: math.log2(v) if v > 0 else (-math.inf if v == 0 else math.nan))(float(q))) for q in flush(vf(o[1]))], dtype=np.float32)
                    elif op.startswith('v_sin_f32'):
                        r = np.array([f32(safe(math.sin)(float(q))) for q in trig(vf(o[1]), True)], dtype=np.float32)
                    elif op.startswith('v_cos_f32'):
                        r = np.array([f32(safe(math.cos)(float(q))) for q in trig(vf(o[1]), False)], dtype=np.float32)
                    elif op.startswith('v_cvt_f32_f16'):
                        r = np.array([f32(h2f(q)) for q in vu(o[1])], dtype=np.float32)
                    elif op.startswith('v_cvt_f32_u32'):
                        u = vu(o[1]); sel = x.mod('src0_sel')
                        if sel == 'WORD_0': u = u & 0xffff
                        elif sel == 'WORD_1': u = u >> 16
                        r = u.astype(np.float32)
                    elif op.startswith('v_cvt_f32_ubyte'):
                        k = int(op[len('v_cvt_f32_ubyte')])
                        r = ((vu(o[1]) >> (8 * k)) & 0xff).astype(np.float32)
                    elif op.startswith('v_cvt_pkrtz_f16_f32'):
                        a, b = vf(o[1]), vf(o[2])
                        r = np.array([rtz16(a[l]) | (rtz16(b[l]) << 16) for l in range(N)], dtype=np.uint32); isf = False
                    elif op.startswith('v_cvt_u32_f32'):  # (12-09n) NaN -> 0, satura a [0, 2^32-1], trunca
                        a = vf(o[1]).astype(np.float64)
                        r = np.where(np.isnan(a), 0, np.clip(np.trunc(np.nan_to_num(a, nan=0.0)), 0, 4294967295)).astype(np.uint64).astype(np.uint32); isf = False
                    elif op == 'v_lshl_or_b32':  # (12-09n)
                        r = (((vu(o[1]).astype(np.uint64) << (vu(o[2]) & 31).astype(np.uint64)) & 0xffffffff).astype(np.uint32) | vu(o[3])).astype(np.uint32); isf = False
                    elif op.startswith('v_mov_b32'):
                        r = vu(o[1]); isf = False
                    elif op.startswith('v_cndmask_b32'):
                        r = np.where(vcc, vu(o[2]), vu(o[1])).astype(np.uint32); isf = False
                    elif op.startswith('v_and_b32'):
                        r = (vu(o[1]) & vu(o[2])).astype(np.uint32); isf = False
                    elif op.startswith('v_add_nc_u32'):
                        a = vu(o[1])
                        if x.mod('src0_sel') == 'WORD_0': a = a & 0xffff
                        r = ((a.astype(np.uint64) + vu(o[2]).astype(np.uint64)) & 0xffffffff).astype(np.uint32); isf = False
                    else:
                        raise Exception('wave: no soportada %r' % x)
                    if isf:
                        r = r.astype(np.float32)
                        if omod: r = (r * f32(float(omod))).astype(np.float32)
                        if clamp: r = np.clip(r, f32(0), f32(1)).astype(np.float32)
                        r = f2b(r)
                wr(d, r)
            else:
                raise Exception('wave: no soportada %r' % x)
            i = nxt
        return pos, p0, cover
