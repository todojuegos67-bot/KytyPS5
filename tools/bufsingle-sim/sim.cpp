// Arnes de simulacion de [buf-single]: compila el codigo real (bufSingle.cpp + el bloque de bufferCache.cpp) contra
// un falso BufferCache / planificador / dispositivo y comprueba invariantes en millones de pasos aleatorios.
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <thread>
#include <condition_variable>
#include "graphics/host_gpu/pageManager.h"
#include "kernel/memory.h"
#include "graphics/host_gpu/renderer/cache/texOffload.h"
#include "graphics/host_gpu/renderer/cache/bufSingle.h"

#include <time.h>
static uint64_t ThreadCpuUs() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return uint64_t(t.tv_sec) * 1000000 + t.tv_nsec / 1000; }
// Coste del falso dispositivo (reservar/rellenar memoria, recorrer la cola): se resta del tiempo del hilo.
static uint64_t g_mock_us = 0;
// ------------------------------------------------------------------ violaciones
static std::atomic<uint64_t> g_viol {0};
static std::mutex            g_viol_m;
static void V(const char* what, uint64_t a = 0, uint64_t b = 0) {
	if (g_viol.fetch_add(1) < 30) {
		std::lock_guard l(g_viol_m);
		std::fprintf(stderr, "VIOLACION: %s 0x%" PRIx64 " 0x%" PRIx64 "\n", what, a, b);
	}
}

// ------------------------------------------------------------------ vk falso
#define VK_QUEUE_FAMILY_IGNORED (~0u)
namespace vk {
enum class AccessFlagBits : uint32_t { eHostRead = 1, eMemoryRead = 2, eMemoryWrite = 4, eTransferRead = 8, eTransferWrite = 16 };
inline AccessFlagBits operator|(AccessFlagBits a, AccessFlagBits b) { return AccessFlagBits(uint32_t(a) | uint32_t(b)); }
enum class PipelineStageFlagBits : uint32_t { eAllCommands = 1, eTransfer = 2, eHost = 4 };
inline PipelineStageFlagBits operator|(PipelineStageFlagBits a, PipelineStageFlagBits b) { return PipelineStageFlagBits(uint32_t(a) | uint32_t(b)); }
enum class BufferUsageFlagBits : uint32_t { eTransferDst = 1 };
struct Buffer {
	uint32_t id = 0;
	explicit operator bool() const { return id != 0; }
	bool operator!() const { return id == 0; }
};
struct BufferMemoryBarrier {
	AccessFlagBits srcAccessMask {}, dstAccessMask {};
	uint32_t       srcQueueFamilyIndex = 0, dstQueueFamilyIndex = 0;
	Buffer         buffer {};
	uint64_t       offset = 0, size = 0;
};
struct BufferCopy {
	uint64_t srcOffset = 0, dstOffset = 0, size = 0;
};
struct DependencyFlags {};
struct PhysicalDeviceExternalMemoryHostPropertiesEXT {
	uint64_t minImportedHostPointerAlignment = 4096;
};
struct PhysicalDeviceProperties2 {
	void* pNext = nullptr;
};
} // namespace vk

namespace Common {
inline uint64_t AlignUp(uint64_t v, uint64_t a) { return (v + a - 1) / a * a; }
inline uint64_t AlignDown(uint64_t v, uint64_t a) { return v / a * a; }
} // namespace Common

namespace Libs::Graphics {
namespace DrawPipe { inline bool Enabled() { return false; } }
namespace RingNative { inline bool Find(uint64_t, uint64_t, void*) { return false; } }
struct ProtectReasonScope { explicit ProtectReasonScope(const char*) {} };
enum class MemoryUsage { Download, DeviceLocal };

// ------------------------------------------------------------------ mundo
constexpr uint64_t PG = 0x1000;
struct World {
	uint64_t             base = 0, size = 0;
	std::vector<uint8_t> ram, expect;      // respaldo y valor logico
	std::vector<uint8_t> watch, applied;   // vigilancias de acceso (encoladas / aplicadas al "SO")
	std::vector<uint8_t> dropped, cpu_dirty, gpu_dirty, busy_amm;
	std::mutex           m; // ram + dropped (trabajador vs hilo GPU)
	bool                 In(uint64_t v, uint64_t s) const { return v >= base && v + s <= base + size; }
	uint64_t             P(uint64_t v) const { return (v - base) / PG; }
} W;
std::deque<std::pair<uint64_t, uint64_t>> g_protect_queue; // (pagina, +1/-1) pendiente del ayudante
std::mutex                               g_protect_m;

void DrainProtectionHelper(ProtectDrainReason) {
	std::lock_guard l(g_protect_m);
	for (auto& [p, d]: g_protect_queue) {
		if (d) W.applied[p]++; else { if (W.applied[p] == 0) V("quitar vigilancia no puesta", p); else W.applied[p]--; }
	}
	g_protect_queue.clear();
}

// Modelo fiel del PageState del PageManager real (pageManager.cpp): read/access watcher de UN bit
// ("read-watcher overflow" si se pone dos veces) que tambien usa el tracker para las paginas escritas por la GPU,
// y el bit offload aparte (UpdateOffloadWatchers). Las dos vias de bufSingle (la vieja y la nueva) se modelan.
std::vector<uint8_t> g_access_bit; // el bit access_watchers del PageState
std::atomic<uint64_t> g_pm_fatal {0};
static void AccessBit(uint64_t p, bool add, const char* who) {
	if (add) {
		if (g_access_bit[p]) { if (g_pm_fatal.fetch_add(1) < 5) std::fprintf(stderr, "PageManager fatal: read-watcher overflow (%s) pagina %llu\n", who, (unsigned long long)p); V("PageManager: read-watcher overflow", W.base + p * PG); return; }
		g_access_bit[p] = 1;
	} else {
		if (!g_access_bit[p]) { V("PageManager: read-watcher underflow", W.base + p * PG); return; }
		g_access_bit[p] = 0;
	}
}
struct PageManager {
	template <bool track>
	void UpdateAccessWatchers(uint64_t v, uint64_t s) { // via vieja: el mismo bit que el tracker
		if (v % PG || s % PG || !W.In(v, s)) V("vigilancia fuera de rango/alineacion", v, s);
		std::lock_guard l(g_protect_m);
		for (uint64_t p = W.P(v); p < W.P(v + s); p++) {
			AccessBit(p, track, "buf-single via access");
			if (track) W.watch[p]++; else { if (!W.watch[p]) V("watch<0", p); else W.watch[p]--; }
			g_protect_queue.push_back({p, track ? 1 : 0});
		}
	}
	template <bool track>
	void UpdateOffloadWatchers(uint64_t v, uint64_t s) { // via nueva: bit propio (Fatal si se pone dos veces)
		if (v % PG || s % PG || !W.In(v, s)) V("vigilancia fuera de rango/alineacion", v, s);
		std::lock_guard l(g_protect_m);
		for (uint64_t p = W.P(v); p < W.P(v + s); p++) {
			if (track) { if (W.watch[p]) V("offload-watcher overflow", p); W.watch[p]++; }
			else { if (!W.watch[p]) V("offload-watcher underflow", p); else W.watch[p]--; }
			g_protect_queue.push_back({p, track ? 1 : 0});
		}
	}
};

// ------------------------------------------------------------------ dispositivo falso
struct DevBuf {
	std::vector<uint8_t> mem;
	bool                 alive = true;
	uint64_t             host_ready_tick = 0; // ultima copia hacia el (host lee tras ella)
};
std::unordered_map<uint32_t, DevBuf> g_dev;
uint32_t                             g_next_handle = 1;
struct Cmd {
	int                     kind = 0; // 0 barrera, 1 copia, 2 escritura de GPU, 3 copia buf->buf
	vk::BufferMemoryBarrier bar {};
	uint32_t                src = 0, dst = 0;
	vk::BufferCopy          region {};
	uint64_t                off = 0, sz = 0;
	uint32_t                seed = 0;
};
struct TickCmds {
	uint64_t           tick;
	std::vector<Cmd>   cmds;
};
std::deque<TickCmds> g_pending; // grabados o enviados, sin ejecutar
uint64_t             g_current = 1, g_completed = 0;
std::vector<std::pair<uint64_t, std::function<void()>>> g_deferred;
static uint64_t g_cmds_validated = 0;
uint64_t g_hook_us = 0, g_sync_worst = 0;
static uint64_t ThreadCpuUs_unused() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return uint64_t(t.tv_sec) * 1000000 + t.tv_nsec / 1000; }
uint64_t g_hook_mock_acc = 0;
struct HookTimer {
	uint64_t  t0 = ThreadCpuUs();
	uint64_t  m0 = g_mock_us;
	uint64_t* acc;
	explicit HookTimer(uint64_t* a) : acc(a) {}
	~HookTimer() { *acc += ThreadCpuUs() - t0; g_hook_mock_acc += g_mock_us - m0; }
};
std::atomic<uint64_t> g_discards{0}, g_backwrites{0};
std::unique_ptr<std::atomic<uint32_t>[]> g_dropgen;

void ExecTick(TickCmds& t) {
	const vk::BufferMemoryBarrier* last_bar = nullptr;
	for (size_t i = 0; i < t.cmds.size(); i++) {
		auto& c = t.cmds[i];
		g_cmds_validated++;
		if (c.kind == 0) { last_bar = &c.bar; continue; }
		if (c.kind == 1 || c.kind == 3) {
			auto s = g_dev.find(c.src), d = g_dev.find(c.dst);
			if (s == g_dev.end() || !s->second.alive) { V("copia: origen destruido", c.src); continue; }
			if (d == g_dev.end() || !d->second.alive) { V("copia: destino destruido", c.dst); continue; }
			if (c.region.srcOffset + c.region.size > s->second.mem.size()) V("copia: fuera del origen", c.region.srcOffset, c.region.size);
			else if (c.region.dstOffset + c.region.size > d->second.mem.size()) V("copia: fuera del destino", c.region.dstOffset, c.region.size);
			else {
				if (c.kind == 1) {
					// barrera previa sobre el origen que cubre la region
					if (!last_bar || last_bar->buffer.id != c.src || last_bar->offset > c.region.srcOffset ||
					    last_bar->offset + last_bar->size < c.region.srcOffset + c.region.size ||
					    !(uint32_t(last_bar->dstAccessMask) & uint32_t(vk::AccessFlagBits::eTransferRead)))
						V("copia sin barrera previa correcta", c.src);
					// barrera posterior hacia el host sobre el destino
					if (i + 1 >= t.cmds.size() || t.cmds[i + 1].kind != 0 || t.cmds[i + 1].bar.buffer.id != c.dst ||
					    !(uint32_t(t.cmds[i + 1].bar.dstAccessMask) & uint32_t(vk::AccessFlagBits::eHostRead)) ||
					    t.cmds[i + 1].bar.size < c.region.size)
						V("copia sin barrera posterior al host", c.dst);
				}
				std::memcpy(d->second.mem.data() + c.region.dstOffset, s->second.mem.data() + c.region.srcOffset, c.region.size);
			}
			continue;
		}
		if (c.kind == 2) {
			auto s = g_dev.find(c.src);
			if (s == g_dev.end() || !s->second.alive) { V("dispatch en bufer destruido", c.src); continue; }
			if (c.off + c.sz > s->second.mem.size()) { V("dispatch fuera", c.off); continue; }
			for (uint64_t k = 0; k < c.sz; k++) s->second.mem[c.off + k] = uint8_t(c.seed + k * 7);
		}
	}
	g_completed = t.tick;
	for (auto it = g_deferred.begin(); it != g_deferred.end();) {
		if (it->first <= g_completed) { auto f = std::move(it->second); it = g_deferred.erase(it); f(); }
		else ++it;
	}
}
void GpuRun(uint64_t upto) {
	while (!g_pending.empty() && g_pending.front().tick <= upto) {
		auto t = std::move(g_pending.front());
		g_pending.pop_front();
		ExecTick(t);
	}
}
std::vector<Cmd>& Rec() {
	if (g_pending.empty() || g_pending.back().tick != g_current) g_pending.push_back({g_current, {}});
	return g_pending.back().cmds;
}

struct GraphicContext {
	bool external_memory_host_enabled = true;
	struct { void getProperties2(vk::PhysicalDeviceProperties2*) {} } physical_device;
};

struct RecorderT {
	void pipelineBarrier(vk::PipelineStageFlagBits, vk::PipelineStageFlagBits, vk::DependencyFlags, int, void*, int n,
	                     const vk::BufferMemoryBarrier* b, int, void*) const {
		for (int i = 0; i < n; i++) { Cmd c; c.kind = 0; c.bar = b[i]; Rec().push_back(c); }
	}
	void copyBuffer(vk::Buffer s, vk::Buffer d, uint32_t n, const vk::BufferCopy* r) const {
		for (uint32_t i = 0; i < n; i++) { Cmd c; c.kind = 1; c.src = s.id; c.dst = d.id; c.region = r[i]; Rec().push_back(c); }
	}
};
struct CommandBuffer {
	bool     IsInvalid() const { return false; }
	void     EndRendering() {}
	RecorderT Recorder() { return {}; }
};
struct CommandScheduler {
	CommandBuffer cb;
	bool          Active() const { return true; }
	CommandBuffer& Current() { return cb; }
	uint64_t      CurrentTick() const { return g_current; }
	bool          IsFree(uint64_t t) const { return t <= g_completed; }
	void          Submit() { g_current++; }
	void          Wait(uint64_t t) {
		if (t >= g_current) Submit();
		GpuRun(t);
	}
	template <typename F> void DeferRelease(F&& f) { g_deferred.push_back({g_current, std::function<void()>(std::move(f))}); }
	template <typename F> void DeferOperation(F&& f) { g_deferred.push_back({g_current, std::function<void()>(std::move(f))}); }
};

class Buffer {
public:
	// Bufer de descarga (host visible)
	Buffer(GraphicContext&, CommandScheduler&, MemoryUsage, int, vk::BufferUsageFlagBits, uint64_t size) : m_size(size) {
		const uint64_t t0 = ThreadCpuUs();
		m_h = g_next_handle++;
		g_dev[m_h].mem.assign(size, 0xEE);
		g_mock_us += ThreadCpuUs() - t0;
	}
	// Espejo
	Buffer(uint64_t cpu, uint64_t size) : m_cpu(cpu), m_size(size) {
		m_h = g_next_handle++;
		g_dev[m_h].mem.assign(size, 0);
	}
	~Buffer() {
		const uint64_t t0 = ThreadCpuUs();
		struct Acc { uint64_t t0; ~Acc() { g_mock_us += ThreadCpuUs() - t0; } } acc {t0};
		auto& d = g_dev[m_h];
		// nadie puede tener una copia pendiente que lo use
		for (auto& t: g_pending) for (auto& c: t.cmds) if ((c.kind == 1 || c.kind == 3 || c.kind == 2) && (c.src == m_h || c.dst == m_h)) V("bufer destruido con comandos pendientes", m_h, t.tick);
		d.alive = false;
		std::vector<uint8_t>().swap(d.mem);
	}
	uint64_t           CpuAddress() const { return m_cpu; }
	uint64_t           Size() const { return m_size; }
	bool               IsSparse() const { return false; }
	bool               IsShared() const { return false; }
	vk::Buffer         Handle() const { return {m_h}; }
	std::span<uint8_t> Mapped() const { return {g_dev[m_h].mem.data(), g_dev[m_h].mem.size()}; }
	void               Invalidate(uint64_t, uint64_t) {
		const uint64_t t0 = ThreadCpuUs();
		// el host solo lee cuando no queda ninguna copia pendiente hacia el
		for (auto& t: g_pending) for (auto& c: t.cmds) if (c.kind == 1 && c.dst == m_h) V("host lee antes de que la GPU acabe", m_h, t.tick);
		g_mock_us += ThreadCpuUs() - t0;
	}
	bool     is_deleted    = false;
	bool     lazy_resident = false;
	uint64_t last_use_tick = 0;
	uint32_t m_h           = 0;

private:
	uint64_t m_cpu = 0, m_size = 0;
};

struct BufferId {
	uint32_t index = 0;
	explicit operator bool() const { return index != 0; }
	bool operator==(const BufferId&) const = default;
};
struct SlotBuffers {
	std::unordered_map<uint32_t, std::unique_ptr<Buffer>> m;
	Buffer& operator[](BufferId id) { return *m.at(id.index); }
};
struct PageTableT {
	static constexpr uint64_t kPageBits = 16;
	std::unordered_map<uint64_t, BufferId> m;
	const BufferId* Find(uint64_t page) const { auto it = m.find(page); return it == m.end() ? nullptr : &it->second; }
};
struct MemoryTracker {
	bool Any(const std::vector<uint8_t>& v, uint64_t a, uint64_t s) const {
		for (uint64_t p = W.P(a); p < W.P(Common::AlignUp(a + s, PG)); p++) if (v[p]) return true;
		return false;
	}
	bool IsRegionCpuModified(uint64_t a, uint64_t s) { return Any(W.cpu_dirty, a, s); }
	bool IsRegionGpuModified(uint64_t a, uint64_t s) { return Any(W.gpu_dirty, a, s); }
};
struct HostZone { uint64_t begin = 0, size = 0; bool failed = false; };

class BufferCache {
public:
	using PageTable = PageTableT;
	GraphicContext                      m_graphics;
	CommandScheduler                    m_scheduler;
	PageTableT                          m_page_table;
	SlotBuffers                         m_slot_buffers;
	std::map<uint64_t, BufferId>        m_buffers;
	MemoryTracker                       m_memory_tracker;
	std::vector<HostZone>               m_host_zones;
	PageManager                         m_pm;
	uint32_t                            m_next_id = 1;
	bool IsBufferInvalid(BufferId id) const { return !m_slot_buffers.m.count(id.index); }
	bool HasGpuDirtyBytes(uint64_t a, uint64_t s) { return m_memory_tracker.IsRegionGpuModified(a, s); }
	bool HasPendingDownload(uint64_t, uint64_t) { return false; }
	bool IsShared(uint64_t, uint64_t) const { return false; }
	BufferCache() { m_bs_pages = &m_pm; }

	// ---- copiado de bufferCache.h (miembros [buf-single])
	struct BufSingleBack {
		std::shared_ptr<Buffer>               staging;
		uint64_t                              end    = 0;
		uint64_t                              offset = 0;
		uint64_t                              tick   = 0;
		BufSingle::Kind                       kind = BufSingle::Kind::Other;
		std::chrono::steady_clock::time_point start;
	};
	struct BufSingleCheck {
		uint64_t token = 0, begin = 0, end = 0;
		uint32_t slot = 0, frame = 0;
		uint64_t tick = 0;
		bool     posted = false;
	};
	std::map<uint64_t, BufSingle::Entry> m_bs_dropped;
	std::map<uint64_t, BufSingleBack>    m_bs_restoring;
	std::vector<BufSingleCheck>          m_bs_checks;
	std::vector<std::unique_ptr<Buffer>> m_bs_slots;
	std::vector<bool>                    m_bs_slot_busy;
	uint64_t                             m_bs_token = 0, m_bs_cursor = 0;
	std::unordered_set<uint64_t>         m_bs_churn;
	PageManager*                         m_bs_pages = nullptr;
	bool    BufSingleRecordCopy(Buffer& buffer, uint64_t vaddr, uint64_t size, Buffer& dst, uint64_t dst_offset = 0);
	Buffer* BufSingleOwner(uint64_t vaddr, uint64_t size);
	bool    BufSingleStartRestore(uint64_t begin, BufSingle::Kind kind, Buffer* from, const std::shared_ptr<Buffer>& shared = nullptr, uint64_t shared_offset = 0);

	void    BufSingleFinishRestore(uint64_t begin, bool wait);
	void    BufSingleUnwatch(uint64_t begin, uint64_t end);
	bool    BufSingleRetire(BufferId id);
	std::map<uint64_t, BufferId>         m_bs_zombie_of;
	std::vector<BufferId>                m_bs_zombies;
	void ReleaseBuffer(BufferId id) { m_slot_buffers.m.erase(id.index); }
	bool    BufSingleEligible(uint64_t begin, uint64_t end, bool count);
	static bool BufSingleHostAligned(GraphicContext& graphics, const void* pointer, uint64_t size);
	void    RunBufSingle();
	void    BufSingleRestoreRange(uint64_t vaddr, uint64_t size, BufSingle::Kind kind);

	// ---- operaciones del mundo (lo que hace el bufferCache real alrededor)
	BufferId Create(uint64_t cpu, uint64_t size) {
		BufferId id {m_next_id++};
		m_slot_buffers.m[id.index] = std::make_unique<Buffer>(cpu, size);
		for (uint64_t p = cpu >> 16; p < (cpu + size) >> 16; p++) m_page_table.m[p] = id;
		m_buffers[cpu] = id;
		// recien creado: todo marcado como escrito por la CPU (se sube)
		for (uint64_t p = W.P(cpu); p < W.P(cpu + size); p++) W.cpu_dirty[p] = 1;
		return id;
	}
	void Unregister(BufferId id) {
		auto& b = m_slot_buffers[id];
		for (uint64_t p = b.CpuAddress() >> 16; p < (b.CpuAddress() + b.Size()) >> 16; p++) m_page_table.m.erase(p);
		m_buffers.erase(b.CpuAddress());
	}
	void DeleteBuffer(BufferId id) {
		bool kept;
		{ HookTimer ht(&g_hook_us); kept = BufSingleRetire(id); }
		Unregister(id);
		if (kept) return;
		auto owned = std::move(m_slot_buffers.m[id.index]);
		m_slot_buffers.m.erase(id.index);
		// DeferRelease: hasta que la marca actual acabe
		auto* raw = owned.release();
		m_scheduler.DeferOperation([raw] { delete raw; });
	}
	void GcErase(BufferId id) { // camino del recolector: graba antes de su espera y borra en el acto despues
		m_scheduler.Wait(g_current);
		bool kept;
		{ HookTimer ht(&g_hook_us); kept = BufSingleRetire(id); }
		Unregister(id);
		if (!kept) m_slot_buffers.m.erase(id.index);
	}
};

#include "impl.inc"

} // namespace Libs::Graphics

// ------------------------------------------------------------------ memoria (stubs del nucleo)
namespace Libs {
bool TexOffloadAmprBusy(uint64_t v, uint64_t s, int* why) {
	for (uint64_t p = Libs::Graphics::W.P(v); p < Libs::Graphics::W.P(v + s); p++)
		if (Libs::Graphics::W.busy_amm[p]) { *why = Libs::Graphics::W.busy_amm[p]; return true; }
	return false;
}
} // namespace Libs
namespace Libs::LibKernel::Memory {
using Libs::Graphics::W;
using Libs::Graphics::PG;
const uint8_t* FindBacking(uint64_t v, uint64_t s) {
	if (!W.In(v, s)) return nullptr;
	if (Libs::Graphics::TexOffload::t_helper) { // el trabajador: solo puede leer lo que aun no se solto
		std::lock_guard l(W.m);
		for (uint64_t p = W.P(v); p < W.P(v + s); p++) if (W.dropped[p]) ::V("trabajador leyo RAM soltada", v);
	}
	return W.ram.data() + (v - W.base);
}
bool TexOffloadBackingOk(uint64_t v, uint64_t s) { return W.In(v, s); }
bool TexOffloadDiscard(uint64_t v, uint64_t s) {
	std::lock_guard l(W.m);
	std::lock_guard l2(Libs::Graphics::g_protect_m);
	for (uint64_t p = W.P(v); p < W.P(v + s); p++) {
		if (!W.applied[p]) ::V("soltar sin proteccion aplicada", v + (p - W.P(v)) * PG);
		W.dropped[p] = 1;
	}
	Libs::Graphics::g_discards++;
	for (uint64_t p = W.P(v); p < W.P(v + s); p++) Libs::Graphics::g_dropgen[p].fetch_add(1);
	std::memset(W.ram.data() + (v - W.base), 0xCD, s); // basura: si alguien lo lee, se ve
	return true;
}
bool TryWriteBacking(uint64_t v, const void* d, uint64_t s) {
	if (!W.In(v, s)) return false;
	std::lock_guard l(W.m);
	std::memcpy(W.ram.data() + (v - W.base), d, s);
	for (uint64_t p = W.P(v); p < W.P(v + s); p++) { if (W.dropped[p]) Libs::Graphics::g_backwrites++; W.dropped[p] = 0; }
	return true;
}
} // namespace Libs::LibKernel::Memory

// ------------------------------------------------------------------ escenario
using namespace Libs::Graphics;
static BufferCache* C;
static uint64_t g_zmax = 0, g_live_bufs_max = 0;
static uint64_t g_raw_worst = 0, g_hook_mock = 0, g_sync_n = 0;
static uint64_t g_frame_worst = 0, g_fault_worst = 0, g_frames_over1 = 0, g_frames_over05 = 0;
static std::vector<uint64_t> g_frame_us;

// Ganchos de memory.cpp (misma logica): BufSingleTouch / HandleTexOffloadFault.
static bool Blocked(uint64_t p) { std::lock_guard l(g_protect_m); return W.applied[p] != 0; }
static void Touch(uint64_t v, uint64_t s, bool write) {
	BufSingle::NoteCpu(v, s);
	if (BufSingle::Overlaps(v, s)) { g_sync_n++; C->BufSingleRestoreRange(v, s, write ? BufSingle::Kind::EmuWrite : BufSingle::Kind::EmuRead); }
	if (BufSingle::Overlaps(v, s)) V("gancho: sigue soltada tras la vuelta", v);
}
static void Fault(uint64_t page) {
	if (!BufSingle::Overlaps(page, PG)) {
		// HandleFault real: DrainProtectionHelper(Fault) y repetir (una quita encolada aun no aplicada)
		DrainProtectionHelper(ProtectDrainReason::Fault);
		if (Blocked(W.P(page))) V("fallo sin entrada (pagina sin acceso huerfana)", page);
		return;
	}
	BufSingle::NoteCpu(page, PG);
	const auto t0 = std::chrono::steady_clock::now();
	g_sync_n++;
	C->BufSingleRestoreRange(page, PG, BufSingle::Kind::CpuFault);
	g_fault_worst = std::max<uint64_t>(g_fault_worst, std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count());
	if (BufSingle::Overlaps(page, PG)) V("fallo no resuelto", page);
}

// Readback de paginas escritas por la GPU (como el ReadMemory real): espera y baja de la VRAM a la RAM.
static void Readback(uint64_t v, uint64_t s) {
	uint64_t p0 = W.P(v), p1 = W.P(Common::AlignUp(v + s, PG));
	bool any = false;
	for (uint64_t p = p0; p < p1; p++) any |= W.gpu_dirty[p];
	if (!any) return;
	BufSingle::NoteReadback(v, s);
	C->m_scheduler.Wait(g_current);
	for (uint64_t p = p0; p < p1; p++) {
		if (!W.gpu_dirty[p]) continue;
		uint64_t a = W.base + p * PG;
		const BufferId* id = C->m_page_table.Find(a >> 16);
		if (!id) { V("readback sin bufer", a); continue; }
		auto& b = C->m_slot_buffers[*id];
		Touch(a, PG, true); // WriteBacking -> gancho
		Libs::LibKernel::Memory::TryWriteBacking(a, g_dev[b.m_h].mem.data() + (a - b.CpuAddress()), PG);
		W.gpu_dirty[p] = 0;
		{ std::lock_guard l2(g_protect_m); AccessBit(p, false, "tracker readback"); }
	}
}
static void CheckRam(uint64_t v, uint64_t s, const char* who) {
	std::lock_guard l(W.m);
	for (uint64_t p = W.P(v); p < W.P(Common::AlignUp(v + s, PG)); p++) {
		if (W.dropped[p]) { V("lectura de RAM soltada", W.base + p * PG); return; }
		if (W.gpu_dirty[p]) continue;
		if (std::memcmp(&W.ram[p * PG], &W.expect[p * PG], PG) != 0) { V(who, W.base + p * PG); return; }
	}
}

// ------------------------------------------------------------------ hilo delegado (DrawPrepScanner / CP soltado)
// Replicas de memory.cpp: lecturas limpias (FindGpuCleanBacking dentro de un CleanReadScope, TexOffloadCleanRead
// validada con la generacion) y accesos directos que piden la vuelta por SendCommandSync al hilo de la GPU (main).
// Con -DOLD_DELEGATE: el codigo anterior (el delegado solo contaba NoteHelperMiss y leia el respaldo).
static std::mutex              g_req_m;
static std::condition_variable g_req_cv;
struct Req { uint64_t v = 0, s = 0; bool done = false; };
static std::deque<Req*>        g_reqs;
static std::atomic<bool>       g_stop {false}, g_delegate_done {false};
static std::atomic<uint64_t>   g_del_clean {0}, g_del_refused {0}, g_del_valid {0}, g_del_direct {0};
static std::atomic<uint64_t>   g_wait_worst_us {0};
static void ServeDelegate() { // hilo de la GPU: atiende los SendCommandSync pendientes
	std::unique_lock l(g_req_m);
	while (!g_reqs.empty()) {
		Req* r = g_reqs.front();
		g_reqs.pop_front();
		l.unlock();
		C->BufSingleRestoreRange(r->v, r->s, BufSingle::Kind::EmuRead);
		DrainProtectionHelper(ProtectDrainReason::Fault);
		l.lock();
		r->done = true;
		g_req_cv.notify_all();
	}
}
static bool DropsSame(uint64_t a, uint64_t s, const std::vector<uint32_t>& before) {
	for (uint64_t p = W.P(a), i = 0; p < W.P(a + s); p++, i++) if (g_dropgen[p].load() != before[i]) return false;
	return true;
}
static std::vector<uint32_t> DropsNow(uint64_t a, uint64_t s, bool* any_dropped) {
	std::vector<uint32_t> v;
	std::lock_guard l(W.m);
	*any_dropped = false;
	for (uint64_t p = W.P(a); p < W.P(a + s); p++) { v.push_back(g_dropgen[p].load()); *any_dropped |= W.dropped[p] != 0; }
	return v;
}
static void DelegateThread(uint64_t seed) {
	std::mt19937_64 rng(seed ^ 0x9e3779b97f4a7c15ull);
	volatile uint8_t sink = 0;
	while (!g_stop.load()) {
		const uint64_t a = (W.base + rng() % W.size) & ~(PG - 1);
		const uint64_t s = PG * (1 + rng() % 8);
		if (!W.In(a, s)) continue;
		const int op = int(rng() % 3);
		if (op == 0) { // FindGpuCleanBacking + recorrido que guarda el puntero
			TexOffload::CleanReadScope scope;
			const uint8_t* ptr = nullptr;
#ifdef OLD_DELEGATE
			BufSingle::NoteCpu(a, s);
			if (BufSingle::Overlaps(a, s)) BufSingle::NoteHelperMiss(a, s);
			ptr = W.ram.data() + (a - W.base);
#else
			if (!BufSingle::Overlaps(a, s)) { BufSingle::NoteCpu(a, s); ptr = W.ram.data() + (a - W.base); }
#endif
			if (ptr == nullptr) { g_del_refused++; continue; }
			bool dropped = false;
			auto before = DropsNow(a, s, &dropped);
			for (int rep = 0; rep < 4; rep++) for (uint64_t i = 0; i < s; i += 64) sink ^= ptr[i];
			if (rng() % 4 == 0) std::this_thread::yield();
			bool dropped2 = false;
			(void)DropsNow(a, s, &dropped2);
			if (dropped || dropped2 || !DropsSame(a, s, before)) V("delegado leyo RAM soltada (puntero limpio)", a, s);
			g_del_clean++;
		} else if (op == 1) { // TryReadGpuCleanBacking (copia validada)
			std::vector<uint8_t> buf(s);
#ifdef OLD_DELEGATE
			const uint64_t gen = 0;
			const bool pre = false;
#else
			const uint64_t gen = BufSingle::Generation();
			const bool pre = BufSingle::Overlaps(a, s);
#endif
			if (pre) { g_del_refused++; continue; }
			bool dropped = false;
			auto before = DropsNow(a, s, &dropped);
			std::memcpy(buf.data(), W.ram.data() + (a - W.base), s);
			// (lo soltado durante la copia se ve aqui; lo soltado despues de copiar no afecta a los bytes copiados)
			bool dropped2 = false;
			(void)DropsNow(a, s, &dropped2);
			const bool changed = !DropsSame(a, s, before);
			bool ok = true;
#ifndef OLD_DELEGATE
			ok = BufSingle::Generation() == gen && !BufSingle::Overlaps(a, s);
#endif
			if (ok && (dropped || dropped2 || changed)) V("delegado copio RAM soltada (lectura validada)", a, s);
			g_del_valid++;
		} else { // acceso directo / lectura no limpia: pide la vuelta (SendCommandSync), a veces dentro de un recorrido
			std::unique_ptr<TexOffload::CleanReadScope> scope;
			if (rng() % 2) scope = std::make_unique<TexOffload::CleanReadScope>();
			BufSingle::NoteCpu(a, s);
			if (BufSingle::Overlaps(a, s)) {
#ifdef OLD_DELEGATE
				BufSingle::NoteHelperMiss(a, s);
#else
				Req r {a, s, false};
				const auto t0 = std::chrono::steady_clock::now();
				std::unique_lock l(g_req_m);
				g_reqs.push_back(&r);
				while (!r.done) {
					if (g_req_cv.wait_for(l, std::chrono::seconds(10)) == std::cv_status::timeout && !r.done) {
						V("bloqueo: el delegado espera al hilo de la GPU >10 s (ciclo de espera)", a, s);
						break;
					}
				}
				const uint64_t us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count();
				uint64_t cur = g_wait_worst_us.load();
				while (cur < us && !g_wait_worst_us.compare_exchange_weak(cur, us)) {}
#endif
			}
			bool dropped = false;
			(void)DropsNow(a, s, &dropped);
			if (dropped) V("acceso directo del delegado a RAM soltada", a, s);
			g_del_direct++;
		}
	}
	g_delegate_done = true;
}

int main(int argc, char** argv) {
	setenv("KYTY_BUF_SINGLE", "1", 1);
	setenv("KYTY_BUF_SINGLE_QUIET", "30", 1);
	setenv("KYTY_BUF_SINGLE_HOST", "0", 1);
	const uint64_t seed   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint64_t frames = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 2000;
	const int      mode   = argc > 3 ? std::atoi(argv[3]) : 0; // 0 aleatorio, 1 censo con borrados, 2 censo tal cual
	std::mt19937_64 rng(seed);
	auto R = [&](uint64_t n) { return n ? rng() % n : 0; };
	W.base = 0x1210000000ull; // espejo real del censo
	W.size = 128ull << 20u;
	const uint64_t pages = W.size / PG;
	W.ram.assign(W.size, 0); W.expect.assign(W.size, 0);
	W.watch.assign(pages, 0); W.applied.assign(pages, 0); W.dropped.assign(pages, 0);
	W.cpu_dirty.assign(pages, 0); W.gpu_dirty.assign(pages, 0); W.busy_amm.assign(pages, 0);
	g_access_bit.assign(pages, 0);
	for (uint64_t i = 0; i < W.size; i++) W.ram[i] = W.expect[i] = uint8_t(i * 131 + seed);
	BufferCache cache;
	C = &cache;
	g_dropgen.reset(new std::atomic<uint32_t>[pages]());
	std::thread delegate(DelegateThread, seed);
	// buferes: 4 espejos de 16-32 MB alineados a 64 KB (en el modo censo: uno de 96 MB solo GPU y un anillo de CPU)
	std::vector<BufferId> live;
	auto Upload = [&](BufferId id) { // SynchronizeBuffer/UploadCopies del bufer entero (paginas CPU-sucias)
		auto& b = cache.m_slot_buffers[id];
		for (uint64_t a = b.CpuAddress(); a < b.CpuAddress() + b.Size(); a += PG) {
			uint64_t p = W.P(a);
			if (!W.cpu_dirty[p]) continue;
			BufSingle::NoteCpu(a, PG);
			if (BufSingle::Overlaps(a, PG)) {
				const auto t0 = std::chrono::steady_clock::now();
				g_sync_n++;
				cache.BufSingleRestoreRange(a, PG, BufSingle::Kind::Upload);
				g_sync_worst = std::max<uint64_t>(g_sync_worst, std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count());
			}
			CheckRam(a, PG, "subida: RAM distinta del valor logico");
			std::lock_guard l(W.m);
			std::memcpy(g_dev[b.m_h].mem.data() + (a - b.CpuAddress()), &W.ram[p * PG], PG);
			W.cpu_dirty[p] = 0;
		}
	};
	auto MakeLayout = [&]() {
		uint64_t at = W.base;
		while (at + (16ull << 20u) <= W.base + W.size) {
			uint64_t sz = mode == 3 ? (16ull << 20u) : (mode >= 1) ? std::min<uint64_t>(96ull << 20u, W.base + W.size - at) : (16ull + R(17)) << 20u;
			sz = std::min(sz, W.base + W.size - at);
			if (sz < (16ull << 20u)) break;
			live.push_back(cache.Create(at, sz));
			Upload(live.back());
			at += sz + (R(2) ? (1ull << 16u) * R(32) : 0);
		}
	};
	MakeLayout();
	uint64_t steps = 0;
	const uint64_t ops_per_frame = mode >= 1 ? 40 : 60;
	uint64_t hot = W.base, hot_size = 8ull << 20u;
	for (uint64_t f = 0; f < frames; f++) {
		if (f % 300 == 0) { hot_size = (2ull + R(14)) << 20u; hot = W.base + R(W.size - hot_size); }
		const uint64_t nops = mode >= 1 ? ops_per_frame : R(ops_per_frame);
		for (uint64_t k = 0; k < nops; k++, steps++) {
			ServeDelegate();
			// modo 2: el perfil del censo tal cual (sin borrados, uniones ni AMM/APR: 276-279 buferes estables en el log)
			// modo 3: arranque (como el log real): muchos espejos de 16 MB y muchas escrituras de la GPU que el
			// tracker vigila (bit de lectura), con pocos readbacks
			uint64_t op = mode == 2 ? R(730) : R(1000);
			if (mode == 3 && R(10) < 3) op = 650;
			// rango: el modo censo concentra la CPU en el anillo (ultimos 16 MB) y en <1 MB del espejo grande
			uint64_t a;
			if (mode == 1 || mode == 2) a = R(10) < 8 ? W.base + W.size - (16ull << 20u) + R(16ull << 20u) : W.base + R(1ull << 20u);
			else a = R(20) ? hot + R(hot_size) : W.base + R(W.size);
			a &= ~(PG - 1);
			const uint64_t s = PG * (1 + R(4));
			if (!W.In(a, s)) continue;
			const BufferId* idp = cache.m_page_table.Find(a >> 16);
			const BufferId* idq = cache.m_page_table.Find((a + s - 1) >> 16);
			const bool      covered = idp && idq && *idp == *idq;
			if (op < 250) { // CPU del juego escribe
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) if (Blocked(p)) { Fault(W.base + p * PG); DrainProtectionHelper(ProtectDrainReason::Fault); }
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) if (Blocked(p)) V("pagina sigue sin acceso tras el fallo", W.base + p * PG);
				Readback(a, s);
				BufSingle::NoteCpu(a, s);
				std::lock_guard l(W.m);
				for (uint64_t i = 0; i < s; i++) W.ram[a - W.base + i] = W.expect[a - W.base + i] = uint8_t(R(256));
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) { W.cpu_dirty[p] = 1; if (W.dropped[p]) V("escritura de CPU en RAM soltada", a); }
			} else if (op < 400) { // CPU del juego lee
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) if (Blocked(p)) { Fault(W.base + p * PG); DrainProtectionHelper(ProtectDrainReason::Fault); }
				Readback(a, s);
				CheckRam(a, s, "lectura de CPU: datos distintos");
			} else if (op < 480) { // emulador lee el respaldo (FindBacking / TryReadBacking)
				Touch(a, s, false);
				Readback(a, s);
				CheckRam(a, s, "lectura del emulador: datos distintos");
			} else if (op < 520) { // emulador escribe el respaldo (WriteBacking / InvalidateMemory)
				Touch(a, s, true);
				Readback(a, s);
				std::lock_guard l(W.m);
				for (uint64_t i = 0; i < s; i++) W.ram[a - W.base + i] = W.expect[a - W.base + i] = uint8_t(R(256));
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) W.cpu_dirty[p] = 1;
			} else if (op < 640 && covered) { // subida (sincronizar el bufer antes de un dispatch)
				Upload(*idp);
			} else if (op < 720 && covered && (mode == 0 || mode == 3)) { // dispatch escribe el bufer (graba en orden)
				Upload(*idp);
				auto& b = cache.m_slot_buffers[*idp];
				Cmd c; c.kind = 2; c.src = b.m_h; c.off = a - b.CpuAddress(); c.sz = s; c.seed = uint32_t(R(1 << 30));
				Rec().push_back(c);
				for (uint64_t i = 0; i < s; i++) W.expect[a - W.base + i] = uint8_t(c.seed + i * 7);
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) {
					if (!W.gpu_dirty[p]) { std::lock_guard l2(g_protect_m); AccessBit(p, true, "tracker gpu-escrita"); }
					W.gpu_dirty[p] = 1;
				}
				b.last_use_tick = g_current;
			} else if (op < 730 && mode == 0) { // descarga explicita (readback de un hilo del juego)
				Readback(a, s);
			} else if (op < 736) { // AMM / APR: marcar ocupado un rato
				const uint8_t why = uint8_t(1 + R(2));
				for (uint64_t p = W.P(a); p < W.P(a + s); p++) W.busy_amm[p] = R(2) ? why : 0;
				if (why == 2) { // APR escribe: InvalidateMemory + escritura de CPU
					Touch(a, s, true);
					Readback(a, s);
					for (uint64_t p = W.P(a); p < W.P(a + s); p++) if (Blocked(p)) { Fault(W.base + p * PG); DrainProtectionHelper(ProtectDrainReason::Fault); }
					std::lock_guard l(W.m);
					for (uint64_t i = 0; i < s; i++) W.ram[a - W.base + i] = W.expect[a - W.base + i] = uint8_t(R(256));
					for (uint64_t p = W.P(a); p < W.P(a + s); p++) W.cpu_dirty[p] = 1;
				}
			} else if (op < 739 && !live.empty()) { // borrar, unir o recolectar un bufer
				const size_t i  = R(live.size());
				BufferId     id = live[i];
				auto&        b  = cache.m_slot_buffers[id];
				const uint64_t cpu = b.CpuAddress(), sz = b.Size();
				Readback(cpu, sz); // lo escrito por la GPU baja antes (como el recolector)
				const uint64_t kind = R(3);
				if (kind == 2) {
					// union: un bufer nuevo del mismo rango copia la VRAM del viejo y el viejo se borra
					BufferId nid {cache.m_next_id++};
					cache.m_slot_buffers.m[nid.index] = std::make_unique<Buffer>(cpu, sz);
					Cmd c; c.kind = 3; c.src = b.m_h; c.dst = cache.m_slot_buffers[nid].m_h; c.region = {0, 0, sz};
					Rec().push_back(c);
					cache.DeleteBuffer(id);
					for (uint64_t p = cpu >> 16; p < (cpu + sz) >> 16; p++) cache.m_page_table.m[p] = nid;
					cache.m_buffers[cpu] = nid;
					live[i] = nid;
				} else {
					if (kind == 0) cache.DeleteBuffer(id); else cache.GcErase(id);
					for (uint64_t p = W.P(cpu); p < W.P(cpu + sz); p++) W.cpu_dirty[p] = 1; // sin seguimiento
					live[i] = cache.Create(cpu, sz); // otro bufer en el mismo sitio: sube desde la RAM
					Upload(live[i]);
				}
			} else if (op < 741) { // desmapeo (vuelta de borrado) sin cambiar el contenido
				cache.BufSingleRestoreRange(a, s, BufSingle::Kind::Delete);
				DrainProtectionHelper(ProtectDrainReason::Fault);
			}
		}
		{
			// tiempo de CPU del hilo (no de pared): en esta VM de 2 nucleos el trabajador y el SO le quitan el nucleo
			const uint64_t c0 = ThreadCpuUs();
			const uint64_t m0 = g_mock_us;
			cache.RunBufSingle();
			const uint64_t raw  = g_hook_us + (ThreadCpuUs() - c0);
			const uint64_t mock = (g_mock_us - m0) + g_hook_mock_acc;
			const uint64_t us   = raw > mock ? raw - mock : 0;
			g_raw_worst = std::max(g_raw_worst, raw);
			g_hook_mock = 0;
			g_hook_mock_acc = 0;
			g_frame_worst = std::max(g_frame_worst, us);
			g_frames_over1 += us > 1000;
			g_frames_over05 += us > 500;
			g_frame_us.push_back(us);
			g_hook_us = 0;
		}
		g_zmax = std::max<uint64_t>(g_zmax, cache.m_bs_zombies.size());
		g_live_bufs_max = std::max<uint64_t>(g_live_bufs_max, cache.m_slot_buffers.m.size());
		// envio y avance asincrono de la GPU (0-3 marcas de retraso)
		cache.m_scheduler.Submit();
		const uint64_t lag = R(4);
		if (g_current > 1 + lag) GpuRun(g_current - 1 - lag);
		if (R(4) == 0) DrainProtectionHelper(ProtectDrainReason::Submit); // el ayudante corre cuando quiere
		// dejar que el trabajador avance a veces (concurrencia real)
		if (R(3) == 0) std::this_thread::yield();
	}
	// el delegado para (el hilo de la GPU le atiende hasta que sale)
	g_stop = true;
	while (!g_delegate_done.load()) { ServeDelegate(); std::this_thread::sleep_for(std::chrono::microseconds(100)); }
	delegate.join();
	// final: todo vuelve; la RAM tiene que ser identica al valor logico
	cache.BufSingleRestoreRange(W.base, W.size, BufSingle::Kind::Other);
	cache.m_scheduler.Wait(g_current);
	for (int i = 0; i < 200 && (!cache.m_bs_checks.empty()); i++) { cache.RunBufSingle(); cache.m_scheduler.Wait(g_current); std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	cache.RunBufSingle();
	cache.BufSingleRestoreRange(W.base, W.size, BufSingle::Kind::Other);
	cache.m_scheduler.Wait(g_current);
	DrainProtectionHelper(ProtectDrainReason::Fault);
	Readback(W.base, W.size);
	CheckRam(W.base, W.size, "final: RAM distinta del valor logico");

	for (uint64_t p = 0; p < pages; p++) if (W.dropped[p]) { V("final: pagina soltada", W.base + p * PG); break; }
	for (int i = 0; i < 64; i++) { cache.RunBufSingle(); cache.m_scheduler.Wait(g_current); }
	if (!cache.m_bs_zombie_of.empty() || !cache.m_bs_zombies.empty()) V("final: bufer retirado sin liberar", cache.m_bs_zombie_of.size(), cache.m_bs_zombies.size());
	if (!cache.m_bs_restoring.empty()) V("final: vueltas sin terminar", cache.m_bs_restoring.size());
	std::sort(g_frame_us.begin(), g_frame_us.end());
	if (!g_frame_us.empty()) std::printf("hilo GPU por fotograma: p50 %.3f ms p99 %.3f ms p99.9 %.3f ms, >0,5 ms %llu, >1 ms %llu fotogramas\n", g_frame_us[g_frame_us.size()/2]/1000.0, g_frame_us[g_frame_us.size()*99/100]/1000.0, g_frame_us[g_frame_us.size()*999/1000]/1000.0, (unsigned long long)g_frames_over05, (unsigned long long)g_frames_over1);
	std::printf("peor bruto (con el falso dispositivo) %.2f ms | vueltas sincronas %llu (%.1f por minuto a 60 fps)\n", g_raw_worst / 1000.0,
	            (unsigned long long)g_sync_n, g_sync_n / (frames / 3600.0));
	std::printf("peor hilo GPU por fotograma (RunBufSingle + borrados/recolector) %.2f ms | peor vuelta por fallo %.2f ms | peor vuelta por subida %.2f ms\n",
	            g_frame_worst / 1000.0, g_fault_worst / 1000.0, g_sync_worst / 1000.0);
	std::printf("retirados a la vez (max) %llu, buferes vivos (max) %llu, entradas del dispositivo %zu\n", (unsigned long long)g_zmax, (unsigned long long)g_live_bufs_max, g_dev.size());
	std::printf("delegado: punteros limpios %llu, copias validadas %llu, rechazadas %llu, accesos directos %llu (peor espera %.2f ms)\n",
	            (unsigned long long)g_del_clean.load(), (unsigned long long)g_del_valid.load(), (unsigned long long)g_del_refused.load(),
	            (unsigned long long)g_del_direct.load(), g_wait_worst_us.load() / 1000.0);
	std::printf("semilla %llu modo %d: fotogramas %llu pasos %llu comandos validados %llu soltadas %llu paginas-devueltas %llu violaciones %llu\n",
	            (unsigned long long)seed, mode, (unsigned long long)frames, (unsigned long long)steps,
	            (unsigned long long)g_cmds_validated, (unsigned long long)g_discards.load(), (unsigned long long)g_backwrites.load(), (unsigned long long)g_viol.load());
	std::fflush(stdout);
	_exit(g_viol.load() ? 1 : 0);
}
