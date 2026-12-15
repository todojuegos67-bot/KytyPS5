#include "graphics/host_gpu/renderer/blackBoxCore.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>
#include <unordered_map>
using namespace Kyty::BlackBoxCore;
#ifdef BUG
static bool Sticky(uint32_t r,bool f){(void)f; return true;}
#else
static bool Sticky(uint32_t r,bool f){return MarkSticky(r,f);}
#endif
// Modelo de Get: primer uso materializa; si falla, la entrada ya existe y los usos siguientes van
// al refresco (pueden fallar o no). Se compara lo que dice el detector con lo que paso de verdad.
int main(int argc,char**argv){
  uint64_t seed=strtoull(argv[1],0,10); long N=atol(argv[2]); bool flag=argc>3;
  std::mt19937_64 rng(seed); long falsos=0,perdidos=0,saltos=0,ejec=0;
  for(long c=0;c<N;c++){
    auto* m=new ShaderMarks<10>(); int ns=1+rng()%6; std::vector<uint64_t> h(ns); std::vector<int> estado(ns,0);
    std::vector<int> sticky_real(ns,0);
    for(int i=0;i<ns;i++)h[i]=rng()|1;
    int ev=1+rng()%40;
    for(int e=0;e<ev;e++){
      int s=rng()%ns; uint32_t why;
      bool ok;
      if(rng()%10==0){ why=ReasonShaderGaveUp; m->Mark(h[s],why); sticky_real[s]=1; continue;}
      if(!estado[s]){ estado[s]=1; ok=rng()%3!=0; why=ReasonFirstUse;} else { ok=rng()%5!=0; why=ReasonRefresh;}
      if(!ok){ saltos++; if(Sticky(why,flag)) m->Mark(h[s],why); continue;}
      ejec++; uint32_t f=m->Find(h[s]);
      bool marcado=f!=0;
      // verdad: un dispatch ejecutado solo debe salir marcado si el shader tiene marca persistente real
      bool debe = sticky_real[s] || !flag;
      if(marcado&&!debe)falsos++; if(!marcado&&debe&&sticky_real[s])perdidos++;
    }
    delete m;
  }
  printf("seed=%llu casos=%ld saltos=%ld ejecutados=%ld falsos=%ld perdidos=%ld\n",(unsigned long long)seed,N,saltos,ejec,falsos,perdidos);
  // hilos: marcas y busquedas concurrentes (TSan)
  ShaderMarks<10> m; std::vector<std::thread> t;
  for(int k=0;k<4;k++)t.emplace_back([&,k]{for(int i=0;i<200000;i++){uint64_t x=(i%500)*2+1; if(k&1)m.Mark(x,MarkSticky(ReasonFirstUse,true)?1:2); else (void)m.Find(x);}});
  for(auto&x:t)x.join();
  return (falsos||perdidos)?1:0;
}
