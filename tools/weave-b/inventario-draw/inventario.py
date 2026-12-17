#!/usr/bin/env python3
# Inventario del estado compartido que toca la traduccion de draws de Wolverine (camino 2 del weave).
# Uso: python3 -I inventario.py <raiz del arbol>
# Para cada funcion de entrada saca, de su cuerpo real (con lineas): estaticas locales, miembros escritos,
# llamadas a caches y candados. Luego sigue un nivel las funciones de las caches llamadas.
import re, sys, os
root = sys.argv[1]
R = os.path.join(root, 'src/graphics/host_gpu/renderer')
FILES = {
 'renderDraw': R + '/renderDraw.cpp', 'descriptors': R + '/pipeline/descriptors.cpp',
 'pipelineCache': R + '/pipeline/pipelineCache.cpp', 'bufferCache': R + '/cache/bufferCache.cpp',
 'textureCache': R + '/cache/textureCache.cpp', 'drawPrep': R + '/drawPrep.cpp',
 'shaders': R + '/pipeline/shaders.cpp',
}
ENTRY = [('renderDraw','RenderExecutor::ExecutePreparedDraw'),('renderDraw','RenderExecutor::PrepareDrawRenderState'),
 ('renderDraw','RenderExecutor::AcquireRenderTargets'),('descriptors','RenderExecutor::PrepareGraphicsBindings'),
 ('drawPrep','RenderExecutor::PrepareDrawPrograms'),('renderDraw','RenderExecutor::DrawIndex'),('renderDraw','RenderExecutor::DrawAuto')]
src = {k: open(v, errors='replace').read().split('\n') for k, v in FILES.items() if os.path.exists(v)}

def bodies(name):
    out = []
    for f, lines in src.items():
        for i, l in enumerate(lines):
            if re.match(r'^[A-Za-z].*\b' + re.escape(name) + r'\s*\(', l) and not l.rstrip().endswith(';'):
                d, j, started = 0, i, False
                while j < len(lines):
                    d += lines[j].count('{') - lines[j].count('}')
                    if '{' in lines[j]: started = True
                    if started and d <= 0: break
                    j += 1
                out.append((f, i + 1, j + 1))
    return out

def scan(f, a, b):
    st, mw, calls, locks = [], set(), {}, []
    for n in range(a, b + 1):
        l = src[f][n - 1]
        s = l.split('//')[0]
        if re.search(r'\bstatic\b(?!_)', s) and not re.search(r'constexpr|static_assert|static_cast|const\b', s):
            st.append((n, s.strip()[:90]))
        for m in re.finditer(r'\b(m_[a-z0-9_]+)\s*(?:\[[^]]*\])?\s*(?:=[^=]|\+\+|--|\+=|-=|\|=|\.(?:push_back|emplace|emplace_back|insert|erase|clear|try_emplace|fetch_add|store|resize|reset|swap)\b)', s):
            mw.add(m.group(1))
        for m in re.finditer(r'(?:Get(Buffer|Texture|Pipeline|Sampler)Cache\(\)|\bcache|\bm_[a-z_]*cache[a-z_]*|pipeline_cache|texture_cache|buffer_cache)\s*(?:\.|->)\s*([A-Z][A-Za-z0-9_]*)\s*\(', s):
            calls.setdefault(m.group(2), []).append(n)
        if re.search(r'lock_guard|unique_lock|scoped_lock|shared_lock|\.lock\(\)', s):
            locks.append(n)
    return st, sorted(mw), calls, locks

seen = set()
def report(name, depth):
    for f, a, b in bodies(name):
        key = (f, a)
        if key in seen: continue
        seen.add(key)
        st, mw, calls, locks = scan(f, a, b)
        print(f'{"  "*depth}{name} [{f}.cpp:{a}-{b}]')
        for n, s in st: print(f'{"  "*depth}  estatica l.{n}: {s}')
        if mw: print(f'{"  "*depth}  miembros escritos: {" ".join(mw)}')
        if locks: print(f'{"  "*depth}  candados l.{",".join(map(str, locks[:12]))}')
        for c, ls in sorted(calls.items()):
            print(f'{"  "*depth}  cache.{c} l.{",".join(map(str, ls[:6]))}')
        if depth == 0:
            for c in sorted(calls):
                for cls in ('BufferCache', 'TextureCache', 'PipelineCache'):
                    report(f'{cls}::{c}', depth + 1)

# --- cierre transitivo: toda funcion Clase::Metodo definida en estos ficheros alcanzable desde las entradas ---
defs = {}
for f, lines in src.items():
    for i, l in enumerate(lines):
        m = re.match(r'^[A-Za-z][^;(]*?\b([A-Z][A-Za-z0-9_]*)::([A-Z][A-Za-z0-9_]*)\s*\(', l)
        if m and not l.rstrip().endswith(';'):
            defs.setdefault(m.group(2), []).append(m.group(1) + '::' + m.group(2))
SKIP = {'Get','Find','Size','Begin','End','Lock','Unlock','Run','Wait','Commit','Reset','Clear','Add','Update','Init'}
def callees(f, a, b):
    out = set()
    for n in range(a, b + 1):
        s = src[f][n - 1].split('//')[0]
        for m in re.finditer(r'\b([A-Z][A-Za-z0-9_]*)\s*\(', s):
            if m.group(1) in defs: out.update(defs[m.group(1)])
    return out
import collections
agg = collections.defaultdict(lambda: {'fn': set(), 'st': [], 'mw': set(), 'lk': 0})
todo = [e for _, e in ENTRY] + ['RenderExecutor::ResolveTexture', 'ProgramCache::Get', 'RenderExecutor::RunPipeDraw']
done = set()
while todo:
    name = todo.pop()
    if name in done: continue
    done.add(name)
    cls = name.split('::')[0]
    for f, a, b in bodies(name):
        st, mw, calls, locks = scan(f, a, b)
        A = agg[cls]; A['fn'].add(name.split('::')[1]); A['lk'] += len(locks)
        A['st'] += [(f, n, s) for n, s in st]; A['mw'] |= set(mw)
        if cls in ('RenderExecutor','BufferCache','TextureCache','PipelineCache','ProgramCache','DescriptorHeap','StreamBuffer','CommandBuffer'):
            todo += [c for c in callees(f, a, b) if c not in done]
print('\n==== CIERRE (funciones alcanzables desde la traduccion de un draw) ====')
for cls, A in sorted(agg.items()):
    print(f'{cls}: {len(A["fn"])} funciones, {len(A["st"])} estaticas locales, {len(A["mw"])} miembros escritos, {A["lk"]} candados')
    print('  miembros escritos: ' + ' '.join(sorted(A['mw'])))
    for f, n, s in A['st']: print(f'  estatica {f}.cpp:{n}: {s}')
for f, e in ENTRY: report(e, 0)
