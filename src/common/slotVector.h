#ifndef EMULATOR_SRC_COMMON_SLOTVECTOR_H_
#define EMULATOR_SRC_COMMON_SLOTVECTOR_H_

#include "common/assert.h"
#include "common/abi.h"

#include <atomic>
#include <compare>
#include <cstdlib>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace Common {

struct SlotId {
	static constexpr uint32_t INVALID_INDEX = std::numeric_limits<uint32_t>::max();

	constexpr SlotId() noexcept = default;
	constexpr SlotId(uint32_t value) noexcept: index(value), generation(1) {}
	constexpr SlotId(uint32_t value, uint32_t slot_generation) noexcept
	    : index(value), generation(slot_generation) {}

	[[nodiscard]] constexpr explicit operator bool() const noexcept { return index != INVALID_INDEX; }
	constexpr auto operator<=>(const SlotId&) const noexcept = default;

	uint32_t index = INVALID_INDEX;
	uint32_t generation = 0;
};

// KYTY_MT>=3 (docs/WOLV-MT-PLAN.md, tranche B1): deferred retirement of erased slots. A worker that
// may hold a pointer into a SlotVector pins the current epoch (Pin) while it does; an erased value
// is destroyed only once no pin from before its erasure is left (Reclaim, on the owner's next
// insert / erase / ForEach). With KYTY_MT below 3 every erase destroys at once, as always.
namespace SlotRetire {
inline constexpr uint32_t   kMaxPins = 64;
inline std::atomic<uint64_t> g_epoch {1};
inline std::atomic<uint64_t> g_pins[kMaxPins] {}; // the epoch each pinned thread entered with (0: none)
inline std::atomic<uint64_t> g_retired {0}, g_reclaimed {0}, g_pin_full {0};
[[nodiscard]] inline bool Deferred() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MT");
		return v != nullptr && v[0] >= '3' && v[0] <= '9';
	}();
	return on;
}
// The oldest epoch still pinned (UINT64_MAX: none).
[[nodiscard]] inline uint64_t OldestPin() noexcept {
	uint64_t oldest = UINT64_MAX;
	for (auto& pin: g_pins) {
		const auto e = pin.load(std::memory_order_acquire);
		if (e != 0 && e < oldest) oldest = e;
	}
	return oldest;
}
class Pin {
public:
	Pin() noexcept {
		const uint64_t e = g_epoch.load(std::memory_order_acquire);
		for (uint32_t i = 0; i < kMaxPins; i++) {
			uint64_t expected = 0;
			if (g_pins[i].compare_exchange_strong(expected, e, std::memory_order_acq_rel)) {
				m_slot = i;
				return;
			}
		}
		g_pin_full.fetch_add(1, std::memory_order_relaxed); // (EXIT below: never run unprotected)
		EXIT("SlotRetire: more than 64 pinned threads\n");
	}
	~Pin() { g_pins[m_slot].store(0, std::memory_order_release); }
	KYTY_CLASS_NO_COPY(Pin);

private:
	uint32_t m_slot = 0;
};
} // namespace SlotRetire

// Stable-address slot storage for cache resources that are intentionally non-movable.
// KYTY_MT tranche B1: fixed table of fixed-size chunks (never moved or reallocated), with an atomic
// generation and liveness per slot, so another thread may look a slot up (is_allocated, try_get,
// operator[]) while the owner inserts. Indices, generations, the free-list order and ForEach order
// are those of the deque it replaces. Mutation (insert, erase, ForEach) stays the owner's.
template <typename T>
class SlotVector {
public:
	SlotVector() = default;
	~SlotVector() {
		for (auto& retired: m_retired) {
			Destroy(retired.index);
		}
		for (uint32_t c = 0; c < kMaxChunks; c++) {
			delete m_chunks[c].load(std::memory_order_relaxed);
		}
	}
	KYTY_CLASS_NO_COPY(SlotVector);

	[[nodiscard]] T& operator[](SlotId id) noexcept {
		EXIT_IF(!is_allocated(id));
		return *SlotAt(id.index).value;
	}

	[[nodiscard]] const T& operator[](SlotId id) const noexcept {
		EXIT_IF(!is_allocated(id));
		return *SlotAt(id.index).value;
	}

	[[nodiscard]] T* try_get(SlotId id) noexcept {
		return is_allocated(id) ? &*SlotAt(id.index).value : nullptr;
	}

	[[nodiscard]] const T* try_get(SlotId id) const noexcept {
		return is_allocated(id) ? &*SlotAt(id.index).value : nullptr;
	}

	[[nodiscard]] bool is_allocated(SlotId id) const noexcept {
		if (!id || id.index >= m_count.load(std::memory_order_acquire)) {
			return false;
		}
		const auto& slot = SlotAt(id.index);
		return slot.generation.load(std::memory_order_acquire) == id.generation &&
		       slot.alive.load(std::memory_order_acquire);
	}

	template <typename... Args>
	[[nodiscard]] SlotId insert(Args&&... args) {
		Reclaim();
		uint32_t index = 0;
		if (m_free_list.empty()) {
			index = m_count.load(std::memory_order_relaxed);
			const uint32_t c = index >> kChunkBits;
			EXIT_IF(c >= kMaxChunks);
			if (m_chunks[c].load(std::memory_order_relaxed) == nullptr) {
				m_chunks[c].store(new Chunk, std::memory_order_release);
			}
			SlotAt(index).value.emplace(std::forward<Args>(args)...);
			SlotAt(index).alive.store(true, std::memory_order_release);
			m_count.store(index + 1, std::memory_order_release);
		} else {
			index = m_free_list.back();
			m_free_list.pop_back();
			auto& slot = SlotAt(index);
			EXIT_IF(slot.value.has_value());
			slot.value.emplace(std::forward<Args>(args)...);
			slot.alive.store(true, std::memory_order_release);
		}
		++m_size;
		return SlotId {index, SlotAt(index).generation.load(std::memory_order_relaxed)};
	}

	void erase(SlotId id) noexcept {
		EXIT_IF(!is_allocated(id));
		auto& slot = SlotAt(id.index);
		slot.alive.store(false, std::memory_order_release);
		uint32_t generation = slot.generation.load(std::memory_order_relaxed) + 1;
		if (generation == 0) {
			generation = 1;
		}
		slot.generation.store(generation, std::memory_order_release);
		--m_size;
		if (SlotRetire::Deferred()) {
			// Destroyed (and the index reused) once no thread pinned before now is left.
			m_retired.push_back({id.index, SlotRetire::g_epoch.fetch_add(1, std::memory_order_acq_rel)});
			SlotRetire::g_retired.fetch_add(1, std::memory_order_relaxed);
			Reclaim();
			return;
		}
		slot.value.reset();
		m_free_list.push_back(id.index);
	}

	[[nodiscard]] size_t size() const noexcept { return m_size; }
	[[nodiscard]] size_t capacity() const noexcept { return m_count.load(std::memory_order_acquire); }

	template <typename F>
	void ForEach(F&& fn) {
		Reclaim();
		const uint32_t count = m_count.load(std::memory_order_acquire);
		for (uint32_t index = 0; index < count; ++index) {
			auto& slot = SlotAt(index);
			if (slot.alive.load(std::memory_order_acquire)) {
				fn(SlotId {index, slot.generation.load(std::memory_order_relaxed)}, *slot.value);
			}
		}
	}

	template <typename F>
	void ForEach(F&& fn) const {
		const uint32_t count = m_count.load(std::memory_order_acquire);
		for (uint32_t index = 0; index < count; ++index) {
			const auto& slot = SlotAt(index);
			if (slot.alive.load(std::memory_order_acquire)) {
				fn(SlotId {index, slot.generation.load(std::memory_order_relaxed)}, *slot.value);
			}
		}
	}

	// Destroys the retired values no pin can still reach (owner thread).
	void Reclaim() noexcept {
		if (m_retired.empty()) {
			return;
		}
		const uint64_t oldest = SlotRetire::OldestPin();
		size_t         kept   = 0;
		for (size_t i = 0; i < m_retired.size(); i++) {
			if (m_retired[i].epoch < oldest) {
				Destroy(m_retired[i].index);
				m_free_list.push_back(m_retired[i].index);
				SlotRetire::g_reclaimed.fetch_add(1, std::memory_order_relaxed);
			} else {
				m_retired[kept++] = m_retired[i];
			}
		}
		m_retired.resize(kept);
	}

private:
	static constexpr uint32_t kChunkBits = 8; // 256 slots a chunk
	static constexpr uint32_t kChunkSize = 1u << kChunkBits;
	static constexpr uint32_t kMaxChunks = 1u << 14u; // 4M slots
	struct Slot {
		std::optional<T>      value;
		std::atomic<uint32_t> generation {1};
		std::atomic<bool>     alive {false};
	};
	struct Chunk {
		Slot slots[kChunkSize];
	};
	struct Retired {
		uint32_t index = 0;
		uint64_t epoch = 0;
	};
	[[nodiscard]] Slot& SlotAt(uint32_t index) noexcept {
		return m_chunks[index >> kChunkBits].load(std::memory_order_acquire)->slots[index & (kChunkSize - 1)];
	}
	[[nodiscard]] const Slot& SlotAt(uint32_t index) const noexcept {
		return m_chunks[index >> kChunkBits].load(std::memory_order_acquire)->slots[index & (kChunkSize - 1)];
	}
	void Destroy(uint32_t index) noexcept { SlotAt(index).value.reset(); }

	std::atomic<Chunk*>   m_chunks[kMaxChunks] {};
	std::atomic<uint32_t> m_count {0}; // slots ever used (the deque's size)
	std::vector<uint32_t> m_free_list;
	std::vector<Retired>  m_retired;
	size_t                m_size = 0;
};

} // namespace Common

template <>
struct std::hash<Common::SlotId> {
	[[nodiscard]] size_t operator()(Common::SlotId id) const noexcept {
		return std::hash<uint64_t> {}((static_cast<uint64_t>(id.generation) << 32u) | id.index);
	}
};

#endif // EMULATOR_SRC_COMMON_SLOTVECTOR_H_
