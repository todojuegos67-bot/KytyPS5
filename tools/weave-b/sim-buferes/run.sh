#!/bin/bash
# wolv-weave-b (2c): ObtainBufferNoCreate con el texto REAL (bufferCache.cpp: ObtainBufferNoCreate, RegisteredBuffer,
# FindBuffer, WeaveSlotInsert/Erase, el principio de ChangeRegister; memoryTracker.h: IsRegionModifiedNoCreate) sobre
# SlotVector, MultiLevelPageTable y weave.cpp (Hold/DrawScope) reales. Propiedades: (1) lo que da el worker = lo que la
# seleccion de ObtainBuffer de la base (pista o FindBuffer) da sin crear, con la region limpia (nada que subir);
# (2) 8 workers en DrawScope mientras el hilo GPU crea/registra/quita/borra buferes y el juego ensucia y libera memoria:
# ningun bufer leido de un hueco libre o de otra generacion (TSAN=1: 0 avisos). Uso: run.sh [ops]; BUGX=1..4.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-buf.XXXX)
B=$W/src/graphics/host_gpu/renderer/cache/bufferCache.cpp; M=$W/src/graphics/host_gpu/memoryTracker.h
body() { awk -v re="$1" '$0 ~ re {p=1} p&&!h{if ($0 ~ /\{$/) h=1; next} p{print} p&&/^\}$/{exit}' $2 | sed '$d'; }
nocreate=$(body '^std::pair<Buffer\\*, uint64_t> BufferCache::ObtainBufferNoCreate\\(' $B)
registered=$(body '^BufferId BufferCache::RegisteredBuffer\\(' $B)
findbuf=$(body '^BufferId BufferCache::FindBuffer\\(uint64_t vaddr, uint64_t size\\) \\{' $B)
ins=$(body '^BufferId BufferCache::WeaveSlotInsert\\(' $B); era=$(body '^void BufferCache::WeaveSlotErase\\(' $B)
reghold=$(grep -c 'const Weave::Hold weave_hold_; // wolv-weave-b (2c): la tabla de paginas' $B)
modnc=$(awk '/bool IsRegionModifiedNoCreate\(/{p=1} p{print} p&&/^\t\}$/{exit}' $M | sed '1d;$d')
hint=$(grep -c 'if (IsBufferInvalid(id) || !m_slot_buffers\[id\].IsInBounds(vaddr, size)) {' $B)
case "${BUGX:-0}" in
 1) nocreate=$(printf '%s\n' "$nocreate" | sed 's/if (m_memory_tracker.IsRegionModifiedNoCreate(vaddr, size, tracked)) {/if (false) {/') ;; # no mira si sube
 2) ins=$(printf '%s\n' "$ins" | grep -v 'const Weave::Hold hold;') ;;                                                                    # alta sin Hold (TSan)
 3) era=$(printf '%s\n' "$era" | grep -v 'const Weave::Hold hold;'); reghold=0 ;;                                                         # baja y registro sin Hold (TSan)
 4) nocreate=$(printf '%s\n' "$nocreate" | sed 's/if (buffer.lazy_resident) return fail/if (false) return fail/') ;;                    # no mira residencia
esac
[ -n "$nocreate" ] && [ -n "$registered" ] && [ -n "$findbuf" ] && [ -n "$ins" ] && [ -n "$era" ] && [ -n "$modnc" ] && [ "$hint" -ge 1 ] || { echo "no se pudo extraer el codigo real"; exit 1; }
mkdir -p $D/common; printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n' > $D/common/assert.h
printf '#pragma once\n#define KYTY_CLASS_NO_COPY(name) name(const name&) = delete; name& operator=(const name&) = delete\n' > $D/common/abi.h
{
cat <<C
#include "common/slotVector.h"
#include "graphics/host_gpu/renderer/cache/multiLevelPageTable.h"
#include "local/weave.h"
#include <bit>
#include <mutex>
#include <set>
using namespace Libs::Graphics;
using BufferId = Common::SlotId;
constexpr BufferId NULL_BUFFER_ID {0, 1};
constexpr uint64_t CACHING_PAGEBITS = 12;
struct GuestRange { uint64_t a, s; bool Valid() const { return s != 0 && a + s > a && a + s <= (uint64_t {1} << 44); } };
namespace TexOffload { inline std::atomic<uint64_t> g_lo {0}; inline bool Overlaps(uint64_t v, uint64_t s) { const auto lo = g_lo.load(); return lo != 0 && v < lo + 0x1000 && lo < v + s; } }
inline bool g_zone = false; inline bool ZoneCrossSnapshot() { return g_zone; }
struct Buffer {
	uint64_t addr = 0, size = 0; uint32_t gen = 0; bool is_deleted = false, lazy_resident = false, sparse = false, shared = false;
	Buffer(uint64_t a, uint64_t s, uint32_t g, bool l, bool sp, bool sh): addr(a), size(s), gen(g), lazy_resident(l), sparse(sp), shared(sh) {}
	bool IsInBounds(uint64_t v, uint64_t s) const { return v >= addr && v + s <= addr + size; }
	uint64_t Offset(uint64_t v) const { return v - addr; }
	bool IsShared() const { return shared; } bool IsSparse() const { return sparse; }
};
enum class DirtySource { Cpu, Gpu };
struct RegionManager { std::mutex lock; std::array<std::atomic<uint8_t>, 64> cpu {}, gpu {};
	template <DirtySource src> bool IsModified(uint64_t off, uint64_t bytes) { for (uint64_t p = off >> 12; p <= (off + bytes - 1) >> 12; ++p) if ((src == DirtySource::Cpu ? cpu : gpu)[p].load(std::memory_order_relaxed)) return true; return false; } };
constexpr uint64_t TRACKER_REGION_SIZE = uint64_t {1} << 18;
struct Tracker {
	std::array<std::atomic<RegionManager*>, 64> m_regions {};
	bool AllRegionsPresent(uint64_t v, uint64_t s) const { for (uint64_t i = v / TRACKER_REGION_SIZE; i <= (v + s - 1) / TRACKER_REGION_SIZE; ++i) if (i >= 64 || !m_regions[i].load(std::memory_order_acquire)) return false; return true; }
	template <bool create, class F> bool Iterate(uint64_t v, uint64_t s, F&& f) { uint64_t rem = s, i = v / TRACKER_REGION_SIZE, off = v % TRACKER_REGION_SIZE;
		while (rem) { const auto bytes = std::min(TRACKER_REGION_SIZE - off, rem); if (auto* m = m_regions[i].load(std::memory_order_acquire)) if (f(m, off, bytes)) return true; rem -= bytes; off = 0; ++i; } return false; }
	bool IsRegionModifiedNoCreate(uint64_t vaddr, uint64_t size, bool& tracked) {
$modnc
	}
};
struct Cache {
	using PageTable = MultiLevelPageTable<BufferId, CACHING_PAGEBITS, 44, 20>;
	Common::SlotVector<Buffer> m_slot_buffers; PageTable m_page_table; Tracker m_memory_tracker;
	enum class WeaveBufferMiss : uint8_t { None, Written, Texel, Offload, Invalid, Null, Zone, Absent, Untracked, Modified, Lazy, Sparse, Shared };
	bool IsBufferInvalid(BufferId id) const { const auto* b = m_slot_buffers.try_get(id); return b == nullptr || b->is_deleted; }
	uint32_t next_gen = 1; std::vector<BufferId> created;
	BufferId CreateBuffer(uint64_t, uint64_t) { created.push_back({}); return NULL_BUFFER_ID; }
	template <typename... Args> BufferId WeaveSlotInsert(Args&&... args) {
$ins
	}
	void WeaveSlotErase(BufferId id) {
$era
	}
	void ChangeRegister(BufferId id, bool insert) { // tabla de paginas: entradas con store release de 8 bytes (como (d))
		std::optional<Weave::Hold> hold; if ($reghold) hold.emplace();
		auto& b = m_slot_buffers[id];
		for (uint64_t p = b.addr >> CACHING_PAGEBITS; p <= (b.addr + b.size - 1) >> CACHING_PAGEBITS; ++p) {
			auto& e = m_page_table[p]; const BufferId v = insert ? id : BufferId {};
			__atomic_store_n(reinterpret_cast<uint64_t*>(&e), std::bit_cast<uint64_t>(v), __ATOMIC_RELEASE);
		}
	}
	BufferId RegisteredBuffer(uint64_t vaddr, uint64_t size) {
$(printf '%s\n' "$registered" | sed 's/PageTable::PageRange pages {};/PageTable::PageRange pages {};/')
	}
	BufferId FindBuffer(uint64_t vaddr, uint64_t size) {
$(printf '%s\n' "$findbuf" | sed 's/KYTY_PROFILER_FUNCTION();//')
	}
	// La seleccion de ObtainBuffer de la base (pista, si no FindBuffer), en un hilo, sin la zona.
	BufferId BaseSelect(uint64_t vaddr, uint64_t size, BufferId id) {
		if (IsBufferInvalid(id) || !m_slot_buffers[id].IsInBounds(vaddr, size)) id = FindBuffer(vaddr, size);
		return id;
	}
	std::pair<Buffer*, uint64_t> ObtainBufferNoCreate(uint64_t vaddr, uint64_t size, bool is_written, bool is_texel_buffer, BufferId id, WeaveBufferMiss& miss) {
$nocreate
	}
};
C
cat $S/sim.cpp
} > $D/sim.cpp
F="-std=c++20 -O2 -w -pthread -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen"; [ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $D/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim && $D/sim ${1:-2000000}
