#!/usr/bin/env python3
# Apagado = identico: quita del texto nuevo lo que solo corre con KYTY_SRT_HUECO (Mode() != 0) y
# compara con la base byte a byte. Uso: apagado.py <worktree> <commit-base>
import re, subprocess, sys
wt, base = sys.argv[1], sys.argv[2]
def old(path):
    return subprocess.run(['git', '-C', wt, 'show', f'{base}:{path}'], capture_output=True, text=True, check=True).stdout
def cut_block(s, start):
    # quita desde 'start' (inicio de linea) hasta la llave que cierra ese bloque, mas el salto de linea
    i = s.index(start)
    j = s.index('{', i)
    depth = 0
    for k in range(j, len(s)):
        if s[k] == '{': depth += 1
        elif s[k] == '}':
            depth -= 1
            if depth == 0:
                return s[:i] + s[k + 2:]
    raise SystemExit('bloque sin cerrar')
ok = True
# graphicsRun.cpp
p = 'src/graphics/guest_gpu/graphicsRun.cpp'
s = open(f'{wt}/{p}').read()
s = s.replace('#include "graphics/guest_gpu/srtIdleWork.h"\n', '', 1)
s = s.replace('static thread_local SrtHueco::Stats g_srt_hueco_stats; // KYTY_SRT_HUECO\n', '', 1)
s = re.sub(r'\t\t\t\t// KYTY_SRT_HUECO=2 \(srtIdleWork\.h\).*?\n(?=\t\t\t\tif \(SrtHueco::Mode\(\) == 2 && )', '', s, count=1, flags=re.S)
s = cut_block(s, '\t\t\t\tif (SrtHueco::Mode() == 2 && gpu->m_processing[role]) {')
s = re.sub(r'\t// \[srt-hueco\] \(solo con KYTY_SRT_HUECO\).*?\n(?=\tif \(SrtHueco::Mode\(\) != 0)', '', s, count=1, flags=re.S)
s = cut_block(s, '\tif (SrtHueco::Mode() != 0 && g_gpu_state != nullptr) {')
s = re.sub(r'\t+// KYTY_SRT_HUECO \(srtIdleWork\.h\): the wait runs.*?: scheduler\.WaitFor\(pending_tick, 2\'000\'000\);\n',
           "\t\t\t\t\t\tconst bool idle_landed      = scheduler.WaitFor(pending_tick, 2'000'000);\n", s, count=1, flags=re.S)
if s != old(p):
    ok = False; print('DIFERENTE:', p)
    import difflib; sys.stdout.writelines(list(difflib.unified_diff(old(p).splitlines(1), s.splitlines(1)))[:40])
# commandScheduler: funcion nueva solo llamada desde srtIdleWork.h
for p, pat in [('src/graphics/host_gpu/renderer/commandScheduler.h', r'\t// KYTY_SRT_HUECO \(srtIdleWork\.h\): the tick of the oldest.*?\n\t\[\[nodiscard\]\] uint64_t    OldestPendingTick\(\);\n'),
               ('src/graphics/host_gpu/renderer/commandScheduler.cpp', r'uint64_t CommandScheduler::OldestPendingTick\(\) \{.*?\n\}\n\n')]:
    s = re.sub(pat, '', open(f'{wt}/{p}').read(), count=1, flags=re.S)
    if s != old(p):
        ok = False; print('DIFERENTE:', p)
# nadie mas llama a OldestPendingTick
users = [u[len(wt) + 1:] for u in subprocess.run(['grep', '-rl', 'OldestPendingTick', f'{wt}/src'], capture_output=True, text=True).stdout.split()]
if sorted(users) != sorted(['src/graphics/guest_gpu/srtIdleWork.h', 'src/graphics/host_gpu/renderer/commandScheduler.cpp', 'src/graphics/host_gpu/renderer/commandScheduler.h']):
    ok = False; print('OldestPendingTick usado en', users)
print('APAGADO = IDENTICO' if ok else 'APAGADO DISTINTO')
sys.exit(0 if ok else 1)
