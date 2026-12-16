#!/usr/bin/env python3
# (kyty-base-multihilo, paso 3c-a, docs §31) KYTY_MT=0 identico: el paquete ExecuteCommands (GrabacionKyty::EjecutaEnFlujo,
# mt/ejecutaFlujo.h) no lo llama nadie. Comprueba: (1) frente a la base solo cambian los archivos permitidos; (2) en
# grabacionKyty.{h,cpp}, quitando los bloques [MT-EJECUTA inicio]..[MT-EJECUTA fin] y las lineas [MT-EJECUTA], el texto es
# byte a byte el de la base; (3) ningun otro archivo de src/ nombra EjecutaEnFlujo, EjecutaActivo ni ejecutaFlujo.h;
# (4) control: una linea anadida sin marca se detecta.
# uso: python3 -I tests/Ejecuta3cCheck.py <commit base> [raiz]
import os
import subprocess
import sys

base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 else '.'
marcados = ['src/graphics/guest_gpu/mt/grabacionKyty.cpp', 'src/graphics/guest_gpu/mt/grabacionKyty.h']
nuevos = ['src/graphics/guest_gpu/mt/ejecutaFlujo.h']
permitidos = set(marcados + nuevos + ['tests/EjecutaFlujoSim.cpp', 'tests/Ejecuta3cCheck.py', 'docs/DISENO-MULTIHILO.md'] +
                 # (int-3c) los de 3c-b: su apagado identico lo comprueba tests/EjecutaMt0Check.py
                 ['src/graphics/guest_gpu/graphicsRun.cpp', 'src/graphics/guest_gpu/mt/ejecuta.h', 'src/graphics/guest_gpu/mt/fotoEstado.h',
                  'src/graphics/host_gpu/renderer/render.h', 'src/graphics/host_gpu/renderer/renderDraw.cpp', 'tests/EjecutaMt0Check.py',
                  'tests/EjecutaSegmentoSim.cpp'])


def sin_marca(t):
    out, dentro = [], False
    for l in t.split('\n'):
        if '[MT-EJECUTA inicio]' in l:
            dentro = True
            continue
        if '[MT-EJECUTA fin]' in l:
            dentro = False
            continue
        if dentro or '[MT-EJECUTA]' in l:
            continue
        out.append(l)
    return '\n'.join(out)


def git(*a):
    return subprocess.run(['git', '-C', raiz] + list(a), capture_output=True, text=True).stdout


ok = True
cambiados = set(git('diff', '--name-only', base).split()) | set(git('ls-files', '--others', '--exclude-standard').split())
fuera = sorted(cambiados - permitidos)
print('archivos cambiados fuera de lo permitido:', fuera or 'ninguno')
ok = ok and not fuera
for a in marcados:
    ahora = open(os.path.join(raiz, a)).read()
    igual = sin_marca(ahora) == git('show', base + ':' + a)
    print(f'{a}: sin [MT-EJECUTA] == {base}: {igual}')
    ok = ok and igual
usos = []
for d, _, fs in os.walk(os.path.join(raiz, 'src')):
    for f in fs:
        p = os.path.join(d, f)
        rel = os.path.relpath(p, raiz)
        if rel in marcados or rel in nuevos:
            continue
        t = open(p, errors='replace').read()
        if 'EjecutaEnFlujo(' in t or 'GrabacionKyty::EjecutaActivo' in t or 'ejecutaFlujo.h' in t:  # (int-3c: graphicsRun.cpp tiene su propia EjecutaActivo estatica, de 3c-b)
            usos.append(rel)
print('otros usos en src/:', usos or 'ninguno')
ok = ok and not usos
t = open(os.path.join(raiz, marcados[0])).read().replace('void Suelta(SegmentoKyty& s) {', 'void Suelta(SegmentoKyty& s) {\n\t(void)0;', 1)
det = sin_marca(t) != git('show', base + ':' + marcados[0])
print('control (linea sin marca):', 'detectado' if det else 'NO detectado')
print('OK' if ok and det else 'FALLO')
sys.exit(0 if ok and det else 1)
