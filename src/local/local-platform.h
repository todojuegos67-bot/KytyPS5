#pragma once
// Host-OS helpers for the local performance and diagnostic code (thread names, thread
// ids, CPU pinning), so the local headers stay free of <windows.h> and Linux-only APIs.

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace LocalPlatform {

// Names the calling thread (Linux: 15 characters are kept).
void SetThreadName(const char* name);

// The OS id of the calling thread (Linux: gettid, Windows: GetCurrentThreadId).
uint32_t ThreadId();

// A CPU list as read ("0,8-15" -> "0,8,9,10,11,12,13,14,15"; "none" when it names no CPU 0..63): what start-up lines
// print, so a list read otherwise than meant shows.
std::string CpuListResolved(const char* list);

// Pins the calling thread to a comma-separated CPU list ("1,2,3", ranges "8-15"); an empty or invalid
// list leaves the affinity alone.
void PinThreadToCpuList(const char* list);

// Pins a thread (a CurrentThreadHandle) to a CPU list; false if the list or the call fails.
bool PinThreadHandleToCpuList(uint64_t handle, const char* list);

// Windows: the process's default CPU set as a CPU list; "" restores all CPUs. Linux: false.
bool SetProcessDefaultCpuList(const char* list);

// Opaque handle of the calling thread for ThreadCpuSeconds (valid while the thread runs).
uint64_t CurrentThreadHandle();
double   ThreadCpuSeconds(uint64_t handle);
// The calling thread's run time in TSC ticks (Windows: QueryThreadCycleTime; exact, unlike the
// tick-sampled ThreadCpuSeconds). Linux: 0.
uint64_t CurrentThreadCycles();
// The calling thread's scheduling priority (Windows: THREAD_PRIORITY_*, -2 lowest .. 2 highest; Linux: 0).
int CurrentThreadPriority();
// The idle time (100 ns units) of the CPUs this process may run on, and their mask (spin-gate.h).
bool ProcessCpusIdleTime(uint64_t* idle_100ns, uint64_t* cpus);
// (tej) The CPU the calling thread runs on; the CPUs of its core (SMT siblings; 0: unknown) and of its L3 (0: unknown);
// a CPU list as a mask; the calling thread's affinity set to a mask (within the process's; false: not set).
uint32_t CurrentCpu();
uint64_t CoreMaskOfCpu(uint32_t cpu);
uint64_t L3MaskOfCpu(uint32_t cpu);
uint64_t CpuListToMask(const char* list);
bool     SetCurrentThreadMask(uint64_t mask);
// (nucleo) Each CPU's idle time in 100 ns units (CPUs 0..count-1; false: unknown); the process's affinity mask (0:
// unknown); the process's default CPU set as a mask (0: none = every CPU) and the calling thread's own CPU set (0: none,
// it follows the process's default). Linux: false / 0.
bool     CpuIdleTimes(uint64_t* idle_100ns, uint32_t count);
uint64_t ProcessAffinityCpuMask();
bool     SetProcessDefaultCpus(uint64_t mask);
bool     SetCurrentThreadCpus(uint64_t mask);
// (tej F1b) The CPUs of the highest efficiency class (hybrid Intel: the P-cores; others: all); 0: unknown.
uint64_t PerformanceCpuMask();
// While it lives, the calling thread at the normal priority if it was above it, then back (AsyncUpload's Help).
class NormalPriority {
public:
	NormalPriority();
	~NormalPriority();
	NormalPriority(const NormalPriority&)            = delete;
	NormalPriority& operator=(const NormalPriority&) = delete;

private:
	int  m_saved   = 0;
	bool m_changed = false;
};

// Total CPU seconds of the threads with this name (0 where the OS cannot enumerate them).
double NamedThreadsCpuSeconds(const char* name);
// The process's threads: (thread id, name; empty when it has none). Windows only (Linux: none).
std::vector<std::pair<uint32_t, std::string>> ProcessThreads();

// A read-only host file kept open for the process (opened once a path, never closed) and its size, for positional
// reads from any thread (ReadOpenFileAt). 0: it cannot be opened, or (Linux) none are kept: open it for each read.
uint64_t OpenKeptReadFile(const std::string& path, uint64_t* size);
// Up to `size` bytes at `offset` of a kept file; the bytes read (0 at the end or on an error).
uint32_t ReadOpenFileAt(uint64_t file, uint64_t offset, void* buffer, uint32_t size);
// (lectura-sin-cache, KYTY_LECTURA_SIN_CACHE=1) The smallest read call taken uncached (0: off), and ReadOpenFileAt
// through an uncached twin of the kept file (no copy in the Windows file cache). 0: not read (read it the cached way).
uint32_t UncachedReadMinBytes();
uint64_t AvailablePhysicalBytes(); // (apr-cache) RAM fisica libre; 0 si no se sabe
uint32_t ReadOpenFileAtUncached(uint64_t file, uint64_t offset, void* buffer, uint32_t size);
// A kept file read whole once, in the background (the first call for the path; Windows only): its later reads come from
// the system file cache.
void PrefetchKeptFile(const std::string& path);
// The game's file opens followed (Windows; once, KYTY_FILE_FOLLOW=0: not): `recording` lists the files OpenKeptReadFile
// opened in earlier sessions in the order first opened (one a line, relative to `root` where under it; this session's
// new ones appended). Each one the game opens, or first reads after it was opened here, has the 1024 recorded after it
// opened on threads of their own, ahead of the game's reads.
void FollowKeptFiles(const std::string& recording, const std::string& root);

// Stack bounds of the calling thread; false when unknown.
bool CurrentThreadStack(uint64_t* low, uint64_t* high);

// Each processor running a thread of the process serializes: their stores made visible, their later loads after
// the caller's stores (the slow side of an asymmetric lock, RenderMutex). False where the host has no such call.
bool FlushProcessWriteBuffers();

// The calling thread kept off the CPUs of a list (KYTY_RENDER_CPUS; null or empty: any CPU); with
// below-normal priority too: background work that must not hold up the game's threads.
void AvoidCpuList(const char* avoid_cpus);
// (ds-perf-1031) KYTY_RENDER_CPUS set to the larger L3's CPUs on a dual-CCD X3D (KYTY_VCACHE_PIN=0: off). Start-up.
void AutoVcacheRenderCpus();
void MakeBackgroundThread(const char* avoid_cpus);
// (spirv-disk2) The calling thread in background mode: lowest CPU priority and very low I/O and memory priority (Windows:
// THREAD_MODE_BACKGROUND_BEGIN; Linux: nice 19): a writer that must never hold up the game or its reads.
void MakeBackgroundIoThread();
// The calling thread above the normal priority of the game's threads (Windows: THREAD_PRIORITY_HIGHEST; Linux:
// unchanged): the render thread, which every frame waits for, is not time-sliced against them on its CPUs.
void MakeCriticalThread();
// (ds-pc-port47) Every logical CPU of the PC (all processor groups).
uint32_t AllCpus();
// KYTY_GAME_CPUS ("2,3,..."; unset: nothing): the process gets every CPU, its threads the game's CPUs by default (the
// process's default CPU sets), so that shader workers (MakeShaderWorkerThread) can use all of them. Start-up.
void ApplyGameCpus();
// (cpu-vieja) KYTY_SIM_CPU_VIEJA=1: EcoQoS and the duty cycle of the old CPU, and its [cpu-vieja] line. Off: nothing.
void StartCpuVieja();
// A shader worker (precompile, warmup, prefetch, pipeline compiles): below normal priority, on every CPU of the PC.
void MakeShaderWorkerThread();
// (cpu-pequena) Every shader worker so far (and those made later): on = lowest priority and kept off `avoid_mask` (the
// render thread's core); off = as MakeShaderWorkerThread left them. Their CPU time in ms (and how many still run).
void   BackgroundThreadsMode(bool on, uint64_t avoid_mask);
// (prefetch-juego) The calling shader worker at lowest priority and kept off `avoid_mask` (the render thread's core; 0:
// every CPU of the process). Windows; elsewhere nothing.
void ShaderWorkerOffCores(uint64_t avoid_mask);
double BackgroundThreadsCpuMs(int* count);
double CurrentThreadCpuMs();
double ProcessCpuMs();
// (ds-pc-port44) Another thread of the process (ThreadId) at normal priority (`normal`) or below it again: a background
// worker the render thread waits for (Windows; elsewhere nothing).
void SetThreadNormalPriority(uint32_t thread_id, bool normal);

// The refresh rate in Hz of the display a window is on (its HWND on Windows; 0 when unknown or elsewhere).
int DisplayRefreshHz(void* window);
// The HMONITOR of the display a window is on (its HWND on Windows; nullptr when unknown or elsewhere).
void* MonitorHandle(void* window);
// The height in pixels of the current mode of the display a window is on (nullptr: the primary display; its HWND on
// Windows; 0 when unknown or elsewhere): the monitor's native resolution as set, independent of DPI scaling.
uint32_t DisplayHeight(void* window);
// Its width, as DisplayHeight (the current mode's dmPelsWidth on Windows; 0 when unknown or elsewhere).
uint32_t DisplayWidth(void* window);
// Sleeps until the steady_clock time `deadline_ns` (its time_since_epoch in ns): a high-resolution waitable timer on
// Windows (sleep_until elsewhere) to about 0.5 ms before it, then a spin.
void SleepUntilPrecise(int64_t deadline_ns);
// Vertical blanks of that display, counted by a thread of their own that waits for each (Windows:
// D3DKMTWaitForVerticalBlankEvent on the window's display, again when the window moves to another one); a window
// passed again replaces the first. false where there are none.
bool StartDisplayVblanks(void* window);
// Waits up to `timeout_us` for a display vblank after the `seen`th one; `seen` then counts it. Several that came while
// the caller was away are taken one call each (four at most). false on a timeout or without StartDisplayVblanks.
bool WaitDisplayVblank(uint64_t& seen, uint32_t timeout_us);

// A temporary file for scratch data, deleted when it is closed or the process ends (Windows keeps it
// in memory while it can: FILE_ATTRIBUTE_TEMPORARY); 0 when none could be made. Writes and reads go
// to any offset, from any thread.
uint64_t OpenScratchFile();
bool     WriteScratchFile(uint64_t file, uint64_t offset, const void* data, size_t size);
bool     ReadScratchFile(uint64_t file, uint64_t offset, void* data, size_t size);
void     CloseScratchFile(uint64_t file);
// An existing file (a UTF-8 path) for ReadScratchFile and CloseScratchFile; 0 when it cannot be opened.
uint64_t OpenFileForReading(const char* path);
// A file (a UTF-8 path) made empty, whose writes reach the disk before they return (Windows: FILE_FLAG_WRITE_THROUGH;
// elsewhere O_DSYNC) and which others may read meanwhile (the black box: local/blackbox-run.h); 0 when it cannot be
// made. Written with WriteScratchFile, its buffers flushed with FlushWrittenFile, closed with CloseScratchFile.
uint64_t OpenWriteThroughFile(const char* path);
bool     FlushWrittenFile(uint64_t file);

// The system's commit charge and limit and the physical memory available, from one cheap call (Windows:
// GlobalMemoryStatusEx; Linux: MemAvailable only). Zeros where unknown.
struct SystemMemory {
	uint64_t commit       = 0;
	uint64_t commit_limit = 0;
	uint64_t available    = 0;
};
SystemMemory SystemMemoryStatus();

// The process's committed private memory and resident working set, and the machine's physical memory, in
// bytes (0 where the host cannot tell; KYTY_SIMULATE_RAM_MB=<n> reports n MiB of physical memory, for tests).
struct MemoryUse {
	uint64_t private_bytes = 0;
	uint64_t working_set   = 0;
};
MemoryUse ProcessMemory();
// The system's commit charge and commit limit (bytes; zeros when unknown): what a 16 GB PC runs out of.
struct CommitUse {
	uint64_t total = 0;
	uint64_t limit = 0;
};
CommitUse SystemCommit();
// KYTY_MEMORY_BREAKDOWN_SECONDS (default 60): a periodic "Private breakdown:" log line.
void StartMemoryBreakdown();
// Tagged commit (shown in the "Private breakdown:" line as "tagged:"): what the emulator's big allocation sites
// asked for and how much the process's private commit grew across each call (a delta of PrivateUsage, so other
// threads' allocations meanwhile are noise). Vulkan memory (vma.cpp wraps vkAllocateMemory/vkFreeMemory) by kind,
// C++ new of 1 MiB or more by caller. Only with KYTY_MEMORY_TAGS=1 (default off).
enum MemoryTag : int {
	MemoryTagVulkanDeviceLocal = 0, // device-local types (what NVIDIA's Windows driver may also charge to commit)
	MemoryTagVulkanHost,            // host-visible types without device-local (staging rings, readback)
	MemoryTagVulkanBallast,         // KYTY_SIMULATE_VRAM_MB's ballast
	MemoryTagLargeNew,              // C++ new >= 1 MiB (by caller in the line)
	MemoryTagCount
};
bool MemoryTagsEnabled();
// KYTY_LOWMEM_VRAM=1 (default off; the launcher's "Equipo de 16 GB RAM"): less video memory held, for PCs whose
// commit runs out: VMA blocks of 32 MiB, an upload ring of 256 MiB, the caches' budget at most 6 GB (the GPU's
// memory less 4 GB), a freed-image pool of at most 256 MiB.
bool LowMemVram();
// KYTY_SIMULATE_VRAM_MB's ballast (bytes): the breakdown line says that much of its commit is the test's.
void SetSimulationBallast(uint64_t bytes);
// The KYTY_SIMULATE_VRAM_MB ballast held (its driver commit shows in the private bytes: the test's, not the game's).
uint64_t SimulationBallast();
// (sim-ram2) KYTY_SIMULATE_RAM_MB's RAM ballast (bytes, committed and locked in this process): ProcessMemory leaves it
// out of the private bytes and the working set (it is the test's, not the game's).
void SetRamBallast(uint64_t bytes);
// (sim-ram3) The ballast's bytes, and its 256 MiB blocks (allocation bases) for the walks of the process's memory that
// list allocations ([ram-emu], [ram-commit]): they leave them out.
uint64_t RamBallastBytes();
void     RegisterRamBallastBlock(uint64_t base);
void     UnregisterRamBallastBlock(uint64_t base); // (sim-ram5: the ballast follows the simulated PC, blocks freed)
bool     IsRamBallast(uint64_t allocation_base);
// (sim-ram5/6) KYTY_SIMULATE_RAM_MB as a real N GB PC: the game's working set under a hard maximum (sim-ram6: that PC's
// whole RAM; the fixed ballast, ram-guard.cpp HoldRamBallast, makes the rest of the simulation). Every working set call of the emulator
// goes through SetWorkingSetLimits (sizes in the game's terms, without the ballast; flags QUOTA_LIMITS_*): with the
// simulation off it is SetProcessWorkingSetSizeEx as it was; on, the hard maximum stays (cap + ballast), the ballast is
// added to the minimum and a hard minimum that PC's Windows could not give is refused (more than its RAM less 4 GiB).
// The cap grows to the hard minimum in force + 256 MiB (Windows keeps that much of the game in RAM there too).
bool     SetWorkingSetLimits(uint64_t minimum, uint64_t maximum, uint32_t flags);
void     SimRamInstall(uint64_t sim_total, uint64_t base_cap); // (once, before anything else sets the working set)
uint64_t SimRamCap();     // the game's hard working set maximum now (bytes; 0: simulation off)
uint64_t SimRamHardMin(); // the hard minimum in force (bytes; 0 none)
bool     SimRamReapply(); // the limits again with the ballast as it is now (the ballast's controller)
void MemoryTagAdd(int tag, int64_t requested, int64_t committed);
uint64_t  PhysicalMemory();
// KYTY_TRIM_RAM_SECONDS=<n>: every n seconds the process's working set is emptied (Windows: the pages go to the
// standby list or the page file and come back on use), so the RAM in use is what the game touches in n seconds.
// Started once; nothing where unset, 0 or on other systems.
void      StartWorkingSetTrim();
// KYTY_RESIDENT_MB=<n>: the process keeps at least n MiB in RAM (a hard working set minimum): Windows does not page the
// game's memory out below it (bug check 0x1A/0x41202 needs guest pages paged while their protections change). Once.
void      KeepResident();
// How the trim runs its system call: set by the guest memory (kernel/memory.cpp) so that no mapping, unmapping or
// protection change of the guest's views runs meanwhile (Windows' memory manager bug-checked, 0x1A, PCs that trim).
void      SetTrimRunner(void (*runner)(void (*call)()));
// `call` through the trim runner: no guest map, unmap or protection change runs meanwhile (paging pages while their
// protection changes is the bug check 0x1A reproducer). Without a runner, `call` directly.
void      RunTrimQuiet(void (*call)());
// The RAM budget (ram-guard.h, KYTY_RAM_BUDGET_MB): the working set trimmed down to target_bytes now (a hard maximum set
// and made soft again in one call through the trim runner: pages leave only while no guest map, unmap or protection
// change runs; they go to the standby list / page file and fault back in on use), keeping a hard minimum of min_bytes
// (0: none). False where refused, min_bytes >= target_bytes, or on other systems.
bool      TrimWorkingSetTo(uint64_t target_bytes, uint64_t min_bytes);
// (ram-carga) KYTY_RESIDENT_TRAS_CARGA_MB: KYTY_RESIDENT_MB's hard minimum lowered (and the working set trimmed once) when the
// 3D view and the map have held 30 s; the full minimum again at a new map or loading screen. Once a second (black box).
void      ResidentSettle(uint64_t scene_generation, uint32_t frame_kind, int64_t frame_seconds);
// The physical memory the system can still give without paging (free and standby; Linux: MemAvailable). 0: unknown.
uint64_t AvailablePhysicalMemory();
// Diagnostics: the process's address space in [begin, end) to stdout, labelled: each allocation of 16 MiB and more (its
// base, size, state and type), the smaller ones counted, and the free gaps of 1 GiB and more. Windows only.
void LogAddressSpace(const char* label, uint64_t begin, uint64_t end);
// Diagnostics: the busy blocks of every heap of the process by size ("size<TAB>count<TAB>bytes" lines to `path`, the
// heaps locked while walked: a pause of a second or so), by size and first qword (<path>.sig.tsv: SPIR-V, a vtable as
// module+offset, zero, data) and the committed private allocations (<path>.vm.tsv, the heaps' marked); false where
// the host cannot list them.
bool WriteHeapHistogram(const char* path);
// Diagnostics: the stacks of live heap blocks of the given sizes ("2848,5151,16-256"): StartAllocTrace hooks the process
// heap calls of every loaded module (their imports of RtlAllocateHeap/RtlFreeHeap/RtlReAllocateHeap) and records each
// such block from then on; WriteAllocTrace writes the live ones by stack ("count<TAB>bytes<TAB>size<TAB>frames" lines,
// a frame as module+offset). false where there is no such hook.
bool StartAllocTrace(const char* sizes);
bool WriteAllocTrace(const char* path);

// Windows' own figures for this process's video memory on the GPU with this LUID (Vulkan's deviceLUID, 8 bytes): in
// use (what Task Manager shows as its dedicated GPU memory) and the budget Windows gives the process (DXGI). NVIDIA's
// Vulkan heap usage counts what its system memory type holds as well. false where there are none (other systems).
bool OpenVideoMemoryAdapter(const uint8_t* luid);
bool QueryVideoMemory(uint64_t* usage, uint64_t* budget);
// The process's system memory the GPU uses (Task Manager's shared GPU memory).
bool QuerySharedGpuMemory(uint64_t* usage);
// (VRAM-REAL) Dedicated video memory in use on that GPU by every process (Task Manager's performance tab), refreshed
// every 2 s by its own thread, and of it what the other processes hold (all less this process's DXGI usage); false
// until the first reading or where there is none.
bool QueryAdapterDedicatedUsage(uint64_t* all, uint64_t* others);

// The file's Authenticode signature is valid (no network: revocation not checked) and its signer is NVIDIA
// Corporation: NVIDIA's DLLs the emulator loads (Streamline for frame generation, DLSS). false elsewhere.
bool IsNvidiaSigned(const std::wstring& path);

#if defined(_WIN32)
// With its output in files (run-windows.ps1's logs), the console window a launcher gave the process
// stays empty, and closing it would end the game: the process leaves it (it closes).
void ReleaseRedirectedConsole();

// Standard output written to a file: through a pipe a background thread empties into the file (a write to the
// redirected log blocked the writer ~6 ms in WriteFile: the GPU thread's per-slow-frame flush took 9% of its time,
// 10-06). DrainStdout, at the process's end, sends standard output to NUL and waits until what was written before
// reached the file.
void AsyncStdout();
void DrainStdout();
#endif

// Collects the unwind tables of the loaded images for SampleThread (call before sampling). Linux: nothing to
// collect; SampleThread falls back to the frame-pointer chain.
void PrepareSampling();

// Suspends the thread (a CurrentThreadHandle) and records pc and its callers (unwound with
// the tables of PrepareSampling, else the word at rsp and the frame-pointer chain) within its
// stack [stack_low, stack_high) into out[0..words). stack_high 0: the stack is unknown (a guest
// thread), the walk stays inside the committed region that holds rsp. Linux: no cross-thread sampler (false).
bool SampleThread(uint64_t handle, uint64_t stack_low, uint64_t stack_high, uint64_t* out, size_t words);
// A handle to another thread of this process for SampleThread and PinThreadHandleToCpuList (0 if
// it cannot be opened), and its release. Linux: ProcessThreads is empty, so it is never needed (0).
uint64_t OpenThreadForSampling(uint32_t thread_id);
void     CloseThreadForSampling(uint64_t handle);

#if defined(_WIN32)
// Base address and path of the module that contains the address.
bool ModuleOf(const void* address, uint64_t* base, char* path, size_t path_size);
#endif

// How many of the `size` bytes at `address` can be read (0: not committed or not readable). Windows; elsewhere `size`.
size_t ReadableBytes(const void* address, size_t size) noexcept;
// (Copiado de DevList1454/KytyPS5 weave-base, GPL-2) Núcleos de la clase de rendimiento, sus CPUs lógicas y todas las CPUs permitidas.
void CoreCounts(uint32_t& performance_cores, uint32_t& performance_logical, uint32_t& logical);
void ReleaseRenderCore();
} // namespace LocalPlatform
