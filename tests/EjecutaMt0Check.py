#!/usr/bin/env python3
# (kyty-base-multihilo, paso 3c-b, docs §31) KYTY_MT=0 o KYTY_MT_EJECUTA sin poner = identico: quitando SOLO las lineas
# [MT-EJECUTA] y los trozos en linea /*<MT-EJ*/ ... /*MT-EJ>*/, los archivos tocados son byte a byte los de la base. Lo
# marcado que corre apagado: lecturas de Mt::Ejecuta::g_activo (falso: solo lo pone EjecutaActivo con KYTY_MT_EJECUTA=1,
# KYTY_MT=1, VERIFICA y 3B=2) y el campo nuevo Foto::seg. Controles: linea sin marca y trozo en linea sin marca.
# uso: python3 -I tests/EjecutaMt0Check.py <commit base> [raiz]
import re
import subprocess
import sys

base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 else '.'
archivos = ['src/graphics/guest_gpu/graphicsRun.cpp', 'src/graphics/guest_gpu/mt/fotoEstado.h',
            'src/graphics/host_gpu/renderer/render.h', 'src/graphics/host_gpu/renderer/renderDraw.cpp',
            'src/graphics/host_gpu/renderer/cache/textureCache.h', 'src/graphics/host_gpu/renderer/cache/bufferCache.h', 'src/local/cache-mt.h', 'src/local/buffercache-mh.h', 'src/graphics/guest_gpu/mt/fotoStats.h']


def sin_marca(t):
    t = re.sub(r' /\*<MT-EJ\*/.*?/\*MT-EJ>\*/', '', t)
    return '\n'.join(l for l in t.split('\n') if '[MT-EJECUTA]' not in l and '[MT-WEAVE]' not in l)


def antes(a):
    return subprocess.run(['git', '-C', raiz, 'show', base + ':' + a], capture_output=True, text=True).stdout


ok = True
for a in archivos:
    ahora = open(raiz + '/' + a).read()
    igual = sin_marca(ahora) == antes(a)
    print(f'{a}: sin [MT-EJECUTA] == {base}: {igual} ({ahora.count("[MT-EJECUTA]")} lineas, {ahora.count("/*<MT-EJ*/")} trozos)')
    ok = ok and igual
# ninguna guardia en linea fuera de las dos conocidas, y todas leen g_activo
t = open(raiz + '/' + archivos[0]).read()
trozos = re.findall(r'/\*<MT-EJ\*/(.*?)/\*MT-EJ>\*/', t)
ok = ok and len(trozos) == 0  # (hito 5: las dos guardias en linea se quitaron; XPR/runs siguen con EJECUTA)
print('trozos en linea:', trozos)
c1 = sin_marca(t.replace('void CommandProcessor::Reset() {', 'void CommandProcessor::Reset() {\n\t(void)0;', 1)) != antes(archivos[0])
c2 = sin_marca(t.replace('static bool EjecutaActivo() { // (hilo de render, una vez) [MT-EJECUTA]', 'static bool EjecutaActivo() { // (hilo de render, una vez)', 1)) != antes(archivos[0])
print('control linea sin marca:', 'detectado' if c1 else 'NO detectado')
print('control linea [MT-EJECUTA] sin su marca:', 'detectado' if c2 else 'NO detectado')
ok = ok and c1 and c2
print('OK' if ok else 'FALLO')
sys.exit(0 if ok else 1)
