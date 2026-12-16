#!/usr/bin/env python3
# (int-cachet, docs §41) KYTY_MT=0 identico en los archivos de int-cachet que no cubren FotoMt0Check/EjecutaMt0Check:
# quitando SOLO las lineas [MT-EJECUTA], byte a byte los de la base. Lo que corre apagado: `MhGenPagina::On()` (falso sin
# KYTY_MT=1) en el constructor de RegionManager y `m_mh_gen != nullptr` (nulo) en MhMueve*/MhPageGen. Control: linea sin marca.
# uso: python3 -I tests/CachetMt0Check.py <commit base> [raiz]
import subprocess
import sys

base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 else '.'
archivos = ['src/graphics/host_gpu/regionManager.h', 'src/graphics/host_gpu/memoryTracker.h', 'src/graphics/host_gpu/memoryTracker.cpp',
            'src/graphics/host_gpu/renderer/cache/bufferCache.cpp', 'src/graphics/host_gpu/renderer/cache/bufferCache.h',
            'src/graphics/host_gpu/renderer/pipeline/descriptors.cpp', 'src/graphics/host_gpu/renderer/render.h',
            'src/graphics/guest_gpu/graphicsRun.cpp', 'src/graphics/guest_gpu/mt/extractorKyty.cpp', 'src/graphics/guest_gpu/mt/extractorKyty.h', 'src/graphics/guest_gpu/mt/grabacionKyty.cpp']


def sin_marca(t):
    import re
    t = re.sub(r' /\*<MT-EJ\*/.*?/\*MT-EJ>\*/', '', t)
    return '\n'.join(l for l in t.split('\n') if '[MT-EJECUTA]' not in l and '[MT-FOTO]' not in l and '[MT-BINDT]' not in l)


def antes(a):
    return sin_marca(subprocess.run(['git', '-C', raiz, 'show', base + ':' + a], capture_output=True, text=True).stdout)


ok = True
for a in archivos:
    igual = sin_marca(open(raiz + '/' + a).read()) == antes(a)
    print(f'{a}: sin marcas == {base}: {igual}')
    ok = ok and igual
t = open(raiz + '/' + archivos[0]).read().replace('class RegionManager final {', 'class RegionManager final {\n\t// x', 1)
det = sin_marca(t) != antes(archivos[0])
print('control (linea sin marca):', 'detectado' if det else 'NO detectado')
print('OK' if ok and det else 'FALLO')
sys.exit(0 if ok and det else 1)
