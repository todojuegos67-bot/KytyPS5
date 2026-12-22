#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <regex>
#include <set>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "SDL.h"
#define _WIN32 1
#include "port/ds-update.h"
#undef _WIN32
// The launcher's clocks: the harness' own time.
extern double g_arnes_time;
namespace std::chrono {
struct arnes_clock {
	using duration   = std::chrono::nanoseconds;
	using rep        = duration::rep;
	using period     = duration::period;
	using time_point = std::chrono::time_point<arnes_clock>;
	static constexpr bool is_steady = true;
	static time_point     now() { return time_point(duration(static_cast<rep>(g_arnes_time * 1e9))); }
};
}
#define steady_clock arnes_clock
#define SDL_GetPerformanceCounter() (static_cast<Uint64>(g_arnes_time * 1e9))
#define SDL_GetPerformanceFrequency() (static_cast<Uint64>(1000000000))
#define SDL_SetTextureScaleMode(...) ((void)0)
// Windows bits of code the harness never runs.
using DWORD = unsigned long;
#define KYTY_ARNES 1
struct ImDrawList;
void ArnesFondo(ImDrawList* dl, float w, float h);
#define PAGE_EXECUTE_READWRITE 0x40
inline int       VirtualProtect(void*, size_t, DWORD, DWORD*) { return 0; }
inline long long InterlockedCompareExchange64(volatile long long*, long long, long long) { return 0; }
inline void*     GetCurrentProcess() { return nullptr; }
inline int       FlushInstructionCache(void*, void*, size_t) { return 0; }
inline int       _putenv_s(const char* k, const char* v) { return setenv(k, v, 1); }
