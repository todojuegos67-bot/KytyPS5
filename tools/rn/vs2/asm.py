# Parser comun del desensamblado de llvm-mc (--show-encoding) de los VS de Demon's Souls (gfx1013).
import re

class Ins:
    def __init__(s, idx, pc, size, text):
        s.idx, s.pc, s.size, s.text = idx, pc, size, text
        m = re.match(r'(\S+)\s*(.*)$', text)
        s.op = m.group(1)
        rest = m.group(2)
        # operandos separados por comas al nivel superior ([v7, v33] es uno)
        ops, cur, depth = [], '', 0
        for ch in rest:
            if ch == '[': depth += 1
            if ch == ']': depth -= 1
            if ch == ',' and depth == 0:
                ops.append(cur.strip()); cur = ''
            else:
                cur += ch
        if cur.strip(): ops.append(cur.strip())
        # el ultimo operando puede llevar modificadores separados por espacios (idxen offset:16, dst_sel:..., clamp)
        s.mods = []
        if ops:
            parts = ops[-1].split()
            ops[-1] = parts[0]
            s.mods = parts[1:]
        # (v_mac_f32_e64 v38, v14, -v34 mul:2 / image_sample ... dmask:0x7 dim:...)
        s.ops = ops

    def mod(s, name):
        for m in s.mods:
            if m == name: return True
            if m.startswith(name + ':'): return m.split(':', 1)[1]
        return None

    def __repr__(s):
        return '%d: %s' % (s.idx + 1, s.text)


def parse(path):
    ins, pc = [], 0
    for line in open(path):
        m = re.match(r'\s*(.*?)\s*; encoding: \[(.*)\]', line)
        if not m: continue
        n = len(m.group(2).split(','))
        ins.append(Ins(len(ins), pc, n, m.group(1)))
        pc += n
    return ins


def branch_target(ins, i):
    m = re.match(r's_(cbranch_\w+|branch) (-?\d+)', ins[i].text)
    if not m: return None
    tgt = ins[i].pc + 4 + int(m.group(2)) * 4
    for j, x in enumerate(ins):
        if x.pc == tgt: return j
    raise Exception('destino no encontrado %r' % ins[i])


SREG = {'vcc_lo': 106, 'vcc_hi': 107, 'vcc': 106, 'm0': 124, 'exec': 126, 'exec_lo': 126, 'exec_hi': 127}


def reg(o):
    """('v'|'s', first, count) o None"""
    o = o.strip()
    m = re.match(r'^([vs])(\d+)$', o)
    if m: return (m.group(1), int(m.group(2)), 1)
    m = re.match(r'^([vs])\[(\d+):(\d+)\]$', o)
    if m: return (m.group(1), int(m.group(2)), int(m.group(3)) - int(m.group(2)) + 1)
    if o in SREG:
        n = 2 if o in ('vcc', 'exec') else 1
        return ('s', SREG[o], n)
    return None


INLINE_F = {'0.5': 0x3f000000, '-0.5': 0xbf000000, '1.0': 0x3f800000, '-1.0': 0xbf800000, '2.0': 0x40000000,
            '-2.0': 0xc0000000, '4.0': 0x40800000, '-4.0': 0xc0800000, '0.15915494': 0x3e22f983}


def const_bits(o):
    """bits de 32 de un literal / constante en linea, o None"""
    o = o.strip()
    if o in INLINE_F: return INLINE_F[o]
    if re.match(r'^-?0x[0-9a-fA-F]+$', o): return int(o, 16) & 0xffffffff
    if re.match(r'^-?\d+$', o): return int(o) & 0xffffffff
    return None
