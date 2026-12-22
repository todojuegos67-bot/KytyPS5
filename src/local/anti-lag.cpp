#include "local/anti-lag.h"

#include "local/ajuste-vivo.h" // (menu-22: los KYTY_* que el menu cambia en vivo)
#include "local/frame-gen.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace Libs::Graphics::AntiLag {

namespace {

PFN_vkAntiLagUpdateAMD g_update = nullptr;
vk::Device             g_device = nullptr;
bool                   g_feature = false;           // the GPU offers the feature: ChainFeature enabled it
std::atomic<uint64_t>  g_flips {0};                 // guest flips (Flip)
std::atomic<uint64_t>  g_marked_flips {~uint64_t {0}}; // the flips counted at the last input mark
std::atomic<uint64_t>  g_input_frame {0};           // the frame of the last input mark
std::atomic<uint64_t>  g_presented {0};             // the newest frame whose present was marked

// (menu-22) AMD Anti-Lag se pide al dispositivo al arrancar; que marque o no lo dicen los ajustes de ahora: nunca con frame
// generation (issue #252), que el menu enciende y apaga con el juego en marcha.
bool AmdQuerido() {
	static AjusteVivo::Cache<bool> querido;
	return AjusteVivo::Leer(querido, []() -> bool {
		const char* low_latency = AjusteVivo::Env("KYTY_LOW_LATENCY");
		const char* anti_lag    = AjusteVivo::Env("KYTY_ANTI_LAG");
		const char* framegen    = AjusteVivo::Env("KYTY_FRAMEGEN");
		return low_latency != nullptr && std::atoi(low_latency) != 0 && anti_lag != nullptr && std::atoi(anti_lag) != 0 &&
		       (framegen == nullptr || std::atoi(framegen) == 0);
	});
}
bool AmdActivo() {
	return g_update != nullptr && AmdQuerido();
}

void Update(VkAntiLagStageAMD stage, uint64_t frame) {
	// KYTY_ANTI_LAG_STAGES=input|present|none (a diagnostic): only those marks reach the driver.
	static const int stages = [] {
		const char* value = std::getenv("KYTY_ANTI_LAG_STAGES");
		if (value == nullptr) return 3;
		return (std::strstr(value, "input") != nullptr ? 1 : 0) | (std::strstr(value, "present") != nullptr ? 2 : 0);
	}();
	if ((stages & (stage == VK_ANTI_LAG_STAGE_INPUT_AMD ? 1 : 2)) == 0) return;
	VkAntiLagPresentationInfoAMD presentation {};
	presentation.sType      = VK_STRUCTURE_TYPE_ANTI_LAG_PRESENTATION_INFO_AMD;
	presentation.stage      = stage;
	presentation.frameIndex = frame;
	VkAntiLagDataAMD data {};
	data.sType             = VK_STRUCTURE_TYPE_ANTI_LAG_DATA_AMD;
	data.mode              = VK_ANTI_LAG_MODE_ON_AMD;
	data.maxFPS            = 0;
	data.pPresentationInfo = &presentation;
	g_update(static_cast<VkDevice>(g_device), &data);
}

// KYTY_ANTI_LAG_INPUT=pad: the input mark at the guest's pad read (a guest thread, beside the submissions); default
// "flip": at the guest flip on the GPU thread, before it records the next frame.
bool MarkAtPad() {
	static const bool pad = [] {
		const char* value = std::getenv("KYTY_ANTI_LAG_INPUT");
		return value != nullptr && std::strcmp(value, "pad") == 0;
	}();
	return pad;
}

// (Traído de todojuegos67-bot/kytyps5, GPL-2: our Anti-Lag normal / ultra.) KYTY_LOWLAT=1 (the launcher's "Anti-Lag" /
// "Anti-Lag Ultra", any GPU, nothing on the swapchain or the driver): at the game's controller read, its thread waits
// (at most 50 ms) until no more than KYTY_LOWLAT_QUEUE (2 normal, 1 ultra) of its frames are flipped and not yet
// presented, so the input of a frame is read as late as the queue allows. Off while AMD Anti-Lag 2 runs.
int OwnQueue() {
	static AjusteVivo::Cache<int> queue;
	return AjusteVivo::Leer(queue, []() -> int {
		const char* value = AjusteVivo::Env("KYTY_LOWLAT_QUEUE");
		return value != nullptr && std::atoi(value) == 1 ? 1 : 2;
	});
}
bool OwnOn() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* value = AjusteVivo::Env("KYTY_LOWLAT");
		const bool  set   = value != nullptr && std::atoi(value) != 0;
		if (set) {
			std::printf("[anti-lag] el nuestro: %s (como mucho %d fotogramas en cola; espera en la lectura del mando)\n",
			            OwnQueue() == 1 ? "Ultra" : "Normal", OwnQueue());
			std::fflush(stdout);
		}
		return set;
	});
}
std::atomic<uint64_t>   g_own_flipped {0};   // own frame index of the last flip
std::atomic<uint64_t>   g_own_presented {0}; // newest own frame presented
std::mutex              g_own_mutex;
std::condition_variable g_own_cv;
std::atomic<uint64_t>   g_own_waits {0}, g_own_waited_us {0};

// ---- (Traído de todojuegos67-bot/kytyps5, GPL-2) pad late / flip queue limit / latency ----
double PadLateMs() {
	static AjusteVivo::Cache<double> ms;
	return AjusteVivo::Leer(ms, []() -> double {
		const char*  v = AjusteVivo::Env("KYTY_PAD_LATE_MS");
		const double r = v != nullptr ? std::atof(v) : 0.0;
		const double c = r > 0.0 ? std::clamp(r, 10.0, 80.0) : 0.0;
		if (c > 0.0) {
			std::printf("Pad late: the controller read waits until %.1f ms before its frame's flip slot (KYTY_PAD_LATE_MS; "
			            "under a 20-45 ms flip limit only)\n", c);
			std::fflush(stdout);
		}
		return c;
	});
}
// (modo-60) The shortest flip limit the pad-late read is placed under: 20 ms (30 / 40 / 45 real fps), 15 ms with
// KYTY_MODO60=1 (the launcher's 60 FPS clasico: its 16.67 ms limit). Without KYTY_MODO60 nothing changes.
double PadLateMinCap() {
	static AjusteVivo::Cache<double> min_cap;
	return AjusteVivo::Leer(min_cap, []() -> double {
		const char* v = AjusteVivo::Env("KYTY_MODO60");
		return v != nullptr && v[0] == '1' ? 15.0 : 20.0;
	});
}
bool QueueLimitOn() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* off = AjusteVivo::Env("KYTY_LOWLAT_PACE_BEFORE_INPUT");
		const char* q   = AjusteVivo::Env("KYTY_FLIP_QUEUE_LIMIT");
		const bool  r   = !(off != nullptr && off[0] == '0') && q != nullptr && q[0] == '1';
		std::printf("Flip queue limit: %s (the controller read waits until no older flip is queued under a flip limit; "
		            "KYTY_FLIP_QUEUE_LIMIT=1 on, KYTY_LOWLAT_PACE_BEFORE_INPUT=0 off)\n", r ? "on" : "off");
		std::fflush(stdout);
		return r;
	});
}
std::mutex                            g_pace_mutex;
std::condition_variable               g_pace_cv;
double                                g_pace_cap     = 0.0; // ms
int                                   g_pace_pending = 0;
std::chrono::steady_clock::time_point g_pace_release {};
struct PadLateStats {
	std::chrono::steady_clock::time_point start {};
	uint32_t reads = 0, slept = 0, late = 0, idle = 0;
	double   slept_ms = 0.0;
} g_padlate;
// (fork-weave-souls, nuestro port PadLateStep) The game's frames by number: flips reserved (the game's submits) and
// released, under g_pace_mutex. The read of frame `reserved + 1` (the first read after the game's last submit; the game
// reads the pad twice a frame) is placed against its own slot: last release + cap x (index - released).
uint64_t g_pad_reserved = 0, g_pad_released = 0, g_pad_read_for = 0;
uint32_t g_pad_take_n   = 0; // ([modo-fijo]) sleeps since TakePadLateSleeps
double   g_pad_take_ms  = 0.0;

std::atomic<int64_t>  g_lat_input_ns {0}; // the first controller read since the last flip
constexpr uint64_t    kLatRing = 64;
std::atomic<uint64_t> g_lat_index[kLatRing];
std::atomic<int64_t>  g_lat_ns[kLatRing];
std::atomic<uint64_t> g_lat_flips {0};
std::mutex            g_lat_mutex;
std::vector<double>   g_lat_ms;
int64_t               g_lat_start = 0;
int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void PaceInput() {
	const bool pad = PadLateMs() > 0.0, queue = QueueLimitOn();
	if (!pad && !queue) return;
	using namespace std::chrono;
	std::unique_lock lock(g_pace_mutex);
	const double cap = g_pace_cap;
	if (cap <= 0.0) return;
	if (queue && g_pace_pending > 0 && cap >= 4.0 && cap <= 70.0) {
		g_pace_cv.wait_for(lock, microseconds(static_cast<int64_t>((cap * 2.0 + 10.0) * 1000.0)), [] { return g_pace_pending <= 0; });
	}
	if (!pad) return;
	auto&      st  = g_padlate;
	const auto now = steady_clock::now();
	if (st.start == steady_clock::time_point {}) st.start = now;
	// (fork-weave-souls) Once per game frame: its first read after its last submit (as our port's OnInput); a second
	// read of the same frame is never held (it slept up to a whole cap and the frame missed its slot: 44 ms gaps).
	const bool     first = g_pad_read_for != g_pad_reserved;
	const uint64_t index = g_pad_reserved + 1;
	const uint64_t ahead = index > g_pad_released ? index - g_pad_released : 0;
	if (first) g_pad_read_for = g_pad_reserved;
	if (first) st.reads++;
	if (!first) {
	} else if (cap < PadLateMinCap() || cap > 45.0 || g_pace_release == steady_clock::time_point {} || now - g_pace_release > milliseconds(200) ||
	           ahead < 1 || ahead > 3) {
		st.idle++;
	} else {
		const auto slot  = g_pace_release + duration_cast<steady_clock::duration>(duration<double, std::milli>(cap * static_cast<double>(ahead)));
		const auto until = slot - duration_cast<steady_clock::duration>(duration<double, std::milli>(PadLateMs()));
		if (until <= now) {
			st.late++;
		} else {
			lock.unlock();
			const auto end = std::min(until, now + duration_cast<steady_clock::duration>(duration<double, std::milli>(cap)));
			if (end - now > microseconds(1500)) std::this_thread::sleep_until(end - microseconds(1000));
			while (steady_clock::now() < end) std::this_thread::yield();
			const double ms = duration<double, std::milli>(steady_clock::now() - now).count();
			lock.lock();
			st.slept++;
			st.slept_ms += ms;
			g_pad_take_n++;
			g_pad_take_ms += ms;
		}
	}
	if (steady_clock::now() - st.start >= seconds(5)) {
		std::printf("[padlate] 5 s: L %.1f ms, cap %.1f: %u reads (%u slept, mean %.1f ms; %u already past L; %u not under a "
		            "20-45 ms limit)\n", PadLateMs(), cap, st.reads, st.slept, st.slept ? st.slept_ms / st.slept : 0.0, st.late, st.idle);
		std::fflush(stdout);
		st = PadLateStats {};
	}
}

// ---- (Traído de todojuegos67-bot/kytyps5, GPL-2) NVIDIA Reflex propio (KYTY_REFLEX) ----
int ReflexLevel() { // 0 off, 1 on, 2 boost
	static AjusteVivo::Cache<int> level;
	return AjusteVivo::Leer(level, []() -> int {
		const char* v = AjusteVivo::Env("KYTY_REFLEX");
		if (v == nullptr) return 0;
		if (std::strcmp(v, "boost") == 0 || std::strcmp(v, "2") == 0) return 2;
		if (std::strcmp(v, "on") == 0 || std::strcmp(v, "1") == 0) return 1;
		return 0;
	});
}
void ReflexLog(const char* text) {
	std::printf("[reflex] %s\n", text);
	std::fflush(stdout);
}
bool                        g_rx_ext    = false; // both extensions added to the device
std::atomic<bool>           g_rx_active {false};
VkDevice                    g_rx_device = VK_NULL_HANDLE;
PFN_vkSetLatencySleepModeNV g_rx_sleep_mode = nullptr;
PFN_vkLatencySleepNV        g_rx_sleep      = nullptr;
PFN_vkSetLatencyMarkerNV    g_rx_marker     = nullptr;
PFN_vkWaitSemaphores        g_rx_wait       = nullptr;
PFN_vkDestroySemaphore      g_rx_destroy_semaphore = nullptr;
std::mutex                  g_rx_mutex;
VkSwapchainKHR              g_rx_swapchain       = VK_NULL_HANDLE;
bool                        g_rx_fsr_real        = false; // g_rx_swapchain is FSR's real one: its DLL marks the presents
VkSemaphore                 g_rx_semaphore       = VK_NULL_HANDLE;
uint64_t                    g_rx_semaphore_value = 0;
uint64_t                    g_rx_last_id         = 0; // the last present id on g_rx_swapchain
VkSwapchainLatencyCreateInfoNV g_rx_create {};
std::atomic<uint64_t>       g_rx_flips {0};        // guest flips numbered (the frame index)
std::atomic<uint64_t>       g_rx_input_frame {0};  // the frame whose input was marked
std::atomic<uint64_t>       g_rx_frames {0}, g_rx_sleeps {0}, g_rx_slept_us {0};

using RealSwapchainFn = VkSwapchainKHR (*)(VkSwapchainKHR);
RealSwapchainFn FsrRealSwapchain() {
#if defined(_WIN32)
	HMODULE module = GetModuleHandleA("amd_fidelityfx_vk.dll");
	if (module == nullptr) return nullptr;
	return reinterpret_cast<RealSwapchainFn>(reinterpret_cast<void*>(GetProcAddress(module, "kytyFfxGetRealSwapchainVK")));
#else
	return nullptr;
#endif
}

// Streamline doing DLSS-G or DLSS: its Reflex rules.
bool StreamlineOwnsReflex() {
	return (FrameGen::Requested() && !FrameGen::UsesFsr()) || FrameGen::UpscalerKind() == 1;
}

void ReflexMarker(VkLatencyMarkerNV marker, uint64_t frame) {
	std::lock_guard lock(g_rx_mutex);
	if (g_rx_swapchain == VK_NULL_HANDLE || frame == 0) return;
	VkSetLatencyMarkerInfoNV info {};
	info.sType     = VK_STRUCTURE_TYPE_SET_LATENCY_MARKER_INFO_NV;
	info.presentID = frame;
	info.marker    = marker;
	g_rx_marker(g_rx_device, g_rx_swapchain, &info);
}

// The game's controller read: the first after a flip starts the next frame (sleep, SIMULATION_START, INPUT_SAMPLE).
void ReflexInput() {
	const uint64_t frame  = g_rx_flips.load(std::memory_order_acquire) + 1;
	uint64_t       marked = g_rx_input_frame.load(std::memory_order_relaxed);
	if (marked >= frame || !g_rx_input_frame.compare_exchange_strong(marked, frame, std::memory_order_acq_rel)) return;
	uint64_t value = 0;
	{
		std::lock_guard lock(g_rx_mutex);
		if (g_rx_swapchain != VK_NULL_HANDLE) {
			VkLatencySleepInfoNV info {};
			info.sType           = VK_STRUCTURE_TYPE_LATENCY_SLEEP_INFO_NV;
			info.signalSemaphore = g_rx_semaphore;
			info.value           = g_rx_semaphore_value + 1;
			if (g_rx_sleep(g_rx_device, g_rx_swapchain, &info) == VK_SUCCESS) value = ++g_rx_semaphore_value;
		}
	}
	if (value != 0) { // (without the lock: the driver signals when the frame should start; at most 50 ms)
		const auto          start = std::chrono::steady_clock::now();
		VkSemaphoreWaitInfo wait {};
		wait.sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
		wait.semaphoreCount = 1;
		wait.pSemaphores    = &g_rx_semaphore;
		wait.pValues        = &value;
		(void)g_rx_wait(g_rx_device, &wait, 50'000'000);
		const auto us = static_cast<uint64_t>(
		    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
		if (us > 100) g_rx_sleeps.fetch_add(1, std::memory_order_relaxed);
		g_rx_slept_us.fetch_add(us, std::memory_order_relaxed);
	}
	ReflexMarker(VK_LATENCY_MARKER_SIMULATION_START_NV, frame);
	ReflexMarker(VK_LATENCY_MARKER_INPUT_SAMPLE_NV, frame);
}

// The guest flip: the game's CPU frame ends; the emulator's translation and submission of it follow.
uint64_t ReflexFlip() {
	const uint64_t frame = g_rx_flips.fetch_add(1, std::memory_order_acq_rel) + 1;
	ReflexMarker(VK_LATENCY_MARKER_SIMULATION_END_NV, frame);
	ReflexMarker(VK_LATENCY_MARKER_RENDERSUBMIT_START_NV, frame);
	return frame;
}

void ReflexPresent(uint64_t frame) {
	if (frame == 0) return;
	ReflexMarker(VK_LATENCY_MARKER_RENDERSUBMIT_END_NV, frame);
	bool fsr = false;
	{
		std::lock_guard lock(g_rx_mutex);
		fsr = g_rx_fsr_real;
	}
	if (!fsr) ReflexMarker(VK_LATENCY_MARKER_PRESENT_START_NV, frame);
}

} // namespace

bool Requested() {
	static const bool requested = [] {
		const char* low_latency = std::getenv("KYTY_LOW_LATENCY");
		const char* anti_lag    = std::getenv("KYTY_ANTI_LAG");
		const char* framegen    = std::getenv("KYTY_FRAMEGEN");
		const bool  wanted      = low_latency != nullptr && std::atoi(low_latency) != 0 && anti_lag != nullptr && std::atoi(anti_lag) != 0;
		// Not with frame generation (FSR 3's, on an AMD GPU): its swapchain paces the presents itself, and with Anti-Lag's
		// waits on top an RX 6650 XT's menus held the game ~100 ms a frame, 1% lows of 5-6 fps (issue #252).
		if (wanted && framegen != nullptr && std::atoi(framegen) != 0) {
			std::printf("Low latency: AMD Anti-Lag off with frame generation (FSR 3 paces the frames itself; issue #252)\n");
			std::fflush(stdout);
			return AjusteVivo::Vivo(); // (menu-22: la extension si, por si el menu apaga la FG; AmdActivo dice si marca)
		}
		return wanted;
	}();
	return requested;
}

void BeforeInstance() {
#if !defined(_WIN32)
	if (Requested()) setenv("ENABLE_LAYER_MESA_ANTI_LAG", "1", 0);
#endif
}

void AddDeviceExtension(const std::vector<vk::ExtensionProperties>& available, std::vector<const char*>& extensions) {
	if (!Requested()) return;
	const auto has = [](const char* name) {
		return [name](const vk::ExtensionProperties& item) { return std::strcmp(item.extensionName.data(), name) == 0; };
	};
	if (std::none_of(available.begin(), available.end(), has(VK_AMD_ANTI_LAG_EXTENSION_NAME))) {
		std::printf("Low latency: no %s on this GPU or driver (Mesa: VK_LAYER_MESA_anti_lag); the one-frame flip queue only\n",
		            VK_AMD_ANTI_LAG_EXTENSION_NAME);
		std::fflush(stdout);
		return;
	}
	if (std::none_of(extensions.begin(), extensions.end(),
	                 [](const char* name) { return std::strcmp(name, VK_AMD_ANTI_LAG_EXTENSION_NAME) == 0; }))
		extensions.push_back(VK_AMD_ANTI_LAG_EXTENSION_NAME);
}

void ChainFeature(vk::PhysicalDevice physical_device, const std::vector<const char*>& extensions,
                  vk::DeviceCreateInfo& create_info, VkPhysicalDeviceAntiLagFeaturesAMD& storage) {
	if (std::none_of(extensions.begin(), extensions.end(),
	                 [](const char* name) { return std::strcmp(name, VK_AMD_ANTI_LAG_EXTENSION_NAME) == 0; }))
		return;
	VkPhysicalDeviceAntiLagFeaturesAMD supported {};
	supported.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ANTI_LAG_FEATURES_AMD;
	VkPhysicalDeviceFeatures2 features {};
	features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	features.pNext = &supported;
	VULKAN_HPP_DEFAULT_DISPATCHER.vkGetPhysicalDeviceFeatures2(static_cast<VkPhysicalDevice>(physical_device), &features);
	if (supported.antiLag == VK_FALSE) return;
	storage         = {};
	storage.sType   = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ANTI_LAG_FEATURES_AMD;
	storage.antiLag = VK_TRUE;
	storage.pNext   = const_cast<void*>(create_info.pNext);
	create_info.pNext = &storage;
	g_feature         = true;
}

static void ReflexOnDevice(vk::Device device) {
	if (!g_rx_ext || device == nullptr) return;
	const auto dev       = static_cast<VkDevice>(device);
	const auto get       = VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr;
	g_rx_sleep_mode      = reinterpret_cast<PFN_vkSetLatencySleepModeNV>(get(dev, "vkSetLatencySleepModeNV"));
	g_rx_sleep           = reinterpret_cast<PFN_vkLatencySleepNV>(get(dev, "vkLatencySleepNV"));
	g_rx_marker          = reinterpret_cast<PFN_vkSetLatencyMarkerNV>(get(dev, "vkSetLatencyMarkerNV"));
	g_rx_wait            = reinterpret_cast<PFN_vkWaitSemaphores>(get(dev, "vkWaitSemaphores"));
	g_rx_destroy_semaphore = reinterpret_cast<PFN_vkDestroySemaphore>(get(dev, "vkDestroySemaphore"));
	auto create_semaphore  = reinterpret_cast<PFN_vkCreateSemaphore>(get(dev, "vkCreateSemaphore"));
	if (g_rx_sleep_mode == nullptr || g_rx_sleep == nullptr || g_rx_marker == nullptr || g_rx_wait == nullptr ||
	    create_semaphore == nullptr) {
		ReflexLog("apagado: el driver no da las funciones de VK_NV_low_latency2");
		return;
	}
	VkSemaphoreTypeCreateInfo type {};
	type.sType         = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
	type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
	VkSemaphoreCreateInfo info {};
	info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	info.pNext = &type;
	if (create_semaphore(dev, &info, nullptr, &g_rx_semaphore) != VK_SUCCESS) {
		g_rx_semaphore = VK_NULL_HANDLE;
		ReflexLog("apagado: no se pudo crear su semaforo");
		return;
	}
	g_rx_device = dev;
	g_rx_active.store(true, std::memory_order_release);
	std::printf("[reflex] NVIDIA Reflex propio: %s (VK_NV_low_latency2 + VK_KHR_present_id; sin limite de fps; se activa con el "
	            "swapchain)\n", ReflexLevel() == 2 ? "Boost" : "On");
	std::fflush(stdout);
}

void OnDevice(vk::Device device) {
	ReflexOnDevice(device);
	if (!g_feature || device == nullptr) return;
	g_update = reinterpret_cast<PFN_vkAntiLagUpdateAMD>(
	    VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr(static_cast<VkDevice>(device), "vkAntiLagUpdateAMD"));
	g_device = device;
	std::printf("Low latency: AMD Anti-Lag %s\n", g_update != nullptr ? "on (VK_AMD_anti_lag)" : "not available");
	std::fflush(stdout);
}

bool Enabled() {
	return g_update != nullptr;
}

void Input() {
	PaceInput(); // (KYTY_PAD_LATE_MS / KYTY_FLIP_QUEUE_LIMIT: before the sample)
	if (ReflexActive()) ReflexInput(); // (KYTY_REFLEX: the driver's sleep, then the frame's first marks)
	if (LatencyOn()) {
		int64_t zero = 0;
		g_lat_input_ns.compare_exchange_strong(zero, NowNs(), std::memory_order_relaxed);
	}
	if (ReflexActive()) return; // (one pacer: Reflex in place of ours)
	if (!AmdActivo() && OwnOn()) {
		const uint64_t limit = static_cast<uint64_t>(OwnQueue());
		const auto     ahead = [limit] {
			return g_own_flipped.load(std::memory_order_acquire) > g_own_presented.load(std::memory_order_acquire) + limit;
		};
		if (ahead()) {
			const auto start = std::chrono::steady_clock::now();
			{
				std::unique_lock lock(g_own_mutex);
				g_own_cv.wait_for(lock, std::chrono::milliseconds(50), [&] { return !ahead(); });
			}
			const auto us    = static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
			const auto n     = g_own_waits.fetch_add(1, std::memory_order_relaxed) + 1;
			const auto total = g_own_waited_us.fetch_add(us, std::memory_order_relaxed) + us;
			if (n % 600 == 0) {
				std::printf("[anti-lag] esperas en el mando: %llu, %.2f s en total\n", static_cast<unsigned long long>(n),
				            static_cast<double>(total) / 1e6);
				std::fflush(stdout);
			}
		}
		return;
	}
	if (!AmdActivo() || !MarkAtPad()) return;
	// (The first read after a flip: Demon's Souls reads the pad once a tick, other games may read it more often.)
	const auto flips = g_flips.load(std::memory_order_acquire);
	auto       marked = g_marked_flips.load(std::memory_order_relaxed);
	if (marked == flips || !g_marked_flips.compare_exchange_strong(marked, flips, std::memory_order_acq_rel)) return;
	Update(VK_ANTI_LAG_STAGE_INPUT_AMD, g_input_frame.fetch_add(1, std::memory_order_acq_rel) + 1);
}

static uint64_t FlipMarked() {
	if (!AmdActivo()) return OwnOn() ? g_own_flipped.fetch_add(1, std::memory_order_acq_rel) + 1 : 0;
	if (!MarkAtPad()) {
		// The flip's frame is presented next; the input of the frame after it starts here.
		const auto frame = g_input_frame.fetch_add(1, std::memory_order_acq_rel) + 1;
		Update(VK_ANTI_LAG_STAGE_INPUT_AMD, frame + 1);
		return frame;
	}
	g_flips.fetch_add(1, std::memory_order_acq_rel);
	return g_input_frame.load(std::memory_order_acquire);
}

// (menu-22) Cada modo (AMD, Reflex, el nuestro) numera los fotogramas con su contador. Al cambiar de modo en vivo todos
// saltan juntos por encima del mayor: un fotograma en camino con el numero de otro modo no adelanta al nuevo (sin esto el
// nuestro dejaba de esperar hasta alcanzarlo) y su presentacion se ignora por vieja.
static void AlCambiarAjustes() {
	static uint64_t vista = 0; // (Kyty.Gpu: Flip)
	if (!AjusteVivo::Cambio(vista)) return;
	static bool amd = true;
	if (g_update != nullptr && amd && !AmdActivo()) {
		VkAntiLagDataAMD data {};
		data.sType = VK_STRUCTURE_TYPE_ANTI_LAG_DATA_AMD;
		data.mode  = VK_ANTI_LAG_MODE_OFF_AMD;
		g_update(static_cast<VkDevice>(g_device), &data);
	}
	amd = AmdActivo();
	uint64_t mayor = 0;
	for (const auto* contador: {&g_own_flipped, &g_own_presented, &g_input_frame, &g_presented, &g_rx_flips, &g_lat_flips})
		mayor = std::max(mayor, contador->load(std::memory_order_acquire));
	for (auto* contador: {&g_own_presented, &g_own_flipped, &g_presented, &g_input_frame, &g_rx_flips, &g_lat_flips})
		contador->store(mayor + 1, std::memory_order_release);
	{
		std::lock_guard lock(g_own_mutex);
	}
	g_own_cv.notify_all();
}

uint64_t Flip() {
	AlCambiarAjustes();
	uint64_t f = ReflexActive() ? ReflexFlip() : FlipMarked();
	if (LatencyOn()) { // (KYTY_LATENCY: the frame this flip shows numbered; its first controller read kept by that number)
		if (f == 0) f = g_lat_flips.fetch_add(1, std::memory_order_acq_rel) + 1;
		const int64_t in = g_lat_input_ns.exchange(0, std::memory_order_relaxed);
		g_lat_ns[f % kLatRing].store(in, std::memory_order_relaxed);
		g_lat_index[f % kLatRing].store(f, std::memory_order_release);
	}
	return f;
}

VkResult QueueSubmit(VkQueue queue, const VkSubmitInfo& info, PFN_vkQueueSubmit submit, PFN_vkQueueSubmit2 submit2) {
	if (g_update == nullptr || submit2 == nullptr) return submit(queue, 1, &info, VK_NULL_HANDLE);
	const VkTimelineSemaphoreSubmitInfo* timeline = nullptr;
	for (const auto* next = static_cast<const VkBaseInStructure*>(info.pNext); next != nullptr; next = next->pNext) {
		if (next->sType == VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO) {
			timeline = reinterpret_cast<const VkTimelineSemaphoreSubmitInfo*>(next);
		}
	}
	thread_local std::vector<VkSemaphoreSubmitInfo>     waits;
	thread_local std::vector<VkSemaphoreSubmitInfo>     signals;
	thread_local std::vector<VkCommandBufferSubmitInfo> commands;
	waits.assign(info.waitSemaphoreCount, {VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO});
	for (uint32_t i = 0; i < info.waitSemaphoreCount; ++i) {
		waits[i].semaphore = info.pWaitSemaphores[i];
		waits[i].value     = timeline != nullptr && i < timeline->waitSemaphoreValueCount ? timeline->pWaitSemaphoreValues[i] : 0;
		waits[i].stageMask = info.pWaitDstStageMask[i]; // (the same bits)
	}
	signals.assign(info.signalSemaphoreCount, {VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO});
	for (uint32_t i = 0; i < info.signalSemaphoreCount; ++i) {
		signals[i].semaphore = info.pSignalSemaphores[i];
		signals[i].value =
		    timeline != nullptr && i < timeline->signalSemaphoreValueCount ? timeline->pSignalSemaphoreValues[i] : 0;
		signals[i].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
	}
	commands.assign(info.commandBufferCount, {VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO});
	for (uint32_t i = 0; i < info.commandBufferCount; ++i) commands[i].commandBuffer = info.pCommandBuffers[i];
	VkSubmitInfo2 info2 {};
	info2.sType                    = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	info2.waitSemaphoreInfoCount   = info.waitSemaphoreCount;
	info2.pWaitSemaphoreInfos      = waits.data();
	info2.commandBufferInfoCount   = info.commandBufferCount;
	info2.pCommandBufferInfos      = commands.data();
	info2.signalSemaphoreInfoCount = info.signalSemaphoreCount;
	info2.pSignalSemaphoreInfos    = signals.data();
	return submit2(queue, 1, &info2, VK_NULL_HANDLE);
}

bool LatencyOn() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* v = AjusteVivo::Env("KYTY_LATENCY");
		const bool  r = v != nullptr && v[0] == '1';
		if (r) {
			std::printf("[lat] on: input (first controller read of a frame) -> present of that frame, once a second\n");
			std::fflush(stdout);
		}
		return r;
	});
}

void OnFlipReserved() {
	if (PadLateMs() <= 0.0) return;
	std::lock_guard lock(g_pace_mutex);
	// (menu-22) Tras un cambio de ajustes la cuenta empieza de nuevo: la de antes pudo quedarse a medias al apagarse.
	static uint64_t vista = 0;
	if (AjusteVivo::Cambio(vista)) g_pad_reserved = g_pad_released, g_pad_read_for = 0;
	g_pad_reserved++;
}

uint32_t TakePadLateSleeps(double& ms) {
	std::lock_guard lock(g_pace_mutex);
	const uint32_t n = g_pad_take_n;
	ms               = g_pad_take_ms;
	g_pad_take_n     = 0;
	g_pad_take_ms    = 0.0;
	return n;
}

void OnFlipReleased(double cap_ms, int pending) {
	if (PadLateMs() <= 0.0 && !QueueLimitOn()) return;
	{
		std::lock_guard lock(g_pace_mutex);
		if (PadLateMs() > 0.0) { // (fork-weave-souls) frames by number; an empty queue: every submit released (resync)
			g_pad_released++;
			if (pending <= 0 || g_pad_released > g_pad_reserved) g_pad_reserved = g_pad_released;
		}
		g_pace_cap     = cap_ms;
		g_pace_pending = pending;
		g_pace_release = std::chrono::steady_clock::now();
	}
	g_pace_cv.notify_all();
}

static void LatencyPresent(uint64_t frame) {
	if (frame == 0 || g_lat_index[frame % kLatRing].load(std::memory_order_acquire) != frame) return;
	const int64_t in = g_lat_ns[frame % kLatRing].exchange(0, std::memory_order_relaxed);
	if (in == 0) return;
	const int64_t now = NowNs();
	const double  ms  = static_cast<double>(now - in) / 1e6;
	std::lock_guard lock(g_lat_mutex);
	if (g_lat_start == 0) g_lat_start = now;
	if (ms > 0.0 && ms < 1000.0) g_lat_ms.push_back(ms);
	if (now - g_lat_start < 1000000000) return;
	if (!g_lat_ms.empty()) {
		double sum = 0.0, max = 0.0;
		for (double x: g_lat_ms) {
			sum += x;
			max = std::max(max, x);
		}
		const size_t k = std::min(g_lat_ms.size() - 1, static_cast<size_t>(static_cast<double>(g_lat_ms.size()) * 0.95));
		std::nth_element(g_lat_ms.begin(), g_lat_ms.begin() + static_cast<std::ptrdiff_t>(k), g_lat_ms.end());
		std::printf("[lat] %zu frames: input -> present mean %.1f ms, p95 %.1f, max %.1f (%s)\n", g_lat_ms.size(),
		            sum / static_cast<double>(g_lat_ms.size()), g_lat_ms[k], max,
		            ReflexActive() ? "reflex" : AmdActivo() ? "antilag2" : OwnOn() ? "lowlat" : "off");
		std::fflush(stdout);
	}
	g_lat_ms.clear();
	g_lat_start = now;
}

void Present(uint64_t frame) {
	if (LatencyOn()) LatencyPresent(frame);
	if (ReflexActive()) {
		ReflexPresent(frame);
		return;
	}
	// (Each frame's present once, in order: a frame shown again or older than one presented is not marked.)
	if (!AmdActivo() && frame != 0 && OwnOn()) {
		uint64_t presented = g_own_presented.load(std::memory_order_relaxed);
		while (frame > presented && !g_own_presented.compare_exchange_weak(presented, frame, std::memory_order_acq_rel)) {
		}
		{
			std::lock_guard lock(g_own_mutex); // (no lost wake-up between the waiter's check and its wait)
		}
		g_own_cv.notify_all();
		return;
	}
	if (!AmdActivo() || frame == 0) return;
	auto presented = g_presented.load(std::memory_order_relaxed);
	if (frame <= presented || !g_presented.compare_exchange_strong(presented, frame, std::memory_order_acq_rel)) return;
	Update(VK_ANTI_LAG_STAGE_PRESENT_AMD, frame);
}

bool ReflexRequested() {
	static const bool requested = [] {
		if (ReflexLevel() == 0) return false;
		if (StreamlineOwnsReflex()) {
			ReflexLog("el propio no se activa: Streamline hace DLSS / DLSS-G y manda su Reflex");
			return false;
		}
		return true;
	}();
	return requested;
}

void ReflexAddDeviceExtensions(vk::PhysicalDevice physical_device, const std::vector<vk::ExtensionProperties>& available,
                               std::vector<const char*>& extensions) {
	if (!ReflexRequested()) return;
	const auto offered = [&](const char* name) {
		return std::any_of(available.begin(), available.end(),
		                   [name](const vk::ExtensionProperties& item) { return std::strcmp(item.extensionName.data(), name) == 0; });
	};
	const auto listed = [&](const char* name) {
		return std::any_of(extensions.begin(), extensions.end(), [name](const char* item) { return std::strcmp(item, name) == 0; });
	};
	if (!offered(VK_NV_LOW_LATENCY_2_EXTENSION_NAME) || !offered(VK_KHR_PRESENT_ID_EXTENSION_NAME)) {
		ReflexLog("apagado: el dispositivo no ofrece VK_NV_low_latency2 y VK_KHR_present_id (solo NVIDIA con driver reciente)");
		return;
	}
	// presentId: the device creation chains VkPhysicalDevicePresentIdFeaturesKHR (enabled) whenever the extension is listed.
	VkPhysicalDevicePresentIdFeaturesKHR present_id {};
	present_id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR;
	VkPhysicalDeviceFeatures2 features {};
	features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	features.pNext = &present_id;
	VULKAN_HPP_DEFAULT_DISPATCHER.vkGetPhysicalDeviceFeatures2(static_cast<VkPhysicalDevice>(physical_device), &features);
	if (present_id.presentId == VK_FALSE) {
		ReflexLog("apagado: el dispositivo no soporta la caracteristica presentId");
		return;
	}
	if (!listed(VK_KHR_PRESENT_ID_EXTENSION_NAME)) extensions.push_back(VK_KHR_PRESENT_ID_EXTENSION_NAME);
	if (!listed(VK_NV_LOW_LATENCY_2_EXTENSION_NAME)) extensions.push_back(VK_NV_LOW_LATENCY_2_EXTENSION_NAME);
	g_rx_ext = true;
}

bool ReflexActive() {
	// (menu-22) Con DLSS o DLSS-G encendidos en vivo manda el Reflex de Streamline; con Reflex en No, ninguno.
	return g_rx_active.load(std::memory_order_relaxed) &&
	       (!AjusteVivo::Vivo() || (ReflexLevel() != 0 && !StreamlineOwnsReflex()));
}

void* ReflexChainSwapchain(void* next, bool fsr) {
	if (!ReflexActive()) return next;
	if (fsr && FsrRealSwapchain() == nullptr) return next; // (AMD's signed DLL: no unknown structures)
	g_rx_create                   = {};
	g_rx_create.sType             = VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV;
	g_rx_create.latencyModeEnable = VK_TRUE;
	g_rx_create.pNext             = next;
	return &g_rx_create;
}

void ReflexOnSwapchain(VkSwapchainKHR swapchain, bool fsr) {
	if (swapchain == VK_NULL_HANDLE && g_rx_active.load(std::memory_order_relaxed)) { // (el swapchain se va: fuera, activo o no)
		std::lock_guard lock(g_rx_mutex);
		g_rx_swapchain = VK_NULL_HANDLE;
		g_rx_fsr_real  = false;
		g_rx_last_id   = 0;
		return;
	}
	if (!ReflexActive()) return;
	std::lock_guard lock(g_rx_mutex);
	g_rx_swapchain = VK_NULL_HANDLE;
	g_rx_fsr_real  = false;
	g_rx_last_id   = 0;
	if (swapchain == VK_NULL_HANDLE) return;
	if (fsr) {
		const auto           get  = FsrRealSwapchain();
		const VkSwapchainKHR real = get != nullptr ? get(swapchain) : VK_NULL_HANDLE;
		static bool logged = false;
		if (!logged) {
			logged = true;
			ReflexLog(real != VK_NULL_HANDLE ? "en el swapchain real de la FG de FSR (DLL parcheada)"
			                                 : "apagado para el swapchain de la FG de FSR (esta amd_fidelityfx_vk.dll no da su "
			                                   "swapchain real; la parcheada si)");
		}
		if (real == VK_NULL_HANDLE) return;
		swapchain     = real;
		g_rx_fsr_real = true;
	}
	VkLatencySleepModeInfoNV info {};
	info.sType             = VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV;
	info.lowLatencyMode    = VK_TRUE;
	info.lowLatencyBoost   = ReflexLevel() == 2 ? VK_TRUE : VK_FALSE;
	info.minimumIntervalUs = 0; // (the flip pacing / KYTY_FPS_CAP keep the rate)
	if (const VkResult result = g_rx_sleep_mode(g_rx_device, swapchain, &info); result == VK_SUCCESS) {
		g_rx_swapchain = swapchain;
	} else {
		g_rx_fsr_real = false;
		std::printf("[reflex] vkSetLatencySleepModeNV fallo (%d): Reflex apagado en este swapchain\n", static_cast<int>(result));
		std::fflush(stdout);
	}
}

uint64_t ReflexPresentId(uint64_t frame) {
	if (!ReflexActive() || frame == 0) return 0;
	std::lock_guard lock(g_rx_mutex);
	if (g_rx_swapchain == VK_NULL_HANDLE || frame <= g_rx_last_id) return 0; // (ids strictly increasing per swapchain)
	g_rx_last_id = frame;
	return frame;
}

void ReflexAfterPresent(uint64_t frame) {
	if (!ReflexActive() || frame == 0) return;
	{
		std::lock_guard lock(g_rx_mutex);
		if (g_rx_fsr_real) return; // (the DLL's present thread marks the real frame's present)
	}
	ReflexMarker(VK_LATENCY_MARKER_PRESENT_END_NV, frame);
	const uint64_t n = g_rx_frames.fetch_add(1, std::memory_order_relaxed) + 1;
	if (n % 600 == 0) {
		std::printf("[reflex] %llu fotogramas; esperas del driver en el mando: %llu, %.2f s en total\n",
		            static_cast<unsigned long long>(n), static_cast<unsigned long long>(g_rx_sleeps.load(std::memory_order_relaxed)),
		            static_cast<double>(g_rx_slept_us.load(std::memory_order_relaxed)) / 1e6);
		std::fflush(stdout);
	}
}

} // namespace Libs::Graphics::AntiLag
