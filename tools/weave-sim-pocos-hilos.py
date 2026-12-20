# Modelo del weave con pocos hilos (6, 8, 10, 12, 16): cuantos workers, donde va cada hilo y cuanto gana el hilo de
# render frente a KYTY_WEAVE=0. Simulacion de eventos por fotograma con los costes medidos en los logs de 12 hilos
# (20261220-213620-557: 4 workers, ~10.000-13.000 draws por fotograma en la zona pesada):
#   - hilo GPU haciendo un draw el mismo (sin weave): 0,58 us/draw (logs del 17/12, 12 hilos, 0,577 us)
#   - worker en la bolsa de CPUs: 1,68 us/draw (wall; [weave] ocupados / empalmados, 1,5-2,0)
#   - lector: 0,165 us/draw ([weave] ritmo lector ocupado / draws leidos, 0,155-0,19)
#   - empalmar en el hilo GPU: 0,04 us/draw + decidir la parcela ~10 us ((weave en el hilo GPU - decidir) / empalmados;
#     decidir 0,6-1,0 ms por fotograma / 60-75 parcelas)
#   - parcelas de hasta 128 llamadas (~140 draws), 12 envios por fotograma; el envio llega al lector casi a la vez que
#     el hilo GPU lo empieza (60 %), 200 us antes (20 %) o 1 ms antes (20 %): con eso salen las "tarde" del log
#   - trabajo del hilo GPU que no son draws: 5,8 ms por fotograma (busy medio del perfil del hilo de render ~8,3 ms a
#     60 fps con el weave, menos lo que el weave le deja)
# Lo que no esta en los logs y se barre: SMT (un hilo del weave en el hermano del nucleo del hilo GPU le quita al hilo
# GPU p_smt de ritmo mientras los dos corren: 0,10-0,30; el comentario de KeepRenderCoreAlone midio +11 % con los diez
# workers del juego en su nucleo) y la bolsa llena (un worker con prioridad baja espera 0,5-3 ms a una CPU con
# probabilidad q_bolsa por parcela).
import random, statistics, sys

OWN_US, WORKER_US, READER_US, SPLICE_US, DECIDE_US = 0.58, 1.68, 0.165, 0.04, 10.0
GAP_MS, CALL_DRAWS, CALLS, SUBS = 5.8, 1.1, 128, 12

def frame(rnd, draws, cfg):
    W = cfg['workers']
    if W == 0:
        return GAP_MS * 1000 + draws * OWN_US, 0, 0, 0, 0
    sib_w = cfg.get('sib_workers', 0)      # workers en el hermano del nucleo del hilo GPU (0 o 1)
    sib_r = cfg.get('sib_reader', False)   # lector en el hermano
    p = cfg.get('p_smt', 0.2)
    q = cfg.get('q_pool', 0.0)
    wfree = [0.0] * W
    gpu = 0.0; reader = 0.0; own = 0; spliced = 0; late = 0; parcels = 0; sib_busy = 0.0
    per_sub = draws // SUBS
    gap_us = GAP_MS * 1000 / SUBS
    for s in range(SUBS):
        lead = rnd.choices([0, 200, 1000], [0.6, 0.2, 0.2])[0]
        arrive = max(gpu - lead, reader)
        reader = arrive
        # segmentos de draws separados por paquetes que solo hace el hilo GPU (cortan parcelas)
        left = per_sub; segs = []
        while left > 0:
            n = min(left, rnd.randint(150, 900)); segs.append(n); left -= n
        g_each = gap_us / len(segs)
        for n in segs:
            k = 0
            while k < n:
                size = min(int(CALLS * CALL_DRAWS), n - k)
                rus = READER_US * (1 + p if sib_r else 1)
                reader += size * rus
                if sib_r: sib_busy += size * rus
                parcels += 1
                if size < 16:   # parcela corta: la hace el hilo GPU
                    gpu += size * OWN_US; own += size; k += size; continue
                wi = min(range(W), key=lambda w: wfree[w])
                start = max(wfree[wi], reader)
                on_sib = wi < sib_w
                if not on_sib and q > 0 and rnd.random() < q:
                    start += rnd.uniform(500, 3000)
                wus = WORKER_US * (1 + p if on_sib else 1)
                done = start + size * wus
                at = gpu + DECIDE_US
                if done <= at:
                    gpu = at + size * SPLICE_US; spliced += size; wfree[wi] = done
                    if on_sib: sib_busy += size * wus
                else:
                    budget = max(20, min(50, 0.3 * size))
                    if start < at and done - at <= budget:
                        gpu = done + size * SPLICE_US; spliced += size; wfree[wi] = done
                        if on_sib: sib_busy += size * wus
                    else:
                        late += 1; own += size
                        gpu = at + size * OWN_US
                        if start < at:   # a medias: el worker lo deja en su siguiente draw
                            wfree[wi] = at
                            if on_sib: sib_busy += at - start
                k += size
            gpu += g_each
    # el hermano ocupado frena al hilo GPU mientras coinciden (el hilo GPU ocupado casi todo el fotograma)
    gpu += p * min(sib_busy, gpu)
    return gpu, own, spliced, late, parcels

def run(draws, cfg, frames=400, seed=1):
    rnd = random.Random(seed)
    r = [frame(rnd, draws, cfg) for _ in range(frames)]
    return (statistics.mean(x[0] for x in r) / 1000, statistics.mean(x[2] for x in r) / draws,
            statistics.mean(x[3] / max(x[4], 1) for x in r), max(x[0] for x in r) / 1000)

# Lo elegido (src/local/weave-pocos-hilos.h): workers por hilos y la bolsa llena (q) que deja el juego en cada caso
# (con 12 hilos el juego y lo demas usan ~1,5-4,7 de las 10 CPUs que no son del hilo GPU; con 8 quedan 6, con 6 quedan 4).
# 6 hilos se aparta por defecto (KYTY_WEAVE_WORKERS=2 lo fuerza): sale aqui para ver por que.
ELEGIDO = [(16, 8, (0.0,)), (12, 4, (0.0, 0.05)), (10, 3, (0.05, 0.10, 0.20)), (8, 2, (0.20, 0.35, 0.50)),
           (6, 2, (0.60, 0.80, 0.90))]
# Descartado: un hilo del weave en el hermano SMT del nucleo del hilo GPU (lo frena mas de lo que le quita).
HERMANO = [(12, dict(workers=4, sib_workers=1, sib_reader=True)), (8, dict(workers=1, sib_workers=1, sib_reader=True)),
           (8, dict(workers=2, sib_workers=1, sib_reader=True, q_pool=0.35)),
           (6, dict(workers=2, sib_workers=1, sib_reader=True, q_pool=0.8))]

if __name__ == '__main__':
    for draws in (5000, 10000, 13000):
        base = run(draws, dict(workers=0))[0]
        print(f'\n=== {draws} draws por fotograma: hilo GPU sin weave {base:.2f} ms')
        for threads, W, qs in ELEGIDO:
            out = []
            for q in qs:
                ms, spl, late, mx = run(draws, dict(workers=W, q_pool=q), frames=600)
                out.append(f'q={q:.2f}: {ms-base:+5.2f} ms ({100*(ms-base)/base:+3.0f} %) emp {100*spl:3.0f} %')
            print(f'{threads:2d} hilos, {W} workers: ' + ' | '.join(out))
        for threads, cfg in HERMANO:
            out = []
            for p in (0.10, 0.20, 0.30):
                ms, spl, late, mx = run(draws, dict(cfg, p_smt=p), frames=600)
                out.append(f'smt {p:.1f}: {ms-base:+5.2f} ms')
            print(f'{threads:2d} hilos, descartado (hermano) {cfg}: ' + ' | '.join(out))
