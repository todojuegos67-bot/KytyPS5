#!/usr/bin/env python3
# wolv-weave-b (2f): grafo de llamadas REAL (IR de clang -O0 -fexceptions de cada .cpp, ir.sh) para dos preguntas:
#  1. Que .cpp tienen marcos entre un throw del weave (Weave::Refuse, CommandScheduler::RefuseRecorder) y el catch del
#     worker (WeaveDrawPacket): esos necesitan -fexceptions en Linux/mingw (si no, el unwinder cruza sin destructores:
#     candados cogidos, scopes sin cerrar). Y que funciones noexcept hay en esos caminos (std::terminate).
#  2. Inventario de los manejadores PM4 que recorre el worker: lo que escriben en globales no atomicas (estado
#     compartido), estaticas locales, globales del hilo GPU que leen, y llamadas indirectas (no seguidas).
# Uso: python3 -I grafo.py <dir con .ll> <modo: eh|pm4> [raices...]
import os, re, subprocess, sys, collections

irdir, mode = sys.argv[1], sys.argv[2]
DEF = re.compile(r'^define [^@]*@("?[^"(]+"?|[^ (]+)\(')
CALL = re.compile(r'\b(?:call|invoke)\b[^@%]*?(?:@("[^"]+"|[\w.$]+)|(%[\w.]+))\(')
STORE = re.compile(r'^\s*store (?!atomic)(?:volatile )?[^,]+, ptr (?:getelementptr[^@]*)?@("[^"]+"|[\w.$]+)')
TLS = re.compile(r'^@("[^"]+"|[\w.$]+) = .*\bthread_local\b')
GLOBAL = re.compile(r'^@("[^"]+"|[\w.$]+) = ')

funcs = {}          # nombre mangled -> (modulo, set(callees), indirect, stores, terminate, nounwind_attr)
defined_in = collections.defaultdict(set)
tls = set()
for fn in sorted(os.listdir(irdir)):
    if not fn.endswith('.ll'):
        continue
    mod = fn[:-3]
    cur = None
    with open(os.path.join(irdir, fn), errors='replace') as f:
        for line in f:
            if cur is None:
                m = TLS.match(line)
                if m:
                    tls.add(m.group(1).strip('"'))
                    continue
                m = DEF.match(line)
                if m:
                    name = m.group(1).strip('"')
                    linkonce = 'linkonce' in line.split('@')[0] or 'weak' in line.split('@')[0]
                    cur = name
                    rec = funcs.get(name)
                    if rec is None or not linkonce:
                        rec = {'mod': mod, 'calls': set(), 'ind': 0, 'stores': set(), 'term': False,
                               'linkonce': linkonce, 'mods': set(), 'invokes': [], 'termblocks': set()}
                        funcs[name] = rec
                    rec['mods'].add(mod)
                    defined_in[name].add(mod)
                    body = rec
                    block = 'entry'
                    pending = None
                continue
            if line.startswith('}'):
                cur = None
                continue
            lm = re.match(r'^([\w.$-]+):', line)
            if lm:
                block = lm.group(1)
            im = re.search(r'\binvoke\b[^@%]*?@("[^"]+"|[\w.$]+)\(', line)
            if im:
                pending = im.group(1).strip('"')
            um = re.search(r'unwind label %([\w.$-]+)', line)
            if um and pending is not None:
                body['invokes'].append((pending, um.group(1)))
                pending = None
            if '__clang_call_terminate' in line and 'declare' not in line:
                body['termblocks'].add(block)
            for m in CALL.finditer(line):
                if m.group(1):
                    callee = m.group(1).strip('"')
                    if callee.startswith('llvm.') and callee != 'llvm.threadlocal.address.p0':
                        continue
                    body['calls'].add(callee)
                else:
                    if 'asm' not in line:
                        body['ind'] += 1
            m = STORE.match(line)
            if m:
                body['stores'].add(m.group(1).strip('"'))
            if '__clang_call_terminate' in line:
                body['term'] = True

names = list(funcs)
dem = {}
out = subprocess.run(['llvm-cxxfilt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
for n, d in zip(names, out):
    dem[n] = d

def find(pattern):
    r = re.compile(pattern)
    return [n for n in names if r.search(dem[n])]

def reach(roots, stop=lambda n: False):
    seen, todo = set(), list(roots)
    while todo:
        n = todo.pop()
        if n in seen or n not in funcs:
            continue
        seen.add(n)
        if stop(n):
            continue
        todo += [c for c in funcs[n]['calls'] if c not in seen]
    return seen

if mode == 'eh':
    roots = find(r'^Weave::DrawBodies::|^Libs::Graphics::CpOp|^Libs::Graphics::HwCtx|^Libs::Graphics::HwSh|^Libs::Graphics::HwUc')
    if len(sys.argv) > 3:
        roots = find(sys.argv[3])
    throwers = set(find(r'^Weave::Refuse\(|^Libs::Graphics::CommandScheduler::RefuseRecorder\('))
    # (Los demas __cxa_throw del arbol, como ResourceTracking::Fail, se cogen dentro de su propio fichero.)
    fwd = reach(roots)
    # inversa: quien llega a un throw
    rev = collections.defaultdict(set)
    for n in fwd:
        for c in funcs[n]['calls']:
            rev[c].add(n)
    path, todo = set(), [t for t in throwers if t in fwd]
    while todo:
        n = todo.pop()
        if n in path:
            continue
        path.add(n)
        todo += list(rev[n])
    mods = collections.Counter()
    for n in path:
        if not funcs[n]['linkonce']:
            mods[funcs[n]['mod']] += 1
    print(f'raices {len(roots)}; alcanzables {len(fwd)}; lanzan {len([t for t in throwers if t in fwd])}; '
          f'en camino al throw {len(path)}')
    print('== .cpp con marcos en el camino (necesitan -fexceptions):')
    for m, c in sorted(mods.items()):
        print(f'  {m}: {c}')
    print('== funciones inline/plantilla en el camino (copias COMDAT; mods que las emiten):')
    lk = collections.Counter()
    for n in path:
        if funcs[n]['linkonce']:
            for m in defined_in[n]:
                lk[m] += 1
    for m, c in sorted(lk.items()):
        print(f'  {m}: {c}')
    print('== llamadas del camino cuyo unwind va a std::terminate (noexcept o destructor): un throw ahi aborta:')
    bad = 0
    for n in sorted(path, key=lambda x: dem[x]):
        for callee, label in funcs[n]['invokes']:
            if callee in path and label in funcs[n]['termblocks']:
                bad += 1
                print(f'  {dem[n][:140]}  [{funcs[n]["mod"]}] -> {dem.get(callee, callee)[:80]}')
    print('  total', bad)
    print('== llamadas indirectas en el camino (no seguidas):', sum(funcs[n]['ind'] for n in path))
elif mode == 'pm4':
    roots = find(sys.argv[3])
    stop_re = re.compile(sys.argv[4]) if len(sys.argv) > 4 else None
    fwd = reach(roots, stop=lambda n: stop_re is not None and stop_re.search(dem[n]) is not None)
    print(f'raices {len(roots)}; alcanzables {len(fwd)}')
    for n in sorted(fwd, key=lambda x: dem[x]):
        f = funcs[n]
        shared = sorted(s for s in f['stores'] if s not in tls)
        tlsw = sorted(s for s in f['stores'] if s in tls)
        guards = sorted(c for c in f['calls'] if c.startswith('__cxa_guard_acquire'))
        if shared or f['ind']:
            d = dem[n]
            print(f'{d[:160]}  [{f["mod"]}]')
            for s in shared:
                print(f'    ESCRIBE global {subprocess.run(["llvm-cxxfilt", s], capture_output=True, text=True).stdout.strip()[:140]}')
            if f['ind']:
                print(f'    indirectas {f["ind"]}')
    print('== no definidas en los .ll (externas):')
    ext = set()
    for n in fwd:
        for c in funcs[n]['calls']:
            if c not in funcs and not c.startswith('llvm.') and not c.startswith('_Unwind'):
                ext.add(c)
    print(' ', len(ext))

if mode == 'frontera':
    # Las llamadas que salen de la capa del procesador de comandos (los .cpp de sys.argv[4]) hacia fuera, desde lo
    # alcanzable por las raices sin salir de la capa: cada una es una decision (pura, puerta o deuda del empalme).
    roots = find(sys.argv[3])
    layer = re.compile(sys.argv[4])
    stop = re.compile(sys.argv[5]) if len(sys.argv) > 5 else None
    inside = lambda n: layer.search(funcs[n]['mod']) is not None and not funcs[n]['linkonce']
    seen, todo, edges = set(), list(roots), collections.defaultdict(set)
    while todo:
        n = todo.pop()
        if n in seen or n not in funcs:
            continue
        seen.add(n)
        for c in funcs[n]['calls']:
            if c in funcs and inside(c) and not (stop and stop.search(dem[c])):
                todo.append(c)
            else:
                edges[c].add(n)
    print(f'raices {len(roots)}; funciones de la capa alcanzadas {len(seen)}')
    for n in sorted(seen, key=lambda x: dem[x]):
        sh = sorted(s for s in funcs[n]['stores'] if s not in tls)
        for s in sh:
            print(f'ESCRIBE {s}  en {dem[n][:110]}')
    for c in sorted(edges, key=lambda x: dem.get(x, x)):
        d = dem.get(c, subprocess.run(['llvm-cxxfilt', c], capture_output=True, text=True).stdout.strip())
        if re.match(r'^(std::|__cxa|_Unwind|llvm\.|operator (new|delete)|mem(cpy|set|move)|__clang|fmt::|Common::Assert|Libs::Log::|.*::Profiler|tracy::)', d):
            continue
        callers = sorted({dem[x].split('(')[0] for x in edges[c]})
        print(f'LLAMA {d[:120]}  <- {", ".join(callers)[:200]}')

if mode == 'caches':
    # Las llamadas a metodos de las caches desde los .cpp de traduccion (sys.argv[3]): cada una debe ser lectura pura,
    # tener su puerta de entrada (Refuse/KeepsOut) o estar detras de un sitio con puerta.
    mods = re.compile(sys.argv[3])
    cls = re.compile(r'^Libs::Graphics::(BufferCache|TextureCache|PipelineCache|PipelineCache::ProgramCache|SamplerCache|StreamBuffer|MemoryTracker|FaultManager|BindlessTable|DescriptorHeap)::')
    out = collections.defaultdict(set)
    for n in names:
        f = funcs[n]
        if mods.search(f['mod']) is None or cls.search(dem[n]):
            continue
        for c in f['calls']:
            d = dem.get(c, c)
            if cls.search(d):
                out[d.split('(')[0]].add(dem[n].split('(')[0].replace('Libs::Graphics::', ''))
    for k in sorted(out):
        print(f'{k}  <- {", ".join(sorted(out[k]))[:180]}')
