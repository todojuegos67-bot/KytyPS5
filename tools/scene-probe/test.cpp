#include "graphics/presentation/window/sceneProbe.h"
int main(){
 Kyty::SceneProbe::Templates t("scene-signatures.dat");
 auto* f=std::fopen("scene-tests.bin","rb");
 if(!f || !t.ready) return 1;
 char name[128]; unsigned char buf[320*180*4];
 while(fread(name,1,128,f)==128 && fread(buf,1,sizeof buf,f)==sizeof buf){
 auto m=t.locate(buf);if(m.scene) printf("%d %s %d %d %d\n",m.scene,name,m.x,m.y,m.error);
 }
}
