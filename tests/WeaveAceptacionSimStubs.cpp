// (WeaveAceptacionSim) Compilar: clang++ -std=c++20 -O2 -DKYTY_LOCAL_VULKAN_RECORDING=1 <includes de src> src/local/weave.cpp
// tests/WeaveAceptacionSim.cpp tests/WeaveAceptacionSimStubs.cpp -lpthread
// Stubs de plataforma para la simulacion (el 9950X3D: 16 nucleos, 32 hilos, sin clase de eficiencia).
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <atomic>
namespace Common { [[noreturn]] void DbgExit(int c){ std::fprintf(stderr,"EXIT %d\n",c); std::abort(); } void DbgExitIfHandler(const char* a,const char* b,int l){ std::fprintf(stderr,"EXIT_IF %s %s:%d\n",a,b,l);} }
namespace Libs::Graphics::Scout { bool Running() noexcept { return true; } }
namespace LocalPlatform {
void AvoidCpuList(const char*) {}
void CoreCounts(uint32_t& c, uint32_t& p, uint32_t& l) { c = 16; p = 32; l = 32; }
bool FlushProcessWriteBuffers() { std::atomic_thread_fence(std::memory_order_seq_cst); return true; }
uint64_t PhysicalMemory() { return uint64_t{32} << 30; }
void ReleaseRenderCore() {}
void SetThreadName(const char*) {}
bool ProcessCpusIdleTime(uint64_t*, uint64_t*) { return false; } // (g++ -fsanitize=thread lo enlaza: SpinGate::Measure)
}
namespace LocalVulkanRecording { void SetSecondaryWeave(bool) {} }
