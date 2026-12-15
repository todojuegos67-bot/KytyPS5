import re,sys,statistics as st
CH={'380b6ffba703cef1','48ba2226632e8209','1ca15ea9516b599e','a27bb60b3a21db3c','06544f382c6b0850','c4697eed7b04a21a','b8b17176ff277f18','554f62f15e1316ed','65730dab35e283f7','eabe1303d1488512'}
def run(path):
    frames=[]; cur_share=None; tip={}; wait=None
    blocks=[]  # list of (frames list, share, wait_ms_s)
    pend=[]
    rest={}
    for ln in open(path,errors='replace'):
        if ln.startswith('[ft] '):
            v=[float(x) for x in ln.split()[2:] if re.match(r'^[0-9.]+$',x)]
            pend.append(v)
        elif ln.startswith('[srt-tipos]   '):
            m=re.match(r'\[srt-tipos\]\s+([0-9a-f]{16}) ([0-9.]+)/s',ln)
            if m: tip[m.group(1)]=tip.get(m.group(1),0)+float(m.group(2))
        elif 'Thread::WaitSrtDownload' in ln and ln.startswith('[cpu-phase]'):
            ms=float(re.search(r'([0-9.]+) ms/s',ln).group(1))
            tot=sum(tip.values()); ch=sum(v for k,v in tip.items() if k in CH)
            share=ch/tot if tot else None
            for k,v in tip.items():
                if k not in CH: rest[k]=rest.get(k,0)+v
            blocks.append((pend,ms,share)); pend=[]; tip={}
    allf=[];newf=[];newall=[];removed=0;wtot=0
    for fr,ms,share in blocks:
        fl=[x for v in fr for x in v]
        if not fl: continue
        sec=sum(fl)/1000.0
        if sec<=0: continue
        wms=ms*sec  # ms de espera en el bloque
        s=1.0 if share is None else share
        per=wms*s/len(fl); perall=wms/len(fl)
        for x in fl:
            allf.append(x); newf.append(max(x-per,1.0)); newall.append(max(x-perall,1.0))
        removed+=wms*s; wtot+=wms
    def stats(a):
        a=sorted(a); m=st.mean(a); return 1000/m, a[int(0.99*(len(a)-1))]
    return len(allf),stats(allf),stats(newf),stats(newall),(removed/wtot if wtot else 0),rest
for p in sys.argv[1:]:
    n,a,b,c,r,rest=run(p)
    print(f"{p.split('/')[-1]}: frames={n} actual {a[0]:.1f}fps p99={a[1]:.1f}ms | BDA cadena {b[0]:.1f}fps p99={b[1]:.1f}ms (espera quitada {r*100:.0f}%) | sin espera total {c[0]:.1f}fps p99={c[1]:.1f}ms | restantes {dict((k,round(v,1)) for k,v in rest.items())}")
