// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifndef EMULATOR_SRC_LOCAL_VIGIA_RAM_H_
#define EMULATOR_SRC_LOCAL_VIGIA_RAM_H_
// KYTY_VIGIA_RAM=1 (off by default): a RAM watcher for 16 GB PCs that cannot freeze the game.
//
// Its own thread, normal priority. Waits until the game has flipped `start_flips` frames (the first world), then every
// 2 s reads only GlobalMemoryStatusEx (available RAM and commit room). It never walks the game's memory (no
// VirtualQuery), never compacts a heap (no HeapCompact / HeapSetInformation / mi_collect) and takes no address-space
// or heap lock. When the room (the smaller of available RAM and commit left) falls under KYTY_VIGIA_RAM_MB (default
// 1536 MiB) it calls MemGuard::OnPressureNoBlock (try_lock, no wait). Log: a [vigia-ram] line every 30 s and on
// pressure.
#include <cstdint>

namespace VigiaRam {

struct Sample {
	uint64_t ram_avail = 0, commit_room = 0; // bytes
	bool     ok        = false;
};

using FlipsFn    = uint64_t (*)();
using SampleFn   = Sample (*)();
using PressureFn = uint64_t (*)(const char*);

struct Config {
	uint64_t   start_flips  = 600;
	uint32_t   period_ms    = 2000;
	uint32_t   log_every_ms = 30000;
	uint64_t   threshold    = 1536ull << 20u;
	SampleFn   sample       = nullptr; // nullptr: GlobalMemoryStatusEx (tests pass a fake)
	PressureFn pressure     = nullptr; // nullptr: MemGuard::OnPressureNoBlock
};

// Reads KYTY_VIGIA_RAM / KYTY_VIGIA_RAM_MB; off: one getenv, nothing else. True when the thread started.
bool Start(FlipsFn flips);
// Tests: start with a given config (no env).
bool StartWith(FlipsFn flips, const Config& cfg);
// Tests: stop and join the thread.
void Stop();
// Counters (tests and log).
[[nodiscard]] uint64_t Samples();
[[nodiscard]] uint64_t Pressures();

} // namespace VigiaRam

#endif
