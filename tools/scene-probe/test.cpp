#include "graphics/presentation/window/sceneProbe.h"
int main(){
 Kyty::SceneProbe::Periodic timer;
 unsigned n=0;
 for(unsigned flip=0;flip<12000;++flip){
 auto m=timer.sample(flip);
 bool expected=flip>=450 && flip<450+96*75 && (flip-450)%75==0;
 if((m.scene==3)!=expected) return 2;
 if(expected) ++n;
 }
 if(n!=96) return 3;
 Kyty::SceneProbe::Templates off(nullptr);
 if(off.locate(nullptr).scene!=0) return 4;
 Kyty::SceneProbe::Templates t("scene-signatures.dat");
 auto* f=std::fopen("scene-tests.bin","rb");
 if(!f || !t.ready) return 1;
 char name[128]; unsigned char buf[320*180*4];
 while(fread(name,1,128,f)==128 && fread(buf,1,sizeof buf,f)==sizeof buf){
 auto m=t.locate(buf);if(m.scene) printf("%d %s %d %d %d\n",m.scene,name,m.x,m.y,m.error);
 }
}
