import re,pathlib,collections,sys
def audit(reference,game):
 hashes=set(re.findall(r'^\[gave-up\] CS 0x([0-9a-f]{16}):',reference,re.M))
 events=re.findall(r'^\[audit-cs\] flip=(\d+) hash=(\w+) resultado=([\w-]+) veces-hilo=(\d+) pase=([^\r\n]*)',game,re.M)
 print('Fuentes rechazadas en precarga',len(hashes),'solicitudes registradas (muestreo)',len(events),'hashes distintos',len(set(e[1] for e in events)))
 print('Coinciden',sorted(hashes.intersection(e[1] for e in events)))
 for state in ['programa','sin-programa','aplazado','lista-omision','grabado']:
  group=[e for e in events if e[2]==state]
  print(state,len(set(e[1] for e in group)), 'hashes')
  if state!='programa':print(group[:4])
 print('Pasos de render con coincidencia',[(e[0],e[1],e[2],e[4]) for e in events if e[1] in hashes][:12])
 return hashes.intersection(e[1] for e in events)
if __name__=='__main__':
 a,b=[pathlib.Path(x).read_text(errors='replace') for x in sys.argv[1:]]
 audit(a,b)
