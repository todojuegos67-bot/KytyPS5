import hashlib,struct,pathlib,subprocess,sys
def read(p):
 b=p.read_bytes()
 m,v,k,n,_=struct.unpack_from('<IIQQQ',b)
 assert (m,v)==(0x4344534b,11) and len(b)==32+k+n
 key=b[32:32+k]
 payload=b[32+k:]
 if payload[8:12]!=bytes.fromhex('03022307'):return key,None
 length=struct.unpack_from('<Q',payload)[0]*4
 assert length<=len(payload)-8
 return key,payload[8:8+length]
def directory(d):return pathlib.Path(d)/'_ShaderCache'/'PPSA03671'
def gather(d):
 out={}
 for f in directory(d).glob('*.bin'):
  key,b=read(f)
  if b:out[f.name]=hashlib.sha256(b).hexdigest()
 return out
def compare(base,off,on):
 assert base and base==off, 'Diferencias con el interruptor apagado'
 assert all(on.get(k)==v for k,v in base.items()),'Variante comun alterada'
 return on.keys()-base.keys()
base,off,on=map(gather,sys.argv[1:4])
print('SPIR-V base, apagado, encendido:',len(base),len(off),len(on))
new=compare(base,off,on)
for k in (base,off,on):
 test=dict(k);test[next(iter(base))]='error'
 try:compare(*(test if x is k else x for x in (base,off,on)))
 except AssertionError:continue
 raise AssertionError('no detecta mutacion')
print('3 mutaciones detectadas')
known=set('283e883115bc9cd7 9f0199a3d309e607 f9a169937ee2eacf'.split())
assert len(new)==len(known)
for f in sorted(new):
 key,b=read(directory(sys.argv[3])/f)
 cursor=struct.unpack_from('<I',key,len(key)-4)[0]
 assert cursor==0
 h,=[h for h in known if bytes.fromhex(h)[::-1] in key]
 known.remove(h)
 subprocess.run(['spirv-val','--target-env','vulkan1.3','-'],input=b,check=True)
 livekey,live=read(directory(sys.argv[4])/f)
 assert key==livekey and b==live
 print(h,'cursor',cursor,'igual al generado en partida',len(b),'bytes',f)
