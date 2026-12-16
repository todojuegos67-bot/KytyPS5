#!/usr/bin/env python3
# (int-weave-t, docs §40) Modelo de la ganancia de ejecutar draws en T con los numeros REALES de los logs
# 20261216-055948-978 (MT=0) y 20261216-061043-280 (MT=1). Lo que el log no mide (coste por draw de la ruta de tabla, coste
# de saltarla en la serie, coste por segmento) va en rangos explicitos: minimo y maximo.
# uso: python3 -I tests/ModeloWeaveT.py
import itertools

# --- medidos ---
RENDER_MT0 = 14.32        # ms/fot, [render-mt] MT=0 (grafica 11.26 + ACB 3.06)
GRAFICA_MT0 = 11.26
DRAWS = 9894              # table_draws por fotograma (mediana de 60 lineas SLOW Frame, MT=0): casi todas por la ruta de tabla
NORMAL_US = 604           # draw_us de la ruta normal (MaterializaDraw + GrabaDraw), mediana, us/fot
TRAMO = 1.85e6 / 568e3    # draws por tramo (HILOS T: 4 x ~462 000 draws en 563 424 + 4 322 tramos, 5 s)
CORTES = {'textura sin publicar': 49.7, 'fallo de bufer': 38.9, 'memoria escrita por la GPU': 9.0, 'resto': 1.3}
LANZA_MS = 0.536          # [mt-foto] lanzar y escanear la pasada en el hilo de render (ms/fot)

# --- rangos (no medidos) ---
C_DRAW = (0.40, 0.80)     # us: coste de una draw de tabla en la serie que T le quitaria (cota: 11.26 ms / 9 894 = 1.14)
C_SALTO = (0.15, 0.30)    # us: lo que la serie sigue haciendo en una draw de T (PM4, registros, foto, Paso, ganchos)
C_SEG = (1.5, 4.0)        # us: prevalidar el segmento + vkCmdExecuteCommands + volver a enlazar estado tras el secundario


def ganancia(f, L, cd, cs, cg):
    n = DRAWS * f
    return n * (cd - cs) / 1000 - n / L * cg / 1000 - LANZA_MS


f_max = 1 - (CORTES['memoria escrita por la GPU'] + CORTES['resto']) / 100  # T resuelve y crea texturas y buferes
print(f'draws/fot {DRAWS}, tramo medio {TRAMO:.2f} draws, ruta normal {NORMAL_US/1000:.2f} ms/fot (techo de la tarea 3)')
print(f'% de draws en T posible con las tareas 1+2: {100*f_max:.1f} % (hoy 1,1 %)')
# (int-tramos, docs §41) con 0x63/0x64/0x9f/0x7a sin cortar y los de orden partiendo el segmento: Monte Carlo con las
# frecuencias por draw del log 20261216-071328-674 (dispatch 0,090; orden+gancho 0,132): 10,9 draws/tramo, 4,46 draws/segmento
L_INT_TRAMOS = 4.46
for L in (TRAMO, L_INT_TRAMOS, 6, 12):
    g = [ganancia(f_max, L, *p) for p in itertools.product(C_DRAW, C_SALTO, C_SEG)]
    print(f'L = {L:5.2f} draws/segmento: ganancia neta min {min(g):+.2f} ms, max {max(g):+.2f} ms (MT=1 = {RENDER_MT0 - max(g):.2f} .. {RENDER_MT0 - min(g):.2f} ms)')
# L minimo para +2 ms
for cd, cs, cg, nom in ((0.80, 0.15, 1.5, 'mejor'), (0.60, 0.22, 2.5, 'medio')):
    n = DRAWS * f_max
    base = n * (cd - cs) / 1000 - LANZA_MS - 2.0
    L = (n * cg / 1000) / base if base > 0 else float('inf')
    print(f'caso {nom}: hace falta L >= {L:.1f} draws por segmento para +2 ms')
# (int-tramos 2, docs §41) Cobertura: draws de la serie que llegan a tramos. Log 071328: 1,5 % (la etiqueta acababa la pasada).
# Sin eso (FotoMtEtiqueta) la acaban solo los flips, la pasada ocupada y las DCB con CCB: estimado 80-95 % (se mide en [mt-serie]).
print('--- con cobertura de tramos (f = f_max x cobertura), L = 4,46 draws/segmento ---')
for cob in (0.015, 0.80, 0.95):
    g = [ganancia(f_max * cob, L_INT_TRAMOS, *p) for p in itertools.product(C_DRAW, C_SALTO, C_SEG)]
    gm = ganancia(f_max * cob, L_INT_TRAMOS, 0.60, 0.22, 2.5)
    print(f'cobertura {100*cob:5.1f} %: min {min(g):+.2f} ms, medio {gm:+.2f} ms, max {max(g):+.2f} ms')
# (int-tramos 3) Coste por segmento rebajado: IgualEntre 445 -> 64 ns (sin rebuscar cada tabla) y purga 26 -> 17 vkCmdSet*
# (centinelas): -0,5 a -0,8 us por segmento (tests/CosteSegmentoBench.cpp). C_SEG pasa de (1,5; 4,0) a (1,0; 3,3) us.
print('--- C_SEG (1,0; 3,3) us tras int-tramos 3, L = 4,46 ---')
for cob in (0.80, 0.95):
    g = [ganancia(f_max * cob, L_INT_TRAMOS, a, b, c) for a, b, c in itertools.product(C_DRAW, C_SALTO, (1.0, 3.3))]
    gm = ganancia(f_max * cob, L_INT_TRAMOS, 0.60, 0.22, 1.8)
    print(f'cobertura {100*cob:5.1f} %: min {min(g):+.2f} ms, medio {gm:+.2f} ms, max {max(g):+.2f} ms')
