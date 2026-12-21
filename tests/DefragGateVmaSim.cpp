// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-huecos) Linea de tiempo del pool de los buferes del juego con VMA
// REAL (el del submodulo) sobre lavapipe: antes (bloques de VMA de 256 MiB, puerta 256 + lo que quedo, BALANCED 64) frente
// a ahora (bloques de 64 MiB, lo de mas de 32 MiB con memoria propia, DefragGate, FAST 32). Cada tick = 2 s (la
// comprobacion de BufferCache::Defragment); 30 min por semilla; altas y bajas del 2 % cada 2 s con el vivo entre 1200 y
// 1600 MiB (log 20261221-125542-559: 1396-1520 MiB vivos en 1578-1858 de bloques).
//   g++ -O2 -std=c++20 -I src/local -I 3rdparty/VulkanMemoryAllocator/include -I 3rdparty/Vulkan-Headers/include \
//       tests/DefragGateVmaSim.cpp -o /tmp/dgsim -lvulkan && VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json /tmp/dgsim 5
// Sale con 1 si con bloques de 64 los huecos medios no bajan a menos de la mitad.
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#include <vk_mem_alloc.h>
#include "defrag-gate.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include <algorithm>
static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev;
struct Out { double mean_holes=0, max_holes=0, max_begin=0; uint32_t runs=0, fruitless=0; uint64_t freed=0; double mean_blocks=0; };
Out timeline(uint32_t seed, bool nueva, double mean_kib, bool fast, uint32_t per, uint64_t block=0) {
  VmaAllocatorCreateInfo ai{}; ai.instance=inst; ai.physicalDevice=pd; ai.device=dev; ai.vulkanApiVersion=VK_API_VERSION_1_2;
  VmaAllocator A; vmaCreateAllocator(&ai,&A);
  VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size=65536; bi.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
  VmaAllocationCreateInfo ci{}; ci.usage=VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE; uint32_t type=0; vmaFindMemoryTypeIndexForBufferInfo(A,&bi,&ci,&type);
  VmaPoolCreateInfo pc{}; pc.memoryTypeIndex=type; pc.blockSize=block; VmaPool P; vmaCreatePool(A,&pc,&P);
  std::mt19937_64 rng(seed); std::lognormal_distribution<double> ln(std::log(mean_kib),1.3);
  std::vector<VmaAllocation> live; uint64_t total=0, dedicated=0; VmaAllocationCreateInfo pci{}; pci.pool=P; VkMemoryRequirements req{0,256,0xffffffff};
  auto alloc=[&]{ uint64_t sz=std::clamp<uint64_t>((uint64_t)(ln(rng)*1024.0),4096,48ull<<20); sz=(sz+255)&~255ull; req.size=sz; VmaAllocation a; VmaAllocationCreateInfo use=pci; if(block && sz>block/2){ use=VmaAllocationCreateInfo{}; use.memoryTypeBits=1u<<type; use.flags=VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT; dedicated+=sz; }
    if(vmaAllocateMemory(A,&req,&use,&a,nullptr)==VK_SUCCESS){ vmaSetAllocationUserData(A,a,(void*)1); live.push_back(a); total+=sz; } };
  auto freeOne=[&]{ if(live.empty())return; size_t i=rng()%live.size(); VmaAllocationInfo inf; vmaGetAllocationInfo(A,live[i],&inf); total-=inf.size; vmaFreeMemory(A,live[i]); live[i]=live.back(); live.pop_back(); };
  DefragGate::State gate{}; uint64_t old_free_after=0;
  Out o; double target=1450;
  const int ticks=900; // 30 min
  for (int t=0;t<ticks;t++){
    target=std::clamp(target+ (double)((int)(rng()%121)-60), 1200.0, 1600.0);
    uint64_t churn=(uint64_t)(total*0.02);
    for(uint64_t f=0; f<churn && !live.empty();){ VmaAllocationInfo inf; size_t i=rng()%live.size(); vmaGetAllocationInfo(A,live[i],&inf); f+=inf.size; total-=inf.size; vmaFreeMemory(A,live[i]); live[i]=live.back(); live.pop_back(); }
    while ((double)total < target*1048576.0) alloc();
    while ((double)total > target*1048576.0*1.02) freeOne();
    VmaStatistics st; vmaGetPoolStatistics(A,P,&st); uint64_t free=st.blockBytes-st.allocationBytes;
    const uint64_t mf = block? block : (256ull<<20); bool start = nueva ? DefragGate::ShouldStart(gate, free, mf) : free >= mf + old_free_after;
    if (start) {
      VmaDefragmentationInfo di{}; di.pool=P; di.flags = fast? VMA_DEFRAGMENTATION_FLAG_ALGORITHM_FAST_BIT : VMA_DEFRAGMENTATION_FLAG_ALGORITHM_BALANCED_BIT;
      di.maxBytesPerPass=32ull<<20; di.maxAllocationsPerPass= per;
      VmaDefragmentationContext ctx; vmaBeginDefragmentation(A,&di,&ctx);
      for(int p=0;p<4000;p++){ VmaDefragmentationPassMoveInfo mi{}; auto t0=std::chrono::steady_clock::now(); VkResult b=vmaBeginDefragmentationPass(A,ctx,&mi);
        o.max_begin=std::max(o.max_begin,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
        if(b!=VK_INCOMPLETE)break; if(vmaEndDefragmentationPass(A,ctx,&mi)==VK_SUCCESS)break; }
      VmaDefragmentationStats ds; vmaEndDefragmentation(A,ctx,&ds);
      vmaGetPoolStatistics(A,P,&st); uint64_t after=st.blockBytes-st.allocationBytes;
      o.runs++; if(ds.deviceMemoryBlocksFreed==0) o.fruitless++; o.freed+=ds.bytesFreed;
      DefragGate::Finished(gate, after, ds.deviceMemoryBlocksFreed); old_free_after=after;
      free=after;
    }
    o.mean_holes += (double)(free>>20)/ticks; o.max_holes=std::max(o.max_holes,(double)(free>>20)); o.mean_blocks += (double)(st.blockBytes>>20)/ticks;
  }
  for(auto a:live) vmaFreeMemory(A,a); vmaDestroyPool(A,P); vmaDestroyAllocator(A);
  return o;
}
int main(int argc,char**argv){
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion=VK_API_VERSION_1_2;
  VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ic.pApplicationInfo=&app; vkCreateInstance(&ic,nullptr,&inst);
  uint32_t n=1; vkEnumeratePhysicalDevices(inst,&n,&pd);
  float pr=1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount=1; q.pQueuePriorities=&pr;
  VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dc.queueCreateInfoCount=1; dc.pQueueCreateInfos=&q; vkCreateDevice(pd,&dc,nullptr,&dev);
  int seeds=argc>1?atoi(argv[1]):3;
  struct C{bool g,f;uint32_t p;uint64_t b;const char*n;}; C cs[]={{0,0,64,0,"ANTES b256 BAL64"},{1,1,32,64ull<<20,"AHORA b64 FAST32"}};
  int fallo=0; double antes=0;
  for (double m: {128.0, 384.0}) for (auto& c: cs){
    Out s{}; for(int k=0;k<seeds;k++){ Out o=timeline(77+k,c.g,m,c.f,c.p,c.b); s.mean_holes+=o.mean_holes/seeds; s.max_holes=std::max(s.max_holes,o.max_holes); s.max_begin=std::max(s.max_begin,o.max_begin); s.runs+=o.runs; s.fruitless+=o.fruitless; s.freed+=o.freed/seeds; s.mean_blocks+=o.mean_blocks/seeds; }
    printf("media %3.0f KiB | %-18s | huecos medios %4.0f MiB (max %4.0f), bloques medios %5.0f MiB | compactaciones %u (sin fruto %u), liberado %llu MiB/partida | begin max %.2f ms\n",
      m, c.n, s.mean_holes, s.max_holes, s.mean_blocks, s.runs, s.fruitless, (unsigned long long)(s.freed>>20), s.max_begin); fflush(stdout);
    if (c.b==0) antes=s.mean_holes; else if (s.mean_holes*2 > antes) fallo=1;
  }
  printf("%s\n", fallo? "FALLA": "BIEN: con bloques de 64 los huecos medios bajan a menos de la mitad");
  return fallo;
}
