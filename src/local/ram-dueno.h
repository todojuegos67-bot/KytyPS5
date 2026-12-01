#pragma once
// (ram-dueno) Who owns each big block of the "[ram-emu]" line. A cheap registry (base, size, label) filled where the
// emulator itself reserves or commits >= 1 MiB outside the guest (common/platform/sysWindowsVirtual.cpp: every
// Common::VirtualMemory path; the file reader's bounce buffer); "[ram-emu]" prints the label next to each of its
// "mayores". A block not in the registry was not reserved by the emulator's own VirtualAlloc calls: it is the NVIDIA
// driver / Vulkan loader / Streamline-DLSS or a C runtime large block, labeled "desconocido (driver?)".
// Cost: one spinlock and a linear slot search per reservation of >= 1 MiB (a few hundred in a whole session).
#include <atomic>
#include <cstdlib>
#include <vector>
#include <cstdint>

namespace RamDueno {

constexpr uint64_t MinBytes = uint64_t {1} << 20u;
constexpr int      Slots    = 4096;

struct Entry {
	uint64_t    base;
	uint64_t    size;
	const char* label;
	uint64_t    caller = 0; // (ram-diag) C++ new >= 1 MiB: the caller's return address (label nullptr)
};

// (ram-dueno3) Label of a mapped range of video memory (ReBAR): "[ram-emu]" leaves it out of the emulator's RAM.
inline constexpr const char* RebarLabel = "vram:anillo en VRAM (ReBAR, no es RAM)";
inline bool IsVram(const char* label) { return label != nullptr && label[0] == 'v' && label[1] == 'r' && label[2] == 'a' && label[3] == 'm' && label[4] == ':'; }

inline Entry* Table() {
	static Entry t[Slots] {};
	return t;
}
inline std::atomic_flag& Lock() {
	static std::atomic_flag f = ATOMIC_FLAG_INIT;
	return f;
}

inline void Add(uint64_t base, uint64_t size, const char* label) {
	if (base == 0 || size < MinBytes) return;
	while (Lock().test_and_set(std::memory_order_acquire)) {
	}
	Entry* t    = Table();
	int    free = -1;
	for (int i = 0; i < Slots; i++) {
		if (t[i].base == base) {
			free = i;
			break;
		}
		if (free < 0 && t[i].base == 0) free = i;
	}
	if (free >= 0) t[free] = {base, size, label};
	Lock().clear(std::memory_order_release);
}

inline void Remove(uint64_t base) {
	if (base == 0) return;
	while (Lock().test_and_set(std::memory_order_acquire)) {
	}
	Entry* t = Table();
	for (int i = 0; i < Slots; i++)
		if (t[i].base == base) {
			t[i] = {0, 0, nullptr};
			break;
		}
	Lock().clear(std::memory_order_release);
}

// Label of the block that contains 'address' (the allocation base the "[ram-emu]" walk finds), or nullptr.
inline const char* Find(uint64_t address) {
	const char* label = nullptr;
	while (Lock().test_and_set(std::memory_order_acquire)) {
	}
	const Entry* t = Table();
	for (int i = 0; i < Slots; i++)
		if (t[i].base != 0 && address >= t[i].base && address < t[i].base + t[i].size) {
			label = t[i].label;
			break;
		}
	Lock().clear(std::memory_order_release);
	return label;
}

// (ram-diag) KYTY_RAM_DIAG=1: the whole RAM diagnosis ([ram-emu] line, owners, 1-64 MiB by owner, C++ new >= 1 MiB by
// caller). Off: nothing of it runs (the line, its walk and the new hook cost nothing). KYTY_RAM_EMU=1 still gives the line.
// (ram-diag fix, log 20261201-091611: no line) Not cached: operator new asked first, during static initialization,
// before ds-main puts the settings' extra= into the environment, and the cached "off" stuck. Read when asked (only at
// [ram-emu]'s start).
inline bool Diag() {
	const char* v = std::getenv("KYTY_RAM_DIAG");
	return v != nullptr && v[0] == '1';
}

// (ram-diag) C++ new >= 1 MiB (operator new, local-platform.cpp) with its caller: a lock-free ring (one atomic add and
// three stores on the allocating thread, the render thread included; no lock, no search). Deletes are not followed: a
// released block's range holds no allocation any more, so the walk finds nothing there (a reused base is overwritten).
constexpr int NewSlots = 8192;
struct NewEntry {
	std::atomic<uint64_t> base {0}, size {0}, caller {0};
};
inline NewEntry* NewTable() {
	static NewEntry t[NewSlots];
	return t;
}
inline std::atomic<uint32_t>& NewNext() {
	static std::atomic<uint32_t> n {0};
	return n;
}
inline void AddNew(uint64_t base, uint64_t size, uint64_t caller) {
	NewEntry& e = NewTable()[NewNext().fetch_add(1, std::memory_order_relaxed) % NewSlots];
	e.base.store(0, std::memory_order_relaxed);
	e.size.store(size, std::memory_order_relaxed);
	e.caller.store(caller, std::memory_order_relaxed);
	e.base.store(base, std::memory_order_release);
}

// (ram-diag) A copy of both tables, taken once per [ram-emu] line (the spinlock held only for the copy; the searches
// run on the copy, so an allocating thread never waits for the walk).
struct Snapshot {
	std::vector<Entry> e;
	void               Take() {
		e.clear();
		while (Lock().test_and_set(std::memory_order_acquire)) {
		}
		const Entry* t = Table();
		for (int i = 0; i < Slots; i++)
			if (t[i].base != 0) e.push_back(t[i]);
		Lock().clear(std::memory_order_release);
		const NewEntry* n = NewTable();
		for (int i = 0; i < NewSlots; i++) {
			const uint64_t b = n[i].base.load(std::memory_order_acquire);
			if (b != 0) e.push_back({b, n[i].size.load(std::memory_order_relaxed), nullptr, n[i].caller.load(std::memory_order_relaxed)});
		}
	}
	// Owner of [base, base + size): the entry with most bytes inside it (newest C++ new wins a tie); nullptr if none.
	const Entry* Find(uint64_t base, uint64_t size) const {
		const Entry* best  = nullptr;
		uint64_t     bytes = 0;
		for (const auto& x: e) {
			const uint64_t b = x.base > base ? x.base : base;
			const uint64_t f = x.base + x.size < base + size ? x.base + x.size : base + size;
			if (f > b && f - b >= bytes) bytes = f - b, best = &x;
		}
		return best;
	}
};

// (ram-dueno2) Any registered block inside [base, base + size): the driver maps host-visible Vulkan memory at an
// address inside its own allocation, not always at its base. Prefers the one with most bytes.
inline const char* FindRange(uint64_t base, uint64_t size) {
	const char* label = nullptr;
	uint64_t    best  = 0;
	while (Lock().test_and_set(std::memory_order_acquire)) {
	}
	const Entry* t = Table();
	for (int i = 0; i < Slots; i++) {
		if (t[i].base == 0) continue;
		const uint64_t b = t[i].base > base ? t[i].base : base;
		const uint64_t e = t[i].base + t[i].size < base + size ? t[i].base + t[i].size : base + size;
		if (e > b && e - b > best) best = e - b, label = t[i].label;
	}
	Lock().clear(std::memory_order_release);
	return label;
}

// (ram-dueno2) Owner of the Vulkan memory this thread allocates next (Buffer::Buffer, CreateImage): vma.cpp's
// vkAllocateMemory hook keeps it with the VkDeviceMemory, and its vkMapMemory hook registers the mapped range of a
// non-device-local memory with it. Static strings only.
inline thread_local const char* t_vk_label = nullptr;
struct VkLabel {
	const char* prev;
	explicit VkLabel(const char* l): prev(t_vk_label) { t_vk_label = l; }
	~VkLabel() { t_vk_label = prev; }
	VkLabel(const VkLabel&)            = delete;
	VkLabel& operator=(const VkLabel&) = delete;
};

} // namespace RamDueno
