#pragma once
// (ram-dueno) Who owns each big block of the "[ram-emu]" line. A cheap registry (base, size, label) filled where the
// emulator itself reserves or commits >= 1 MiB outside the guest (common/platform/sysWindowsVirtual.cpp: every
// Common::VirtualMemory path; the file reader's bounce buffer); "[ram-emu]" prints the label next to each of its
// "mayores". A block not in the registry was not reserved by the emulator's own VirtualAlloc calls: it is the NVIDIA
// driver / Vulkan loader / Streamline-DLSS or a C runtime large block, labeled "desconocido (driver?)".
// Cost: one spinlock and a linear slot search per reservation of >= 1 MiB (a few hundred in a whole session).
#include <atomic>
#include <cstdint>

namespace RamDueno {

constexpr uint64_t MinBytes = uint64_t {1} << 20u;
constexpr int      Slots    = 4096;

struct Entry {
	uint64_t    base;
	uint64_t    size;
	const char* label;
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
