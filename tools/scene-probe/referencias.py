import glob,struct,pathlib
root=pathlib.Path('I:/WOLVERINE/Wolverine PC')
def read(p):
 b=p.read_bytes()
 assert b[:2]==b'BM' and struct.unpack_from('<iiHH',b,18)==(320,180,1,24)
 start=struct.unpack_from('<I',b,10)[0]
 return b''.join(b[start+y*960:start+y*960+960] for y in reversed(range(180)))
def feat(b):
 return bytes(sum(b[((y+j)*320+x+i)*3+c] for j in range(0,16,4) for i in range(0,16,4))//16 for y in range(0,176,16) for x in range(0,320,16) for c in (2,1,0))
refs=[4035,4037,4044,4051,4061,1864,1867,1871,1876]
paths=list((root/'caja-negra').glob('*.bmp'))+list((root/'glitch').glob('*.bmp'))
with open('scene-signatures.dat','wb') as f:
 for n in refs:f.write(feat(read(next(p for p in paths if p.name.endswith('img0-f%d.bmp'%n)))))
with open('scene-tests.bin','wb') as f:
 for p in paths:
  b=read(p)
  f.write(p.name.encode().ljust(128,b'\0'))
  rgba=bytearray(320*180*4)
  for c in range(3):rgba[c::4]=b[2-c::3]
  f.write(rgba)
