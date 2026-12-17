// Internal memory address-space helpers included by memory.cpp.
// Kept in the same translation unit because they depend on memory.cpp-local helpers.

static constexpr uint64_t HOST_SYSTEM_MANAGED_MIN  = 0x0000040000ull;
static constexpr uint64_t HOST_SYSTEM_MANAGED_MAX  = 0x07ffffbfffull;
#if defined(__APPLE__) && (defined(__x86_64__) || defined(_M_X64))
static constexpr uint64_t HOST_SYSTEM_RESERVED_MAX = 0x0fbfffffffull;
static constexpr uint64_t HOST_USER_MIN            = 0x7000000000ull;
#else
static constexpr uint64_t HOST_SYSTEM_RESERVED_MAX = 0x0fffffffffull;
static constexpr uint64_t HOST_USER_MIN            = 0x1000000000ull;
#endif
static constexpr uint64_t HOST_USER_MAX = 0xfbffffffffull;

static bool GuestFreeRangeContains(uint64_t base, uint64_t range_size, uint64_t candidate,
                                   uint64_t size) {
	if (UINT64_MAX - base < range_size || candidate < base) {
		return false;
	}
	const auto range_end = base + range_size;
	return candidate <= range_end && size <= range_end - candidate;
}

// Guest ranges whose view was mapped again with the view's own access while their data stayed:
// the neighbours of a partly unmapped view (a Windows view cannot be split, so the whole view is
// unmapped and its remaining parts mapped again) and views an unmap rolled back. The page
// tracker's protection of their pages went with the old view; it is applied again once the
// address-space lock is released (GuestAddressSpace::UnmapBacking), since the tracker protects
// through that lock. From Jetsku d0111331.
thread_local std::vector<std::pair<uint64_t, uint64_t>> g_remapped_views;

static void ResyncRemappedViews() {
	if (g_remapped_views.empty()) {
		return;
	}
	const auto begin = CostNowNs();
	for (const auto& [vaddr, size]: std::exchange(g_remapped_views, {})) {
		ResyncGpuRangeProtection(vaddr, size);
	}
	t_resync_ns += CostNowNs() - begin;
}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
static bool CoalescePlaceholders(uint64_t vaddr, uint64_t size) {
	return size != 0 && VirtualFree(reinterpret_cast<void*>(vaddr), size,
	                                MEM_RELEASE | MEM_COALESCE_PLACEHOLDERS) != 0;
}
#endif

// KYTY_NATIVE_MEMORY=1 (Windows; OFF by default; ported from Demon's Souls' tj/tirones-gpu): a guest
// mapping of direct/flexible memory of at least KYTY_NATIVE_MEMORY_MIN_MB (default 256: the game's big
// heap) is private memory at its guest address (VirtualAlloc2 over the placeholder, MEM_WRITE_WATCH)
// instead of a view of the page-file section. The page tracker then leaves its CPU-clean pages
// writable (no read-only protection, no write fault, no VirtualProtect) and reads what the game wrote
// with GetWriteWatch + reset at each GPU submission slice (PageManager::SweepNativeWrites). Pages the
// GPU wrote keep their no-access protection and fault as before. The emulator's backing accessors
// reach such a mapping at its guest address (NativeMem::GuardedTransfer opens protected pages for the
// copy); the bytes go back to the section when the mapping goes (alias, unmap).
// KYTY_NATIVE_MEMORY_VERIFY=1: the read-only protection stays (the faults decide, as without native
// memory) and each sweep checks that the write watch saw every page a write fault saw ([native-memory]
// "missed" must stay 0). KYTY_NATIVE_MEMORY_STATS=1 (without native memory): the same [native-memory]
// line, for the comparison (faults/s, VirtualProtect ms/s).
namespace NativeMem {
static bool EnvOn(const char* name) {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] == '1';
}
[[maybe_unused]] static bool Requested() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	static const bool on = [] {
		const bool r = EnvOn("KYTY_NATIVE_MEMORY");
		if (r) {
			std::printf("[native-memory] KYTY_NATIVE_MEMORY=1: big guest mappings are private + MEM_WRITE_WATCH%s\n",
			            EnvOn("KYTY_NATIVE_MEMORY_VERIFY") ? " (VERIFY: protection kept, write watch audited)" : "");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
#else
	return false;
#endif
}
[[maybe_unused]] static bool Verify() {
	static const bool on = Requested() && EnvOn("KYTY_NATIVE_MEMORY_VERIFY");
	return on;
}
[[maybe_unused]] static bool Stats() {
	static const bool on = Requested() || EnvOn("KYTY_NATIVE_MEMORY_STATS");
	return on;
}
// KYTY_NATIVE_MEMORY_RANGE=<hex begin>-<hex end> (default 1210000000-12df000000, the [large-mirror]
// heap the game writes every frame): only mappings inside it go native; other big mappings stay views
// (their pages were swept for nothing: 7 maps, 8 GB, 976 ms/s of GetWriteWatch in nativa-4fps).
[[maybe_unused]] static bool InHotRange(uint64_t vaddr, uint64_t size) {
	static const std::pair<uint64_t, uint64_t> range = [] {
		std::pair<uint64_t, uint64_t> r {0x1210000000ull, 0x12df000000ull};
		if (const char* s = std::getenv("KYTY_NATIVE_MEMORY_RANGE"); s != nullptr) {
			char* end = nullptr;
			r.first   = std::strtoull(s, &end, 16);
			r.second  = (end != nullptr && *end == '-') ? std::strtoull(end + 1, nullptr, 16) : UINT64_MAX;
		}
		return r;
	}();
	return vaddr >= range.first && vaddr + size <= range.second;
}
[[maybe_unused]] static uint64_t MinBytes() {
	static const uint64_t bytes = [] {
		const char* s  = std::getenv("KYTY_NATIVE_MEMORY_MIN_MB");
		uint64_t    mb = s != nullptr ? std::strtoull(s, nullptr, 10) : 256u;
		return (mb == 0 ? 1u : mb) << 20u;
	}();
	return bytes;
}

struct Counters {
	std::atomic<uint64_t> protect_calls {0}, protect_ns {0};
	std::atomic<uint64_t> watch_calls {0}, watch_ns {0}, watch_pages {0};
	std::atomic<uint64_t> maps {0}, map_bytes {0}, fallbacks {0}, unmaps {0}, demotes {0}, copy_ns {0};
	std::atomic<uint64_t> guarded {0}, guarded_opened {0};
};
static Counters g_counters;

// The native mappings (guest address -> size), each one allocation.
static std::shared_mutex                g_ranges_mutex;
static std::map<uint64_t, uint64_t>     g_ranges;
[[maybe_unused]] static void AddRange(uint64_t vaddr, uint64_t size) {
	std::unique_lock lock(g_ranges_mutex);
	g_ranges[vaddr] = size;
}
[[maybe_unused]] static void RemoveRange(uint64_t vaddr) {
	std::unique_lock lock(g_ranges_mutex);
	g_ranges.erase(vaddr);
}

// Protection changes of guest memory take it shared; a guarded copy (and a native mapping's teardown)
// alone, so no protection changes under a copy that opened pages. Re-entry on the same thread (a
// fault inside a copy) does not take it again.
static std::shared_mutex& Gate() {
	static std::shared_mutex gate;
	return gate;
}
thread_local int t_gate_depth = 0;
struct ProtectGate {
	bool taken;
	ProtectGate(): taken(Requested() && t_gate_depth == 0) {
		if (taken) Gate().lock_shared();
	}
	~ProtectGate() {
		if (taken) Gate().unlock_shared();
	}
	ProtectGate(const ProtectGate&)            = delete;
	ProtectGate& operator=(const ProtectGate&) = delete;
};
struct ExclusiveGate {
	bool taken;
	ExclusiveGate(): taken(t_gate_depth == 0) {
		if (taken) Gate().lock();
		t_gate_depth++;
	}
	~ExclusiveGate() {
		t_gate_depth--;
		if (taken) Gate().unlock();
	}
	ExclusiveGate(const ExclusiveGate&)            = delete;
	ExclusiveGate& operator=(const ExclusiveGate&) = delete;
};

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
// `copy()` reads (write = false) or writes [p, p + size) of a native mapping. Pages the trackers
// protected are opened for the copy and get their protection back; written ones get their write
// watch reset (the game could not write them: the bit is the emulator's own write, which must not
// come back as a CPU write). Returns false (nothing copied) when the range is not committed any more
// (the mapping went meanwhile): the caller uses the section.
template <typename F>
static bool GuardedTransfer(uint8_t* p, uint64_t size, bool write, F&& copy) {
	struct Run {
		uint8_t* base;
		SIZE_T   size;
		DWORD    protect;
	};
	thread_local std::vector<Run> runs;
	runs.clear();
	ExclusiveGate gate;
	g_counters.guarded.fetch_add(1, std::memory_order_relaxed);
	const auto  page  = [](uint64_t a) { return a & ~uint64_t {0xfff}; };
	uint8_t*    begin = reinterpret_cast<uint8_t*>(page(reinterpret_cast<uint64_t>(p)));
	uint8_t*    end   = reinterpret_cast<uint8_t*>(page(reinterpret_cast<uint64_t>(p) + size + 0xfffu));
	for (uint8_t* cur = begin; cur < end;) {
		MEMORY_BASIC_INFORMATION mbi {};
		if (VirtualQuery(cur, &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_COMMIT) {
			return false;
		}
		uint8_t*    run_end = std::min(end, static_cast<uint8_t*>(mbi.BaseAddress) + mbi.RegionSize);
		const DWORD prot    = mbi.Protect & 0xffu;
		const bool  ok      = write ? (prot == PAGE_READWRITE || prot == PAGE_EXECUTE_READWRITE)
		                            : (prot != PAGE_NOACCESS && prot != PAGE_EXECUTE && prot != 0);
		if (!ok) {
			runs.push_back({cur, static_cast<SIZE_T>(run_end - cur), mbi.Protect});
		}
		cur = run_end;
	}
	for (const auto& run: runs) {
		DWORD old = 0;
		EXIT_IF(VirtualProtect(run.base, run.size, PAGE_READWRITE, &old) == 0);
	}
	if (!runs.empty()) {
		g_counters.guarded_opened.fetch_add(1, std::memory_order_relaxed);
	}
	copy();
	for (const auto& run: runs) {
		// Only pages the game could not even read (GPU-written, no-access): a read-only page is a CPU-
		// clean one the protection-based tracker watches (VERIFY, partial regions), whose write must
		// still count as written (the faults' audit missed those resets).
		if (write && (run.protect & 0xffu) == PAGE_NOACCESS) {
			(void)ResetWriteWatch(run.base, run.size);
		}
		DWORD old = 0;
		EXIT_IF(VirtualProtect(run.base, run.size, run.protect, &old) == 0);
	}
	return true;
}
#endif
} // namespace NativeMem

class GuestBackingStore {
public:
	enum class FailureReason {
		None,
		BackingUnavailable,
		PhysicalRangeOutOfBounds,
		FixedMapViewFailed,
		PlaceholderMapFailed,
		ProtectFailed,
		WrongHostAddress,
		AddressRangeUnavailable,
	};

	explicit GuestBackingStore(uint64_t size): m_size(size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		// SEC_COMMIT charged all of guest direct memory (13.5 GB) to the system commit limit at
		// boot, before the game had mapped any of it (ISSUES #21: with a small page file the
		// emulator could not start, or ran out of commit later). The section is reserved
		// instead, and each range is committed when the guest first maps it (EnsureCommitted);
		// a page committed through the alias below is committed in every view of the section.
		// KYTY_LAZY_COMMIT=0 commits everything up front as before.
		m_lazy_commit = [] {
			const char* value = std::getenv("KYTY_LAZY_COMMIT");
			return value == nullptr || value[0] != '0';
		}();
		m_committed.assign((m_size + CommitGranule * 64u - 1u) / (CommitGranule * 64u), 0u);
		m_handle = CreateFileMappingA(
		    INVALID_HANDLE_VALUE, nullptr,
		    PAGE_EXECUTE_READWRITE | (m_lazy_commit ? SEC_RESERVE : SEC_COMMIT),
		    static_cast<DWORD>(m_size >> 32u), static_cast<DWORD>(m_size & 0xffffffffu), nullptr);
		if (m_handle == nullptr) {
			LOGF_COLOR(Log::Color::Red,
			           "\t direct-memory backing: CreateFileMapping failed: 0x%08" PRIx32 "\n",
			           static_cast<uint32_t>(GetLastError()));
			return;
		}
		m_backing_base = static_cast<uint8_t*>(
		    MapViewOfFile(m_handle, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, m_size));
		if (m_backing_base == nullptr) {
			LOGF_COLOR(Log::Color::Red,
			           "\t direct-memory backing: writable alias failed: 0x%08" PRIx32 "\n",
			           static_cast<uint32_t>(GetLastError()));
			CloseHandle(m_handle);
			m_handle = nullptr;
		}
		StartCommitAhead();
#elif KYTY_PLATFORM == KYTY_PLATFORM_LINUX
#if defined(__APPLE__)
		{
			char shm_name[64];
			snprintf(shm_name, sizeof(shm_name), "/kyty-dm-%d-%llx", static_cast<int>(getpid()),
			         static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(this)));
			m_fd = shm_open(shm_name, O_RDWR | O_CREAT | O_EXCL, 0600);
			if (m_fd >= 0) {
				shm_unlink(shm_name);
			}
		}
#else
		m_fd = static_cast<int>(syscall(SYS_memfd_create, "KytyDirectMemory", 0));
#endif
		if (m_fd < 0) {
			LOGF_COLOR(Log::Color::Red, "\t direct-memory backing: shared fd creation failed: %d\n",
			           errno);
			return;
		}
		if (ftruncate(m_fd, static_cast<off_t>(m_size)) != 0) {
			LOGF_COLOR(Log::Color::Red, "\t direct-memory backing: ftruncate failed: %d\n", errno);
			close(m_fd);
			m_fd = -1;
			return;
		}
		auto* backing = mmap(nullptr, m_size, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, 0);
		if (backing == MAP_FAILED) {
			LOGF_COLOR(Log::Color::Red, "\t direct-memory backing: writable alias failed: %d\n",
			           errno);
			close(m_fd);
			m_fd = -1;
			return;
		}
		m_backing_base = static_cast<uint8_t*>(backing);
#endif
	}

	~GuestBackingStore() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		m_commit_ahead_stop.store(true);
		if (m_commit_ahead.joinable()) {
			m_commit_ahead.join();
		}
		for (const auto& [_, entry]: m_maps) {
			if (entry.placed) {
				(void)Graphics::RingNative::UnmapPlaced(entry.vaddr, entry.size, nullptr);
			} else if (entry.native) {
				VirtualFree(reinterpret_cast<void*>(entry.vaddr), entry.size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER);
			} else {
				UnmapViewPreservePlaceholder(reinterpret_cast<void*>(entry.vaddr), entry.size);
			}
		}
		m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
		m_maps.clear();
		if (m_backing_base != nullptr) {
			UnmapViewOfFile(m_backing_base);
		}
		if (m_handle != nullptr) {
			CloseHandle(m_handle);
		}
#elif KYTY_PLATFORM == KYTY_PLATFORM_LINUX
		for (const auto& [_, entry]: m_maps) {
			EXIT_IF(
			    !UnmapViewPreservePlaceholder(reinterpret_cast<void*>(entry.vaddr), entry.size));
		}
		m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
		m_maps.clear();
		if (m_backing_base != nullptr) {
			munmap(m_backing_base, m_size);
		}
		if (m_fd >= 0) {
			close(m_fd);
		}
#endif
	}

	KYTY_CLASS_NO_COPY(GuestBackingStore);

	static const char* GetFailureReasonName(FailureReason reason) {
		switch (reason) {
			case FailureReason::None: return "n/a";
			case FailureReason::BackingUnavailable: return "backing-unavailable";
			case FailureReason::PhysicalRangeOutOfBounds: return "physical-range-out-of-bounds";
			case FailureReason::FixedMapViewFailed: return "fixed-map-view-failed";
			case FailureReason::PlaceholderMapFailed: return "placeholder-map-failed";
			case FailureReason::ProtectFailed: return "protect-failed";
			case FailureReason::WrongHostAddress: return "wrong-host-address";
			case FailureReason::AddressRangeUnavailable: return "address-range-unavailable";
			default: return "unknown";
		}
	}

	[[nodiscard]] bool IsAvailable() const {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		return m_handle != nullptr && m_backing_base != nullptr;
#elif KYTY_PLATFORM == KYTY_PLATFORM_LINUX
		return m_fd >= 0 && m_backing_base != nullptr;
#else
		return false;
#endif
	}

	[[nodiscard]] uint64_t GetBackingBase() const {
		return reinterpret_cast<uint64_t>(m_backing_base);
	}

	[[nodiscard]] uint64_t GetBackingSize() const { return m_size; }
	// [ram-census]: backing pages committed so far (system commit; not in the process's private bytes).
	[[nodiscard]] uint64_t CommittedBytes() {
		std::lock_guard lock(m_commit_mutex);
		return m_lazy_commit ? m_committed_bytes : m_size;
	}

	bool ZeroRange(uint64_t backing_offset, uint64_t size) {
		if (!IsAvailable() || !RangeOk(backing_offset, size)) {
			return false;
		}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		// (KYTY_NATIVE_MEMORY) The bytes of a native mapping live at its guest address.
		if (m_native_count.load(std::memory_order_acquire) != 0) {
			std::vector<std::pair<uint64_t, uint64_t>> native;
			{
				DiagLockGuard lock(m_mutex, __func__);
				for (const auto& [_, e]: m_maps) {
					if (!e.native) continue;
					const auto b = std::max(backing_offset, e.backing_offset);
					const auto t = std::min(backing_offset + size, e.backing_offset + e.size);
					if (b < t) native.emplace_back(e.vaddr + (b - e.backing_offset), t - b);
				}
			}
			for (const auto& [va, bytes]: native) {
				auto* p = reinterpret_cast<uint8_t*>(va);
				(void)NativeMem::GuardedTransfer(p, bytes, true, [&] { std::memset(p, 0, bytes); });
			}
		}
#endif
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (m_lazy_commit) {
			// Pages not committed yet are zero when they are; touching them would fault.
			std::lock_guard lock(m_commit_mutex);
			const auto      end = backing_offset + size;
			for (auto offset = backing_offset; offset < end;) {
				const auto granule_end =
				    std::min(end, (offset / CommitGranule + 1u) * CommitGranule);
				if (IsCommittedUnlocked(offset / CommitGranule)) {
					std::memset(m_backing_base + offset, 0, granule_end - offset);
				}
				offset = granule_end;
			}
			return true;
		}
#endif
		std::memset(m_backing_base + backing_offset, 0, size);
		return true;
	}

	bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size) {
		if (data == nullptr) {
			return false;
		}
		const auto* source = static_cast<const uint8_t*>(data);
		return TryTransferBacking<true>(vaddr, size,
		                          [source](uint8_t* backing, uint64_t data_offset, size_t bytes) {
			                          std::memcpy(backing, source + data_offset, bytes);
		                          });
	}

	bool TryReadBacking(uint64_t vaddr, void* data, uint64_t size) {
		if (data == nullptr) {
			return false;
		}
		auto* destination = static_cast<uint8_t*>(data);
		return TryTransferBacking<false>(
		    vaddr, size, [destination](uint8_t* backing, uint64_t data_offset, size_t bytes) {
			    std::memcpy(destination + data_offset, backing, bytes);
		    });
	}

	// The backing bytes of [vaddr, vaddr + size) when one mapping holds all of them, else nullptr.
	[[nodiscard]] const uint8_t* FindBacking(uint64_t vaddr, uint64_t size) {
		if (!IsAvailable() || size == 0 || UINT64_MAX - vaddr < size) {
			return nullptr;
		}
		// The GPU thread's SRT walks ask for every guest page they read (GuestPageReadCache),
		// tens of thousands of times a frame, and each took this lock and a map lookup. A thread
		// remembers its recent mappings until the mapping table changes (m_maps_generation).
		// KYTY_BACKING_CACHE=0 looks up every time.
		struct Cached {
			const GuestBackingStore* owner      = nullptr;
			uint64_t                 generation = 0;
			uint64_t                 vaddr      = 0;
			uint64_t                 size       = 0;
			uint64_t                 offset     = 0;
		};
		static const bool cache_enabled = [] {
			const char* value = std::getenv("KYTY_BACKING_CACHE");
			return value == nullptr || value[0] != '0';
		}();
		thread_local std::array<Cached, 8> cache {};
		thread_local uint32_t              cache_next = 0;
		if (cache_enabled) {
			const auto generation = m_maps_generation.load(std::memory_order_acquire);
			for (const auto& cached: cache) {
				if (cached.owner == this && cached.generation == generation &&
				    vaddr >= cached.vaddr && vaddr + size <= cached.vaddr + cached.size) {
					const auto offset = cached.offset + vaddr - cached.vaddr;
					return RangeOk(offset, size) ? m_backing_base + offset : nullptr;
				}
			}
		}
		DiagLockGuard lock(m_mutex, __func__);
		MapEntry        entry {};
		if (!FindContainingUnlocked(vaddr, size, &entry)) {
			return nullptr;
		}
		if (entry.native) {
			// (KYTY_NATIVE_MEMORY) No second view of it: callers copy (TryReadBacking) instead.
			return nullptr;
		}
		if (cache_enabled) {
			cache[cache_next++ % cache.size()] = {this,
			                                      m_maps_generation.load(std::memory_order_acquire),
			                                      entry.vaddr, entry.size, entry.backing_offset};
		}
		const auto offset = entry.backing_offset + vaddr - entry.vaddr;
		return RangeOk(offset, size) ? m_backing_base + offset : nullptr;
	}

	// (weave) End of the one mapping holding vaddr (0: none). Copiado/adaptado de DevList1454/KytyPS5 (weave-base,
	// GPL-2): GuestBackingStore::MappingEndOf, sobre el mapa de Wolverine (m_maps), sin cachés nuevas.
	[[nodiscard]] uint64_t MappingEndOf(uint64_t vaddr) {
		if (!IsAvailable()) {
			return 0;
		}
		DiagLockGuard lock(m_mutex, __func__);
		MapEntry      entry {};
		return FindContainingUnlocked(vaddr, 1, &entry) ? entry.vaddr + entry.size : 0;
	}

	bool TryReadSparseBacking(uint64_t vaddr, void* data, uint64_t size) {
		if (!IsAvailable() || data == nullptr || size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		// The copy runs outside the lock: the GPU thread reads whole buffers this way (64 ms with
		// the lock held, the game's map, unmap and protect calls waiting, cutscene, 2026-10-18).
		// The backing base view stays mapped and a mapped range's backing stays committed, so the
		// copy is safe if the mapping changes meanwhile; it sees the bytes as they are then.
		struct Segment {
			uint64_t       start;
			uint64_t       bytes;
			const uint8_t* source;
			uint8_t*       native = nullptr; // (KYTY_NATIVE_MEMORY) the guest address holds the bytes
		};
		thread_local std::vector<Segment> segments;
		segments.clear();
		const auto end = vaddr + size;
		{
			DiagLockGuard lock(m_mutex, __func__);
			auto          first = m_maps.lower_bound(vaddr);
			if (first != m_maps.begin()) {
				auto previous = std::prev(first);
				if (previous->second.vaddr + previous->second.size > vaddr) {
					first = previous;
				}
			}
			for (auto mapping = first; mapping != m_maps.end() && mapping->second.vaddr < end;
			     ++mapping) {
				const auto& entry  = mapping->second;
				const auto  start  = std::max(vaddr, entry.vaddr);
				const auto  bytes  = std::min(end, entry.vaddr + entry.size) - start;
				const auto  offset = entry.backing_offset + start - entry.vaddr;
				if (!RangeOk(offset, bytes)) {
					return false;
				}
				segments.push_back({start, bytes, m_backing_base + offset,
				                    entry.native ? reinterpret_cast<uint8_t*>(start) : nullptr});
			}
		}

		auto* destination = static_cast<uint8_t*>(data);
		auto  cursor      = vaddr;
		for (const auto& segment: segments) {
			if (cursor < segment.start) {
				std::memset(destination + (cursor - vaddr), 0, segment.start - cursor);
			}
			uint8_t* out = destination + (segment.start - vaddr);
			if (segment.native == nullptr || !NativeCopy(segment.native, segment.bytes, false, [&] {
				    std::memcpy(out, segment.native, segment.bytes);
			    })) {
				std::memcpy(out, segment.source, segment.bytes);
			}
			cursor = segment.start + segment.bytes;
		}
		if (cursor < end) {
			std::memset(destination + (cursor - vaddr), 0, end - cursor);
		}
		return true;
	}

	bool MapFixed(uint64_t vaddr, uint64_t size, uint64_t backing_offset,
	              VirtualMemory::Mode mode, FailureReason* failure_reason = nullptr) {
		if (!IsAvailable() || !RangeOk(backing_offset, size)) {
			SetFailure(failure_reason, !IsAvailable() ? FailureReason::BackingUnavailable
			                                          : FailureReason::PhysicalRangeOutOfBounds);
			return false;
		}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		// KYTY_WOLV_RING_NATIVE: the game's per-frame GPU memory is video memory at its guest address.
		if (Graphics::RingNative::Wanted(vaddr, size)) {
			DemoteNativeAliases(backing_offset, size);
			if (!BackingMappedElsewhere(backing_offset, size) &&
			    MapRingPlaced(vaddr, size, backing_offset, mode)) {
				SetFailure(failure_reason, FailureReason::None);
				return true;
			}
		}
		if (NativeMem::Requested() || m_native_count.load(std::memory_order_acquire) != 0) {
			// A physical range is at one guest address while native: an alias of it takes the
			// native mapping back to a view first.
			DemoteNativeAliases(backing_offset, size);
			if (NativeMem::Requested() && size >= NativeMem::MinBytes() && NativeMem::InHotRange(vaddr, size) && !BackingMappedElsewhere(backing_offset, size) &&
			    MapNative(vaddr, size, backing_offset, mode)) {
				SetFailure(failure_reason, FailureReason::None);
				return true;
			}
		}
		EnsureCommitted(backing_offset, size);
		void* mapped = ReplacePlaceholderView(vaddr, size, backing_offset, mode, failure_reason);
		if (mapped == nullptr || reinterpret_cast<uint64_t>(mapped) != vaddr) {
			if (mapped != nullptr) {
				UnmapViewPreservePlaceholder(mapped, size);
				SetFailure(failure_reason, FailureReason::WrongHostAddress);
			}
			return false;
		}

		{
			DiagLockGuard lock(m_mutex, __func__);
			m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
			EXIT_IF(!m_maps.emplace(vaddr, MapEntry {vaddr, size, backing_offset, mode}).second);
		}
		SetFailure(failure_reason, FailureReason::None);
		return true;
#else
		DiagLockGuard lock(m_mutex, __func__);
		void* mapped = MapView(vaddr, size, backing_offset, mode, failure_reason);
		if (mapped == nullptr || reinterpret_cast<uint64_t>(mapped) != vaddr) {
			return false;
		}
		RemoveMappingsUnlocked(vaddr, size);
		m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
		EXIT_IF(!m_maps.emplace(vaddr, MapEntry {vaddr, size, backing_offset, mode}).second);
		SetFailure(failure_reason, FailureReason::None);
		return true;
#endif
	}

	bool Unmap(uint64_t vaddr, uint64_t size, bool* placeholder_preserved = nullptr) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		if (placeholder_preserved != nullptr) {
			*placeholder_preserved = false;
		}

		const auto            end = vaddr + size;
		std::vector<MapEntry> targets;
		{
			DiagLockGuard lock(m_mutex, __func__);
			auto            current = vaddr;
			while (current < end) {
				MapEntry entry {};
				if (!FindContainingUnlocked(current, 1, &entry)) {
					return false;
				}
				const auto part_size = std::min(end, entry.vaddr + entry.size) - current;
				targets.push_back(
				    {current, part_size, entry.backing_offset + current - entry.vaddr, entry.mode});
				current += part_size;
			}
		}

		std::vector<MapEntry> removed;
		removed.reserve(targets.size());
		for (const auto& entry: targets) {
			bool part_placeholder_preserved = false;
			if (!UnmapOne(entry.vaddr, entry.size, &part_placeholder_preserved)) {
				for (auto it = removed.rbegin(); it != removed.rend(); ++it) {
					EXIT_IF(!MapFixed(it->vaddr, it->size, it->backing_offset, it->mode));
					g_remapped_views.emplace_back(it->vaddr, it->size);
				}
				if (placeholder_preserved != nullptr) {
					*placeholder_preserved = false;
				}
				return false;
			}
			EXIT_IF(!part_placeholder_preserved);
			removed.push_back(entry);
		}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		// Each unmapped file view becomes a separate Windows placeholder. The address-space owner
		// records this contiguous guest span as one free range, so normalize fragmented backing
		// views into one placeholder before publishing it there.
		if (removed.size() > 1 && !CoalescePlaceholders(vaddr, size)) {
			for (auto it = removed.rbegin(); it != removed.rend(); ++it) {
				EXIT_IF(!MapFixed(it->vaddr, it->size, it->backing_offset, it->mode));
				g_remapped_views.emplace_back(it->vaddr, it->size);
			}
			return false;
		}
#endif

		if (placeholder_preserved != nullptr) {
			*placeholder_preserved = true;
		}
		return true;
	}

	bool UnmapOne(uint64_t vaddr, uint64_t size, bool* placeholder_preserved = nullptr) {
#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
		if (g_test_backing_store_unmaps_before_failure == 0) {
			g_test_backing_store_unmaps_before_failure = UINT32_MAX;
			return false;
		}
		if (g_test_backing_store_unmaps_before_failure != UINT32_MAX) {
			g_test_backing_store_unmaps_before_failure--;
		}
#endif

		MapEntry old {};
		{
			DiagLockGuard lock(m_mutex, __func__);
			auto            next = m_maps.upper_bound(vaddr);
			if (next != m_maps.begin()) {
				auto entry = std::prev(next);
				if (vaddr + size <= entry->second.vaddr + entry->second.size) {
					old = entry->second;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
					m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
					m_maps.erase(entry);
#endif
				}
			}
		}

		if (old.size == 0) {
			return false;
		}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		const uint64_t left_size  = vaddr - old.vaddr;
		const uint64_t right_addr = vaddr + size;
		const uint64_t right_size = old.vaddr + old.size - right_addr;
		const bool exact_unmap = (vaddr == old.vaddr && size == old.size);
		if (exact_unmap) {
			const bool unmapped = ReleaseEntry(old);
			if (!unmapped) {
				DiagLockGuard lock(m_mutex, __func__);
				m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
				m_maps.emplace(old.vaddr, old);
				return false;
			}
			if (placeholder_preserved != nullptr) {
				*placeholder_preserved = true;
			}
			return true;
		}

		// A partial unmap: the whole view goes, and what is left of it on each side is mapped
		// again (MapCost::split_*).
		const auto split_begin = CostNowNs();
		struct SplitCost {
			uint64_t begin;
			uint64_t bytes;
			~SplitCost() {
				t_split_ns += CostNowNs() - begin;
				t_split_bytes += bytes;
				t_splits++;
			}
		} split_cost {split_begin, left_size + right_size};
		if (ReleaseEntry(old)) {
			bool ok = true;
			if (left_size != 0 && left_size != old.size) {
				ok = SplitPlaceholder(old.vaddr, left_size) && ok;
			}
			if (right_size != 0) {
				ok = SplitPlaceholder(vaddr, size) && ok;
			}
			if (left_size != 0) {
				const bool mapped = MapFixed(old.vaddr, left_size, old.backing_offset, old.mode);
				if (mapped) {
					g_remapped_views.emplace_back(old.vaddr, left_size);
				}
				ok = mapped && ok;
			}
			if (right_size != 0) {
				const bool mapped = MapFixed(right_addr, right_size,
				                             old.backing_offset + (right_addr - old.vaddr), old.mode);
				if (mapped) {
					g_remapped_views.emplace_back(right_addr, right_size);
				}
				ok = mapped && ok;
			}
			if (ok) {
				if (placeholder_preserved != nullptr) {
					*placeholder_preserved = true;
				}
				return true;
			}

			if (left_size != 0 && Contains(old.vaddr, left_size)) {
				EXIT_IF(!UnmapOne(old.vaddr, left_size));
			}
			if (right_size != 0 && Contains(right_addr, right_size)) {
				EXIT_IF(!UnmapOne(right_addr, right_size));
			}
			EXIT_IF(VirtualFree(reinterpret_cast<void*>(old.vaddr), old.size,
			                    MEM_RELEASE | MEM_COALESCE_PLACEHOLDERS) == 0);
			EXIT_IF(!MapFixed(old.vaddr, old.size, old.backing_offset, old.mode));
			g_remapped_views.emplace_back(old.vaddr, old.size);
			return false;
		}
		DiagLockGuard lock(m_mutex, __func__);
		m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
		m_maps.emplace(old.vaddr, old);
		return false;
#else
		// Replace only the requested range so concurrent accesses and GPU watch
		// protections on the surviving mappings remain intact.
		if (!UnmapViewPreservePlaceholder(reinterpret_cast<void*>(vaddr), size)) {
			return false;
		}

		DiagLockGuard lock(m_mutex, __func__);
		RemoveMappingsUnlocked(vaddr, size);

		if (placeholder_preserved != nullptr) {
			*placeholder_preserved = true;
		}
		return true;
#endif
	}

	bool Contains(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		DiagLockGuard lock(m_mutex, __func__);
		const auto      end     = vaddr + size;
		auto            current = vaddr;

		while (current < end) {
			MapEntry entry {};
			if (!FindContainingUnlocked(current, 1, &entry)) {
				return false;
			}
			const auto entry_end = entry.vaddr + entry.size;
			if (entry_end <= current) {
				return false;
			}
			current = std::min(end, entry_end);
		}

		return true;
	}

private:
	// (KYTY_NATIVE_MEMORY) A guarded copy at the guest address of a native mapping; false: not native
	// any more (the section holds the bytes).
	template <typename F>
	static bool NativeCopy([[maybe_unused]] uint8_t* p, [[maybe_unused]] uint64_t size, [[maybe_unused]] bool write,
	                       [[maybe_unused]] F&& copy) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		return NativeMem::GuardedTransfer(p, size, write, std::forward<F>(copy));
#else
		return false;
#endif
	}

	template <bool is_write, typename Transfer>
	bool TryTransferBacking(uint64_t vaddr, uint64_t size, Transfer transfer) {
		if (!IsAvailable() || size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		// Planned under the lock, copied outside it (TryReadSparseBacking).
		struct Segment {
			uint64_t data_offset;
			uint64_t bytes;
			uint8_t* backing;
			uint8_t* native; // (KYTY_NATIVE_MEMORY) the guest address holds the bytes
			uint64_t offset;
		};
		thread_local std::vector<Segment> segments;
		segments.clear();
		{
			DiagLockGuard lock(m_mutex, __func__);
			const auto    end     = vaddr + size;
			auto          current = vaddr;
			while (current < end) {
				MapEntry entry {};
				if (!FindContainingUnlocked(current, 1, &entry)) {
					return false;
				}
				const auto bytes  = std::min(end, entry.vaddr + entry.size) - current;
				const auto offset = entry.backing_offset + current - entry.vaddr;
				if (!RangeOk(offset, bytes)) {
					return false;
				}
				segments.push_back({current - vaddr, bytes, m_backing_base + offset,
				                    entry.native ? reinterpret_cast<uint8_t*>(current) : nullptr, offset});
				current += bytes;
			}
		}
		for (const auto& segment: segments) {
			if (segment.native != nullptr &&
			    NativeCopy(segment.native, segment.bytes, is_write, [&] {
				    transfer(segment.native, segment.data_offset, static_cast<size_t>(segment.bytes));
			    })) {
				continue;
			}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
			if (segment.native != nullptr) {
				EnsureCommitted(segment.offset, segment.bytes); // went native -> section meanwhile
			}
#endif
			transfer(segment.backing, segment.data_offset, static_cast<size_t>(segment.bytes));
		}
		return true;
	}

	struct MapEntry {
		uint64_t            vaddr          = 0;
		uint64_t            size           = 0;
		uint64_t            backing_offset = 0;
		VirtualMemory::Mode mode           = VirtualMemory::Mode::NoAccess;
		bool                native         = false; // KYTY_NATIVE_MEMORY: private + MEM_WRITE_WATCH
		bool                placed         = false; // KYTY_WOLV_RING_NATIVE: placed video memory
	};

#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX
	void RemoveMappingsUnlocked(uint64_t vaddr, uint64_t size) {
		const auto end = vaddr + size;
		auto       it = m_maps.upper_bound(vaddr);
		if (it != m_maps.begin()) {
			--it;
		}
		while (it != m_maps.end() && it->first < end) {
			const auto old     = it->second;
			const auto old_end = old.vaddr + old.size;
			if (old_end <= vaddr) {
				++it;
				continue;
			}
			m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
			it = m_maps.erase(it);
			if (old.vaddr < vaddr) {
				m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
				m_maps.emplace(old.vaddr,
				               MapEntry {old.vaddr, vaddr - old.vaddr, old.backing_offset, old.mode});
			}
			if (end < old_end) {
				m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
				m_maps.emplace(end, MapEntry {end, old_end - end,
				                             old.backing_offset + end - old.vaddr, old.mode});
			}
		}
	}
#endif

	bool FindContainingUnlocked(uint64_t vaddr, uint64_t size, MapEntry* out) const {
		EXIT_IF(out == nullptr);

		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		auto next = m_maps.upper_bound(vaddr);
		if (next == m_maps.begin()) {
			return false;
		}
		const auto& entry = std::prev(next)->second;
		if (vaddr + size <= entry.vaddr + entry.size) {
			*out = entry;
			return true;
		}

		return false;
	}

	[[nodiscard]] bool RangeOk(uint64_t backing_offset, uint64_t size) const {
		return size != 0 && backing_offset < m_size && size <= m_size - backing_offset;
	}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	static constexpr uint64_t CommitGranule = 64u * 1024u;

	[[nodiscard]] bool IsCommittedUnlocked(uint64_t granule) const {
		return (m_committed[granule / 64u] >> (granule % 64u) & 1u) != 0;
	}

	// Commits the backing pages of [backing_offset, +size) that are not committed yet; see the
	// constructor. Ends the emulator with a clear message when the system is out of commit.
	void EnsureCommitted(uint64_t backing_offset, uint64_t size) {
		if (!m_lazy_commit || size == 0) {
			return;
		}
		std::lock_guard lock(m_commit_mutex);
		const auto      first = backing_offset / CommitGranule;
		const auto      last  = (backing_offset + size - 1u) / CommitGranule;
		for (auto granule = first; granule <= last;) {
			if (IsCommittedUnlocked(granule)) {
				granule++;
				continue;
			}
			auto run_end = granule + 1u;
			while (run_end <= last && !IsCommittedUnlocked(run_end)) {
				run_end++;
			}
			const auto offset = granule * CommitGranule;
			const auto bytes  = std::min(run_end * CommitGranule, m_size) - offset;
			const auto commit_begin = CostNowNs();
			void*      committed    = VirtualAlloc(m_backing_base + offset, bytes, MEM_COMMIT, PAGE_READWRITE);
			t_commit_ns += CostNowNs() - commit_begin;
			t_commit_bytes += bytes;
			if (committed == nullptr) {
				EXIT("Out of memory: Windows could not commit %" PRIu64
				     " MB of guest memory (error 0x%08" PRIx32 ", %" PRIu64
				     " MB committed so far).\nClose other programs or enlarge the page file "
				     "(System > About > Advanced system settings > Performance > Virtual "
				     "memory).\n",
				     bytes >> 20u, static_cast<uint32_t>(GetLastError()),
				     (m_committed_bytes) >> 20u);
			}
			m_committed_bytes += bytes;
			for (; granule < run_end; granule++) {
				m_committed[granule / 64u] |= uint64_t {1} << (granule % 64u);
			}
		}
	}
#endif

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// KYTY_COMMIT_AHEAD (on by default; =0 off). Wolverine picos t=49.8 (97 ms) and others: an
	// AMM map batch run inline on the game's thread spent 45-97 ms in one VirtualAlloc(MEM_COMMIT)
	// of 0.1-18 MB of the lazily committed backing ([amm-batch] host: commit 96.7 ms (0.9 MB)):
	// the cost is the system (commit charge / address-space lock), not the size. A background
	// thread commits the granules not committed yet, in small chunks, only while the system keeps
	// a wide commit margin (never grows the page file, ISSUES #21 stays fixed), so a later map
	// finds its pages committed and VirtualAlloc leaves the game's path. Committed pages that are
	// never written take no RAM (demand-zero); they read zero, as uncommitted ones are treated.
	void StartCommitAhead() {
		if (!m_lazy_commit || m_backing_base == nullptr) {
			return;
		}
		if (const char* v = std::getenv("KYTY_COMMIT_AHEAD"); v != nullptr && v[0] == '0') {
			return;
		}
		m_commit_ahead = std::thread([this] { CommitAheadRun(); });
	}

	void CommitAheadRun() {
		constexpr uint64_t ChunkGranules = 64; // 4 MB
		constexpr uint64_t MarginBytes   = 6ull << 30u;
		const uint64_t     granules      = (m_size + CommitGranule - 1u) / CommitGranule;
		// Let boot's own allocations go first.
		for (int i = 0; i < 100 && !m_commit_ahead_stop.load(); i++) {
			Sleep(50);
		}
		uint64_t done_bytes = 0;
		uint64_t worst_ns   = 0;
		for (uint64_t g = 0; g < granules && !m_commit_ahead_stop.load();) {
			MEMORYSTATUSEX status {};
			status.dwLength = sizeof(status);
			if (GlobalMemoryStatusEx(&status) == 0 ||
			    status.ullAvailPageFile < MarginBytes + ChunkGranules * CommitGranule) {
				Sleep(1000); // too little commit left: wait, never push the page file
				continue;
			}
			uint64_t first = g;
			uint64_t end   = 0;
			{
				std::lock_guard lock(m_commit_mutex);
				while (first < granules && IsCommittedUnlocked(first)) {
					first++;
				}
				end = first;
				while (end < granules && end - first < ChunkGranules && !IsCommittedUnlocked(end)) {
					end++;
				}
			}
			if (first >= granules) {
				break;
			}
			const auto offset = first * CommitGranule;
			const auto bytes  = std::min(end * CommitGranule, m_size) - offset;
			// Outside m_commit_mutex: a slow commit here must not hold a map's EnsureCommitted.
			// Committing pages already committed (a racing EnsureCommitted) is harmless.
			const auto t0 = CostNowNs();
			if (VirtualAlloc(m_backing_base + offset, bytes, MEM_COMMIT, PAGE_READWRITE) == nullptr) {
				Sleep(1000);
				g = first;
				continue;
			}
			worst_ns = std::max<uint64_t>(worst_ns, CostNowNs() - t0);
			{
				std::lock_guard lock(m_commit_mutex);
				for (auto k = first; k < end; k++) {
					if (!IsCommittedUnlocked(k)) {
						m_committed[k / 64u] |= uint64_t {1} << (k % 64u);
						m_committed_bytes += std::min((k + 1u) * CommitGranule, m_size) - k * CommitGranule;
						done_bytes += std::min((k + 1u) * CommitGranule, m_size) - k * CommitGranule;
					}
				}
			}
			g = end;
			Sleep(1); // small chunks, spread out: no burst on the system's address-space lock
		}
		std::printf("[commit-ahead] %llu MB of the direct-memory backing committed ahead of the game's maps "
		            "(slowest chunk %.1f ms)\n",
		            static_cast<unsigned long long>(done_bytes >> 20u), static_cast<double>(worst_ns) / 1e6);
		std::fflush(stdout);
	}

	// ---- KYTY_NATIVE_MEMORY (see NativeMem) ----
	std::atomic<uint32_t> m_native_count {0};

	// Whether another mapping (view or native) holds part of [backing_offset, +size).
	bool BackingMappedElsewhere(uint64_t backing_offset, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);
		for (const auto& [_, e]: m_maps) {
			if (e.backing_offset < backing_offset + size && backing_offset < e.backing_offset + e.size) {
				return true;
			}
		}
		return false;
	}

	// [vaddr, +size) (a placeholder) becomes private write-watched memory holding the section's bytes.
	bool MapNative(uint64_t vaddr, uint64_t size, uint64_t backing_offset, VirtualMemory::Mode mode) {
		const auto t0  = CostNowNs();
		void*      ptr = VirtualAlloc2(GetCurrentProcess(), reinterpret_cast<void*>(vaddr), size,
		                               MEM_RESERVE | MEM_COMMIT | MEM_REPLACE_PLACEHOLDER | MEM_WRITE_WATCH,
		                               PAGE_READWRITE, nullptr, 0);
		if (ptr == nullptr || reinterpret_cast<uint64_t>(ptr) != vaddr) {
			const auto err = static_cast<uint32_t>(GetLastError());
			if (ptr != nullptr) {
				VirtualFree(ptr, 0, MEM_RELEASE);
			}
			if (NativeMem::g_counters.fallbacks.fetch_add(1, std::memory_order_relaxed) < 4) {
				std::printf("[native-memory] 0x%016" PRIx64 "+%" PRIu64 " MB: VirtualAlloc2(MEM_WRITE_WATCH over the "
				            "placeholder) refused (0x%08" PRIx32 "): mapped as a view, as before\n",
				            vaddr, size >> 20u, err);
				std::fflush(stdout);
			}
			return false;
		}
		// The section's committed granules hold the range's bytes (uncommitted ones are zero).
		{
			std::unique_lock lock(m_commit_mutex);
			for (uint64_t off = 0; off < size;) {
				const auto granule = (backing_offset + off) / CommitGranule;
				const auto g_end   = std::min(size, (granule + 1u) * CommitGranule - backing_offset);
				if (!m_lazy_commit || IsCommittedUnlocked(granule)) {
					std::memcpy(reinterpret_cast<uint8_t*>(vaddr) + off, m_backing_base + backing_offset + off, g_end - off);
				}
				off = g_end;
			}
		}
		(void)ResetWriteWatch(ptr, size);
		{
			// Self-test (nativa-8fps: "pages written 0/s"): one write must show in the write watch.
			auto* probe = static_cast<volatile uint8_t*>(ptr);
			probe[0]    = probe[0];
			void*     found[4] {};
			ULONG_PTR count = 4;
			DWORD     gran  = 0;
			const UINT r    = GetWriteWatch(WRITE_WATCH_FLAG_RESET, ptr, size, found, &count, &gran);
			const auto err  = static_cast<uint32_t>(GetLastError());
			std::printf("[native-memory] self-test 0x%016" PRIx64 ": GetWriteWatch %s (error 0x%08" PRIx32
			            "), pages seen %llu (expected 1)\n",
			            vaddr, r == 0 ? "ok" : "FAILED", r == 0 ? 0u : err, static_cast<unsigned long long>(r == 0 ? count : 0));
			std::fflush(stdout);
			if (r != 0 || count != 1) {
				// No write watch on this allocation: native would lose the game's writes. Back to a view.
				VirtualFree(ptr, size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER);
				NativeMem::g_counters.fallbacks.fetch_add(1, std::memory_order_relaxed);
				return false;
			}
		}
		if (mode != VirtualMemory::Mode::ReadWrite) {
			DWORD old = 0;
			if (VirtualProtect(ptr, size, GetProtect(mode), &old) == 0) {
				VirtualFree(ptr, size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER);
				return false;
			}
		}
		{
			DiagLockGuard lock(m_mutex, __func__);
			m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
			MapEntry e {vaddr, size, backing_offset, mode};
			e.native = true;
			EXIT_IF(!m_maps.emplace(vaddr, e).second);
		}
		m_native_count.fetch_add(1, std::memory_order_acq_rel);
		NativeMem::AddRange(vaddr, size);
		Graphics::PageManager::SetNativeRange(vaddr, size, true);
		NativeMem::g_counters.maps.fetch_add(1, std::memory_order_relaxed);
		NativeMem::g_counters.map_bytes.fetch_add(size, std::memory_order_relaxed);
		NativeMem::g_counters.copy_ns.fetch_add(CostNowNs() - t0, std::memory_order_relaxed);
		static std::atomic<uint32_t> said {0};
		if (said.fetch_add(1) < 8) {
			std::printf("[native-memory] native mapping 0x%016" PRIx64 "+%" PRIu64 " MB (write watch) in %.1f ms\n", vaddr,
			            size >> 20u, static_cast<double>(CostNowNs() - t0) / 1e6);
			std::fflush(stdout);
		}
		return true;
	}

	// KYTY_WOLV_RING_NATIVE: [vaddr, +size) (a placeholder) becomes placed video memory holding the
	// section's bytes. No write watch, no protection: the GPU reads it in place.
	bool MapRingPlaced(uint64_t vaddr, uint64_t size, uint64_t backing_offset, VirtualMemory::Mode mode) {
		std::vector<uint8_t> init(size, 0);
		{
			std::unique_lock lock(m_commit_mutex);
			for (uint64_t off = 0; off < size;) {
				const auto granule = (backing_offset + off) / CommitGranule;
				const auto g_end   = std::min(size, (granule + 1u) * CommitGranule - backing_offset);
				if (!m_lazy_commit || IsCommittedUnlocked(granule)) {
					std::memcpy(init.data() + off, m_backing_base + backing_offset + off, g_end - off);
				}
				off = g_end;
			}
		}
		if (!Graphics::RingNative::MapPlaced(vaddr, size, init.data())) {
			return false;
		}
		if (mode != VirtualMemory::Mode::ReadWrite) {
			DWORD old_protect = 0;
			if (VirtualProtect(reinterpret_cast<void*>(vaddr), size, GetProtect(mode), &old_protect) == 0) {
				EXIT_IF(!Graphics::RingNative::UnmapPlaced(vaddr, size, nullptr));
				return false;
			}
		}
		{
			DiagLockGuard lock(m_mutex, __func__);
			m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
			MapEntry e {vaddr, size, backing_offset, mode};
			e.native = true;
			e.placed = true;
			EXIT_IF(!m_maps.emplace(vaddr, e).second);
		}
		m_native_count.fetch_add(1, std::memory_order_acq_rel);
		return true;
	}

	// The bytes of a native mapping go back to the section; the allocation becomes a placeholder.
	// `entry` is out of m_maps already.
	bool ReleaseNative(const MapEntry& entry) {
		if (entry.placed) {
			std::vector<uint8_t> bytes(entry.size);
			if (!Graphics::RingNative::UnmapPlaced(entry.vaddr, entry.size, bytes.data())) {
				return false;
			}
			EnsureCommitted(entry.backing_offset, entry.size);
			std::memcpy(m_backing_base + entry.backing_offset, bytes.data(), entry.size);
			m_native_count.fetch_sub(1, std::memory_order_acq_rel);
			return true;
		}
		const auto t0 = CostNowNs();
		Graphics::PageManager::SetNativeRange(entry.vaddr, entry.size, false);
		NativeMem::RemoveRange(entry.vaddr);
		NativeMem::ExclusiveGate gate; // no protection change and no guarded copy meanwhile
		DWORD old = 0;
		EXIT_IF(VirtualProtect(reinterpret_cast<void*>(entry.vaddr), entry.size, PAGE_READWRITE, &old) == 0);
		const auto* src = reinterpret_cast<const uint8_t*>(entry.vaddr);
		for (uint64_t off = 0; off < entry.size;) {
			const auto granule = (entry.backing_offset + off) / CommitGranule;
			const auto g_end   = std::min(entry.size, (granule + 1u) * CommitGranule - entry.backing_offset);
			const auto bytes   = g_end - off;
			bool committed = true;
			if (m_lazy_commit) {
				std::unique_lock lock(m_commit_mutex);
				committed = IsCommittedUnlocked(granule);
			}
			bool zero = !committed;
			if (zero) {
				for (uint64_t i = 0; i < bytes; i += 8) {
					uint64_t w = 0;
					std::memcpy(&w, src + off + i, std::min<uint64_t>(8, bytes - i));
					if (w != 0) {
						zero = false;
						break;
					}
				}
			}
			if (!zero) {
				EnsureCommitted(entry.backing_offset + off, bytes);
				std::memcpy(m_backing_base + entry.backing_offset + off, src + off, bytes);
			}
			off = g_end;
		}
		const bool ok = VirtualFree(reinterpret_cast<void*>(entry.vaddr), entry.size,
		                            MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) != 0;
		m_native_count.fetch_sub(1, std::memory_order_acq_rel);
		NativeMem::g_counters.unmaps.fetch_add(1, std::memory_order_relaxed);
		NativeMem::g_counters.copy_ns.fetch_add(CostNowNs() - t0, std::memory_order_relaxed);
		return ok;
	}

	bool ReleaseEntry(const MapEntry& entry) {
		return entry.native ? ReleaseNative(entry)
		                    : UnmapViewPreservePlaceholder(reinterpret_cast<void*>(entry.vaddr), entry.size);
	}

	// Native mappings holding part of [backing_offset, +size) become views (a second guest address
	// of the same physical memory needs the section). Brief window: the range is a placeholder.
	void DemoteNativeAliases(uint64_t backing_offset, uint64_t size) {
		if (m_native_count.load(std::memory_order_acquire) == 0) {
			return;
		}
		std::vector<MapEntry> found;
		{
			DiagLockGuard lock(m_mutex, __func__);
			for (auto it = m_maps.begin(); it != m_maps.end();) {
				const auto& e = it->second;
				if (e.native && e.backing_offset < backing_offset + size && backing_offset < e.backing_offset + e.size) {
					found.push_back(e);
					m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
					it = m_maps.erase(it);
				} else {
					++it;
				}
			}
		}
		for (const auto& e: found) {
			EXIT_IF(!ReleaseNative(e));
			EnsureCommitted(e.backing_offset, e.size);
			void* mapped = ReplacePlaceholderView(e.vaddr, e.size, e.backing_offset, e.mode, nullptr);
			EXIT_IF(mapped == nullptr || reinterpret_cast<uint64_t>(mapped) != e.vaddr);
			{
				DiagLockGuard lock(m_mutex, __func__);
				m_maps_generation.fetch_add(1, std::memory_order_acq_rel);
				EXIT_IF(!m_maps.emplace(e.vaddr, MapEntry {e.vaddr, e.size, e.backing_offset, e.mode}).second);
			}
			g_remapped_views.emplace_back(e.vaddr, e.size);
			NativeMem::g_counters.demotes.fetch_add(1, std::memory_order_relaxed);
			std::printf("[native-memory] 0x%016" PRIx64 "+%" PRIu64 " MB back to a view (physical alias)\n", e.vaddr,
			            e.size >> 20u);
			std::fflush(stdout);
		}
	}
#endif

	static void SetFailure(FailureReason* out, FailureReason reason) {
		if (out != nullptr) {
			*out = reason;
		}
	}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	static DWORD GetProtect(VirtualMemory::Mode mode) {
		switch (mode) {
			case VirtualMemory::Mode::Read: return PAGE_READONLY;
			case VirtualMemory::Mode::Write:
			case VirtualMemory::Mode::ReadWrite: return PAGE_READWRITE;
			case VirtualMemory::Mode::Execute: return PAGE_EXECUTE;
			case VirtualMemory::Mode::ExecuteRead: return PAGE_EXECUTE_READ;
			case VirtualMemory::Mode::ExecuteWrite:
			case VirtualMemory::Mode::ExecuteReadWrite: return PAGE_EXECUTE_READWRITE;
			case VirtualMemory::Mode::NoAccess:
			default: return PAGE_NOACCESS;
		}
	}

	static bool ApplyProtection(void* ptr, uint64_t size, VirtualMemory::Mode mode) {
		DWORD old_protect = 0;
		return VirtualProtect(ptr, size, GetProtect(mode), &old_protect) != 0;
	}

	static bool SplitPlaceholder(uint64_t vaddr, uint64_t size) {
		if (size == 0) {
			return true;
		}
		return VirtualFree(reinterpret_cast<void*>(vaddr), size,
		                   MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) != 0;
	}

	void* ReplacePlaceholderView(uint64_t vaddr, uint64_t size, uint64_t backing_offset,
	                             VirtualMemory::Mode mode, FailureReason* failure_reason) {
		const DWORD map_protect =
		    mode == VirtualMemory::Mode::NoAccess ? PAGE_READWRITE : GetProtect(mode);
		const auto map_begin = CostNowNs();
		void*      ptr =
		    MapViewOfFile3(m_handle, GetCurrentProcess(), reinterpret_cast<void*>(vaddr),
		                   backing_offset, size, MEM_REPLACE_PLACEHOLDER, map_protect, nullptr, 0);
		t_mapview_ns += CostNowNs() - map_begin;
		t_mapviews++;
		if (ptr == nullptr || reinterpret_cast<uint64_t>(ptr) != vaddr) {
			if (ptr != nullptr) {
				UnmapViewOfFile2(GetCurrentProcess(), ptr, MEM_PRESERVE_PLACEHOLDER);
			}
			SetFailure(failure_reason, FailureReason::PlaceholderMapFailed);
			return nullptr;
		}

		const auto protect_begin = CostNowNs();
		const bool protected_ok  = ApplyProtection(ptr, size, mode);
		t_view_protect_ns += CostNowNs() - protect_begin;
		if (!protected_ok) {
			UnmapViewOfFile2(GetCurrentProcess(), ptr, MEM_PRESERVE_PLACEHOLDER);
			SetFailure(failure_reason, FailureReason::ProtectFailed);
			return nullptr;
		}
		return ptr;
	}

	static bool UnmapViewPreservePlaceholder(void* vaddr, uint64_t /*size*/) {
		return UnmapViewOfFile2(GetCurrentProcess(), vaddr, MEM_PRESERVE_PLACEHOLDER) != 0;
	}

	HANDLE m_handle = nullptr;
#elif KYTY_PLATFORM == KYTY_PLATFORM_LINUX
	[[nodiscard]] static uint64_t GetMappableTestSize() { return 0x4000; }

	static int GetProtect(VirtualMemory::Mode mode) {
		switch (mode) {
			case VirtualMemory::Mode::Read: return PROT_READ;
			case VirtualMemory::Mode::Write:
			case VirtualMemory::Mode::ReadWrite: return PROT_READ | PROT_WRITE;
			case VirtualMemory::Mode::Execute: return PROT_EXEC;
			case VirtualMemory::Mode::ExecuteRead: return PROT_EXEC | PROT_READ;
			case VirtualMemory::Mode::ExecuteWrite:
			case VirtualMemory::Mode::ExecuteReadWrite: return PROT_EXEC | PROT_READ | PROT_WRITE;
			case VirtualMemory::Mode::NoAccess:
			default: return PROT_NONE;
		}
	}

	void* MapView(uint64_t vaddr, uint64_t size, uint64_t backing_offset, VirtualMemory::Mode mode,
	              FailureReason* failure_reason) {
#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
		if (const auto callback = g_test_before_backing_map) {
			g_test_before_backing_map = nullptr;
			callback(vaddr, size);
		}
#endif
		void* ptr = mmap(reinterpret_cast<void*>(vaddr), size, GetProtect(mode),
		                 MAP_SHARED | MAP_FIXED, m_fd, static_cast<off_t>(backing_offset));
		if (ptr == MAP_FAILED) {
			SetFailure(failure_reason, FailureReason::FixedMapViewFailed);
			return nullptr;
		}
		return ptr;
	}

	// Replace the file view atomically instead of exposing an unmapped hole in the
	// process-lifetime guest reservation.
	static bool UnmapViewPreservePlaceholder(void* vaddr, uint64_t size) {
		void* ptr = mmap(vaddr, size, PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
		return ptr != MAP_FAILED && ptr == vaddr;
	}

	int m_fd = -1;
#endif

	uint8_t*                     m_backing_base = nullptr;
	uint64_t                     m_size         = 0;
	DiagMutex                    m_mutex {"backing store"};
	std::map<uint64_t, MapEntry> m_maps;
	// Changes with every change of m_maps, made under m_mutex (FindBacking's thread caches).
	std::atomic<uint64_t>        m_maps_generation {1};
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	bool                  m_lazy_commit     = false;
	std::mutex            m_commit_mutex;
	std::vector<uint64_t> m_committed; // one bit per CommitGranule of the backing
	uint64_t              m_committed_bytes = 0;
	std::atomic<bool>     m_commit_ahead_stop {false};
	std::thread           m_commit_ahead;
#endif
};

class GuestAddressSpace {
public:
	explicit GuestAddressSpace(uint64_t backing_size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		SYSTEM_INFO info {};
		GetSystemInfo(&info);
		m_granularity = info.dwAllocationGranularity;
#endif
		ReserveGuestRegions();
		m_backing = new GuestBackingStore(backing_size);
		if (!m_backing->IsAvailable()) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
			EXIT("could not reserve %" PRIu64 " MB for guest direct memory. Windows commits\n"
			     "this up front, so the paging file is usually what needs to be larger.\n",
			     backing_size / (1024U * 1024U));
#else
			EXIT("could not reserve %" PRIu64 " MB for guest direct memory\n",
			     backing_size / (1024U * 1024U));
#endif
		}
	}

	~GuestAddressSpace() {
		delete m_backing;
		m_backing = nullptr;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		for (const auto& [start, size]: m_owned) {
			const auto end     = start + size;
			auto       current = start;
			while (current < end) {
				MEMORY_BASIC_INFORMATION info {};
				EXIT_IF(VirtualQuery(reinterpret_cast<const void*>(current), &info, sizeof(info)) ==
				        0);
				const auto region_start = reinterpret_cast<uint64_t>(info.BaseAddress);
				const auto region_end   = region_start + static_cast<uint64_t>(info.RegionSize);
				if (info.State == MEM_COMMIT) {
					EXIT_IF(VirtualFree(reinterpret_cast<void*>(region_start), info.RegionSize,
					                    MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) == 0);
					continue;
				}
				if (info.State == MEM_RESERVE) {
					EXIT_IF(VirtualFree(info.AllocationBase, 0, MEM_RELEASE) == 0);
				}
				current = region_end;
			}
		}
#else
		for (const auto& [start, size]: m_owned) {
			munmap(reinterpret_cast<void*>(start), size);
		}
#endif
	}

	KYTY_CLASS_NO_COPY(GuestAddressSpace);

	[[nodiscard]] uint64_t GetGranularity() const { return m_granularity; }
	[[nodiscard]] uint64_t GetBackingBase() const { return m_backing->GetBackingBase(); }
	[[nodiscard]] uint64_t GetBackingSize() const { return m_backing->GetBackingSize(); }
	[[nodiscard]] uint64_t BackingCommittedBytes() { return m_backing->CommittedBytes(); }
	// [ram-census]: guest ranges mapped (backing views / private flexible memory).
	void MappedTotals(uint64_t* backing, uint64_t* priv) {
		DiagSharedLockGuard lock(m_mutex, __func__);
		*backing = *priv = 0;
		for (const auto& [k, r]: m_mapped) {
			(r.type == MappingType::Private ? *priv : *backing) += r.size;
		}
	}

	bool ZeroBacking(uint64_t backing_offset, uint64_t size) {
		return m_backing->ZeroRange(backing_offset, size);
	}

	[[nodiscard]] bool Owns(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		DiagSharedLockGuard lock(m_mutex, __func__);
		return std::any_of(m_owned.begin(), m_owned.end(), [vaddr, size](const auto& range) {
			return vaddr >= range.first && vaddr + size <= range.first + range.second;
		});
	}

	[[nodiscard]] bool OverlapsOwned(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		DiagSharedLockGuard lock(m_mutex, __func__);
		return std::any_of(m_owned.begin(), m_owned.end(), [vaddr, size](const auto& range) {
			return VirtualRangesOverlap(vaddr, size, range.first, range.second);
		});
	}

	bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size) {
		return m_backing->TryWriteBacking(vaddr, data, size);
	}

	bool TryReadBacking(uint64_t vaddr, void* data, uint64_t size) {
		return m_backing->TryReadBacking(vaddr, data, size);
	}

	[[nodiscard]] const uint8_t* FindBacking(uint64_t vaddr, uint64_t size) {
		return m_backing->FindBacking(vaddr, size);
	}
	[[nodiscard]] uint64_t BackingMappingEnd(uint64_t vaddr) { return m_backing->MappingEndOf(vaddr); }

	bool TryReadSparseBacking(uint64_t vaddr, void* data, uint64_t size) {
		if (!Owns(vaddr, size)) {
			return false;
		}
		{
			DiagLockGuard lock(m_mutex, __func__);
			auto          mapping = m_mapped.upper_bound(vaddr);
			if (mapping != m_mapped.begin()) {
				--mapping;
			}
			for (; mapping != m_mapped.end() && mapping->second.vaddr < vaddr + size; ++mapping) {
				const auto& region = mapping->second;
				if (region.type == MappingType::Private && region.vaddr + region.size > vaddr) {
					return false;
				}
			}
		}
		// Outside this lock too: the backing store copies without holding its own.
		return m_backing->TryReadSparseBacking(vaddr, data, size);
	}

	bool BackingContains(uint64_t vaddr, uint64_t size) { return m_backing->Contains(vaddr, size); }

	bool Protect(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		DiagLockGuard lock(m_mutex, __func__);
		NativeMem::ProtectGate gate; // after m_mutex: a native unmap holds m_mutex, then the gate
		return ProtectMappedUnlocked(vaddr, size, mode);
	}

	bool ProtectTransient(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		DiagSharedLockGuard lock(m_mutex, __func__);
		NativeMem::ProtectGate gate; // (order: m_mutex, then the gate)
		if (!NativeMem::Stats()) {
			return ProtectMappedUnlocked(vaddr, size, mode);
		}
		// [native-memory]: the trackers' host protection changes (VirtualProtect), count and time.
		const auto t0 = CostNowNs();
		const bool ok = ProtectMappedUnlocked(vaddr, size, mode);
		NativeMem::g_counters.protect_ns.fetch_add(CostNowNs() - t0, std::memory_order_relaxed);
		NativeMem::g_counters.protect_calls.fetch_add(1, std::memory_order_relaxed);
		return ok;
	}

	bool MapBacking(uint64_t vaddr, uint64_t size, uint64_t backing_offset,
	                VirtualMemory::Mode               mode,
	                GuestBackingStore::FailureReason* failure_reason = nullptr) {
		DiagLockGuard lock(m_mutex, __func__);
#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX
		const bool replacing = ContainsMappedUnlocked(vaddr, size, MappingType::Backing);
#else
		constexpr bool replacing = false;
#endif
		if (!replacing && !ConsumeUnlocked(vaddr, size)) {
			if (failure_reason != nullptr) {
				*failure_reason = GuestBackingStore::FailureReason::AddressRangeUnavailable;
			}
			return false;
		}
		const auto host_mode = VirtualMemory::IsExecute(mode)
		                           ? VirtualMemory::Mode::ExecuteReadWrite
		                           : VirtualMemory::Mode::ReadWrite;
		if (m_backing->MapFixed(vaddr, size, backing_offset, host_mode, failure_reason)) {
			if (!replacing) {
				EXIT_IF(!AddMappedUnlocked(vaddr, size, MappingType::Backing));
			}
			return true;
		}
		if (!replacing) {
			AddFreeUnlocked(vaddr, size);
		}
		return false;
	}

	bool UnmapBacking(uint64_t vaddr, uint64_t size) {
		bool unmapped = false;
		{
			DiagLockGuard lock(m_mutex, __func__);
			bool            placeholder_preserved = false;
			if (ContainsMappedUnlocked(vaddr, size, MappingType::Backing) &&
			    m_backing->Unmap(vaddr, size, &placeholder_preserved) && placeholder_preserved) {
				EXIT_IF(!RemoveMappedUnlocked(vaddr, size, MappingType::Backing));
				AddFreeUnlocked(vaddr, size);
				unmapped = true;
			}
		}
		// Outside the lock: the page tracker protects through it (ProtectTransient).
		ResyncRemappedViews();
		return unmapped;
	}

	uint64_t ReserveAligned(uint64_t search_addr, uint64_t size, uint64_t alignment) {
		if (size == 0) {
			return 0;
		}
		alignment = std::max<uint64_t>(alignment != 0 ? alignment : PageSize(), PageSize());
		DiagLockGuard lock(m_mutex, __func__);
		if (search_addr == 0) {
			auto addr = FindFreeAlignedUnlocked(HOST_SYSTEM_MANAGED_MIN,
			                                    HOST_SYSTEM_MANAGED_MAX + 1u, size, alignment);
			return addr != 0 ? addr
			                 : FindFreeAlignedUnlocked(HOST_USER_MIN, HOST_USER_MAX + 1u, size,
			                                           alignment);
		}
		return FindFreeAlignedUnlocked(search_addr, HOST_USER_MAX + 1u, size, alignment);
	}

	uint64_t FindFreeAligned(uint64_t search_start, uint64_t search_end, uint64_t size,
	                         uint64_t alignment) {
		if (size == 0 || alignment == 0) {
			return 0;
		}
		alignment = std::max<uint64_t>(alignment, PageSize());
		DiagLockGuard lock(m_mutex, __func__);
		return FindFreeAlignedUnlocked(search_start, search_end, size, alignment);
	}

	bool ReserveFixed(uint64_t vaddr, uint64_t size) {
		if (vaddr == 0 || size == 0 || !IsPageAligned(vaddr) || !IsPageAligned(size)) {
			return false;
		}
		DiagLockGuard lock(m_mutex, __func__);
		return FindContaining(vaddr, size) != m_free.end();
	}

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
	bool TestContainsFree(uint64_t vaddr, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);
		return FindContaining(vaddr, size) != m_free.end();
	}
#endif

	bool ReleaseFree(uint64_t vaddr, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);
		return FindContaining(vaddr, size) != m_free.end();
	}

	bool Commit(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		DiagLockGuard lock(m_mutex, __func__);
		if (!ConsumeUnlocked(vaddr, size)) {
			return false;
		}
		const auto host_mode = VirtualMemory::IsExecute(mode)
		                           ? VirtualMemory::Mode::ExecuteReadWrite
		                           : VirtualMemory::Mode::ReadWrite;

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		auto* ptr = VirtualAlloc2(GetCurrentProcess(), reinterpret_cast<void*>(vaddr), size,
		                          MEM_RESERVE | MEM_COMMIT | MEM_REPLACE_PLACEHOLDER,
		                          GetProtect(host_mode), nullptr, 0);
		if (ptr == nullptr || reinterpret_cast<uint64_t>(ptr) != vaddr) {
			if (ptr != nullptr) {
				VirtualFree(ptr, 0, MEM_RELEASE);
			}
			AddFreeUnlocked(vaddr, size);
			return false;
		}
		EXIT_IF(!AddMappedUnlocked(vaddr, size, MappingType::Private));
		return true;
#else
		if (VirtualMemory::Protect(vaddr, size, host_mode)) {
			EXIT_IF(!AddMappedUnlocked(vaddr, size, MappingType::Private));
			return true;
		}
		AddFreeUnlocked(vaddr, size);
		return false;
#endif
	}

	bool ReleaseCommitted(uint64_t vaddr, uint64_t size) {
		if (vaddr == 0 || size == 0 || !IsPageAligned(vaddr) || !IsPageAligned(size)) {
			return false;
		}
		DiagLockGuard lock(m_mutex, __func__);
		if (!ContainsMappedUnlocked(vaddr, size, MappingType::Private)) {
			return false;
		}
		const auto end     = vaddr + size;
		auto       current = vaddr;
		std::vector<std::pair<uint64_t, uint64_t>> regions;
		while (current < end) {
			const auto it       = FindMappedContainingUnlocked(current);
			const auto part_end = std::min(end, it->second.vaddr + it->second.size);
			regions.emplace_back(current, part_end - current);
			current = part_end;
		}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		for (const auto& [region_vaddr, region_size]: regions) {
			EXIT_IF(VirtualFree(reinterpret_cast<void*>(region_vaddr), region_size,
			                    MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) == 0);
		}
		// ReleaseCommitted also publishes the aggregate span as one logical free range.
		EXIT_IF(regions.size() > 1 && !CoalescePlaceholders(vaddr, size));
#else
		for (const auto& [region_vaddr, region_size]: regions) {
			RestorePlaceholder(region_vaddr, region_size);
		}
#endif
		EXIT_IF(!RemoveMappedUnlocked(vaddr, size, MappingType::Private));
		AddFreeUnlocked(vaddr, size);
		return true;
	}

	bool SelfTest() {
		const auto addr = ReserveAligned(0, PageSize(), PageSize());
		if (addr == 0) {
			LOGF_COLOR(Log::Color::Red,
			           "\t guest address-space self-test: 16 KiB range unavailable\n");
			return false;
		}
		if (!Commit(addr, PageSize(), VirtualMemory::Mode::ReadWrite)) {
			LOGF_COLOR(Log::Color::Red, "\t guest address-space self-test: commit failed\n");
			return false;
		}

		auto* ptr = reinterpret_cast<uint64_t*>(addr);
		*ptr      = 0x4b59545950484f4cull; // "KYTYPHOL"

		if (!ReleaseCommitted(addr, PageSize())) {
			LOGF_COLOR(Log::Color::Red,
			           "\t guest address-space self-test: release-committed failed\n");
			return false;
		}

		LOGF_COLOR(Log::Color::Green, "\t guest address-space self-test: ok\n");
		return true;
	}

private:
	enum class MappingType { Backing, Private };

	struct MappedRegion {
		uint64_t    vaddr = 0;
		uint64_t    size  = 0;
		MappingType type  = MappingType::Private;
	};

	static constexpr uint64_t PageSize() { return 0x4000; }

	static uint64_t AlignUp(uint64_t value, uint64_t alignment) {
		if (alignment == 0) {
			return 0;
		}
		const auto remainder = value % alignment;
		const auto increment = (remainder != 0 ? alignment - remainder : 0);
		return increment <= UINT64_MAX - value ? value + increment : 0;
	}

	static uint64_t AlignDown(uint64_t value, uint64_t alignment) {
		return value & ~(alignment - 1u);
	}

	[[nodiscard]] static bool IsPageAligned(uint64_t value) {
		return (value & (PageSize() - 1u)) == 0;
	}

	[[nodiscard]] bool IsGranularityAligned(uint64_t value) const {
		return (value & (m_granularity - 1u)) == 0;
	}

	bool ProtectMappedUnlocked(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		const auto end = vaddr + size;
		auto       it  = m_mapped.upper_bound(vaddr);
		if (it != m_mapped.begin()) {
			--it;
		}
		for (; it != m_mapped.end() && it->second.vaddr < end; ++it) {
			const auto& region      = it->second;
			const auto  range_start = std::max(vaddr, region.vaddr);
			const auto  range_end   = std::min(end, region.vaddr + region.size);
			if (range_start < range_end &&
			    !VirtualMemory::Protect(range_start, range_end - range_start, mode)) {
				return false;
			}
		}
		return true;
	}

	bool ConsumeUnlocked(uint64_t vaddr, uint64_t size) {
		auto it = FindContaining(vaddr, size);
		if (it == m_free.end() || !SplitUnlocked(it, vaddr, size)) {
			return false;
		}
		it = m_free.find(vaddr);
		if (it == m_free.end() || it->second != size) {
			return false;
		}
		m_free.erase(it);
		return true;
	}

	std::map<uint64_t, MappedRegion>::iterator FindMappedContainingUnlocked(uint64_t vaddr) {
		auto next = m_mapped.upper_bound(vaddr);
		if (next == m_mapped.begin()) {
			return m_mapped.end();
		}
		auto it = std::prev(next);
		return vaddr < it->second.vaddr + it->second.size ? it : m_mapped.end();
	}

	bool ContainsMappedUnlocked(uint64_t vaddr, uint64_t size, MappingType type) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		const auto end     = vaddr + size;
		auto       current = vaddr;
		while (current < end) {
			const auto it = FindMappedContainingUnlocked(current);
			if (it == m_mapped.end() || it->second.type != type) {
				return false;
			}
			current = std::min(end, it->second.vaddr + it->second.size);
		}
		return true;
	}

	bool AddMappedUnlocked(uint64_t vaddr, uint64_t size, MappingType type) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		const auto end  = vaddr + size;
		auto       next = m_mapped.lower_bound(vaddr);
		if (next != m_mapped.end() && next->second.vaddr < end) {
			return false;
		}
		if (next != m_mapped.begin()) {
			const auto& previous = std::prev(next)->second;
			if (previous.vaddr + previous.size > vaddr) {
				return false;
			}
		}
		return m_mapped.emplace(vaddr, MappedRegion {vaddr, size, type}).second;
	}

	bool RemoveMappedUnlocked(uint64_t vaddr, uint64_t size, MappingType type) {
		if (!ContainsMappedUnlocked(vaddr, size, type)) {
			return false;
		}
		const auto end     = vaddr + size;
		auto       current = vaddr;
		while (current < end) {
			auto       it       = FindMappedContainingUnlocked(current);
			const auto original = it->second;
			const auto part_end = std::min(end, original.vaddr + original.size);
			m_mapped.erase(it);
			if (original.vaddr < current) {
				const auto left_size = current - original.vaddr;
				EXIT_IF(!AddMappedUnlocked(original.vaddr, left_size, original.type));
			}
			if (part_end < original.vaddr + original.size) {
				const auto right_size = original.vaddr + original.size - part_end;
				EXIT_IF(!AddMappedUnlocked(part_end, right_size, original.type));
			}
			current = part_end;
		}
		return true;
	}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	static DWORD GetProtect(VirtualMemory::Mode mode) {
		switch (mode) {
			case VirtualMemory::Mode::Read: return PAGE_READONLY;
			case VirtualMemory::Mode::Write:
			case VirtualMemory::Mode::ReadWrite: return PAGE_READWRITE;
			case VirtualMemory::Mode::Execute: return PAGE_EXECUTE;
			case VirtualMemory::Mode::ExecuteRead: return PAGE_EXECUTE_READ;
			case VirtualMemory::Mode::ExecuteWrite:
			case VirtualMemory::Mode::ExecuteReadWrite: return PAGE_EXECUTE_READWRITE;
			case VirtualMemory::Mode::NoAccess:
			default: return PAGE_NOACCESS;
		}
	}
#endif

	// [dlss] Streamline (DLSS super resolution --pssr-upscaler DLSS, or DLSS frame generation KYTY_FRAMEGEN_BACKEND=dlssg):
	// NVIDIA's NGX / optical-flow interop reserves ~44 GiB of host address space BELOW 1 TiB while vkCreateDevice runs.
	// The guest reservation took 0x10_0000_0000..0xfc_0000_0000 whole, so the driver returned VK_ERROR_INITIALIZATION_FAILED
	// (Streamline wrapper.cpp:969, RTX 5080, log dlss-createdevice-fail.log; the same device without Streamline: ok).
	// Demon's Souls' fix (tj/tirones-gpu memoryAddressSpace.inc, issues #32/#45): the guest's user range stops at
	// 0x80_0000_0000 and 64 GiB right above it stay free until the device is made (ReleaseFrameGenAddressHole).
	// KYTY_RESERVE_CEILING=<hex> overrides the ceiling (0 = none).
	static bool StreamlineWanted() {
		// Same condition Dlssg::Init uses to load sl.interposer (dlssg.cpp): NOT tied to --trinity, so the TAA-upscale
		// path in PS5 base mode (KYTY_WOLV_UPSCALE_TAA, d61bf58) also gets the ceiling and the hole.
		if (Config::UpscalersEnabled() && Config::GetPssrUpscaler() == Config::PssrUpscaler::DLSS) return true;
		const char* backend = std::getenv("KYTY_FRAMEGEN_BACKEND");
		return backend != nullptr && (std::strcmp(backend, "dlssg") == 0 || std::strcmp(backend, "dlss") == 0);
	}

public:
	static constexpr uint64_t FrameGenHoleSize = 64ull << 30u;
	void*                     m_frame_gen_hole = nullptr;
	void                      ReleaseFrameGenHole() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (m_frame_gen_hole != nullptr) {
			VirtualFree(m_frame_gen_hole, 0, MEM_RELEASE);
			std::fprintf(stderr, "[dlss] hueco de direcciones para Streamline/NGX liberado: 0x%016" PRIx64 " (+64 GiB)\n",
			             reinterpret_cast<uint64_t>(m_frame_gen_hole));
			m_frame_gen_hole = nullptr;
		}
#endif
	}

private:
	void ReserveGuestRegions() {
		uint64_t user_end = HOST_USER_MAX + 1u;
		uint64_t ceiling  = 0;
		if (const char* value = std::getenv("KYTY_RESERVE_CEILING"); value != nullptr && *value != '\0') {
			ceiling = std::strtoull(value, nullptr, 16);
		} else if (StreamlineWanted()) {
			ceiling = 0x8000000000ull;
		}
		if (ceiling != 0) user_end = std::clamp<uint64_t>(ceiling, HOST_USER_MIN + 0x1000000000ull, user_end);
		const std::array<std::pair<uint64_t, uint64_t>, 3> regions {{
		    {HOST_SYSTEM_MANAGED_MIN, HOST_SYSTEM_RESERVED_MAX + 1u},
		    {HOST_USER_MIN, user_end},
		    {kExtendedMemoryBase, kExtendedMemoryBase + kExtendedMemorySize},
		}};
		if (ceiling != 0) {
			std::fprintf(stderr, "[dlss] espacio del invitado: rango de usuario hasta 0x%016" PRIx64
			                     " (techo para Streamline/NGX%s), el resto bajo 1 TiB queda libre para el driver\n",
			             user_end, StreamlineWanted() ? "" : ", KYTY_RESERVE_CEILING");
		}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		constexpr uint64_t MinimumRegionSize = 0x1000000;
		const auto         process           = GetCurrentProcess();
		if (StreamlineWanted() && user_end <= (uint64_t {1} << 40u) - FrameGenHoleSize) {
			const char* hole = std::getenv("KYTY_FG_ADDRESS_HOLE");
			if (hole == nullptr || *hole != '0') {
				m_frame_gen_hole = VirtualAlloc(reinterpret_cast<void*>(user_end), FrameGenHoleSize, MEM_RESERVE, PAGE_NOACCESS);
				std::fprintf(stderr, "[dlss] hueco de 64 GiB sobre el invitado reservado hasta vkCreateDevice: %s\n",
				             m_frame_gen_hole != nullptr ? "si" : "no (ocupado)");
			}
		}
		for (const auto& [guest_start, guest_end]: regions) {
			auto next_addr = guest_start;
			while (next_addr < guest_end) {
				MEMORY_BASIC_INFORMATION info {};
				if (VirtualQuery(reinterpret_cast<const void*>(next_addr), &info, sizeof(info)) == 0) {
					EXIT("failed to inspect guest address space at 0x%016" PRIx64 "\n", next_addr);
				}

				const auto region_base = reinterpret_cast<uint64_t>(info.BaseAddress);
				const auto region_end = std::min<uint64_t>(
				    guest_end, region_base + static_cast<uint64_t>(info.RegionSize));
				const auto reserve_start =
				    AlignUp(std::max(region_base, guest_start), m_granularity);
				const auto reserve_end = AlignDown(region_end, m_granularity);

				if (info.State == MEM_FREE && reserve_end > reserve_start &&
				    reserve_end - reserve_start > MinimumRegionSize) {
					auto* ptr = VirtualAlloc2(
					    process, reinterpret_cast<void*>(reserve_start), reserve_end - reserve_start,
					    MEM_RESERVE | MEM_RESERVE_PLACEHOLDER, PAGE_NOACCESS, nullptr, 0);
					if (reinterpret_cast<uint64_t>(ptr) != reserve_start) {
						EXIT("failed to reserve guest address space at 0x%016" PRIx64
						     ", size 0x%016" PRIx64 "\n",
						     reserve_start, reserve_end - reserve_start);
					}
					AddFreeUnlocked(reserve_start, reserve_end - reserve_start);
					m_owned.emplace_back(reserve_start, reserve_end - reserve_start);
				}

				if (region_end <= next_addr) {
					EXIT("guest address-space scan did not advance at 0x%016" PRIx64 "\n", next_addr);
				}
				next_addr = region_end;
			}
		}
#else
#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX && !defined(__APPLE__)
		std::vector<std::pair<uint64_t, uint64_t>> occupied;
		FILE*                                      maps = fopen("/proc/self/maps", "r");
		EXIT_IF(maps == nullptr);

		char line[512];
		while (fgets(line, sizeof(line), maps) != nullptr) {
			unsigned long long mapping_start = 0;
			unsigned long long mapping_end   = 0;
			if (sscanf(line, "%llx-%llx", &mapping_start, &mapping_end) == 2) {
				occupied.emplace_back(static_cast<uint64_t>(mapping_start),
				                      static_cast<uint64_t>(mapping_end));
			}
		}
		fclose(maps);

		auto reserve_range = [this](uint64_t start, uint64_t end) {
			start = AlignUp(start, PageSize());
			end   = AlignDown(end, PageSize());
			if (start == 0 || end <= start) {
				return;
			}

			const auto size = end - start;
			int        flags = MAP_PRIVATE | MAP_ANON | MAP_NORESERVE;
#if defined(KYTY_LINKED_GUEST_ADDRESS_SPACE)
			flags |= MAP_FIXED;
#elif defined(MAP_FIXED_NOREPLACE)
			flags |= MAP_FIXED_NOREPLACE;
#endif

			void* ptr = mmap(reinterpret_cast<void*>(start), size, PROT_NONE, flags, -1, 0);
			if (ptr == MAP_FAILED || reinterpret_cast<uint64_t>(ptr) != start) {
				if (ptr != MAP_FAILED) {
					munmap(ptr, size);
				}
				return;
			}

			AddFreeUnlocked(start, size);
			m_owned.emplace_back(start, size);
		};

		for (const auto& [region_start, region_end]: regions) {
			auto current = region_start;

			for (const auto& [mapping_start, mapping_end]: occupied) {
				if (mapping_end <= current) {
					continue;
				}
				if (mapping_start >= region_end) {
					break;
				}

				if (mapping_start > current) {
					reserve_range(current, std::min(mapping_start, region_end));
				}

				current = std::max(current, mapping_end);
				if (current >= region_end) {
					break;
				}
			}

			if (current < region_end) {
				reserve_range(current, region_end);
			}
		}
#else
		for (const auto& [start, end]: regions) {
			int flags = MAP_PRIVATE | MAP_ANON | MAP_NORESERVE;
#if defined(KYTY_LINKED_GUEST_ADDRESS_SPACE)
			flags |= MAP_FIXED;
#elif defined(MAP_FIXED_NOREPLACE)
			flags |= MAP_FIXED_NOREPLACE;
#endif
			void* ptr = mmap(reinterpret_cast<void*>(start), end - start, PROT_NONE, flags, -1, 0);
			if (ptr == MAP_FAILED || reinterpret_cast<uint64_t>(ptr) != start) {
				if (ptr != MAP_FAILED) {
					munmap(ptr, end - start);
				}
				EXIT("failed to reserve guest address space at 0x%016" PRIx64
				     ", size 0x%016" PRIx64 "\n",
				     start, end - start);
			}
			AddFreeUnlocked(start, end - start);
			m_owned.emplace_back(start, end - start);
		}
#endif
#endif
	}

	uint64_t FindFreeAlignedUnlocked(uint64_t search_start, uint64_t search_end, uint64_t size,
	                                 uint64_t alignment) {
		if (search_start >= search_end || size > search_end - search_start) {
			return 0;
		}
		for (const auto& [base, range_size]: m_free) {
			const auto candidate = AlignUp(std::max(base, search_start), alignment);
			if (candidate < search_end && size <= search_end - candidate &&
			    GuestFreeRangeContains(base, range_size, candidate, size)) {
				return candidate;
			}
		}
		return 0;
	}

	std::map<uint64_t, uint64_t>::iterator FindContaining(uint64_t vaddr, uint64_t size) {
		auto next = m_free.upper_bound(vaddr);
		if (next == m_free.begin()) {
			return m_free.end();
		}
		auto it  = std::prev(next);
		auto end = it->first + it->second;
		return (vaddr >= it->first && vaddr + size <= end ? it : m_free.end());
	}

	bool SplitUnlocked(std::map<uint64_t, uint64_t>::iterator it, uint64_t vaddr, uint64_t size) {
		const auto base = it->first;
		const auto end  = it->first + it->second;
		if (base == vaddr && end == vaddr + size) {
			return true;
		}

		if (base != vaddr) {
			const auto left_size = vaddr - base;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
			if (VirtualFree(reinterpret_cast<void*>(base), left_size,
			                MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) == 0) {
				LOGF_COLOR(Log::Color::Red,
				           "\t guest placeholder split failed: base=0x%016" PRIx64
				           " size=0x%016" PRIx64 " requested=0x%016" PRIx64
				           " request_size=0x%016" PRIx64 " error=0x%08" PRIx32 "\n",
				           base, end - base, vaddr, size, static_cast<uint32_t>(GetLastError()));
				return false;
			}
#endif
			it->second = left_size;
			it         = m_free.emplace(vaddr, end - vaddr).first;
		}

		if (it->second != size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
			if (VirtualFree(reinterpret_cast<void*>(it->first), size,
			                MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) == 0) {
				LOGF_COLOR(Log::Color::Red,
				           "\t guest placeholder split failed: base=0x%016" PRIx64
				           " size=0x%016" PRIx64 " requested=0x%016" PRIx64
				           " request_size=0x%016" PRIx64 " error=0x%08" PRIx32 "\n",
				           it->first, it->second, vaddr, size,
				           static_cast<uint32_t>(GetLastError()));
				return false;
			}
#endif
			const auto right_start = it->first + size;
			const auto right_size  = it->second - size;
			it->second             = size;
			m_free.emplace(right_start, right_size);
		}

		return true;
	}

	void AddFreeUnlocked(uint64_t vaddr, uint64_t size) {
		if (vaddr == 0 || size == 0) {
			return;
		}
		auto [it, inserted] = m_free.emplace(vaddr, size);
		if (!inserted) {
			it->second = size;
		}

		auto base = it->first;
		auto end  = it->first + it->second;

		auto first = it;
		while (first != m_free.begin()) {
			auto prev = std::prev(first);
			if (prev->first + prev->second != base) {
				break;
			}
			base  = prev->first;
			first = prev;
		}

		auto last = std::next(it);
		while (last != m_free.end() && end == last->first) {
			end  = last->first + last->second;
			last = std::next(last);
		}

		if (base != it->first || end != it->first + it->second) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
			if (CoalescePlaceholders(base, end - base)) {
				m_free.erase(first, last);
				m_free.emplace(base, end - base);
			}
#else
			m_free.erase(first, last);
			m_free.emplace(base, end - base);
#endif
		}
	}

	void RestorePlaceholder(uint64_t vaddr, uint64_t size) {
#if KYTY_PLATFORM != KYTY_PLATFORM_WINDOWS
		// The address remains owned for the process lifetime; MAP_FIXED only replaces one of our
		// mappings and never acquires a new guest address.
		void* ptr = mmap(reinterpret_cast<void*>(vaddr), size, PROT_NONE,
		                 MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
		EXIT_IF(ptr == MAP_FAILED || reinterpret_cast<uint64_t>(ptr) != vaddr);
#else
		(void)vaddr;
		(void)size;
#endif
	}

	DiagMutex                                  m_mutex {"address space"};
	std::map<uint64_t, uint64_t>               m_free;
	std::map<uint64_t, MappedRegion>            m_mapped;
	std::vector<std::pair<uint64_t, uint64_t>> m_owned;
	uint64_t                                   m_granularity = 0x10000;
	GuestBackingStore*                         m_backing     = nullptr;
};
