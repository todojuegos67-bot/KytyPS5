#!/usr/bin/env python3
# Modo PROHIBIDO GRABAR, textureCache.cpp (docs/MH-TEXTURAS.md, seccion "prohibido grabar").
# 1) Cobertura: toda funcion de TextureCache que graba (directa o transitivamente: EndRendering, Transit, clear*, barreras,
#    Flush/Wait del planificador, subidas Upload, copias, descargas, Defer*, SendCommandSync, Flush del anillo, rellenos)
#    tiene una guardia "// [PG]" ANTES de su primer punto que graba, o TODAS sus llamadas estan precedidas por una guardia
#    en la funcion que llama (y entonces solo se llega con el modo ya comprobado). Lo llamado desde otros archivos necesita
#    guardia propia. Sale 1 con la lista de lo no cubierto.
# 2) KYTY_MT=0: quitando las lineas "// [PG]" el archivo es byte a byte el de antes (--original <ruta o rev:ruta>).
# 3) --control N: quita la guardia N-esima y exige que la cobertura lo detecte.
import re, subprocess, sys

def funcs(lines):
    out, cur = [], None
    for i, l in enumerate(lines):
        m = re.match(r'^[A-Za-z].*?TextureCache::(\w+)\(', l)
        if m and not l.rstrip().endswith(';') and cur is None:
            cur = [m.group(1), i, None]
        if cur is not None and l.startswith('}'):
            cur[2] = i; out.append(tuple(cur)); cur = None
    return out

DIRECT = re.compile(r'EndRendering\(|[.>]Transit\(|clearColorImage|clearDepthStencilImage|pipelineBarrier|copyBuffer|copyImage|'
                    r'blitImage|m_scheduler\.Flush\(|m_scheduler\.Wait\(|DeferPriorityOperation|SendCommandSync|[.>]Upload\(|'
                    r'->Fill\(|CopyFrom\(|m_native_ring->Flush\(|SparseRellenar\(')

def analiza(text, externos):
    lines = text.split('\n')
    fs = funcs(lines)
    names = {f[0] for f in fs}
    call_re = {n: re.compile(r'(?<![\w:])' + n + r'\(') for n in names}
    def code(l): return l.split('//')[0] if '"' not in l.split('//')[0] else l
    graba = {}
    for n, a, b in fs:
        for i in range(a + 1, b):
            if DIRECT.search(code(lines[i])): graba.setdefault(n, i); break
    def guard_before(a, i): return any('// [PG]' in lines[k] for k in range(a + 1, i))
    owner = {n: (a, b) for n, a, b in fs}
    # Transitivo. Una llamada a una funcion "autoguardada" (guardia propia antes de su primer punto que graba) no graba
    # nada con el modo activo: no cuenta como punto en quien la llama.
    changed = True
    while changed:
        changed = False
        auto = {n for n, i in graba.items() if guard_before(owner[n][0], i)}
        for n, a, b in fs:
            for i in range(a + 1, b):
                c = code(lines[i])
                if DIRECT.search(c) or any(call_re[g].search(c) for g in graba if g != n and g not in auto):
                    if graba.get(n) != i and (n not in graba or i < graba[n]): graba[n] = i; changed = True
                    break
    auto = {n for n, i in graba.items() if guard_before(owner[n][0], i)}
    callers = {n: [] for n in graba}
    for m, ca, cb in fs:
        for i in range(ca + 1, cb):
            c = code(lines[i])
            for n in graba:
                if m != n and call_re[n].search(c): callers[n].append((m, ca, i))
    # Llamadas fuera de toda funcion de TextureCache (funciones libres, lambdas de callbacks): como de otro archivo.
    dentro = set()
    for m, ca, cb in fs: dentro.update(range(ca, cb + 1))
    libres = {n for n in graba for i, l in enumerate(lines) if i not in dentro and call_re[n].search(code(l))}
    externos = set(externos) | libres
    memo = {}
    def cubierta(n, pila=()):
        if n in auto: return True, ''
        if n in memo: return memo[n]
        if n in pila: return False, 'ciclo'
        if n in externos: r = (False, 'llamada desde otro archivo sin guardia propia')
        elif not callers[n]: r = (True, '')
        else:
            malos = [m for m, ca, i in callers[n] if not guard_before(ca, i) and not cubierta(m, pila + (n,))[0]]
            r = (not malos, 'llamadas sin guardia en ' + ','.join(sorted(set(malos))))
        memo[n] = r
        return r
    fallos = [(n, cubierta(n)[1]) for n in graba if not cubierta(n)[0]]
    return graba, fallos

def externos(root, names):
    out = set()
    for n in names:
        r = subprocess.run(['grep', '-rlE', r'[.>]' + n + r'\(', root + '/src', '--include=*.cpp', '--include=*.h'],
                           capture_output=True, text=True).stdout.split()
        if any(not p.endswith('textureCache.cpp') and not p.endswith('textureCache.h') for p in r): out.add(n)
    return out

def main():
    root = sys.argv[1]
    path = root + '/src/graphics/host_gpu/renderer/cache/textureCache.cpp'
    text = open(path).read()
    args = sys.argv[2:]
    if '--original' in args:
        ref = args[args.index('--original') + 1]
        orig = subprocess.run(['git', '-C', root, 'show', ref], capture_output=True, text=True).stdout
        for p, o in ((path, orig),):
            quitado = '\n'.join(l for l in text.split('\n') if '// [PG]' not in l)
            print('KYTY_MT=0 (sin lineas [PG]) == original:', quitado == o)
            if quitado != o: sys.exit(1)
        href = ref.replace('textureCache.cpp', 'textureCache.h')
        hpath = path.replace('.cpp', '.h')
        ho = subprocess.run(['git', '-C', root, 'show', href], capture_output=True, text=True).stdout
        hq = '\n'.join(l for l in open(hpath).read().split('\n') if '// [PG]' not in l)
        print('textureCache.h (sin lineas [PG]) == original:', hq == ho)
        if hq != ho: sys.exit(1)
    lines = text.split('\n')
    guardias = [i for i, l in enumerate(lines) if '// [PG]' in l and 'Necesita(' in l]
    if '--control' in args:
        k = int(args[args.index('--control') + 1])
        i = guardias[k]
        # quita la guardia (y su "if (Activo())" de la linea anterior si va partida)
        quitar = {i}
        if lines[i - 1].strip().startswith('if (Mt::Prohibido::Activo())') and lines[i - 1].rstrip().endswith('// [PG]'): quitar.add(i - 1)
        if 'return' not in lines[i]: quitar.add(i + 1)
        text = '\n'.join(l for j, l in enumerate(lines) if j not in quitar)
    if '--inyecta' in args:
        # control: un punto que graba SIN comprobacion al principio de la funcion pedida
        nombre = args[args.index('--inyecta') + 1]
        ls = text.split('\n')
        for n, a, b in funcs(ls):
            if n == nombre:
                j = a
                while not ls[j].rstrip().endswith('{'): j += 1
                ls.insert(j + 1, '\tm_scheduler.EndRendering(); // control sin comprobacion')
                break
        else: sys.exit('no existe ' + nombre)
        text = '\n'.join(ls)
    fs = funcs(text.split('\n'))
    graba, fallos = analiza(text, externos(root, {f[0] for f in fs}))
    print('funciones que graban:', len(graba), ' guardias:', len(guardias), ' sin cubrir:', len(fallos))
    for n, why in fallos: print('  SIN CUBRIR', n, '-', why)
    if '--lista' in args:
        for n in sorted(graba): print('  graba', n)
    sys.exit(1 if fallos else 0)

main()
