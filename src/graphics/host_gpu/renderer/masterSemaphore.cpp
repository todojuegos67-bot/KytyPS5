#include "local/espera-hilos.h" // (espera-hilos)
#include "local/cadena.h"       // (paso-largo)
#include "graphics/host_gpu/renderer/masterSemaphore.h"

#include "common/assert.h"
#include "graphics/host_gpu/graphicContext.h"
#include "blackbox.h"
#include "live-census.h"
#include "live-counters.h"
#include "device-fault.h"

#include "local-platform.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace Libs::Graphics {

MasterSemaphore::MasterSemaphore(GraphicContext& graphics): m_graphics(graphics) {
	vk::SemaphoreTypeCreateInfo type_info {};
	type_info.semaphoreType = vk::SemaphoreType::eTimeline;
	type_info.initialValue  = 0;

	vk::SemaphoreCreateInfo create_info {};
	create_info.pNext = &type_info;

	const auto result = m_graphics.device.createSemaphore(&create_info, nullptr, &m_semaphore[0]);
	EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess || m_semaphore[0] == nullptr);

	bool        watched = false;
	const char* setting = std::getenv("KYTY_TIMELINE_WATCHER");
	if (setting != nullptr && setting[0] != '\0') {
		watched = setting[0] == '1';
	} else {
		// (32 reads of the new timeline, the second half timed: what one costs here.)
		uint64_t   counter = 0;
		const auto read    = [&] { (void)m_graphics.device.getSemaphoreCounterValue(m_semaphore[0], &counter); };
		for (int i = 0; i < 16; i++) read();
		const auto begin = std::chrono::steady_clock::now();
		for (int i = 0; i < 16; i++) read();
		const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count() / 16;
		watched         = us >= 1.0;
		static std::atomic<bool> told {false};
		if (!told.exchange(true)) {
			std::printf("Timeline reads: %.2f us each: %s\n", us,
			            watched ? "a thread watches the GPU's progress (KYTY_TIMELINE_WATCHER=0: read where asked)"
			                    : "read where asked");
			std::fflush(stdout);
		}
	}
	m_watched.store(watched, std::memory_order_release);
	if (watched) m_watcher = std::jthread([this](const std::stop_token& stop) { Watch(stop); });
}

void MasterSemaphore::StopWatcher() noexcept {
	if (m_watcher.joinable()) {
		m_watcher.request_stop();
		m_watcher.join();
	}
	m_watched.store(false, std::memory_order_release);
}

MasterSemaphore::~MasterSemaphore() {
	StopWatcher();
	for (auto& semaphore: m_semaphore)
		if (semaphore != nullptr) m_graphics.device.destroySemaphore(semaphore, nullptr);
	delete[] m_lane_of;
}

void MasterSemaphore::EnableLanes() {
	if (m_lanes_on) return;
	// (The watcher waits on one timeline only: with two lanes, Refresh reads both where asked.)
	StopWatcher();
	vk::SemaphoreTypeCreateInfo type_info {};
	type_info.semaphoreType = vk::SemaphoreType::eTimeline;
	type_info.initialValue  = 0;
	vk::SemaphoreCreateInfo create_info {};
	create_info.pNext = &type_info;
	EXIT_NOT_IMPLEMENTED(m_graphics.device.createSemaphore(&create_info, nullptr, &m_semaphore[1]) != vk::Result::eSuccess);
	m_lane_of = new std::atomic<uint8_t>[LaneRing] {};
	// (Ticks allocated before this belong to lane 0: the ring is zero.)
	m_last_tick[0].store(m_current_tick.load() - 1, std::memory_order_release);
	m_lanes_on = true;
}

void MasterSemaphore::Publish(int lane, uint64_t counter) noexcept {
	auto known = m_gpu_tick[lane].load(std::memory_order_acquire);
	while (known < counter &&
	       !m_gpu_tick[lane].compare_exchange_weak(known, counter, std::memory_order_release, std::memory_order_relaxed)) {
	}
}

// The watcher (lanes off only): each tick past the known one waited for (one not submitted yet too: a timeline wait
// may come first), then the timeline read once (the GPU may be further).
void MasterSemaphore::Watch(const std::stop_token& stop) {
	LocalPlatform::SetThreadName("Kyty.Timeline");
	while (!stop.stop_requested()) {
		const uint64_t        next = m_gpu_tick[0].load(std::memory_order_acquire) + 1;
		vk::SemaphoreWaitInfo wait_info {};
		wait_info.semaphoreCount = 1;
		wait_info.pSemaphores    = &m_semaphore[0];
		wait_info.pValues        = &next;
		const auto result        = m_graphics.device.waitSemaphores(&wait_info, 20'000'000ull); // (20 ms: a stop is seen)
		if (result == vk::Result::eTimeout) continue;
		if (result == vk::Result::eErrorDeviceLost) DeviceFault::Report();
		EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess);
		uint64_t counter = next;
		if (m_graphics.device.getSemaphoreCounterValue(m_semaphore[0], &counter) != vk::Result::eSuccess || counter == UINT64_MAX)
			DeviceFault::Report();
		Publish(0, std::max(counter, next));
	}
}

void MasterSemaphore::Refresh() {
	if (m_watched.load(std::memory_order_acquire)) return;
	for (int lane = 0; lane < (m_lanes_on ? 2 : 1); ++lane) {
		LiveCounters::Add(LiveCounters::TimelineQueries);
		if (LiveCensus::g_render) LiveCounters::Add(LiveCounters::TimelineQueriesRender);
		uint64_t   counter = 0;
		const auto result  = m_graphics.device.getSemaphoreCounterValue(m_semaphore[lane], &counter);
		// (A lost device's timeline reads UINT64_MAX: the first sign of the loss, often.)
		if (result == vk::Result::eErrorDeviceLost || counter == UINT64_MAX) DeviceFault::Report();
		EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess);
		Publish(lane, counter);
	}
}

void MasterSemaphore::WaitAll() {
	if (!m_lanes_on) {
		Wait(m_current_tick.load(std::memory_order_acquire) - 1);
		return;
	}
	for (int lane = 0; lane < 2; ++lane)
		if (const auto last = m_last_tick[lane].load(std::memory_order_acquire); last != 0) Wait(last);
}

void MasterSemaphore::Wait(uint64_t tick) {
	if (IsFree(tick)) {
		return;
	}
	Refresh();
	if (IsFree(tick)) {
		return;
	}
	const auto semaphore = HandleOf(tick);
	const Cadena::Espera cadena_gpu(Cadena::KGpu, reinterpret_cast<const void*>(Cadena::t_falta_rip)); // (paso-largo)

	Blackbox::InFlightScope fence_wait(Blackbox::g_fence_waits); // (the black box: a wait for the GPU, and since when)
	const EsperaHilos::Espera espera_hilos("la GPU (timeline; su envio puede estar en el grabador)"); // (espera-hilos)
	LiveCensus::Scope census(LiveCensus::GpuWait, reinterpret_cast<uint64_t>(__builtin_return_address(0)),
	                         reinterpret_cast<uint64_t>(__builtin_return_address(1)));
	LiveCensus::WaitScope waiting(LiveCensus::WaitGpu);
	vk::SemaphoreWaitInfo wait_info {};
	wait_info.semaphoreCount = 1;
	wait_info.pSemaphores    = &semaphore;
	wait_info.pValues        = &tick;

	// (A tick that does not come says every 5 s where the timeline is: a stalled GPU, 8 GB sim 10-12. KYTY_STALL_SECONDS:
	// another period - under Windows' 2 s GPU timeout, a hung GPU is reported before the reset.)
	static const uint64_t StallSeconds = [] {
		const char* value = std::getenv("KYTY_STALL_SECONDS");
		const auto  seconds = value != nullptr ? std::strtoull(value, nullptr, 10) : 0;
		return seconds != 0 ? seconds : uint64_t {5};
	}();
	for (uint32_t round = 1;; ++round) {
		const auto result = m_graphics.device.waitSemaphores(&wait_info, StallSeconds * 1000000000ull);
		if (result == vk::Result::eSuccess) break;
		if (result == vk::Result::eErrorDeviceLost) {
			// (A diagnostic's state too: what the GPU was in when it was reset, if it still reads.)
			if (const auto dump = DeviceFault::g_stall_dump.load(std::memory_order_acquire); dump != nullptr) {
				uint64_t now = 0;
				(void)m_graphics.device.getSemaphoreCounterValue(semaphore, &now);
				dump(now);
			}
			DeviceFault::Report();
			// (Not recoverable: every later submit and wait fails. Said plainly, before the exit, so the frame-generation
			// swapchain's "all 32 command lists in flight" waits after it read as what they are: its fences never signal.)
			std::printf("GPU device lost while waiting for %s tick %llu (see the device fault above): exiting\n",
			            LaneOf(tick) == 0 ? "graphics" : "compute", static_cast<unsigned long long>(tick));
			std::fflush(stdout);
			EXIT("GPU device lost (VK_ERROR_DEVICE_LOST) in waitSemaphores\n");
		}
		if (result != vk::Result::eTimeout) {
			// (Another error - out of memory and the like: logged and waited again a few times before giving up.)
			static std::atomic<uint32_t> errors {0};
			const auto                   count = errors.fetch_add(1) + 1;
			std::printf("waitSemaphores: tick %llu returned %s (%d), attempt %u\n", static_cast<unsigned long long>(tick),
			            vk::to_string(result).c_str(), static_cast<int>(result), count);
			std::fflush(stdout);
			EXIT_NOT_IMPLEMENTED(count > 8);
			continue;
		}
		uint64_t now = 0;
		(void)m_graphics.device.getSemaphoreCounterValue(semaphore, &now);
		std::printf("STALL %s timeline: tick %llu not reached after %llu s, at %llu\n", LaneOf(tick) == 0 ? "graphics" : "compute",
		            static_cast<unsigned long long>(tick), static_cast<unsigned long long>(round * StallSeconds),
		            static_cast<unsigned long long>(now));
		std::fflush(stdout);
		if (round == 1) {
			DeviceFault::ReportStall((uint64_t)(static_cast<VkSemaphore>(semaphore)), now, [&](uint64_t semaphore) { // NOLINT
				uint64_t value = 0;
				(void)m_graphics.device.getSemaphoreCounterValue(vk::Semaphore(reinterpret_cast<VkSemaphore>(semaphore)), &value);
				return value;
			}, tick);
		}
	}
	// (Watched, lanes off: the tick waited for is reached, the watcher may not have said so yet.)
	if (m_watched.load(std::memory_order_acquire)) {
		Publish(0, tick);
	} else {
		Refresh();
	}
}

} // namespace Libs::Graphics
