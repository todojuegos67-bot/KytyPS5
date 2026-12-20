# Modelo del weave (lector -> workers -> hilo GPU) con los ritmos del log 20261220-192647-913 (12 hilos, 4 workers).
import random, heapq, sys
def run(seed, adapt=0, wait_cap=20, workers=4, reader_us=0.12, worker_us=1.27, own_us=0.58, splice_us=0.09,
        open_us=8.0, calls=128, subs=12, draws_per_sub=850, gap_every=(150,900), gap_us=(20,300)):
    rnd=random.Random(seed)
    total_gpu=0.0; own=0; late=0; parcels=0; waits_lost=0
    t_gpu=0.0
    for s in range(subs):
        # el envio llega cuando el hilo GPU lo empieza (caso pegado) o algo antes
        arrive = t_gpu - rnd.choice([0,0,0,200,1000])
        # segmentos de draws separados por trabajo solo del hilo GPU (dispatch, subidas...) que cortan parcelas
        segs=[]; left=draws_per_sub
        while left>0:
            n=min(left, rnd.randint(*gap_every)); segs.append(n); left-=n
        # lector: lee todo el envio a su ritmo y corta parcelas
        t_r=max(arrive,0.0); wfree=[max(arrive,0.0)]*workers; gpu_pos_time=[]  # parcelas: (draws, ready_time)
        # para adapt el lector necesita saber donde va el GPU: se simula en orden alternando
        plist=[]
        for n in segs:
            k=0
            while k<n:
                size=calls
                plist.append([min(size,n-k),None,None]); k+=size
            plist.append(None) # hueco
        # simulacion conjunta: el lector publica en orden; el GPU consume en orden
        i=0; t=t_gpu; t_r=max(arrive,0)
        published=[]  # (draws, publish_time)
        # primero el lector produce todo con el tamano decidido segun distancia al GPU (aprox: el GPU avanza a ~splice)
        # se hace en dos pasos iterativos simples
        seq=[]
        for n in segs:
            k=0
            while k<n:
                seq.append(('d',n-k)); break
            seq.append(('g',rnd.uniform(*gap_us)))
        # ejecucion evento a evento
        gpu_t=t_gpu; reader_t=max(arrive,0.0); wq=[max(arrive,0.0)]*workers
        ready=[]  # cola de parcelas publicadas: [draws, done_time]
        lead_calls=0
        for kind,val in seq:
            if kind=='g':
                gpu_t+=val; continue
            n=val; k=0
            while k<n:
                # tamano de parcela: con adapt, pequeno si el GPU esta cerca del lector
                size=calls
                if adapt and reader_t - gpu_t < workers*calls*splice_us*3: size=adapt
                size=min(size,n-k)
                reader_t=max(reader_t,0)+size*reader_us
                wi=min(range(workers),key=lambda w:wq[w])
                start=max(wq[wi],reader_t)
                done=start+size*worker_us
                parcels+=1
                # el GPU llega a la parcela
                arrive_gpu=gpu_t+open_us
                if done<=arrive_gpu:
                    gpu_t=arrive_gpu+size*splice_us; wq[wi]=done
                else:
                    left=done-arrive_gpu
                    budget=max(20,min(wait_cap,0.3*size)) if wait_cap>20 else 20
                    if start<arrive_gpu and left<=budget:
                        gpu_t=done+size*splice_us; wq[wi]=done
                    else:
                        late+=1; own+=size
                        gpu_t=arrive_gpu+size*own_us
                        wq[wi]=max(start,min(done,gpu_t)) if start<arrive_gpu else wq[wi]  # deja a medias
                k+=size
        t_gpu=gpu_t
    return t_gpu/1000, own, late, parcels
for open_us in (5,10,19):
  for reader_us in (0.08,0.2):
    base=[run(s,open_us=open_us,reader_us=reader_us) for s in range(20)]
    for name,kw in (('hoy',{}),('wait50',{'wait_cap':50}),('adapt64',{'adapt':64}),('adapt64+wait50',{'adapt':64,'wait_cap':50}),('adapt32+wait50',{'adapt':32,'wait_cap':50})):
        r=[run(s,open_us=open_us,reader_us=reader_us,**kw) for s in range(20)]
        ms=sum(x[0] for x in r)/20; b=sum(x[0] for x in base)/20
        print('open %2d us lector %.2f %-15s GPU %.2f ms (%+.2f)  propios %5.0f  tarde %4.1f  parcelas %4.0f'%(open_us,reader_us,name,ms,ms-b,sum(x[1] for x in r)/20,sum(x[2] for x in r)/20,sum(x[3] for x in r)/20))
