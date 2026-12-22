// Traído de todojuegos67-bot/kytyps5 (GPL-2). (mem-22) Huecos de los bloques donde viven las texturas comprimidas en una
// tarjeta de 8 GB, con VMA REAL (el del submodulo) sobre lavapipe: ANTES el pool por defecto de VMA con bloques de hasta 64
// MiB, DESPUES un pool propio con bloques fijos de KYTY_TEXTURA_BLOQUE_MB=16 y lo de mas de medio bloque con su propia memoria.
// La vida es la del log 20261222-001148-755: texturas comprimidas vivas cada 10 s (linea [vram-cache], menos los 13 MiB del
// pool de texturas), y lo creado en total (6421 imagenes, 2309 MiB en 350 s: linea "Textures placed past the threshold").
// El log da ahi 1027 MiB en bloques (909 en video + 118) con 467-816 vivos.
//   T=<3rdparty>; g++ -O2 -std=c++20 -I src/local -I $T/VulkanMemoryAllocator/include -I $T/Vulkan-Headers/include \
//       tests/TexturasSimplesVmaSim.cpp -o /tmp/tsim -lvulkan && VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json /tmp/tsim 20 [4k]
// Sale con 1 si con 16 MiB lo que sobra de media en la sesion no baja en TODAS las semillas, o si algo no cuadra.
// 30 semillas: ver el commit. La simulacion se queda corta (el log tiene mas huecos: ~427 al final).
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#include <vk_mem_alloc.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <vector>
static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev;
constexpr uint64_t MiB = 1ull << 20;
// Vivas del log (MiB) cada ~10 s.
static const int Vivas[] = {337,567,829,773,827,778,780,803,585,538,535,578,656,715,743,738,779,805,719,680,718,602,565,564,611,710,603,501,480,528,567,698,589,728,613};
// (mem-22, 4K) Log 20261221-192649-536 (RTX 5080, 4K): ocupado del pool de texturas de video cada ~10 s; soltado en la sesion
// ~11,7 GiB (linea [vram-cache]), o sea ~25 MiB/s ademas de lo que sube y baja. Alli los huecos fueron 13-1328 MiB.
static const int Vivas4K[] = {225,1155,2098,2244,2474,2462,2552,2370,2143,1965,2345,2882,2923,3159,3226,2684,2822,2871,2748,2717,2597,3058,3384,3084,2986,2545,2933,3219,2530,2127,3034,1787,1502,1828,1862};
struct Escena { const int* vivas; int n; int fuera; uint64_t renueva, imagenes; double grandes; const char* nombre; };
static Escena E {Vivas, int(sizeof(Vivas) / sizeof(int)), 13, MiB * 3 / 2, 64 * MiB, 1.0, "8 GB (texturas del tipo simple)"};
struct Out { double fin = 0, medio = 0, bloques = 0, maximo = 0, vivo = 0, creado = 0; uint32_t reservas = 0, nmax = 0, creadas = 0; uint32_t llamadas = 0, segmax = 0; bool mal = false; };
static uint32_t g_llamadas, g_seg;
static void VKAPI_PTR Cuenta(VmaAllocator, uint32_t, VkDeviceMemory, VkDeviceSize, void*) { g_llamadas++; g_seg++; }
Out Corre(uint32_t seed, uint64_t bloque) { // bloque 0: el pool por defecto
  VmaAllocatorCreateInfo ai{}; ai.instance=inst; ai.physicalDevice=pd; ai.device=dev; ai.vulkanApiVersion=VK_API_VERSION_1_2; ai.preferredLargeHeapBlockSize=64*MiB; VmaDeviceMemoryCallbacks cb{&Cuenta,nullptr,nullptr}; ai.pDeviceMemoryCallbacks=&cb; g_llamadas=0;
  VmaAllocator A; vmaCreateAllocator(&ai,&A);
  VkMemoryRequirements req{0, 65536, 0xffffffffu};
  VmaAllocationCreateInfo ci{}; ci.requiredFlags=VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  uint32_t type=0; vmaFindMemoryTypeIndex(A,0xffffffffu,&ci,&type);
  VmaPool P=nullptr; if (bloque) { VmaPoolCreateInfo pc{}; pc.memoryTypeIndex=type; pc.blockSize=bloque; vmaCreatePool(A,&pc,&P); }
  std::mt19937_64 rng(seed);
  struct Img { VmaAllocation a; uint64_t s; };
  std::vector<Img> vivas; std::deque<Img> pool; uint64_t vivo=0, en_pool=0; Out o;
  const double pesos[]={0.006*E.grandes,0.038*E.grandes,0.13*E.grandes,0.25,0.29,0.286}; // lado 4096..128
  auto tam=[&]{ double r=std::uniform_real_distribution<double>(0,0.174*E.grandes+0.826)(rng); int i=0; while(i<5 && r>pesos[i]) r-=pesos[i++];
    uint64_t lado=4096u>>i; uint64_t b=lado*lado*4/3; if (rng()%100<55) b/=2; if (i>0 && rng()%4==0) b/=2; // BC7/BC5 o BC1/BC4; no cuadradas
    return std::max<uint64_t>((b+65535)&~65535ull, 65536); };
  auto crea=[&]{ Img m{nullptr,tam()}; req.size=m.s; VmaAllocationCreateInfo c=ci; if (bloque) { if (m.s>bloque/2) c.flags|=VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT; else c.pool=P; }
    c.memoryTypeBits=1u<<type; if (vmaAllocateMemory(A,&req,&c,&m.a,nullptr)!=VK_SUCCESS) { o.mal=true; return; } vivas.push_back(m); vivo+=m.s; o.creadas++; o.creado+=double(m.s)/MiB; };
  // (Lo que suelta el juego o el colector va por el pool de imagenes, hasta 64 MiB, antes de destruirse.)
  auto suelta=[&](size_t i){ Img m=vivas[i]; vivo-=m.s; vivas[i]=vivas.back(); vivas.pop_back(); pool.push_back(m); en_pool+=m.s;
    while (en_pool>E.imagenes) { en_pool-=pool.front().s; vmaFreeMemory(A,pool.front().a); pool.pop_front(); } };
  int n=0;
  for (int iv=0; iv<E.n; iv++) for (int s=0;s<10;s++) { const int v=E.vivas[iv];
    g_seg=0; const int sig=E.vivas[std::min(iv+1,E.n-1)]; const uint64_t meta=uint64_t(v+(sig-v)*s/10-E.fuera)*MiB;
    // Renovacion en rachas de texturas seguidas (una zona), las pequenas antes (en el log las vivas miden 0,74 MiB de media y
    // las creadas 0,37); calibrada para lo creado en el log (6421, 2309 MiB).
    if (vivo > meta*9/10) for (uint64_t f=0; f<E.renueva && !vivas.empty();) { size_t i=rng()%vivas.size(); for (int k=0;k<4 && !vivas.empty();k++){ size_t j=std::min(i,vivas.size()-1), o2=rng()%vivas.size(); if (vivas[o2].s<vivas[j].s) j=o2; f+=vivas[j].s; suelta(j);} }
    while (vivo > meta) { size_t i=rng()%vivas.size(), j=rng()%vivas.size(); suelta(vivas[j].s<vivas[i].s?j:i); }
    while (vivo < meta) crea();
    VmaTotalStatistics st; vmaCalculateStatistics(A,&st); const double b=double(st.total.statistics.blockBytes)/MiB;
    if (st.total.statistics.allocationBytes != vivo+en_pool) o.mal=true;
    const double h=b-double(vivo)/MiB; o.medio+=h; o.maximo=std::max(o.maximo,h); o.bloques=b; o.fin=h; o.vivo=double(vivo)/MiB; o.nmax=std::max(o.nmax,st.total.statistics.blockCount); n++; if (n>10) o.segmax=std::max(o.segmax,g_seg);
  }
  o.medio/=n; o.llamadas=g_llamadas;
  for (auto& m: vivas) vmaFreeMemory(A,m.a); for (auto& m: pool) vmaFreeMemory(A,m.a);
  if (P) vmaDestroyPool(A,P); vmaDestroyAllocator(A); return o;
}
int main(int argc,char**argv){
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion=VK_API_VERSION_1_2;
  VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ic.pApplicationInfo=&app; if (vkCreateInstance(&ic,nullptr,&inst)!=VK_SUCCESS) return 2;
  uint32_t c=1; vkEnumeratePhysicalDevices(inst,&c,&pd); if (!c) return 2;
  float pr=1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount=1; q.pQueuePriorities=&pr;
  VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dc.queueCreateInfoCount=1; dc.pQueueCreateInfos=&q; if (vkCreateDevice(pd,&dc,nullptr,&dev)!=VK_SUCCESS) return 2;
  const int seeds=argc>1?atoi(argv[1]):5;
  if (argc>2 && argv[2][0]=='4') E={Vivas4K,int(sizeof(Vivas4K)/sizeof(int)),0,25*MiB,0,2.2,"4K, 16 GB (pool de texturas de video)"};
  printf("%s\n",E.nombre); std::vector<double> antes(seeds), antes_m(seeds); int fallo=0; double gmn=1e9,gmx=-1e9,gs=0,mmn=1e9,mmx=-1e9,ms=0;
  for (uint64_t b: {0ull,64ull,32ull,16ull,8ull}) { double mn=1e9,mx=0,s=0,me=0,bl=0,cr=0,vi=0; uint32_t nb=0,na=0,ll=0,sm=0;
    for (int k=0;k<seeds;k++){ Out o=Corre(100+k,b*MiB); if (o.mal) fallo=1; if (!b) { antes[k]=o.fin; antes_m[k]=o.medio; }
      if (b==16) { const double g=antes[k]-o.fin, m=antes_m[k]-o.medio; gmn=std::min(gmn,g); gmx=std::max(gmx,g); gs+=g/seeds; mmn=std::min(mmn,m); mmx=std::max(mmx,m); ms+=m/seeds; if (m<=0) fallo=1; }
      mn=std::min(mn,o.fin); mx=std::max(mx,o.fin); s+=o.fin/seeds; me+=o.medio/seeds; bl+=o.bloques/seeds; cr+=o.creado/seeds; vi+=o.vivo/seeds; na+=o.creadas/seeds; ll+=o.llamadas/seeds; sm=std::max(sm,o.segmax); nb=std::max(nb,o.nmax); }
    printf("%-18s | fin: vivo %3.0f en %4.0f MiB, sobrante (huecos + pool de imagenes) %3.0f (%3.0f-%3.0f) | sobrante medio %3.0f MiB | creadas %u, %4.0f MiB | reservas a la vez, max %u; vkAllocateMemory %u en 350 s (en un segundo, max %u)\n",
      b? (std::to_string(b)+" MiB fijo").c_str() : "ANTES (defecto 64)", vi, bl, s, mn, mx, me, na, cr, nb, ll, sm); fflush(stdout); }
  printf("16 MiB frente a ANTES: al final %+.0f MiB de media (%.0f a %.0f); media de la sesion %+.0f (%.0f a %.0f)\n", gs,gmn,gmx,ms,mmn,mmx);
  printf("%s\n", fallo? "FALLA":"BIEN"); return fallo;
}
