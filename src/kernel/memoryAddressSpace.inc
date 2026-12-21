// Internal memory address-space helpers included by memory.cpp.
// Kept in the same translation unit because they depend on memory.cpp-local helpers.

static constexpr uint64_t HOST_SYSTEM_MANAGED_MIN  = 0x0000040000ull;
static constexpr uint64_t HOST_SYSTEM_MANAGED_MAX  = 0x07ffffbfffull;
static constexpr uint64_t HOST_SYSTEM_RESERVED_MIN = HOST_SYSTEM_MANAGED_MAX + 1u;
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

// A live switch's value, -1 (its default) meaning `on4` under KYTY_SPECULATE=4 and 0 otherwise. (Every platform's:
// KernelBatchMap2 reads it.)
static int64_t ModeFourDefault(const std::atomic<int64_t>& value, int64_t on4) {
	const auto v = value.load(std::memory_order_relaxed);
	if (v >= 0) return v;
	return ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 ? on4 : 0;
}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
// (A placeholder split or coalesce, counted with its time: placeholder_calls, placeholder_kt.)
static bool PlaceholderFree(void* vaddr, uint64_t size, DWORD type) {
	const auto start = __rdtsc();
	const bool done  = VirtualFree(vaddr, size, type) != 0;
	LiveCounters::Add(LiveCounters::PlaceholderCalls);
	LiveCounters::Add(LiveCounters::PlaceholderKt, (__rdtsc() - start) >> 10u);
	return done;
}

static bool CoalescePlaceholders(uint64_t vaddr, uint64_t size) {
	return size != 0 && PlaceholderFree(reinterpret_cast<void*>(vaddr), size, MEM_RELEASE | MEM_COALESCE_PLACEHOLDERS);
}

// Kyty.Trim's trim of a parked range: GuestAddressSpace::TrimParked while the address space lives (below).
static void TrimParkedRange(uint64_t vaddr, uint64_t size);
// (trim_idle's bound: the bytes queued for Kyty.Trim not trimmed yet; over live trim_idle_cap_mb, 2048 the default, a chunk
// no longer waits for the GPU thread's idle, which a stretch with the GPU thread always busy never gives.)
static std::atomic<uint64_t> g_trim_backlog_bytes {0};
// A parked whole view released off the game's thread (memory.cpp: under the guest memory operations' lock, through
// GuestAddressSpace::ReleaseParkedView).
static void ReleaseParkedView(uint64_t vaddr, uint64_t size);
static bool TryReleaseParkedView(uint64_t vaddr, uint64_t size); // (release_gate)
// KYTY_PARK_WHOLE_VIEWS (live park_whole_views; -1, the default: 50 under KYTY_SPECULATE=4, 0 otherwise; 0 off): N > 0:
// a guest unmap of a whole view (UnmapOne How::Whole, and a view emptied of its last mapping, How::Release) parks the view
// and queues its release, which Kyty.Release makes N ms later or after.
static int64_t ParkWholeViewsMs() {
	static auto& value = LiveSwitch::Find("park_whole_views", -1);
	return ModeFourDefault(value, 50);
}
// KYTY_RELEASE_GATE (live release_gate; -1, the default: on under KYTY_SPECULATE=4, off otherwise; 1 on, 0 off): a
// parked view's release starts only when no guest thread waits on the guest memory-operations lock and the lock is free.
// (It replaces a wait for the GPU thread's idle, which is when the game's job threads are busiest: in a Demon's Souls
// area transition a job thread's virtual-range reserves waited 21 ms of an 83 ms frame on releases.) Off: a due release
// is made at once.
static bool ReleaseGateOn() {
	static auto& value = LiveSwitch::Find("release_gate", -1);
	return ModeFourDefault(value, 1) != 0;
}
// (release_gate's bound, live release_gate_cap_mb, 1024 the default: with more parked than that, a release waits its turn on
// the lock as without the gate; the gate's own wait has no end while guest threads keep the lock busy.)
static uint64_t ReleaseGateCapBytes() {
	static auto& value = LiveSwitch::Find("release_gate_cap_mb", 1024);
	return static_cast<uint64_t>(std::max<int64_t>(value.load(std::memory_order_relaxed), 0)) << 20u;
}
class ParkedViewReleaser {
public:
	static void Queue(uint64_t vaddr, uint64_t size) {
		auto& r = Get();
		{
			std::lock_guard lock(r.m_mutex);
			r.m_views.push_back({vaddr, size, std::chrono::steady_clock::now()});
			r.m_parked_bytes += size;
		}
		r.m_ready.notify_one();
	}

private:
	struct View {
		uint64_t                              vaddr = 0, size = 0;
		std::chrono::steady_clock::time_point parked {};
	};
	static ParkedViewReleaser& Get() {
		static auto* releaser = new ParkedViewReleaser; // (never destroyed: its thread may outlive static destructors)
		return *releaser;
	}
	ParkedViewReleaser() {
		std::thread([this] {
			LocalPlatform::SetThreadName("Kyty.Release");
			for (;;) {
				View view {};
				{
					std::unique_lock lock(m_mutex);
					m_ready.wait(lock, [this] { return !m_views.empty(); });
					view = m_views.front();
				}
				const auto delay = std::chrono::milliseconds(std::max<int64_t>(ParkWholeViewsMs(), 1));
				std::this_thread::sleep_until(view.parked + delay);
				if (ReleaseGateOn()) {
					while (!TryReleaseParkedView(view.vaddr, view.size)) {
						bool over = false;
						{
							std::lock_guard lock(m_mutex); // (not held across the release: a guest call parking a view takes it)
							over = m_parked_bytes > ReleaseGateCapBytes();
						}
						if (over) {
							ReleaseParkedView(view.vaddr, view.size); // (the bound: queued behind the guest's calls)
							break;
						}
						std::this_thread::sleep_for(std::chrono::microseconds(200));
					}
					std::lock_guard lock(m_mutex);
					m_views.pop_front();
					m_parked_bytes -= view.size;
					continue;
				}
				ReleaseParkedView(view.vaddr, view.size);
				std::lock_guard lock(m_mutex);
				m_views.pop_front();
				m_parked_bytes -= view.size;
			}
		}).detach();
	}
	std::mutex              m_mutex;
	std::condition_variable m_ready;
	std::deque<View>        m_views;
	uint64_t                m_parked_bytes = 0; // (release_gate's bound)
};

// Ranges parked in their views (GuestBackingStore::UnmapOne) taken out of the working set by a thread of its own: mapped,
// their pages stayed counted in use (~1.5 GB of the game's freed streaming memory at a time), and dropping them costs
// ~0.5 us per 4 KiB page (VirtualUnlock on pages not locked), which the game's threads no longer pay. Harmless when late:
// on a range unmapped meanwhile it fails, a range mapped again has its pages faulted back in.
class ParkedRangeTrimmer {
public:
	static void Trim(uint64_t vaddr, uint64_t size) {
		// KYTY_WORKING_SET_TRIM=0 (a test; the launcher's Experimental "Keep memory resident"): none, parked ranges and the
		// texture offload's guest pages (TrimGuestRange) left to Windows: ~1.5 GB more in use on a 16 GB PC. These trims
		// take guest pages out of the working set, as Windows had done with the page of the MEMORY_MANAGEMENT blue screen's
		// stack (KeepResident, memory.cpp).
		static const bool off = [] {
			const char* value = std::getenv("KYTY_WORKING_SET_TRIM");
			return value != nullptr && value[0] == '0';
		}();
		if (off) return;
		static auto* trimmer = new ParkedRangeTrimmer; // (never destroyed: its thread may outlive static destructors)
		{
			std::lock_guard lock(trimmer->m_mutex);
			trimmer->m_ranges.emplace_back(vaddr, size);
		}
		g_trim_backlog_bytes.fetch_add(size, std::memory_order_relaxed);
		trimmer->m_ready.notify_one();
	}

private:
	ParkedRangeTrimmer() {
		std::thread([this] {
			LocalPlatform::SetThreadName("Kyty.Trim");
			SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
			std::vector<std::pair<uint64_t, uint64_t>> ranges;
			for (;;) {
				{
					std::unique_lock lock(m_mutex);
					m_ready.wait(lock, [this] { return !m_ranges.empty(); });
					ranges.swap(m_ranges);
				}
				for (const auto& [vaddr, size]: ranges) {
					TrimParkedRange(vaddr, size);
					g_trim_backlog_bytes.fetch_sub(size, std::memory_order_relaxed);
				}
				ranges.clear();
			}
		}).detach();
	}
	std::mutex                                 m_mutex;
	std::condition_variable                    m_ready;
	std::vector<std::pair<uint64_t, uint64_t>> m_ranges;
};
#endif

// KYTY_SPEC_BACKING_RANGE_LOCK (live spec_backing_range_lock; on under KYTY_SPECULATE=4, 0 otherwise: mode-toggle.h): a
// locked backing read (TryTransferBacking's reader: TryReadBacking, TryReadBackingToHost's reads over 64 KiB) that one
// mapping covers holds a host read slot narrowed to its backing pages (BackingReadTransaction, as the small lock-free
// reads do) instead of both writers' mutexes for its copy: a writer of other pages no longer waits for the whole copy (a
// 320 MiB upload source read held them 27 ms at boot, the GPU thread's 8-byte label behind it). The sparse reader
// (TryReadSparseBacking: a partly unmapped span, the upload worker's image staging of a streamed texture pool) the same
// way, a mapping's piece at a time, in address order, the map lock held throughout; a piece whose slot is not had takes
// both mutexes for that piece alone.
// Exact: the reader's hold protects its bytes from a write while it copies them, and nothing else. The shared map lock
// (taken first, as before) keeps the mapping and so its backing bytes fixed; every writer of backing bytes publishes its
// pages and waits for any slot over them before it writes (DataWriteFence: the data writers, TryTransferBacking; the
// CPU-owned writers, TryWriteCpuBacking; zeroing and mapping changes hold the map lock exclusively and wait for every
// slot, BackingWriteFence), and the reader publishes its pages before it checks the writers' (Narrow: a write under way
// over them, it falls back to the mutexes), both sides sequentially consistent, so one sees the other. A data write over
// several mappings is fenced a piece at a time, so through an alias the reader's bytes may span two of its pieces: such a
// write publishes its pieces' hull for its whole length, and a range reader whose pages the hull covers takes the mutexes,
// which that writer holds throughout (ClearOfSpanWrite): it sees the write all or none. The sparse reader has each piece
// all or none; a write may be seen in some of its pieces and not in others, as by the multi-piece image copies and the
// small lock-free reads. A writer over a range reader's pages waits for its copy in the fence, spinning ~50 us and then
// asleep until a reader releases its slot (DataWriteFence; with the switch on every reader's release wakes it). Off,
// or not taken (no free slot, a write under way, several mappings): both mutexes, as before.
static bool BackingRangeLockOn() {
	static auto& on = LiveSwitch::Find("spec_backing_range_lock", ModeToggle::Default("spec_backing_range_lock"));
	return on.load(std::memory_order_relaxed) != 0;
}

// The view a partial unmap maps again, from its unmap to the end of UnmapBacking (InRemapWindow).
static std::atomic<uint64_t> g_remap_window_begin {0};
static std::atomic<uint64_t> g_remap_window_end {0};

// Guest ranges that still hold their data, mapped again: the neighbours of a partly unmapped view (a Windows view
// cannot be split, so the whole view is unmapped and its remaining parts mapped again) and views an unmap rolled back.
// Each gets the GPU trackers' protection of its watched pages before it is published
// (GuestBackingStore::ProtectRemapped); counted here for LiveCounters::RemappedViews.
thread_local uint32_t g_remapped_count = 0;
static void NoteRemapped() {
	++g_remapped_count;
}

// Backing aliases bypass guest page protection. Invalidate hoisted preparation
// across every such write and mapping/protection mutation on every host OS.
struct GuestBackingMutation {
	Graphics::GpuResourceManager* resources = g_gpu_resources;
	GuestBackingMutation() { if (resources) resources->BeginAliasWrite(); }
	~GuestBackingMutation() { if (resources) resources->EndAliasWrite(); }
};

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
		// (KYTY_NATIVE_MEMORY, local/native-memory.h: SEC_RESERVE, committed by 64 KiB as the game maps; the one view the
		// weave reads stays the same.)
		const bool native = NativeMemory::Requested();
		m_handle = CreateFileMappingA(
		    INVALID_HANDLE_VALUE, nullptr, PAGE_EXECUTE_READWRITE | (native ? SEC_RESERVE : SEC_COMMIT),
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
		if (m_backing_base != nullptr && native) {
			m_native.Init(m_backing_base, m_size, [](void* address, uint64_t size) {
				return VirtualAlloc(address, static_cast<SIZE_T>(size), MEM_COMMIT, PAGE_READWRITE) != nullptr;
			});
			// (KYTY_COMMIT_PEREZOSO, local/native-memory.h LazyCommit: GPU memory never committed left reserved in the
			// game's view, committed at its first access; before the store is published, so the fault net sees it whole.)
			if (NativeMemory::LazyRequested()) {
				NativeMemory::LazyCommit::Os os;
				os.commit_view = [](uint64_t address, uint64_t size, uint32_t protection) {
					auto* at = reinterpret_cast<void*>(address);
					if (VirtualAlloc(at, static_cast<SIZE_T>(size), MEM_COMMIT, protection) != nullptr) return true;
					// (A protection the view takes only once committed, such as a guard: committed with no access, then
					// given it. The granule is being committed meanwhile: an access waits in the fault net.)
					DWORD old = 0;
					return VirtualAlloc(at, static_cast<SIZE_T>(size), MEM_COMMIT, PAGE_NOACCESS) != nullptr &&
					       VirtualProtect(at, static_cast<SIZE_T>(size), protection, &old) != 0;
				};
				os.protect_view = [](uint64_t address, uint64_t size, uint32_t protection) {
					DWORD old = 0;
					return VirtualProtect(reinterpret_cast<void*>(address), static_cast<SIZE_T>(size), protection, &old) != 0;
				};
				os.pause = [](uint32_t spins) {
					if (spins < 64) YieldProcessor();
					else SwitchToThread();
				};
				m_lazy.Init(&m_native, os);
				m_native.SetLazy(&m_lazy);
			}
			NativeMemory::Store().store(&m_native, std::memory_order_release);
			// The fault net: an access to the alias in a granule not committed yet (a path that did not map first); with
			// KYTY_COMMIT_PEREZOSO, also the game's access to a granule its view shows reserved (no lock taken here).
			(void)AddVectoredExceptionHandler(1, [](PEXCEPTION_POINTERS info) -> LONG {
				if (info->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION ||
				    info->ExceptionRecord->NumberParameters < 2)
					return EXCEPTION_CONTINUE_SEARCH;
				auto* store = NativeMemory::Store().load(std::memory_order_acquire);
				if (store == nullptr) return EXCEPTION_CONTINUE_SEARCH;
				const auto address = static_cast<uint64_t>(info->ExceptionRecord->ExceptionInformation[1]);
				if (store->OnFault(address)) return EXCEPTION_CONTINUE_EXECUTION;
				auto* lazy = store->Lazy();
				if (lazy == nullptr) return EXCEPTION_CONTINUE_SEARCH;
				const auto base = reinterpret_cast<uint64_t>(store->Base());
				// (The emulator's view, a granule another thread committed between this fault and its handling - one it
				// was committing for the game, through the game's view: committed now, the access runs again.)
				int r = address >= base && address - base < store->Size()
				            ? (store->IsSet((address - base) / NativeMemory::Committer::Granule) ? 2 : 0)
				            : lazy->OnGuestFault(address);
				// (Out of commit: a few tries while the RAM guard and the rest of the process give some back.)
				for (int tries = 0; r == -1 && tries < 20; tries++) {
					Sleep(10);
					r = lazy->OnGuestFault(address);
				}
				if (r == 1) return EXCEPTION_CONTINUE_EXECUTION;
				if (r == 2) {
					// A granule committed lately shows the page: a fault taken while it was reserved runs again when the
					// page's protection now lets the access through (a few times at most: else it is someone else's, a
					// protection of the trackers or the texture offload).
					thread_local uint64_t last = 0;
					thread_local uint32_t times = 0;
					times = address == last ? times + 1 : 0;
					last  = address;
					MEMORY_BASIC_INFORMATION mbi {};
					const auto kind = info->ExceptionRecord->ExceptionInformation[0];
					const DWORD read  = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
					                    PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
					const DWORD write = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
					const DWORD exec  = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
					if (times < 4 &&
					    VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)) == sizeof(mbi) &&
					    mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) == 0 &&
					    (mbi.Protect & (kind == 1 ? write : kind == 8 ? exec : read)) != 0) {
						lazy->NoteRetry();
						return EXCEPTION_CONTINUE_EXECUTION;
					}
				}
				return EXCEPTION_CONTINUE_SEARCH;
			});
		}
		std::printf("[mem-nativa] %s\n",
		            m_backing_base == nullptr ? "no: la seccion de memoria del juego no se pudo crear"
		            : native ? "activa: seccion comprometida por bloques de 64 KiB al proyectar (no 12,5-13,5 GiB al arrancar); "
		                       "vista unica del emulador conservada para el weave (KYTY_NATIVE_MEMORY=0 la apaga)"
		                     : "apagada (KYTY_NATIVE_MEMORY=0): seccion comprometida entera al arrancar, como el fork");
		std::fflush(stdout);
		if (m_native.Lazy() != nullptr)
			std::printf("[compromiso] commit perezoso activo (KYTY_COMMIT_PEREZOSO=1): la memoria de GPU que la CPU no ha "
			            "tocado se queda reservada (sin compromiso ni RAM) hasta su primer acceso; linea [compromiso] cada 30 s\n");
		else if (native)
			std::printf("[compromiso] commit perezoso apagado (KYTY_COMMIT_PEREZOSO=1 lo enciende): todo lo proyectado se "
			            "compromete al proyectarlo, como antes\n");
		std::fflush(stdout);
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
		for (const auto& [base, size]: m_views) {
			UnmapViewPreservePlaceholder(reinterpret_cast<void*>(base), size);
		}
		m_views.clear();
		m_parked.clear();
		m_maps.clear();
		m_coverage.clear();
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
		m_maps.clear();
		m_coverage.clear();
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

	// Locking: m_mutex (shared) keeps the mappings stable; mapping changes take it exclusively.
	// m_data_mutex serializes the copies into and out of the backing (the write fence below
	// assumes one writer at a time), so mapping queries such as IsUniqueRange no longer wait
	// behind a GPU readback being written back into guest memory.
	// Diagnostic (live measure: backing_lock_*, backing_hold_*): the render thread's waits for
	// either lock are counted when it is contended, and how long the writers hold them.
	template <typename Lock>
	static void AcquireCounted(Lock& lock, bool write = false) {
		if (lock.try_lock()) return;
		const auto start = std::chrono::steady_clock::now();
		lock.lock();
		if (Graphics::GuestGpu::IsGpuThread()) {
			const auto us = static_cast<uint64_t>(
			    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
			LiveCounters::Add(write ? LiveCounters::BackingWriteWaits : LiveCounters::BackingLockWaits);
			LiveCounters::Add(write ? LiveCounters::BackingWriteWaitUs : LiveCounters::BackingLockWaitUs, us);
		}
	}
	std::shared_lock<std::shared_mutex> MapReadLock() {
		std::shared_lock lock(m_mutex, std::defer_lock);
		AcquireCounted(lock);
		return lock;
	}
	std::unique_lock<std::mutex> DataLock(bool write = false) {
		std::unique_lock lock(m_data_mutex, std::defer_lock);
		AcquireCounted(lock, write);
		return lock;
	}
	struct HoldTimer {
		LiveCounters::Id                      id;
		std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
		~HoldTimer() {
			LiveCounters::Add(id, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			                                              std::chrono::steady_clock::now() - start)
			                                              .count()));
		}
	};

	// Linux, the texture offload: the pages of [address, address + size) of the backing view freed
	// (a hole punched in the store's memfd: gone from every view of them, a later read gets zeros).
	// False elsewhere.
	bool DiscardPages(uint64_t address, uint64_t size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX && !defined(__APPLE__)
		const auto base = reinterpret_cast<uint64_t>(m_backing_base);
		return IsAvailable() && address >= base && RangeOk(address - base, size) &&
		       fallocate(m_fd, FALLOC_FL_PUNCH_HOLE | FALLOC_FL_KEEP_SIZE,
		                 static_cast<off_t>(address - base), static_cast<off_t>(size)) == 0;
#else
		(void)address, (void)size;
		return false;
#endif
	}

	// Linux, the file offload: the byte at `address` of the backing view in a second read-write
	// view of the store (mapped on first use), which the offload's protections of the backing view
	// leave alone. Null elsewhere.
	uint8_t* SparePointer(uint64_t address) {
#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX && !defined(__APPLE__)
		std::call_once(m_spare_once, [this] {
			if (!IsAvailable()) return;
			void* view =
			    mmap(nullptr, m_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_NORESERVE, m_fd, 0);
			if (view != MAP_FAILED) m_spare = static_cast<uint8_t*>(view);
		});
		const auto base = reinterpret_cast<uint64_t>(m_backing_base);
		return m_spare != nullptr && address >= base && address - base < m_size
		           ? m_spare + (address - base)
				   : nullptr;
#else
		(void)address;
		return nullptr;
#endif
	}

	bool ZeroRange(uint64_t backing_offset, uint64_t size) {
		GuestBackingMutation mutation;
		if (!IsAvailable() || !RangeOk(backing_offset, size)) {
			return false;
		}
		std::lock_guard lock(m_mutex);
		HoldTimer       hold {LiveCounters::BackingHoldZeroUs};
		BackingWriteFence fence(*this);
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (auto* lazy = m_native.Lazy()) {
			// (KYTY_COMMIT_PEREZOSO) A granule never committed and shown nowhere reads zeros already: not committed to
			// write them.
			constexpr uint64_t G = NativeMemory::Committer::Granule;
			for (uint64_t at = backing_offset, end = backing_offset + size; at < end;) {
				const uint64_t g = at / G, next = std::min(end, (g + 1) * G);
				if (!lazy->IdleZero(g)) {
					if (!m_native.Ensure(at, next - at)) return false;
					std::memset(m_backing_base + at, 0, next - at);
				}
				at = next;
			}
			return true;
		}
		if (!m_native.Ensure(backing_offset, size)) return false;
#endif
		std::memset(m_backing_base + backing_offset, 0, size);
		return true;
	}

	bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size) {
		GuestBackingMutation mutation;
		if (data == nullptr) {
			return false;
		}
		const auto* source = static_cast<const uint8_t*>(data);
		return TryTransferBacking<true>(vaddr, size,
		                          [source](uint8_t* backing, uint64_t data_offset, size_t bytes) {
			                          std::memcpy(backing, source + data_offset, bytes);
			                          FreshMemory::MarkBacking(reinterpret_cast<uint64_t>(backing), bytes);
		                          });
	}

	// S299 (KYTY_SELF_SERVE, Memory::TryWriteBackingNoWait): TryTransferBacking<true>'s one-mapping write that never
	// waits (its caller holds a tracker region's spin lock; LOCKS.md 3): the map lock shared and the data mutex each by
	// a try; the range in one mapping (FindContainingUnlocked: no span write, no hull); no physical byte of it mapped twice
	// (CoverageUnique: a write through an alias would show where no tracker lock is held); DataWriteFence's two-sided
	// publication with the reader slots read once (one over the pages: false, the publication cleared). The fence, the
	// data mutex and the map lock are released before it returns (the caller's unmark then takes no lock under them).
	bool TryWriteBackingNoWait(uint64_t vaddr, uint64_t size, const uint8_t* data, const BackingPart* parts, size_t count,
	                           bool dry) {
		if (data == nullptr || parts == nullptr || count == 0 || !IsAvailable() || size == 0 || UINT64_MAX - vaddr < size)
			return false;
		for (size_t i = 0; i < count; ++i)
			if (parts[i].size == 0 || parts[i].offset >= size || parts[i].size > size - parts[i].offset) return false;
		std::shared_lock map(m_mutex, std::try_to_lock);
		if (!map.owns_lock()) return false;
		MapEntry entry {};
		if (!FindContainingUnlocked(vaddr, size, &entry)) return false;
		const auto begin = entry.backing_offset + vaddr - entry.vaddr;
		if (!RangeOk(begin, size) || !CoverageUnique(begin, begin + size)) return false;
		std::unique_lock data_lock(m_data_mutex, std::try_to_lock);
		if (!data_lock.owns_lock()) return false;
		const auto pages = PackPages(begin, begin + size);
		m_data_write_pages.store(pages, std::memory_order_seq_cst);
		bool clear = true;
		for (const auto& slot: m_host_read_slots)
			if (PagesOverlap(slot.pages.load(std::memory_order_seq_cst), pages)) {
				clear = false;
				break;
			}
		if (clear && !dry) {
			// (Only a write moves the preparations' alias epoch: a decline or a dry run sends no direct draw to its
			// fallback.)
			GuestBackingMutation mutation;
			for (size_t i = 0; i < count; ++i) {
				auto* backing = m_backing_base + begin + parts[i].offset;
				std::memcpy(backing, data + parts[i].offset, parts[i].size);
				FreshMemory::MarkBacking(reinterpret_cast<uint64_t>(backing), parts[i].size);
			}
		}
		m_data_write_pages.store(0, std::memory_order_release);
		return clear;
	}

	// A write of bytes no data writer writes, such as a linear copy's into pages the CPU owns (TryWriteBacking's GPU
	// results go to GPU-owned pages only: BufferCache::WriteBackGpuOwned): its own mutex and fence, so it never waits
	// behind a data write (the render thread's linear copies waited there ~1.5 times a frame, 0.13 ms at Latria). A
	// reader excludes both kinds of writer (the slow path both mutexes, the fast one both fences). False when one
	// mapping does not cover the range.
	bool TryWriteCpuBacking(uint64_t vaddr, const void* data, uint64_t size) {
		GuestBackingMutation mutation;
		if (data == nullptr || !IsAvailable() || size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		auto            lock = MapReadLock();
		std::lock_guard cpu_lock(m_cpu_write_mutex);
		MapEntry        entry {};
		if (!FindContainingUnlocked(vaddr, size, &entry)) {
			return false;
		}
		const auto begin = entry.backing_offset + vaddr - entry.vaddr;
		if (!RangeOk(begin, size)) {
			return false;
		}
		DataWriteFence fence(*this, begin, begin + size, m_cpu_write_pages);
		std::memcpy(m_backing_base + begin, data, size);
		FreshMemory::MarkBacking(reinterpret_cast<uint64_t>(m_backing_base + begin), size);
		return true;
	}

	bool TryReadBacking(uint64_t vaddr, void* data, uint64_t size) {
		if (data == nullptr) {
			return false;
		}
		auto* destination = static_cast<uint8_t*>(data);
		// Large reads are timed: their pages are often first touched through the backing view.
		const bool large = size >= 0x10000;
		const auto start = large ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
		const bool ok    = TryTransferBacking<false>(
            vaddr, size, [destination](uint8_t* backing, uint64_t data_offset, size_t bytes) {
                std::memcpy(destination + data_offset, backing, bytes);
            });
		if (large && ok) {
			LiveCounters::Add(LiveCounters::BackingReadBytes, size);
			LiveCounters::Add(LiveCounters::BackingReadUs,
			                  static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			                                            std::chrono::steady_clock::now() - start)
			                                            .count()));
		}
		return ok;
	}

	bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size) {
		if (kyty_local_backing_read_mode.load(std::memory_order_relaxed) != 0 && IsAvailable() &&
		    data && size && size <= 0x10000 && UINT64_MAX - vaddr >= size) {
			BackingReadTransaction read(*this);
			if (read.Acquired()) {
				auto&      cached = HostReadTranslationOf(vaddr);
				const auto epoch  = RegionEpoch(vaddr);
				MapEntry   entry {};
				if (cached.epoch == epoch && GuestFreeRangeContains(cached.entry.vaddr, cached.entry.size, vaddr, size)) {
					entry = cached.entry;
				} else if (FindContainingUnlocked(vaddr, size, &entry)) {
					cached = {entry, epoch};
				}
				if (entry.size && RangeOk(entry.backing_offset + vaddr - entry.vaddr, size)) {
					const auto offset = entry.backing_offset + vaddr - entry.vaddr;
					if (read.Narrow(offset, offset + size)) {
						std::memcpy(data, m_backing_base + offset, size);
						return true;
					}
				}
			}
			// The transaction is released here, before a spanning transfer or a
			// writer-held mutex can wait.
		}
		return TryReadBacking(vaddr, data, size);
	}

#if !defined(_WIN32)
	// KYTY_WEAVE_WORKER_READS (Linux, a weave worker's unwatched reads): TryReadBackingToHost's read without
	// a reader slot, through this thread's cached translation only (TryReadBackingToHost fills it). False when it isn't
	// there, its region's epoch moved, or it doesn't cover the range: the caller reads as before. Without the slot, no
	// fence with a data, CPU-owned or zeroing write over these bytes (a read may take some bytes before it and some
	// after), and the epoch is read with no mapping change excluded (a change racing the read may give the old
	// mapping's bytes), as a plain copy on Windows has neither. The backing view is never unmapped, and protected only
	// by the texture or file offload (KYTY_TEXTURE_OFFLOAD, KYTY_FILE_OFFLOAD, off by default), whose ranges a read may
	// fault on as TryReadBackingToHost's would; otherwise no fault, no wait.
	bool TryReadBackingCached(uint64_t vaddr, void* data, uint64_t size) {
		if (kyty_local_backing_read_mode.load(std::memory_order_relaxed) == 0 || !IsAvailable() || data == nullptr ||
		    size == 0 || size > 0x10000 || UINT64_MAX - vaddr < size || (vaddr >> RegionEpochBits) >= RegionEpochCount)
			return false;
		const auto& cached = HostReadTranslationOf(vaddr);
		if (cached.entry.size == 0 || cached.epoch != RegionEpoch(vaddr) ||
		    !GuestFreeRangeContains(cached.entry.vaddr, cached.entry.size, vaddr, size))
			return false;
		const auto offset = cached.entry.backing_offset + vaddr - cached.entry.vaddr;
		if (!RangeOk(offset, size)) return false;
		std::memcpy(data, m_backing_base + offset, size);
		return true;
	}
#endif

	// The backing bytes of [vaddr, vaddr + size) when one mapping covers the range, else null.
	// The backing view lives as long as the store; unmapping only detaches the guest range.
	const uint8_t* BackingPointer(uint64_t vaddr, uint64_t size) {
		if (!IsAvailable() || size == 0 || UINT64_MAX - vaddr < size) {
			return nullptr;
		}
		MapEntry entry {};
		{
			BackingReadTransaction read(*this);
			if (read.Acquired()) {
				auto&      cached = HostReadTranslationOf(vaddr);
				const auto epoch  = RegionEpoch(vaddr);
				if (cached.epoch == epoch && GuestFreeRangeContains(cached.entry.vaddr, cached.entry.size, vaddr, size)) {
					entry = cached.entry;
				} else if (FindContainingUnlocked(vaddr, size, &entry)) {
					cached = {entry, epoch};
				}
			}
		}
		if (entry.size == 0) {
			auto lock = MapReadLock();
			if (!FindContainingUnlocked(vaddr, size, &entry)) {
				return nullptr;
			}
		}
		const auto offset = entry.backing_offset + vaddr - entry.vaddr;
		return RangeOk(offset, size) ? m_backing_base + offset : nullptr;
	}

	// The end of the mapping `vaddr` is in (0: none), through this thread's host read translations (BackingPointer's
	// lookups of the same mappings then find them there).
	uint64_t MappingEndOf(uint64_t vaddr) {
		if (!IsAvailable()) {
			return 0;
		}
		{
			BackingReadTransaction read(*this);
			if (read.Acquired()) {
				auto&      cached = HostReadTranslationOf(vaddr);
				const auto epoch  = RegionEpoch(vaddr);
				if (cached.epoch == epoch && GuestFreeRangeContains(cached.entry.vaddr, cached.entry.size, vaddr, 1)) {
					return cached.entry.vaddr + cached.entry.size;
				}
				MapEntry entry {};
				if (!FindContainingUnlocked(vaddr, 1, &entry)) return 0;
				cached = {entry, epoch};
				return entry.vaddr + entry.size;
			}
		}
		auto     lock = MapReadLock();
		MapEntry entry {};
		return FindContainingUnlocked(vaddr, 1, &entry) ? entry.vaddr + entry.size : 0;
	}

	// The backing bytes of [vaddr, vaddr + size) as one piece per guest mapping it spans, in
	// order (the pieces are contiguous in the guest range); false if a part is not mapped.
	bool BackingPieces(uint64_t vaddr, uint64_t size, std::vector<std::pair<const uint8_t*, uint64_t>>& pieces) {
		pieces.clear();
		if (!IsAvailable() || size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		auto lock = MapReadLock();
		const auto end = vaddr + size;
		for (auto current = vaddr; current < end;) {
			MapEntry entry {};
			if (!FindContainingUnlocked(current, 1, &entry)) {
				return false;
			}
			const auto bytes  = std::min(end, entry.vaddr + entry.size) - current;
			const auto offset = entry.backing_offset + current - entry.vaddr;
			if (!RangeOk(offset, bytes)) {
				return false;
			}
			pieces.emplace_back(m_backing_base + offset, bytes);
			current += bytes;
		}
		return true;
	}

	bool TryReadSparseBacking(uint64_t vaddr, void* data, uint64_t size) {
		if (!IsAvailable() || data == nullptr || size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		auto            lock      = MapReadLock();
		// KYTY_SPEC_BACKING_RANGE_LOCK: a mapping's piece at a time under a host read slot, not the mutexes below.
		if (BackingRangeLockOn() && RangeReadsArmed()) return ReadSparseRangeUnlocked(vaddr, data, size);
		auto            data_lock = DataLock();
		std::lock_guard cpu_lock(m_cpu_write_mutex);
		const auto      end   = vaddr + size;
		auto            first = m_maps.lower_bound(vaddr);
		if (first != m_maps.begin()) {
			auto previous = std::prev(first);
			if (previous->second.vaddr + previous->second.size > vaddr) {
				first = previous;
			}
		}
		for (auto mapping = first; mapping != m_maps.end() && mapping->second.vaddr < end;
		     ++mapping) {
			const auto& entry = mapping->second;
			const auto  start = std::max(vaddr, entry.vaddr);
			const auto  bytes = std::min(end, entry.vaddr + entry.size) - start;
			if (!RangeOk(entry.backing_offset + start - entry.vaddr, bytes)) {
				return false;
			}
		}

		auto* destination = static_cast<uint8_t*>(data);
		std::memset(destination, 0, size);
		for (auto mapping = first; mapping != m_maps.end() && mapping->second.vaddr < end;
		     ++mapping) {
			const auto& entry  = mapping->second;
			const auto  start  = std::max(vaddr, entry.vaddr);
			const auto  bytes  = std::min(end, entry.vaddr + entry.size) - start;
			const auto  offset = entry.backing_offset + start - entry.vaddr;
			std::memcpy(destination + start - vaddr, m_backing_base + offset, bytes);
		}
		return true;
	}

	// `protective`: a view mapped again (UnmapOne, Unmap) gets its watched pages' protection before it is published
	// (ProtectRemapped; the caller holds the address-space lock).
	bool MapExistingPlaceholderFixed(uint64_t vaddr, uint64_t size, uint64_t backing_offset,
	                                 VirtualMemory::Mode mode,
	                                 FailureReason*      failure_reason = nullptr, bool protective = false) {
		GuestBackingMutation mutation;
		if (!IsAvailable() || !RangeOk(backing_offset, size)) {
			SetFailure(failure_reason, !IsAvailable() ? FailureReason::BackingUnavailable
			                                          : FailureReason::PhysicalRangeOutOfBounds);
			return false;
		}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		void* mapped = ReplacePlaceholderView(vaddr, size, backing_offset, mode, failure_reason);
		if (mapped == nullptr || reinterpret_cast<uint64_t>(mapped) != vaddr) {
			if (mapped != nullptr) {
				UnmapViewPreservePlaceholder(mapped, size);
				SetFailure(failure_reason, FailureReason::WrongHostAddress);
			}
			return false;
		}
		if (protective) ProtectRemapped(vaddr, size, mode);

		{
			std::lock_guard lock(m_mutex);
			HoldTimer hold {LiveCounters::BackingHoldMapUs};
			BackingWriteFence fence(*this);
			InvalidateMappingLookup();
			EXIT_IF(!MapsEmplace(MapEntry {vaddr, size, backing_offset, mode}));
			EXIT_IF(!m_views.emplace(vaddr, size).second);
		}
		SetFailure(failure_reason, FailureReason::None);
		return true;
#else
		(void)protective;
		void* mapped = MapView(vaddr, size, backing_offset, mode, failure_reason);
		if (mapped == nullptr || reinterpret_cast<uint64_t>(mapped) != vaddr) {
			return false;
		}
		{
			std::lock_guard lock(m_mutex);
			HoldTimer hold {LiveCounters::BackingHoldMapUs};
			BackingWriteFence fence(*this);
			InvalidateMappingLookup();
			EXIT_IF(!MapsEmplace(MapEntry {vaddr, size, backing_offset, mode}));
		}
		SetFailure(failure_reason, FailureReason::None);
		return true;
#endif
	}

	// [vaddr, vaddr + size) unmapped. The ranges that became free placeholders (each one placeholder) are appended to
	// `freed`: on Windows a range left parked in its view is none, and a view released whole frees its parked ranges too.
	bool Unmap(uint64_t vaddr, uint64_t size, bool* placeholder_preserved,
	           std::vector<std::pair<uint64_t, uint64_t>>* freed) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		if (placeholder_preserved != nullptr) {
			*placeholder_preserved = false;
		}

		const auto            end = vaddr + size;
		std::vector<MapEntry> targets;
		{
			std::lock_guard lock(m_mutex);
			HoldTimer hold {LiveCounters::BackingHoldMapUs};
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
		const auto freed_before = freed->size();
		bool       parked       = false;
		for (const auto& entry: targets) {
			bool part_placeholder_preserved = false;
			bool part_parked                = false;
			if (!UnmapOne(entry.vaddr, entry.size, &part_placeholder_preserved, freed, &part_parked)) {
				// (A part parked in its view or released with it is not given back: those fail only fatally.)
				EXIT_IF(parked);
				for (auto it = removed.rbegin(); it != removed.rend(); ++it) {
					EXIT_IF(!MapExistingPlaceholderFixed(it->vaddr, it->size, it->backing_offset,
					                                     it->mode, nullptr, true));
					NoteRemapped();
				}
				freed->resize(freed_before);
				if (placeholder_preserved != nullptr) {
					*placeholder_preserved = false;
				}
				return false;
			}
			EXIT_IF(!part_placeholder_preserved);
			parked = parked || part_parked;
			removed.push_back(entry);
		}

		if (placeholder_preserved != nullptr) {
			*placeholder_preserved = true;
		}
		return true;
	}

	// The span of the views over [vaddr, vaddr + size), widening [*begin, *end) (an unmap maps the other parts of the
	// first and the last view again, or releases a view whole: GuestAddressSpace::UnmapBacking marks it busy).
	void ViewSpan(uint64_t vaddr, uint64_t size, uint64_t* begin, uint64_t* end) {
		auto lock = MapReadLock();
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (const auto view = FindViewUnlocked(vaddr); view != m_views.end()) *begin = std::min(*begin, view->first);
		if (const auto view = FindViewUnlocked(vaddr + size - 1); view != m_views.end())
			*end = std::max(*end, view->first + view->second);
#else
		MapEntry entry {};
		if (FindContainingUnlocked(vaddr, 1, &entry)) *begin = std::min(*begin, entry.vaddr);
		if (FindContainingUnlocked(vaddr + size - 1, 1, &entry)) *end = std::max(*end, entry.vaddr + entry.size);
#endif
	}

	// `freed`: as Unmap's. `parked` (Windows): the range was left parked in its view, or released with it.
	bool UnmapOne(uint64_t vaddr, uint64_t size, bool* placeholder_preserved,
	              std::vector<std::pair<uint64_t, uint64_t>>* freed, bool* parked = nullptr) {
		GuestBackingMutation mutation;
#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
		if (g_test_backing_store_unmaps_before_failure == 0) {
			g_test_backing_store_unmaps_before_failure = UINT32_MAX;
			return false;
		}
		if (g_test_backing_store_unmaps_before_failure != UINT32_MAX) {
			g_test_backing_store_unmaps_before_failure--;
		}
#endif
		if (parked != nullptr) {
			*parked = false;
		}

#if KYTY_PLATFORM != KYTY_PLATFORM_WINDOWS
		// Only the unmapped pages get a placeholder, under the lock. Mapping the
		// neighbours again would reset their protection (GPU page tracking, guest
		// mprotect) and leave a window in which their still-mapped pages have no entry.
		std::lock_guard lock(m_mutex);
		HoldTimer hold {LiveCounters::BackingHoldMapUs};
		const auto      next = m_maps.upper_bound(vaddr);
		if (next == m_maps.begin()) {
			return false;
		}
		const auto entry = std::prev(next);
		const auto old   = entry->second;
		if (vaddr + size > old.vaddr + old.size) {
			return false;
		}
		BackingWriteFence fence(*this);
		if (!UnmapViewPreservePlaceholder(reinterpret_cast<void*>(vaddr), size)) {
			return false;
		}
		InvalidateMappingLookup();
		MapsErase(entry);
		if (vaddr != old.vaddr) {
			MapsEmplace(MapEntry {old.vaddr, vaddr - old.vaddr, old.backing_offset, old.mode});
		}
		if (const auto right = vaddr + size; right != old.vaddr + old.size) {
			MapsEmplace(MapEntry {right, old.vaddr + old.size - right, old.backing_offset + (right - old.vaddr),
			                      old.mode});
		}
		freed->emplace_back(vaddr, size);
		if (placeholder_preserved != nullptr) {
			*placeholder_preserved = true;
		}
		return true;
#else
		// Whole: the range is its view. Split: the view unmapped and its other parts mapped again (a view cannot be split).
		// Park: the range left in its view (m_parked). Release: the view unmapped whole, nothing of it mapped.
		enum class How { Whole, Split, Park, Release };
		const auto park_mode = kyty_local_park_unmaps.load(std::memory_order_relaxed);
		const bool park_new  = park_mode != 0;
		const bool park_whole    = ParkWholeViewsMs() > 0; // (park_whole_views)
		bool       release_later = false;
		MapEntry   old {};
		uint64_t   view_base = 0, view_size = 0;
		How        how = How::Whole;
		{
			std::lock_guard lock(m_mutex);
			HoldTimer hold {LiveCounters::BackingHoldMapUs};
			const auto      next = m_maps.upper_bound(vaddr);
			if (next == m_maps.begin()) {
				return false;
			}
			const auto entry = std::prev(next);
			if (vaddr + size > entry->second.vaddr + entry->second.size) {
				return false;
			}
			old             = entry->second;
			const auto view = FindViewUnlocked(old.vaddr);
			EXIT_IF(view == m_views.end() || old.vaddr + old.size > view->first + view->second);
			view_base             = view->first;
			view_size             = view->second;
			const bool whole_view = old.vaddr == view_base && old.size == view_size;
			const bool exact      = vaddr == old.vaddr && size == old.size;
			how = !whole_view ? How::Park : exact ? (park_whole ? How::Park : How::Whole) : park_new ? How::Park : How::Split;
			BackingWriteFence fence(*this);
			InvalidateMappingLookup();
			MapsErase(entry);
			if (how != How::Park) {
				m_views.erase(view);
			} else {
				if (vaddr != old.vaddr) {
					EXIT_IF(!MapsEmplace(MapEntry {old.vaddr, vaddr - old.vaddr, old.backing_offset, old.mode}));
				}
				if (const auto right = vaddr + size; right != old.vaddr + old.size) {
					EXIT_IF(!MapsEmplace(MapEntry {right, old.vaddr + old.size - right,
					                               old.backing_offset + (right - old.vaddr), old.mode}));
				}
				const auto view_end = view_base + view_size;
				const auto live  = m_maps.lower_bound(view_base);
				const bool empty = live == m_maps.end() || live->first >= view_end;
				if (empty && park_whole) {
					// (park_whole_views: the emptied view stays mapped, parked whole; Kyty.Release releases it.)
					ParkUnlocked(vaddr, size, view_base, view_end);
					release_later = true;
				} else if (empty) {
					how = How::Release;
					m_parked.erase(m_parked.lower_bound(view_base), m_parked.lower_bound(view_end));
					m_views.erase(view);
				} else {
					ParkUnlocked(vaddr, size, view_base, view_end);
				}
			}
		}

		if (how == How::Park && release_later) {
			ParkedViewReleaser::Queue(view_base, view_size);
			if (parked != nullptr) *parked = true;
			if (placeholder_preserved != nullptr) *placeholder_preserved = true;
			return true;
		}
		if (how == How::Park) {
			// The range keeps its protection: the guest has no mapping there (a map over it splits the view first), and the
			// emulator's reads and writes of guest memory find none either (m_maps). Made no-access, ~0.5 us per 4 KiB page
			// on the game's thread, it cost a third of what splitting the view did (kyty_local_park_unmaps 2: a stray access
			// faults, for debugging); its pages leave the working set on the trimming thread instead. (The address space
			// holds the range busy: no protection of it changes meanwhile.)
			if (park_mode == 2) {
				EXIT_IF(!ApplyProtection(reinterpret_cast<void*>(vaddr), size, VirtualMemory::Mode::NoAccess));
			} else {
				ParkedRangeTrimmer::Trim(vaddr, size);
			}
			LiveCounters::Add(LiveCounters::ParkedUnmaps);
			if (parked != nullptr) *parked = true;
			if (placeholder_preserved != nullptr) *placeholder_preserved = true;
			return true;
		}
		if (how == How::Release) {
			EXIT_IF(!UnmapViewPreservePlaceholder(reinterpret_cast<void*>(view_base), view_size));
			LiveCounters::Add(LiveCounters::ParkedReleases);
			freed->emplace_back(view_base, view_size);
			if (parked != nullptr) *parked = true;
			if (placeholder_preserved != nullptr) *placeholder_preserved = true;
			return true;
		}
		if (how == How::Whole) {
			const bool unmapped = UnmapViewPreservePlaceholder(reinterpret_cast<void*>(old.vaddr), old.size);
			if (!unmapped) {
				std::lock_guard lock(m_mutex);
				HoldTimer hold {LiveCounters::BackingHoldMapUs};
				BackingWriteFence fence(*this);
				InvalidateMappingLookup();
				MapsEmplace(old);
				m_views.emplace(old.vaddr, old.size);
				return false;
			}
			freed->emplace_back(vaddr, size);
			if (placeholder_preserved != nullptr) {
				*placeholder_preserved = true;
			}
			return true;
		}

		const uint64_t left_size  = vaddr - old.vaddr;
		const uint64_t right_addr = vaddr + size;
		const uint64_t old_end    = old.vaddr + old.size;
		const uint64_t right_size = old_end - right_addr;
		g_remap_window_end.store(old_end, std::memory_order_relaxed);
		g_remap_window_begin.store(old.vaddr, std::memory_order_release);

		if (UnmapViewPreservePlaceholder(reinterpret_cast<void*>(old.vaddr), old.size)) {
			bool ok = true;
			if (left_size != 0 && left_size != old.size) {
				ok = SplitPlaceholder(old.vaddr, left_size) && ok;
			}
			if (right_size != 0) {
				ok = SplitPlaceholder(vaddr, size) && ok;
			}
			if (left_size != 0) {
				const bool mapped = MapExistingPlaceholderFixed(old.vaddr, left_size, old.backing_offset, old.mode,
				                                                nullptr, true);
				if (mapped) NoteRemapped();
				ok = mapped && ok;
			}
			if (right_size != 0) {
				const bool mapped = MapExistingPlaceholderFixed(right_addr, right_size,
				                                                old.backing_offset + (right_addr - old.vaddr), old.mode,
				                                                nullptr, true);
				if (mapped) NoteRemapped();
				ok = mapped && ok;
			}
			if (ok) {
				freed->emplace_back(vaddr, size);
				if (placeholder_preserved != nullptr) {
					*placeholder_preserved = true;
				}
				return true;
			}

			std::vector<std::pair<uint64_t, uint64_t>> scratch;
			if (left_size != 0 && Contains(old.vaddr, left_size)) {
				EXIT_IF(!UnmapOne(old.vaddr, left_size, nullptr, &scratch));
			}
			if (right_size != 0 && Contains(right_addr, right_size)) {
				EXIT_IF(!UnmapOne(right_addr, right_size, nullptr, &scratch));
			}
			EXIT_IF(VirtualFree(reinterpret_cast<void*>(old.vaddr), old.size,
			                    MEM_RELEASE | MEM_COALESCE_PLACEHOLDERS) == 0);
			EXIT_IF(!MapExistingPlaceholderFixed(old.vaddr, old.size, old.backing_offset, old.mode, nullptr, true));
			NoteRemapped();
			return false;
		}
		std::lock_guard lock(m_mutex);
		HoldTimer hold {LiveCounters::BackingHoldMapUs};
		BackingWriteFence fence(*this);
		InvalidateMappingLookup();
		MapsEmplace(old);
		m_views.emplace(old.vaddr, old.size);
		return false;
#endif
	}

	// Whether ranges parked in views (UnmapOne) overlap [vaddr, vaddr + size); the span of their views widens
	// [*begin, *end).
	bool ParkedViews(uint64_t vaddr, uint64_t size, uint64_t* begin, uint64_t* end) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		auto lock  = MapReadLock();
		bool found = false;
		for (auto it = FirstParkedUnlocked(vaddr, size); it != m_parked.end() && it->first < vaddr + size; ++it) {
			const auto view = FindViewUnlocked(it->first);
			EXIT_IF(view == m_views.end());
			*begin = std::min(*begin, view->first);
			*end   = std::max(*end, view->first + view->second);
			found  = true;
		}
		return found;
#else
		(void)vaddr, (void)size, (void)begin, (void)end;
		return false;
#endif
	}

	// The end of the parked range holding `vaddr`, 0 when none.
	uint64_t ParkedEnd(uint64_t vaddr) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		auto       lock = MapReadLock();
		const auto it   = FirstParkedUnlocked(vaddr, 1);
		return it != m_parked.end() ? it->first + it->second : 0;
#else
		(void)vaddr;
		return 0;
#endif
	}

	// The views holding ranges parked over [vaddr, vaddr + size) split for real, before something is mapped there: each
	// unmapped whole and its mapped parts mapped again as views of their own (as a partial unmap did, protective); its
	// parked ranges, free placeholders now, are appended to `freed`. (GuestAddressSpace::MaterializeParked holds the
	// views busy.)
	void Materialize(uint64_t vaddr, uint64_t size, std::vector<std::pair<uint64_t, uint64_t>>* freed) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		GuestBackingMutation mutation;
		for (;;) {
			uint64_t                                   view_base = 0, view_size = 0;
			std::vector<MapEntry>                      mapped;
			std::vector<std::pair<uint64_t, uint64_t>> parts;
			{
				std::lock_guard lock(m_mutex);
				HoldTimer hold {LiveCounters::BackingHoldMapUs};
				const auto      parked = FirstParkedUnlocked(vaddr, size);
				if (parked == m_parked.end()) return;
				const auto view = FindViewUnlocked(parked->first);
				EXIT_IF(view == m_views.end());
				view_base           = view->first;
				view_size           = view->second;
				const auto view_end = view_base + view_size;
				BackingWriteFence fence(*this);
				InvalidateMappingLookup();
				for (auto it = m_maps.lower_bound(view_base); it != m_maps.end() && it->first < view_end;) {
					mapped.push_back(it->second);
					parts.emplace_back(it->second.vaddr, it->second.size);
					MapsErase(it++);
				}
				for (auto it = m_parked.lower_bound(view_base); it != m_parked.end() && it->first < view_end;) {
					parts.emplace_back(it->first, it->second);
					freed->emplace_back(it->first, it->second);
					it = m_parked.erase(it);
				}
				m_views.erase(view);
			}
			g_remap_window_end.store(view_base + view_size, std::memory_order_relaxed);
			g_remap_window_begin.store(view_base, std::memory_order_release);
			EXIT_IF(!UnmapViewPreservePlaceholder(reinterpret_cast<void*>(view_base), view_size));
			// The view's placeholder cut at the parts (they tile it), then the mapped ones mapped again.
			std::sort(parts.begin(), parts.end());
			uint64_t at = view_base;
			for (size_t i = 0; i < parts.size(); ++i) {
				EXIT_IF(parts[i].first != at);
				at += parts[i].second;
				if (i + 1 < parts.size()) EXIT_IF(!SplitPlaceholder(parts[i].first, parts[i].second));
			}
			EXIT_IF(at != view_base + view_size);
			for (const auto& entry: mapped) {
				EXIT_IF(!MapExistingPlaceholderFixed(entry.vaddr, entry.size, entry.backing_offset, entry.mode, nullptr,
				                                     true));
				NoteRemapped();
			}
			LiveCounters::Add(LiveCounters::ParkedSplits);
		}
#else
		(void)vaddr, (void)size, (void)freed;
#endif
	}

	bool Contains(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		auto lock = MapReadLock();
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

	// The same over consecutive mappings (the game maps its heaps a few hundred KiB at a time: a 4 MiB copy of its
	// constants spans ten): unique when each mapping's part of the range is (no byte of it mapped twice), and no
	// address of it is unmapped. (Its callers read and write the range through its guest addresses only.)
	bool IsUniqueRangeAcrossMappings(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) return false;
		auto           lock = MapReadLock();
		const uint64_t end  = vaddr + size;
		for (uint64_t at = vaddr; at < end;) {
			// (Each mapping through this thread's translations, held under the lock: a search of m_maps per mapping, ten
			// of them for the 4 MiB copies, was 0.9% of the render thread at Latria.)
			auto&      cached = HostReadTranslationOf(at);
			const auto epoch  = RegionEpoch(at);
			MapEntry   entry {};
			if (cached.epoch == epoch && GuestFreeRangeContains(cached.entry.vaddr, cached.entry.size, at, 1)) {
				entry = cached.entry;
			} else if (FindContainingUnlocked(at, 1, &entry)) {
				cached = {entry, epoch};
			} else {
				return false;
			}
			const uint64_t piece    = std::min(end, entry.vaddr + entry.size) - at;
			const uint64_t physical = entry.backing_offset + at - entry.vaddr;
			if (!CoverageUnique(physical, physical + piece)) return false;
			at += piece;
		}
		return true;
	}

	bool IsUniqueRange(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) return false; // (as FindContainingUnlocked)
		auto lock = MapReadLock();
		// The mapping over each 256 KiB of address and whether no byte of it is mapped twice (the usual case), kept
		// while its region's mappings (RegionEpoch) and the aliases anywhere (m_alias_epoch) stay the same: any range in
		// such a mapping is unique. The game asks about ~1000 ranges a frame (and every write fault one), most of them
		// new (ring buffers), in a few mappings: two cold tree lookups each. (By 4 MiB and one epoch for every mapping
		// change, the game's ever finer mappings evicted each other and its streaming invalidated them all.)
		struct Owner {
			const GuestBackingStore* store;
			uint64_t                 epoch, alias_epoch;
			MapEntry                 entry;
			bool                     unique;
		};
		thread_local std::array<Owner, 1024> owners {};
		auto&      owner = owners[(vaddr >> 18u) % owners.size()];
		const auto epoch = RegionEpoch(vaddr);
		if (owner.store != this || owner.epoch != epoch || owner.alias_epoch != m_alias_epoch ||
		    !GuestFreeRangeContains(owner.entry.vaddr, owner.entry.size, vaddr, size)) {
			MapEntry entry {};
			if (!FindContainingUnlocked(vaddr, size, &entry)) return false;
			owner = {this, epoch, m_alias_epoch, entry, CoverageUnique(entry.backing_offset, entry.backing_offset + entry.size)};
		}
		if (owner.unique) return true;
		const auto physical = owner.entry.backing_offset + vaddr - owner.entry.vaddr;
		return CoverageUnique(physical, physical + size);
	}

private:
	// One writer at a time of each kind: data writers hold m_data_mutex (and m_mutex shared), CPU-owned
	// writers m_cpu_write_mutex (bytes no data writer writes: TryWriteCpuBacking), zeroing and
	// mapping mutations hold m_mutex exclusively, which excludes both.
	// A writer announces itself before inspecting the reader slots. Sequential
	// consistency makes it impossible for both entrants to miss the other: either
	// the reader falls back, or the writer waits for its host copy to end.
	// The lock-free readers' copies (TryReadBackingToHost's up to 64 KiB, BackingPointer's lookup) are short, take no
	// other lock and do no GPU work. KYTY_SPEC_BACKING_RANGE_LOCK's range readers are not: they hold a slot across their
	// whole copy (up to hundreds of MiB, first-touch page-ins inside it), under the shared map lock. This fence's writers
	// hold the map lock exclusively, so they never meet one; a DataWriteFence over a range reader's pages waits for its
	// copy, spinning a while and then asleep (SleepWhileOver).
	class BackingWriteFence {
	public:
		KYTY_CLASS_NO_COPY(BackingWriteFence);
		explicit BackingWriteFence(GuestBackingStore& store): m_store(store) {
			m_store.m_host_write_pending.store(true, std::memory_order_seq_cst);
			unsigned spins = 0;
			for (const auto& slot: m_store.m_host_read_slots) {
				while (slot.pages.load(std::memory_order_seq_cst) != 0) {
					_mm_pause();
					if (++spins == 256) { std::this_thread::yield(); spins = 0; }
				}
			}
		}
		~BackingWriteFence() {
			m_store.m_host_write_pending.store(false, std::memory_order_release);
		}
	private:
		GuestBackingStore& m_store;
	};

	// A data write (guest readback results, TryWriteBacking) into backing bytes [begin, end) that
	// one mapping covers: it waits only for a reader of overlapping bytes, and a reader falls back
	// only when its bytes overlap (BackingReadTransaction::Narrow). Before, every small render-
	// thread read fell back to the data mutex, and waited there for the whole unrelated copy
	// (about 11 times and 0.35 ms a frame on the walk). Both sides publish their range before
	// they inspect the other's, so overlapping bytes are never read and written at once.
	// Backing byte ranges as one word: first page << 32 | end page (4 KiB pages; 0: none).
	static constexpr uint64_t AllPages = 0xffffffffull;
	static uint64_t PackPages(uint64_t begin, uint64_t end) {
		const auto first = std::min<uint64_t>(begin >> 12u, 0xfffffffeull);
		const auto last  = std::min<uint64_t>((end + 4095u) >> 12u, 0xffffffffull);
		return first << 32u | std::max(last, first + 1);
	}
	static bool PagesOverlap(uint64_t a, uint64_t b) {
		return a != 0 && b != 0 && (a >> 32u) < (b & 0xffffffffull) && (b >> 32u) < (a & 0xffffffffull);
	}

	class DataWriteFence {
	public:
		KYTY_CLASS_NO_COPY(DataWriteFence);
		// `published`: m_data_write_pages, or m_cpu_write_pages for a CPU-owned write (TryWriteCpuBacking).
		DataWriteFence(GuestBackingStore& store, uint64_t begin, uint64_t end, std::atomic<uint64_t>& published)
		    : m_published(published) {
			const auto pages = PackPages(begin, end);
			m_published.store(pages, std::memory_order_seq_cst);
			unsigned                              spins = 0;
			std::chrono::steady_clock::time_point since {}; // (KYTY_SPEC_BACKING_RANGE_LOCK: the wait's first look at the clock)
			for (const auto& slot: store.m_host_read_slots) {
				while (PagesOverlap(slot.pages.load(std::memory_order_seq_cst), pages)) {
					_mm_pause();
					if (++spins == 256) {
						std::this_thread::yield();
						spins = 0;
						// KYTY_SPEC_BACKING_RANGE_LOCK: a range reader's copy can last tens of ms; past SpinTime, asleep
						// instead of spinning a core. Off: spins as before.
						if (BackingRangeLockOn()) {
							const auto now = std::chrono::steady_clock::now();
							if (since == std::chrono::steady_clock::time_point {}) since = now;
							else if (now - since >= SpinTime) store.SleepWhileOver(slot.pages, pages);
						}
					}
				}
			}
		}
		~DataWriteFence() { m_published.store(0, std::memory_order_release); }
	private:
		// (A wait for a reader over the pages spins this long, from the fence's first look at the clock, before it sleeps.)
		static constexpr auto  SpinTime = std::chrono::microseconds(50);
		std::atomic<uint64_t>& m_published;
	};

	class BackingReadTransaction {
	public:
		KYTY_CLASS_NO_COPY(BackingReadTransaction);
		explicit BackingReadTransaction(GuestBackingStore& store): m_store(store) {
			// A reader per slot (this thread's first, then the next free one); it holds every page until Narrow
			// names the ones it copies.
			if (m_store.m_host_write_pending.load(std::memory_order_relaxed)) return;
			thread_local const size_t first = std::hash<std::thread::id> {}(std::this_thread::get_id());
			for (size_t i = 0; i < HostReadSlots && m_slot == nullptr; ++i) {
				auto&    slot = m_store.m_host_read_slots[(first + i) % HostReadSlots].pages;
				uint64_t idle = 0;
				if (slot.load(std::memory_order_relaxed) == 0 &&
				    slot.compare_exchange_strong(idle, AllPages, std::memory_order_seq_cst))
					m_slot = &slot;
			}
			if (m_slot != nullptr && m_store.m_host_write_pending.load(std::memory_order_seq_cst)) Release();
		}
		~BackingReadTransaction() { Release(); }
		bool Acquired() const { return m_slot != nullptr; }
		// The read copies backing bytes [begin, end): false (and released) while a data or CPU-owned write
		// into overlapping pages is under way.
		bool Narrow(uint64_t begin, uint64_t end) {
			const auto pages = PackPages(begin, end);
			m_slot->store(pages, std::memory_order_seq_cst);
			if (PagesOverlap(m_store.m_data_write_pages.load(std::memory_order_seq_cst), pages) ||
			    PagesOverlap(m_store.m_cpu_write_pages.load(std::memory_order_seq_cst), pages)) {
				Release();
				return false;
			}
			return true;
		}
		// KYTY_SPEC_BACKING_RANGE_LOCK's readers, after Narrow over the same bytes: false (and released) while a data write
		// over several mappings has its hull over these pages (TryTransferBacking<true>, which publishes it once range
		// reads are armed: RangeReadsArmed, which these readers pass first). Its pieces are fenced one by one, so through
		// an alias whose bytes span two of them a reader admitted between the pieces would copy one new and one old; under
		// the data mutex, which that writer holds for the whole write, it sees all or none. Exact: the writer publishes the
		// hull (seq_cst) before its first piece's fence and clears it (release) after its last; this read published its
		// slot (Narrow, seq_cst) before it reads the hull (seq_cst). Read before the hull's store: every piece's fence comes
		// after both and finds the slot (or its later release, after the copy), so a piece over these pages waits for the
		// copy (all old). Read as the hull: the mutexes. Read as cleared, or as a later write's hull: the write's bytes
		// happen before the copy (all new).
		bool ClearOfSpanWrite(uint64_t begin, uint64_t end) {
			if (!PagesOverlap(m_store.m_span_write_pages.load(std::memory_order_seq_cst), PackPages(begin, end))) return true;
			ReleaseWaking();
			return false;
		}
		// A range reader's release: the slot cleared (seq_cst), then the fence writers asleep on a slot woken
		// (SleepWhileOver).
		void ReleaseWaking() {
			if (m_slot == nullptr) return;
			m_slot->store(0, std::memory_order_seq_cst);
			m_slot = nullptr;
			if (m_store.m_fence_sleepers.load(std::memory_order_seq_cst) != 0) m_store.WakeFenceSleepers();
		}
	private:
		// The small lock-free readers' release (and Narrow's refusal, and the constructor's): with the switch on, as a range
		// reader's (a fence writer may sleep on any slot, SleepWhileOver); off (no writer sleeps), a release store as before.
		void Release() {
			if (m_slot == nullptr) return;
			if (BackingRangeLockOn()) return ReleaseWaking();
			m_slot->store(0, std::memory_order_release);
			m_slot = nullptr;
		}
		GuestBackingStore&     m_store;
		std::atomic<uint64_t>* m_slot = nullptr;
	};

	// KYTY_SPEC_BACKING_RANGE_LOCK: true once range reads may run. The first range reader arms them: it marks the store
	// (m_range_reads 1), takes and drops the data mutex (a data write under way, which did not publish a hull, ends first)
	// and marks it armed (2, release); every data write over several mappings that takes the mutex after reads the mark
	// and publishes its hull (TryTransferBacking). A reader that finds them being armed takes the mutexes this once. Until
	// a range reader runs, a data write over several mappings pays one relaxed load for it.
	bool RangeReadsArmed() {
		if (m_range_reads.load(std::memory_order_acquire) == 2) return true;
		uint32_t none = 0;
		if (!m_range_reads.compare_exchange_strong(none, 1, std::memory_order_seq_cst)) return false;
		{
			auto data_lock = DataLock();
			m_range_reads.store(2, std::memory_order_release);
		}
		return true;
	}

	// KYTY_SPEC_BACKING_RANGE_LOCK: TryTransferBacking's reader, the map lock held shared. When one mapping covers the
	// range, its bytes copied under a host read slot over their pages; false (nothing copied, no slot held) when not
	// taken: several mappings or out of the store, range reads not armed, no free slot, a write under way over its pages.
	template <typename Transfer>
	bool TryRangeReadUnlocked(uint64_t vaddr, uint64_t size, Transfer& transfer) {
		MapEntry entry {};
		if (!FindContainingUnlocked(vaddr, size, &entry)) return false;
		const auto begin = entry.backing_offset + vaddr - entry.vaddr;
		if (!RangeOk(begin, size) || !RangeReadsArmed()) return false;
		BackingReadTransaction read(*this);
		if (!read.Acquired() || !read.Narrow(begin, begin + size) || !read.ClearOfSpanWrite(begin, begin + size)) return false;
		transfer(m_backing_base + begin, 0, static_cast<size_t>(size));
		read.ReleaseWaking();
		return true;
	}

	// KYTY_SPEC_BACKING_RANGE_LOCK: TryReadSparseBacking's copy, range reads armed, the map lock held shared: each
	// mapping's piece under a host read slot over its pages, in address order; a piece whose slot is not had (no free
	// slot, a write under way over its pages, a write over several mappings with its hull over them) under both mutexes,
	// for that piece alone. (The checks and the zeroing as TryReadSparseBacking's.)
	bool ReadSparseRangeUnlocked(uint64_t vaddr, void* data, uint64_t size) {
		const auto end   = vaddr + size;
		auto       first = m_maps.lower_bound(vaddr);
		if (first != m_maps.begin()) {
			auto previous = std::prev(first);
			if (previous->second.vaddr + previous->second.size > vaddr) {
				first = previous;
			}
		}
		for (auto mapping = first; mapping != m_maps.end() && mapping->second.vaddr < end; ++mapping) {
			const auto& entry = mapping->second;
			const auto  start = std::max(vaddr, entry.vaddr);
			const auto  bytes = std::min(end, entry.vaddr + entry.size) - start;
			if (!RangeOk(entry.backing_offset + start - entry.vaddr, bytes)) {
				return false;
			}
		}

		auto* destination = static_cast<uint8_t*>(data);
		std::memset(destination, 0, size);
		for (auto mapping = first; mapping != m_maps.end() && mapping->second.vaddr < end; ++mapping) {
			const auto& entry  = mapping->second;
			const auto  start  = std::max(vaddr, entry.vaddr);
			const auto  bytes  = std::min(end, entry.vaddr + entry.size) - start;
			const auto  offset = entry.backing_offset + start - entry.vaddr;
			{
				BackingReadTransaction read(*this);
				if (read.Acquired() && read.Narrow(offset, offset + bytes) && read.ClearOfSpanWrite(offset, offset + bytes)) {
					std::memcpy(destination + start - vaddr, m_backing_base + offset, bytes);
					read.ReleaseWaking();
					continue;
				}
			} // (the slot released before the mutexes: never a slot and a mutex together)
			auto            data_lock = DataLock();
			std::lock_guard cpu_lock(m_cpu_write_mutex);
			std::memcpy(destination + start - vaddr, m_backing_base + offset, bytes);
		}
		return true;
	}

	// KYTY_SPEC_BACKING_RANGE_LOCK: a data write's pieces over [vaddr, end) (validated, the map lock held shared), their
	// backing pages' hull published (seq_cst) for ClearOfSpanWrite.
	void PublishSpanHull(uint64_t vaddr, uint64_t end) {
		uint64_t first = UINT64_MAX, last = 0;
		for (auto current = vaddr; current < end;) {
			MapEntry piece {};
			EXIT_IF(!FindContainingUnlocked(current, 1, &piece));
			const auto next  = std::min(end, piece.vaddr + piece.size);
			const auto begin = piece.backing_offset + current - piece.vaddr;
			first            = std::min(first, begin);
			last             = std::max(last, begin + (next - current));
			current          = next;
		}
		m_span_write_pages.store(PackPages(first, last), std::memory_order_seq_cst);
	}

	// DataWriteFence's sleep (KYTY_SPEC_BACKING_RANGE_LOCK): while `slot` holds pages over `pages`, asleep until a reader
	// releases a slot (ReleaseWaking: a range reader's, and with the switch on every reader's Release), 1 ms at most a
	// sleep (a release with the switch moved off meanwhile wakes no one). The sleeper count is raised and the slot read
	// under the mutex the waker takes before it notifies; a reader clears its slot before it reads the count, both
	// seq_cst: either this read sees the slot changed, or the reader sees the count, and its notify, made after the mutex,
	// finds this thread waiting.
	void SleepWhileOver(const std::atomic<uint64_t>& slot, uint64_t pages) {
		std::unique_lock lock(m_fence_sleep_mutex);
		m_fence_sleepers.fetch_add(1, std::memory_order_seq_cst);
		while (PagesOverlap(slot.load(std::memory_order_seq_cst), pages))
			m_fence_wake.wait_for(lock, std::chrono::milliseconds(1));
		m_fence_sleepers.fetch_sub(1, std::memory_order_relaxed);
	}
	void WakeFenceSleepers() {
		{
			std::lock_guard lock(m_fence_sleep_mutex);
		}
		m_fence_wake.notify_all();
	}

	template <bool Write, typename Transfer>
	bool TryTransferBacking(uint64_t vaddr, uint64_t size, Transfer transfer) {
		if (!IsAvailable() || size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}

		auto lock      = MapReadLock();
		// KYTY_SPEC_BACKING_RANGE_LOCK: one mapping's bytes under a host read slot over their pages, not the mutexes below.
		if constexpr (!Write) {
			if (BackingRangeLockOn() && TryRangeReadUnlocked(vaddr, size, transfer)) return true;
		}
		auto data_lock = DataLock(Write);
		// (A reader excludes the CPU-owned writers too; a data writer's bytes are never theirs.)
		std::unique_lock cpu_lock(m_cpu_write_mutex, std::defer_lock);
		if constexpr (!Write) cpu_lock.lock();
		if constexpr (Write) {
			HoldTimer hold {LiveCounters::BackingHoldWriteUs};
			// The shared map lock keeps the mapping, so its backing bytes, fixed.
			MapEntry entry {};
			if (FindContainingUnlocked(vaddr, size, &entry)) {
				const auto      begin = entry.backing_offset + vaddr - entry.vaddr;
				DataWriteFence fence(*this, begin, begin + size, m_data_write_pages);
				return TransferBackingUnlocked(vaddr, size, transfer);
			}
			// A range over several mappings (validated whole first: all or nothing) is written a mapping's piece at a
			// time, each under the fence of its own pages. The fence that excludes every reader made each lock-free
			// read of other bytes (the render thread's table copies) fall back to the data mutex and wait there for the
			// whole copy (~160 us). A reader that spans mappings takes that mutex anyway, so it still sees all or none; a
			// range reader under a slot (KYTY_SPEC_BACKING_RANGE_LOCK) whose bytes span two of these pieces through an
			// alias sees the hull below and takes that mutex too (ClearOfSpanWrite).
			LiveCounters::Add(LiveCounters::BackingSpanWrites);
			const auto end = vaddr + size;
			for (auto current = vaddr; current < end;) {
				MapEntry piece {};
				if (!FindContainingUnlocked(current, 1, &piece) ||
				    !RangeOk(piece.backing_offset + current - piece.vaddr, std::min(end, piece.vaddr + piece.size) - current))
					return false;
				current = std::min(end, piece.vaddr + piece.size);
			}
			// (KYTY_SPEC_BACKING_RANGE_LOCK, once range reads are armed: the pieces' hull published for the whole write,
			// cleared after the last piece's fence, release: its bytes happen before a reader that reads it cleared. Read
			// under the data mutex: RangeReadsArmed.)
			const bool hull = m_range_reads.load(std::memory_order_relaxed) != 0;
			if (hull) PublishSpanHull(vaddr, end);
			for (auto current = vaddr; current < end;) {
				MapEntry piece {};
				EXIT_IF(!FindContainingUnlocked(current, 1, &piece));
				const auto     bytes = std::min(end, piece.vaddr + piece.size) - current;
				const auto     begin = piece.backing_offset + current - piece.vaddr;
				DataWriteFence fence(*this, begin, begin + bytes, m_data_write_pages);
				transfer(m_backing_base + begin, current - vaddr, static_cast<size_t>(bytes));
				current += bytes;
			}
			if (hull) m_span_write_pages.store(0, std::memory_order_release);
			return true;
		} else {
			return TransferBackingUnlocked(vaddr, size, transfer);
		}
	}

	template <typename Transfer>
	bool TransferBackingUnlocked(uint64_t vaddr, uint64_t size, Transfer transfer) {
		const auto      end     = vaddr + size;
		if (kyty_local_preparation_lookup_mode.load(std::memory_order_relaxed)) {
			MapEntry entry{};
			if (FindContainingUnlocked(vaddr, size, &entry)) {
				const auto offset = entry.backing_offset + vaddr - entry.vaddr;
				if (!RangeOk(offset, size)) return false;
				// The lock keeps this whole mapping valid through the transfer.
				// Spanning requests retain the original validate-all-then-copy path.
				transfer(m_backing_base + offset, 0, static_cast<size_t>(size));
				return true;
			}
		}
		auto            current = vaddr;
		while (current < end) {
			MapEntry entry {};
			if (!FindContainingUnlocked(current, 1, &entry)) {
				return false;
			}
			const auto bytes = std::min(end, entry.vaddr + entry.size) - current;
			if (!RangeOk(entry.backing_offset + current - entry.vaddr, bytes)) {
				return false;
			}
			current += bytes;
		}

		current = vaddr;
		while (current < end) {
			MapEntry entry {};
			EXIT_IF(!FindContainingUnlocked(current, 1, &entry));
			const auto bytes  = std::min(end, entry.vaddr + entry.size) - current;
			const auto offset = entry.backing_offset + current - entry.vaddr;
			transfer(m_backing_base + offset, current - vaddr, static_cast<size_t>(bytes));
			current += bytes;
		}
		return true;
	}

	struct MapEntry {
		uint64_t            vaddr          = 0;
		uint64_t            size           = 0;
		uint64_t            backing_offset = 0;
		VirtualMemory::Mode mode           = VirtualMemory::Mode::NoAccess;
	};

	// The coverage key at `at` (inserted with the count of the segment it splits).
	std::map<uint64_t, uint32_t>::iterator CoverageSplit(uint64_t at) {
		auto next = m_coverage.lower_bound(at);
		if (next != m_coverage.end() && next->first == at) return next;
		const uint32_t count = next == m_coverage.begin() ? 0 : std::prev(next)->second;
		return m_coverage.emplace_hint(next, at, count);
	}

	void AddCoverage(uint64_t begin, uint64_t end, int delta) {
		if (begin >= end) return;
		auto first = CoverageSplit(begin);
		auto last  = CoverageSplit(end);
		for (auto it = first; it != last; ++it) {
			EXIT_IF(delta < 0 && it->second == 0);
			const bool aliased = it->second > 1;
			it->second         = static_cast<uint32_t>(static_cast<int>(it->second) + delta);
			if ((it->second > 1) != aliased) ++m_alias_epoch; // (a byte gained or lost its second mapping)
		}
		// Merge keys that no longer start a different count.
		for (auto it: {first, last}) {
			if (it == m_coverage.end()) continue;
			const uint32_t before = it == m_coverage.begin() ? 0 : std::prev(it)->second;
			if (it->second == before) m_coverage.erase(it);
		}
	}

	// Every m_maps change goes through these two (they keep m_coverage and the region epochs in step).
	bool MapsEmplace(const MapEntry& entry) {
		if (!m_maps.emplace(entry.vaddr, entry).second) return false;
		AddCoverage(entry.backing_offset, entry.backing_offset + entry.size, 1);
		TouchRegions(entry.vaddr, entry.size);
		return true;
	}
	void MapsErase(std::map<uint64_t, MapEntry>::iterator entry) {
		AddCoverage(entry->second.backing_offset, entry->second.backing_offset + entry->second.size, -1);
		TouchRegions(entry->second.vaddr, entry->second.size);
		m_maps.erase(entry);
	}

	// The mappings' change count of each 64 MiB of guest address (MapsEmplace and MapsErase move the ones a mapping
	// spans; under the mapping mutation, which readers' transactions exclude), each region's counts its own (its index in
	// the high bits): a translation cached for an address holds while its region's count is the same, whatever was mapped
	// or unmapped elsewhere. (With one count for all mappings, the game's streaming invalidated every cached translation
	// several times a frame.) Past the regions' 2 TiB, the global epoch.
	static constexpr uint64_t RegionEpochBits = 26;
	static constexpr uint64_t RegionEpochCount = uint64_t {1} << (41u - RegionEpochBits);
	std::unique_ptr<std::atomic<uint64_t>[]> m_region_epochs = [] {
		auto epochs = std::make_unique<std::atomic<uint64_t>[]>(RegionEpochCount);
		for (uint64_t region = 0; region < RegionEpochCount; ++region)
			epochs[region].store((region + 1) << 32u, std::memory_order_relaxed);
		return epochs;
	}();
	void TouchRegions(uint64_t vaddr, uint64_t size) {
		if (size == 0) return;
		for (uint64_t region = vaddr >> RegionEpochBits, last = (vaddr + size - 1) >> RegionEpochBits;
		     region <= last && region < RegionEpochCount; ++region)
			m_region_epochs[region].fetch_add(1, std::memory_order_relaxed);
	}
	[[nodiscard]] uint64_t RegionEpoch(uint64_t vaddr) const {
		const auto region = vaddr >> RegionEpochBits;
		return region < RegionEpochCount ? m_region_epochs[region].load(std::memory_order_relaxed) : m_mapping_epoch;
	}

	// True when no physical byte of [begin, end) is mapped by more than one guest mapping.
	bool CoverageUnique(uint64_t begin, uint64_t end) const {
		auto it = m_coverage.upper_bound(begin);
		if (it != m_coverage.begin()) --it;
		for (; it != m_coverage.end() && it->first < end; ++it) {
			const auto next = std::next(it);
			if (next != m_coverage.end() && next->first <= begin) continue;
			if (it->second > 1) return false;
		}
		return true;
	}

	void InvalidateMappingLookup() {
		if (++m_mapping_epoch == 0) m_mapping_epoch = 1;
	}

	struct HostReadTranslation { MapEntry entry; uint64_t epoch = 0; };
	// The host read translation of `vaddr`'s 256 KiB granule, this thread's (readers of different slots fill them at
	// once): 4096 cover 1 GiB without two granules sharing one. An entry holds while its epoch is its region's
	// (RegionEpoch, read under a read slot). (By 4 MiB granule, the mappings of the game's heaps - 43 to 208 of 192-512
	// KiB in each of its 120 MiB heaps, more as its direct memory gets cut finer - evicted each other, and their reads
	// searched m_maps.)
	HostReadTranslation& HostReadTranslationOf(uint64_t vaddr) {
		struct Translations {
			const GuestBackingStore*               store = nullptr;
			std::array<HostReadTranslation, 4096> entries {};
		};
		thread_local Translations translations;
		if (translations.store != this) {
			translations.store = this;
			translations.entries.fill({});
		}
		return translations.entries[(vaddr >> 18) % translations.entries.size()];
	}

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
			default: return kyty_local_read_guard.load(std::memory_order_relaxed) != 0 ? PAGE_GUARD | PAGE_READONLY : PAGE_NOACCESS;
		}
	}

	static bool ApplyProtection(void* ptr, uint64_t size, VirtualMemory::Mode mode) {
		LiveTrace::SlowOsCallScope slow(LiveTrace::OsProtect, reinterpret_cast<uint64_t>(ptr), size);
		const auto real = [mode](uint64_t at, uint64_t bytes) {
			DWORD old_protect = 0;
			return VirtualProtect(reinterpret_cast<void*>(at), bytes, GetProtect(mode), &old_protect) != 0;
		};
		// (KYTY_COMMIT_PEREZOSO: pages of a granule the view shows reserved keep it for their commit.)
		if (auto* lazy = NativeMemory::Lazy())
			return lazy->Protect(reinterpret_cast<uint64_t>(ptr), size, GetProtect(mode), real);
		return real(reinterpret_cast<uint64_t>(ptr), size);
	}

	// KYTY_COMMIT_PEREZOSO (local/native-memory.h LazyCommit): before a view of [backing_offset, + size) is made at vaddr,
	// the granules it shows whole that were never committed left reserved, when the map is of GPU memory (LazyHint,
	// memory.cpp) or shows a granule a GPU map left reserved before (a view mapped again). True: none of the range
	// committed here (the caller commits nothing; Forget on failure). False: the caller commits it all, as before.
	// Granules another view shows reserved are committed first (through that view, with its protection): one granule
	// reserved in two views is not tracked. The view's own alignment must match the granules' (64 KiB both).
	bool DeferView(uint64_t vaddr, uint64_t size, uint64_t backing_offset, DWORD map_protect) {
		auto* lazy = m_native.Lazy();
		constexpr uint64_t G = NativeMemory::Committer::Granule;
		if (lazy == nullptr || size == 0 || TextureOffload::AnyEnabled() || (vaddr % G) != 0 || (backing_offset % G) != 0 ||
		    (size % G) != 0)
			return false;
		const uint64_t first = backing_offset / G, last = (backing_offset + size) / G;
		const bool     hint  = NativeMemory::t_lazy_hint > 0;
		if (!hint) {
			bool ever = false;
			for (uint64_t g = first; g < last && !ever; g++) ever = lazy->Ever(g);
			if (!ever) return false; // (not GPU memory: committed as before)
		}
		for (uint64_t g = first; g < last; g++) {
			if (lazy->State(g) == NativeMemory::LazyCommit::Armed && !lazy->Commit(g, NativeMemory::LazyCommit::WhyReuse))
				return false; // (out of commit: the caller's Ensure fails as before)
		}
		// Deferred granules left reserved; the others committed in runs (one call a run, as Ensure).
		bool       any   = false;
		uint64_t   run   = first;
		const auto flush = [&](uint64_t until) {
			const bool ok = run >= until || m_native.Ensure(run * G, (until - run) * G);
			run           = until;
			return ok;
		};
		for (uint64_t g = first; g < last; g++) {
			if ((hint || lazy->Ever(g)) && lazy->Defer(g, vaddr + (g - first) * G, map_protect)) {
				if (!flush(g)) {
					lazy->Forget(vaddr, (g + 1 - first) * G);
					return false;
				}
				run = g + 1;
				any = true;
			}
		}
		if (!flush(last)) {
			if (any) lazy->Forget(vaddr, size);
			return false;
		}
		return true;
	}

	static bool SplitPlaceholder(uint64_t vaddr, uint64_t size) {
		if (size == 0) {
			return true;
		}
		LiveTrace::SlowOsCallScope slow(LiveTrace::OsFree, vaddr, size);
		return VirtualFree(reinterpret_cast<void*>(vaddr), size,
		                   MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER) != 0;
	}

	// A view mapped again (MapExistingPlaceholderFixed, `protective`) gets the GPU trackers' protection of the pages a
	// watcher holds at once. The views are busy (UnmapBacking), and every protection change of the trackers over them
	// waits for that: their state is read without their regions' locks, and a change made meanwhile is applied after
	// this. Given back only after the lock, as it was before, a CPU write to a watched page in between went
	// unseen. (The view keeps its own mode until here, a few system calls: one mapped read-only cannot be made writable
	// later, and made read-only at once, the game's own writes to its unwatched pages faulted by the thousands.)
	static void ProtectRemapped(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) return;
		thread_local std::vector<Graphics::PageManager::WatchedRun> runs;
		runs.clear();
		g_gpu_resources->WatchedRuns(vaddr, size, &runs);
		for (const auto& run: runs) {
			const auto begin = std::max(run.address, vaddr);
			const auto end   = std::min(run.address + run.size, vaddr + size);
			if (begin < end && run.mode != mode)
				EXIT_IF(!ApplyProtection(reinterpret_cast<void*>(begin), end - begin, run.mode));
		}
	}

	void* ReplacePlaceholderView(uint64_t vaddr, uint64_t size, uint64_t backing_offset,
	                             VirtualMemory::Mode mode, FailureReason* failure_reason) {
		const DWORD map_protect =
		    mode == VirtualMemory::Mode::NoAccess ? PAGE_READWRITE : GetProtect(mode);
		void* ptr = nullptr;
		const bool deferred = DeferView(vaddr, size, backing_offset, map_protect); // (KYTY_COMMIT_PEREZOSO)
		if (!deferred && !m_native.Ensure(backing_offset, size)) { // (KYTY_NATIVE_MEMORY: out of commit)
			SetFailure(failure_reason, FailureReason::PlaceholderMapFailed);
			return nullptr;
		}
		{
			LiveTrace::SlowOsCallScope slow(LiveTrace::OsMapView, vaddr, size);
			// Traido de todojuegos67-bot/kytyps5 (GPL-2): refused for lack of memory, a release pass and another try (MemGuard).
			ptr = MemGuard::RetryOs("MapViewOfFile3", size, [&] {
				return MapViewOfFile3(m_handle, GetCurrentProcess(), reinterpret_cast<void*>(vaddr), backing_offset, size,
				                      MEM_REPLACE_PLACEHOLDER, map_protect, nullptr, 0);
			});
		}
		if (ptr == nullptr || reinterpret_cast<uint64_t>(ptr) != vaddr) {
			if (ptr != nullptr) {
				UnmapViewOfFile2(GetCurrentProcess(), ptr, MEM_PRESERVE_PLACEHOLDER);
			}
			if (deferred) m_lazy.Forget(vaddr, size);
			SetFailure(failure_reason, FailureReason::PlaceholderMapFailed);
			return nullptr;
		}

		// (Mapped with its protection, but for no access, which a view is not mapped with. A protection change of the whole
		// view right after it is mapped is part of the stand-alone reproducer of bug check 0x1A/0x41202 (issues #5, #50: a
		// view mapped again while protections change and pages are paged), and changed nothing.)
		if (mode == VirtualMemory::Mode::NoAccess && !ApplyProtection(ptr, size, mode)) {
			UnmapViewOfFile2(GetCurrentProcess(), ptr, MEM_PRESERVE_PLACEHOLDER);
			if (deferred) m_lazy.Forget(vaddr, size);
			SetFailure(failure_reason, FailureReason::ProtectFailed);
			return nullptr;
		}
		// (A view mapped again comes back without the trackers' protection until it is applied: a write meanwhile goes
		// unseen, so its write-watched never-written granules count as written.)
		FreshMemory::MarkArmedBacking(GetBackingBase() + backing_offset, size);
		return ptr;
	}

	static bool UnmapViewPreservePlaceholder(void* vaddr, uint64_t size) {
		LiveTrace::SlowOsCallScope slow(LiveTrace::OsUnmapView, reinterpret_cast<uint64_t>(vaddr), size);
		if (UnmapViewOfFile2(GetCurrentProcess(), vaddr, MEM_PRESERVE_PLACEHOLDER) == 0) return false;
		// (KYTY_COMMIT_PEREZOSO: the granules the view showed reserved are shown nowhere now.)
		if (auto* lazy = NativeMemory::Lazy()) lazy->Forget(reinterpret_cast<uint64_t>(vaddr), size);
		return true;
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
		void* ptr = mmap(reinterpret_cast<void*>(vaddr), size, GetProtect(mode),
		                 MAP_SHARED | MAP_FIXED, m_fd, static_cast<off_t>(backing_offset));
		if (ptr == MAP_FAILED) {
			SetFailure(failure_reason, FailureReason::FixedMapViewFailed);
			return nullptr;
		}
		VirtualMemory::WriteWatchMapped(vaddr, size, mode);
		return ptr;
	}

	// Replace the file view atomically instead of exposing an unmapped hole in the
	// process-lifetime guest reservation.
	static bool UnmapViewPreservePlaceholder(void* vaddr, uint64_t size) {
		void* ptr = mmap(vaddr, size, PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
		VirtualMemory::WriteWatchUnmapped(reinterpret_cast<uint64_t>(vaddr), size);
		return ptr != MAP_FAILED && ptr == vaddr;
	}

	int            m_fd    = -1;
	uint8_t*       m_spare = nullptr; // (SparePointer)
	std::once_flag m_spare_once;
#endif

	uint8_t*                     m_backing_base = nullptr;
	uint64_t                     m_size         = 0;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	NativeMemory::Committer      m_native; // (KYTY_NATIVE_MEMORY; inactive: Ensure does nothing)
	NativeMemory::LazyCommit     m_lazy;   // (KYTY_COMMIT_PEREZOSO; used only when m_native.Lazy() is it)
#endif
	std::shared_mutex            m_mutex;
	std::mutex                   m_data_mutex;
	std::mutex                   m_cpu_write_mutex; // (TryWriteCpuBacking)
	std::map<uint64_t, MapEntry> m_maps;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// The file views of the guest mappings (base -> size): each view's mapped parts (m_maps) and parked ranges (m_parked)
	// tile it. A view is one mapping until a partial unmap parks a range in it.
	std::map<uint64_t, uint64_t> m_views;
	// Ranges the guest unmapped from views still mapped (base -> size, each inside one view). A view cannot be
	// split: unmapping it whole and mapping its other parts again cost ~0.05 ms per MiB of the view (1.3 s in 3 minutes
	// of play, up to 29 ms a call, on the game's job threads, all its memory calls waiting), while the game mapped
	// something over under 1% of such ranges within a second (96%: after 10 s or never). Their views are split for real
	// when something is mapped over one (Materialize), or unmapped whole once nothing of them stays mapped.
	std::map<uint64_t, uint64_t> m_parked;

	std::map<uint64_t, uint64_t>::iterator FindViewUnlocked(uint64_t vaddr) {
		const auto next = m_views.upper_bound(vaddr);
		if (next == m_views.begin()) return m_views.end();
		const auto view = std::prev(next);
		return vaddr < view->first + view->second ? view : m_views.end();
	}

	// The first parked range that overlaps [vaddr, vaddr + size), or end.
	std::map<uint64_t, uint64_t>::iterator FirstParkedUnlocked(uint64_t vaddr, uint64_t size) {
		auto it = m_parked.upper_bound(vaddr);
		if (it != m_parked.begin() && std::prev(it)->first + std::prev(it)->second > vaddr) --it;
		return it != m_parked.end() && it->first < vaddr + size ? it : m_parked.end();
	}

	// [vaddr, vaddr + size) parked, joined to the parked ranges next to it in the same view [view_begin, view_end).
	void ParkUnlocked(uint64_t vaddr, uint64_t size, uint64_t view_begin, uint64_t view_end) {
		uint64_t begin = vaddr, end = vaddr + size;
		auto     next = m_parked.lower_bound(vaddr);
		if (next != m_parked.begin()) {
			const auto previous = std::prev(next);
			if (previous->first >= view_begin && previous->first + previous->second == begin) {
				begin = previous->first;
				m_parked.erase(previous);
			}
		}
		if (next != m_parked.end() && next->first == end && next->first + next->second <= view_end) {
			end = next->first + next->second;
			m_parked.erase(next);
		}
		EXIT_IF(!m_parked.emplace(begin, end - begin).second);
	}
#endif
	// Physical coverage of m_maps: [key, next key) is mapped by `value` guest mappings (the
	// last key closes the covered space with 0). Changed with m_maps (MapsEmplace/MapsErase),
	// so IsUniqueRange looks only at the requested range instead of rebuilding the alias
	// intervals of every mapping after each map or unmap (~0.7 ms with 6700 mappings, two to
	// three times a frame while the game streams).
	std::map<uint64_t, uint32_t> m_coverage;
	alignas(64) std::atomic_bool m_host_write_pending {false};
	// The pages of the data write in progress (DataWriteFence), 0 when none.
	alignas(64) std::atomic<uint64_t> m_data_write_pages {0};
	// ... of the CPU-owned write in progress (TryWriteCpuBacking).
	alignas(64) std::atomic<uint64_t> m_cpu_write_pages {0};
	// The hull of the pages of the data write over several mappings in progress, for its whole length (its pieces each
	// publish m_data_write_pages in turn), 0 when none; published once range reads are armed (ClearOfSpanWrite).
	alignas(64) std::atomic<uint64_t> m_span_write_pages {0};
	// KYTY_SPEC_BACKING_RANGE_LOCK's range reads: 0 none yet, 1 being armed, 2 armed (RangeReadsArmed). The data and
	// CPU-owned writers asleep on a read slot (SleepWhileOver), and their wake.
	alignas(64) std::atomic<uint32_t> m_range_reads {0};
	alignas(64) std::atomic<uint32_t> m_fence_sleepers {0};
	std::mutex                        m_fence_sleep_mutex;
	std::condition_variable           m_fence_wake;
	// The pages each active host read copies (all until it knows), 0 when none: a reader per slot. With one slot,
	// a read that met another (an upload worker's BackingPointer, hundreds a frame) took the data mutex instead and
	// waited there behind the copies of the writers (the render thread's per-draw reads: ~2.6 waits, ~0.23 ms a frame).
	struct alignas(64) HostReadSlot {
		std::atomic<uint64_t> pages {0};
	};
	static constexpr size_t                    HostReadSlots = 8;
	std::array<HostReadSlot, HostReadSlots> m_host_read_slots {};
	uint64_t m_mapping_epoch = 1;
	// Moves when some physical byte gains or loses its second guest mapping (AddCoverage): uniqueness proven before holds
	// while it stays (and the mapping's region epoch, RegionEpoch).
	uint64_t m_alias_epoch = 1;
};

// The address range ReserveGuestRegions holds free for frame generation's device creation (ReleaseFrameGenAddressHole).
static constexpr uint64_t FrameGenHoleSize = uint64_t {64} << 30u;
static void*              g_frame_gen_hole = nullptr;

class GuestAddressSpace;
// (The address space while it lives: Kyty.Trim's trims go through it, TrimParkedRange.)
static std::atomic<GuestAddressSpace*> g_trim_space {nullptr};

class GuestAddressSpace {
	// m_mutex held exclusively, counted with its time (address_space_holds, address_space_hold_kt): every protection
	// change of the GPU trackers waits for such a hold (ProtectTransient: address_space_waits).
	class ExclusiveLock {
	public:
		explicit ExclusiveLock(std::shared_mutex& mutex): m_lock(mutex), m_start(__rdtsc()) {}
		~ExclusiveLock() {
			LiveCounters::Add(LiveCounters::AddressSpaceHolds);
			LiveCounters::Add(LiveCounters::AddressSpaceHoldKt, (__rdtsc() - m_start) >> 10u);
		}
		KYTY_CLASS_NO_COPY(ExclusiveLock);
		std::unique_lock<std::shared_mutex>& Lock() { return m_lock; }

	private:
		std::unique_lock<std::shared_mutex> m_lock;
		uint64_t                            m_start;
	};

public:
	explicit GuestAddressSpace(uint64_t backing_size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		SYSTEM_INFO info {};
		GetSystemInfo(&info);
		m_granularity = info.dwAllocationGranularity;
#endif
		ReserveGuestRegions();
		m_backing = new GuestBackingStore(backing_size);
		g_trim_space.store(this, std::memory_order_release);
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (SerialPressureGateOn()) {
			m_serial_sampler = std::thread([this] {
				LocalPlatform::SetThreadName("Kyty.MemPressure");
				while (!m_serial_stop.load(std::memory_order_acquire)) {
					SampleSerialPressure();
					std::this_thread::sleep_for(std::chrono::milliseconds(100));
				}
			});
		}
#endif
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
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		m_serial_stop.store(true, std::memory_order_release);
		if (m_serial_sampler.joinable()) m_serial_sampler.join();
#endif
		g_trim_space.store(nullptr, std::memory_order_release);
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

	bool ZeroBacking(uint64_t backing_offset, uint64_t size) {
		return m_backing->ZeroRange(backing_offset, size);
	}

	[[nodiscard]] bool Owns(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		std::shared_lock lock(m_mutex);
		return std::any_of(m_owned.begin(), m_owned.end(), [vaddr, size](const auto& range) {
			return vaddr >= range.first && vaddr + size <= range.first + range.second;
		});
	}

	// Whether a guest mapping holds vaddr, once a mapping change under way is done: on Windows a partial
	// unmap unmaps the whole view and maps its other parts back (a view cannot be split), all under the
	// exclusive lock, and an access to those parts meanwhile faults on unmapped memory.
	[[nodiscard]] bool IsMappedAfterChanges(uint64_t vaddr) {
		std::shared_lock lock(m_mutex);
		WaitNotBusy(lock, vaddr, 1);
		const auto       it = FindMappedContainingUnlocked(vaddr);
		return it != m_mapped.end();
	}

	[[nodiscard]] bool OverlapsOwned(uint64_t vaddr, uint64_t size) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		std::shared_lock lock(m_mutex);
		return std::any_of(m_owned.begin(), m_owned.end(), [vaddr, size](const auto& range) {
			return VirtualRangesOverlap(vaddr, size, range.first, range.second);
		});
	}

	bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size) {
		return m_backing->TryWriteBacking(vaddr, data, size);
	}
	bool TryWriteBackingNoWait(uint64_t vaddr, uint64_t size, const uint8_t* data, const BackingPart* parts, size_t count,
	                           bool dry) {
		return m_backing->TryWriteBackingNoWait(vaddr, size, data, parts, count, dry);
	}
	bool TryWriteCpuBacking(uint64_t vaddr, const void* data, uint64_t size) {
		return m_backing->TryWriteCpuBacking(vaddr, data, size);
	}

	bool TryReadBacking(uint64_t vaddr, void* data, uint64_t size) {
		return m_backing->TryReadBacking(vaddr, data, size);
	}
	bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size) {
		return m_backing->TryReadBackingToHost(vaddr, data, size);
	}
#if !defined(_WIN32)
	bool TryReadBackingCached(uint64_t vaddr, void* data, uint64_t size) {
		return m_backing->TryReadBackingCached(vaddr, data, size);
	}
#endif

	const uint8_t* BackingPointer(uint64_t vaddr, uint64_t size) { return m_backing->BackingPointer(vaddr, size); }
	uint64_t       BackingMappingEnd(uint64_t vaddr) { return m_backing->MappingEndOf(vaddr); }
	uint8_t* SpareBackingPointer(uint64_t address) { return m_backing->SparePointer(address); }
	bool           DiscardBacking(uint64_t address, uint64_t size) {
		return m_backing->DiscardPages(address, size);
	}
	bool BackingPieces(uint64_t vaddr, uint64_t size, std::vector<std::pair<const uint8_t*, uint64_t>>& pieces) {
		return m_backing->BackingPieces(vaddr, size, pieces);
	}

	bool TryReadSparseBacking(uint64_t vaddr, void* data, uint64_t size) {
		return m_backing->TryReadSparseBacking(vaddr, data, size);
	}

	bool IsUniqueBackingRange(uint64_t vaddr, uint64_t size) { return m_backing->IsUniqueRange(vaddr, size); }
	bool IsUniqueBackingRangeAcrossMappings(uint64_t vaddr, uint64_t size) {
		return m_backing->IsUniqueRangeAcrossMappings(vaddr, size);
	}

	bool BackingContains(uint64_t vaddr, uint64_t size) { return m_backing->Contains(vaddr, size); }

	bool Protect(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		GuestBackingMutation mutation;
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		ExclusiveLock lock(m_mutex);
		return ProtectMappedUnlocked(vaddr, size, mode);
	}

	// Returns once no change of the address space is under way (Memory::WriteBacking: a partial unmap's views mapped
	// again).
	void WaitForChanges(uint64_t vaddr, uint64_t size) {
		std::shared_lock lock(m_mutex);
		WaitNotBusy(lock, vaddr, size);
	}

	// Protect, keeping the GPU trackers' protection of the pages a watcher holds (what ReapplyProtection gives back):
	// under the lock, which every protection change of the trackers waits for, no CPU write reaches a watched page
	// between the guest's protection and theirs (a guest mprotect to writable made such writes unseen).
	bool ProtectKeepingWatched(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		GuestBackingMutation mutation;
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		thread_local std::vector<Graphics::PageManager::WatchedRun> runs;
		runs.clear();
		ExclusiveLock lock(m_mutex);
		if (g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size)) g_gpu_resources->WatchedRuns(vaddr, size, &runs);
		uint64_t at = vaddr;
		for (const auto& run: runs) {
			const auto begin = std::max(run.address, vaddr);
			const auto end   = std::min(run.address + run.size, vaddr + size);
			if (begin >= end) continue;
			if (at < begin && !ProtectMappedUnlocked(at, begin - at, mode)) return false;
			if (!ProtectMappedUnlocked(begin, end - begin, run.mode, true)) return false;
			at = end;
		}
		return at >= vaddr + size || ProtectMappedUnlocked(at, vaddr + size - at, mode);
	}

	bool ProtectTransient(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		if (size == 0 || UINT64_MAX - vaddr < size) {
			return false;
		}
		LiveCounters::Add(LiveCounters::ProtectCalls);
		if (LiveCensus::g_render) {
			LiveCounters::Add(LiveCounters::ProtectCallsRender);
			if (LiveCensus::g_queue == 0) LiveCounters::Add(LiveCounters::ProtectCallsGfx);
		}

		// The page manager serializes changes of one region under its lock; different regions
		// never share pages, so these calls may run concurrently.
		std::shared_lock lock(m_mutex, std::try_to_lock);
		if (!lock.owns_lock()) {
			const auto start = __rdtsc();
			lock.lock();
			const auto waited = (__rdtsc() - start) >> 10u;
			LiveCounters::Add(LiveCounters::AddressSpaceWaits);
			LiveCounters::Add(LiveCounters::AddressSpaceWaitKt, waited);
			if (LiveCensus::g_render) LiveCounters::Add(LiveCounters::AddressSpaceWaitKtRender, waited);
		}
		WaitNotBusy(lock, vaddr, size, /*count_stale=*/true); // (as_serial_broad_stale: SerialBroad's staleness fallback)
		return ProtectMappedUnlocked(vaddr, size, mode, true);
	}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// KYTY_READ_GUARD_RACES=1 (diagnostics): a guard fault whose page another thread read before it is guarded again
	// (read_guard_races). The faulting read left the page out of the working set; in it now, another thread's read
	// brought it in, and read the bytes the fault is about to replace (pressure mode at the Tower of Latria's start: ~1 a
	// frame of ~100 guard faults; the hot pages' no access, 0.0).
	static void CountReadGuardRace(uint64_t page) {
		static const bool on = [] {
			const char* value = std::getenv("KYTY_READ_GUARD_RACES");
			return value != nullptr && *value == '1';
		}();
		if (!on) return;
		PSAPI_WORKING_SET_EX_INFORMATION entry {};
		entry.VirtualAddress = reinterpret_cast<void*>(page);
		if (K32QueryWorkingSetEx(GetCurrentProcess(), &entry, sizeof(entry)) != 0 && entry.VirtualAttributes.Valid != 0)
			LiveCounters::Add(LiveCounters::ReadGuardRaces);
	}

	// KYTY_READ_GUARD: the 4 KiB page of `vaddr` guarded again after its guard raised a fault, when it is a guest view's
	// (true). At once, without the lock: Windows took the guard off as it raised the fault, and until it is back any other
	// thread reads the page without a fault - a GPU-written page's stale bytes, a texture-offloaded page's zeros. The
	// waits for maps and unmaps in flight anywhere (WaitNotBusy with KYTY_PROTECT_SERIAL) left it open for whole system
	// calls while the game streamed (issues #157, #158). A guest view is a mapped view of the backing section
	// (MEM_MAPPED); guards in the guest's private memory are its stacks' (GuestStackOverflow). A guard armed over a change
	// another thread made meanwhile is settled once the fault is served (SettleReadGuard); a view mapped or unmapped
	// meanwhile takes the locked path below.
	bool ArmReadGuard(uint64_t vaddr) {
		constexpr uint64_t       Page = 0x1000;
		const uint64_t           page = vaddr & ~(Page - 1);
		MEMORY_BASIC_INFORMATION info {};
		if (VirtualQuery(reinterpret_cast<const void*>(page), &info, sizeof(info)) != sizeof(info) ||
		    info.Type != MEM_MAPPED || info.State != MEM_COMMIT)
			return false;
		CountReadGuardRace(page);
		if (DWORD old = 0; VirtualProtect(reinterpret_cast<void*>(page), Page, PAGE_GUARD | PAGE_READONLY, &old) != 0)
			return true;
		std::shared_lock lock(m_mutex);
		WaitNotBusy(lock, page, Page);
		auto it = m_mapped.upper_bound(page);
		if (it == m_mapped.begin()) return false;
		--it;
		const auto& region = it->second;
		if (region.type != MappingType::Backing || page + Page > region.vaddr + region.size) return false;
		DWORD old = 0;
		return VirtualProtect(reinterpret_cast<void*>(page), Page, PAGE_GUARD | PAGE_READONLY, &old) != 0;
	}

	// KYTY_READ_GUARD with KYTY_HOT_READS: a guest page the game read back (a read fault the GPU trackers served) keeps no
	// access instead of a guard while it is read back every few seconds, its page of the backing view locked in RAM. A
	// guard is one-shot, and the game's job threads read the same GPU results at once: the others read the page stale
	// before its guard was back (1 in ~90 guard faults at the Tower of Latria, whose lights went out: issues #158, #159).
	// No access keeps every reader out, and its blue screen (0x1A/0x41202, issues #5, #50) needs a no-access page whose
	// memory Windows took out of RAM, which a locked page never is. The pages read back are few (~1,100 a second at
	// Latria): the rest of the watched memory keeps its guards. Not while the PC is short of memory (HotReadsPressure):
	// the lock holds the page of the backing view, not the guest view's page tables, and a 16 GB PC with 0.9 GB left
	// blue-screened (0x1A) with these pages the only ones of the views without access (issue #91).
	void NoteRead(uint64_t vaddr) {
		if (m_hot_pressure.load(std::memory_order_relaxed)) return;
		constexpr uint64_t Page    = 0x1000;
		const uint64_t     page    = vaddr & ~(Page - 1);
		auto*              backing = const_cast<uint8_t*>(m_backing->BackingPointer(page, Page));
		// (Not in the texture offload's ranges: it gives their backing pages no access and discards them, and Windows
		// unlocks a locked page given no access. DropHotBacking.)
		if (backing == nullptr || TextureOffload::MayOverlap(page, Page) ||
		    TextureOffload::MayOverlapBacking(reinterpret_cast<uint64_t>(backing), Page))
			return;
		const uint64_t  now = GetTickCount64();
		std::lock_guard lock(m_hot_mutex);
		auto            it = m_hot.find(page);
		if (it != m_hot.end() && it->second.backing == backing) {
			it->second.noted = now;
			return;
		}
		if (it == m_hot.end() && m_hot.size() >= HotReadsMax) {
			LiveCounters::Add(LiveCounters::ReadHotFull);
			return;
		}
		if (!LockHotBacking(backing)) return;
		LiveCounters::Add(LiveCounters::ReadHotLocks);
		if (it != m_hot.end()) {
			// (Mapped again over other memory since.)
			UnlockHotBacking(it->second.backing);
			it->second = {backing, now};
			return;
		}
		m_hot.emplace(page, HotRead {backing, now});
	}

	// Whether the PC is short of memory for no-access pages (NoteRead): less than KYTY_HOT_READS_MIN_AVAIL_MB (default
	// 1536; 0: never) of RAM left, until 512 MiB more is. The blue screens came with less than 1.5 GB left (issues #5,
	// #47, #50, #91; the laptop's and this desktop's under a memory hog), when Windows takes pages and page tables out of
	// RAM. Each guard is a gap other threads read stale bytes in: at the Tower of Latria's start ~1 a frame with guards
	// everywhere, none with these pages' no access (KYTY_READ_GUARD_RACES=1); and 16 GB PCs spend whole sessions around
	// 2 GB left (issue #159: 2.0-2.5 GB the median), so from 2 GB, leaving at 3, they flickered as before the hot pages.
	// protect_serial_pressure's sample (Kyty.MemPressure, every 100 ms; never a protect's): short of memory below 6 GiB of free
	// RAM or 4 GiB of commit left, or while the hot pages' pressure holds; no longer short only at 8 GiB / 6 GiB (2 GiB of
	// hysteresis). The 6 GiB entry is the park code's 4 GiB floor (the bug checks' low-memory precondition) plus 2 GiB: the
	// broad wait is in force before that floor even if 2 GiB go in one sample. An unreadable figure counts as short.
	void SampleSerialPressure() {
		constexpr uint64_t GiB       = uint64_t {1} << 30u;
		const uint64_t     available = LocalPlatform::AvailablePhysicalMemory();
		const auto         commit    = LocalPlatform::SystemCommit();
		// (was before hot: a HotReadsPressure that raises both between the two loads is then seen as hot, never cleared.)
		const bool         was       = m_serial_pressure.load(std::memory_order_acquire);
		const bool         hot       = m_hot_pressure.load(std::memory_order_acquire);
		bool               next      = true;
		if (available != 0 && commit.limit != 0)
			next = was ? hot || available < 8 * GiB || commit.available < 6 * GiB
			           : hot || available < 6 * GiB || commit.available < 4 * GiB;
		if (next != was) m_serial_pressure.store(next, std::memory_order_release);
		// (The staleness watchdog's stamp (SerialBroad) after the result: a fresh stamp never stands beside an older result.)
		m_serial_stamp.store(GetTickCount64(), std::memory_order_release);
		if (next == was) return;
		static uint32_t reports = 0; // (this thread's only)
		if (reports++ < 16)
			std::printf("Memory: %llu MiB free, %llu MiB of commit left: protection changes wait for %s "
			            "(KYTY_PROTECT_SERIAL_PRESSURE)\n",
			            static_cast<unsigned long long>(available >> 20u),
			            static_cast<unsigned long long>(commit.available >> 20u),
			            next ? "any map or unmap" : "maps and unmaps in their page-table pages only");
	}
	bool HotReadsPressure() {
		static const uint64_t minimum = [] {
			const char* value = std::getenv("KYTY_HOT_READS_MIN_AVAIL_MB");
			return (value != nullptr && *value != '\0' ? std::strtoull(value, nullptr, 10) : uint64_t {1536}) << 20u;
		}();
		bool pressure = m_hot_pressure.load(std::memory_order_relaxed);
		if (minimum == 0) return pressure;
		const uint64_t available = LocalPlatform::AvailablePhysicalMemory();
		if (available == 0) return pressure;
		const bool next = pressure ? available < minimum + (uint64_t {512} << 20u) : available < minimum;
		if (next != pressure) {
			m_hot_pressure.store(next, std::memory_order_relaxed);
			// (protect_serial_pressure: hot-reads pressure brings the broad wait back at once, before CoolHotReads drains.)
			if (next) m_serial_pressure.store(true, std::memory_order_release);
			static std::atomic<uint32_t> reports {0};
			if (reports.fetch_add(1, std::memory_order_relaxed) < 8)
				std::printf("Memory: %llu MiB left on the PC: the pages read back %s\n",
				            static_cast<unsigned long long>(available >> 20u),
				            next ? "get guards like the rest until there is more (KYTY_HOT_READS_MIN_AVAIL_MB)"
				                 : "keep no access again");
		}
		return next;
	}

	// The pages not read back for a while (HotReadsKeepMs) go back to guards, their backing pages unlocked: twice a
	// second, under the lock held exclusively (no protection of the trackers changes meanwhile) when it is free at once.
	// While the PC is short of memory, all of them, every flip until none is left. The render thread's
	// (GpuResourceManager::RunCollectors).
	void CoolHotReads() {
		constexpr uint64_t Page = 0x1000;
		const uint64_t     now  = GetTickCount64();
		if (now - m_hot_cooled < 500 && !m_hot_draining) return;
		m_hot_cooled        = now;
		const bool pressure = kyty_local_read_guard.load(std::memory_order_relaxed) != 0 &&
		                      kyty_local_hot_reads.load(std::memory_order_relaxed) != 0 && HotReadsPressure();
		{
			std::lock_guard hot_lock(m_hot_mutex);
			m_hot_draining = pressure && !m_hot.empty();
			if (!m_hot_draining && std::none_of(m_hot.begin(), m_hot.end(), [&](const auto& hot) {
				    return now - hot.second.noted >= HotReadsKeepMs;
			    }))
				return;
		}
		std::unique_lock lock(m_mutex, std::try_to_lock);
		if (!lock.owns_lock()) return;
		std::lock_guard hot_lock(m_hot_mutex);
		uint64_t        cooled = 0;
		for (auto it = m_hot.begin(); it != m_hot.end() && cooled < (pressure ? 2048u : 512u);) {
			const auto page = it->first;
			if ((!pressure && now - it->second.noted < HotReadsKeepMs) || BusyUnlocked(page, Page)) {
				++it;
				continue;
			}
			// (In guard mode only these pages of the views have no access: ProtectView.)
			MEMORY_BASIC_INFORMATION info {};
			if (kyty_local_read_guard.load(std::memory_order_relaxed) != 0 &&
			    VirtualQuery(reinterpret_cast<const void*>(page), &info, sizeof(info)) == sizeof(info) &&
			    info.Type == MEM_MAPPED && info.State == MEM_COMMIT && info.Protect == PAGE_NOACCESS) {
				DWORD old = 0;
				(void)VirtualProtect(reinterpret_cast<void*>(page), Page, PAGE_GUARD | PAGE_READONLY, &old);
			}
			UnlockHotBacking(it->second.backing);
			it = m_hot.erase(it);
			++cooled;
		}
		m_hot_draining = pressure && !m_hot.empty();
		LiveCounters::Add(LiveCounters::ReadHotCools, cooled);
	}

	// The texture offload is about to give [backing, backing + size) of the backing view no access, or discard it: the
	// pages read back there are no longer locked (Windows unlocks a locked page given no access; a discard would keep a
	// locked one in RAM), so they leave the set. Their guest pages have guards by then: the offload counts its range
	// (TextureOffload::MayOverlap) before its watchers protect the guest view, and ProtectView gives such pages guards.
	// (Bios2000's point in PR #164.)
	void DropHotBacking(uint64_t backing, uint64_t size) {
		constexpr uint64_t Page  = 0x1000;
		const auto         begin = reinterpret_cast<uint8_t*>(backing & ~(Page - 1));
		const auto         end   = reinterpret_cast<uint8_t*>(backing + size);
		std::lock_guard    lock(m_hot_mutex);
		if (m_hot_locks.empty() || m_hot_locks.lower_bound(begin) == m_hot_locks.lower_bound(end)) return;
		for (auto it = m_hot.begin(); it != m_hot.end();) {
			if (it->second.backing >= begin && it->second.backing < end) {
				UnlockHotBacking(it->second.backing);
				it = m_hot.erase(it);
			} else {
				++it;
			}
		}
	}
#endif

	bool MapBacking(uint64_t vaddr, uint64_t size, uint64_t backing_offset,
	                VirtualMemory::Mode               mode,
	                GuestBackingStore::FailureReason* failure_reason = nullptr) {
		LiveTrace::SlowOsCallScope slow(LiveTrace::OsMapBacking, vaddr, size);
		BatchEntry(); // (batch_busy_once)
		// (Offloaded ranges of the memory mapped given back first: the new view would not fault.)
		TextureOffload::OnBackingMapped(GetBackingBase() + backing_offset, size);
		MaterializeParked(vaddr, size);
		FreeSplit split;
		{
			ExclusiveLock lock(m_mutex);
			// (Guest maps and unmaps run one at a time: another one over the range is only waited for here.)
			if (!t_batch_section) m_busy_done.wait(lock.Lock(), [&] { return !BusyUnlocked(vaddr, size); });
			if (!ConsumeDeferredUnlocked(vaddr, size, &split)) {
				if (failure_reason != nullptr) {
					*failure_reason = GuestBackingStore::FailureReason::AddressRangeUnavailable;
				}
				return false;
			}
			if (!t_batch_section) m_busy.emplace_back(vaddr, vaddr + size); // (batch_busy_once: its section's)
		}
		// The system calls without the lock (BusyUnlocked): the trackers' protections of other ranges go on.
		const auto called     = __rdtsc();
		const bool split_done = SplitPlaceholders(split, vaddr, size);
		const auto host_mode  = VirtualMemory::IsExecute(mode)
		                            ? VirtualMemory::Mode::ExecuteReadWrite
		                            : VirtualMemory::Mode::ReadWrite;
		const bool mapped =
		    split_done && m_backing->MapExistingPlaceholderFixed(vaddr, size, backing_offset, host_mode, failure_reason);
		LiveCounters::Add(LiveCounters::AddressSpaceMapCallKt, (__rdtsc() - called) >> 10u);
		{
			ExclusiveLock lock(m_mutex);
			if (mapped) {
				EXIT_IF(!AddMappedUnlocked(vaddr, size, MappingType::Backing));
			} else {
				RestoreSplitUnlocked(split, vaddr, size);
			}
			if (!t_batch_section) EraseBusyUnlocked(vaddr, vaddr + size);
		}
		if (!t_batch_section) m_busy_done.notify_all();
		return mapped;
	}

	bool UnmapBacking(uint64_t vaddr, uint64_t size) {
		bool unmapped = false;
		{
			LiveTrace::SlowOsCallScope slow(LiveTrace::OsUnmapBacking, vaddr, size);
			struct UnmapHold {
				uint64_t start = __rdtsc();
				~UnmapHold() { LiveCounters::Add(LiveCounters::AddressSpaceUnmapHoldKt, (__rdtsc() - start) >> 10u); }
			} unmap_hold;
			// The views over the range busy, the system calls without the lock (BusyUnlocked): a partial unmap of a big
			// view held it for milliseconds (4.5 ms for a 52 MiB one, 1.5-5 ms a call late in a laptop session), every
			// protection of the GPU trackers anywhere waiting behind it.
			uint64_t busy_begin = vaddr, busy_end = vaddr + size;
			bool     contained  = false;
			{
				ExclusiveLock lock(m_mutex);
				// (Guest maps and unmaps run one at a time: another one over the views is only waited for here.)
				for (;;) {
					contained = ContainsMappedUnlocked(vaddr, size, MappingType::Backing);
					if (!contained) break;
					busy_begin = vaddr;
					busy_end   = vaddr + size;
					m_backing->ViewSpan(vaddr, size, &busy_begin, &busy_end);
					if (t_batch_section) break; // (batch_busy_once: its section's)
					if (!BusyUnlocked(busy_begin, busy_end - busy_begin)) {
						m_busy.emplace_back(busy_begin, busy_end);
						break;
					}
					const auto waited = __rdtsc();
					m_busy_done.wait(lock.Lock());
					LiveCounters::Add(LiveCounters::AddressSpaceUnmapWaitKt, (__rdtsc() - waited) >> 10u);
				}
			}
			if (contained) {
				bool                                       placeholder_preserved = false;
				std::vector<std::pair<uint64_t, uint64_t>> freed, spans;
				const auto                                 called = __rdtsc();
				const bool done = m_backing->Unmap(vaddr, size, &placeholder_preserved, &freed) && placeholder_preserved;
				LiveCounters::Add(LiveCounters::AddressSpaceUnmapCallKt, (__rdtsc() - called) >> 10u);
				{
					ExclusiveLock lock(m_mutex);
					if (done) {
						EXIT_IF(!RemoveMappedUnlocked(vaddr, size, MappingType::Backing));
						spans    = AddFreedUnlocked(freed);
						unmapped = true;
					}
					if (!t_batch_section) EraseBusyUnlocked(busy_begin, busy_end);
				}
				if (!t_batch_section) m_busy_done.notify_all();
				// (The free placeholders around them made one without the lock: guest maps and unmaps, the only users of
				// the free list, run one at a time.)
				CoalesceSpans(spans);
			}
		}
		if (g_remapped_count != 0) {
			LiveCounters::Add(LiveCounters::RemappedViews, std::exchange(g_remapped_count, 0u));
		}
		g_remap_window_begin.store(0, std::memory_order_release);
		return unmapped;
	}

	// The free-range queries below only read, so they share the lock with the page trackers'
	// protection changes (ProtectTransient, hundreds a frame on the render thread). Taken
	// exclusively, the hundreds of queries of one hint-less guest mapping (FindGuestFreeRange)
	// kept the render thread waiting up to 15 ms at a time while rolling in Boletaria.
	uint64_t ReserveAligned(uint64_t search_addr, uint64_t size, uint64_t alignment) {
		if (size == 0) {
			return 0;
		}
		alignment = std::max<uint64_t>(alignment != 0 ? alignment : PageSize(), PageSize());
		std::shared_lock lock(m_mutex);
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
		std::shared_lock lock(m_mutex);
		return FindFreeAlignedUnlocked(search_start, search_end, size, alignment);
	}

	bool ReserveFixed(uint64_t vaddr, uint64_t size) {
		if (vaddr == 0 || size == 0 || !IsPageAligned(vaddr) || !IsPageAligned(size)) {
			return false;
		}
		std::shared_lock lock(m_mutex);
		return FreeOrParkedUnlocked(vaddr, size);
	}

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
	bool TestContainsFree(uint64_t vaddr, uint64_t size) {
		ExclusiveLock lock(m_mutex);
		return FreeOrParkedUnlocked(vaddr, size);
	}
#endif

	bool ReleaseFree(uint64_t vaddr, uint64_t size) {
		std::shared_lock lock(m_mutex);
		return FreeOrParkedUnlocked(vaddr, size);
	}

	bool Commit(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
		MaterializeParked(vaddr, size);
		ExclusiveLock lock(m_mutex);
		if (!ConsumeUnlocked(vaddr, size)) {
			return false;
		}
		const auto host_mode = VirtualMemory::IsExecute(mode)
		                           ? VirtualMemory::Mode::ExecuteReadWrite
		                           : VirtualMemory::Mode::ReadWrite;

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		LiveTrace::SlowOsCallScope slow(LiveTrace::OsAlloc, vaddr, size);
		// Traido de todojuegos67-bot/kytyps5 (GPL-2): refused for lack of commit, a release pass and another try (MemGuard;
		// only on an out-of-memory error, else as before).
		auto* ptr = MemGuard::RetryOs("guest private commit", size, [&] {
			return VirtualAlloc2(GetCurrentProcess(), reinterpret_cast<void*>(vaddr), size,
			                     MEM_RESERVE | MEM_COMMIT | MEM_REPLACE_PLACEHOLDER, GetProtect(host_mode), nullptr, 0);
		});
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
		ExclusiveLock lock(m_mutex);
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
			LiveTrace::SlowOsCallScope slow(LiveTrace::OsFree, region_vaddr, region_size);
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

	// Whether a backing map or unmap is changing a range that overlaps [vaddr, vaddr + size) outside the lock: its page-table
	// pages (2 MiB of addresses each, and the next one where it ends on one's start) as a whole. Windows' memory manager
	// bug-checked (0x1A/0x41202, issues #5 and #50, 16 GB PCs) in a protection change of a host thread from the first page
	// of a 2 MiB-aligned range (a texture's) while another view was mapped or unmapped: busy ranges were per view, and a
	// protection change of a neighbouring view in the same page-table page went on during the system calls. Maps and
	// unmaps run one at a time anyway; protection changes in those pages wait for them.
	// Any map or unmap anywhere makes a protection change wait, not only one in its page-table pages (the views are all of
	// one section: their prototype PTEs are shared): two reporters of #5 still bug-checked with v20261018, whose waits
	// were per page-table page; no measurable cost (an RTX 5090 desktop and an RTX 3080 laptop, 1-1 routes A-B-A).
	// KYTY_PROTECT_SERIAL=0: the per page-table page waits only.
	// protect_serial_pressure (env KYTY_PROTECT_SERIAL_PRESSURE; unset: on under KYTY_SPECULATE=4, off otherwise; =0 / 1
	// force it; KYTY_PROTECT_SERIAL set overrides it): the any-map-anywhere wait only while the PC is short of memory (the
	// precondition of the #5 / #50 / #91 bug checks), the per page-table page wait always (KYTY_PROTECT_SERIAL=0 took render
	// protect 11.5 -> 3.5 us a call, no bug check at ~49 GB free). KYTY_PROTECT_SERIAL=0 forces the narrow wait, any other
	// value the broad one, as before; mode 0, or the gate off: broad. 'Short' is m_serial_pressure, sampled every 100 ms by
	// Kyty.MemPressure (SampleSerialPressure), never by a protect; a sample older than 300 ms counts as short. The switch
	// toward broad needs no barrier: a protect runs its system call under the shared lock (ProtectTransient), and a map or
	// unmap registers its busy range under the exclusive lock, so a map / unmap that begins after the flag rose waits for
	// every protect still running (narrow ones included) to leave, and every protect after it sees the flag and its busy
	// range and waits; only pairs already overlapping when the flag rose (both begun under the narrow rule) finish as they
	// began. (ArmReadGuard's first VirtualProtect runs without the lock under either rule, as before.)
	[[nodiscard]] static int ProtectSerialEnv() { // (-1 unset, 0 narrow, 1 broad)
		static const int value = [] {
			const char* v = std::getenv("KYTY_PROTECT_SERIAL");
			return v == nullptr || *v == '\0' ? -1 : *v == '0' ? 0 : 1;
		}();
		return value;
	}
	[[nodiscard]] static bool SerialPressureGateOn() {
#if KYTY_PLATFORM != KYTY_PLATFORM_WINDOWS
		return false; // (no sampler outside Windows: the broad wait, and batch_busy_once, off by default, stays allowed)
#else
		static const bool on = [] {
			const char* v      = std::getenv("KYTY_PROTECT_SERIAL_PRESSURE");
			const char* mode   = std::getenv("KYTY_SPECULATE");
			const bool  wanted = v != nullptr && *v != '\0' ? *v != '0' : mode != nullptr && mode[0] == '4' && mode[1] == '\0';
			// (Not with the texture offload: it gives backing pages real no-access and discards them at any free RAM.)
			return ProtectSerialEnv() < 0 && wanted && TextureOffload::GetMode() != TextureOffload::Mode::Offload;
		}();
		return on;
#endif
	}
	// `count_stale` (a protection's first test, ProtectTransient): the staleness watchdog's broad wait counted
	// (as_serial_broad_stale), only where it decides.
	[[nodiscard]] bool SerialBroad(bool count_stale = false) const {
		if (const int forced = ProtectSerialEnv(); forced >= 0) return forced == 1;
		if (!SerialPressureGateOn() || ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 4) return true;
		if (m_serial_pressure.load(std::memory_order_acquire)) return true;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		// (Staleness watchdog: a sample older than 300 ms, e.g. Kyty.MemPressure starved among busy threads, counts as short:
		// the broad wait until the sampler runs again. GetTickCount64 reads shared user data, no system call.)
		if (GetTickCount64() - m_serial_stamp.load(std::memory_order_acquire) > 300) {
			if (count_stale) LiveCounters::Add(LiveCounters::AsSerialBroadStale);
			return true;
		}
#endif
		return false;
	}
	[[nodiscard]] bool BusyUnlocked(uint64_t vaddr, uint64_t size, bool count_stale = false) const {
		const bool serial = SerialBroad(count_stale);
		if (serial && !m_busy.empty()) return true;
		constexpr uint64_t PageTablePage = uint64_t {2} << 20u;
		for (const auto& [begin, end]: m_busy) {
			const auto page_begin = begin & ~(PageTablePage - 1u);
			const auto page_end   = (end + PageTablePage) & ~(PageTablePage - 1u);
			if (vaddr < page_end && page_begin < vaddr + size) return true;
		}
		return false;
	}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
public:
	// park_whole_views: Kyty.Release's release of a parked view (its caller holds the guest memory operations' lock, as a
	// guest map that materializes one does).
	void ReleaseParkedView(uint64_t vaddr, uint64_t size) { MaterializeParked(vaddr, size); }

	// Kyty.Trim's trim of a parked range (VirtualUnlock), 16 MiB at a time, each busy meanwhile: no map or unmap runs in
	// its page-table pages then, nor it during theirs (it ran unlocked before, during a view's map again too: one of the
	// overlaps of the bug check above). No lock is held during the trim.
	// KYTY_TRIM_IDLE (live trim_idle; -1, the default: on under KYTY_SPECULATE=4, off otherwise; 1 on, 0 off): with
	// every protection change waiting for any busy range (BusyUnlocked), a chunk held busy while the GPU thread works made
	// its protects wait (8.9 ms of an 83 ms frame in a Demon's Souls area transition). A chunk now starts only while the
	// GPU thread sits in its idle wait (GpuIdle) and nothing waits on a busy range: a state, no timer; the parked memory
	// stays in the working set meanwhile (the backlog, g_trim_backlog_bytes).
	void TrimParked(uint64_t vaddr, uint64_t size) {
		constexpr uint64_t Chunk       = uint64_t {16} << 20u;
		static auto&       idle_switch = LiveSwitch::Find("trim_idle", -1);
		for (uint64_t at = vaddr, end = vaddr + size; at < end;) {
			const uint64_t next = std::min(end, (at & ~(Chunk - 1u)) + Chunk);
			if (const auto idle = idle_switch.load(std::memory_order_relaxed);
			    idle > 0 || (idle < 0 && ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4)) {
				static auto& cap   = LiveSwitch::Find("trim_idle_cap_mb", 2048);
				const auto   ready = [&] {
					return (GpuIdle::g_idle.load(std::memory_order_acquire) &&
					        m_busy_waiters.load(std::memory_order_acquire) == 0) ||
					       g_trim_backlog_bytes.load(std::memory_order_relaxed) >
					           (static_cast<uint64_t>(std::max<int64_t>(cap.load(std::memory_order_relaxed), 0)) << 20u);
				};
				while (!ready()) std::this_thread::sleep_for(std::chrono::microseconds(200));
			}
			{
				ExclusiveLock lock(m_mutex);
				m_busy_done.wait(lock.Lock(), [&] { return !BusyUnlocked(at, next - at); });
				m_busy.emplace_back(at, next);
			}
			const auto trimmed = __rdtsc();
			VirtualUnlock(reinterpret_cast<void*>(at), next - at);
			LiveCounters::Add(LiveCounters::AddressSpaceTrimKt, (__rdtsc() - trimmed) >> 10u);
			{
				ExclusiveLock lock(m_mutex);
				EraseBusyUnlocked(at, next);
			}
			m_busy_done.notify_all();
			at = next;
		}
	}

private:
#endif

	// (With m_mutex held shared.) Returns once no map or unmap is changing [vaddr, vaddr + size).
	// `count_stale`: SerialBroad's, for the first test only (the waits' re-tests are not protections).
	void WaitNotBusy(std::shared_lock<std::shared_mutex>& lock, uint64_t vaddr, uint64_t size, bool count_stale = false) {
		if (t_batch_section || !BusyUnlocked(vaddr, size, count_stale)) return; // (batch_busy_once: its own section)
		LiveCounters::Add(LiveCounters::AddressSpaceBusyWaits);
		const auto start = __rdtsc();
		m_busy_waiters.fetch_add(1, std::memory_order_acq_rel); // (trim_idle: a thread waits on a busy range)
		m_busy_done.wait(lock, [&] { return !BusyUnlocked(vaddr, size); });
		m_busy_waiters.fetch_sub(1, std::memory_order_acq_rel);
		LiveCounters::Add(LiveCounters::AddressSpaceBusyWaitKt, (__rdtsc() - start) >> 10u);
	}

	void EraseBusyUnlocked(uint64_t begin, uint64_t end) {
		const auto it = std::find(m_busy.begin(), m_busy.end(), std::pair<uint64_t, uint64_t> {begin, end});
		EXIT_IF(it == m_busy.end());
		m_busy.erase(it);
	}

public:
	// batch_busy_once (KernelBatchMap2): the batch thread's busy section, N entries long.
	static inline thread_local bool     t_batch_section = false;
	static inline thread_local uint32_t t_batch_count = 0, t_batch_per = 0;
	static constexpr uint64_t           BatchBegin = 0, BatchEnd = 1; // (a range nothing maps: any busy range stops all)
	// (A section's busy range [0, 1) stops protection changes only under the broad wait; under the narrow one its maps, whose
	// own ranges it doesn't register, would go unwaited even per page-table page: off with KYTY_PROTECT_SERIAL=0, and off
	// whenever protect_serial_pressure is on, so a section never spans a switch from broad to narrow.)
	[[nodiscard]] static bool BatchSectionsAllowed() {
		return ProtectSerialEnv() != 0 && !SerialPressureGateOn();
	}
	void BatchSectionBegin(uint32_t per) {
		t_batch_per = per;
		OpenBatchSection();
	}
	void BatchSectionEnd() {
		if (t_batch_section) CloseBatchSection();
		t_batch_per = 0;
	}
	[[nodiscard]] bool BatchSectionSuspend() {
		if (!t_batch_section) return false;
		CloseBatchSection();
		return true;
	}
	void BatchSectionResume() { OpenBatchSection(); }
	// (An entry's map or unmap: past N in the section, the section is closed and opened again: its waiters run between.)
	void BatchEntry() {
		if (!t_batch_section) return;
		if (++t_batch_count > t_batch_per) {
			CloseBatchSection();
			OpenBatchSection();
			t_batch_count = 1;
		}
	}

private:
	void OpenBatchSection() {
		{
			ExclusiveLock lock(m_mutex);
			m_busy_done.wait(lock.Lock(), [&] { return m_busy.empty(); });
			m_busy.emplace_back(BatchBegin, BatchEnd);
		}
		t_batch_section = true;
		t_batch_count   = 0;
	}
	void CloseBatchSection() {
		{
			ExclusiveLock lock(m_mutex);
			EraseBusyUnlocked(BatchBegin, BatchEnd);
		}
		t_batch_section = false;
		m_busy_done.notify_all();
	}


	// `trackers`: the GPU trackers' protection (VirtualMemory::ProtectWriteWatch), not the guest's.
	bool ProtectMappedUnlocked(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode, bool trackers = false) {
		// (KYTY_WRITE_GUARD: a page a pending guest write of the command processor guards keeps no access and takes
		// `mode` for when its guard lifts, local/write-guard.h.)
		return WriteGuard::Honour(vaddr, size, mode,
		                          [&](uint64_t at, uint64_t bytes) { return ProtectMappedPages(at, bytes, mode, trackers); });
	}

	bool ProtectMappedPages(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode, bool trackers) {
		const auto end = vaddr + size;
		// The region this thread's last call found, while m_mapped has not changed since (the caller holds m_mutex, which
		// every change takes exclusively): a range inside it protects that region's pages as the walk below would, without
		// the tree walk. (1-1, 120 Hz cap: ~1,000 protections a frame, ~6,000 regions; in play ~45% of the calls hit, at
		// start-up ~88%. ABBA 1-1 / Latria / arena: render -0.22 / -0.06 / -0.10 ms, the render thread's waits for the
		// upload worker -25 / -43 / -59 us a frame.)
		struct Found {
			const void*  owner      = nullptr;
			uint64_t     generation = 0;
			MappedRegion region;
		};
		thread_local Found found;
		const auto         generation = m_mapped_generation.load(std::memory_order_relaxed);
		if (found.owner == this && found.generation == generation && vaddr >= found.region.vaddr &&
		    end <= found.region.vaddr + found.region.size) {
			LiveTrace::SlowOsCallScope slow(LiveTrace::OsProtect, vaddr, size);
			return ProtectView(vaddr, size, mode, found.region.type, trackers);
		}
		auto it = m_mapped.upper_bound(vaddr);
		if (it != m_mapped.begin()) {
			--it;
		}
		if (it != m_mapped.end() && it->second.vaddr <= vaddr && end <= it->second.vaddr + it->second.size)
			found = {this, generation, it->second};
#if defined(__linux__)
		static const bool coalesce = [] {
			const char* value = std::getenv("KYTY_LINUX_COALESCE_MPROTECT");
			return value == nullptr || value[0] != '0';
		}();
		// Linux: mprotect spans adjacent mappings, so contiguous regions take one call (Windows' VirtualProtect cannot
		// cross MapViewOfFile3 views, hence one call per region below). KYTY_LINUX_COALESCE_MPROTECT=0: one call per region.
		if (coalesce) {
			uint64_t   run_start = 0;
			uint64_t   run_end   = 0;
			const auto flush_run = [&]() {
				if (run_start >= run_end) return true;
				LiveTrace::SlowOsCallScope slow(LiveTrace::OsProtect, run_start, run_end - run_start);
				return trackers ? VirtualMemory::ProtectWriteWatch(run_start, run_end - run_start, mode)
				                : VirtualMemory::Protect(run_start, run_end - run_start, mode);
			};
			for (; it != m_mapped.end() && it->second.vaddr < end; ++it) {
				const auto& region      = it->second;
				const auto  range_start = std::max(vaddr, region.vaddr);
				const auto  range_end   = std::min(end, region.vaddr + region.size);
				if (range_start >= range_end) continue;
				if (run_start < run_end && range_start == run_end) {
					run_end = range_end;
					continue;
				}
				if (!flush_run()) return false;
				run_start = range_start;
				run_end   = range_end;
			}
			return flush_run();
		}
#endif
		for (; it != m_mapped.end() && it->second.vaddr < end; ++it) {
			const auto& region      = it->second;
			const auto  range_start = std::max(vaddr, region.vaddr);
			const auto  range_end   = std::min(end, region.vaddr + region.size);
			if (range_start >= range_end) continue;
			LiveTrace::SlowOsCallScope slow(LiveTrace::OsProtect, range_start, range_end - range_start);
			if (!ProtectView(range_start, range_end - range_start, mode, region.type, trackers)) {
				return false;
			}
		}
		return true;
	}

	// KYTY_COMMIT_PEREZOSO (local/native-memory.h LazyCommit): a granule a view shows reserved cannot be protected (the
	// system refuses memory not committed); its pages' protection is kept and given at its commit. A reserved page
	// faults on any access, so nothing gets through meanwhile. The rest as ProtectViewNow.
	bool ProtectView(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode, MappingType type, bool trackers) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (type == MappingType::Backing) {
			if (auto* lazy = NativeMemory::Lazy()) {
				// (What ProtectViewNow gives a page not read back lately: such a page was committed by its read.)
				const DWORD protection = mode == VirtualMemory::Mode::NoAccess &&
				                                 kyty_local_read_guard.load(std::memory_order_relaxed) != 0
				                             ? PAGE_GUARD | PAGE_READONLY
				                             : GetProtect(mode);
				return lazy->Protect(vaddr, size, protection, [&](uint64_t at, uint64_t bytes) {
					return ProtectViewNow(at, bytes, mode, type, trackers);
				});
			}
		}
#endif
		return ProtectViewNow(vaddr, size, mode, type, trackers);
	}

	// A guest mapping's protection; on Windows with KYTY_READ_GUARD, a view's no access as a read guard
	// (kyty_local_read_guard: private memory is no section's), but for the pages read back lately (NoteRead).
	bool ProtectViewNow(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode, MappingType type, bool trackers) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (mode == VirtualMemory::Mode::NoAccess && type == MappingType::Backing &&
		    kyty_local_read_guard.load(std::memory_order_relaxed) != 0) {
			constexpr uint64_t Page = 0x1000;
			const uint64_t     end  = vaddr + size;
			const auto         set  = [](uint64_t begin, uint64_t until, DWORD protection) {
				DWORD old = 0;
				return begin >= until ||
				       VirtualProtect(reinterpret_cast<void*>(begin), until - begin, protection, &old) != 0;
			};
			if (kyty_local_hot_reads.load(std::memory_order_relaxed) == 0 || m_hot_pressure.load(std::memory_order_relaxed))
				return set(vaddr, end, PAGE_GUARD | PAGE_READONLY);
			thread_local std::vector<std::pair<uint64_t, uint64_t>> hot;
			hot.clear();
			{
				std::lock_guard lock(m_hot_mutex);
				for (auto it = m_hot.lower_bound(vaddr & ~(Page - 1)); it != m_hot.end() && it->first < end; ++it) {
					// (A page mapped again over other memory is no longer the one locked; one the texture offload takes is
					// its guard's: DropHotBacking.)
					if (m_backing->BackingPointer(it->first, Page) != it->second.backing ||
					    TextureOffload::MayOverlap(it->first, Page))
						continue;
					const auto begin = std::max(it->first, vaddr);
					const auto until = std::min(it->first + Page, end);
					if (!hot.empty() && hot.back().second == begin) {
						hot.back().second = until;
					} else {
						hot.emplace_back(begin, until);
					}
				}
			}
			uint64_t at = vaddr;
			for (const auto& [begin, until]: hot) {
				if (!set(at, begin, PAGE_GUARD | PAGE_READONLY) || !set(begin, until, PAGE_NOACCESS)) return false;
				at = until;
			}
			return set(at, end, PAGE_GUARD | PAGE_READONLY);
		}
#endif
		return trackers ? VirtualMemory::ProtectWriteWatch(vaddr, size, mode) : VirtualMemory::Protect(vaddr, size, mode);
	}

	// A free entry consumed with its placeholder split later (SplitPlaceholders, outside the lock).
	struct FreeSplit {
		uint64_t base = 0, end = 0; // the free entry
	};

	// ConsumeUnlocked's free-list change without its system calls: the remainders become free entries now.
	bool ConsumeDeferredUnlocked(uint64_t vaddr, uint64_t size, FreeSplit* split) {
		auto it = FindContaining(vaddr, size);
		if (it == m_free.end()) {
			return false;
		}
		split->base = it->first;
		split->end  = it->first + it->second;
		m_free.erase(it);
		if (split->base != vaddr) m_free.emplace(split->base, vaddr - split->base);
		if (vaddr + size != split->end) m_free.emplace(vaddr + size, split->end - (vaddr + size));
		return true;
	}

	// The placeholder of a consumed free entry split around [vaddr, vaddr + size) (SplitUnlocked's calls). False when
	// a split failed (RestoreSplitUnlocked).
	static bool SplitPlaceholders(const FreeSplit& split, uint64_t vaddr, uint64_t size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		if (split.base != vaddr &&
		    !PlaceholderFree(reinterpret_cast<void*>(split.base), vaddr - split.base, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER))
			return false;
		if (vaddr + size != split.end &&
		    !PlaceholderFree(reinterpret_cast<void*>(vaddr), size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER))
			return false;
#else
		(void)split, (void)vaddr, (void)size;
#endif
		return true;
	}

	// A map that failed gives its free entry back whole, its placeholders (the ones split) made one again.
	void RestoreSplitUnlocked(const FreeSplit& split, uint64_t vaddr, uint64_t size) {
		m_free.erase(m_free.lower_bound(split.base), m_free.lower_bound(split.end));
		(void)vaddr, (void)size;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		// (A coalesce of one placeholder fails: nothing was split then.)
		(void)CoalescePlaceholders(split.base, split.end - split.base);
#endif
		m_free.emplace(split.base, split.end - split.base);
	}

	// AddFreeUnlocked's free-list change without its system calls, for the free placeholders of an unmap
	// (GuestBackingStore::Unmap's `freed`): each joins the list as its own entry. Returned: the spans they make with the
	// free entries next to them, where there are such, to be coalesced outside the lock (CoalesceSpans).
	std::vector<std::pair<uint64_t, uint64_t>> AddFreedUnlocked(const std::vector<std::pair<uint64_t, uint64_t>>& freed) {
		for (const auto& [vaddr, size]: freed) {
			auto [it, inserted] = m_free.emplace(vaddr, size);
			if (!inserted) it->second = size;
		}
		std::vector<std::pair<uint64_t, uint64_t>> spans;
		for (const auto& [vaddr, size]: freed) {
			const auto it    = m_free.find(vaddr);
			uint64_t   begin = it->first, end = it->first + it->second;
			for (auto first = it; first != m_free.begin() && std::prev(first)->first + std::prev(first)->second == begin;) {
				--first;
				begin = first->first;
			}
			for (auto last = std::next(it); last != m_free.end() && last->first == end; ++last) end = last->first + last->second;
			if (end - begin > size &&
			    std::none_of(spans.begin(), spans.end(), [begin](const auto& span) { return span.first == begin; }))
				spans.emplace_back(begin, end);
		}
		return spans;
	}

	// The free entries of each span made one, their placeholders first (outside the lock: guest maps and unmaps, the only
	// users of the free list, run one at a time).
	void CoalesceSpans(const std::vector<std::pair<uint64_t, uint64_t>>& spans) {
		for (const auto& [begin, end]: spans) {
			if (CoalesceFreePlaceholders(begin, end)) {
				ExclusiveLock lock(m_mutex);
				MergeFreeUnlocked(begin, end);
			}
		}
	}

	// Whether [vaddr, vaddr + size) is free: free placeholders, or ranges parked in views (GuestBackingStore::UnmapOne),
	// which a map or commit there makes free placeholders first (MaterializeParked).
	bool FreeOrParkedUnlocked(uint64_t vaddr, uint64_t size) {
		if (FindContaining(vaddr, size) != m_free.end()) return true;
		const auto end = vaddr + size;
		for (auto at = vaddr; at < end;) {
			if (const auto it = FindContaining(at, 1); it != m_free.end()) {
				at = it->first + it->second;
			} else if (const auto parked_end = m_backing->ParkedEnd(at); parked_end != 0) {
				at = parked_end;
			} else {
				return false;
			}
		}
		return true;
	}

	// The ranges parked in views over [vaddr, vaddr + size) made free placeholders before a map or commit there: their
	// views split for real (GuestBackingStore::Materialize), busy meanwhile (their mapped parts are mapped again).
	void MaterializeParked(uint64_t vaddr, uint64_t size) {
		uint64_t begin = UINT64_MAX, end = 0;
		if (!m_backing->ParkedViews(vaddr, size, &begin, &end)) return;
		{
			ExclusiveLock lock(m_mutex);
			if (!t_batch_section) { // (batch_busy_once: its section's)
				m_busy_done.wait(lock.Lock(), [&] { return !BusyUnlocked(begin, end - begin); });
				m_busy.emplace_back(begin, end);
			}
		}
		std::vector<std::pair<uint64_t, uint64_t>> freed, spans;
		m_backing->Materialize(vaddr, size, &freed);
		{
			ExclusiveLock lock(m_mutex);
			spans = AddFreedUnlocked(freed);
			if (!t_batch_section) EraseBusyUnlocked(begin, end);
		}
		if (!t_batch_section) m_busy_done.notify_all();
		CoalesceSpans(spans);
		if (g_remapped_count != 0) {
			LiveCounters::Add(LiveCounters::RemappedViews, std::exchange(g_remapped_count, 0u));
		}
		g_remap_window_begin.store(0, std::memory_order_release);
	}

	static bool CoalesceFreePlaceholders(uint64_t begin, uint64_t end) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		return CoalescePlaceholders(begin, end - begin);
#else
		(void)begin, (void)end;
		return true;
#endif
	}

	// The free entries of [begin, end) made one (their placeholders were: CoalesceFreePlaceholders).
	void MergeFreeUnlocked(uint64_t begin, uint64_t end) {
		m_free.erase(m_free.lower_bound(begin), m_free.lower_bound(end));
		m_free.emplace(begin, end - begin);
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
		m_mapped_generation.fetch_add(1, std::memory_order_relaxed);
		return m_mapped.emplace(vaddr, MappedRegion {vaddr, size, type}).second;
	}

	bool RemoveMappedUnlocked(uint64_t vaddr, uint64_t size, MappingType type) {
		if (!ContainsMappedUnlocked(vaddr, size, type)) {
			return false;
		}
		m_mapped_generation.fetch_add(1, std::memory_order_relaxed);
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

	void ReserveGuestRegions() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		constexpr uint64_t MinimumRegionSize = 0x1000000;
		const auto         process           = GetCurrentProcess();
		auto               guest_end         = HOST_USER_MAX + 1u;
		auto               next_addr         = HOST_SYSTEM_MANAGED_MIN;
		// KYTY_RESERVE_CEILING=<hex>: stop below it, leaving the top of the 40-bit range to the
		// driver. DLSS frame generation (KYTY_FRAMEGEN) needs it: NVIDIA's optical flow and NGX
		// interop reserve about 44 GiB of host address space below 1 TiB when the device is
		// created, and fail it (VK_ERROR_INITIALIZATION_FAILED) when the guest took all of it.
		// With frame generation the guest stops at 512 GiB (its mappings take the lowest free
		// addresses, tens of GiB above HOST_USER_MIN): a ceiling of 0xE0_0000_0000 left an RTX 5090
		// enough, an RTX 5080's device creation failed until 0x80_0000_0000 (issue #32).
		// (DLSS super resolution, KYTY_UPSCALER=dlss, makes its device through NGX the same way.)
		const char* framegen   = std::getenv("KYTY_FRAMEGEN");
		const char* upscaler   = std::getenv("KYTY_UPSCALER");
		const bool  streamline = (framegen != nullptr && std::atoi(framegen) > 0) ||
		                        (upscaler != nullptr && std::strcmp(upscaler, "dlss") == 0) ||
		                        // (fork) KYTY_UPSCALER_DLSS_LIVE=1 (frame-gen.cpp) loads Streamline with any upscaler (DLSS ready live, the
		                        // [reescalador-arranque] line): with FSR 4/FSR 3.1/XeSS chosen the guest took the space up to
		                        // 1 TiB and vkCreateDevice through sl.interposer crashed in the Vulkan layers (RTSS, capture
		                        // hooks), as issue #32/#45 with DLSS. The same ceiling and hole as DLSS.
		                        [&] {
			                        const char* live = std::getenv("KYTY_UPSCALER_DLSS_LIVE");
			                        return live != nullptr && live[0] == '1' && upscaler != nullptr && *upscaler != '\0';
		                        }();
		uint64_t ceiling = 0;
		if (const char* value = std::getenv("KYTY_RESERVE_CEILING"); value != nullptr && *value != '\0') {
			ceiling = std::strtoull(value, nullptr, 16);
		} else if (streamline) {
			ceiling = 0x8000000000ull;
		}
		if (ceiling != 0) {
			guest_end = std::clamp<uint64_t>(ceiling, HOST_USER_MIN, guest_end);
		}
		// KYTY_FG_ADDRESS_HOLE=0|1 (default 1 with frame generation): 64 GiB right above the guest held free until the
		// Vulkan device is made (ReleaseFrameGenAddressHole). The executable is not randomized (/DYNAMICBASE:NO), so the
		// process's allocations after the guest's take the lowest free addresses one after another, from the guest's end
		// up: on an RTX 5080 the device creation with frame generation failed (VK_ERROR_INITIALIZATION_FAILED) until the
		// user turned on bottom-up address randomization for the emulator in Windows' exploit protection (issue #45),
		// which scatters them. (The size NVIDIA's interop reserved below 1 TiB on the 5090: about 44 GiB.)
		if (streamline && guest_end <= (uint64_t {1} << 40u) - FrameGenHoleSize) {
			const char* hole = std::getenv("KYTY_FG_ADDRESS_HOLE");
			if (hole == nullptr || *hole != '0') {
				g_frame_gen_hole = VirtualAlloc(reinterpret_cast<void*>(guest_end), FrameGenHoleSize, MEM_RESERVE,
				                                PAGE_NOACCESS);
			}
		}

		while (next_addr < guest_end) {
			MEMORY_BASIC_INFORMATION info {};
			if (VirtualQuery(reinterpret_cast<const void*>(next_addr), &info, sizeof(info)) == 0) {
				EXIT("failed to inspect guest address space at 0x%016" PRIx64 "\n", next_addr);
			}

			const auto region_base = reinterpret_cast<uint64_t>(info.BaseAddress);
			const auto region_end =
			    std::min<uint64_t>(guest_end, region_base + static_cast<uint64_t>(info.RegionSize));
			const auto reserve_start =
			    AlignUp(std::max<uint64_t>(region_base, HOST_SYSTEM_MANAGED_MIN), m_granularity);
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
#else
		const std::array<std::pair<uint64_t, uint64_t>, 3> regions {{
		    {HOST_SYSTEM_MANAGED_MIN, HOST_SYSTEM_MANAGED_MAX + 1u},
		    {HOST_SYSTEM_RESERVED_MIN, HOST_SYSTEM_RESERVED_MAX + 1u},
		    {HOST_USER_MIN, HOST_USER_MAX + 1u},
		}};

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
		// The free ranges are sorted and disjoint: the first that can hold a candidate at or past
		// search_start is the one containing it (or the next). Scanning from the bottom of the
		// address space walked thousands of free ranges below it, again for each guest
		// reservation a hint-less mapping skips (FindGuestFreeRange).
		auto it = m_free.upper_bound(search_start);
		if (it != m_free.begin()) {
			--it;
		}
		for (; it != m_free.end() && it->first < search_end; ++it) {
			const auto& [base, range_size] = *it;
			const auto candidate           = AlignUp(std::max(base, search_start), alignment);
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
			if (!PlaceholderFree(reinterpret_cast<void*>(base), left_size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER)) {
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
			if (!PlaceholderFree(reinterpret_cast<void*>(it->first), size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER)) {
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
		VirtualMemory::WriteWatchUnmapped(vaddr, size);
		EXIT_IF(ptr == MAP_FAILED || reinterpret_cast<uint64_t>(ptr) != vaddr);
#else
		(void)vaddr;
		(void)size;
#endif
	}

	// Shared by the transient (page-watch) protection changes and the ownership queries, which
	// only read the maps: guest write faults and GPU readbacks on many threads otherwise queue on
	// it for every VirtualProtect. Mapping changes take it exclusively.
	std::shared_mutex                          m_mutex;
	// Ranges a backing map or unmap is changing outside m_mutex (MapBacking, UnmapBacking: their system calls), under
	// it; what overlaps one waits for it (WaitNotBusy). Guest maps and unmaps run one at a time (the kernel's memory
	// operation mutex).
	std::vector<std::pair<uint64_t, uint64_t>> m_busy;
	std::condition_variable_any                m_busy_done;
	std::atomic<int32_t>                       m_busy_waiters {0}; // (trim_idle: the threads asleep in WaitNotBusy)
	std::atomic<bool>     m_serial_pressure {true}; // (protect_serial_pressure: short of memory; broad until the first sample)
	std::atomic<uint64_t> m_serial_stamp {0};       // (protect_serial_pressure: GetTickCount64 of the last sample; stale = broad)
	std::map<uint64_t, uint64_t>               m_free;
	std::map<uint64_t, MappedRegion>            m_mapped;
	// Moves with every change of m_mapped (under m_mutex exclusive): a region a thread found earlier is still m_mapped's
	// while it has not moved (ProtectMappedPages' lookup cache).
	std::atomic<uint64_t>                      m_mapped_generation {0};
	std::vector<std::pair<uint64_t, uint64_t>> m_owned;
	uint64_t                                   m_granularity = 0x10000;
	GuestBackingStore*                         m_backing     = nullptr;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// The pages read back lately (NoteRead) by guest address, with their locked page of the backing view and the time
	// of their last read fault; the locks per backing page (aliases share one).
	struct HotRead {
		uint8_t* backing = nullptr;
		uint64_t noted   = 0;
	};
	static constexpr size_t   HotReadsMax    = 8192; // 32 MiB locked at most (memory.cpp AllowHotReadLocks)
	static constexpr uint64_t HotReadsKeepMs = 8000;
	bool LockHotBacking(uint8_t* backing) {
		auto [it, inserted] = m_hot_locks.try_emplace(backing, 0);
		if (inserted && VirtualLock(backing, 0x1000) == 0) {
			m_hot_locks.erase(it);
			return false;
		}
		++it->second;
		return true;
	}
	void UnlockHotBacking(uint8_t* backing) {
		auto it = m_hot_locks.find(backing);
		if (it == m_hot_locks.end() || --it->second != 0) return;
		(void)VirtualUnlock(backing, 0x1000);
		m_hot_locks.erase(it);
	}
	std::mutex                   m_hot_mutex;
	std::map<uint64_t, HotRead>  m_hot;
	std::map<uint8_t*, uint32_t> m_hot_locks;
	uint64_t                     m_hot_cooled = 0; // (CoolHotReads: one thread)
	bool                         m_hot_draining = false; // (CoolHotReads: short of memory, pages left to cool)
	std::atomic<bool>            m_hot_pressure {false}; // HotReadsPressure
	std::atomic<bool>            m_serial_stop {false}; // (Kyty.MemPressure's end)
	std::thread                  m_serial_sampler;      // (protect_serial_pressure)
#endif
};

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
static void TrimParkedRange(uint64_t vaddr, uint64_t size) {
	if (auto* space = g_trim_space.load(std::memory_order_acquire); space != nullptr) {
		space->TrimParked(vaddr, size);
	} else {
		VirtualUnlock(reinterpret_cast<void*>(vaddr), size);
	}
}
#endif
