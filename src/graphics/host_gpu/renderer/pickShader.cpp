#include "graphics/host_gpu/renderer/pickShader.h"

#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

namespace Libs::Graphics::PickShader {

namespace {

constexpr uint32_t PoolQueries = 8192;

struct Entry {
	uint32_t query = 0;
	uint32_t px    = 0;
	uint32_t py    = 0;
	DrawInfo info;
};

struct State {
	std::mutex                  mutex;
	vk::Device                  device;
	vk::QueryPool               pool;
	vk::QueryControlFlags       flags;
	bool                        failed     = false;
	bool                        host_reset = false;
	bool                        reset_done = false; // the pool was reset for this pick
	bool                        pending    = false; // F9 pressed, waiting for the next flip
	bool                        busy       = false; // armed or reading back
	float                       fx = 0.5f, fy = 0.5f;
	uint64_t                    flip     = 0;
	uint32_t                    next     = 0;
	uint32_t                    draws    = 0; // draws seen while armed
	uint32_t                    skipped  = 0; // draws that could not be tested
	std::vector<Entry>          entries;
	std::map<uint64_t, uint32_t> dispatches;
	// KYTY_PICK_DUMP
	std::unordered_set<uint64_t> wanted;
	std::unordered_set<uint64_t> dumped_guest;
};

State& Get() {
	static auto* state = new State;
	return *state;
}

thread_local uint32_t             t_count = 0;
thread_local vk::Rect2D           t_scissors[16] {};
thread_local vk::Extent2D         t_extent {};
thread_local int64_t              t_query = -1;
thread_local uint32_t             t_px = 0, t_py = 0;

bool EnvOn(const char* name) {
	const char* value = std::getenv(name);
	return value != nullptr && value[0] != '\0' && value[0] != '0';
}

std::string DumpFolder() {
	const char* value = std::getenv("KYTY_DUMP_GAVE_UP");
	return value != nullptr && value[0] != '\0' ? std::string(value) : std::string("pick-dump");
}

std::string HashText(uint64_t hash) {
	char text[20];
	std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(hash));
	return text;
}

// KYTY_PICK_DUMP: the hashes of the previous picks (pick-dump/pick-hashes.txt), dumped again as
// their shaders load in this run.
void LoadWanted(State& s) {
	const auto path = std::string("pick-dump/pick-hashes.txt");
	if (FILE* file = std::fopen(path.c_str(), "r"); file != nullptr) {
		char line[64];
		while (std::fgets(line, sizeof(line), file) != nullptr) {
			const auto hash = std::strtoull(line, nullptr, 16);
			if (hash != 0) {
				s.wanted.insert(hash);
			}
		}
		std::fclose(file);
		std::fprintf(stderr, "[pick] KYTY_PICK_DUMP: %u shaders of earlier picks from %s\n",
		             static_cast<unsigned>(s.wanted.size()), path.c_str());
	}
}

void AddWanted(State& s, const std::set<uint64_t>& hashes) {
	std::error_code ec;
	std::filesystem::create_directories("pick-dump", ec);
	FILE* file = std::fopen("pick-dump/pick-hashes.txt", "a");
	for (const auto hash: hashes) {
		if (hash != 0 && s.wanted.insert(hash).second && file != nullptr) {
			std::fprintf(file, "%s\n", HashText(hash).c_str());
		}
	}
	if (file != nullptr) {
		std::fclose(file);
	}
}

void ReadBack(uint64_t flip, float fx, float fy, std::vector<Entry> entries,
              std::map<uint64_t, uint32_t> dispatches, uint32_t draws, uint32_t skipped) {
	auto& s = Get();
	// The frame's command buffers are submitted a little after the flip.
	std::this_thread::sleep_for(std::chrono::milliseconds(300));
	std::vector<uint64_t> samples(entries.size(), 0);
	std::vector<bool>     ready(entries.size(), false);
	size_t                left     = entries.size();
	const auto            deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
	while (left > 0 && std::chrono::steady_clock::now() < deadline) {
		for (size_t i = 0; i < entries.size(); i++) {
			if (ready[i]) {
				continue;
			}
			uint64_t   result[2] = {0, 0};
			const auto r         = s.device.getQueryPoolResults(
                s.pool, entries[i].query, 1, sizeof(result), result, sizeof(result),
                vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWithAvailability);
			if ((r == vk::Result::eSuccess || r == vk::Result::eNotReady) && result[1] != 0) {
				samples[i] = result[0];
				ready[i]   = true;
				left--;
			}
		}
		if (left > 0) {
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
	}
	size_t hits = 0;
	for (size_t i = 0; i < entries.size(); i++) {
		hits += ready[i] && samples[i] != 0 ? 1u : 0u;
	}
	std::fprintf(stderr,
	             "[pick] frame=%llu pixel=(%.3f,%.3f) draws=%u tested=%u hit=%u not_ready=%u "
	             "untestable=%u dispatches=%u (order = recording order; the last hit is on top)\n",
	             static_cast<unsigned long long>(flip), fx, fy, draws,
	             static_cast<unsigned>(entries.size()), static_cast<unsigned>(hits),
	             static_cast<unsigned>(left), skipped, static_cast<unsigned>(dispatches.size()));
	std::set<uint64_t> picked;
	for (size_t i = 0; i < entries.size(); i++) {
		if (!ready[i] || samples[i] == 0) {
			continue;
		}
		const auto& e = entries[i];
		const auto& d = e.info;
		std::fprintf(stderr,
		             "[pick] #%u samples=%llu vs=%016llx ps=%016llx %s%s count=%u inst=%u "
		             "rt0=%ux%u fmt=%s addr=%012llx colors=%u depth=%d px=(%u,%u) blend=%s src=%u "
		             "dst=%u bindless=%u%s\n",
		             e.query, static_cast<unsigned long long>(samples[i]),
		             static_cast<unsigned long long>(d.vs), static_cast<unsigned long long>(d.ps),
		             d.kind, d.mesh ? "(mesh)" : "", d.count, d.instances, d.rt0_w, d.rt0_h,
		             vk::to_string(static_cast<vk::Format>(d.rt0_fmt)).c_str(),
		             static_cast<unsigned long long>(d.rt0), d.colors, d.depth ? 1 : 0, e.px, e.py,
		             d.blend ? "on" : "off", d.blend_src, d.blend_dst, d.bindless,
		             d.gpu_args ? " gpu-args" : "");
		if (d.pass[0]) {
            std::fprintf(stderr, "[auto-mrt] #%u ps=%016llx mask=%08x shader=%08x modes=%08x alpha=%u/%u/%u "
                "fmt-type-order=%06x,%06x,%06x,%06x,%06x,%06x,%06x,%06x pass=%s\n",
                e.query, static_cast<unsigned long long>(d.ps), d.target_mask, d.shader_mask, d.export_modes,
                d.alpha_src, d.alpha_dst, d.separate, d.formats[0], d.formats[1], d.formats[2], d.formats[3],
                d.formats[4], d.formats[5], d.formats[6], d.formats[7], d.pass);
        }
        picked.insert(d.vs);
		picked.insert(d.ps);
	}
	for (const auto& [hash, n]: dispatches) {
		std::fprintf(stderr, "[pick] cs=%016llx dispatches=%u (pixel not tested)\n",
		             static_cast<unsigned long long>(hash), n);
	}
	if (DumpEnabled()) {
		std::lock_guard lock(s.mutex);
		AddWanted(s, picked);
		std::fprintf(stderr,
		             "[pick] KYTY_PICK_DUMP: %u hashes in pick-dump/pick-hashes.txt; guest code "
		             "goes to %s at the next lookup, SPIR-V to the shader log folder as it loads "
		             "(for sure on the next run)\n",
		             static_cast<unsigned>(picked.size()), DumpFolder().c_str());
	}
	std::fflush(stderr);
	std::lock_guard lock(s.mutex);
	s.busy = false;
}

} // namespace

bool Enabled() {
	static const bool enabled = EnvOn("KYTY_PICK");
	return enabled;
}

bool DumpEnabled() {
	static const bool enabled = [] {
		const bool on = Enabled() && EnvOn("KYTY_PICK_DUMP");
		if (on) {
			auto&           s = Get();
			std::lock_guard lock(s.mutex);
			LoadWanted(s);
		}
		return on;
	}();
	return enabled;
}

void Request(float fx, float fy) {
	if (!Enabled()) {
		return;
	}
	auto&           s = Get();
	std::lock_guard lock(s.mutex);
	if (s.busy || s.pending) {
		std::fprintf(stderr, "[pick] F9 ignored: the previous pick is still running\n");
		return;
	}
	s.fx      = std::clamp(fx, 0.0f, 0.9999f);
	s.fy      = std::clamp(fy, 0.0f, 0.9999f);
	s.pending = true;
	std::fprintf(stderr, "[pick] armed at (%.3f,%.3f) of the screen: the next frame is tested\n", s.fx,
	             s.fy);
}

void AtFlip(uint64_t guest_flip) {
	if (!Enabled()) {
		return;
	}
	static const uint64_t auto_flip = [] {
		const char* value = std::getenv("KYTY_PICK_FLIP");
		return value != nullptr ? std::strtoull(value, nullptr, 10) : 0ull;
	}();
	if (auto_flip != 0 && guest_flip == auto_flip) {
		const char* pos = std::getenv("KYTY_PICK_POS");
		float       fx = 0.5f, fy = 0.5f;
		if (pos != nullptr && std::sscanf(pos, "%f,%f", &fx, &fy) != 2) {
			fx = fy = 0.5f;
		}
		Request(fx, fy);
	}
	auto&           s = Get();
	std::lock_guard lock(s.mutex);
	if (Detail::g_active.load(std::memory_order_relaxed)) {
		Detail::g_active.store(false, std::memory_order_relaxed);
		std::thread(ReadBack, s.flip, s.fx, s.fy, std::move(s.entries), std::move(s.dispatches),
		            s.draws, s.skipped)
		    .detach();
		s.entries.clear();
		s.dispatches.clear();
		return;
	}
	if (s.pending) {
		s.pending    = false;
		s.busy       = true;
		s.reset_done = false;
		s.next       = 0;
		s.draws      = 0;
		s.skipped    = 0;
		s.flip       = guest_flip + 1;
		Detail::g_active.store(true, std::memory_order_relaxed);
	}
}

void NoteScissors(uint32_t count, const vk::Rect2D* scissors, vk::Extent2D extent) {
	t_count = std::min<uint32_t>(count, 16u);
	for (uint32_t i = 0; i < t_count; i++) {
		t_scissors[i] = scissors[i];
	}
	t_extent = extent;
}

void Begin(RenderContext& context, CommandBuffer& buffer, bool can) {
	t_query = -1;
	auto& s = Get();
	std::lock_guard lock(s.mutex);
	s.draws++;
	if (!can || t_count == 0 || t_extent.width == 0 || t_extent.height == 0 || s.failed) {
		s.skipped++;
		return;
	}
	if (!s.pool) {
		auto& graphics = context.GetGraphics();
		if (!graphics.host_query_reset_enabled) {
			std::fprintf(stderr, "[pick] the device has no hostQueryReset: pick unavailable\n");
			s.failed = true;
			s.skipped++;
			return;
		}
		s.device = graphics.device;
		vk::QueryPoolCreateInfo info {};
		info.queryType  = vk::QueryType::eOcclusion;
		info.queryCount = PoolQueries;
		if (s.device.createQueryPool(&info, nullptr, &s.pool) != vk::Result::eSuccess) {
			std::fprintf(stderr, "[pick] no occlusion query pool: pick unavailable\n");
			s.failed = true;
			s.skipped++;
			return;
		}
		if (graphics.occlusion_query_precise) {
			s.flags = vk::QueryControlFlagBits::ePrecise;
		}
	}
	if (!s.reset_done) {
		// No query of this pool is in flight: the previous pick has been read back.
		VULKAN_HPP_DEFAULT_DISPATCHER.vkResetQueryPool(static_cast<VkDevice>(s.device),
		                                                static_cast<VkQueryPool>(s.pool), 0,
		                                                PoolQueries);
		s.reset_done = true;
	}
	if (s.next >= PoolQueries) {
		s.skipped++;
		return;
	}
	const auto query = s.next++;
	t_px             = std::min(static_cast<uint32_t>(s.fx * static_cast<float>(t_extent.width)),
	                            t_extent.width - 1u);
	t_py             = std::min(static_cast<uint32_t>(s.fy * static_cast<float>(t_extent.height)),
	                            t_extent.height - 1u);
	std::array<vk::Rect2D, 16> cut {};
	for (uint32_t i = 0; i < t_count; i++) {
		const auto& r     = t_scissors[i];
		const bool  in_x  = static_cast<int64_t>(t_px) >= r.offset.x &&
		                  static_cast<int64_t>(t_px) < static_cast<int64_t>(r.offset.x) + r.extent.width;
		const bool  in_y  = static_cast<int64_t>(t_py) >= r.offset.y &&
		                  static_cast<int64_t>(t_py) < static_cast<int64_t>(r.offset.y) + r.extent.height;
		cut[i].offset = vk::Offset2D {static_cast<int32_t>(t_px), static_cast<int32_t>(t_py)};
		cut[i].extent = in_x && in_y ? vk::Extent2D {1, 1} : vk::Extent2D {0, 0};
	}
	const auto vk_buffer = buffer.Recorder();
	vk_buffer.setScissorWithCount(t_count, cut.data());
	vk_buffer.beginQuery(s.pool, query, s.flags);
	t_query = query;
}

void End(CommandBuffer& buffer, const DrawInfo& info) {
	if (t_query < 0) {
		return;
	}
	const auto query = static_cast<uint32_t>(t_query);
	t_query          = -1;
	auto&      s     = Get();
	const auto vk_buffer = buffer.Recorder();
	vk_buffer.endQuery(s.pool, query);
	vk_buffer.setScissorWithCount(t_count, t_scissors);
	t_count = 0;
	std::lock_guard lock(s.mutex);
	s.entries.push_back({query, t_px, t_py, info});
}

void NoteDispatch(uint64_t cs_hash) {
	auto&           s = Get();
	std::lock_guard lock(s.mutex);
	s.dispatches[cs_hash]++;
}

bool WantsDump(uint64_t hash) {
	if (!DumpEnabled()) {
		return false;
	}
	auto&           s = Get();
	std::lock_guard lock(s.mutex);
	return s.wanted.count(hash) != 0;
}

void DumpGuest(const char* stage, uint64_t hash, std::span<const uint32_t> code) {
	if (code.empty()) {
		return;
	}
	auto& s = Get();
	{
		std::lock_guard lock(s.mutex);
		if (!s.dumped_guest.insert(hash).second) {
			return;
		}
	}
	const auto      folder = DumpFolder();
	std::error_code ec;
	std::filesystem::create_directories(folder, ec);
	const auto path = folder + "/" + stage + "_" + HashText(hash) + ".bin";
	if (FILE* file = std::fopen(path.c_str(), "wb"); file != nullptr) {
		std::fwrite(code.data(), sizeof(uint32_t), code.size(), file);
		std::fclose(file);
		std::fprintf(stderr, "[pick] dump: %s\n", path.c_str());
	}
}

} // namespace Libs::Graphics::PickShader
