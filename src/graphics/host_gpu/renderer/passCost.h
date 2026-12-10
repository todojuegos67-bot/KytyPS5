#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PASSCOST_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PASSCOST_H_

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <cstring>

#include <vulkan/vulkan.hpp>

// KYTY_PASS_COST=1 (off by default; a measuring cmd turns it on): what each pass of the game costs
// per frame, "[pass-cost]" every 5 s with the top 15 by GPU ms and the top 15 by CPU ms.
// A pass is the innermost Agc marker (sceAgcDcbPushMarker/PopMarker, PM4 NOP R_PUSH_MARKER, its
// name) when the game emits them, otherwise the pixel shader of a draw ("ps:<hash>"), the compute
// shader of a dispatch ("cs:<hash>") or an indirect replay ("replay:<hash>").
// Sampled: one draw/dispatch in KYTY_PASS_COST_SAMPLE (default 4) is timed (a timestamp pair on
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
		const long  n     = value != nullptr ? std::strtol(value, nullptr, 10) : 4;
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
inline uint64_t HashName(const char* s) {
	uint64_t h = 1469598103934665603ull;
	for (; *s != 0; s++) h = (h ^ static_cast<uint8_t>(*s)) * 1099511628211ull;
	return h | (1ull << 63u);
}
} // namespace Detail

// CpOpPushMarker / CpOpPopMarker (pm4Handlers.cpp).
inline void PushMarker(const char* name, uint32_t max_chars) {
	if (!Enabled()) return;
	std::string text(name, strnlen(name, max_chars));
	const uint64_t key = Detail::HashName(text.c_str());
	std::lock_guard lock(Detail::g_marker_mutex);
	Detail::g_names.try_emplace(key, std::move(text));
	if (Detail::g_marker_stack.size() < 64u) Detail::g_marker_stack.push_back(key);
	Detail::g_marker_top.store(key, std::memory_order_relaxed);
	Detail::g_markers_seen.fetch_add(1, std::memory_order_relaxed);
}
inline void PopMarker() {
	if (!Enabled()) return;
	std::lock_guard lock(Detail::g_marker_mutex);
	if (!Detail::g_marker_stack.empty()) Detail::g_marker_stack.pop_back();
	Detail::g_marker_top.store(Detail::g_marker_stack.empty() ? 0 : Detail::g_marker_stack.back(),
	                           std::memory_order_relaxed);
}

// kind: 0 draw (ps), 1 dispatch (cs), 2 replay. The open marker wins over the shader.
inline uint64_t Key(uint32_t kind, uint64_t shader_hash) {
	const uint64_t marker = Detail::g_marker_top.load(std::memory_order_relaxed);
	if (marker != 0) return marker;
	return (shader_hash & 0x3fffffffffffffffull) | (static_cast<uint64_t>(kind) << 61u);
}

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
		}
		if (m_pending == Slots) {
			m_untimed++;
			return -1;
		}
		const uint32_t slot = (m_first + m_pending) % Slots;
		m_pending++;
		m_key[slot] = 0;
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
		std::fprintf(stderr,
		             "[pass-cost] %.1f s, %.0f frames (%.1f fps), markers %.1f/f, passes %zu: GPU %.2f ms/f "
		             "(%llu timed, %llu untimed), CPU %.2f ms/f | GPU top:%s | CPU top:%s\n",
		             seconds, frames, frames / seconds,
		             static_cast<double>(Detail::g_markers_seen.exchange(0)) / frames, m_entries.size(),
		             m_gpu_ns / 1e6 / frames, static_cast<unsigned long long>(m_timed),
		             static_cast<unsigned long long>(m_untimed), m_cpu_ns / 1e6 / frames, gpu_top.c_str(),
		             cpu_top.c_str());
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
			}
			m_key[m_first] = 0;
			m_first        = (m_first + 1u) % Slots;
			m_pending--;
		}
	}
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
		if (!Enabled() || !Meter::Sample()) return;
		on    = true;
		key   = Key(kind, hash);
		frame = frames;
		begin = std::chrono::steady_clock::now();
	}
	~CpuScope() {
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
