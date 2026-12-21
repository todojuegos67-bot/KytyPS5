#!/usr/bin/env python3
# (lanzador-fx3) The data of the launcher's sky (src/port/ds-fog-fx-cielo-datos.inc), made once from fondo-launcher.jpg:
# the matte of what stands in front of the sky and a seamless tile of clouds made of the painted ones.
#   python3 cielo-datos.py ../../fondo-launcher.jpg ../../src/port/ds-fog-fx-cielo-datos.inc [preview]
# The coordinates below are of that picture (1365 x 768); another picture needs others.
import io, os, sys
import numpy as np, cv2
from PIL import Image
from scipy import ndimage as ndi, sparse as sp
from scipy.sparse.linalg import spsolve
from skimage.segmentation import watershed
src, dst = sys.argv[1], sys.argv[2]
art=np.array(Image.open(src).convert('RGB'))
im=art.astype(np.float32)/255
H,W,_=im.shape
L=im@np.array([.299,.587,.114],np.float32)
g=cv2.GaussianBlur
# ---- 1. what is smooth for its brightness: the clouds (masonry, steel and the outlines are not)
gx=cv2.Sobel(g(L,(0,0),1.0),cv2.CV_32F,1,0)/8; gy=cv2.Sobel(g(L,(0,0),1.0),cv2.CV_32F,0,1)/8
gm=np.hypot(gx,gy)
rel=gm/(L.clip(.05)+.05)
tx=g(rel,(0,0),2.0)
tex=tx<0.045
cand=tex&(L>0.16)&((im[:,:,2]-im[:,:,0])>-0.03)
# hand-drawn: what is NOT sky though it is smooth (interiors, 1px accuracy not needed: inside the silhouettes)
fgp=[ [(985,28),(1012,45),(1060,45),(1100,42),(1140,70),(1155,120),(1158,150),(1150,185),(1170,260),(1185,330),(1019,330),(1020,200),(1008,160),(988,142),(1012,125),(1013,95),(1000,75),(992,70)],
 [(1180,318),(1300,300),(1300,340),(1180,350)],
 [(1180,150),(1184,160),(1192,185),(1176,200)],
 [(1207,135),(1215,150),(1235,170),(1262,240),(1210,200)],
 [(872,150),(885,142),(897,143),(905,148),(911,157),(920,163),(912,170),(905,190),(880,195)],
 [(735,130),(746,136),(747,152),(744,188),(738,195),(733,190)],
 [(480,150),(520,205),(532,190),(560,212),(545,222),(505,232),(492,250),(470,250)],
 [(609,125),(612,330),(600,370),(610,440),(735,440),(738,345),(735,210),(742,170),(742,125),(737,122),(733,140),(708,108),(704,94),(690,84),(686,105),(615,128)],
 [(1150,185),(1163,183),(1175,212),(1179,205),(1183,190),(1193,175),(1199,190),(1207,195),(1213,165),(1212,155),(1222,165),(1236,180),(1262,235),(1285,280),(1298,308),(1190,340),(1160,300)],
 [(1200,340),(1338,308),(1342,284),(1365,268),(1365,480),(1190,480)],
 [(742,374),(750,392),(757,372),(765,384),(772,390),(782,440),(740,440)],
 [(1005,410),(1012,378),(1020,385),(1030,420)],
 [(360,45),(500,150),(520,190),(520,260),(480,340),(420,340),(360,300)],
]
fgm=np.zeros((H,W),np.uint8)
for p in fgp: cv2.fillPoly(fgm,[np.array(p,np.int32)],1)
cand&=(fgm==0)
cand[462:]=False
# the part of the picture where the sky can be
win=np.zeros((H,W),np.uint8)
for p in [[(365,0),(1365,0),(1365,325),(1000,345),(1015,425),(1000,400),(955,330),(950,230),(860,230),(842,330),(842,370),(780,440),(740,440),(738,335),(700,300),(612,250),(612,390),(470,345),(488,300),(492,262),(500,228),(365,60)]]:
    cv2.fillPoly(win,[np.array(p,np.int32)],1)
cand&=win>0
lab,n=ndi.label(cand)
sz=ndi.sum(cand,lab,range(n+1))
sky=np.isin(lab,[i for i in range(1,n+1) if sz[i]>60])
hol,nh=ndi.label(~sky); hs=ndi.sum(~sky,hol,range(nh+1))
for i in range(1,nh+1):
    if hs[i]<220: sky[hol==i]=True

# ---- 2. the edges: a trimap (certain sky, certain stone, 1-8 px in between) and closed-form matting (Levin et al.).
# (a few seeds by hand in the small gaps: beside the ruined wall, under the giant's arm, beside the shield)
e=ndi.binary_erosion(sky,iterations=1,border_value=1)
for (x,y,r) in [(371,3,3),(376,3,3),(824,352,1),(818,357,2),(810,360,1),(828,348,1),(742,376,1),(742,386,1),(500,274,4),(502,262,3),(498,270,2),(500,268,3),(499,280,4),(497,290,3),(495,298,3),(503,276,5),(502,286,4),(507,266,4),(508,255,2),(1005,372,2),(1007,362,3)]:
    yy,xx=np.ogrid[:H,:W]; e|=(xx-x)**2+(yy-y)**2<=r*r
sky|=e
dist=ndi.distance_transform_edt(~sky)
def pull(mask,src):  # pull-push style normalized blur, wide to narrow
    out=None
    for s_ in (60,24,10,5):
        w=g(mask.astype(np.float32),(0,0),s_); c=g(src*mask[...,None],(0,0),s_)
        v=c/np.maximum(w,1e-6)[...,None]; a=np.clip(w*4-0.02,0,1)[...,None]
        out=v if out is None else out*(1-a)+v*a
    return out
plate=pull(e.astype(np.float32),im)
R=8
surefg=(dist>R)|((dist>1.5)&(L<plate@np.array([.299,.587,.114],np.float32)*0.60))|((fgm>0)&(dist>6))
unk=~e&~surefg
known=~unk
val=e.astype(np.float64)
# closed form laplacian over windows touching unknown
near=ndi.binary_dilation(unk,iterations=2)
ys,xs=np.nonzero(near[1:-1,1:-1]); ys+=1; xs+=1
idx=np.arange(H*W).reshape(H,W)
off=[(dy,dx) for dy in(-1,0,1) for dx in(-1,0,1)]
Iw=np.stack([im[ys+dy,xs+dx] for dy,dx in off],1).astype(np.float64) # n,9,3
nd=np.stack([idx[ys+dy,xs+dx] for dy,dx in off],1)
mu=Iw.mean(1,keepdims=True); X=Iw-mu
eps=1e-5
C=np.einsum('nki,nkj->nij',X,X)/9+eps/9*np.eye(3)
Ci=np.linalg.inv(C)
A=(1+np.einsum('nki,nij,nlj->nkl',X,Ci,X))/9
M=np.eye(9)[None]-A
r=np.repeat(nd,9,axis=1).ravel(); c=np.tile(nd,(1,9)).ravel()
Lp=sp.coo_matrix((M.ravel(),(r,c)),shape=(H*W,H*W)).tocsr()
u=idx[unk]; k=idx[known]
Luu=Lp[u][:,u]+1e-7*sp.eye(len(u)); b=-Lp[u][:,k]@val.ravel()[k]
x=spsolve(Luu.tocsc(),b)
al=val.ravel().copy(); al[u]=np.clip(x,0,1); al=al.reshape(H,W)
al=np.clip((al-0.06)/0.86,0,1)
# (the bright sky in the notches between the cathedral's pinnacles: too small for the classifier)
a0,a1,b0,b1=172,226,1156,1222
al[a0:a1,b0:b1]=np.maximum(al[a0:a1,b0:b1],np.clip((L[a0:a1,b0:b1]-0.52)/0.16,0,1))
print('sky: %.2f %% of the picture, %d px of soft edge' % (al.mean()*100, ((al>0.01)&(al<0.99)).sum()))

# ---- 3. the clouds' tile: 1536 x 512, seamless both ways, quilted from pieces of the painted sky itself (mirrored, three
# sizes, the same place never twice close by), joined where they agree and in the gradients (a periodic Poisson solve).
rng=np.random.default_rng(5)
Ld=cv2.fastNlMeansDenoising((L*255).astype(np.uint8),None,4,5,15).astype(np.float32)/255  # the painting's grain stays out
ok=ndi.binary_erosion(al>0.995,iterations=4,border_value=1)
# where the sky is hazy (low, x between walls and tower) contrast is less: fine
pats=[]
for sc in (1.2,1.5,1.9):
    l=cv2.resize(Ld,None,fx=sc,fy=sc,interpolation=cv2.INTER_CUBIC); o=cv2.resize(ok.astype(np.float32),None,fx=sc,fy=sc)>0.99
    for f in (0,1):
        pats.append((l[:,::-1].copy() if f else l, o[:,::-1].copy() if f else o))
P=112; ST=64
OK=[]
for l,o in pats:
    ii=cv2.boxFilter(o.astype(np.float32),-1,(P,P),anchor=(0,0),borderType=cv2.BORDER_CONSTANT)>0.985
    ii[-P:]=0; ii[:,-P:]=0
    OK.append(np.argwhere(ii))
TW=1536; TH=512
out=np.zeros((TH,TW),np.float32); GX=out.copy(); GY=out.copy(); done=np.zeros((TH,TW),bool)
def wrap(y,x): return np.ix_((np.arange(y,y+P))%TH,(np.arange(x,x+P))%TW)
used=[]
for y in range(0,TH,ST):
    for x in range(0,TW,ST):
        ix=wrap(y,x); cur=out[ix]; d=done[ix]
        best=None
        for _ in range(900):
            s=rng.integers(len(pats)); c=OK[s][rng.integers(len(OK[s]))]
            p=pats[s][0][c[0]:c[0]+P,c[1]:c[1]+P]
            e=((p-cur)**2)[d].mean() if d.any() else rng.random()*.01
            # penalize re-use of the same place close by
            for (uy,ux,us,uc) in used:
                dx=min(abs(ux-x),TW-abs(ux-x)); dy=min(abs(uy-y),TH-abs(uy-y))
                if us//2==s//2 and abs(uc[0]-c[0])+abs(uc[1]-c[1])<50 and dx+dy<700: e+=0.02
                elif us%2==s%2 and us!=s and dx+dy<350:
                    k=[1.2,1.5,1.9]; 
                    if abs(uc[0]/k[us//2]-c[0]/k[s//2])+abs(uc[1]/k[us//2]-c[1]/k[s//2])<50: e+=0.012
            e-=p.std()*0.02
            if best is None or e<best[0]: best=(e,s,c,p)
        _,s,c,p=best; used.append((y,x,s,c))
        # min-error region: graph cut through a cost watershed
        if d.all() or d.any():
            diff=cv2.GaussianBlur((p-cur)**2,(0,0),2)
            mk=np.zeros((P,P),np.int32)
            bd=np.zeros((P,P),bool); bd[:6]=bd[-6:]=bd[:,:6]=bd[:,-6:]=True
            mk[bd&d]=1; mk[~d]=2; mk[P//2-16:P//2+16,P//2-16:P//2+16]=2
            lab=watershed(diff.max()-diff,mk) # boundary placed on ridges of (max-diff) = where the two agree
            m=(lab==2).astype(np.float32); m[~d]=1
        else: m=np.ones((P,P),np.float32)
        m=m>0.5
        gx=np.roll(p,-1,1)-p; gx[:,-1]=0; gy=np.roll(p,-1,0)-p; gy[-1]=0
        inn=m
        o=out[ix]; o[inn]=p[inn]; out[ix]=o
        o=GX[ix]; o[inn]=gx[inn]; GX[ix]=o
        o=GY[ix]; o[inn]=gy[inn]; GY[ix]=o
        done[ix]=True

div=(GX-np.roll(GX,1,1))+(GY-np.roll(GY,1,0))
fx=2*np.cos(2*np.pi*np.arange(TW)/TW)-2; fy=2*np.cos(2*np.pi*np.arange(TH)/TH)-2
lam=2e-4
U=(np.fft.fft2(div)-lam*np.fft.fft2(out))/(fx[None]+fy[:,None]-lam)
out=np.fft.ifft2(U).real.astype(np.float32)

tile=np.clip(out,0,1)
# ---- 4. the data, as C++: the matte (PNG, grey) and the tile (JPEG, grey), and a signature of the picture they belong to.
b1=io.BytesIO(); Image.fromarray((al*255+0.5).astype(np.uint8)).save(b1,'PNG',optimize=True)
b2=io.BytesIO(); Image.fromarray((tile*255+0.5).astype(np.uint8)).save(b2,'JPEG',quality=82)
ys_=(np.arange(9)+0.5)*H/9; xs_=(np.arange(16)+0.5)*W/16
sig=[int(round(float(art[int(y)-8:int(y)+8,int(x)-8:int(x)+8].astype(np.float64).mean()))) for y in ys_ for x in xs_]
def arr(n,b):
    b=b+b'\0'*(-len(b)%8)
    v=[int.from_bytes(b[i:i+8],'little') for i in range(0,len(b),8)]
    return 'const unsigned long long %s[%d] = {\n%s};\n' % (n,len(v),''.join(','.join('0x%x'%x for x in v[i:i+10])+',\n' for i in range(0,len(v),10)))
with open(dst,'w') as f:
    f.write('// (lanzador-fx3) Made by tools/lanzador-fx/cielo-datos.py from fondo-launcher.jpg: do not edit. The sky of the picture:\n'
            '// kMatte, a grey PNG of its size (255: sky, 0: what stands in front); kTile, a grey JPEG, %d x %d, seamless: clouds\n'
            '// quilted from the painted ones; kSign, the mean of 16 x 9 squares of 16 px of the picture (is it the same one?).\n' % (TW,TH))
    f.write('namespace FogFxSkyData {\nconstexpr int kArtW = %d, kArtH = %d, kTileW = %d, kTileH = %d;\n' % (W,H,TW,TH))
    f.write('constexpr int kMatteBytes = %d, kTileBytes = %d;\n' % (len(b1.getvalue()),len(b2.getvalue())))
    f.write('const unsigned char kSign[144] = {%s};\n' % ','.join(map(str,sig)))
    f.write(arr('kMatte',b1.getvalue())); f.write(arr('kTile',b2.getvalue())); f.write('} // namespace FogFxSkyData\n')
print('matte %d bytes, tile %d bytes' % (len(b1.getvalue()),len(b2.getvalue())))
if len(sys.argv)>3: Image.open(b1).save(sys.argv[3]+'.mate.png'); Image.open(b2).save(sys.argv[3]+'.nubes.png')
