# Casos aleatorios para comparar la traduccion (cuerpo GLSL compilado como C++ + RnVs2::Describir) con el interprete de
# referencia del frente de onda (wave.py) sobre una memoria del juego de mentira. Escribe <salida>/casos-<h8>.txt para
# prueba.cpp. Uso: casos.py <hash> <n casos> [salida, /tmp]. Datos plausibles (normales que no dan NaN, coordenadas que
# abren las dos ramas de cada textura 3D, algunos vertices fuera del V#, indices negativos en fd43f583) y cobertura: dice
# cuantas instrucciones vectoriales se ejecutaron con algun carril activo.
import sys, os, struct, random, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from wave import Wave, Mem, f2b

SE = os.path.dirname(os.path.abspath(__file__))
tablas = {T['name']: T for T in json.load(open(os.path.join(SE, 'tablas.json')))}


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def hbits(x):
    return int(np.frombuffer(np.float16(x).tobytes(), dtype=np.uint16)[0])


class Arena:
    def __init__(s):
        s.blocks = []
        s.next = 0x2_4000_0000

    def alloc(s, n, align=256):
        a = (s.next + align - 1) & ~(align - 1)
        s.next = a + n + 0x1000
        d = bytearray(n)
        s.blocks.append([a, d])
        return a, d


def put32(d, off, v):
    d[off:off + 4] = struct.pack('<I', v & 0xffffffff)


def put64(d, off, v):
    d[off:off + 8] = struct.pack('<Q', v)


def rot3(R, esc):
    """rotacion aleatoria (cuaternio normalizado) por una escala: lo que lleva una instancia del juego"""
    q = np.array([R.gauss(0, 1) for _ in range(4)]); q /= np.linalg.norm(q)
    w, x, y, z = q
    m = [[1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)],
         [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)],
         [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)]]
    return [[float(c) * esc for c in r] + [0.0] for r in m]


def vsharp(base, stride, nrec, fmt, sel=(4, 5, 6, 7)):
    w0 = base & 0xffffffff
    w1 = ((base >> 32) & 0xffff) | (stride << 16)
    w3 = sel[0] | (sel[1] << 3) | (sel[2] << 6) | (sel[3] << 9) | (fmt << 12)
    return [w0, w1, nrec, w3]


def fill_stream(R, d, fmt, nrec, stride, kind):
    """datos plausibles: posiciones float, normales/colores normalizados, UV"""
    for i in range(nrec):
        o = i * stride
        if fmt == 74:
            for k in range(3): put32(d, o + 4 * k, fbits(R.uniform(-2, 2) if kind != 128 else R.uniform(0.2, 0.8)))
        elif fmt == 77:
            for k in range(4): put32(d, o + 4 * k, fbits(R.uniform(-2, 2)))
        elif fmt in (29, 71):
            for k in range(2 if fmt == 29 else 4):
                d[o + 2 * k:o + 2 * k + 2] = struct.pack('<H', hbits(R.uniform(-1, 2)))
        else:
            for k in range(stride):
                d[o + k] = R.randrange(80, 176)


def build(h, R, variante):
    T = tablas[h]
    A = Arena()
    lista, L = A.alloc(64)
    ptr_addr = {0: lista}
    # bloques por puntero
    blocks = {}
    cam_ptr = T['cam_ptr']
    for k, (base, off) in enumerate(T['ptrs']):
        pid = k + 1
        size = 0xd00 if pid == cam_ptr else 0x200
        a, d = A.alloc(size)
        for j in range(0, size, 4):
            put32(d, j, fbits(R.uniform(-1, 1)))
        blocks[pid] = (a, d)
        # escribir el puntero en su base
        bb = blocks[base][1] if base != 0 else L
        put64(bb, off, a | (R.randrange(1 << 16) << 48))  # (bits altos basura: el VS usa 48)
        ptr_addr[pid] = a
    cam_src, CS = A.alloc(0x720)
    for j in range(0, 0x720, 4):
        put32(CS, j, fbits(R.uniform(-1, 1)))
    # camara: constantes que abren las ramas
    def cs(off, v): put32(CS, off, fbits(v))
    if cam_ptr > 0:
        put32(CS, 0x310, (1 << 10) if variante & 1 else 0)
        for o in (0x520, 0x524, 0x528):  # escala -> (0, 1) para mundo ~ [-3, 3] + posicion de instancia
            cs(o, R.uniform(0.08, 0.2) if variante & 2 else R.uniform(0.3, 0.9))
        for o in (0x530, 0x534, 0x538):
            cs(o, R.uniform(0.3, 0.7))
        for o in (0x540, 0x544, 0x548):
            cs(o, R.uniform(-4, -1))
        for o in (0x550, 0x554, 0x558):
            cs(o, R.uniform(1, 4))
        cs(0x300, R.uniform(0, 100))
    # V#
    n_vtx = R.choice([40, 64, 100])
    fmts = {16: (74, 12), 32: R.choice([(56, 4), (57, 4), (71, 8), (65, 8), (77, 16), (50, 4), (51, 4), (36, 4), (66, 8)]),
            64: R.choice([(29, 4), (23, 4), (64, 8), (24, 4)]),
            128: R.choice([(56, 4), (74, 12), (65, 8)]), 112: R.choice([(56, 4), (71, 8), (77, 16), (65, 8)]),
            0: (20, 4)}
    viento = h.startswith(('01e5', '5196'))
    if viento:  # (12-09p) los flujos que leen los VS de viento (por como los usa el ISA, vs-01e5b430.se 30..63)
        fmts = {16: (74, 12),  # posicion float
                32: (56, 4),  # xyz * 255 -> indice (b0 | b1 << 8 | b2 << 16) de otro vertice; w -> log2|w|
                64: (29, 4), 80: (23, 4),  # xy f16 y UV unorm (- 0.5)
                128: (56, 4)}  # eje x 2 - 1, |xyz| <= 1 (el VS saca w = sqrt(2 - |xyz|^2))
        b5 = blocks[5][1]  # constantes del viento (lista + 0x18): distancias > 0, intensidades moderadas
        for o, (lo, hi) in {0x24: (0.0, 1.0), 0x30: (0.5, 3.0), 0x34: (0.5, 3.0), 0x38: (0.1, 2.0),
                            0x50: (1.0, 30.0), 0x54: (0.0, 2.0), 0x58: (0.0, 2.0)}.items():
            put32(b5, o, fbits(R.uniform(lo, hi)))
    tex_ids = {}
    s10 = R.randrange(0, 90)
    for v in T['vs']:
        pid, off = v['ptr'], v['off']
        pa, pd = blocks[pid]
        if pid == cam_ptr and off < 0x720:
            raise Exception('V# en la camara copiada')
        if v['kind'] == 'row':
            stride = R.choice([48, 64]) if v['rowbytes'] <= 48 else (96 if v['rowbytes'] <= 96 else 128)
            nrec = 100
            a, d = A.alloc(stride * nrec)
            for i in range(nrec):
                o = i * stride
                for k in range(3): put32(d, o + 4 * k, fbits(R.uniform(-1, 1)))
                put32(d, o + 12, R.randrange(1 << 32))
                q = [R.uniform(-0.6, 0.6) for _ in range(3)]
                for k in range(3): put32(d, o + 16 + 4 * k, hbits(q[k]) | (R.randrange(1 << 16) << 16))
                put32(d, o + 28, R.randrange(1 << 32))
                for k in range(3): put32(d, o + 32 + 4 * k, hbits(R.uniform(0.5, 1.5)) | (R.randrange(1 << 16) << 16))
                for k in range(11, stride // 4): put32(d, o + 4 * k, fbits(R.uniform(-1, 1)))
                if h.startswith(('fd43', '4e6c', '7e27')):  # filas = matriz 3x4 float
                    for k in range(12): put32(d, o + 4 * k, fbits(R.uniform(-1, 1) if k % 4 != 3 else R.uniform(-2, 2)))
                if h.startswith(('01e5', '5196')):  # (12-09p) fila = matriz 3x4 actual + la del fotograma anterior (+48)
                    m = rot3(R, R.uniform(0.7, 1.3))
                    t = [R.uniform(-2, 2) for _ in range(3)]
                    for k in range(12): put32(d, o + 4 * k, fbits(m[k // 4][k % 4] if k % 4 != 3 else t[k // 4]))
                    for k in range(12):  # anterior: la misma algo movida (el VS resta las dos posiciones)
                        put32(d, o + 48 + 4 * k, fbits((m[k // 4][k % 4] if k % 4 != 3 else t[k // 4] + R.uniform(-0.05, 0.05))))
            w = vsharp(a, stride, nrec, 74)
        else:
            if pid == cam_ptr:  # (fd43: tabla de descompresion por indice negativo, en la camara)
                stride, nrec = 12, 64
                a, d = A.alloc(stride * nrec)
                for i in range(nrec):
                    put32(d, i * 12, R.randrange(0, n_vtx - 2))
                    put32(d, i * 12 + 4, R.randrange(1 << 32))
                    put32(d, i * 12 + 8, R.randrange(1 << 32))
                w = vsharp(a, stride, nrec, 20)
            else:
                fmt, stride = fmts.get(off, (56, 4))
                if off == 0 and h.startswith(('fd43', '4e6c')): fmt, stride = 20, 4  # (indices del triangulo: 32 UInt)
                nrec = n_vtx
                a, d = A.alloc(stride * nrec + 16)
                fill_stream(R, d, fmt, nrec, stride, off)
                if viento and off == 32:
                    for i in range(nrec): d[i * 4:i * 4 + 3] = bytes([(i + R.randrange(1, n_vtx)) % n_vtx, 0, 0])  # (otro vertice: el pivote)
                if viento and off == 128:
                    for i in range(nrec):
                        while True:
                            q = [R.randrange(0, 256) for _ in range(3)]
                            if sum((2 * c / 255 - 1) ** 2 for c in q) <= 1: break
                        d[i * 4:i * 4 + 3] = bytes(q)
                if viento and off == 64:
                    for i in range(nrec):
                        for k in range(2): d[i * 4 + 2 * k:i * 4 + 2 * k + 2] = struct.pack('<H', hbits(R.uniform(0, 1)))
                if off == 0 and h.startswith(('fd43', '4e6c')):
                    for i in range(nrec): put32(d, i * 4, R.randrange(0, n_vtx))
                sel = (4, 5, 6, 7) if R.random() < 0.7 else (4, 5, 6, 1)
                w = vsharp(a, stride, nrec, fmt, sel)
        for k in range(4): put32(pd, off + 4 * k, w[k])
    # T# / S#
    for k, (tp, to, sp, so, dim) in enumerate(T['tex']):
        ta, td = blocks[tp]
        sa, sd = blocks[sp]
        for j in range(8): put32(td, to + 4 * j, R.randrange(1 << 32))
        for j in range(4): put32(sd, so + 4 * j, R.randrange(1 << 32))
        tex_ids[(ta + to, sa + so)] = k
    # memoria que ve la GPU (lista[1] con la vista copiada) y la del juego (la de antes de la copia)
    mem_gpu = [[a, bytearray(d)] for a, d in A.blocks]
    if cam_ptr > 0:
        ca = blocks[cam_ptr][0]
        for b in mem_gpu:
            if b[0] == ca: b[1][0:0x720] = CS
    vids = [R.randrange(0, n_vtx) for _ in range(64)]
    for l in (5, 37): vids[l] = n_vtx + R.randrange(0, 8)  # (dos fuera del V#)
    # (12-09n) los casos impares sin indices negativos: los que sombras-puras dibuja (Vs2Draw manda al juego los que tienen)
    if h.startswith(('fd43', '4e6c')) and variante % 2 == 0:
        for l in range(0, 64, 3): vids[l] = 0x80000000 | R.randrange(0, 70)  # (camino de indice negativo)
    return A, lista, cam_src, s10, vids, mem_gpu, tex_ids


def main():
    h = sys.argv[1]
    n = int(sys.argv[2])
    out = open(os.path.join(sys.argv[3] if len(sys.argv) > 3 else '/tmp', 'casos-%s.txt' % h[:8]), 'w')
    W = Wave(os.path.join(SE, 'vs-%s.se' % h))
    cover = set()
    R = random.Random(1234)
    for c in range(n):
        A, lista, cam_src, s10, vids, mem_gpu, tex_ids = build(h, R, c)
        pos, p0, cv = W.run(Mem(mem_gpu), lista, s10, vids, tex_ids)
        cover |= cv
        out.write('caso %d %x %x %d %d\n' % (c, lista, cam_src, s10, len(A.blocks)))
        for a, d in A.blocks:
            out.write('bloque %x %d %s\n' % (a, len(d), bytes(d).hex()))
        out.write('vids %s\n' % ' '.join('%x' % v for v in vids))
        for l in range(64):
            pb = [int(f2b(np.array([pos[k][l]], dtype=np.float32))[0]) for k in range(4)]
            out.write('esperado %08x %08x %08x %08x %08x\n' % (pb[0], pb[1], pb[2], pb[3], int(p0[l]) if p0 is not None else 0))
    I = W.ins
    valu = [i for i, x in enumerate(I) if x.op.startswith('v_') or x.op.startswith('buffer') or x.op.startswith('image')]
    no = [I[i] for i in valu if i not in cover]
    print('%s: %d casos; instrucciones vectoriales ejecutadas con algun carril activo %d de %d; sin cubrir: %s' % (
        h, n, len(valu) - len(no), len(valu), [repr(x) for x in no][:12]))


if __name__ == '__main__':
    main()
