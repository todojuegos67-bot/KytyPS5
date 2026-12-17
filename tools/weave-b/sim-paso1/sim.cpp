// Simulacion paso 1 (wolv-weave-b): vista de respaldo (modelo fiel de GuestBackingStore::FindBacking con su cache por
// hilo + generacion, MappingEndOf y TryWriteCpuBacking de memory.cpp), WriteGuard y FreshMemory reales (cabeceras
// copiadas del fork) con lecturas, escrituras, liberaciones (unmap/remap) y protecciones concurrentes.
#include <atomic>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#include <array>
#include <algorithm>
extern "C" {
volatile std::atomic_uint32_t kyty_local_write_guard_mode{1};
volatile std::atomic_uint32_t kyty_local_speculate_mode{4};
volatile std::atomic_uint32_t kyty_local_table_target_read{0};
}
#include "write-guard.h"
#include "fresh-memory.h"

static constexpr uint64_t SLOT = 256 * 1024, SLOTS = 256, VA0 = 0x10'0000'0000ull, BSIZE = SLOTS * SLOT;
static uint8_t* g_base;
struct MapEntry { uint64_t vaddr, size, off; };
static std::mutex g_mutex;
static std::map<uint64_t, MapEntry> g_maps;
static std::atomic<uint64_t> g_gen{0};
struct Hist { uint64_t gen; uint32_t slot; int64_t off; };
static std::vector<Hist> g_hist; // bajo g_mutex
static bool FindContaining(uint64_t va, uint64_t sz, MapEntry* out) {
  if (sz == 0 || UINT64_MAX - va < sz) return false;
  auto n = g_maps.upper_bound(va); if (n == g_maps.begin()) return false;
  auto& e = std::prev(n)->second;
#ifdef BUG_RANGE
  if (va < e.vaddr + e.size) { *out = e; return true; }
#else
  if (va + sz <= e.vaddr + e.size) { *out = e; return true; }
#endif
  return false;
}
static bool RangeOk(uint64_t o, uint64_t s) { return s != 0 && o < BSIZE && s <= BSIZE - o; }
// == FindBacking de Wolverine (memoryAddressSpace.inc), misma logica de cache
static const uint8_t* FindBacking(uint64_t va, uint64_t sz) {
  if (sz == 0 || UINT64_MAX - va < sz) return nullptr;
  struct Cached { uint64_t gen = UINT64_MAX, vaddr = 0, size = 0, off = 0; };
  thread_local std::array<Cached, 8> cache{}; thread_local uint32_t next = 0;
  const auto gen = g_gen.load(std::memory_order_acquire);
  for (auto& c : cache) {
#ifdef BUG_CACHE_NOGEN
    if (c.gen != UINT64_MAX && va >= c.vaddr && va + sz <= c.vaddr + c.size)
#else
    if (c.gen == gen && va >= c.vaddr && va + sz <= c.vaddr + c.size)
#endif
    { auto o = c.off + va - c.vaddr; return RangeOk(o, sz) ? g_base + o : nullptr; }
  }
  std::lock_guard l(g_mutex); MapEntry e{};
  if (!FindContaining(va, sz, &e)) return nullptr;
  cache[next++ % 8] = {g_gen.load(std::memory_order_acquire), e.vaddr, e.size, e.off};
  auto o = e.off + va - e.vaddr; return RangeOk(o, sz) ? g_base + o : nullptr;
}
static uint64_t MappingEndOf(uint64_t va) { std::lock_guard l(g_mutex); MapEntry e{}; return FindContaining(va, 1, &e) ? e.vaddr + e.size : 0; }
static std::atomic<uint64_t> g_offload_lo{0}, g_offload_hi{0}, g_offgen{0}; // rango "soltado" (tex-offload)
static bool OffloadOverlaps(uint64_t va, uint64_t sz) { return va < g_offload_hi.load() && g_offload_lo.load() < va + sz; }
namespace Libs::LibKernel::Memory {
const uint8_t* TryGetBackingPointer(uint64_t va, uint64_t sz) {
#ifndef BUG_NO_OFFLOAD
  if (OffloadOverlaps(va, sz)) return nullptr;
#endif
  return FindBacking(va, sz); }
bool BackingView(uint64_t* b, uint64_t* s) { *b = (uint64_t)g_base; *s = BSIZE; return true; }
uint64_t BackingMappingEnd(uint64_t va) { return MappingEndOf(va); }
bool TryWriteCpuBacking(uint64_t va, const void* d, uint64_t sz) {
  if (!d || !sz || OffloadOverlaps(va, sz)) return false;
  auto* b = const_cast<uint8_t*>(FindBacking(va, sz));
  if (!b) return false;
  { std::lock_guard l(g_mutex); MapEntry e{}; if (!FindContaining(va, sz, &e)) return false; std::memcpy(g_base + e.off + va - e.vaddr, d, sz); }
  FreshMemory::MarkBacking((uint64_t)b, sz); return true; }
}
using namespace Libs::LibKernel::Memory;
static int64_t Truth(uint64_t gen, uint32_t slot) { // offset del slot en la generacion gen (-1: sin mapear)
  int64_t r = -1; for (auto& h : g_hist) { if (h.gen > gen) break; if (h.slot == slot) r = h.off; } return r; }
static void Remap(std::mt19937_64& rng) {
  uint32_t s = (rng() & 1) ? rng() % 8 : rng() % SLOTS; uint64_t va = VA0 + s * SLOT;
  std::lock_guard l(g_mutex);
  g_maps.erase(va); g_gen.fetch_add(1, std::memory_order_acq_rel); g_hist.push_back({g_gen.load(), s, -1});
  if (rng() % 4) { uint64_t off = ((s * 4 + rng() % 4) % SLOTS) * SLOT; g_maps.emplace(va, MapEntry{va, SLOT, off});
    g_gen.fetch_add(1, std::memory_order_acq_rel); g_hist.push_back({g_gen.load(), s, (int64_t)off}); }
}
int main(int argc, char** argv) {
  const uint64_t N = argc > 1 ? strtoull(argv[1], 0, 10) : 2000000;
  g_base = new uint8_t[BSIZE]();
  for (uint32_t s = 0; s < SLOTS; ++s) { uint64_t va = VA0 + s * SLOT; g_maps.emplace(va, MapEntry{va, SLOT, s * SLOT}); g_hist.push_back({0, s, (int64_t)(s * SLOT)}); }
  std::atomic<bool> stop{false}; std::atomic<uint64_t> errors{0}, reads{0}, writes{0}, guards{0}, faults{0};
  struct Rec { uint64_t gen; uint32_t slot; int64_t got; };
  // --- Vista de respaldo: lectores, escritores y liberaciones (remap/unmap) ---
  std::thread remapper([&] { std::mt19937_64 r(1); while (!stop) { Remap(r); if (r() % 8 == 0) { uint64_t lo = VA0 + (r() % SLOTS) * SLOT; g_offgen++; g_offload_hi = 0; g_offload_lo = lo; g_offload_hi = lo + SLOT; g_offgen++; } std::this_thread::yield(); } });
  std::vector<std::vector<Rec>> recs(4);
  std::vector<std::thread> rd;
  for (int t = 0; t < 4; ++t) rd.emplace_back([&, t] { std::mt19937_64 r(100 + t);
    for (uint64_t i = 0; i < N; ++i) { uint32_t s = (r() & 1) ? r() % 8 : r() % SLOTS; /* mitad en 8 slots calientes, como el hilo GPU */ uint64_t in = r() % SLOT, sz = 1 + r() % 4096; uint64_t va = VA0 + s * SLOT + in;
      uint64_t o1 = g_offgen.load(); uint64_t g1 = g_gen.load(std::memory_order_acquire); bool off = OffloadOverlaps(va, sz);
      const uint8_t* p = TryGetBackingPointer(va, sz);
      uint64_t g2 = g_gen.load(std::memory_order_acquire); bool off2 = OffloadOverlaps(va, sz); reads++;
      if (in + sz > SLOT) { if (p) errors++; continue; } // cruza mapeos: nunca puntero
      if (off && off2 && p) { errors++; continue; }      // soltado (estable): nunca puntero
      if (g1 == g2 && !off && !off2 && o1 == g_offgen.load() && !(o1 & 1)) recs[t].push_back({g1, s, p ? (int64_t)(p - g_base - in) : -1});
      if ((i & 63) == 0) { uint8_t buf[64]; memset(buf, t, 64); uint64_t w = VA0 + s * SLOT + (r() % (SLOT - 64));
        if (TryWriteCpuBacking(w, buf, 64)) writes++; if (TryWriteCpuBacking(VA0 + s * SLOT + SLOT - 8, buf, 64)) errors++; }
    } });
  // --- WriteGuard real: armado (hilo GPU), levantado (subidas), Honour (protecciones), Drop (unmap), fallos del juego ---
  static std::atomic<uint64_t> lifts{0}; WriteGuard::g_upload_done = [] { return lifts.load(); };
  std::mutex qm; std::vector<std::pair<uint64_t, uint64_t>> q;
  std::thread gpu([&] { std::mt19937_64 r(7); while (!stop) { uint64_t page = VA0 + (r() % 512) * 4096;
      auto lock = WriteGuard::TakeArm(page, page + 4096); auto tok = WriteGuard::NextToken();
      if (WriteGuard::Arm(page, tok)) { guards++; std::lock_guard l(qm); q.push_back({page, tok}); }
      lock.unlock(); (void)WriteGuard::GuardedBacking(page, 64);
      if (r() % 64 == 0) { uint64_t d = VA0 + (r() % 512) * 4096; WriteGuard::Drop(d, 4096); // unmap + mapa nuevo (en el hilo GPU, como SendCommandSync)
        auto l2 = WriteGuard::TakeArm(d, d + 4096); Common::VirtualMemory::Protect(d, 4096, Common::VirtualMemory::Mode::ReadWrite); } } });
  std::thread upl([&] { while (!stop) { std::pair<uint64_t, uint64_t> it{0, 0}; { std::lock_guard l(qm); if (!q.empty()) { it = q.front(); q.erase(q.begin()); } }
      if (it.first) { WriteGuard::Lift(it.first, it.second); lifts++; } else std::this_thread::yield(); } });
  std::thread hon([&] { std::mt19937_64 r(9); while (!stop) { uint64_t a = VA0 + (r() % 512) * 4096, s = 4096 * (1 + r() % 8);
      auto m = (r() & 1) ? Common::VirtualMemory::Mode::Read : Common::VirtualMemory::Mode::ReadWrite;
#ifdef BUG_HONOUR
      Common::VirtualMemory::Protect(a, s, m);
#else
      (void)WriteGuard::Honour(a, s, m, [&](uint64_t x, uint64_t y) { return Common::VirtualMemory::Protect(x, y, m); });
#endif
      } });
  std::thread chk([&] { while (!stop) { std::shared_lock l(WriteGuard::g_lock);
      for (auto& [p, e] : WriteGuard::g_pages) if (Common::VirtualMemory::Get(p) != Common::VirtualMemory::Mode::NoAccess) { errors++; break; } } });
  std::thread game([&] { std::mt19937_64 r(11); while (!stop) { uint64_t p = VA0 + (r() % 512) * 4096;
      if (Common::VirtualMemory::Get(p) == Common::VirtualMemory::Mode::NoAccess) { if (WriteGuard::OnFault(p, 0)) faults++; } std::this_thread::yield(); } });
  for (auto& t : rd) t.join(); stop = true; remapper.join(); gpu.join(); upl.join(); hon.join(); chk.join(); game.join();
  // levantar lo que quede y comprobar: ninguna pagina guardada, ninguna sin acceso
  for (auto& [p, tok] : q) WriteGuard::Lift(p, tok);
  if (!WriteGuard::g_pages.empty() || WriteGuard::g_count.load() != 0) errors++;
  for (uint64_t i = 0; i < 512; ++i) if (Common::VirtualMemory::Get(VA0 + i * 4096) == Common::VirtualMemory::Mode::NoAccess) { errors++; break; }
  for (auto& b : WriteGuard::g_filter) if (b.load()) { errors++; break; }
  // comparar cada lectura estable contra la verdad (historial)
  uint64_t checked = 0, diffs = 0;
  for (auto& v : recs) for (auto& c : v) { checked++; if (Truth(c.gen, c.slot) != c.got) diffs++; }
  // FreshMemory: marcas concurrentes contra el conjunto exacto
  auto* st = FreshMemory::Get(); std::vector<std::thread> fm; std::vector<std::vector<uint64_t>> marked(4);
  for (int t = 0; t < 4; ++t) fm.emplace_back([&, t] { std::mt19937_64 r(50 + t); for (uint64_t i = 0; i < N / 8; ++i) { uint64_t a = r() % BSIZE, s = 1 + r() % (3 * FreshMemory::Granule);
      if (a + s > BSIZE) s = BSIZE - a; FreshMemory::MarkBacking((uint64_t)g_base + a, s); for (uint64_t g = a >> 16; g <= (a + s - 1) >> 16; ++g) marked[t].push_back(g); } });
  for (auto& t : fm) t.join();
  std::vector<bool> want(st->granules); for (auto& v : marked) for (auto g : v) want[g] = true;
  uint64_t fdiff = 0; for (uint64_t g = 0; g < st->granules; ++g) if (FreshMemory::IsWritten(*st, g) != want[g]) fdiff++;
  // MappingEndOf
  uint64_t mdiff = 0; for (uint32_t s = 0; s < SLOTS; ++s) { auto e = MappingEndOf(VA0 + s * SLOT + 5); int64_t tr = Truth(UINT64_MAX, s); if (e != (tr < 0 ? 0 : VA0 + (s + 1) * SLOT)) mdiff++; }
  printf("lecturas=%llu comprobadas=%llu escrituras=%llu guardas=%llu fallos-esperados=%llu | DIFERENCIAS: vista=%llu errores=%llu fresh=%llu mapend=%llu\n",
    (unsigned long long)reads.load(), (unsigned long long)checked, (unsigned long long)writes.load(), (unsigned long long)guards.load(), (unsigned long long)faults.load(),
    (unsigned long long)diffs, (unsigned long long)errors.load(), (unsigned long long)fdiff, (unsigned long long)mdiff);
  return (diffs || errors || fdiff || mdiff) ? 1 : 0;
}
