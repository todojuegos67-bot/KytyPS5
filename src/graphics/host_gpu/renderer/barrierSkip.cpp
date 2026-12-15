#include "graphics/host_gpu/renderer/barrierSkip.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace Libs::Graphics::BarrierSkip {

namespace {
std::atomic<uint32_t> g_next_tag {1};
thread_local uint32_t t_tag = 0;
thread_local Core     t_core;
thread_local Mark     t_next_dispatch;
thread_local Mark     t_command_dispatch;
thread_local Mark     t_command_flush;

std::atomic<uint64_t> g_emu {0};
std::atomic<uint64_t> g_flushes {0}, g_held {0}, g_now {0}, g_judged {0}, g_independent {0}, g_unjudgeable {0},
    g_passed {0}, g_skipped {0};
std::atomic<int64_t> g_last {0};

uint32_t Tag() {
	if (t_tag == 0) t_tag = g_next_tag.fetch_add(1, std::memory_order_relaxed);
	return t_tag;
}

void Report() {
	const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                     std::chrono::steady_clock::now().time_since_epoch())
	                     .count();
	auto prev = g_last.load(std::memory_order_relaxed);
	if (prev == 0) {
		g_last.compare_exchange_strong(prev, now);
		return;
	}
	if (now - prev < 5000 || !g_last.compare_exchange_strong(prev, now)) return;
	const double s = static_cast<double>(now - prev) / 1000.0;
	std::fprintf(stderr,
	             "[barrier-skip] %.1f s: CS flushes %.0f/s (held %.0f, recorded at once %.0f), never recorded %.0f/s; "
	             "dispatches judged %.0f/s (independent %.0f, unjudgeable %.0f), passed a held flush %.0f/s\n",
	             s, static_cast<double>(g_flushes.exchange(0)) / s, static_cast<double>(g_held.exchange(0)) / s,
	             static_cast<double>(g_now.exchange(0)) / s, static_cast<double>(g_skipped.exchange(0)) / s,
	             static_cast<double>(g_judged.exchange(0)) / s, static_cast<double>(g_independent.exchange(0)) / s,
	             static_cast<double>(g_unjudgeable.exchange(0)) / s, static_cast<double>(g_passed.exchange(0)) / s);
	if (EmuEnabled()) {
		std::fprintf(stderr, "[barrier-skip] emulator dispatch barriers %.0f/s (counted with the flushes above)\n",
		             static_cast<double>(g_emu.exchange(0)) / s);
	}
	std::fflush(stderr);
}
} // namespace

bool EmuEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_EMU_BARRIER_SKIP");
		const bool  on    = value != nullptr && value[0] == '1';
		if (on) std::fprintf(stderr, "[barrier-skip] emulator dispatch barriers on (KYTY_EMU_BARRIER_SKIP=1)\n");
		return on;
	}();
	return enabled;
}

bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_BARRIER_SKIP");
		const bool  on    = (value != nullptr && value[0] == '1') || EmuEnabled();
		if (on) std::fprintf(stderr, "[barrier-skip] on (KYTY_BARRIER_SKIP=1)\n");
		return on;
	}();
	return enabled;
}

Mark NoteFlush() {
	g_flushes.fetch_add(1, std::memory_order_relaxed);
	Mark m;
	m.tag = Tag();
	m.seq = t_core.Flush();
	return m;
}
Mark NoteEmuBarrier() {
	g_emu.fetch_add(1, std::memory_order_relaxed);
	return NoteFlush();
}
void NoteFullBarrier() {
	t_core.FullBarrier();
}
Mark JudgeDispatch(const Access& access) {
	g_judged.fetch_add(1, std::memory_order_relaxed);
	if (!access.judgeable) g_unjudgeable.fetch_add(1, std::memory_order_relaxed);
	const auto v = t_core.Judge(access);
	if (v.independent) g_independent.fetch_add(1, std::memory_order_relaxed);
	Report();
	return {Tag(), v.seq, v.independent};
}
void SetNextDispatch(const Mark& mark) noexcept {
	t_next_dispatch = mark;
}
Mark TakeNextDispatch() noexcept {
	const Mark m    = t_next_dispatch;
	t_next_dispatch = {};
	return m;
}
void SetCommandDispatch(const Mark& mark) noexcept {
	t_command_dispatch = mark;
}
void SetCommandFlush(const Mark& mark) noexcept {
	t_command_flush = mark;
}
Mark TakeCommandDispatch() noexcept {
	const Mark m       = t_command_dispatch;
	t_command_dispatch = {};
	return m;
}
Mark TakeCommandFlush() noexcept {
	const Mark m    = t_command_flush;
	t_command_flush = {};
	return m;
}
void NoteHeld(bool held) noexcept {
	(held ? g_held : g_now).fetch_add(1, std::memory_order_relaxed);
}
void NotePassed() noexcept {
	g_passed.fetch_add(1, std::memory_order_relaxed);
}
void NoteSkipped() noexcept {
	g_skipped.fetch_add(1, std::memory_order_relaxed);
}

} // namespace Libs::Graphics::BarrierSkip
