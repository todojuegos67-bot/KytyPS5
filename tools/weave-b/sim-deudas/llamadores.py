#!/usr/bin/env python3
# wolv-weave-b (2f-b): apagado = identico de lo nuevo de 2f-b. Cada funcion o miembro nuevo solo aparece:
#   - en el weave (src/local/weave*) o en weaveImageDebts.{h,cpp} (solo los llama el weave o un camino con puerta);
#   - dentro de un bloque "// ---- wolv-weave-b (2f-b) solo weave" ... "// ---- fin (2f-b)" (su definicion);
#   - o en una linea con puerta (Weave::OffGpuThread() en la misma linea o en las 2 anteriores).
# Ademas, cada llamada de weaveImageDebts.h fuera del weave tiene que estar en una linea con puerta.
# Uso: llamadores.py <arbol>   (sale 1 si algo nuevo se alcanza sin el weave)
import os, re, sys
W = sys.argv[1]
SYMS = ['WeavePeekView', 'WeaveMetaCleared', 'WeaveViewInfo', 'FindViewNoCreate', 'WeaveSlabReset', 'WeaveSlabBegin',
        'WeaveSlabMap', 'CommitWeaveSlab', 'AcquireRenderTargetsWeave', 'WeaveFindTexture', 'WeaveFindTarget',
        'WeaveBoundLayout', 'WeaveResetBindings', 'WeaveNoteTransit', 'WeaveNoteBindless', 'WeaveBindingOf',
        'WeavePayImageDebts', 'WeaveBeginDebts', 'WeaveNextDraw', 'SlabHeap', 'SlabRing', 'WeaveSlab',
        'm_weave_slab', 'WeavePeek', 'WeaveDebtList', 'WeaveSparseReach']
BLOCK = re.compile(r'// ---- wolv-weave-b \(2f-b\) solo weave\n.*?// ---- fin \(2f-b\)\n', re.S)
pat = re.compile(r'\b(' + '|'.join(SYMS) + r')\b')
fail = 0; seen = 0
for root, _, files in os.walk(f'{W}/src'):
    for name in files:
        if not name.endswith(('.cpp', '.h', '.inc')): continue
        path = os.path.join(root, name); rel = os.path.relpath(path, W)
        # (2h) weaveTurn.cpp: el empalme, solo con el weave (apagado-identico.sh comprueba sus llamadores)
        if rel.startswith('src/local/weave') or 'weaveImageDebts' in name or name.startswith('weaveTurn'): continue
        text = BLOCK.sub(lambda m: '\n' * m.group(0).count('\n'), open(path, errors='replace').read())
        lines = text.split('\n')
        for n, line in enumerate(lines):
            code = re.sub(r'//.*$', '', line)
            if not pat.search(code): continue
            seen += 1
            ctx = ' '.join(lines[max(0, n - 2):n + 1])
            if 'OffGpuThread' in ctx: continue
            # (en un worker: la rama de una funcion con puerta, p. ej. return WeaveFindTexture(...) tras el if)
            print(f'ALCANZABLE SIN WEAVE: {rel}:{n + 1}: {line.strip()[:110]}'); fail = 1
print(f'{"ok  " if not fail else ""}2f-b: {seen} usos fuera de los bloques, todos tras Weave::OffGpuThread()' if not fail else 'FALLO 2f-b')
sys.exit(fail)
