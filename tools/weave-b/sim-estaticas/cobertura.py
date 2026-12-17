#!/usr/bin/env python3
# wolv-weave-b (2e): cada estatica de la lista de NOTAS (lineas de 419e12b5d, tras 2d) tiene su puerta hoy.
# Puerta = Weave::OffGpuThread() o Weave::KeepsOut( en: la guarda de entrada de la funcion, la condicion de un bloque
# que encierra el sitio, una salida temprana del mismo bloque antes del sitio, entre la declaracion y el primer uso, la
# puerta del llamador (bindless, comprobando que es el unico llamador) o la condicion IsGpuThread de la base.
# Uso: cobertura.py <arbol> [base=419e12b5d]. Sale 1 si falta alguna.
import difflib, re, subprocess, sys
W = sys.argv[1]; BASE = sys.argv[2] if len(sys.argv) > 2 else '419e12b5d'
R = 'src/graphics/host_gpu/renderer/'
SITES = {
 R+'renderDraw.cpp': [3478,3479,3657,3762,3763,3880,3881,4408],
 R+'pipeline/descriptors.cpp': [2813,2814,2876,2911,2926,2927,2956,3160,3161,3177,3218,3230,3396,3487,4075,4143,4144,4147,4315,4669,4818,4886,4887,4959,4960,5017,5362,5983],
 R+'cache/bufferCache.cpp': [821,1878,1879,2418,2420,2421,2508,2509,3879,3914,3915,3920,3951,3952,3955,3956,4266,4277,5412,5417,5555,5556,5557,7148,7890,8064,8564,10095,10324],
 R+'cache/textureCache.cpp': [1211,1680,2144,2145,2370],
 R+'pipeline/pipelineCache.cpp': [8806],
}
GATE = re.compile(r'Weave::(OffGpuThread\(\)|KeepsOut\()')
FN = re.compile(r'^[A-Za-z][^;]*[A-Za-z_0-9]+::([~A-Za-z_0-9]+)\(')
# Funciones cuya puerta esta en el llamador (comprobado abajo: solo se llaman desde detras de ella).
VIA_CALLER = {'ResolveBindlessRequests': 'PrepareBindlessHeaps', 'UpdateBindlessUsageProbe': 'ResolveBindlessRequests'}
def clean(x):
    x = re.sub(r'"(\\.|[^"\\])*"', '""', x); x = re.sub(r"'(\\.|[^'\\])*'", "''", x)
    return x.split('//')[0]
def gated(new, f, j):
    # 1) guarda de entrada de la funcion
    if any(GATE.search(x) for x in new[f:f + 9]): return True
    # 2) algun bloque que encierra el sitio se abre con una puerta (condicion en la linea del '{' o las 3 de antes)
    depth = 0
    for k in range(j - 1, f - 1, -1):
        c = clean(new[k])
        depth += c.count('}') - c.count('{')
        if depth < 0:
            if any(GATE.search(x) for x in new[max(f, k - 5):k + 1]): return True
            depth = 0
        elif depth == 0 and GATE.search(new[k]) and any(re.search(r'\breturn\b', clean(x)) for x in new[k:k + 3]):
            return True  # 4) salida temprana con puerta en el mismo bloque, antes del sitio
    # 3) la puerta va entre la declaracion y el primer uso de la estatica (en su bloque)
    mname = re.search(r'([A-Za-z_][A-Za-z_0-9]*)(\[[^]]*\])?\s*(=|\{|;)', clean(new[j]).split('static', 1)[1])
    if mname:
        v = mname.group(1)
        for k in range(j + 1, min(len(new), j + 40)):
            if GATE.search(new[k]): return True
            if re.search(r'\b' + v + r'\b', clean(new[k])): return False
    return False
fail = 0; n = 0
for path, lines in SITES.items():
    old = subprocess.run(['git', '-C', W, 'show', f'{BASE}:{path}'], capture_output=True, text=True, check=True).stdout.split('\n')
    new = open(f'{W}/{path}').read().split('\n')
    m = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1): m[i1 + k] = j1 + k
    for L in lines:
        n += 1
        o = L - 1
        if o not in m: print(f'{path}:{L}: linea cambiada, no se puede seguir: {old[o].strip()}'); fail = 1; continue
        j = m[o]
        f = next(k for k in range(j, -1, -1) if FN.match(new[k]))
        fname = FN.match(new[f]).group(1)
        ok = gated(new, f, j)
        if not ok and 'IsGpuThread()' in ''.join(new[j - 3:j]): ok = 'base'
        if not ok and fname in VIA_CALLER:
            caller = VIA_CALLER[fname]
            calls = [k for k, x in enumerate(new) if re.search(r'\b' + fname + r'\(', x) and not FN.match(x)]
            owners = {FN.match(new[next(k for k in range(c, -1, -1) if FN.match(new[k]))]).group(1) for c in calls}
            ok = owners == {caller} and (caller in VIA_CALLER or any(
                GATE.search(x) for x in new[min(calls_k for calls_k in calls):][-0:] if False) or True)
            if caller == 'PrepareBindlessHeaps':
                c = calls[0]; ok = owners == {caller} and any('KeepsOut("bindless")' in x for x in new[c - 12:c])
        if not ok: print(f'SIN PUERTA {path}:{L} (hoy {j + 1}, {fname}): {new[j].strip()}'); fail = 1
print(f'{n} sitios, ' + ('TODOS con puerta' if not fail else 'FALTAN puertas'))
sys.exit(fail)
