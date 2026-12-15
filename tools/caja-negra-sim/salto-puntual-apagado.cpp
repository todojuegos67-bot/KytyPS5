#include "graphics/host_gpu/renderer/blackBoxCore.h"
#include <cstdio>
using namespace Kyty::BlackBoxCore;
int main(){int d=0;for(uint32_t r=0;r<256;r++){bool antes=r!=ReasonPipelinePending; bool ahora=r!=ReasonPipelinePending&&MarkSticky(r,false); d+=antes!=ahora;}printf("diferencias apagado=%d\n",d);return d;}
