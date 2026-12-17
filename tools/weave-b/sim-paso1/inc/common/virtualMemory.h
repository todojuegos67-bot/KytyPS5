#pragma once
#include <cstdint>
#include <mutex>
#include <unordered_map>
namespace Common::VirtualMemory {
enum class Mode : uint32_t { NoAccess = 0, Read = 1, Write = 2, ReadWrite = 3, Execute = 4, ExecuteRead = 5, ExecuteWrite = 6, ExecuteReadWrite = 7 };
inline std::mutex g_pm; inline std::unordered_map<uint64_t, Mode> g_prot; // pagina -> modo (falso SO)
inline bool Protect(uint64_t a, uint64_t s, Mode m, Mode* old = nullptr) {
  std::lock_guard l(g_pm); if (old) { auto it = g_prot.find(a & ~4095ull); *old = it == g_prot.end() ? Mode::ReadWrite : it->second; }
  for (uint64_t p = a & ~4095ull; p < a + s; p += 4096) g_prot[p] = m; return true; }
inline Mode Get(uint64_t p) { std::lock_guard l(g_pm); auto it = g_prot.find(p); return it == g_prot.end() ? Mode::ReadWrite : it->second; }
}
