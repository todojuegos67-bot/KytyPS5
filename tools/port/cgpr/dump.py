import sys,struct
sys.path.insert(0,__import__('os').path.dirname(__file__))
from cgpr import Cgpr, Reader
import names; N=names.build()
c=Cgpr(open(sys.argv[1],'rb').read())
target=sys.argv[2]; maxd=int(sys.argv[3]) if len(sys.argv)>3 else 99
def props(b,ind,depth=0):
    try:
        r=Reader(b); n=struct.unpack_from('<H',b,0)[0]; r.o=2
        out=[]
        for _ in range(n):
            h=r.u32(); sz=r.leb(); p=r.take(sz); out.append((h,p))
        if r.o!=len(b): return None
        return out
    except Exception: return None
def arrayof(b):
    try:
        n=struct.unpack_from('<H',b,0)[0]; o=2; out=[]
        for _ in range(n):
            st=o; m=struct.unpack_from('<H',b,o)[0]; o+=2
            for _ in range(m):
                o+=4; v=0;sh=0
                while True:
                    x=b[o];o+=1;v|=(x&0x7f)<<sh;sh+=7
                    if x<0x80:break
                o+=v
            out.append(b[st:o])
        return out if o==len(b) and n>0 else None
    except Exception: return None
def show(b,ind,depth):
    pr=props(b,ind)
    if pr is None or depth>6:
        txt=b[:80]
        print(ind+'  raw',b[:64].hex(' '), repr(bytes(x if 32<=x<127 else 46 for x in b[:64])))
        return
    for h,p in pr:
        s=''
        if len(p)>1 and p[0]==len(p)-1 and all(32<=x<127 for x in p[1:]): s=' "'+p[1:].decode()+'"'
        print(f'{ind}  {N.get(h,hex(h))} [{len(p)}]{s}' + ('' if s or len(p)>8 else ' '+p.hex(' ')))
        if not s and len(p)>8:
            if props(p,'') is not None: show(p,ind+'    ',depth+1)
            elif len(p)>=6 and props(p[4:],'') is not None:
                print(ind+'    type '+N.get(struct.unpack_from('<I',p,0)[0],hex(struct.unpack_from('<I',p,0)[0]))); show(p[4:],ind+'    ',depth+1)
            else:
                arr=arrayof(p)
                if arr is not None:
                    print(ind+f'    array[{len(arr)}]')
                    for e in arr: print(ind+'     -'); show(e,ind+'      ',depth+1)
                else: print(ind+'    raw',p[:48].hex(' '))
def walk(n,dep,on):
    hit = on or n.name.decode('latin1')==target
    if hit and dep<=maxd:
        print('  '*dep+'NODE',n.name.decode('latin1'))
        for g,i in n.comps:
            t,b=c.components[i]; sub=struct.unpack_from('<I',b,0)[0]; r=Reader(b); r.o=4; sz=r.leb(); body=b[r.o:r.o+sz]; tail=b[r.o+sz:]
            print('  '*dep+f' comp#{i} {N.get(t,hex(t))}/{N.get(sub,hex(sub))} len {len(b)} tail {tail.hex()}'); show(body,'  '*dep+' ',0)
    for k in n.kids: walk(k,dep+(1 if hit else 0),hit)
for n in c.nodes: walk(n,0,False)
