#!/usr/bin/env python3
# (kyty-base-multihilo, paso 6b, docs §28) KYTY_MT=0 identico: los archivos de la foto de estado, quitando SOLO las lineas
# marcadas [MT-FOTO], son byte a byte los de la base. Lo marcado que corre con KYTY_MT=0: la comprobacion
# `m_foto_mt != nullptr` en ProcessPm4 (siempre nulo: nadie la pone sin KYTY_MT=1) y el puntero nuevo del procesador.
# Control: una linea anadida sin marca se detecta.
# uso: python3 -I tests/FotoMt0Check.py <commit base> [raiz]
import subprocess
import sys

base = sys.argv[1]
raiz = sys.argv[2] if len(sys.argv) > 2 else '.'
archivos = ['src/graphics/guest_gpu/graphicsRun.cpp', 'src/graphics/guest_gpu/command_processor/commandProcessor.h',
            'src/graphics/guest_gpu/mt/enganche.h',
            # (paso 2, docs §29) PreparedBindings en T: lineas [MT-BINDT]; apagado (KYTY_MT_BINDT sin poner) corre solo
            # BindTActivo() (un bool estatico) por etapa.
            'src/graphics/host_gpu/renderer/pipeline/descriptors.cpp', 'src/graphics/host_gpu/renderer/render.h',
            'src/graphics/host_gpu/renderer/renderCompute.cpp', 'src/graphics/guest_gpu/mt/extractorKyty.cpp',
            'src/graphics/guest_gpu/mt/extractorKyty.h',
            # (16/12) publicacion para T con KYTY_MT=1 y la pasada sin espera: lineas/trozos [MT-EJECUTA]
            'src/graphics/host_gpu/renderer/cache/textureCache.h', 'src/graphics/host_gpu/renderer/cache/bufferCache.h', 'src/local/cache-mt.h', 'src/local/buffercache-mh.h']


def sin_marca(t):
    # (int-3c) tambien lo de 3c-b/3c-c ([MT-EJECUTA] y trozos /*<MT-EJ*/), cuyo apagado comprueba tests/EjecutaMt0Check.py
    import re
    t = re.sub(r' /\*<MT-EJ\*/.*?/\*MT-EJ>\*/', '', t)
    return '\n'.join(l for l in t.split('\n') if '[MT-FOTO]' not in l and '[MT-WEAVE]' not in l and '[MT-BINDT]' not in l and '[MT-EJECUTA]' not in l)


ok = True
for a in archivos:
    ahora = open(raiz + '/' + a).read()
    antes = subprocess.run(['git', '-C', raiz, 'show', base + ':' + a], capture_output=True, text=True).stdout
    igual = sin_marca(ahora) == antes
    print(f'{a}: sin [MT-FOTO]/[MT-BINDT] == {base}: {igual} ({ahora.count("[MT-FOTO]") + ahora.count("[MT-BINDT]")} lineas marcadas)')
    ok = ok and igual
t = open(raiz + '/' + archivos[0]).read().replace('void CommandProcessor::Reset() {', 'void CommandProcessor::Reset() {\n\t(void)0;', 1)
det = sin_marca(t) != subprocess.run(['git', '-C', raiz, 'show', base + ':' + archivos[0]], capture_output=True, text=True).stdout
print('control (linea sin marca):', 'detectado' if det else 'NO detectado')
print('OK' if ok and det else 'FALLO')
sys.exit(0 if ok and det else 1)
