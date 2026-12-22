#!/usr/bin/env python3
"""Techo de llevar los dispatches de la cola de computo (ACB) a los workers del weave: modelo con numeros medidos.

Medido:
  perfil 20261222-001148-755 (5cebbc556, 12 hilos): TableDispatch 2,53 ms/fot en las dos colas, ~78 % en la de computo.
  [dispatch-fases] (PC del usuario): 2,03 us por dispatch; movible a un worker 0,85-0,90 (evaluar 0,37, bloque leido 0,15,
    resolver 0,08, preparar 0,03, parte del set 0,06, plan BDA 0,05, emision 0,15); se queda: escrituras 0,37 (rastreador y
    cache, en orden), subidas BDA, argumentos, copias lineales.
  mapa-render (20261128-003521-239): 1.335 dispatches por fotograma en la ACB grande.
  [weave] ritmo de este log: 11,07 us por parcela decidida en el hilo GPU (media de 72 lineas); el worker tarda 2,2 veces
    lo que el hilo GPU por draw (weave-sim-ritmo.py: 1,27 / 0,58).
    Parcelas rechazadas por tarde: 54.131 de 517.127 (10,5 %); aceptado por ventana p10/p50/p90 63 / 76 / 87 %.
  399d156e1: la cadena se envia con 1,9 ms de adelanto (mediana).
  [fuera-region] / [render-mt]: 57-67 trozos de ACB por fotograma (cada corte por espera acaba uno).
"""
import random, statistics as st, sys

def fotograma(r, workers, adelanto, cortes, acepta, abrir, n=1200, propio=1.63, movible=0.85, comprueba=0.08, lento=2.2,
              max_parcela=128, tope=50.0, minimo=8, lector=0.12, otros=1.2e3, tarde=0.105):
    """Devuelve (us sin workers, us con workers) del hilo GPU en los dispatches."""
    marcas = sorted(r.sample(range(1, n), min(cortes, n - 1))) + [n]
    tramos, a = [], 0
    for m in marcas:
        while m - a > max_parcela: tramos.append(max_parcela); a += max_parcela
        if m > a: tramos.append(m - a); a = m
    hueco = otros / len(tramos)          # registros, etiquetas, copias lineales: entre parcelas, en el hilo GPU
    t_lee, t = 0.0, adelanto             # el lector empieza al enviar; el hilo GPU, `adelanto` despues
    libre = [0.0] * workers
    gasto = 0.0
    for k in tramos:
        t += hueco * r.uniform(0.3, 1.7)
        t_lee += k * lector
        if k < minimo:                   # parcela corta: la hace el hilo GPU
            gasto += k * propio; t += k * propio; continue
        w = min(range(workers), key=lambda i: libre[i])
        ini = max(libre[w], t_lee)
        fin = ini + k * (movible + 0.35) * lento   # (busca tambien los bufers, sin tocarlos)
        falta = fin - t
        if r.random() < tarde: falta = max(falta, 1e3)   # (medido en la cola 0: hilos sin CPU, lector sin tiempo)
        c = 0.0
        if falta > 0:
            if falta <= max(20.0, min(tope, 0.3 * k)): c += falta; falta = 0
        if falta > 0:                    # tarde: la hace el hilo GPU, y el worker la deja
            libre[w] = max(ini, min(fin, t)); c += k * propio + abrir * 0.3
        else:
            libre[w] = fin
            ok = sum(r.random() < acepta for _ in range(k))
            c += abrir + (k - ok) * (propio + 0.05) + ok * (propio - movible + comprueba)
        gasto += c; t += c
    return n * propio, gasto

def caso(nombre, workers, cortes, acepta, abrir, rep=400, semilla=1, **mas):
    r = random.Random(semilla); ah = []
    for _ in range(rep):
        ad = r.lognormvariate(0, 0.5) * 1900
        a, b = fotograma(r, workers, ad, cortes, acepta, abrir, **mas)
        ah.append((a - b) / 1000)
    ah.sort()
    print(f"{nombre:46s} {workers} workers: neto {st.mean(ah):+.2f} ms/fot (p10 {ah[len(ah)//10]:+.2f}, p90 {ah[9*len(ah)//10]:+.2f})")

caso("techo (nada se corta, todo vale, abrir 0)", 4, 0, 1.0, 0.0, tarde=0.0)
for nombre, cortes, acepta, abrir in (
    ("optimista: 20 cortes, 85 % aceptado, abrir 8", 20, 0.85, 8.0),
    ("central: 60 cortes, 72 % aceptado, abrir 11", 60, 0.72, 11.07),
    ("cortes cruzados como deuda: 10, 72 %, abrir 13", 10, 0.72, 13.0),
    ("pesimista: 100 cortes, 60 % aceptado, abrir 13", 100, 0.60, 13.0)):
    for w in (2, 3, 4): caso(nombre, w, cortes, acepta, abrir)
# Con poco adelanto (0,3 ms en vez de 1,9) si cuentan los workers:
_f = fotograma
def fotograma(r, workers, adelanto, *a, **k): return _f(r, workers, adelanto * 0.3 / 1.9, *a, **k)
for w in (2, 3, 4): caso("cortes cruzados, adelanto 0,3 ms", w, 10, 0.72, 13.0)
