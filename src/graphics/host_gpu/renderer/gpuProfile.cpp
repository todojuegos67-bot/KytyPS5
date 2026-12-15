#include "graphics/host_gpu/vulkanCommon.h" // primero: define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC antes de vulkan.hpp
#include "graphics/host_gpu/renderer/gpuProfile.h"

#include "graphics/host_gpu/renderer/barrierStats.h"
#include "graphics/host_gpu/renderer/gpuProfileCore.h"
#include "graphics/host_gpu/renderer/passCost.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Libs::Graphics::GpuProfile {

namespace {

thread_local Label t_next {};
thread_local Label t_command {};

constexpr uint32_t ChunkQueries = 256;
constexpr uint32_t Chunks       = 1024; // 262,144 timestamps

// Emulator ops (not a game draw/dispatch): shader key kind 3, the hook id as "hash".
enum Op : uint32_t {
	OpCopyBuffer = 1, OpCopyImage, OpCopyBufferToImage, OpCopyImageToBuffer, OpFill, OpUpdate, OpClearColor,
	OpClearDepth, OpBlit, OpResolve, OpUnlabeledDraw, OpUnlabeledDispatch, OpTrace, OpCount
};
const char* OpName(uint32_t op) {
	static const char* const Names[] = {"?",     "copy-buffer", "copy-image", "copy-buf-to-img", "copy-img-to-buf",
	                                    "fill",  "update",      "clear-color", "clear-depth",    "blit",
	                                    "resolve", "draw-unlabeled", "dispatch-unlabeled", "trace-rays"};
	return op < OpCount ? Names[op] : "?";
}
constexpr uint64_t OpKey(uint32_t op) {
	return (uint64_t {3} << 61u) | op;
}

// Gap reasons: 0 none, 1 render pass begin, 2 cmdbuf start, >= 16 interned barrier sites.
constexpr uint32_t GapNone = 0, GapRpBegin = 1, GapStart = 2, GapFirstSite = 16;

struct Rec {
	uint32_t qs = 0, qe = 0, label = 0, gap = 0;
};
struct Cmd {
	std::vector<uint32_t> chunks;
	uint32_t              used     = 0; // queries used in the last chunk
	uint32_t              qb       = 0, qz = 0;
	std::vector<Rec>      recs;
	bool                  open     = false;
	uint32_t              open_lbl = 0;
	uint32_t              gap      = GapStart;
	bool                  ended    = false;
	bool                  overflow = false;
	uint32_t              age      = 0;
};

struct State {
	std::mutex                                       mutex;
	VkDevice                                         device = VK_NULL_HANDLE;
	VkQueryPool                                      pool   = VK_NULL_HANDLE;
	float                                            period = 1.0f;
	PFN_vkCmdWriteTimestamp                          write  = nullptr;
	std::vector<uint32_t>                            free_chunks;
	std::unordered_map<VkCommandBuffer, Cmd>         cmds;
	std::deque<Cmd>                                  pending;  // submitted, in submission order
	std::vector<Trace>                               finished; // read back, not yet reported
	std::map<std::pair<uint64_t, uint64_t>, uint32_t> label_ids;
	std::vector<Label>                               labels;
	std::map<std::tuple<uint32_t, const char*, uint32_t>, uint32_t> gap_ids;
	std::vector<std::string>                         gap_names;
	uint64_t                                         last_end = 0;
	uint64_t                                         presents = 0, dropped = 0, groups = 0;
	std::chrono::steady_clock::time_point            report = std::chrono::steady_clock::now();
};
State& S() {
	static State s;
	return s;
}

uint32_t NowS() {
	return static_cast<uint32_t>(
	    std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// s.mutex held.
uint32_t LabelId(State& s, const Label& l) {
	const auto it = s.label_ids.try_emplace({l.pass, l.shader}, static_cast<uint32_t>(s.labels.size()));
	if (it.second) s.labels.push_back(l);
	return it.first->second;
}
uint32_t GapId(State& s, uint32_t kind, const std::source_location* site) {
	static const char* const Kinds[] = {"full", "image", "part", "barrier1"};
	const char*    file = site != nullptr ? site->file_name() : nullptr;
	const uint32_t line = site != nullptr ? site->line() : 0;
	const auto     it   = s.gap_ids.try_emplace({kind, file, line}, static_cast<uint32_t>(s.gap_names.size()) + GapFirstSite);
	if (it.second) {
		std::string name = Kinds[kind & 3u];
		if (file != nullptr) {
			const char* base  = std::strrchr(file, '/');
			const char* base2 = std::strrchr(file, '\\');
			if (base2 != nullptr && (base == nullptr || base2 > base)) base = base2;
			name += "@" + std::string(base != nullptr ? base + 1 : file) + ":" + std::to_string(line);
		} else {
			name += "@direct/coalesced";
		}
		s.gap_names.push_back(std::move(name));
	}
	return it.first->second;
}

void FreeCmd(State& s, Cmd& c) {
	for (auto ch: c.chunks) s.free_chunks.push_back(ch);
	c.chunks.clear();
}
// A query index for this command buffer; UINT32_MAX when the pool is full. s.mutex held.
uint32_t Take(State& s, Cmd& c) {
	if (c.chunks.empty() || c.used == ChunkQueries) {
		if (s.free_chunks.empty()) return UINT32_MAX;
		const uint32_t ch = s.free_chunks.back();
		s.free_chunks.pop_back();
		VULKAN_HPP_DEFAULT_DISPATCHER.vkResetQueryPool(s.device, s.pool, ch * ChunkQueries, ChunkQueries);
		c.chunks.push_back(ch);
		c.used = 0;
	}
	return c.chunks.back() * ChunkQueries + c.used++;
}

void Stamp(State& s, VkCommandBuffer command, VkPipelineStageFlagBits stage, uint32_t q) {
	s.write(command, stage, s.pool, q);
}

// Closes the open group (its BOTTOM_OF_PIPE stamp). s.mutex held.
void Close(State& s, VkCommandBuffer command, Cmd& c) {
	if (!c.open) return;
	c.open = false;
	if (c.overflow) return;
	const uint32_t q = Take(s, c);
	if (q == UINT32_MAX) {
		c.overflow = true;
		return;
	}
	c.recs.back().qe = q;
	Stamp(s, command, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, q);
}

Cmd* Find(State& s, VkCommandBuffer command) {
	const auto it = s.cmds.find(command);
	return it != s.cmds.end() && !it->second.ended ? &it->second : nullptr;
}

// Before a draw/dispatch/op: opens a group unless the open one has the same label and nothing
// (barrier, render pass begin) came in between.
void Work(VkCommandBuffer command, uint32_t op) {
	auto& s = S();
	Label l = t_command;
	if (l.shader == 0 && l.pass == 0) l.shader = OpKey(op);
	else if (op != OpUnlabeledDraw && op != OpUnlabeledDispatch && op != OpTrace) l = {l.pass, OpKey(op)};
	std::lock_guard lock(s.mutex);
	Cmd* c = Find(s, command);
	if (c == nullptr || c->overflow) return;
	const uint32_t id = LabelId(s, l);
	if (c->open && c->open_lbl == id && c->gap == GapNone) return;
	Close(s, command, *c);
	const uint32_t q = Take(s, *c);
	if (q == UINT32_MAX) {
		c->overflow = true;
		return;
	}
	c->recs.push_back({q, UINT32_MAX, id, c->gap});
	c->open     = true;
	c->open_lbl = id;
	c->gap      = GapNone;
	Stamp(s, command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, q);
}

void Gap(VkCommandBuffer command, uint32_t kind, bool rp_begin) {
	auto& s = S();
	std::lock_guard lock(s.mutex);
	Cmd* c = Find(s, command);
	if (c == nullptr) return;
	Close(s, command, *c);
	if (rp_begin) {
		if (c->gap == GapNone) c->gap = GapRpBegin;
	} else {
		c->gap = GapId(s, kind, CurrentBarrierSite());
	}
}

bool FullMemory(VkPipelineStageFlags2 src, VkAccessFlags2 sa, VkPipelineStageFlags2 dst, VkAccessFlags2 da) {
	return (src & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) != 0 && (dst & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) != 0 &&
	       (sa & VK_ACCESS_2_MEMORY_WRITE_BIT) != 0 && (da & (VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT)) != 0;
}
uint32_t Kind2(const VkDependencyInfo* info) {
	if (info->imageMemoryBarrierCount != 0) return 1;
	for (uint32_t i = 0; i < info->memoryBarrierCount; i++) {
		const auto& m = info->pMemoryBarriers[i];
		if (FullMemory(m.srcStageMask, m.srcAccessMask, m.dstStageMask, m.dstAccessMask)) return 0;
	}
	return 2;
}

std::string LabelName(const Label& l) {
	static const char* const Kinds[] = {"ps", "cs", "replay", "op"};
	std::string pass;
	if (l.pass != 0) {
		std::lock_guard lock(PassCost::Detail::g_marker_mutex);
		const auto it = PassCost::Detail::g_names.find(l.pass);
		pass = it != PassCost::Detail::g_names.end() ? it->second : "?";
	}
	char text[64];
	const uint32_t kind = static_cast<uint32_t>(l.shader >> 61u) & 3u;
	if (kind == 3) std::snprintf(text, sizeof(text), "op:%s", OpName(static_cast<uint32_t>(l.shader & 0xffu)));
	else std::snprintf(text, sizeof(text), "%s:%016llx", Kinds[kind], static_cast<unsigned long long>(l.shader & 0x1fffffffffffffffull));
	return pass.empty() ? std::string(text) : pass + "/" + text;
}

std::string Top(std::vector<std::pair<std::string, std::pair<double, double>>> v, size_t n, double frames) {
	std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second.first > b.second.first; });
	std::string out;
	for (size_t i = 0; i < v.size() && i < n; i++) {
		char text[48];
		std::snprintf(text, sizeof(text), "=%.3fms(n%.1f)", v[i].second.first / 1e6 / frames, v[i].second.second / frames);
		out += " " + v[i].first + text;
	}
	return out;
}

// Reads back finished command buffers and reports every 5 s. s.mutex held.
void Collect(State& s) {
	const uint32_t now = NowS();
	while (!s.pending.empty()) {
		Cmd&     c = s.pending.front();
		uint64_t z[2] {};
		const auto r = VULKAN_HPP_DEFAULT_DISPATCHER.vkGetQueryPoolResults(
		    s.device, s.pool, c.qz, 1, sizeof(z), z, sizeof(z), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
		if (r != VK_SUCCESS || z[1] == 0) {
			if (now - c.age < 10u) break; // still in flight
			s.dropped++;
		} else if (c.overflow) {
			s.dropped++;
		} else {
			auto read = [&](uint32_t q, uint64_t& v) {
				uint64_t w[2] {};
				const auto rr = VULKAN_HPP_DEFAULT_DISPATCHER.vkGetQueryPoolResults(
				    s.device, s.pool, q, 1, sizeof(w), w, sizeof(w), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
				v = w[0];
				return rr == VK_SUCCESS && w[1] != 0;
			};
			Trace t;
			bool  ok = read(c.qb, t.begin);
			t.end    = z[0];
			t.items.reserve(c.recs.size());
			for (const auto& rec: c.recs) {
				Item it;
				ok = ok && rec.qe != UINT32_MAX && read(rec.qs, it.s) && read(rec.qe, it.e);
				it.label = rec.label;
				it.gap   = rec.gap;
				t.items.push_back(it);
			}
			if (ok) {
				s.groups += c.recs.size();
				s.finished.push_back(std::move(t));
			} else {
				s.dropped++;
			}
		}
		FreeCmd(s, c);
		s.pending.pop_front();
	}
	// Recorded and never submitted (reset, freed): never executed, the queries are free again.
	for (auto it = s.cmds.begin(); it != s.cmds.end();) {
		if (now - it->second.age > 10u) {
			FreeCmd(s, it->second);
			it = s.cmds.erase(it);
		} else {
			++it;
		}
	}
	const auto   tnow    = std::chrono::steady_clock::now();
	const double seconds = std::chrono::duration<double>(tnow - s.report).count();
	if (seconds < 5.0) return;
	s.report = tnow;
	std::sort(s.finished.begin(), s.finished.end(), [](const Trace& a, const Trace& b) { return a.begin < b.begin; });
	std::unordered_map<uint32_t, std::pair<double, double>> work, gaps;
	std::unordered_map<uint64_t, std::pair<double, double>> passes;
	double busy = 0, idle = 0, tail = 0, w_sum = 0, op_sum = 0, g_sum = 0;
	const double p = s.period;
	for (const auto& t: s.finished) {
		const auto r = Sweep(
		    t, s.last_end,
		    [&](uint32_t label, uint64_t ticks) {
			    const double ns = static_cast<double>(ticks) * p;
			    auto&        e  = work[label];
			    e.first += ns;
			    e.second += 1;
			    const Label& l = s.labels[label];
			    if ((l.shader >> 61u) == 3u) op_sum += ns;
			    else w_sum += ns;
			    auto& pe = passes[l.pass];
			    pe.first += ns;
			    pe.second += 1;
		    },
		    [&](uint32_t gap, uint64_t ticks) {
			    const double ns = static_cast<double>(ticks) * p;
			    auto&        e  = gaps[gap];
			    e.first += ns;
			    e.second += 1;
			    g_sum += ns;
		    });
		busy += static_cast<double>(r.busy) * p;
		idle += static_cast<double>(r.idle) * p;
		tail += static_cast<double>(r.tail) * p;
	}
	const double frames = s.presents != 0 ? static_cast<double>(s.presents) : seconds;
	const char*  per    = s.presents != 0 ? "f" : "s";
	const double diff   = busy - (w_sum + op_sum + g_sum + tail);
	std::fprintf(stderr,
	             "[gpu-profile] %.1f s, %llu frames, %zu cmdbufs: GPU busy %.2f ms/%s = work %.2f + emulator ops %.2f + "
	             "bubbles %.2f + cmdbuf tails %.2f (check %+.4f ms) | idle between cmdbufs %.2f | groups %.0f/%s, dropped %llu\n",
	             seconds, static_cast<unsigned long long>(s.presents), s.finished.size(), busy / 1e6 / frames, per,
	             w_sum / 1e6 / frames, op_sum / 1e6 / frames, g_sum / 1e6 / frames, tail / 1e6 / frames, diff / 1e6,
	             idle / 1e6 / frames, static_cast<double>(s.groups) / frames, per, static_cast<unsigned long long>(s.dropped));
	std::vector<std::pair<std::string, std::pair<double, double>>> v;
	for (const auto& [k, e]: passes) {
		std::string name = "(no pass)";
		if (k != 0) {
			std::lock_guard names_lock(PassCost::Detail::g_marker_mutex);
			const auto it = PassCost::Detail::g_names.find(k);
			name = it != PassCost::Detail::g_names.end() ? it->second : "?";
		}
		v.emplace_back(std::move(name), e);
	}
	std::fprintf(stderr, "[gpu-profile] passes:%s\n", Top(std::move(v), 20, frames).c_str());
	v.clear();
	std::unordered_map<uint64_t, std::pair<double, double>> shaders;
	for (const auto& [k, e]: work) {
		auto& se = shaders[s.labels[k].shader];
		se.first += e.first;
		se.second += e.second;
	}
	for (const auto& [k, e]: shaders) v.emplace_back(LabelName({0, k}), e);
	std::fprintf(stderr, "[gpu-profile] shaders:%s\n", Top(std::move(v), 30, frames).c_str());
	v.clear();
	for (const auto& [k, e]: gaps) {
		const char* name = k == GapNone ? "none(bind/pipeline)" : k == GapRpBegin ? "rp-begin" : k == GapStart ? "cmdbuf-start" : nullptr;
		v.emplace_back(name != nullptr ? std::string(name) : s.gap_names[k - GapFirstSite], e);
	}
	v.emplace_back("cmdbuf-tail", std::make_pair(tail, static_cast<double>(s.finished.size())));
	std::fprintf(stderr, "[gpu-profile] bubbles:%s\n", Top(std::move(v), 20, frames).c_str());
	std::fflush(stderr);
	s.finished.clear();
	s.presents = s.dropped = s.groups = 0;
}

// Hooks (innermost layer).
PFN_vkBeginCommandBuffer       g_begin       = nullptr;
PFN_vkEndCommandBuffer         g_end         = nullptr;
PFN_vkQueueSubmit              g_submit      = nullptr;
PFN_vkQueuePresentKHR          g_present     = nullptr;
PFN_vkCmdPipelineBarrier       g_barrier     = nullptr;
PFN_vkCmdPipelineBarrier2      g_barrier2    = nullptr;
PFN_vkCmdPipelineBarrier2KHR   g_barrier2khr = nullptr;
PFN_vkCmdBeginRendering        g_rendering   = nullptr;
PFN_vkCmdBeginRenderingKHR     g_renderingkhr = nullptr;

VKAPI_ATTR VkResult VKAPI_CALL HookBegin(VkCommandBuffer command, const VkCommandBufferBeginInfo* info) {
	const VkResult r = g_begin(command, info);
	if (r != VK_SUCCESS) return r;
	// Secondary command buffers (inheritance info) run inside a primary one: not measured.
	if (info != nullptr && info->pInheritanceInfo != nullptr) return r;
	auto& s = S();
	std::lock_guard lock(s.mutex);
	auto& c = s.cmds[command];
	FreeCmd(s, c); // a recording that was never submitted: never executed
	c        = Cmd {};
	c.age    = NowS();
	c.qb     = Take(s, c);
	c.qz     = Take(s, c);
	if (c.qb == UINT32_MAX || c.qz == UINT32_MAX) {
		FreeCmd(s, c);
		s.cmds.erase(command);
		s.dropped++;
		return r;
	}
	Stamp(s, command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, c.qb);
	return r;
}
VKAPI_ATTR VkResult VKAPI_CALL HookEnd(VkCommandBuffer command) {
	{
		auto& s = S();
		std::lock_guard lock(s.mutex);
		if (Cmd* c = Find(s, command); c != nullptr) {
			Close(s, command, *c);
			Stamp(s, command, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, c->qz);
			c->ended = true;
		}
	}
	return g_end(command);
}
VKAPI_ATTR VkResult VKAPI_CALL HookSubmit(VkQueue queue, uint32_t count, const VkSubmitInfo* submits, VkFence fence) {
	{
		auto& s = S();
		std::lock_guard lock(s.mutex);
		for (uint32_t i = 0; i < count; i++) {
			for (uint32_t j = 0; j < submits[i].commandBufferCount; j++) {
				const auto it = s.cmds.find(submits[i].pCommandBuffers[j]);
				if (it == s.cmds.end() || !it->second.ended) continue;
				it->second.age = NowS();
				s.pending.push_back(std::move(it->second));
				s.cmds.erase(it);
			}
		}
	}
	const VkResult r = g_submit(queue, count, submits, fence);
	auto&          s = S();
	std::lock_guard lock(s.mutex);
	Collect(s);
	return r;
}
VKAPI_ATTR VkResult VKAPI_CALL HookPresent(VkQueue queue, const VkPresentInfoKHR* info) {
	{
		auto& s = S();
		std::lock_guard lock(s.mutex);
		s.presents++;
	}
	return g_present(queue, info);
}
VKAPI_ATTR void VKAPI_CALL HookBarrier(VkCommandBuffer command, VkPipelineStageFlags src, VkPipelineStageFlags dst,
                                       VkDependencyFlags flags, uint32_t mc, const VkMemoryBarrier* m, uint32_t bc,
                                       const VkBufferMemoryBarrier* b, uint32_t ic, const VkImageMemoryBarrier* im) {
	Gap(command, ic != 0 ? 1u : 3u, false);
	g_barrier(command, src, dst, flags, mc, m, bc, b, ic, im);
}
VKAPI_ATTR void VKAPI_CALL HookBarrier2(VkCommandBuffer command, const VkDependencyInfo* info) {
	Gap(command, Kind2(info), false);
	g_barrier2(command, info);
}
VKAPI_ATTR void VKAPI_CALL HookBarrier2Khr(VkCommandBuffer command, const VkDependencyInfo* info) {
	Gap(command, Kind2(info), false);
	g_barrier2khr(command, info);
}
VKAPI_ATTR void VKAPI_CALL HookRendering(VkCommandBuffer command, const VkRenderingInfo* info) {
	Gap(command, 0, true);
	g_rendering(command, info);
}
VKAPI_ATTR void VKAPI_CALL HookRenderingKhr(VkCommandBuffer command, const VkRenderingInfo* info) {
	Gap(command, 0, true);
	g_renderingkhr(command, info);
}

template <uint32_t OpId, typename F>
struct Hook;
template <uint32_t OpId, typename R, typename... A>
struct Hook<OpId, R(VKAPI_PTR*)(VkCommandBuffer, A...)> {
	static inline R(VKAPI_PTR* original)(VkCommandBuffer, A...) = nullptr;
	static R VKAPI_PTR Call(VkCommandBuffer command, A... args) {
		Work(command, OpId);
		return original(command, args...);
	}
	static void Install(R(VKAPI_PTR*& slot)(VkCommandBuffer, A...)) {
		if (slot != nullptr && slot != &Call) {
			original = slot;
			slot     = &Call;
		}
	}
};

template <typename F, typename H>
void Swap(F& slot, F& saved, H hook) {
	if (slot != nullptr) {
		saved = slot;
		slot  = hook;
	}
}

} // namespace

void SetNextLabel(const Label& label) noexcept {
	t_next = label;
}
Label NextLabel() noexcept {
	return t_next;
}
void SetCommandLabel(const Label& label) noexcept {
	t_command = label;
}

void Install(void* device, float timestamp_period_ns, bool host_query_reset) {
	if (!Enabled()) return;
	auto& d = VULKAN_HPP_DEFAULT_DISPATCHER;
	if (!host_query_reset || d.vkCmdWriteTimestamp == nullptr || d.vkResetQueryPool == nullptr ||
	    d.vkBeginCommandBuffer == nullptr || d.vkEndCommandBuffer == nullptr || d.vkQueueSubmit == nullptr) {
		std::fprintf(stderr, "[gpu-profile] unavailable (needs hostQueryReset and timestamps)\n");
		return;
	}
	auto& s  = S();
	s.device = static_cast<VkDevice>(device);
	s.period = timestamp_period_ns;
	s.write  = d.vkCmdWriteTimestamp;
	VkQueryPoolCreateInfo info {};
	info.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
	info.queryType  = VK_QUERY_TYPE_TIMESTAMP;
	info.queryCount = ChunkQueries * Chunks;
	if (d.vkCreateQueryPool(s.device, &info, nullptr, &s.pool) != VK_SUCCESS) {
		std::fprintf(stderr, "[gpu-profile] unavailable (query pool)\n");
		return;
	}
	for (uint32_t i = Chunks; i > 0; i--) s.free_chunks.push_back(i - 1u);
	Swap(d.vkBeginCommandBuffer, g_begin, &HookBegin);
	Swap(d.vkEndCommandBuffer, g_end, &HookEnd);
	Swap(d.vkQueueSubmit, g_submit, &HookSubmit);
	Swap(d.vkQueuePresentKHR, g_present, &HookPresent);
	Swap(d.vkCmdPipelineBarrier, g_barrier, &HookBarrier);
	Swap(d.vkCmdPipelineBarrier2, g_barrier2, &HookBarrier2);
	Swap(d.vkCmdPipelineBarrier2KHR, g_barrier2khr, &HookBarrier2Khr);
	Swap(d.vkCmdBeginRendering, g_rendering, &HookRendering);
	Swap(d.vkCmdBeginRenderingKHR, g_renderingkhr, &HookRenderingKhr);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDraw)>::Install(d.vkCmdDraw);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawIndexed)>::Install(d.vkCmdDrawIndexed);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawIndirect)>::Install(d.vkCmdDrawIndirect);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawIndexedIndirect)>::Install(d.vkCmdDrawIndexedIndirect);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawIndirectCount)>::Install(d.vkCmdDrawIndirectCount);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawIndexedIndirectCount)>::Install(d.vkCmdDrawIndexedIndirectCount);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawMeshTasksEXT)>::Install(d.vkCmdDrawMeshTasksEXT);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawMeshTasksIndirectEXT)>::Install(d.vkCmdDrawMeshTasksIndirectEXT);
	Hook<OpUnlabeledDraw, decltype(d.vkCmdDrawMeshTasksIndirectCountEXT)>::Install(d.vkCmdDrawMeshTasksIndirectCountEXT);
	Hook<OpUnlabeledDispatch, decltype(d.vkCmdDispatch)>::Install(d.vkCmdDispatch);
	Hook<OpUnlabeledDispatch, decltype(d.vkCmdDispatchIndirect)>::Install(d.vkCmdDispatchIndirect);
	Hook<OpUnlabeledDispatch, decltype(d.vkCmdDispatchBase)>::Install(d.vkCmdDispatchBase);
	Hook<OpTrace, decltype(d.vkCmdTraceRaysKHR)>::Install(d.vkCmdTraceRaysKHR);
	Hook<OpTrace, decltype(d.vkCmdTraceRaysIndirectKHR)>::Install(d.vkCmdTraceRaysIndirectKHR);
	Hook<OpCopyBuffer, decltype(d.vkCmdCopyBuffer)>::Install(d.vkCmdCopyBuffer);
	Hook<OpCopyBuffer, decltype(d.vkCmdCopyBuffer2)>::Install(d.vkCmdCopyBuffer2);
	Hook<OpCopyImage, decltype(d.vkCmdCopyImage)>::Install(d.vkCmdCopyImage);
	Hook<OpCopyImage, decltype(d.vkCmdCopyImage2)>::Install(d.vkCmdCopyImage2);
	Hook<OpCopyBufferToImage, decltype(d.vkCmdCopyBufferToImage)>::Install(d.vkCmdCopyBufferToImage);
	Hook<OpCopyBufferToImage, decltype(d.vkCmdCopyBufferToImage2)>::Install(d.vkCmdCopyBufferToImage2);
	Hook<OpCopyImageToBuffer, decltype(d.vkCmdCopyImageToBuffer)>::Install(d.vkCmdCopyImageToBuffer);
	Hook<OpCopyImageToBuffer, decltype(d.vkCmdCopyImageToBuffer2)>::Install(d.vkCmdCopyImageToBuffer2);
	Hook<OpFill, decltype(d.vkCmdFillBuffer)>::Install(d.vkCmdFillBuffer);
	Hook<OpUpdate, decltype(d.vkCmdUpdateBuffer)>::Install(d.vkCmdUpdateBuffer);
	Hook<OpClearColor, decltype(d.vkCmdClearColorImage)>::Install(d.vkCmdClearColorImage);
	Hook<OpClearDepth, decltype(d.vkCmdClearDepthStencilImage)>::Install(d.vkCmdClearDepthStencilImage);
	Hook<OpBlit, decltype(d.vkCmdBlitImage)>::Install(d.vkCmdBlitImage);
	Hook<OpBlit, decltype(d.vkCmdBlitImage2)>::Install(d.vkCmdBlitImage2);
	Hook<OpResolve, decltype(d.vkCmdResolveImage)>::Install(d.vkCmdResolveImage);
	Hook<OpResolve, decltype(d.vkCmdResolveImage2)>::Install(d.vkCmdResolveImage2);
	std::fprintf(stderr, "[gpu-profile] on (KYTY_GPU_PROFILE=1): timestamps around every group of draws/dispatches/ops\n");
}

} // namespace Libs::Graphics::GpuProfile
