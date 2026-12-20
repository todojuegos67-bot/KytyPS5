// TSan de KYTY_SRT_HUECO con srtIdleWork.h real: hilo GPU (espera con operaciones y antes de dormir),
// hilo "GPU host" que termina ticks, otro hilo que tambien llama a PopPendingOperations (como
// FaultManager) y otro que difiere operaciones bajo el mismo candado que CommandScheduler.
// g++ -std=c++20 -O1 -g -fsanitize=thread -I../../../src tsan.cpp && ./a.out
#include "graphics/guest_gpu/srtIdleWork.h"

#include <atomic>
#include <cstdio>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace H = Libs::Graphics::SrtHueco;

struct Sched {
	std::atomic<uint64_t> current {1}, gpu {0};
	std::mutex            op_mutex;
	std::queue<std::pair<uint64_t, uint64_t>> ops; // tick, id
	std::atomic<uint64_t> ran {0}, bad {0};
	uint64_t              last_id = 0; // under op_mutex: FIFO check
	std::mutex            renderer;    // RendererScope

	bool     Active() const { return true; }
	uint64_t CurrentTick() const { return current.load(); }
	uint64_t OldestPendingTick() {
#ifndef RACE
		std::lock_guard l(op_mutex); // -DRACE: sin el candado (error metido; TSan lo tiene que cazar)
#endif
		return ops.empty() ? 0 : ops.front().first;
	}
	bool IsFree(uint64_t t) const { return gpu.load() >= t; }
	bool WaitFor(uint64_t t, uint64_t ns) {
		const auto until = std::chrono::steady_clock::now() + std::chrono::nanoseconds(ns);
		while (!IsFree(t)) {
			if (t >= CurrentTick() || std::chrono::steady_clock::now() >= until) return false;
			std::this_thread::yield();
		}
		return true;
	}
	void PopPendingOperations() {
		for (;;) {
			std::pair<uint64_t, uint64_t> op;
			{
				std::lock_guard l(op_mutex);
				if (ops.empty() || !IsFree(ops.front().first)) return;
				op = ops.front();
				ops.pop();
				if (op.second <= last_id) bad++;
				last_id = op.second;
			}
			if (!IsFree(op.first)) bad++;
			ran++;
		}
	}
	uint64_t next_id = 1; // under op_mutex
	void     Defer() {
        std::lock_guard l(op_mutex);
        ops.push({current.load(), next_id++});
	}
};

int main() {
	Sched             s;
	std::atomic<bool> stop {false};
	std::thread gpu([&] {
		while (!stop) {
			const auto c = s.current.load();
			if (s.gpu.load() + 1 < c) s.gpu.fetch_add(1);
			std::this_thread::sleep_for(std::chrono::microseconds(20));
		}
	});
	// sin el candado del renderer: solo el de las operaciones protege la cola (lo mas duro)
	std::thread fault([&] {
		while (!stop) {
			s.PopPendingOperations();
			std::this_thread::yield();
		}
	});
	std::thread deferrer([&] {
		while (!stop) {
			s.Defer();
			std::this_thread::sleep_for(std::chrono::microseconds(5));
		}
	});
	H::Stats    stats;
	auto        scope = [&](auto&& f) {
        std::lock_guard r(s.renderer);
        f();
	};
	for (int i = 0; i < 200000; i++) {
		s.Defer();
		if (i % 7 == 0) s.current.fetch_add(1); // Flush
		if (i % 13 == 0) {
			const uint64_t pending = s.current.load() - 1;
			while (!H::WaitDoingOperations(s, scope, pending, 2'000'000, stats)) {
			}
			if (!s.IsFree(pending)) s.bad++;
		}
		if (i % 17 == 0) {
			while (H::RunFreeOperations(s, scope, stats)) {
			}
		}
	}
	stop = true;
	gpu.join();
	fault.join();
	deferrer.join();
	std::printf("operaciones %llu, errores %llu, pops en espera %llu, antes de dormir %llu\n",
	            static_cast<unsigned long long>(s.ran.load()), static_cast<unsigned long long>(s.bad.load()),
	            static_cast<unsigned long long>(stats.pops), static_cast<unsigned long long>(stats.empty_pops));
	return s.bad.load() == 0 ? 0 : 1;
}
