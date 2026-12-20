// Modelo del protocolo KYTY_WEAVE_WAKE_ONE (WaitPublished / PublishParcel / WakeAll de weave.cpp), copiado tal cual.
#include <atomic>
#include <array>
#include <thread>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <random>
#include <chrono>
constexpr uint32_t MaxWorkers=8;
struct R {
  std::atomic<uint64_t> published{0}, take{0};
  std::atomic<bool> stopping{false};
  struct alignas(64) WorkerWake { std::atomic<uint64_t> ticket{UINT64_MAX}; std::atomic<uint32_t> wake{0}; };
  std::array<WorkerWake,MaxWorkers> worker_wakes;
  uint32_t workers=4;
};
static uint32_t IdleSpins=4;
bool WaitPublished(R& r, uint64_t ticket, uint32_t worker){
  for (uint32_t spin=0; r.published.load(std::memory_order_acquire)<=ticket;) {
    if (r.stopping.load(std::memory_order_acquire)) return false;
    if (spin<IdleSpins){++spin; std::this_thread::yield(); continue;}
    auto& own=r.worker_wakes[worker];
    const auto seen=own.wake.load(std::memory_order_seq_cst);
    own.ticket.store(ticket,std::memory_order_seq_cst);
    if (r.published.load(std::memory_order_seq_cst)<=ticket && !r.stopping.load(std::memory_order_seq_cst))
      own.wake.wait(seen,std::memory_order_seq_cst);
    own.ticket.store(UINT64_MAX,std::memory_order_seq_cst);
    spin=0;
  }
  return true;
}
void Publish(R& r, uint64_t serial){
  r.published.store(serial+1,std::memory_order_seq_cst);
  for (uint32_t w=0; w<r.workers; ++w)
    if (auto& own=r.worker_wakes[w]; own.ticket.load(std::memory_order_seq_cst)<=serial){ own.wake.fetch_add(1,std::memory_order_seq_cst); own.wake.notify_one(); }
}
void WakeAll(R& r){ for(auto& w: r.worker_wakes){ w.wake.fetch_add(1,std::memory_order_seq_cst); w.wake.notify_all(); } }
int main(int argc,char**argv){
  int rounds = argc>1?atoi(argv[1]):200; uint64_t N= argc>2?atoll(argv[2]):20000;
  std::mt19937 rng(7);
  for(int round=0;round<rounds;++round){
    R r; r.workers=1+rng()%8; IdleSpins=rng()%3==0?0:(rng()%64);
    std::vector<std::atomic<uint32_t>> done(N);
    std::vector<std::thread> ts;
    for(uint32_t w=0;w<r.workers;++w) ts.emplace_back([&,w]{ for(;;){ uint64_t t=r.take.fetch_add(1,std::memory_order_relaxed); if(!WaitPublished(r,t,w)) return; if(t<N) done[t].fetch_add(1); } });
    uint32_t pause = rng()%4;
    for(uint64_t s=0;s<N;++s){ Publish(r,s); if(pause && rng()%97==0) std::this_thread::sleep_for(std::chrono::microseconds(rng()%50)); }
    // espera a que se procesen todos (sin parar): un despertar perdido se queda aqui
    auto t0=std::chrono::steady_clock::now();
    for(uint64_t s=0;s<N;){ if(done[s].load()) {++s; continue;} if(std::chrono::steady_clock::now()-t0>std::chrono::seconds(20)){ std::printf("COLGADO ronda %d ticket %llu\n",round,(unsigned long long)s); return 1;} std::this_thread::yield(); }
    r.stopping.store(true,std::memory_order_seq_cst); WakeAll(r);
    for(auto&t:ts) t.join();
    for(uint64_t s=0;s<N;++s) if(done[s].load()!=1){ std::printf("ticket %llu hecho %u veces\n",(unsigned long long)s,done[s].load()); return 1;}
  }
  std::printf("ok: %d rondas x %llu parcelas, 0 despertares perdidos, cada ticket una vez\n",rounds,(unsigned long long)N);
}
