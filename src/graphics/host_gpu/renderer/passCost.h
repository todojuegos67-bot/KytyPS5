#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PASSCOST_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PASSCOST_H_

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <source_location>
#include <string>
#include <unordered_map>
#include <vector>

#include <cstring>

#include <vulkan/vulkan.hpp>

#include "graphics/host_gpu/renderer/gpuProfile.h"

// KYTY_PASS_COST=1 (off by default; a measuring cmd turns it on): what each pass of the game costs
// per frame, "[pass-cost]" every 5 s with the top 15 by GPU ms and the top 15 by CPU ms.
// A pass is the innermost Agc marker (sceAgcDcbPushMarker/PopMarker, PM4 NOP R_PUSH_MARKER, its
// name) when the game emits them, otherwise the pixel shader of a draw ("ps:<hash>"), the compute
// shader of a dispatch ("cs:<hash>") or an indirect replay ("replay:<hash>").
// Sampled: one draw/dispatch in KYTY_PASS_COST_SAMPLE (default 64: each timed draw is a
// BOTTOM_OF_PIPE drain, 1 in 4 inflated the GPU frame it measured) is timed (a timestamp pair on
// the GPU in a ring of query slots reset from the host (hostQueryReset) and read back without waiting; the CPU recording time on the GPU
// thread) and counted that many times, so the per-frame figures are estimates of the full cost.
namespace Libs::Graphics::PassCost {

inline bool Enabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_PASS_COST");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}

inline uint32_t SampleEvery() {
	static const uint32_t every = [] {
		const char* value = std::getenv("KYTY_PASS_COST_SAMPLE");
		const long  n     = value != nullptr ? std::strtol(value, nullptr, 10) : 64;
		return static_cast<uint32_t>(std::clamp(n, 1L, 64L));
	}();
	return every;
}

namespace Detail {
inline std::mutex                             g_marker_mutex;
inline std::vector<uint64_t>                  g_marker_stack;
inline std::unordered_map<uint64_t, std::string> g_names;
inline std::atomic<uint64_t>                  g_markers_seen {0};
inline std::atomic<uint64_t>                  g_marker_top {0};
inline std::atomic<bool>                      g_marker_top_split {false};
inline std::unordered_map<uint64_t, bool>     g_split; // marker key -> split by shader
inline std::unordered_map<uint64_t, bool>     g_split_keys; // "<marker>/cs:<hash>" entries
// KYTY_PASS_COST_SPLIT (default "Late Skinn"; "0" off): comma list of marker-name substrings whose
// dispatches/draws are reported per shader ("<marker>/cs:<hash>") instead of as one pass, so the
// shaders behind an expensive pass (hash, count per frame) show up in the same [pass-cost] run.
inline bool SplitName(const std::string& name) {
	static const std::vector<std::string> list = [] {
		std::vector<std::string> out;
		const char* value = std::getenv("KYTY_PASS_COST_SPLIT");
		std::string text  = value != nullptr ? value : "Late Skinn";
		if (text == "0") return out;
		size_t start = 0;
		while (start <= text.size()) {
			const size_t comma = text.find(',', start);
			const size_t end   = comma == std::string::npos ? text.size() : comma;
			if (end > start) out.push_back(text.substr(start, end - start));
			if (comma == std::string::npos) break;
			start = comma + 1;
		}
		return out;
	}();
	for (const auto& part: list) {
		if (name.find(part) != std::string::npos) return true;
	}
	return false;
}
inline uint64_t HashName(const char* s) {
	uint64_t h = 1469598103934665603ull;
	for (; *s != 0; s++) h = (h ^ static_cast<uint8_t>(*s)) * 1099511628211ull;
	return h | (1ull << 63u);
}
} // namespace Detail

// CpOpPushMarker / CpOpPopMarker (pm4Handlers.cpp).
inline void PushMarker(const char* name, uint32_t max_chars) {
	if (!Enabled() && !GpuProfile::Enabled()) return; // KYTY_GPU_PROFILE names passes too
	std::string text(name, strnlen(name, max_chars));
	const uint64_t key = Detail::HashName(text.c_str());
	std::lock_guard lock(Detail::g_marker_mutex);
	const auto split = Detail::g_split.try_emplace(key, false);
	if (split.second) split.first->second = Detail::SplitName(text);
	Detail::g_names.try_emplace(key, std::move(text));
	if (Detail::g_marker_stack.size() < 64u) Detail::g_marker_stack.push_back(key);
	Detail::g_marker_top.store(key, std::memory_order_relaxed);
	Detail::g_marker_top_split.store(split.first->second, std::memory_order_relaxed);
	Detail::g_markers_seen.fetch_add(1, std::memory_order_relaxed);
}
inline void PopMarker() {
	if (!Enabled() && !GpuProfile::Enabled()) return;
	std::lock_guard lock(Detail::g_marker_mutex);
	if (!Detail::g_marker_stack.empty()) Detail::g_marker_stack.pop_back();
	const uint64_t top = Detail::g_marker_stack.empty() ? 0 : Detail::g_marker_stack.back();
	Detail::g_marker_top.store(top, std::memory_order_relaxed);
	const auto split = Detail::g_split.find(top);
	Detail::g_marker_top_split.store(split != Detail::g_split.end() && split->second, std::memory_order_relaxed);
}

// kind: 0 draw (ps), 1 dispatch (cs), 2 replay. The open marker wins over the shader.
inline uint64_t Key(uint32_t kind, uint64_t shader_hash) {
	const uint64_t marker = Detail::g_marker_top.load(std::memory_order_relaxed);
	if (marker != 0 && Detail::g_marker_top_split.load(std::memory_order_relaxed)) {
		// "<marker>/cs:<hash>": its own entry, named once.
		static const char* const Kinds[] = {"ps", "cs", "replay", "?"};
		const uint64_t key = (marker ^ (shader_hash * 0x9e3779b97f4a7c15ull) ^ kind) | (1ull << 63u);
		std::lock_guard lock(Detail::g_marker_mutex);
		if (Detail::g_names.find(key) == Detail::g_names.end()) {
			const auto it = Detail::g_names.find(marker);
			char text[48];
			std::snprintf(text, sizeof(text), "/%s:%016llx", Kinds[kind & 3u], static_cast<unsigned long long>(shader_hash));
			Detail::g_names.emplace(key, (it != Detail::g_names.end() ? it->second : std::string("?")) + text);
			Detail::g_split_keys.emplace(key, true);
		}
		return key;
	}
	if (marker != 0) return marker;
	return (shader_hash & 0x3fffffffffffffffull) | (static_cast<uint64_t>(kind) << 61u);
}


// KYTY_PASS_COST=1, second line "[gpu-gap]" (same 5 s window as "[pass-cost]"): where the GPU frame
// goes OUTSIDE the game's draws and dispatches, so that the parts add up to the frametime.
//  busy/idle: every primary command buffer gets a timestamp at its start and its end (all of them,
//    not sampled); the union of those spans is the time the GPU had emulator work queued, the rest
//    of the window is idle (the GPU waited for the CPU: submission, present, fences).
//  categories (barrierMerge.cpp hooks, one call in KYTY_PASS_COST_SAMPLE timed, scaled up):
//    barriers: TOP_OF_PIPE before and after, i.e. how long the command processor was held at the
//      barrier waiting for the work in front of it (an upper bound of the bubble it makes), split
//      in full (ALL_COMMANDS->ALL_COMMANDS memory), image (layout transitions) and partial;
//    copies, blits, resolves, clears, fills, render pass begin (load) and end (store), AS builds:
//      BOTTOM_OF_PIPE before and after, the time the command adds once the work before it is done.
//  top barrier sites by wait (CommandRecorder call sites; "coalesced" = a KYTY_BARRIER_COALESCE group).
namespace Gap {
// KYTY_PASS_COST_GAP_SAMPLE (default 64): one emulator command in that many is timed.
inline uint32_t GapSampleEvery() {
	static const uint32_t every = [] {
		const char* value = std::getenv("KYTY_PASS_COST_GAP_SAMPLE");
		const long  n     = value != nullptr ? std::strtol(value, nullptr, 10) : 64;
		return static_cast<uint32_t>(std::clamp(n, 1L, 256L));
	}();
	return every;
}
enum Cat : uint32_t {
	BarrierFull, BarrierImage, BarrierPart, Copy, Blit, Resolve, Clear, Fill, RpBegin, RpEnd, AsBuild, CatCount,
	Span = 31,
};
inline const char* CatName(uint32_t c) {
	static const char* const Names[] = {"barrier-full", "barrier-image", "barrier-part", "copy",  "blit",   "resolve",
	                                    "clear",        "fill",          "rp-begin",     "rp-end", "as-build"};
	return c < CatCount ? Names[c] : "?";
}

class Meter {
public:
	static Meter& Get() {
		static Meter meter;
		return meter;
	}
	[[nodiscard]] bool Ready() const { return m_ready.load(std::memory_order_acquire); }
	void Init(vk::Device device, float period_ns, PFN_vkCmdWriteTimestamp write) {
		std::lock_guard lock(m_mutex);
		if (m_ready.load(std::memory_order_relaxed) || m_failed || write == nullptr) return;
		VkQueryPoolCreateInfo info {};
		info.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
		info.queryType  = VK_QUERY_TYPE_TIMESTAMP;
		info.queryCount = Slots * 2u;
		VkQueryPool pool = VK_NULL_HANDLE;
		if (VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateQueryPool(device, &info, nullptr, &pool) != VK_SUCCESS) {
			m_failed = true;
			return;
		}
		m_device    = device;
		m_pool      = pool;
		m_period_ns = period_ns;
		m_write     = write;
		m_free.reserve(Slots);
		for (uint32_t i = Slots; i > 0; i--) m_free.push_back(i - 1u);
		m_ready.store(true, std::memory_order_release);
	}
	// A timed command: Open before it, Close after it (slot -1: not timed).
	int32_t Open(VkCommandBuffer command, uint32_t cat, const void* site) {
		static std::atomic<uint32_t> counter {0};
		if (counter.fetch_add(1, std::memory_order_relaxed) % GapSampleEvery() != 0) return -1;
		std::lock_guard lock(m_mutex);
		const int32_t slot = Take(cat, site, GapSampleEvery());
		if (slot >= 0) {
			m_write(command, cat <= BarrierPart ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
			        m_pool, static_cast<uint32_t>(slot) * 2u);
		}
		return slot;
	}
	void Close(VkCommandBuffer command, int32_t slot) {
		if (slot < 0) return;
		const uint32_t cat = m_cat[slot];
		m_write(command, cat <= BarrierPart ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
		        m_pool, static_cast<uint32_t>(slot) * 2u + 1u);
		std::lock_guard lock(m_mutex);
		m_state[slot] = StateRecorded;
	}
	// Primary command buffers: after vkBeginCommandBuffer and before vkEndCommandBuffer.
	void SpanBegin(VkCommandBuffer command) {
		std::lock_guard lock(m_mutex);
		const auto it = m_spans.find(command);
		if (it != m_spans.end()) { // begun again without an end: the old span is dropped
			Free(it->second);
			m_spans.erase(it);
		}
		const int32_t slot = Take(Span, nullptr, 1);
		if (slot < 0) return;
		m_spans.emplace(command, slot);
		m_write(command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, m_pool, static_cast<uint32_t>(slot) * 2u);
	}
	void SpanEnd(VkCommandBuffer command) {
		std::lock_guard lock(m_mutex);
		const auto it = m_spans.find(command);
		if (it == m_spans.end()) return;
		const int32_t slot = it->second;
		m_spans.erase(it);
		m_write(command, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, m_pool, static_cast<uint32_t>(slot) * 2u + 1u);
		m_state[slot] = StateRecorded;
	}
	// From PassCost::Meter::Report (its window). draw_gpu_ms: [pass-cost] GPU ms per frame.
	void Report(double seconds, double frames, double draw_gpu_ms) {
		std::lock_guard lock(m_mutex);
		Harvest();
		// Union of the spans.
		std::sort(m_intervals.begin(), m_intervals.end());
		double busy = 0.0, first = 0.0, last = 0.0;
		uint64_t cur_b = 0, cur_e = 0;
		bool open = false;
		for (const auto& [b, e] : m_intervals) {
			if (!open) {
				cur_b = b, cur_e = e, open = true;
				first = static_cast<double>(b);
				continue;
			}
			if (b > cur_e) {
				busy += static_cast<double>(cur_e - cur_b);
				cur_b = b;
			}
			cur_e = std::max(cur_e, e);
		}
		if (open) {
			busy += static_cast<double>(cur_e - cur_b);
			last = static_cast<double>(cur_e);
		}
		const double busy_ms  = busy * m_period_ns / 1e6 / frames;
		const double frame_ms = seconds * 1000.0 / frames;
		double       cat_sum  = 0.0;
		std::string  cats;
		for (uint32_t c = 0; c < CatCount; c++) {
			const double ms = static_cast<double>(m_cat_ns[c]) / 1e6 / frames;
			if (c > BarrierPart) cat_sum += ms;
			char text[80];
			std::snprintf(text, sizeof(text), " %s=%.2fms(n%.0f)", CatName(c), ms, static_cast<double>(m_cat_n[c]) / frames);
			cats += text;
		}
		std::vector<std::pair<const void*, uint64_t>> sites(m_site_ns.begin(), m_site_ns.end());
		std::sort(sites.begin(), sites.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
		std::string top;
		for (size_t i = 0; i < sites.size() && i < 10u; i++) {
			const auto* site = static_cast<const std::source_location*>(sites[i].first);
			char        text[200];
			if (site == nullptr) {
				std::snprintf(text, sizeof(text), " direct/coalesced=%.2fms", static_cast<double>(sites[i].second) / 1e6 / frames);
			} else {
				const char* file = site->file_name();
				const char* base = std::strrchr(file, '/');
				const char* base2 = std::strrchr(file, '\\');
				if (base2 != nullptr && (base == nullptr || base2 > base)) base = base2;
				std::snprintf(text, sizeof(text), " %s:%u=%.2fms", base != nullptr ? base + 1 : file,
				              static_cast<unsigned>(site->line()), static_cast<double>(sites[i].second) / 1e6 / frames);
			}
			top += text;
		}
		std::vector<std::pair<std::pair<uint32_t, const void*>, uint64_t>> wsites(m_work_site_ns.begin(), m_work_site_ns.end());
		std::sort(wsites.begin(), wsites.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
		std::string wtop;
		for (size_t i = 0; i < wsites.size() && i < 10u; i++) {
			const auto* site = static_cast<const std::source_location*>(wsites[i].first.second);
			const char* file = site != nullptr ? site->file_name() : "direct";
			const char* base = std::strrchr(file, '/');
			const char* base2 = std::strrchr(file, '\\');
			if (base2 != nullptr && (base == nullptr || base2 > base)) base = base2;
			char text[200];
			std::snprintf(text, sizeof(text), " %s@%s:%u=%.2fms", CatName(wsites[i].first.first), base != nullptr ? base + 1 : file,
			              site != nullptr ? static_cast<unsigned>(site->line()) : 0u,
			              static_cast<double>(wsites[i].second) / 1e6 / frames);
			wtop += text;
		}
		const double barrier_wait = static_cast<double>(m_cat_ns[BarrierFull] + m_cat_ns[BarrierImage] + m_cat_ns[BarrierPart]) / 1e6 / frames;
		std::fprintf(stderr,
		             "[gpu-gap] %.1f s, %.0f frames: frame %.2f ms = GPU busy %.2f (%.0f cmdbufs/f, window %.2f) + idle %.2f | "
		             "busy = draws/dispatches %.2f + emulator cmds %.2f + rest %.2f (drain/ramp, untimed) | barrier wait %.2f "
		             "(upper bound) |%s | barrier wait by site:%s%s\n",
		             seconds, frames, frame_ms, busy_ms, static_cast<double>(m_spans_done) / frames,
		             open ? (last - first) * m_period_ns / 1e6 / frames : 0.0, std::max(0.0, frame_ms - busy_ms),
		             draw_gpu_ms, cat_sum, busy_ms - draw_gpu_ms - cat_sum, barrier_wait, cats.c_str(), top.c_str(),
		             m_dropped != 0 ? " (some samples dropped: ring full)" : "");
		std::fprintf(stderr, "[gpu-gap] emulator cmds by site (1/%u timed):%s\n", GapSampleEvery(), wtop.c_str());
		m_work_site_ns.clear();
		m_intervals.clear();
		m_cat_ns.fill(0);
		m_cat_n.fill(0);
		m_site_ns.clear();
		m_spans_done = 0;
		m_dropped    = 0;
	}

private:
	static constexpr uint32_t Slots          = 16384;
	static constexpr uint8_t  StateFree      = 0;
	static constexpr uint8_t  StateOpen      = 1;
	static constexpr uint8_t  StateRecorded  = 2;
	// m_mutex held.
	int32_t Take(uint32_t cat, const void* site, uint32_t scale) {
		if (m_free.size() < Slots / 2u) Harvest(1024u);
		if (m_free.empty()) {
			Harvest(Slots);
			if (m_free.empty()) {
				m_dropped++;
				return -1;
			}
		}
		const uint32_t slot = m_free.back();
		m_free.pop_back();
		VULKAN_HPP_DEFAULT_DISPATCHER.vkResetQueryPool(m_device, m_pool, slot * 2u, 2u);
		m_state[slot] = StateOpen;
		m_cat[slot]   = cat;
		m_site[slot]  = Intern(site);
		m_scale[slot] = static_cast<uint16_t>(scale);
		m_age[slot]   = NowS();
		return static_cast<int32_t>(slot);
	}
	// The site is the address of a CommandRecorder parameter (std::source_location on its stack,
	// commandRecorder.h SetBarrierSite(&site)): gone once the call returns, and Report reads it
	// seconds later (strrchr on a dead file_name, crash 0x400000c1e). Copied into a stable node.
	// m_mutex held.
	const void* Intern(const void* site) {
		if (site == nullptr) return nullptr;
		const auto* loc = static_cast<const std::source_location*>(site);
		const auto  it  = m_sites.try_emplace({loc->file_name(), loc->line()}, *loc).first;
		return &it->second;
	}
	void Free(uint32_t slot) {
		m_state[slot] = StateFree;
		m_free.push_back(slot);
	}
	// Reads every recorded slot whose two timestamps are there; slots never submitted age out.
	static uint32_t NowS() {
		return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::seconds>(
		                                 std::chrono::steady_clock::now().time_since_epoch())
		                                 .count());
	}
	void Harvest(uint32_t limit = Slots) {
		const uint32_t now = NowS();
		for (uint32_t n = 0; n < limit; n++) {
			const uint32_t slot = m_cursor;
			m_cursor            = (m_cursor + 1u) % Slots;
			if (m_state[slot] == StateOpen && m_cat[slot] != Span && now - m_age[slot] > 3u) {
				Free(slot); // its command was never closed (the command buffer was reset)
				continue;
			}
			if (m_state[slot] != StateRecorded) continue;
			uint64_t   v[4] {};
			const auto r = VULKAN_HPP_DEFAULT_DISPATCHER.vkGetQueryPoolResults(
			    m_device, m_pool, slot * 2u, 2u, sizeof(v), v, 2u * sizeof(uint64_t),
			    VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
			if (r != VK_SUCCESS || v[1] == 0 || v[3] == 0) {
				if (now - m_age[slot] > 3u) Free(slot); // recorded, never submitted (or reset)
				continue;
			}
			if (v[2] >= v[0]) {
				if (m_cat[slot] == Span) {
					m_intervals.emplace_back(v[0], v[2]);
					m_spans_done++;
				} else {
					const auto ns = static_cast<uint64_t>(static_cast<double>(v[2] - v[0]) * m_period_ns) * m_scale[slot];
					m_cat_ns[m_cat[slot]] += ns;
					m_cat_n[m_cat[slot]] += m_scale[slot];
					if (m_cat[slot] <= BarrierPart) m_site_ns[m_site[slot]] += ns;
					else m_work_site_ns[{m_cat[slot], m_site[slot]}] += ns;
				}
			}
			Free(slot);
		}
	}
	std::mutex                                        m_mutex;
	std::atomic<bool>                                 m_ready {false};
	bool                                              m_failed = false;
	VkDevice                                          m_device = VK_NULL_HANDLE;
	VkQueryPool                                       m_pool   = VK_NULL_HANDLE;
	PFN_vkCmdWriteTimestamp                           m_write  = nullptr;
	float                                             m_period_ns = 1.0f;
	std::vector<uint32_t>                             m_free;
	std::array<uint8_t, Slots>                        m_state {};
	std::array<uint32_t, Slots>                       m_age {};
	uint32_t                                          m_cursor = 0;
	std::array<uint32_t, Slots>                       m_cat {};
	std::array<uint16_t, Slots>                       m_scale {};
	std::array<const void*, Slots>                    m_site {};
	std::unordered_map<VkCommandBuffer, int32_t>      m_spans;
	std::vector<std::pair<uint64_t, uint64_t>>        m_intervals;
	std::map<std::pair<uint32_t, const void*>, uint64_t> m_work_site_ns;
	std::array<uint64_t, CatCount>                    m_cat_ns {};
	std::array<uint64_t, CatCount>                    m_cat_n {};
	std::unordered_map<const void*, uint64_t>         m_site_ns;
	std::map<std::pair<const char*, uint32_t>, std::source_location> m_sites;
	uint64_t                                          m_spans_done = 0, m_dropped = 0;
};

// The raw vkCmdWriteTimestamp (barrierMerge.cpp, before its hook), for Gap::Meter::Init.
inline std::atomic<PFN_vkCmdWriteTimestamp> g_raw_write_timestamp {nullptr};
} // namespace Gap

// KYTY_PASS_COST_SPIKE (default 100, 0 off; only with KYTY_PASS_COST=1): a presented frame whose
// timed draws/dispatches add up to more than that many GPU ms gets its own "[pass-spike]" line
// (frame number, estimated GPU ms of draws+dispatches, top passes/shaders of that frame alone), so
// the load spikes that the 5 s [pass-cost] averages hide show what the GPU was running.
inline double SpikeMs() {
	static const double ms = [] {
		const char* value = std::getenv("KYTY_PASS_COST_SPIKE");
		const long  n     = value != nullptr ? std::strtol(value, nullptr, 10) : 100;
		return static_cast<double>(std::clamp(n, 0L, 100000L));
	}();
	return ms;
}
namespace Detail {
// Frame of the draw/dispatch being recorded on this thread (CpuScope), for Meter::Begin.
inline thread_local uint64_t t_frame = 0;
} // namespace Detail

class Meter {
public:
	static Meter& Get() {
		static Meter meter;
		return meter;
	}
	// One call in SampleEvery() is measured.
	static bool Sample() {
		static std::atomic<uint32_t> counter {0};
		return counter.fetch_add(1, std::memory_order_relaxed) % SampleEvery() == 0;
	}
	template <class Recorder>
	int32_t Begin(vk::Device device, float period_ns, bool host_reset, const Recorder& cmd) {
		std::lock_guard lock(m_mutex);
		Poll();
		if (!m_pool) {
			if (m_failed || !host_reset) return -1; // reset from the host: valid inside a render pass
			vk::QueryPoolCreateInfo info {};
			info.queryType  = vk::QueryType::eTimestamp;
			info.queryCount = Slots * 2u;
			m_device        = device;
			m_period_ns     = period_ns;
			if (m_device.createQueryPool(&info, nullptr, &m_pool) != vk::Result::eSuccess) {
				m_failed = true;
				return -1;
			}
			Gap::Meter::Get().Init(device, period_ns, Gap::g_raw_write_timestamp.load());
		}
		if (m_pending == Slots) {
			m_untimed++;
			return -1;
		}
		const uint32_t slot = (m_first + m_pending) % Slots;
		m_pending++;
		m_key[slot]   = 0;
		m_frame[slot] = Detail::t_frame;
		m_device.resetQueryPool(m_pool, slot * 2u, 2u); // the slot is free (not in flight)
		cmd.writeTimestamp(vk::PipelineStageFlagBits::eTopOfPipe, m_pool, slot * 2u);
		return static_cast<int32_t>(slot);
	}
	template <class Recorder>
	void End(const Recorder& cmd, int32_t slot, uint64_t key) {
		if (slot < 0) return;
		std::lock_guard lock(m_mutex);
		m_key[slot] = key == 0 ? 1 : key;
		cmd.writeTimestamp(vk::PipelineStageFlagBits::eBottomOfPipe, m_pool, static_cast<uint32_t>(slot) * 2u + 1u);
	}
	void NoteCpu(uint64_t key, uint64_t ns, uint64_t frame) {
		std::lock_guard lock(m_mutex);
		const uint64_t scale = SampleEvery();
		m_cpu_ns += ns * scale;
		auto& e = m_entries[key];
		e.cpu_ns += ns * scale;
		e.count += scale;
		const auto now = std::chrono::steady_clock::now();
		if (m_start_frame == 0) {
			m_start_frame = frame;
			m_start       = now;
			std::fprintf(stderr, "[pass-cost] on (KYTY_PASS_COST=1, sample 1/%u)\n", SampleEvery());
			return;
		}
		if (now - m_start < std::chrono::seconds(5)) return;
		Poll();
		Report(now, frame);
	}

private:
	static constexpr uint32_t Slots = 4096;
	struct Entry {
		uint64_t count = 0, cpu_ns = 0, gpu_ns = 0;
	};
	static std::string Name(uint64_t key) {
		if ((key >> 63u) != 0) {
			std::lock_guard lock(Detail::g_marker_mutex);
			const auto it = Detail::g_names.find(key);
			if (it != Detail::g_names.end()) return it->second;
		}
		static const char* const Kinds[] = {"ps", "cs", "replay", "?"};
		char text[40];
		std::snprintf(text, sizeof(text), "%s:%016llx", Kinds[(key >> 61u) & 3u],
		              static_cast<unsigned long long>(key & 0x1fffffffffffffffull));
		return text;
	}
	void Report(std::chrono::steady_clock::time_point now, uint64_t frame) {
		const double seconds = std::chrono::duration<double>(now - m_start).count();
		const double frames  = static_cast<double>(std::max<uint64_t>(frame - m_start_frame, 1u));
		std::vector<std::pair<uint64_t, Entry>> list(m_entries.begin(), m_entries.end());
		auto top = [&](bool gpu) {
			std::sort(list.begin(), list.end(), [gpu](const auto& a, const auto& b) {
				return gpu ? a.second.gpu_ns > b.second.gpu_ns : a.second.cpu_ns > b.second.cpu_ns;
			});
			std::string text;
			for (size_t i = 0; i < list.size() && i < 15u; i++) {
				text += " " + Name(list[i].first) + fmt_entry(list[i].second, frames, gpu);
			}
			return text;
		};
		const std::string gpu_top = top(true);
		const std::string cpu_top = top(false);
		{
			// Every per-shader entry of a split pass (KYTY_PASS_COST_SPLIT), by GPU ms.
			std::string split;
			for (const auto& e: list) {
				bool is_split = false;
				{
					std::lock_guard lock(Detail::g_marker_mutex);
					is_split = Detail::g_split_keys.count(e.first) != 0;
				}
				if (!is_split) continue;
				char text[48];
				std::snprintf(text, sizeof(text), "=%.3fms/cpu%.3fms(n%.1f)", e.second.gpu_ns / 1e6 / frames,
				              e.second.cpu_ns / 1e6 / frames, static_cast<double>(e.second.count) / frames);
				split += " " + Name(e.first) + text;
			}
			if (!split.empty()) std::fprintf(stderr, "[pass-split]%s\n", split.c_str());
		}
		std::fprintf(stderr,
		             "[pass-cost] %.1f s, %.0f frames (%.1f fps), markers %.1f/f, passes %zu: GPU %.2f ms/f "
		             "(%llu timed, %llu untimed), CPU %.2f ms/f | GPU top:%s | CPU top:%s\n",
		             seconds, frames, frames / seconds,
		             static_cast<double>(Detail::g_markers_seen.exchange(0)) / frames, m_entries.size(),
		             m_gpu_ns / 1e6 / frames, static_cast<unsigned long long>(m_timed),
		             static_cast<unsigned long long>(m_untimed), m_cpu_ns / 1e6 / frames, gpu_top.c_str(),
		             cpu_top.c_str());
		Gap::Meter::Get().Report(seconds, frames, m_gpu_ns / 1e6 / frames);
		m_start_frame = frame;
		m_start       = now;
		m_cpu_ns = m_gpu_ns = m_timed = m_untimed = 0;
		m_entries.clear();
	}
	static std::string fmt_entry(const Entry& e, double frames, bool gpu) {
		char text[64];
		std::snprintf(text, sizeof(text), gpu ? "=%.2fms(n%.0f)" : "=%.2fms(n%.0f)",
		              (gpu ? e.gpu_ns : e.cpu_ns) / 1e6 / frames, e.count / frames);
		return text;
	}
	// Takes the finished slots in order (under m_mutex).
	void Poll() {
		while (m_pending != 0 && m_key[m_first] != 0) {
			uint64_t   values[4] {};
			const auto result = m_device.getQueryPoolResults(
			    m_pool, m_first * 2u, 2u, sizeof(values), values, 2u * sizeof(uint64_t),
			    vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWithAvailability);
			if (result != vk::Result::eSuccess || values[1] == 0 || values[3] == 0) {
				break; // still in flight
			}
			if (values[2] >= values[0]) {
				const auto ns = static_cast<uint64_t>(static_cast<double>(values[2] - values[0]) * m_period_ns) *
				                SampleEvery();
				m_gpu_ns += ns;
				m_entries[m_key[m_first]].gpu_ns += ns;
				m_timed++;
				Spike(m_frame[m_first], m_key[m_first], ns);
			}
			m_key[m_first] = 0;
			m_first        = (m_first + 1u) % Slots;
			m_pending--;
		}
	}
	// [pass-spike]: the slots finish in recording order, so the frames come in order.
	void Spike(uint64_t frame, uint64_t key, uint64_t ns) {
		if (SpikeMs() <= 0.0) return;
		if (frame != m_spike_frame) {
			if (static_cast<double>(m_spike_ns) / 1e6 > SpikeMs()) {
				std::vector<std::pair<uint64_t, Entry>> list(m_spike_entries.begin(), m_spike_entries.end());
				std::sort(list.begin(), list.end(),
				          [](const auto& a, const auto& b) { return a.second.gpu_ns > b.second.gpu_ns; });
				std::string text;
				for (size_t i = 0; i < list.size() && i < 10u; i++) {
					char part[48];
					std::snprintf(part, sizeof(part), "=%.1fms(n%llu)", static_cast<double>(list[i].second.gpu_ns) / 1e6,
					              static_cast<unsigned long long>(list[i].second.count));
					text += " " + Name(list[i].first) + part;
				}
				std::fprintf(stderr, "[pass-spike] frame %llu: GPU draws+dispatches %.1f ms (%zu passes, 1/%u timed) | top:%s\n",
				             static_cast<unsigned long long>(m_spike_frame), static_cast<double>(m_spike_ns) / 1e6,
				             m_spike_entries.size(), SampleEvery(), text.c_str());
			}
			m_spike_frame = frame;
			m_spike_ns    = 0;
			m_spike_entries.clear();
		}
		m_spike_ns += ns;
		auto& e = m_spike_entries[key];
		e.gpu_ns += ns;
		e.count += SampleEvery();
	}
	std::array<uint64_t, Slots>           m_frame {};
	uint64_t                              m_spike_frame = 0, m_spike_ns = 0;
	std::unordered_map<uint64_t, Entry>   m_spike_entries;
	std::mutex                            m_mutex;
	vk::Device                            m_device;
	vk::QueryPool                         m_pool;
	bool                                  m_failed    = false;
	float                                 m_period_ns = 1.0f;
	uint32_t                              m_first = 0, m_pending = 0;
	std::array<uint64_t, Slots>           m_key {};
	uint64_t                              m_cpu_ns = 0, m_gpu_ns = 0, m_timed = 0, m_untimed = 0, m_start_frame = 0;
	std::chrono::steady_clock::time_point m_start {};
	std::unordered_map<uint64_t, Entry>   m_entries;
};

// Scope of one draw/dispatch on the GPU thread: CPU time when sampled.
struct CpuScope {
	bool                                  on    = false;
	uint64_t                              key   = 0;
	const std::atomic<uint64_t>*          frame = nullptr;
	std::chrono::steady_clock::time_point begin {};
	CpuScope(const std::atomic<uint64_t>* frames, uint32_t kind, uint64_t hash) {
		if (GpuProfile::Enabled()) { // KYTY_GPU_PROFILE: the label of what is recorded in this scope
			GpuProfile::SetNextLabel({Detail::g_marker_top.load(std::memory_order_relaxed),
			                          (hash & 0x1fffffffffffffffull) | (static_cast<uint64_t>(kind & 3u) << 61u)});
		}
		if (!Enabled() || !Meter::Sample()) return;
		on    = true;
		key   = Key(kind, hash);
		frame = frames;
		Detail::t_frame = frames->load(std::memory_order_relaxed);
		begin = std::chrono::steady_clock::now();
	}
	~CpuScope() {
		if (GpuProfile::Enabled()) GpuProfile::SetNextLabel({});
		if (!on) return;
		const auto ns = static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - begin).count());
		Meter::Get().NoteCpu(key, ns, frame->load(std::memory_order_relaxed));
	}
	CpuScope(const CpuScope&)            = delete;
	CpuScope& operator=(const CpuScope&) = delete;
};

} // namespace Libs::Graphics::PassCost

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PASSCOST_H_
