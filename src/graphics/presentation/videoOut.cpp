#include "graphics/presentation/videoOut.h"
#include "live-counters.h"
#include "live-trace.h"
#include "time-census.h"

#include "common/abi.h"
#include "common/assert.h"
#include "common/common.h"
#include "common/emulatorConfig.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "common/timer.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/renderer/image/imageInfo.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/presentation/presenter.h"
#include "graphics/presentation/renderDoc.h"
#include "local/ajuste-vivo.h" // (menu-22: los KYTY_* que el menu cambia en vivo)
#include "local/anti-lag.h"
#include "local/local-platform.h"
#include "kernel/memory.h"
#include "kernel/pthread.h"
#include "libs/errno.h"
#include "libs/libs.h"
#include "loader/demonsSoulsSkipIntro.h"
#include "loader/systemContent.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <list>
#include <thread>
#include <utility>
#include <vector>
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h> // (suavidad: _mm_pause)
#endif

namespace Libs::Graphics {
struct GraphicContext;
} // namespace Libs::Graphics
namespace Libs::Graphics::FrameGen {
double TrasplanteRealInterval(); // (fg-trasplante) local/frame-gen.cpp
uint64_t GeneratedPresents();     // ([modo-fijo]) local/frame-gen.cpp
} // namespace Libs::Graphics::FrameGen

namespace Libs::VideoOut {

LIB_NAME("VideoOut", "VideoOut");

namespace EventQueue = LibKernel::EventQueue;

constexpr int      VIDEO_OUT_EVENT_FLIP                                 = 0;
constexpr int      VIDEO_OUT_EVENT_VBLANK                               = 1;
constexpr int      VIDEO_OUT_EVENT_PRE_VBLANK_START                     = 2;
constexpr int      VIDEO_OUT_EVENT_SET_MODE                             = 8;
constexpr int      VIDEO_OUT_TRUE                                       = 1;
constexpr int      VIDEO_OUT_FALSE                                      = 0;
constexpr int      VIDEO_OUT_BUS_TYPE_MAIN                              = 0;
constexpr int      VIDEO_OUT_BUS_TYPE_OVERLAY                           = 1;
constexpr int      VIDEO_OUT_BUS_TYPE_SUB                               = 2;
constexpr int      VIDEO_OUT_FLIP_MODE_VSYNC                            = 1;
constexpr int      VIDEO_OUT_FLIP_MODE_VSYNC_MULTI                      = 4;
constexpr int      VIDEO_OUT_BUFFER_INDEX_BLACK                         = -2;
constexpr int      VIDEO_OUT_BUFFER_INDEX_BLANK                         = -1;
constexpr int      VIDEO_OUT_BUFFER_NUM_MAX                             = 16;
constexpr size_t   VIDEO_OUT_FLIP_QUEUE_CAPACITY                        = 16;
constexpr int      VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX                   = 4;
constexpr uint64_t VIDEO_OUT_OUTPUT_MODE_DEFAULT                        = 0x0000000000000001ULL;
constexpr uint64_t VIDEO_OUT_OUTPUT_MODE_119_88HZ                       = 0x000000000000000FULL;
constexpr uint64_t VIDEO_OUT_REFRESH_RATE_59_94HZ                       = 3;
constexpr uint64_t VIDEO_OUT_REFRESH_RATE_119_88HZ                      = 13;
constexpr int      VIDEO_OUT_BUFFER_ATTRIBUTE_CATEGORY_UNCOMPRESSED     = 0;
constexpr int      VIDEO_OUT_BUFFER_ATTRIBUTE_CATEGORY_COMPRESSED       = 1;
constexpr uint64_t VIDEO_OUT_BUFFER_ATTRIBUTE_OPTION_STRICT_COLORIMETRY = 8;

enum class VideoOutEventKind : uintptr_t {
	Flip           = VIDEO_OUT_EVENT_FLIP,
	Vblank         = VIDEO_OUT_EVENT_VBLANK,
	PreVblankStart = VIDEO_OUT_EVENT_PRE_VBLANK_START,
	OutputMode     = VIDEO_OUT_EVENT_SET_MODE,
};

enum class FlipRequestSource { Cpu, GpuEop };

struct VideoOutEventState;

struct VideoOutEventRegistration {
	EventQueue::KernelEqueue            handle = EventQueue::KERNEL_EQUEUE_INVALID;
	std::shared_ptr<VideoOutEventState> state;
	uint64_t                            generation = 0;
	VideoOutEventKind                   kind       = VideoOutEventKind::Flip;
};

using VideoOutEventRegistrationRef = std::shared_ptr<VideoOutEventRegistration>;
using VideoOutEventQueues          = std::vector<VideoOutEventRegistrationRef>;

struct VideoOutEventState {
	Common::Mutex       mutex;
	VideoOutEventQueues flip;
	VideoOutEventQueues pre_vblank;
	VideoOutEventQueues vblank;
	VideoOutEventQueues output_mode;
};

struct VideoOutBufferAttribute2 {
	uint32_t reserved0;
	uint32_t tiling_mode;
	uint32_t aspect_ratio;
	uint32_t width;
	uint32_t height;
	uint32_t pitch_in_pixel;
	uint64_t option;
	uint64_t pixel_format;
	uint64_t dcc_cb_register_clear_color;
	uint32_t dcc_control;
	uint32_t pad0;
	uint64_t reserved1[3];
};

// PS5 layout
struct VideoOutFlipStatus {
	uint64_t count                    = 0;
	uint64_t processTime              = 0;
	uint64_t reserved0                = 0;
	int64_t  flipArg                  = 0;
	uint64_t reserved1                = 0;
	uint64_t processTimeCounter       = 0;
	int32_t  gcQueueNum               = 0;
	int32_t  flipPendingNum           = 0;
	int32_t  currentBuffer            = 0;
	uint32_t reserved2                = 0;
	uint64_t submitProcessTimeCounter = 0;
	uint64_t reserved3[7]             = {};
};

// PS5 layout
struct VideoOutVblankStatus {
	uint64_t count              = 0;
	uint64_t processTime        = 0;
	uint64_t reserved           = 0;
	uint64_t processTimeCounter = 0;
	uint8_t  flags              = 0;
	uint8_t  phase              = 0;
	uint8_t  pad1[6]            = {};
};

struct VideoOutOutputStatus {
	uint32_t resolution   = 0;
	uint32_t dynamicRange = 0;
	uint64_t refreshRate  = 0;
	uint64_t flags        = 0;
	uint64_t reserved[3]  = {};
};

struct VideoOutOutputOptions {
	uint32_t internalData[16] = {};
};

struct VideoOutColorSettings {
	float    gamma       = 1.0f;
	uint32_t reserved[3] = {};
};

struct VideoOutBuffers {
	const void* data;
	const void* metadata;
	const void* reserved[2];
};

struct VideoOutBuffer {
	int      group_index      = -1;
	uint64_t data_address     = 0;
	uint64_t metadata_address = 0;

	[[nodiscard]] bool Occupied() const noexcept { return group_index >= 0; }
};

struct BufferAttributeGroup {
	VideoOutBufferAttribute2 attribute {};
	int                      category = VIDEO_OUT_BUFFER_ATTRIBUTE_CATEGORY_UNCOMPRESSED;
	bool                     occupied = false;

	[[nodiscard]] Graphics::ImageInfo ImageInfo(const VideoOutBuffer& buffer) const;
};

struct VideoOutConfig {
	Common::Mutex                       mutex;
	Common::CondVar                     vblank_cond;
	std::shared_ptr<VideoOutEventState> events      = std::make_shared<VideoOutEventState>();
	uint32_t                            width       = 0;
	uint32_t                            height      = 0;
	uint64_t                            generation  = 0;
	bool                                opened      = false;
	bool                                closing     = false;
	int                                 flip_rate   = 0;
	uint64_t                            last_flip_vblank = 0; // vblank_status.count at the last flip
	uint64_t                            vrr_last         = 0; // VrrFlips: the performance counter the last flip kept to
	int                                 displayed_index  = -1; // (KYTY_DISPLAYED_WAIT) the last flipped buffer (on screen), under FlipQueue's mutex
	uint64_t                            output_mode = VIDEO_OUT_OUTPUT_MODE_DEFAULT;
	float                               gamma       = 1.0f;
	VideoOutFlipStatus                  flip_status;
	VideoOutVblankStatus                pre_vblank_status;
	VideoOutVblankStatus                vblank_status;
	std::array<VideoOutBuffer, VIDEO_OUT_BUFFER_NUM_MAX>                 buffers;
	std::array<BufferAttributeGroup, VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX> groups;
};

class FlipQueue {
public:
	explicit FlipQueue(Graphics::Presenter& presenter): m_presenter(presenter) {
		EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
	}
	~FlipQueue();
	KYTY_CLASS_NO_COPY(FlipQueue);

	bool Reserve(VideoOutConfig& cfg, int index, int64_t flip_arg, FlipRequestSource source,
	             uint64_t& request_id);
	void Cancel(VideoOutConfig& cfg);
	void Prepare(uint64_t request_id, Graphics::CommandBuffer& buffer);
	void Complete(uint64_t request_id);
	void WaitForSubmitSlot();
	// `between_vblanks`: a VrrFlips flip of a frame done since the last vblank.
	bool Flip(uint32_t micros, bool between_vblanks = false);
	[[nodiscard]] uint64_t ReadyDue();
	void GetFlipStatus(VideoOutConfig& cfg, VideoOutFlipStatus& out);
	void Wait(VideoOutConfig& cfg, int index, bool (*pending)() = nullptr, void (*serve)() = nullptr);
	void InterruptWait();

private:
	enum class RequestState { Reserved, Recording, Ready, Presenting };

	struct Request {
		uint64_t                    id;
		VideoOutConfig*             cfg;
		uint64_t                    generation;
		int                         index;
		int64_t                     flip_arg;
		uint64_t                    submit_ptc;
		FlipRequestSource           source;
		RequestState                state;
		Graphics::Presenter::Frame* frame;
		uint64_t                    done_qpc; // the performance counter at Complete
	};

	// VrrFlips or KYTY_FLIP_TIMES=1: every 30 s, how long done frames waited for their flip and how evenly they flipped
	// (the vblank thread's own: only it flips).
	struct FlipTimes {
		uint64_t           since = 0, last = 0, flips = 0, between = 0, wait_ticks = 0, wait_max = 0;
		std::vector<float> intervals_ms; // flip to flip
	} m_times;
	void NoteFlip(uint64_t now, uint64_t done, bool between_vblanks);

	Graphics::Presenter& m_presenter;
	Common::Mutex        m_mutex;
	Common::CondVar      m_submit_cond_var;
	Common::CondVar      m_submit_slot_cond_var;
	Common::CondVar      m_done_cond_var;
	// A Wait that runs guest commands is blocked or about to (InterruptWait wakes it).
	std::atomic<bool>    m_serving_wait {false};
	std::list<Request>   m_requests;
	std::list<Request>   m_cpu_requests;
	std::list<Request>   m_cancelled_requests;
	bool                 m_processing      = false;
	uint64_t             m_next_request_id = 1;
	double               m_min_flip_ms     = 0.0; // (KYTY_DISPLAYED_WAIT) the last release's floor, ms, under m_mutex
};

struct VideoOutDriver::Impl {
public:
	static constexpr int VIDEO_OUT_NUM_MAX = 4;

	Impl(uint32_t width, uint32_t height, Graphics::Presenter& presenter)
	    : m_renderer(presenter.Renderer()), m_presenter(presenter), m_flip_queue(presenter) {
		EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
		Init(width, height);
		m_present_thread = std::jthread([this](std::stop_token token) { PresentThread(token); });
	}
	~Impl();
	KYTY_CLASS_NO_COPY(Impl);

	int             Open(int bus_type);
	bool            Close(int handle);
	VideoOutConfig* Get(int handle);
	VideoOutConfig* Get(int handle, uint64_t& generation);
	bool            IsOpened(int handle);

	void                     Init(uint32_t width, uint32_t height);
	FlipQueue&               GetFlipQueue() { return m_flip_queue; }
	Graphics::RenderContext& Renderer() const noexcept { return m_renderer; }
	bool                     IsHdrSupported() const noexcept { return m_presenter.IsHdrSupported(); }

	void VblankBegin();
	void VblankEnd();
	void PresentThread(std::stop_token token);

private:
	Common::Mutex            m_mutex;
	VideoOutConfig           m_video_out_ctx[VIDEO_OUT_NUM_MAX];
	Graphics::RenderContext& m_renderer;
	Graphics::Presenter&     m_presenter;
	FlipQueue                m_flip_queue;
	std::jthread             m_present_thread;
};

static std::unique_ptr<VideoOutDriver> g_video_out_driver;

static VideoOutDriver::Impl& DriverState() {
	EXIT_IF(g_video_out_driver == nullptr);
	return g_video_out_driver->State();
}

static uintptr_t VideoOutEventId(VideoOutEventKind kind) {
	return static_cast<uintptr_t>(kind);
}

static VideoOutEventQueues& VideoOutEventQueuesFor(VideoOutEventState& state,
                                                   VideoOutEventKind   kind) {
	switch (kind) {
		case VideoOutEventKind::Flip: return state.flip;
		case VideoOutEventKind::Vblank: return state.vblank;
		case VideoOutEventKind::PreVblankStart: return state.pre_vblank;
		case VideoOutEventKind::OutputMode: return state.output_mode;
	}
	EXIT("unsupported video-out event kind\n");
	return state.flip;
}

static intptr_t MakeVideoOutEventData(intptr_t current_data, void* trigger_data) {
	const uint64_t old_data = static_cast<uint64_t>(current_data);
	uint64_t       counter  = (old_data >> 12u) & 0xfu;
	if (counter != 0xfu) {
		counter++;
	}

	const uint64_t time    = LibKernel::KernelReadTsc() & 0xfffu;
	const uint64_t payload = static_cast<uint64_t>(reinterpret_cast<intptr_t>(trigger_data));

	return static_cast<intptr_t>(time | (counter << 12u) |
	                             ((payload & 0x0000ffffffffffffULL) << 16u));
}

static void ResetVideoOutEvent(EventQueue::KernelEqueueEvent* event) {
	EXIT_IF(event == nullptr);
	event->triggered    = false;
	event->event.fflags = 0;
	event->event.data   = 0;
}

static void TriggerVideoOutEvent(EventQueue::KernelEqueueEvent* event, void* trigger_data) {
	EXIT_IF(event == nullptr);

	auto triggered_event = event->event;
	triggered_event.fflags =
	    triggered_event.fflags < 0xfu ? triggered_event.fflags + 1u : triggered_event.fflags;
	triggered_event.data = MakeVideoOutEventData(triggered_event.data, trigger_data);
	if (event->triggered) {
		event->pending_events.push_back(triggered_event);
		return;
	}
	event->event     = triggered_event;
	event->triggered = true;
}

static void RemoveVideoOutEventQueue(EventQueue::KernelEqueue       eq,
                                     EventQueue::KernelEqueueEvent* event) {
	if (event == nullptr || event->filter.data == nullptr) {
		return;
	}

	auto* registration = static_cast<VideoOutEventRegistration*>(event->filter.data);
	auto  state        = registration->state;
	if (registration->handle != eq || !state) {
		return;
	}
	auto&             queues = VideoOutEventQueuesFor(*state, registration->kind);
	Common::LockGuard lock(state->mutex);
	const auto        entry =
	    std::find_if(queues.begin(), queues.end(), [registration](const auto& candidate) {
		    return candidate.get() == registration;
	    });
	if (entry != queues.end()) {
		queues.erase(entry);
	}
}

static void TriggerVideoOutEvents(VideoOutConfig& video_out, VideoOutEventKind kind,
                                  void* trigger_data) {
	VideoOutEventQueues queues;
	{
		Common::LockGuard lock(video_out.events->mutex);
		queues = VideoOutEventQueuesFor(*video_out.events, kind);
	}
	for (const auto& registration: queues) {
		if (!registration || registration->generation != video_out.generation) {
			continue;
		}
		const auto result =
		    EventQueue::KernelTriggerEvent(registration->handle, VideoOutEventId(kind),
		                                   EventQueue::KERNEL_EVFILT_VIDEO_OUT, trigger_data);
		EXIT_NOT_IMPLEMENTED(result != OK && result != LibKernel::KERNEL_ERROR_EBADF &&
		                     result != LibKernel::KERNEL_ERROR_ENOENT);
	}
}

static void DeleteVideoOutEvents(const VideoOutEventQueues& queues, VideoOutEventKind kind) {
	for (const auto& registration: queues) {
		if (!registration) {
			continue;
		}
		const auto result = EventQueue::KernelDeleteEvent(
		    registration->handle, VideoOutEventId(kind), EventQueue::KERNEL_EVFILT_VIDEO_OUT);
		EXIT_NOT_IMPLEMENTED(result != OK && result != LibKernel::KERNEL_ERROR_EBADF &&
		                     result != LibKernel::KERNEL_ERROR_ENOENT);
	}
}

static int RegisterVideoOutEvent(int handle, EventQueue::KernelEqueue eq, VideoOutEventKind kind,
                                 void* udata) {
	uint64_t generation = 0;
	auto*    video_out  = DriverState().Get(handle, generation);
	if (video_out == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	Common::LockGuard lock(video_out->mutex);
	if (!video_out->opened || video_out->closing || video_out->generation != generation) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	if (kind == VideoOutEventKind::OutputMode) {
		LOGF("\t eq     = 0x%016" PRIx64 "\n"
		     "\t handle = %d\n"
		     "\t udata  = 0x%016" PRIx64 "\n",
		     static_cast<uint64_t>(eq), handle, reinterpret_cast<uint64_t>(udata));
	}
	if (eq == EventQueue::KERNEL_EQUEUE_INVALID) {
		return VIDEO_OUT_ERROR_INVALID_EVENT_QUEUE;
	}
	if (!EventQueue::KernelPinEqueue(eq)) {
		return VIDEO_OUT_ERROR_INVALID_EVENT_QUEUE;
	}
	auto        event_state         = video_out->events;
	auto&       queues              = VideoOutEventQueuesFor(*event_state, kind);
	const bool  initially_triggered = kind == VideoOutEventKind::OutputMode;
	void* const initial_trigger_data =
	    initially_triggered ? reinterpret_cast<void*>(video_out->output_mode) : nullptr;

	EventQueue::KernelEqueueEvent event {};
	event.triggered    = initially_triggered;
	event.event.ident  = VideoOutEventId(kind);
	event.event.filter = EventQueue::KERNEL_EVFILT_VIDEO_OUT;
	event.event.udata  = udata;
	event.event.fflags = initially_triggered ? 1u : 0u;
	event.event.data   = initially_triggered ? MakeVideoOutEventData(0, initial_trigger_data) : 0;
	event.filter.delete_event_func = RemoveVideoOutEventQueue;
	event.filter.reset_func        = ResetVideoOutEvent;
	event.filter.trigger_func      = TriggerVideoOutEvent;

	VideoOutEventRegistrationRef registration;
	bool                         add_queue = false;
	{
		Common::LockGuard event_lock(event_state->mutex);
		const auto        existing =
		    std::find_if(queues.begin(), queues.end(), [&](const auto& candidate) {
			    return candidate->handle == eq && candidate->generation == generation;
		    });
		if (existing != queues.end()) {
			registration = *existing;
		} else {
			registration = std::make_shared<VideoOutEventRegistration>(VideoOutEventRegistration {
			    .handle = eq, .state = event_state, .generation = generation, .kind = kind});
			queues.push_back(registration);
			add_queue = true;
		}
	}
	event.filter.data  = registration.get();
	event.filter.owner = registration;
	const int result   = EventQueue::KernelAddEvent(eq, event);
	if (result != OK && add_queue) {
		Common::LockGuard event_lock(event_state->mutex);
		const auto        added = std::find(queues.begin(), queues.end(), registration);
		if (added != queues.end()) {
			queues.erase(added);
		}
	}
	return result == LibKernel::KERNEL_ERROR_EBADF ? VIDEO_OUT_ERROR_INVALID_EVENT_QUEUE : result;
}

static int DeleteVideoOutEvent(int handle, EventQueue::KernelEqueue eq, VideoOutEventKind kind) {
	uint64_t generation = 0;
	auto*    video_out  = DriverState().Get(handle, generation);
	if (video_out == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	Common::LockGuard lock(video_out->mutex);
	if (!video_out->opened || video_out->closing || video_out->generation != generation) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	if (!EventQueue::KernelPinEqueue(eq)) {
		return VIDEO_OUT_ERROR_INVALID_EVENT_QUEUE;
	}
	const int result = EventQueue::KernelDeleteEvent(eq, VideoOutEventId(kind),
	                                                 EventQueue::KERNEL_EVFILT_VIDEO_OUT);
	if (result == LibKernel::KERNEL_ERROR_EBADF) {
		return VIDEO_OUT_ERROR_INVALID_EVENT_QUEUE;
	}
	return result == LibKernel::KERNEL_ERROR_ENOENT ? OK : result;
}

// KYTY_FLIP_RATE=1 or 2: at least 2 or 3 vblanks between flips (30 or 20 fps at 60 Hz), a steady
// frame rate: the launcher's Experimental "Lock to 30 fps", recordings with frame generation. The
// vblanks keep their rate, and so does the game's clock in play. Unlike the game's own
// sceVideoOutSetFlipRate (flips only on every 2nd vblank), a late frame waits for the next vblank,
// not for the next even one (50 ms, not 67). Movies advance a frame per flip (the intro played at
// half speed): only frames of the game's 3D view are capped (Presenter::FlipRateApplies).
static int FlipRateFloor() {
	static const int floor = [] {
		const char* value = std::getenv("KYTY_FLIP_RATE");
		return std::clamp(value != nullptr ? std::atoi(value) : 0, 0, 2);
	}();
	return floor;
}

// Above 60 Hz (-Fps120): at least vblank/60 vblanks between the flips of frames without the game's 3D view
// (Presenter::IsSceneFrame: movies, menus, loading screens), the console's 60 Hz. The game's Bink movies advance a
// frame per flip (the intro played in 54 s instead of 113 at 120 Hz, ahead of its music); menus gain nothing.
static int SceneFreeFloor() {
	static AjusteVivo::Cache<int> floor;
	return AjusteVivo::Leer(floor, []() -> int {
		return std::max(0, static_cast<int>(std::lround(static_cast<double>(Config::GetVblankFrequency()) / 60.0)) - 1);
	});
}

// Frame generation above 60 Hz: the game's frames too keep 60 (KYTY_FRAMEGEN_BASE=<Hz>: another rate, 0: none). DLSS-G
// paces the frames it generates from the intervals between the game's own; on the 120 Hz vblanks a game between 60 and
// 120 fps flipped after one vblank or two by turns (8.3 or 16.7 ms, 3-25 ms with late vblanks; at 60 Hz 16.7 +- 0.3 ms),
// and its frames stuttered (issue #29).
static int FrameGenFloor() {
	static AjusteVivo::Cache<int> floor;
	return AjusteVivo::Leer(floor, []() -> int {
		const char* value = AjusteVivo::Env("KYTY_FRAMEGEN_BASE");
		const int   base  = value != nullptr ? std::max(0, std::atoi(value)) : 60;
		if (base == 0) return 0;
		return std::max(0, static_cast<int>(std::lround(static_cast<double>(Config::GetVblankFrequency()) / base)) - 1);
	});
}

// (modo-60) KYTY_MODO60=1 (the launcher's "60 FPS clasico", frame_generation=clasico-60: 60 Hz vblanks, VSync, no frame
// generation): the game's 3D frames in the world count as held to one vblank (16.67 ms) for the pad-late read and
// KYTY_DISPLAYED_WAIT, as the fixed 30x2 / 40x2 / 45x2 modes are, and the [modo-60] line every 10 s. Unset: nothing changes.
static bool Modo60() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* v = AjusteVivo::Env("KYTY_MODO60");
		const bool  r = v != nullptr && v[0] == '1';
		if (r) {
			std::printf("[modo-60] 60 FPS clasico: vblanks de %u Hz atados al refresco del monitor (o G-Sync), un flip del juego "
			            "por vblank como mucho, bufer en pantalla como en la consola (KYTY_DISPLAYED_WAIT=%s), mando por numero de "
			            "fotograma (KYTY_PAD_LATE_MS=%s), sin frame generation\n",
			            Config::GetVblankFrequency(), AjusteVivo::Env("KYTY_DISPLAYED_WAIT") ? AjusteVivo::Env("KYTY_DISPLAYED_WAIT") : "(no)",
			            AjusteVivo::Env("KYTY_PAD_LATE_MS") ? AjusteVivo::Env("KYTY_PAD_LATE_MS") : "(no)");
			std::fflush(stdout);
		}
		return r;
	});
}
// (modo-60) How the vblanks keep time, for the [modo-60] line: the display's refreshes per vblank (VSync lock), 0: the
// timer's own clock. Written by the vblank thread when it changes.
static std::atomic<uint32_t> g_vsync_per_tick {0};

// (Traído de todojuegos67-bot/kytyps5, GPL-2: the flip grid of our port.) KYTY_FLIP_FPS=<fps> (the launcher's fixed
// frame generation modes: 30, 40 or 45 real fps on its 360 / 840 / 900 Hz vblanks): the game's 3D frames flip at most
// that often, on whole vblanks, so the real frames reach frame generation at an even rate and none is dropped.
static int FlipFpsFloor() {
	static AjusteVivo::Cache<int> floor;
	return AjusteVivo::Leer(floor, []() -> int {
		const char* value = AjusteVivo::Env("KYTY_FLIP_FPS");
		const int   fps   = value != nullptr ? std::atoi(value) : 0;
		if (fps <= 0) return 0;
		const double hz      = static_cast<double>(std::max(Config::GetVblankFrequency(), 1u));
		const int    periods = std::max(1, static_cast<int>(std::ceil(hz / fps - 1e-6)));
		std::printf("[flip-fps] KYTY_FLIP_FPS=%d: flips del juego cada %d vblanks de %.0f Hz (%.2f fps reales)\n", fps, periods, hz,
		            hz / periods);
		std::fflush(stdout);
		return periods - 1;
	});
}

// (Traído de kytyps5) The dynamic frame generation's real-frame floor (vblank periods minus one; 0: none).
static std::atomic<int> g_dynamic_flip_floor {0};


// ---------------------------------------------------------------------------------------------------------------------
// (Traído de todojuegos67-bot/kytyps5, GPL-2: la presentación de nuestro port.) Películas, cinemáticas del motor, la
// puerta del primer mundo, el título a 60 (titulo60), Unlock30 y la cadencia propia de las cinemáticas. Solo deciden el
// suelo de flips (FlipFloor): nada se dibuja distinto.
// ---------------------------------------------------------------------------------------------------------------------

// Off by default (tested: did not work); KYTY_UNLOCK_30=1: the game's sceVideoOutSetFlipRate ignored (VideoOutSetFlipRate
// stores 0), every frame at least vblank/60 vblanks apart instead (60 fps at most, as SceneFreeFloor).
static bool Unlock30() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_UNLOCK_30");
		return value != nullptr && std::strcmp(value, "1") == 0;
	}();
	return on;
}

static int Unlock30Floor() {
	return Unlock30() ? SceneFreeFloor() : 0;
}

// KYTY_CINEMATIC_FLIP_RATE (default 1): in-engine cinematics keep the game's own flip rate in real time.
static bool CinematicFlipRateEnabled() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_CINEMATIC_FLIP_RATE");
		const bool  r     = value == nullptr || std::strcmp(value, "0") != 0;
		std::printf("Flips: in-engine cinematics keep the game's flip rate in real time (KYTY_CINEMATIC_FLIP_RATE=%d)\n", r ? 1 : 0);
		std::fflush(stdout);
		return r;
	}();
	return on;
}

// Vblanks - 1 between flips for the game's flip rate (1: 30 fps, 2: 20 fps) on this vblank frequency.
static int CinematicFlipRateFloor(int flip_rate) {
	const double vblanks = static_cast<double>(Config::GetVblankFrequency()) * (flip_rate + 1) / 60.0;
	return std::max(0, static_cast<int>(std::lround(vblanks)) - 1);
}

static std::atomic<int64_t> g_movie_frame_ns {0};
void NoteMovieFrame() noexcept {
	g_movie_frame_ns.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
}

// The world gate: the launcher's frame rates (KYTY_FLIP_FPS, the dynamic floor, KYTY_FRAMEGEN_BASE) only once the first
// world loaded; before it (logos, title, menus) the console's 60. The first world: a map's load list read after the
// player's first button (libAmpr), or 90 s of the 3D view after it.
static std::atomic<bool>    g_player_input {false};
static std::atomic<int64_t> g_input_ns {0};
static std::atomic<bool>    g_world_ready {false};
static std::atomic<bool>    g_world_file {false};
void NoteWorldFile(const char* name) noexcept {
	if (g_player_input.load(std::memory_order_relaxed) && !g_world_file.exchange(true, std::memory_order_relaxed)) {
		std::printf("World: the game loads a world (%s)\n", name != nullptr ? name : "?");
		std::fflush(stdout);
	}
}
void NotePlayerInput() noexcept {
	if (!g_player_input.exchange(true, std::memory_order_relaxed)) {
		g_input_ns.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
		std::printf("Input: the player's first button (frame rates above 60 wait for the first world)\n");
		std::fflush(stdout);
	}
}
static void NoteFrameForWorld(bool scene) {
	if (g_world_ready.load(std::memory_order_relaxed) || !g_player_input.load(std::memory_order_relaxed)) return;
	using namespace std::chrono;
	static int64_t nonscene_since = 0;
	static bool    loading_seen   = false;
	const int64_t  now            = steady_clock::now().time_since_epoch().count();
	const auto     ns             = [](auto d) { return duration_cast<steady_clock::duration>(d).count(); };
	if (!scene) {
		if (nonscene_since == 0) nonscene_since = now;
		// KYTY_WORLD_LOADING_MS (default 4000): a screen without the 3D view at least that long is the world's load (the
		// menus' short black screens, 1.5-3 s, are not).
		static const int64_t loading_ms = [] {
			const char* value = std::getenv("KYTY_WORLD_LOADING_MS");
			return value != nullptr ? std::max<int64_t>(500, std::atoll(value)) : int64_t {4000};
		}();
		if (now - nonscene_since >= ns(milliseconds(loading_ms))) loading_seen = true;
		return;
	}
	if (nonscene_since != 0 && now - nonscene_since >= ns(milliseconds(500))) {
		std::printf("World: a screen without the 3D view for %lld ms (%s)\n",
		            static_cast<long long>(duration_cast<milliseconds>(steady_clock::duration(now - nonscene_since)).count()),
		            loading_seen ? "the world's load" : "shorter than the world's load");
		std::fflush(stdout);
	}
	nonscene_since    = 0;
	const bool timeout = now - g_input_ns.load(std::memory_order_relaxed) >= ns(seconds(90));
	const bool file    = g_world_file.load(std::memory_order_relaxed);
	if (file || timeout) {
		g_world_ready.store(true, std::memory_order_relaxed);
		std::printf("World: the first world loaded (%s): frame generation and frames above 60 allowed from here\n",
		            file ? "its files read" : loading_seen ? "after a loading screen" : "90 s after the first button");
		std::fflush(stdout);
	}
}
bool PlayerInputSeen() noexcept {
	return g_world_ready.load(std::memory_order_relaxed);
}

// (titulo60) Back at the title from a game: the logo, the title and its menus at the console's 60, as at boot (the world
// gate holds them only before the first world). Ghidra (01.007.000): 0x2f2260 sets WorldMap *(0x27bf378)+0xb99 (the
// title flow's setter, checked byte by byte once); ChrInsMan *(0x27cf378) +0x258 is the player (PlayerIns), 0 at the
// title. No player: 60; a player: the player's own limit. Read every 100 ms on the flip thread. KYTY_TITULO60=0: off.
static bool TitleWithoutPlayer() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TITULO60");
		if (v != nullptr && std::strcmp(v, "0") == 0) {
			std::printf("[titulo60] off (KYTY_TITULO60=0): the title after a game without the 60 fps hold\n");
			std::fflush(stdout);
			return false;
		}
		constexpr uint64_t       kEboot    = 0x900000000ull;
		static constexpr uint8_t kSetter[] = {0x48, 0x8b, 0x05, 0x11, 0xd1, 0x4c, 0x02, 0x40, 0x88, 0xb8, 0x99, 0x0b, 0x00, 0x00, 0xc3};
		uint8_t                  code[sizeof(kSetter)] {};
		const bool known = LibKernel::Memory::NativeGuardedRead(code, reinterpret_cast<const void*>(kEboot + 0x2f2260), sizeof(code)) &&
		                   std::memcmp(code, kSetter, sizeof(code)) == 0;
		std::printf("[titulo60] %s\n", known ? "on: the title, its menus and the logo after quitting a game at 60 fps, as on the PS5 "
		                                         "(no player: ChrInsMan 0x27cf378 +0x258 = 0; KYTY_TITULO60=0: off)"
		                                       : "off: not the 01.007.000 eboot (0x2f2260 differs)");
		std::fflush(stdout);
		return known;
	}();
	if (!on || !g_world_ready.load(std::memory_order_relaxed)) return false;
	static std::atomic<int64_t> next {0};
	static std::atomic<bool>    held {false};
	const int64_t               now = std::chrono::steady_clock::now().time_since_epoch().count();
	if (now < next.load(std::memory_order_relaxed)) return held.load(std::memory_order_relaxed);
	next.store(now + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::milliseconds(100)).count(),
	           std::memory_order_relaxed);
	constexpr uint64_t kEboot = 0x900000000ull;
	uint64_t           man = 0, player = 0;
	if (!LibKernel::Memory::NativeGuardedRead(&man, reinterpret_cast<const void*>(kEboot + 0x27cf378), 8)) man = 0;
	if (man != 0 && !LibKernel::Memory::NativeGuardedRead(&player, reinterpret_cast<const void*>(man + 0x258), 8)) player = 0;
	const bool now_held = player == 0;
	if (held.exchange(now_held, std::memory_order_relaxed) != now_held) {
		std::printf("[titulo60] %s\n", now_held ? "no player (title / menus / loading): frames held to 60 as on the PS5"
		                                        : "the player is in the world: the player's own frame limit");
		std::fflush(stdout);
	}
	return now_held;
}

static std::atomic<bool> g_intro_hidden {false};
void SetIntroHidden(bool hidden) noexcept {
	g_intro_hidden.store(hidden, std::memory_order_relaxed);
}
bool IntroHidden() noexcept {
	return g_intro_hidden.load(std::memory_order_relaxed);
}
static std::atomic<int64_t> g_cinematic_ns {0};
static std::atomic<bool> g_opening_seen {false};
bool OpeningCinematicSeen() noexcept { return g_opening_seen.load(std::memory_order_relaxed); }
void NoteCinematic(const char* name) noexcept {
	// (picos3) The opening voidwalk skipped by the game patch (KYTY_SKIP_INTRO) does not play: it holds nothing.
	// KYTY_VOIDWALK_HOLD=1: as before.
	if (name != nullptr && std::strstr(name, "voidwalk") != nullptr && Loader::DemonsSoulsSkipIntro::CinematicSkipArmed()) {
		const char* keep = std::getenv("KYTY_VOIDWALK_HOLD");
		if (keep == nullptr || keep[0] != '1') return;
	}
	// (11-11, fork viejo) The intro's cinematic skip patch is only for the opening voidwalk: any other cinematic removes it.
	// (17/12, el usuario: "aun deja un video") El video del Palacio de Boletaria (scn020000) es tambien de la intro: no quita el
	// salto, lo salta el parche. Log 17:24: el salto se quitaba antes y scn020000_boletarianpalaceintro se veia entero.
	const bool opening = name != nullptr && (std::strstr(name, "voidwalk") != nullptr || std::strstr(name, "scn020000") != nullptr);
	if (opening) g_opening_seen.store(true, std::memory_order_relaxed);
	if (name != nullptr && !opening && Loader::DemonsSoulsSkipIntro::CinematicSkipArmed())
		Loader::DemonsSoulsSkipIntro::Disarm("another cinematic started (only the opening one is skipped)");
	const auto now  = std::chrono::steady_clock::now().time_since_epoch().count();
	const auto last = g_cinematic_ns.exchange(now, std::memory_order_relaxed);
	if (name != nullptr && now - last > std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::seconds(5)).count()) {
		std::printf("Cinematic: %s (its frames flipped at 60)\n", name);
		std::fflush(stdout);
	}
}
// An in-engine cinematic's files read within KYTY_CINEMATIC_HOLD_MS (default 2000): its frames are flipped at 60.
bool CinematicPlaying() noexcept {
	static const int64_t hold = std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::milliseconds([] {
		                            const char* value = std::getenv("KYTY_CINEMATIC_HOLD_MS");
		                            return value != nullptr ? std::atoll(value) : 2000ll;
	                            }()))
	                                .count();
	const auto cinematic = g_cinematic_ns.load(std::memory_order_relaxed);
	return cinematic != 0 && std::chrono::steady_clock::now().time_since_epoch().count() - cinematic < hold;
}
// KYTY_CUTSCENE_HOLD (default 1; 0: CinematicPlaying's window only): a cinematic counts as playing from its files' first
// read until the player moves a stick more than 1.5 s after its last read (a skip, or the play after it), or 15 minutes.
static std::atomic<int64_t> g_activity_ns {0};
static std::atomic<bool>    g_cutscene_held {false};
void NotePlayerActivity() noexcept {
	g_activity_ns.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
}
bool CutsceneHeld() noexcept {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_CUTSCENE_HOLD");
		return value == nullptr || std::strcmp(value, "0") != 0;
	}();
	const auto cinematic = g_cinematic_ns.load(std::memory_order_relaxed);
	if (!on || cinematic == 0) return CinematicPlaying();
	using namespace std::chrono;
	const auto now      = steady_clock::now().time_since_epoch().count();
	const auto activity = g_activity_ns.load(std::memory_order_relaxed);
	const bool ended    = (activity > cinematic + duration_cast<steady_clock::duration>(milliseconds(1500)).count() && activity <= now) ||
	                   now - cinematic > duration_cast<steady_clock::duration>(minutes(15)).count();
	const bool held = !ended;
	if (g_cutscene_held.exchange(held, std::memory_order_relaxed) != held) {
		std::printf("Cutscene: %s (KYTY_CUTSCENE_HOLD)\n", held ? "playing, flips at the game's own rate" : "ended (the player's input), flips as before");
		std::fflush(stdout);
	}
	return held;
}
// (cutfg) KYTY_CUTSCENE_FG (default 1): frame generation also through in-engine cutscenes (their real frames held to 60
// by SceneFreeFloor); 0: off there (frame-gen / FSR 3 ask CutsceneFgOff).
bool CutsceneFgOff() noexcept {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_CUTSCENE_FG");
		const bool  r     = value == nullptr || std::strcmp(value, "0") != 0;
		std::printf("Cutscenes: frame generation %s (KYTY_CUTSCENE_FG)\n", r ? "on, real frames held to 60" : "off");
		std::fflush(stdout);
		return r;
	}();
	return !on && CutsceneHeld();
}
bool MoviePlaying() noexcept {
	const auto last = g_movie_frame_ns.load(std::memory_order_relaxed);
	if (last == 0) return false;
	const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
	return now - last < std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::milliseconds(500)).count();
}
// The movie's cap holds 2 s after its last decoded frame (a decode stall must not let the intro burst out).
static bool MovieCapHeld() noexcept {
	const auto last = g_movie_frame_ns.load(std::memory_order_relaxed);
	if (last == 0) return false;
	const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
	return now - last < std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::milliseconds(2000)).count();
}

// KYTY_FLIP_WHEN_READY=1 (the launcher's G-SYNC without frame generation): a guest flip is presented as soon as its GPU
// work is done, not at the next virtual vblank. In this fork that is its own KYTY_VRR (VrrFlips): the same switch.
bool FlipWhenReady() noexcept {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* value = AjusteVivo::Env("KYTY_FLIP_WHEN_READY");
		const bool  r     = value != nullptr && value[0] == '1';
		if (r) {
			std::printf("Flips: presented when ready (KYTY_FLIP_WHEN_READY=1, as KYTY_VRR=1), not on vblank ticks\n");
			std::fflush(stdout);
		}
		return r;
	});
}

// KYTY_VRR=1 (a display with a variable refresh rate: G-SYNC, FreeSync; issue #221): a frame flips when it is done (the
// vblank thread looks for one every ~1 ms), at most once a vblank period (the game's flip rate and the floors above count
// in periods as well), as a PS5 does on such a display; the vblanks keep their clock. On the 60 Hz vblanks a game at 45
// fps flipped after one vblank or two by turns (16.7 or 33.3 ms on screen) while it moved its world by its own frame
// times (~22 ms): uneven motion even where the display waited for each frame. (1-1 at native 4K on 120 Hz vblanks, 89
// fps: a flip interval differed from the one before by 8.3 ms on the vblanks, by 0.9 ms with these; the same fps, and
// at the cap the same 16.67 ms.) A display of a fixed rate shows each frame at its next refresh, as before.
static bool VrrFlips() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* value = AjusteVivo::Env("KYTY_VRR");
		const bool  set   = (value != nullptr && std::atoi(value) != 0) || FlipWhenReady(); // (KYTY_FLIP_WHEN_READY: lo mismo)
		if (set) {
			std::printf("VRR flips: on (KYTY_VRR=1): each frame flips when it is done, at most %u a second\n",
			            Config::GetVblankFrequency());
			std::fflush(stdout);
		}
		return set;
	});
}

// (modo-60) 60 FPS clasico on a display whose refreshes the vblanks cannot keep to (a variable refresh rate: G-Sync /
// FreeSync on with KYTY_VRR unset; or a rate that is no multiple of 60): the VRR path by itself (each frame flips when
// done, at most one every 16.667 ms on the performance counter, reached by a spin in the last ~1.5 ms), so the display
// shows each at its time instead of the 60 Hz timer's flips landing on its refreshes unevenly. Set once by the vblank
// thread (never with KYTY_MODO60 unset). VrrNow: VrrFlips or this.
static std::atomic<bool> g_modo60_vrr {false};
static bool              VrrNow() {
    return VrrFlips() || g_modo60_vrr.load(std::memory_order_relaxed);
}
static void Modo60ToVrr(const char* why) {
	if (VrrFlips() || g_modo60_vrr.exchange(true, std::memory_order_relaxed)) return;
	std::printf("[modo-60] camino VRR: %s; cada fotograma se presenta al estar listo, como mucho uno cada 16,667 ms "
	            "(contador de rendimiento), para que el monitor lo muestre a su tiempo\n",
	            why);
	std::fflush(stdout);
}

static void NoteModo60Submit(); // (suavidad, below)
static bool PresentPaceOn();     // (suavidad, below: KYTY_PRESENT_PACE)

static uint64_t VblankPeriodTicks() {
	static const uint64_t frequency = Common::Timer::QueryPerformanceFrequency();
	return std::max<uint64_t>(frequency / std::max(Config::GetVblankFrequency(), 1u), 1);
}

// VrrFlips: the shortest time from a flip to the next for a frame with `floor` (in vblank periods, as below).
static uint64_t VrrInterval(const VideoOutConfig& cfg, int floor) {
	return static_cast<uint64_t>(std::max(floor, cfg.flip_rate) + 1) * VblankPeriodTicks();
}

// The vblanks beyond the next a frame's flip waits for since the last (IsFlipDueLocked).
// (Traído de todojuegos67-bot/kytyps5, GPL-2) As our port: movies (2 s after their last frame), in-engine cinematics,
// the title without a player (titulo60) and everything before the first world are frames at the console's 60
// (SceneFreeFloor); the launcher's rates (KYTY_FLIP_FPS, the dynamic floor, KYTY_FRAMEGEN_BASE) only in the world and
// never in a cutscene; KYTY_UNLOCK_30; a cinematic under the game's own flip rate kept at the console's time.
// `flip_rate`: the port's sceVideoOutSetFlipRate (-1: not known). Called on the vblank thread (FlipQueue).
static int FlipFloor(const Graphics::Presenter::Frame* frame, int flip_rate = -1) {
	int floor = 0;
	if (frame != nullptr) {
		const bool scene = Graphics::Presenter::IsSceneFrame(*frame);
		NoteFrameForWorld(scene && !MoviePlaying());
		const bool cutscene   = CinematicPlaying() || CutsceneHeld();
		const bool scene_free = !scene || MovieCapHeld() || cutscene || !PlayerInputSeen() || TitleWithoutPlayer();
		const bool in_world   = !MoviePlaying() && !CutsceneFgOff() && PlayerInputSeen();
		if (Graphics::Presenter::FlipRateApplies(*frame)) {
			floor = FlipRateFloor();
			if (in_world && !cutscene) {
				floor = std::max({floor, FlipFpsFloor(), g_dynamic_flip_floor.load(std::memory_order_relaxed)});
			}
		}
		if (scene_free) floor = std::max(floor, SceneFreeFloor());
		floor = std::max(floor, Unlock30Floor());
		if (Graphics::Presenter::GeneratesFrames() && in_world && !cutscene) floor = std::max(floor, FrameGenFloor());
		if (flip_rate > 0 && CinematicFlipRateEnabled() && CutsceneHeld()) floor = std::max(floor, CinematicFlipRateFloor(flip_rate));
	}
	return floor;
}

// `floor`: at least floor + 1 vblanks since the last flip (beyond the game's own flip rate).
static bool IsFlipDueLocked(const VideoOutConfig& cfg, uint64_t generation, int floor) {
	if (!cfg.opened || cfg.closing || cfg.generation != generation) {
		return false;
	}
	if (VrrNow()) { // (modo-60: or its VRR path)
		return Common::Timer::QueryPerformanceCounter() >= cfg.vrr_last + VrrInterval(cfg, floor);
	}
	if (floor > cfg.flip_rate) {
		return cfg.vblank_status.count - cfg.last_flip_vblank >= static_cast<uint64_t>(floor) + 1u;
	}
	const int interval = cfg.flip_rate + 1;

	return interval <= 1 || (cfg.vblank_status.count % static_cast<uint64_t>(interval)) == 0;
}

static bool IsValidBufferIndex(int index) {
	return index >= VIDEO_OUT_BUFFER_INDEX_BLACK && index < VIDEO_OUT_BUFFER_NUM_MAX;
}

static bool IsSpecialBufferIndex(int index) {
	return index == VIDEO_OUT_BUFFER_INDEX_BLANK || index == VIDEO_OUT_BUFFER_INDEX_BLACK;
}

static bool IsValidFlipMode(int mode) {
	return mode >= VIDEO_OUT_FLIP_MODE_VSYNC && mode <= VIDEO_OUT_FLIP_MODE_VSYNC_MULTI;
}

static int ReserveFlipRequest(VideoOutDriver::Impl& driver, int handle, int index, int flip_mode,
                              int64_t flip_arg, FlipRequestSource source, uint64_t& request_id) {
	auto* video_out = driver.Get(handle);
	if (video_out == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	if (!IsValidFlipMode(flip_mode)) {
		return VIDEO_OUT_ERROR_INVALID_VALUE;
	}
	if (!IsValidBufferIndex(index)) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}

	Common::LockGuard lock(video_out->mutex);
	if (video_out->closing ||
	    (!IsSpecialBufferIndex(index) && !video_out->buffers[index].Occupied())) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}
	if (!driver.GetFlipQueue().Reserve(*video_out, index, flip_arg, source, request_id)) {
		return VIDEO_OUT_ERROR_FLIP_QUEUE_FULL;
	}
	return OK;
}

Graphics::ImageInfo BufferAttributeGroup::ImageInfo(const VideoOutBuffer& buffer) const {
	const auto compression = Graphics::ClassifyVideoOutCompression(
	    category == VIDEO_OUT_BUFFER_ATTRIBUTE_CATEGORY_COMPRESSED, buffer.metadata_address,
	    attribute.dcc_control, attribute.dcc_cb_register_clear_color);
	if (attribute.reserved0 != 0 || attribute.aspect_ratio != 0 || attribute.width == 0 ||
	    attribute.height == 0 || attribute.width > 16384 || attribute.height > 16384 ||
	    attribute.pitch_in_pixel != 0 ||
	    (attribute.option != 0 &&
	     attribute.option != VIDEO_OUT_BUFFER_ATTRIBUTE_OPTION_STRICT_COLORIMETRY) ||
	    attribute.tiling_mode != 0 || attribute.pad0 != 0 || attribute.reserved1[0] != 0 ||
	    attribute.reserved1[1] != 0 || attribute.reserved1[2] != 0 || buffer.data_address == 0 ||
	    compression == Graphics::VideoOutCompression::Unsupported) {
		EXIT("unsupported or invalid video-out surface attributes\n");
	}
	Graphics::VideoOutPixelFormatInfo pixel_format {};
	if (!Graphics::DecodeVideoOutPixelFormat(attribute.pixel_format, pixel_format)) {
		EXIT("unsupported video-out pixel format: 0x%016" PRIx64 "\n", attribute.pixel_format);
	}
	const auto tile_mode = Graphics::Prospero::TileMode::kRenderTarget;
	const auto pitch =
	    Graphics::TileGetTexturePitch(pixel_format.guest_format, attribute.width, tile_mode);
	Graphics::TileSizeAlign total {};
	if (!Graphics::TileGetTextureTotalSize(pixel_format.guest_format, attribute.width,
	                                       attribute.height, 1, 1, tile_mode, false, total) ||
	    total.size == 0 || total.align != 65536 ||
	    (buffer.data_address & (total.align - 1u)) != 0) {
		EXIT("invalid video-out surface footprint or alignment\n");
	}
	Graphics::ImageInfo info {};
	info.data            = {buffer.data_address, total.size};
	info.pixel_format    = pixel_format.format;
	info.guest_format    = pixel_format.guest_format;
	info.type            = Graphics::Prospero::ImageType::kColor2D;
	info.extent          = {attribute.width, attribute.height, 1};
	info.resources       = {1, 1};
	info.pitch           = pitch;
	info.bytes_per_block = pixel_format.bytes_per_element;
	info.samples         = 1;
	info.tile_mode       = tile_mode;
	info.bgra16          = pixel_format.bgra16;
	info.mip_layout[0]   = {0, total.size, pitch, attribute.height};
	if (compression != Graphics::VideoOutCompression::Uncompressed) {
		info.metadata.range       = {buffer.metadata_address, 0};
		info.metadata.kind        = Graphics::ImageMetadataKind::Dcc;
		info.metadata.control     = attribute.dcc_control;
		info.metadata.compression = compression;
	}
	Graphics::ImageOps::Validate(info);
	if (!Graphics::IsSupportedVideoOutFormat(info)) {
		EXIT("unsupported normalized video-out format\n");
	}
	return info;
}

VideoOutDriver::VideoOutDriver(uint32_t width, uint32_t height, Graphics::Presenter& presenter)
    : m_impl(std::make_unique<Impl>(width, height, presenter)) {}

VideoOutDriver::~VideoOutDriver() = default;

VideoOutDriver::Impl& VideoOutDriver::State() noexcept {
	return *m_impl;
}

VideoOutDriver& VideoOutInit(uint32_t width, uint32_t height, Graphics::Presenter& presenter) {
	EXIT_IF(g_video_out_driver != nullptr);
	g_video_out_driver = std::make_unique<VideoOutDriver>(width, height, presenter);
	return *g_video_out_driver;
}

void VideoOutShutdown() {
	g_video_out_driver.reset();
}

VideoOutDriver::Impl::~Impl() {
	if (m_present_thread.joinable()) {
		m_present_thread.request_stop();
		m_present_thread.join();
	}
	for (int handle = 1; handle < VIDEO_OUT_NUM_MAX; handle++) {
		(void)Close(handle);
	}
}

void VideoOutDriver::Impl::Init(uint32_t width, uint32_t height) {
	for (auto& ctx: m_video_out_ctx) {
		ctx.width  = width;
		ctx.height = height;
	}
}

int VideoOutDriver::Impl::Open(int bus_type) {
	Common::LockGuard lock(m_mutex);

	const int handle = bus_type + 1;
	if (m_video_out_ctx[handle].opened) {
		return -1;
	}
	auto&             config = m_video_out_ctx[handle];
	Common::LockGuard config_lock(config.mutex);

	{
		Common::LockGuard event_lock(config.events->mutex);
		EXIT_IF(!config.events->flip.empty());
		EXIT_IF(!config.events->pre_vblank.empty());
		EXIT_IF(!config.events->vblank.empty());
		EXIT_IF(!config.events->output_mode.empty());
	}
	EXIT_IF(config.flip_rate != 0);
	for (const auto& buffer: config.buffers) {
		EXIT_IF(buffer.Occupied());
	}
	for (const auto& group: config.groups) {
		EXIT_IF(group.occupied);
	}

	config.closing = false;
	config.opened  = true;
	if (++config.generation == 0) {
		EXIT("video-out port generation wrapped\n");
	}
	config.output_mode               = VIDEO_OUT_OUTPUT_MODE_DEFAULT;
	config.flip_status               = VideoOutFlipStatus();
	config.flip_status.flipArg       = -1;
	config.flip_status.currentBuffer = -1;
	config.flip_status.count         = 0;
	config.pre_vblank_status         = VideoOutVblankStatus();
	config.vblank_status             = VideoOutVblankStatus();
	config.last_flip_vblank          = 0;
	config.vrr_last                  = 0;
	config.displayed_index           = -1; // (KYTY_DISPLAYED_WAIT)

	return handle;
}

bool VideoOutDriver::Impl::Close(int handle) {
	Common::LockGuard lock(m_mutex);

	if (handle <= 0 || handle >= VIDEO_OUT_NUM_MAX || !m_video_out_ctx[handle].opened) {
		return false;
	}

	auto&               config = m_video_out_ctx[handle];
	VideoOutEventQueues flip_events;
	VideoOutEventQueues pre_vblank_events;
	VideoOutEventQueues vblank_events;
	VideoOutEventQueues output_mode_events;
	{
		Common::LockGuard config_lock(config.mutex);
		if (config.closing) {
			return false;
		}
		config.opened  = false;
		config.closing = true;
		if (++config.generation == 0) {
			EXIT("video-out port generation wrapped\n");
		}
		{
			Common::LockGuard event_lock(config.events->mutex);
			flip_events        = std::move(config.events->flip);
			pre_vblank_events  = std::move(config.events->pre_vblank);
			vblank_events      = std::move(config.events->vblank);
			output_mode_events = std::move(config.events->output_mode);
		}
		config.flip_rate = 0;

		for (const auto& buffer: config.buffers) {
			if (buffer.Occupied() &&
			    (buffer.group_index >= VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX ||
			     buffer.data_address == 0 || !config.groups[buffer.group_index].occupied)) {
				EXIT("inconsistent registered video-out buffer state\n");
			}
		}
		for (auto& buffer: config.buffers) {
			buffer = VideoOutBuffer {};
		}
		for (auto& group: config.groups) {
			group = BufferAttributeGroup {};
		}
		config.vblank_cond.SignalAll();
	}

	m_flip_queue.Cancel(config);
	DeleteVideoOutEvents(flip_events, VideoOutEventKind::Flip);
	DeleteVideoOutEvents(pre_vblank_events, VideoOutEventKind::PreVblankStart);
	DeleteVideoOutEvents(vblank_events, VideoOutEventKind::Vblank);
	DeleteVideoOutEvents(output_mode_events, VideoOutEventKind::OutputMode);
	return true;
}

VideoOutConfig* VideoOutDriver::Impl::Get(int handle) {
	Common::LockGuard lock(m_mutex);
	if (handle <= 0 || handle >= VIDEO_OUT_NUM_MAX || !m_video_out_ctx[handle].opened) {
		return nullptr;
	}

	return m_video_out_ctx + handle;
}

VideoOutConfig* VideoOutDriver::Impl::Get(int handle, uint64_t& generation) {
	Common::LockGuard lock(m_mutex);
	if (handle <= 0 || handle >= VIDEO_OUT_NUM_MAX || !m_video_out_ctx[handle].opened) {
		return nullptr;
	}

	auto*             config = m_video_out_ctx + handle;
	Common::LockGuard config_lock(config->mutex);
	if (!config->opened || config->closing) {
		return nullptr;
	}
	generation = config->generation;
	return config;
}

bool VideoOutDriver::Impl::IsOpened(int handle) {
	Common::LockGuard lock(m_mutex);

	return handle > 0 && handle < VIDEO_OUT_NUM_MAX && m_video_out_ctx[handle].opened;
}

void VideoOutDriver::Impl::VblankBegin() {
	Common::LockGuard lock(m_mutex);

	for (int i = 1; i < VIDEO_OUT_NUM_MAX; i++) {
		auto& ctx = m_video_out_ctx[i];
		if (ctx.opened) {
			ctx.mutex.Lock();
			ctx.pre_vblank_status.count++;
			ctx.pre_vblank_status.processTime        = LibKernel::KernelGetProcessTime();
			ctx.pre_vblank_status.reserved           = LibKernel::KernelReadTsc();
			ctx.pre_vblank_status.processTimeCounter = LibKernel::KernelGetProcessTimeCounter();

			TriggerVideoOutEvents(ctx, VideoOutEventKind::PreVblankStart,
			                      reinterpret_cast<void*>(ctx.pre_vblank_status.count));
			ctx.mutex.Unlock();
		}
	}
}

void VideoOutDriver::Impl::VblankEnd() {
	Common::LockGuard lock(m_mutex);
	LiveCounters::Add(LiveCounters::Vblanks);

	for (int i = 1; i < VIDEO_OUT_NUM_MAX; i++) {
		auto& ctx = m_video_out_ctx[i];
		if (ctx.opened) {
			ctx.mutex.Lock();
			ctx.vblank_status.count++;
			ctx.vblank_status.processTime        = LibKernel::KernelGetProcessTime();
			ctx.vblank_status.reserved           = LibKernel::KernelReadTsc();
			ctx.vblank_status.processTimeCounter = LibKernel::KernelGetProcessTimeCounter();

			TriggerVideoOutEvents(ctx, VideoOutEventKind::Vblank,
			                      reinterpret_cast<void*>(ctx.vblank_status.count));
			ctx.vblank_cond.SignalAll();
			ctx.mutex.Unlock();
		}
	}
}

void VideoOutDriver::Impl::PresentThread(std::stop_token token) {
	const auto frequency = Common::Timer::QueryPerformanceFrequency();
	EXIT_IF(frequency == 0);

	int64_t total_wait = 0;
	// VSync on a display refreshing at a whole multiple of the vblank rate: each vblank waits for `display_per_tick` of
	// the display's (Presenter::DisplayVblanksPerTick, looked at again every 120 vblanks) instead of the timer. A display
	// whose vblanks miss that rate keeps the timer for good: with a variable (or dynamic) refresh rate they follow the
	// presents, and vblanks waiting for them would wait for the game.
	uint32_t display_per_tick = 0;
	uint64_t display_seen     = 0;
	uint32_t display_check    = 0; // vblanks until DisplayVblanksPerTick
	bool     display_refused  = false;
	uint32_t display_ticks    = 0; // the vblanks timed since display_since (their average period checked every 120)
	uint64_t display_since    = 0;
	const auto refuse_display = [&](const char* what, double ms, double expected_ms) {
		std::printf("VSync: %s %.3f ms, not %.3f ms (a variable refresh rate?): the vblanks keep their own clock\n", what, ms,
		            expected_ms);
		std::fflush(stdout);
		display_refused  = true;
		display_per_tick = 0;
		g_vsync_per_tick.store(0, std::memory_order_relaxed); // (modo-60)
		if (Modo60()) Modo60ToVrr("refresco variable (G-Sync/FreeSync)");
	};
	uint32_t modo60_no_lock = 0; // (modo-60) checks in a row without a lock to the display
	bool     pace_raised    = false; // (suavidad) this thread above the game's (KYTY_PRESENT_PACE on the VRR path)
	uint64_t ajuste_visto   = 0;     // (menu-22)
	while (!token.stop_requested()) {
		if (AjusteVivo::Cambio(ajuste_visto)) {
			// (menu-22) El menu cambio los fps, el VSync o la frame generation: el ritmo se mira de nuevo como al arrancar. Lo
			// que el modo anterior dejo puesto (atado al monitor, el camino VRR de 60 FPS clasico, la prioridad) se quita.
			display_refused  = false;
			display_per_tick = 0;
			display_check    = 0;
			display_seen     = 0;
			display_ticks    = 0;
			modo60_no_lock   = 0;
			total_wait       = 0;
			g_vsync_per_tick.store(0, std::memory_order_relaxed);
			g_modo60_vrr.store(false, std::memory_order_relaxed);
			LocalPlatform::StopDisplayVblanks();
			if (std::exchange(pace_raised, false)) LocalPlatform::MakeNormalThread();
			std::printf("[ajuste] vblanks: %u Hz, flips del juego: %s\n", Config::GetVblankFrequency(),
			            Modo60() ? "60 FPS clasico" : FlipFpsFloor() > 0 ? "fijos" : "sin tope propio");
			std::fflush(stdout);
		}
		const auto refresh = std::max(Config::GetVblankFrequency(), 1u);
		const auto period  = std::max(frequency / refresh, uint64_t {1});

		if (display_check-- == 0) {
			display_check = 120;
			// (suavidad) KYTY_PRESENT_PACE on the VRR path: this thread's releases are the grid the presents keep to; above
			// the game's threads (the weave's workers fill a 12-thread CPU), as the display's vblank thread already is.
			if (!pace_raised && PresentPaceOn() && VrrNow()) {
				pace_raised = true;
				LocalPlatform::MakeCriticalThread();
			}
			// (VrrFlips: the frames flip between the vblanks, on the timer's.)
			const uint32_t per_tick = display_refused || VrrNow() ? 0 : m_presenter.DisplayVblanksPerTick(refresh);
			// (modo-60) No lock to the display three checks running (~4 s: not the window still opening), or refused: the VRR path.
			if (Modo60() && !VrrNow()) {
				modo60_no_lock = per_tick == 0 ? modo60_no_lock + 1 : 0;
				if (display_refused || modo60_no_lock >= 3) Modo60ToVrr(display_refused ? "refresco variable (G-Sync/FreeSync)" : "monitor no multiplo de 60 Hz");
			}
			if (per_tick != display_per_tick) {
				if (per_tick != 0) {
					std::printf("VSync: the %u Hz vblanks keep to the display's (%u to one)\n", refresh, per_tick);
				} else {
					std::printf("VSync: the display changed: the vblanks keep their own clock\n");
				}
				std::fflush(stdout);
				display_per_tick = per_tick;
				g_vsync_per_tick.store(per_tick, std::memory_order_relaxed); // (modo-60)
				display_seen     = 0;
				display_ticks    = 0;
			}
		}

		const auto sleep_begin = Common::Timer::QueryPerformanceCounter();
		bool       waited      = false; // for the display's vblanks
		if (display_per_tick != 0) {
			waited = true;
			// Half a display refresh late: it has none at this rate. (The first wait: the display's thread may still be
			// starting.)
			const uint32_t interval_us = 1000000u / (refresh * display_per_tick);
			bool           ok          = true;
			uint64_t       last        = sleep_begin;
			for (uint32_t i = 0; i < display_per_tick && ok; i++) {
				const bool first = display_seen == 0;
				last             = Common::Timer::QueryPerformanceCounter();
				ok = m_presenter.WaitForDisplayVblank(display_seen, first ? 100000u : interval_us * 3 / 2);
			}
			const auto now = Common::Timer::QueryPerformanceCounter();
			const auto ms  = [&](uint64_t ticks) { return static_cast<double>(ticks) * 1000.0 / static_cast<double>(frequency); };
			if (!ok) {
				refuse_display("no vblank from the display in", ms(now - last), interval_us / 1000.0);
			} else if (display_ticks++ == 0) {
				display_since = now;
			} else if (display_ticks == 121) {
				// (Within 1%: a 59.94 Hz display keeps 60 Hz vblanks, 0.1% slower; with a variable refresh rate the
				// display waits for each present after a vblank, 3% or more.)
				const double average  = ms(now - display_since) / 120.0;
				const double expected = 1000.0 / refresh;
				if (std::abs(average - expected) > expected * 0.01) {
					refuse_display("a vblank kept to the display's took", average, expected);
				}
				display_ticks = 0;
			}
			total_wait = 0;
		}
		bool flipped_between = false; // VrrFlips: a frame flipped before this vblank
		if (!waited && total_wait > 0 && VrrNow() && !m_presenter.IsGuestPaused()) {
			// Until the vblank, a frame done meanwhile flips once due: the thread sleeps until then, else looks for one
			// every ~1 ms.
			const uint64_t deadline = sleep_begin + static_cast<uint64_t>(total_wait);
			for (uint64_t now = sleep_begin; now < deadline && !token.stop_requested();
			     now = Common::Timer::QueryPerformanceCounter()) {
				const uint64_t due = m_flip_queue.ReadyDue();
				if (due != 0 && now >= due && m_flip_queue.Flip(0, true)) {
					flipped_between = true;
					continue;
				}
				const uint64_t until = std::min(deadline, due > now ? due : now + frequency / 1000);
				if (Modo60() && due > now && until == due) {
					// (modo-60) Exactly on the 16.667 ms grid: sleep to ~1 ms before, then spin to it.
					const uint64_t margin = frequency * 3 / 2000;
					if (due - now <= margin) {
						while (Common::Timer::QueryPerformanceCounter() < due) std::this_thread::yield();
					} else {
						Common::Thread::SleepMicro(static_cast<uint32_t>(
						    std::clamp<uint64_t>((due - now - frequency / 1000) * 1000000u / frequency, 1, 1000000)));
					}
					continue;
				}
				Common::Thread::SleepMicro(
				    static_cast<uint32_t>(std::clamp<uint64_t>((until - now) * 1000000u / frequency, 1, 1000000)));
			}
		} else if (!waited && total_wait > 0) {
			const auto remaining_us =
			    (static_cast<uint64_t>(total_wait) * 1000000u + frequency - 1) / frequency;
			Common::Thread::SleepMicro(static_cast<uint32_t>(
			    std::clamp<uint64_t>(remaining_us, 1, std::numeric_limits<uint32_t>::max())));
		}
		if (token.stop_requested()) {
			break;
		}
		const auto frame_begin = Common::Timer::QueryPerformanceCounter();
		if (!waited) total_wait -= static_cast<int64_t>(frame_begin - sleep_begin);

		// The frames go to the presenter's thread (Presenter::Submit): a present waiting for the display never holds
		// up a vblank. Its idle refreshes (the last frame again, a blank one) only when it has nothing else.
		if (m_presenter.IsGuestPaused()) {
			if (m_presenter.PresentIdle()) {
				if (auto* frame = m_presenter.PrepareLastFrame(); frame != nullptr) {
					m_presenter.Submit(*frame, true);
				}
			}
			const auto frame_end = Common::Timer::QueryPerformanceCounter();
			total_wait +=
			    static_cast<int64_t>(period) - static_cast<int64_t>(frame_end - frame_begin);
			total_wait = std::max(total_wait, -static_cast<int64_t>(period));
			continue;
		}

		VblankBegin();
		// (A frame flipped since the last vblank is the newest: no idle refresh of it.)
		bool presented = m_flip_queue.Flip(0) || flipped_between;
		if (!presented && m_presenter.NeedsSystemOverlayRefresh() && m_presenter.PresentIdle()) {
			if (auto* frame = m_presenter.PrepareLastFrame(); frame != nullptr) {
				m_presenter.Submit(*frame, true);
			} else {
				uint32_t width  = 0;
				uint32_t height = 0;
				{
					Common::LockGuard lock(m_mutex);
					width  = m_video_out_ctx[0].width;
					height = m_video_out_ctx[0].height;
				}
				m_presenter.SubmitBlank(width, height, true);
			}
			presented = true;
		}
		if (!presented && total_wait < 0 && m_presenter.PresentIdle()) {
			bool     any_open = false;
			uint32_t width    = 0;
			uint32_t height   = 0;
			{
				Common::LockGuard lock(m_mutex);
				width  = m_video_out_ctx[0].width;
				height = m_video_out_ctx[0].height;
				for (int handle = 1; handle < VIDEO_OUT_NUM_MAX; handle++) {
					any_open |= m_video_out_ctx[handle].opened;
				}
			}
			if (!any_open) {
				m_presenter.SubmitBlank(width, height, true);
			}
		}
		VblankEnd();

		const auto frame_end = Common::Timer::QueryPerformanceCounter();
		total_wait += static_cast<int64_t>(period) - static_cast<int64_t>(frame_end - frame_begin);
		// A vblank late by more than a period (the thread held up) is not made up for with vblanks back to back: a burst of
		// them flipped the frames queued meanwhile at once (presents bunched), where a console's vblanks keep their rate.
		total_wait = std::max(total_wait, -static_cast<int64_t>(period));
	}
}

bool FlipQueue::Reserve(VideoOutConfig& cfg, int index, int64_t flip_arg, FlipRequestSource source,
                        uint64_t& request_id) {
	Common::LockGuard lock(m_mutex);

	if (m_requests.size() + m_cpu_requests.size() >= VIDEO_OUT_FLIP_QUEUE_CAPACITY) {
		return false;
	}
	auto& pending = source == FlipRequestSource::GpuEop ? m_requests : m_cpu_requests;

	Request r {};
	r.id         = m_next_request_id++;
	r.cfg        = &cfg;
	r.generation = cfg.generation;
	r.index      = index;
	r.flip_arg   = flip_arg;
	r.submit_ptc = LibKernel::KernelGetProcessTimeCounter();
	r.source     = source;
	r.state      = RequestState::Reserved;

	pending.push_back(r);
	request_id = r.id;
	Graphics::AntiLag::OnFlipReserved(); // (fork-weave-souls: KYTY_PAD_LATE_MS, one read paced per game frame)
	NoteModo60Submit();                  // (suavidad: KYTY_MODO60 only)

	cfg.flip_status.flipPendingNum = static_cast<int>(m_requests.size() + m_cpu_requests.size());
	cfg.flip_status.submitProcessTimeCounter = r.submit_ptc;
	if (source == FlipRequestSource::GpuEop) {
		cfg.flip_status.gcQueueNum++;
	}

	return true;
}

FlipQueue::~FlipQueue() {
	for (auto* queue: {&m_requests, &m_cpu_requests, &m_cancelled_requests}) {
		for (auto& request: *queue) {
			if (request.frame != nullptr) {
				m_presenter.Discard(*request.frame);
			}
		}
	}
}

void FlipQueue::Cancel(VideoOutConfig& cfg) {
	std::vector<Graphics::Presenter::Frame*> frames;
	m_mutex.Lock();
	while (m_processing && !m_requests.empty() && m_requests.front().cfg == &cfg) {
		m_done_cond_var.Wait(&m_mutex);
	}
	for (auto* queue: {&m_requests, &m_cpu_requests}) {
		for (auto it = queue->begin(); it != queue->end();) {
			if (it->cfg != &cfg) {
				++it;
				continue;
			}
			if (it->state == RequestState::Reserved || it->state == RequestState::Recording) {
				auto cancelled = it++;
				m_cancelled_requests.splice(m_cancelled_requests.end(), *queue, cancelled);
				continue;
			}
			if (it->state == RequestState::Presenting) {
				EXIT("video-out cancellation retained a presenting request\n");
			}
			if (it->frame != nullptr) {
				frames.push_back(it->frame);
			}
			it = queue->erase(it);
		}
	}
	m_done_cond_var.SignalAll();
	m_submit_slot_cond_var.SignalAll();
	m_submit_cond_var.SignalAll();
	m_mutex.Unlock();
	for (auto* frame: frames) {
		m_presenter.Discard(*frame);
	}
	Common::LockGuard lock(cfg.mutex);
	cfg.flip_status.flipPendingNum = 0;
	cfg.flip_status.gcQueueNum     = 0;
}

// KYTY_LOW_LATENCY=1 (off by default): a frame's flip is prepared only once the frames before it that wait for a vblank
// were shown. A game faster than the display otherwise keeps about two frames queued (~30 ms from its flip to the
// present at 60 Hz); held to one, input shows a frame sooner, but a frame late for its vblank is no longer covered by
// a queued one. (At most 50 ms: a paused or closing port does not hold the GPU thread.)
static bool LowLatency() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* value = AjusteVivo::Env("KYTY_LOW_LATENCY");
		return value != nullptr && std::atoi(value) != 0;
	});
}

void FlipQueue::Prepare(uint64_t request_id, Graphics::CommandBuffer& buffer) {
	VideoOutConfig* cfg        = nullptr;
	uint64_t        generation = 0;
	int             index      = 0;
	{
		Common::LockGuard lock(m_mutex);
		if (LowLatency()) {
			const auto waiting = [&] {
				return std::any_of(m_requests.begin(), m_requests.end(), [&](const auto& r) {
					return r.id < request_id && (r.state == RequestState::Ready || r.state == RequestState::Presenting);
				});
			};
			const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(50);
			while (waiting()) {
				const auto now = std::chrono::steady_clock::now();
				if (now >= until) break;
				m_done_cond_var.WaitFor(&m_mutex,
				                        static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::microseconds>(until - now).count()));
			}
		}
		auto request = std::find_if(m_requests.begin(), m_requests.end(),
		                            [request_id](const auto& r) { return r.id == request_id; });
		if (request == m_requests.end()) {
			auto pending = std::find_if(m_cpu_requests.begin(), m_cpu_requests.end(),
			                            [request_id](const auto& r) { return r.id == request_id; });
			if (pending == m_cpu_requests.end()) {
				auto cancelled =
				    std::find_if(m_cancelled_requests.begin(), m_cancelled_requests.end(),
				                 [request_id](const auto& r) { return r.id == request_id; });
				if (cancelled == m_cancelled_requests.end() ||
				    cancelled->state != RequestState::Reserved) {
					EXIT("cannot prepare video-out request id=%" PRIu64 "\n", request_id);
				}
				cancelled->state = RequestState::Recording;
				return;
			}
			request = m_requests.insert(m_requests.end(), *pending);
			m_cpu_requests.erase(pending);
		}
		if (request->state != RequestState::Reserved) {
			EXIT("cannot prepare video-out request id=%" PRIu64 "\n", request_id);
		}
		request->state = RequestState::Recording;
		cfg            = request->cfg;
		generation     = request->generation;
		index          = request->index;
	}

	const bool          special = IsSpecialBufferIndex(index);
	Graphics::ImageInfo source_info;
	uint32_t            width   = 0;
	uint32_t            height  = 0;
	bool                current = false;
	bool                hdr     = false;
	{
		Common::LockGuard lock(cfg->mutex);
		current = cfg->opened && !cfg->closing && cfg->generation == generation;
		if (current) {
			if (special) {
				width  = cfg->width;
				height = cfg->height;
			} else {
				const auto& surface = cfg->buffers[index];
				if (!surface.Occupied()) {
					EXIT("cannot prepare flip from an unregistered surface, id=%" PRIu64
					     " index=%d\n",
					     request_id, index);
				}
				if (surface.group_index >= VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX ||
				    !cfg->groups[surface.group_index].occupied) {
					EXIT("video-out surface references an unavailable attribute group, id=%" PRIu64
					     " index=%d group=%d\n",
					     request_id, index, surface.group_index);
				}
				const auto& group = cfg->groups[surface.group_index];
				source_info       = group.ImageInfo(surface);
				hdr               = Graphics::IsHdrVideoOutPixelFormat(group.attribute.pixel_format);
			}
		}
	}
	if (!current) {
		Common::LockGuard lock(m_mutex);
		const auto        request =
		    std::find_if(m_requests.begin(), m_requests.end(),
		                 [request_id](const auto& r) { return r.id == request_id; });
		if (request != m_requests.end()) {
			m_cancelled_requests.splice(m_cancelled_requests.end(), m_requests, request);
		}
		return;
	}
	static std::atomic_flag hdr_warned;
	if (hdr && !m_presenter.IsHdrSupported() && !hdr_warned.test_and_set(std::memory_order_relaxed)) {
		std::printf("warning: the game outputs HDR (PQ) frames without an HDR10 swapchain; shown unconverted\n");
		std::fflush(stdout);
	}
	Graphics::Presenter::Frame* frame = nullptr;
	if (special) {
		frame = &m_presenter.PrepareBlankFrame(width, height, index == VIDEO_OUT_BUFFER_INDEX_BLACK,
		                                       &buffer);
	} else {
		frame = &m_presenter.PrepareFrame(buffer, source_info, hdr);
	}

	Common::LockGuard lock(m_mutex);
	Request*          prepared = nullptr;
	if (const auto request =
	        std::find_if(m_requests.begin(), m_requests.end(),
	                     [request_id](const auto& r) { return r.id == request_id; });
	    request != m_requests.end()) {
		prepared = &*request;
	} else if (const auto cancelled =
	               std::find_if(m_cancelled_requests.begin(), m_cancelled_requests.end(),
	                            [request_id](const auto& r) { return r.id == request_id; });
	           cancelled != m_cancelled_requests.end()) {
		prepared = &*cancelled;
	}
	if (prepared == nullptr || prepared->state != RequestState::Recording ||
	    prepared->frame != nullptr) {
		EXIT("video-out request changed while recording, id=%" PRIu64 "\n", request_id);
	}
	prepared->frame = frame;
}

void FlipQueue::Complete(uint64_t request_id) {
	m_mutex.Lock();
	auto request = std::find_if(m_requests.begin(), m_requests.end(),
	                            [request_id](const auto& r) { return r.id == request_id; });
	if (request != m_requests.end()) {
		if (request->state != RequestState::Recording || request->frame == nullptr) {
			m_mutex.Unlock();
			EXIT("completed GPU flip has no prepared recording, id=%" PRIu64 "\n", request_id);
		}
		request->state    = RequestState::Ready;
		request->done_qpc = Common::Timer::QueryPerformanceCounter();
		m_submit_cond_var.Signal();
		m_mutex.Unlock();
		return;
	}
	auto cancelled = std::find_if(m_cancelled_requests.begin(), m_cancelled_requests.end(),
	                              [request_id](const auto& r) { return r.id == request_id; });
	if (cancelled == m_cancelled_requests.end() || cancelled->state != RequestState::Recording) {
		m_mutex.Unlock();
		EXIT("completed GPU flip has no prepared recording, id=%" PRIu64 "\n", request_id);
	}
	auto* frame = cancelled->frame;
	m_cancelled_requests.erase(cancelled);
	m_done_cond_var.SignalAll();
	m_mutex.Unlock();
	if (frame != nullptr) {
		m_presenter.Discard(*frame);
	}
}

void FlipQueue::WaitForSubmitSlot() {
	Common::LockGuard lock(m_mutex);
	while (m_requests.size() + m_cpu_requests.size() >= VIDEO_OUT_FLIP_QUEUE_CAPACITY) {
		if (m_requests.empty()) {
			EXIT("video-out queue is saturated by CPU flips queued behind the current EOP\n");
		}
		m_submit_slot_cond_var.Wait(&m_mutex);
	}
}

// (fork-weave-souls, traído de todojuegos67-bot/kytyps5, GPL-2: nuestro port) KYTY_DISPLAYED_WAIT (apagado por defecto;
// el lanzador pone 1 en los modos Souls de FG fija 30x2 / 40x2 / 45x2; 1: con un suelo de flips de 10 ms o más, 2:
// siempre): el WAIT_FLIP_DONE del juego (WaitUntilSafeForRendering) espera también mientras su búfer está en pantalla,
// hasta que un flip posterior ya en cola lo sustituye: el "safe for rendering" de la consola. Sin ello el juego (2
// búferes, CRenderDisplay::RegisterFlip) iba un flip por delante y con 2 flips en cola; su lectura del mando
// (KYTY_PAD_LATE_MS) se colocaba contra otro hueco y la cadencia de los reales salía 25 / 44 ms. Nunca espera un flip que
// no está en cola (sin bloqueo mutuo), como mucho 200 ms. Fuera de esos modos no hace nada (la variable no está).
static int DisplayedWaitMode() {
	static AjusteVivo::Cache<int> mode;
	return AjusteVivo::Leer(mode, []() -> int {
		const char* v = AjusteVivo::Env("KYTY_DISPLAYED_WAIT");
		const int   m = v != nullptr ? std::clamp(std::atoi(v), 0, 2) : 0;
		if (m != 0) {
			std::printf("[modo-fijo] KYTY_DISPLAYED_WAIT=%d: el bufer del juego queda libre cuando otro flip lo sustituye en "
			            "pantalla, como en la consola (%s)\n",
			            m, m == 1 ? "con un suelo de flips de 10 ms o mas" : "siempre");
			std::fflush(stdout);
		}
		return m;
	});
}

namespace {
struct DisplayedWaitStats {
	std::chrono::steady_clock::time_point start {};
	uint32_t                              waits = 0, timeouts = 0, free = 0, unreplaced = 0;
	double                                sum_ms = 0.0, max_ms = 0.0;
	bool                                  first_logged = false;
};
DisplayedWaitStats g_displayed_wait; // under FlipQueue's m_mutex
// ([modo-fijo]) The displayed wait's sum and count for the [modo-fijo] line (taken there).
std::atomic<uint64_t> g_modo_fijo_wait_us {0};
std::atomic<uint32_t> g_modo_fijo_waits {0};

// [modo-fijo] (only with KYTY_FLIP_FPS): every 5 s, on the vblank thread at each released flip of the game's 3D view under
// the fixed rate: ms between real flips (mean, max, how many over 1.5 periods), shown frames a second and the waits.
struct ModoFijoStats {
	std::chrono::steady_clock::time_point start {}, last {};
	uint32_t                              flips = 0, gaps = 0, over = 0;
	double                                sum_ms = 0.0, max_ms = 0.0;
	uint64_t                              generated_start = 0;
};
ModoFijoStats g_modo_fijo; // vblank thread only
} // namespace

// The GPU thread's WAIT_FLIP_DONE: until no flip of that buffer is pending. Not the CPU flips (m_cpu_requests): one
// leaves there only when this thread runs its flip preparation (GuestGpu::SubmitFlipPreparation), which is queued behind
// the command buffer waiting here (VideoOutSubmitFlip reserves the flip before it enqueues the preparation, and the
// GPU thread runs behind the game), so waiting for one never ended: the GPU thread waited for itself and the game froze
// (at the Sony intro of Demon's Souls, about 1 boot in 3 on some builds). On the console a CPU flip is no work of the
// GPU queue that waits.
//
// `pending` / `serve`: the guest commands queued for the GPU thread meanwhile run here, the lock released. A game thread's
// unmap, map or readback fault waits for that thread, which sat here for the rest of the frame: at a loading screen ~0.5
// ms an unmap on average, 5-7 ms of the loading job thread's time a frame. (The flag is set before the queue is looked at,
// and InterruptWait reads it after its command was queued: one of the two sees the other; the queue is looked at again
// under the lock, which InterruptWait takes to signal.)
void FlipQueue::Wait(VideoOutConfig& cfg, int index, bool (*pending)(), void (*serve)()) {
	Common::LockGuard lock(m_mutex);

	auto has_request = [this, &cfg, index] {
		auto matches = [&cfg, index](const auto& r) { return r.cfg == &cfg && r.index == index; };
		return std::any_of(m_requests.begin(), m_requests.end(), matches);
	};
	while (has_request()) {
		if (serve != nullptr) {
			m_serving_wait.store(true, std::memory_order_seq_cst);
			if (pending()) {
				m_mutex.Unlock();
				serve();
				m_mutex.Lock();
				continue;
			}
		}
		m_done_cond_var.Wait(&m_mutex);
	}

	// (fork-weave-souls) KYTY_DISPLAYED_WAIT (DisplayedWaitMode): on screen and a later flip of this port queued that will
	// replace it (else nothing would: no wait); at most 200 ms.
	const int mode = DisplayedWaitMode();
	if (mode != 0 && !(mode == 1 && m_min_flip_ms < 10.0)) {
		auto replacing = [this, &cfg, index] {
			auto other = [&cfg, index](const auto& r) { return r.cfg == &cfg && r.index != index; };
			return std::any_of(m_requests.begin(), m_requests.end(), other) ||
			       std::any_of(m_cpu_requests.begin(), m_cpu_requests.end(), other);
		};
		auto& s   = g_displayed_wait;
		auto  now = std::chrono::steady_clock::now();
		if (s.start == std::chrono::steady_clock::time_point {}) s.start = now;
		if (cfg.displayed_index != index) {
			s.free++;
		} else if (!replacing()) {
			s.unreplaced++;
		} else {
			if (!s.first_logged) {
				s.first_logged = true;
				std::printf("[displayed-wait] primera: bufer %d en pantalla; espera al siguiente flip (suelo %.1f ms)\n", index,
				            m_min_flip_ms);
				std::fflush(stdout);
			}
			const auto begin     = now;
			const auto until     = begin + std::chrono::milliseconds(200);
			bool       timed_out = false;
			while (cfg.displayed_index == index && replacing()) {
				now = std::chrono::steady_clock::now();
				if (now >= until) {
					timed_out = true;
					break;
				}
				if (serve != nullptr) {
					m_serving_wait.store(true, std::memory_order_seq_cst);
					if (pending()) {
						m_mutex.Unlock();
						serve();
						m_mutex.Lock();
						continue;
					}
				}
				m_done_cond_var.WaitFor(&m_mutex, static_cast<uint32_t>(
				                                      std::chrono::duration_cast<std::chrono::microseconds>(until - now).count()));
			}
			now             = std::chrono::steady_clock::now();
			const double ms = std::chrono::duration<double, std::milli>(now - begin).count();
			s.waits++;
			s.sum_ms += ms;
			s.max_ms = std::max(s.max_ms, ms);
			if (timed_out) s.timeouts++;
			g_modo_fijo_wait_us.fetch_add(static_cast<uint64_t>(ms * 1000.0), std::memory_order_relaxed);
			g_modo_fijo_waits.fetch_add(1, std::memory_order_relaxed);
		}
		if (now - s.start >= std::chrono::seconds(5)) {
			std::printf("[displayed-wait] 5 s: %u esperas (media %.1f ms, max %.1f), %u agotadas; %u buferes ya fuera de "
			            "pantalla, %u en pantalla sin flip posterior en cola; suelo %.1f ms\n",
			            s.waits, s.waits ? s.sum_ms / s.waits : 0.0, s.max_ms, s.timeouts, s.free, s.unreplaced, m_min_flip_ms);
			std::fflush(stdout);
			s       = DisplayedWaitStats {.first_logged = s.first_logged};
			s.start = now;
		}
	}
	if (serve != nullptr) m_serving_wait.store(false, std::memory_order_relaxed);
}

void FlipQueue::InterruptWait() {
	if (!m_serving_wait.load(std::memory_order_seq_cst)) return;
	Common::LockGuard lock(m_mutex);
	m_done_cond_var.SignalAll();
}

// VrrFlips: when the frame at the front, done, may flip (a performance counter; 0: none is done).
uint64_t FlipQueue::ReadyDue() {
	VideoOutConfig*                    cfg   = nullptr;
	const Graphics::Presenter::Frame*  frame = nullptr;
	int                                floor = 0;
	{
		Common::LockGuard lock(m_mutex);
		if (m_processing || m_requests.empty() || m_requests.front().state != RequestState::Ready) return 0;
		cfg   = m_requests.front().cfg;
		frame = m_requests.front().frame;
		floor = FlipFloor(frame); // (sin la cadencia del juego: se lee abajo, bajo el cerrojo del puerto)
	}
	Common::LockGuard lock(cfg->mutex);
	floor = std::max(floor, FlipFloor(frame, cfg->flip_rate));
	return std::max<uint64_t>(cfg->vrr_last + VrrInterval(*cfg, floor), 1);
}

static bool FlipTimesWanted() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* value = AjusteVivo::Env("KYTY_FLIP_TIMES");
		return VrrFlips() || (value != nullptr && std::atoi(value) != 0);
	});
}

void FlipQueue::NoteFlip(uint64_t now, uint64_t done, bool between_vblanks) {
	static const double ms_per_tick = 1000.0 / static_cast<double>(Common::Timer::QueryPerformanceFrequency());
	auto&               t           = m_times;
	if (t.since == 0) t.since = now;
	t.flips++;
	t.between += between_vblanks ? 1 : 0;
	const uint64_t wait = done != 0 && now > done ? now - done : 0;
	t.wait_ticks += wait;
	t.wait_max = std::max(t.wait_max, wait);
	// (Not across a pause or a load: 100 ms or more.)
	if (const double interval = static_cast<double>(now - t.last) * ms_per_tick; t.last != 0 && interval < 100.0) {
		t.intervals_ms.push_back(static_cast<float>(interval));
	}
	t.last = now;
	const double seconds = static_cast<double>(now - t.since) * ms_per_tick / 1000.0;
	if (seconds < 30.0) return;
	// How evenly: the median interval, and how much an interval differs from the one before (the median and the 90th
	// percentile: a frame on screen 16.7 ms, then 33.3, differs by 16.7; a hitch only moves the high end).
	auto&      all      = t.intervals_ms;
	const auto quantile = [](std::vector<float>& values, double q) {
		if (values.empty()) return 0.0;
		const auto at = values.begin() + static_cast<std::ptrdiff_t>(q * static_cast<double>(values.size() - 1));
		std::nth_element(values.begin(), at, values.end());
		return static_cast<double>(*at);
	};
	std::vector<float> changes;
	changes.reserve(all.size());
	for (size_t i = 1; i < all.size(); i++)
		changes.push_back(std::abs(all[i] - all[i - 1]));
	const double change = quantile(changes, 0.5), change90 = quantile(changes, 0.9), median = quantile(all, 0.5);
	std::printf("Flips: %.0f s: %llu frames (%llu between vblanks), done to flip %.2f ms on average (at most %.1f ms), "
	            "flipped every %.2f ms (median), changing by %.2f ms from one to the next (median; 90%%: %.2f ms)\n",
	            seconds, static_cast<unsigned long long>(t.flips), static_cast<unsigned long long>(t.between),
	            static_cast<double>(t.wait_ticks) * ms_per_tick / static_cast<double>(t.flips),
	            static_cast<double>(t.wait_max) * ms_per_tick, median, change, change90);
	std::fflush(stdout);
	all.clear();
	t.since = t.last = now;
	t.flips = t.between = t.wait_ticks = t.wait_max = 0;
}

// (Traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_FG_PACING (default on with frame generation; 0: off, as the launcher
// sets it): below the flip floor the real frames landed on the vblank grid wherever they finished (35-55 fps: present
// interval sd 2-7 ms), a judder frame generation multiplies. Each 3D flip is then released at the last release + a
// smoothed target with a precise wait. The target follows the frame cost + 4 %, in [floor, 1/20 s]; it engages above
// floor + 5 % and lets go below floor + 1 %. Not with the fork's VRR flips (they already flip when done). Only flips
// wait: the game's clock is untouched. Times in performance-counter seconds (the request's done_qpc).
namespace {
struct FgPacing {
	bool     active       = false;
	double   cost         = 0.0; // smoothed frame cost, s
	double   target       = 0.0; // release interval while active, s
	double   last_ready   = 0.0;
	double   last_release = 0.0;
	double   stats_start  = 0.0;
	uint32_t n            = 0;
	double   sum = 0.0, sum2 = 0.0;
	uint64_t decided_id = 0;
	bool     paced      = false;
};
FgPacing g_fg_pacing; // (FlipQueue::Flip runs on the vblank thread only)
} // namespace

static double QpcSeconds(uint64_t qpc) {
	static const double frequency = static_cast<double>(Common::Timer::QueryPerformanceFrequency());
	return static_cast<double>(qpc) / frequency;
}

static bool FgPacingEnabled() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_FG_PACING");
		const bool  r     = value == nullptr || value[0] != '0';
		std::printf("[pacing] KYTY_FG_PACING: %s\n", r ? "on (real frames below the floor evenly spaced with frame generation)" : "off");
		std::fflush(stdout);
		return r;
	}();
	return on;
}

static void FgPacingReset() {
	g_fg_pacing.active     = false;
	g_fg_pacing.cost       = 0.0;
	g_fg_pacing.last_ready = 0.0;
}

static bool FgPacingWanted(const Graphics::Presenter::Frame& frame) {
	return Graphics::Presenter::GeneratesFrames() && !VrrFlips() && FgPacingEnabled() && Graphics::Presenter::IsSceneFrame(frame) &&
	       Graphics::Presenter::FlipRateApplies(frame) && !MoviePlaying() && !CinematicPlaying() && !CutsceneHeld() && PlayerInputSeen();
}

static bool FgPacingUpdate(double ready, double floor_interval) {
	auto& p = g_fg_pacing;
	if (!p.active) {
		const double sample = p.last_ready > 0.0 ? std::clamp(ready - p.last_ready, 0.0, 0.1) : floor_interval;
		if (p.cost <= 0.0) p.cost = floor_interval;
		p.cost += (sample - p.cost) * 0.25;
		p.last_ready = ready;
		if (p.cost * 1.04 > floor_interval * 1.05) {
			p.active = true;
			p.target = std::clamp(p.cost * 1.04, floor_interval, 1.0 / 20.0);
		}
		return p.active;
	}
	p.last_ready       = ready;
	const double slack = p.last_release + p.target - ready; // > 0: early
	if (slack < 0.0) {
		p.target += std::min(-slack, 0.1) * 0.75;
	} else if (slack > p.target * 0.04) {
		p.target -= (slack - p.target * 0.04) * 0.5;
	}
	p.target = std::clamp(p.target, floor_interval, 1.0 / 20.0);
	p.cost   = p.target / 1.04;
	if (p.target < floor_interval * 1.01) {
		p.active = false;
		p.cost   = floor_interval;
		std::printf("[pacing] off: real frames at the floor (%.1f fps), vblank grid\n", 1.0 / floor_interval);
		std::fflush(stdout);
	}
	return p.active;
}

static void FgPacingNoteRelease(double now) {
	auto& p = g_fg_pacing;
	if (p.paced && p.last_release > 0.0 && now - p.last_release < 0.1) {
		const double iv = now - p.last_release;
		p.n++;
		p.sum += iv;
		p.sum2 += iv * iv;
	}
	p.last_release = now;
	if (p.stats_start <= 0.0) p.stats_start = now;
	if (now - p.stats_start >= 1.0) {
		if (p.n > 0) {
			const double mean = p.sum / p.n;
			const double sd   = std::sqrt(std::max(0.0, p.sum2 / p.n - mean * mean));
			std::printf("[pacing] target %.2f ms (real %.1f fps), sd %.2f ms\n", p.target * 1000.0, 1.0 / mean, sd * 1000.0);
			std::fflush(stdout);
		}
		p.stats_start = now;
		p.n           = 0;
		p.sum = p.sum2 = 0.0;
	}
}

// Under cfg.mutex (released while it waits within a vblank of the release). Returns whether the flip is due now.
static bool FgPacingFlip(VideoOutConfig& cfg, uint64_t id, uint64_t done_qpc, int floor, bool due) {
	auto&          p         = g_fg_pacing;
	const uint32_t vblank_hz = std::max(Config::GetVblankFrequency(), 1u);
	if (p.decided_id != id) {
		p.decided_id = id;
		const double ready = done_qpc != 0 ? QpcSeconds(done_qpc) : QpcSeconds(Common::Timer::QueryPerformanceCounter());
		p.paced = FgPacingUpdate(ready, std::max(static_cast<double>(floor + 1) / vblank_hz, 1.0 / 60.0));
	}
	if (!p.paced) {
		if (due) FgPacingNoteRelease(QpcSeconds(Common::Timer::QueryPerformanceCounter()));
		return due;
	}
	const double release = p.last_release + p.target;
	double       now     = QpcSeconds(Common::Timer::QueryPerformanceCounter());
	const auto   open    = [&cfg] { return cfg.opened && !cfg.closing; };
	if (now + 1.0 / vblank_hz < release || !open()) return false;
	if (now < release) {
		cfg.mutex.Unlock();
		const double wait = release - now;
		if (wait > 0.0007) std::this_thread::sleep_for(std::chrono::duration<double>(wait - 0.0005));
		while (QpcSeconds(Common::Timer::QueryPerformanceCounter()) < release) std::this_thread::yield();
		cfg.mutex.Lock();
		if (!open()) return false;
		now = QpcSeconds(Common::Timer::QueryPerformanceCounter());
	}
	FgPacingNoteRelease(now);
	return true;
}

// (fork-weave-souls) [modo-fijo]: see ModoFijoStats. `fixed`: a game-view flip held to KYTY_FLIP_FPS.
static void NoteModoFijo(bool fixed, double period_ms) {
	auto&      m   = g_modo_fijo;
	const auto now = std::chrono::steady_clock::now();
	if (m.start == std::chrono::steady_clock::time_point {}) {
		m.start           = now;
		m.generated_start = Graphics::FrameGen::GeneratedPresents();
	}
	if (fixed) {
		if (m.last != std::chrono::steady_clock::time_point {}) {
			const double ms = std::chrono::duration<double, std::milli>(now - m.last).count();
			if (ms < 500.0) { // (a load or a minimised window is no cadence)
				m.gaps++;
				m.sum_ms += ms;
				m.max_ms = std::max(m.max_ms, ms);
				if (ms > 1.5 * period_ms) m.over++;
			}
		}
		m.flips++;
		m.last = now;
	} else {
		m.last = {};
	}
	const double secs = std::chrono::duration<double>(now - m.start).count();
	if (secs < 5.0) return;
	const uint64_t gen   = Graphics::FrameGen::GeneratedPresents();
	const uint64_t gen_d = gen >= m.generated_start ? gen - m.generated_start : 0;
	const uint32_t waits = g_modo_fijo_waits.exchange(0, std::memory_order_relaxed);
	const double   wait  = static_cast<double>(g_modo_fijo_wait_us.exchange(0, std::memory_order_relaxed)) / 1000.0;
	double pad_ms = 0.0;
	const uint32_t pad_n = Graphics::AntiLag::TakePadLateSleeps(pad_ms);
	std::printf("[modo-fijo] %.1f s: reales %.1f/s, ms entre reales media %.2f max %.2f (periodo %.2f), %u de %u por encima de "
	            "1,5 periodos | mostrados %.1f/s | espera aplicada: pantalla %u (media %.1f ms), mando %u (media %.1f ms)\n",
	            secs, m.flips / secs, m.gaps ? m.sum_ms / m.gaps : 0.0, m.max_ms, period_ms, m.over, m.gaps,
	            (static_cast<double>(m.flips) + static_cast<double>(gen_d)) / secs, waits, waits ? wait / waits : 0.0, pad_n,
	            pad_n ? pad_ms / pad_n : 0.0);
	std::fflush(stdout);
	const auto last = m.last;
	m               = ModoFijoStats {};
	m.start         = now;
	m.last          = last;
	m.generated_start = gen;
}

// (modo-60) [modo-60] every 10 s (KYTY_MODO60 only), on the vblank thread at each released flip: the ms between the game's
// 3D frames in the world (mean, max, how many outside 16.67 +- 1 ms), real fps, how the vblanks keep time and the waits
// (KYTY_DISPLAYED_WAIT's and the pad-late read's). Menus, movies, cutscenes and loads (or a gap over 500 ms) not counted.
// (modo-60) The presents (swapchain.cpp Swapchain::Present, after each vkQueuePresentKHR): |dt - 16.667| between them,
// sum and max in microseconds, for the [modo-60] line. Gaps over 100 ms (loads, a pause) not counted.
// (suavidad) The deviations kept as well in 25 us bins (0-20 ms; the last bin: more), for the p99 of the line. A writer
// adds with relaxed atomics; the vblank thread takes and empties them every 10 s (a sample landing in between goes to
// the next line).
namespace {
constexpr uint32_t kDevBins = 800;
struct DevStats {
	std::atomic<uint64_t>                        last {0}, sum_us {0};
	std::atomic<uint32_t>                        max_us {0}, n {0}, out {0};
	std::array<std::atomic<uint32_t>, kDevBins + 1> bins {};
	void Add(double dev_ms) {
		const auto dev_us = static_cast<uint32_t>(std::min(dev_ms, 1e6) * 1000.0);
		sum_us.fetch_add(dev_us, std::memory_order_relaxed);
		n.fetch_add(1, std::memory_order_relaxed);
		if (dev_us > 1000) out.fetch_add(1, std::memory_order_relaxed);
		bins[std::min<uint32_t>(kDevBins, dev_us / 25)].fetch_add(1, std::memory_order_relaxed);
		uint32_t prev = max_us.load(std::memory_order_relaxed);
		while (dev_us > prev && !max_us.compare_exchange_weak(prev, dev_us, std::memory_order_relaxed)) {
		}
	}
	// |interval - 16.667| from the counter `now` (gaps over 100 ms, or 50 ms with `short_gap`, not counted).
	void AddInterval(uint64_t now, bool short_gap = false) {
		static const uint64_t freq = Common::Timer::QueryPerformanceFrequency();
		const uint64_t        prev = last.exchange(now, std::memory_order_relaxed);
		if (prev == 0 || now <= prev || freq == 0) return;
		const double ms = static_cast<double>(now - prev) * 1000.0 / static_cast<double>(freq);
		if (ms > (short_gap ? 50.0 : 100.0)) return;
		Add(std::abs(ms - 1000.0 / 60.0));
	}
	struct Taken {
		uint32_t n = 0, out = 0;
		double   mean = 0.0, max = 0.0, p99 = 0.0;
	};
	Taken Take() {
		Taken t;
		t.n             = n.exchange(0, std::memory_order_relaxed);
		const auto sum  = sum_us.exchange(0, std::memory_order_relaxed);
		t.max           = max_us.exchange(0, std::memory_order_relaxed) / 1000.0;
		t.out           = out.exchange(0, std::memory_order_relaxed);
		t.mean          = t.n ? static_cast<double>(sum) / t.n / 1000.0 : 0.0;
		uint64_t total  = 0;
		std::array<uint32_t, kDevBins + 1> h {};
		for (uint32_t i = 0; i <= kDevBins; i++) total += (h[i] = bins[i].exchange(0, std::memory_order_relaxed));
		const uint64_t want = (total * 99 + 99) / 100; // the bin holding the 99th percentile
		uint64_t       seen = 0;
		for (uint32_t i = 0; i <= kDevBins && total != 0; i++) {
			seen += h[i];
			if (seen >= want) {
				t.p99 = std::min(t.max, (i + 1) * 0.025); // the bin's upper edge (never above the max)
				break;
			}
		}
		return t;
	}
};
DevStats g_m60_after;  // after each vkQueuePresentKHR returned (the [modo-60] figure since da2247a01)
DevStats g_m60_before; // just before the call: the moment the frame goes to the display (its GPU work done)
DevStats g_m60_game;   // the game's flip submissions (FlipQueue::Reserve): its own frame loop, what its clock steps by
} // namespace

void NoteModo60Present(uint64_t before_qpc) noexcept {
	if (!Modo60()) return;
	g_m60_after.AddInterval(Common::Timer::QueryPerformanceCounter());
	if (before_qpc != 0) g_m60_before.AddInterval(before_qpc);
}

// (suavidad) KYTY_PRESENT_PACE: see videoOut.h. Measured (log 20261220-213620-557, 60 FPS clasico, 4K 240 Hz G-Sync, the
// VRR path): in 10 s windows with every flip released on the 16.667 ms grid (frametime max 16.67-16.76 ms) the presents
// still differed from 16.667 ms by 0.32-0.56 ms on average, 2.5-6 ms at most, 13-76 of 601 by more than 1 ms: the
// presenter's thread copies the frame into the swapchain image on the graphics queue after the flip, behind the game's
// next frame already queued there, waits for that copy and only then presents (Presenter::Present). That wait is what
// varied. Held to anchor + D (D: the 97th percentile of the recent waits + 0.15 ms, 0.3-4 ms, moving at most +0.25 / -0.02
// ms a frame), each present leaves a fixed time after its grid point; one later than D goes at once (counted "tarde").
static bool PresentPaceOn() {
	static AjusteVivo::Cache<bool> on;
	return AjusteVivo::Leer(on, []() -> bool {
		const char* v = AjusteVivo::Env("KYTY_PRESENT_PACE");
		const bool  r = v != nullptr && v[0] != '\0' ? v[0] != '0' : Modo60();
		if (r) {
			std::printf("[suavidad] KYTY_PRESENT_PACE=1: con el camino VRR y sin frame generation, cada present sale a una distancia "
			            "fija de su punto de la rejilla (D adaptativa 0,3-4 ms tras la copia en la GPU), hilos de vblank y del "
			            "presentador por encima de los del juego; KYTY_PRESENT_PACE=0: como antes\n");
			std::fflush(stdout);
		}
		return r;
	});
}
bool PresentPaceWanted() noexcept {
	return PresentPaceOn();
}
static bool PresentPaceActive() {
	return PresentPaceOn() && VrrNow() && !Graphics::Presenter::GeneratesFrames();
}

namespace {
uint64_t g_pace_anchor = 0; // vblank thread only: FlipQueue::Flip sets it, Presenter::Submit takes it
struct PresentPacer {   // the presenter's thread only (PresentPaceHold)
	std::array<float, 240> ready {};   // ms from the anchor to the frame's GPU copy done, the last 240
	std::array<float, 120> over {};    // ms the timer woke after it was asked to, the last 120
	uint32_t               ready_n = 0, ready_i = 0, over_n = 0, over_i = 0, since = 0;
	double                 d_ms = 2.0, target_ms = 2.0, margin_ms = 1.0;
	bool                   raised = false;
};
PresentPacer          g_pacer;
std::atomic<uint32_t> g_pace_holds {0}, g_pace_late {0}, g_pace_seen {0}, g_pace_d_us {0}, g_pace_margin_us {0};
std::atomic<uint64_t> g_pace_hold_us {0}, g_pace_late_us {0};
DevStats              g_pace_ready; // (Add: the wait itself, not a deviation)

inline void CpuPause() {
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
	_mm_pause();
#endif
}
float Quantile(const float* values, uint32_t n, double q) {
	std::array<float, 240> copy {};
	n = std::min<uint32_t>(n, static_cast<uint32_t>(copy.size()));
	std::copy(values, values + n, copy.begin());
	const auto at = copy.begin() + static_cast<std::ptrdiff_t>(q * static_cast<double>(n - 1));
	std::nth_element(copy.begin(), at, copy.begin() + n);
	return *at;
}
} // namespace

uint64_t PresentPaceTakeAnchor() noexcept {
	return std::exchange(g_pace_anchor, 0);
}

// (menu-22) El hilo del presentador, tras un cambio de ajustes: sin KYTY_PRESENT_PACE, a su prioridad de siempre.
void PresentPaceSoltar() noexcept {
	if (!PresentPaceOn() && std::exchange(g_pacer.raised, false)) LocalPlatform::MakeNormalThread();
}

void PresentPaceHold(uint64_t anchor) noexcept {
	if (anchor == 0 || !PresentPaceActive()) return;
	auto& p = g_pacer;
	static uint64_t ajuste_visto = 0; // (menu-22: las esperas medidas con los ajustes de antes no valen)
	if (AjusteVivo::Cambio(ajuste_visto)) {
		const bool raised = p.raised;
		p                 = {};
		p.raised          = raised;
	}
	if (!p.raised) {
		p.raised = true;
		LocalPlatform::MakeCriticalThread();
	}
	static const uint64_t freq = Common::Timer::QueryPerformanceFrequency();
	if (freq == 0) return;
	const auto     to_ms = [](uint64_t ticks) { return static_cast<double>(ticks) * 1000.0 / static_cast<double>(freq); };
	const auto     ticks = [](double ms) { return static_cast<uint64_t>(ms * static_cast<double>(freq) / 1000.0); };
	const uint64_t now   = Common::Timer::QueryPerformanceCounter();
	const double   ready = now > anchor ? to_ms(now - anchor) : 0.0;
	if (ready > 100.0) return; // (a pause, a load: no grid to keep)
	p.ready[p.ready_i] = static_cast<float>(ready);
	p.ready_i          = (p.ready_i + 1) % static_cast<uint32_t>(p.ready.size());
	p.ready_n          = std::min<uint32_t>(p.ready_n + 1, static_cast<uint32_t>(p.ready.size()));
	g_pace_ready.Add(ready);
	g_pace_seen.fetch_add(1, std::memory_order_relaxed);
	if (++p.since >= 30 && p.ready_n >= 60) {
		p.since     = 0;
		p.target_ms = std::clamp(static_cast<double>(Quantile(p.ready.data(), p.ready_n, 0.97)) + 0.15, 0.3, 4.0);
		if (p.over_n >= 20) p.margin_ms = std::clamp(static_cast<double>(Quantile(p.over.data(), p.over_n, 0.99)) + 0.1, 0.15, 1.5);
	}
	p.d_ms += std::clamp(p.target_ms - p.d_ms, -0.02, 0.25);
	g_pace_d_us.store(static_cast<uint32_t>(p.d_ms * 1000.0), std::memory_order_relaxed);
	g_pace_margin_us.store(static_cast<uint32_t>(p.margin_ms * 1000.0), std::memory_order_relaxed);
	const uint64_t due = anchor + ticks(p.d_ms);
	if (now >= due) {
		g_pace_late.fetch_add(1, std::memory_order_relaxed);
		g_pace_late_us.fetch_add(static_cast<uint64_t>(to_ms(now - due) * 1000.0), std::memory_order_relaxed);
		return;
	}
	// The timer to `margin` before, then a spin on the counter (a pause, never a yield: a yield gave the CPU away to a ready
	// thread of the game for its time slice).
	const uint64_t margin = ticks(p.margin_ms);
	if (due - now > margin) {
		const uint64_t wake = due - margin;
		Common::Thread::SleepMicro(static_cast<uint32_t>(std::clamp<double>(to_ms(wake - now) * 1000.0, 1.0, 10000.0)));
		const uint64_t woke = Common::Timer::QueryPerformanceCounter();
		p.over[p.over_i]    = static_cast<float>(woke > wake ? to_ms(woke - wake) : 0.0);
		p.over_i            = (p.over_i + 1) % static_cast<uint32_t>(p.over.size());
		p.over_n            = std::min<uint32_t>(p.over_n + 1, static_cast<uint32_t>(p.over.size()));
	}
	while (Common::Timer::QueryPerformanceCounter() < due) CpuPause();
	g_pace_holds.fetch_add(1, std::memory_order_relaxed);
	g_pace_hold_us.fetch_add(static_cast<uint64_t>(to_ms(due - now) * 1000.0), std::memory_order_relaxed);
}

// (suavidad) The game's flip submissions (FlipQueue::Reserve, under its lock): in the world only, gaps over 50 ms not counted.
static void NoteModo60Submit() {
	if (!Modo60()) return;
	if (!PlayerInputSeen() || MoviePlaying() || CinematicPlaying()) {
		g_m60_game.last.store(0, std::memory_order_relaxed);
		return;
	}
	g_m60_game.AddInterval(Common::Timer::QueryPerformanceCounter(), true);
}

namespace {
struct Modo60Stats {
	std::chrono::steady_clock::time_point start {}, last {};
	uint32_t                              flips = 0, gaps = 0, out = 0;
	double                                sum_ms = 0.0, max_ms = 0.0;
};
Modo60Stats g_modo60; // vblank thread only
} // namespace
static void NoteModo60(bool world) {
	auto&      m   = g_modo60;
	const auto now = std::chrono::steady_clock::now();
	if (m.start == std::chrono::steady_clock::time_point {}) m.start = now;
	if (world) {
		if (m.last != std::chrono::steady_clock::time_point {}) {
			const double ms = std::chrono::duration<double, std::milli>(now - m.last).count();
			if (ms < 500.0) {
				m.gaps++;
				m.sum_ms += ms;
				m.max_ms = std::max(m.max_ms, ms);
				if (std::abs(ms - 1000.0 / 60.0) > 1.0) m.out++;
			}
		}
		m.flips++;
		m.last = now;
	} else {
		m.last = {};
	}
	const double secs = std::chrono::duration<double>(now - m.start).count();
	if (secs < 10.0) return;
	const uint32_t waits  = g_modo_fijo_waits.exchange(0, std::memory_order_relaxed);
	const double   wait   = static_cast<double>(g_modo_fijo_wait_us.exchange(0, std::memory_order_relaxed)) / 1000.0;
	double         pad_ms = 0.0;
	const uint32_t pad_n  = Graphics::AntiLag::TakePadLateSleeps(pad_ms);
	const uint32_t tick   = g_vsync_per_tick.load(std::memory_order_relaxed);
	char           sync[192];
	if (VrrFlips()) std::snprintf(sync, sizeof(sync), "camino VRR (G-Sync del lanzador): al estar listo, tope 16,667 ms");
	else if (g_modo60_vrr.load(std::memory_order_relaxed)) std::snprintf(sync, sizeof(sync), "camino VRR (automatico): al estar listo, tope 16,667 ms");
	else if (tick != 0) std::snprintf(sync, sizeof(sync), "camino VSync atado al monitor (%u refrescos por fotograma, %u Hz)", tick, tick * std::max(Config::GetVblankFrequency(), 1u));
	else std::snprintf(sync, sizeof(sync), "camino reloj propio (aun sin bloqueo al monitor)");
	char sync2[640] = "";
	{ // (modo-60) the presents' deviation from 16.667 ms since the last line
		const auto   a   = g_m60_after.Take();
		const size_t len = std::strlen(sync);
		std::snprintf(sync + len, sizeof(sync) - len, " | presentaciones %u: |dt-16,67| media %.2f max %.2f ms, %u a mas de 1 ms", a.n,
		              a.mean, a.max, a.out);
		// (suavidad) p99 of the same; just before the call (the moment the frame goes to the display); the hold; the game.
		const auto b = g_m60_before.Take();
		const auto g = g_m60_game.Take();
		size_t     l = 0;
		l += std::snprintf(sync2 + l, sizeof(sync2) - l, " | p99 %.2f ms; antes de la llamada: media %.2f p99 %.2f max %.2f ms, %u a mas de 1 ms",
		                   a.p99, b.mean, b.p99, b.max, b.out);
		if (PresentPaceOn()) {
			const auto     r     = g_pace_ready.Take();
			const uint32_t seen  = g_pace_seen.exchange(0, std::memory_order_relaxed);
			const uint32_t holds = g_pace_holds.exchange(0, std::memory_order_relaxed);
			const uint32_t late  = g_pace_late.exchange(0, std::memory_order_relaxed);
			const double   hold  = static_cast<double>(g_pace_hold_us.exchange(0, std::memory_order_relaxed)) / 1000.0;
			const double   lms   = static_cast<double>(g_pace_late_us.exchange(0, std::memory_order_relaxed)) / 1000.0;
			if (l < sizeof(sync2))
				l += std::snprintf(sync2 + l, sizeof(sync2) - l,
				                   " | suavidad (KYTY_PRESENT_PACE): %s, D %.2f ms (margen %.2f), copia lista tras el flip media %.2f p99 "
				                   "%.2f max %.2f ms, retenidos %u de %u (media %.2f ms), tarde %u (media %.2f ms)",
				                   PresentPaceActive() ? "activa" : "en espera (sin camino VRR o con FG)",
				                   g_pace_d_us.load(std::memory_order_relaxed) / 1000.0,
				                   g_pace_margin_us.load(std::memory_order_relaxed) / 1000.0, r.mean, r.p99, r.max, holds, seen,
				                   holds ? hold / holds : 0.0, late, late ? lms / late : 0.0);
		}
		if (l < sizeof(sync2))
			std::snprintf(sync2 + l, sizeof(sync2) - l, " | juego (envios de flip) %u: |dt-16,67| media %.2f p99 %.2f max %.2f ms, %u a mas de 1 ms",
			              g.n, g.mean, g.p99, g.max, g.out);
	}
	if (m.gaps == 0) {
		std::printf("[modo-60] %.1f s: sin juego en el mundo (menus, videos, cinematicas o cargas: no se mide) | %s%s\n", secs, sync, sync2);
	} else {
		std::printf("[modo-60] %.1f s: %.1f fps, frametime media %.2f ms max %.2f ms, fuera de 16,67+-1 ms: %u de %u (%.1f %%) | %s | "
		            "espera pantalla %u (media %.1f ms), mando %u (media %.1f ms)%s\n",
		            secs, m.flips / secs, m.sum_ms / m.gaps, m.max_ms, m.out, m.gaps, 100.0 * m.out / m.gaps, sync, waits,
		            waits ? wait / waits : 0.0, pad_n, pad_n ? pad_ms / pad_n : 0.0, sync2);
	}
	std::fflush(stdout);
	const auto last = m.last;
	m               = Modo60Stats {};
	m.start         = now;
	m.last          = last;
}

bool FlipQueue::Flip(uint32_t micros, bool between_vblanks) {
	KYTY_PROFILER_BLOCK("FlipQueue::Flip");

	m_mutex.Lock();
	if (m_requests.empty()) {
		m_submit_cond_var.WaitFor(&m_mutex, micros);

		if (m_requests.empty()) {
			m_mutex.Unlock();
			return false;
		}
	}
	if (m_processing) {
		EXIT("video-out flip queue processing is already active\n");
	}
	if (m_requests.front().state != RequestState::Ready) {
		m_mutex.Unlock();
		return false;
	}
	m_processing = true;
	auto r       = m_requests.front();
	m_mutex.Unlock();

	r.cfg->mutex.Lock();
	const int floor = FlipFloor(r.frame, r.cfg->flip_rate);
	bool      due   = IsFlipDueLocked(*r.cfg, r.generation, floor);
	// (Traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_FG_PACING: real frames slower than the floor with frame generation
	// released at last release + a smoothed target, not wherever a vblank tick falls (FgPacingFlip).
	if (r.frame != nullptr && FgPacingWanted(*r.frame)) {
		due = FgPacingFlip(*r.cfg, r.id, r.done_qpc, floor, due) && r.cfg->generation == r.generation;
	} else {
		FgPacingReset();
	}
	// (fg-trasplante, nuestro port videoOut.cpp "paced_interval": Fsr3/FrameGen::RealFrameInterval) Con la FG lista, los
	// flips del juego en el mundo se sujetan a (1 + generados) / KYTY_VRR_CAP_FPS, medio vblank de margen. Sin FG el
	// intervalo es 0 y no cambia nada (ni s_paced_next).
	static std::chrono::steady_clock::time_point s_paced_next {};
	const double paced_interval = r.frame != nullptr && Graphics::Presenter::GeneratesFrames() &&
	                                      Graphics::Presenter::IsSceneFrame(*r.frame) && !MoviePlaying() && !CutsceneFgOff() &&
	                                      !CinematicPlaying() && !CutsceneHeld() && PlayerInputSeen()
	                                  ? Graphics::FrameGen::TrasplanteRealInterval()
	                                  : 0.0;
	const auto paced_now = paced_interval > 0.0 ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
	if (paced_interval > 0.0 && due) {
		const auto paced_slack = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
		    std::chrono::duration<double>(0.5 / std::max(Config::GetVblankFrequency(), 1u)));
		if (paced_now + paced_slack < s_paced_next) due = false;
	}
	if (!due) {
		r.cfg->mutex.Unlock();
		Common::LockGuard queue_lock(m_mutex);
		m_processing = false;
		m_done_cond_var.SignalAll();
		return false;
	}

	if (paced_interval > 0.0) {
		const auto paced_step = std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(paced_interval));
		s_paced_next          = std::max(s_paced_next, paced_now - paced_step) + paced_step;
	}
	m_mutex.Lock();
	if (m_requests.empty() || m_requests.front().id != r.id ||
	    m_requests.front().state != RequestState::Ready || !m_processing) {
		EXIT("video-out request changed before presentation, id=%" PRIu64 "\n", r.id);
	}
	m_requests.front().state = RequestState::Presenting;
	m_mutex.Unlock();
	// (suavidad) KYTY_PRESENT_PACE on the VRR path: the grid point this flip keeps to (as vrr_last below takes it: the due
	// time when on time, else now), for the presenter's hold (PresentPaceHold). Presenter::Submit takes it.
	if (PresentPaceOn()) {
		g_pace_anchor = 0;
		if (VrrNow() && !Graphics::Presenter::GeneratesFrames() && r.cfg->opened && !r.cfg->closing && r.cfg->generation == r.generation) {
			const uint64_t now = Common::Timer::QueryPerformanceCounter();
			const uint64_t due = r.cfg->vrr_last + VrrInterval(*r.cfg, floor);
			g_pace_anchor      = now >= due && now - due < VblankPeriodTicks() / 4 ? due : now;
		}
	}
	// The port is not locked while the frame goes to the presenter's thread (Presenter::Submit; the present itself
	// waits for no vblank of the guest's): the GPU thread reserves the next flip under it. The presented frame is its
	// own copy; a port closed meanwhile takes no status or event.
	r.cfg->mutex.Unlock();

	m_presenter.Submit(*r.frame);

	r.cfg->mutex.Lock();
	m_mutex.Lock();
	if (m_requests.empty() || m_requests.front().id != r.id ||
	    m_requests.front().state != RequestState::Presenting) {
		EXIT("video-out flip queue changed while processing its front request\n");
	}
	m_requests.pop_front();
	{
		// (Traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_PAD_LATE_MS / KYTY_FLIP_QUEUE_LIMIT (anti-lag.cpp): the configured
		// limit of a game-view frame (never a movie, menu, cinematic or the title) and the flips still queued.
		const bool   capped = r.frame != nullptr && Graphics::Presenter::IsSceneFrame(*r.frame) &&
		                    Graphics::Presenter::FlipRateApplies(*r.frame) && !MoviePlaying() && !CinematicPlaying() &&
		                    !CutsceneHeld() && PlayerInputSeen() && (std::max(floor, r.cfg->flip_rate) > 0 || Modo60()); // (modo-60) one vblank: 16.67 ms
		const double cap_ms = capped ? 1000.0 * static_cast<double>(std::max(floor, r.cfg->flip_rate) + 1) /
		                                   std::max(Config::GetVblankFrequency(), 1u)
		                             : 0.0;
		Graphics::AntiLag::OnFlipReleased(cap_ms, static_cast<int>(m_requests.size() + m_cpu_requests.size()));
		// (fork-weave-souls) KYTY_DISPLAYED_WAIT: the buffer now on screen, and this release's floor (Wait).
		r.cfg->displayed_index = r.index;
		m_min_flip_ms          = 1000.0 * static_cast<double>(std::max(floor, r.cfg->flip_rate) + 1) /
		                std::max(Config::GetVblankFrequency(), 1u);
		if (FlipFpsFloor() > 0)
			NoteModoFijo(capped && floor >= FlipFpsFloor(),
			             1000.0 * static_cast<double>(FlipFpsFloor() + 1) / std::max(Config::GetVblankFrequency(), 1u));
		if (Modo60()) NoteModo60(capped); // (modo-60) the game's 3D frames in the world
	}

	if (r.cfg->opened && !r.cfg->closing && r.cfg->generation == r.generation) {
		const uint64_t now = Common::Timer::QueryPerformanceCounter();
		if (VrrNow()) { // (modo-60: or its VRR path)
			// On time (within a quarter of a vblank period: the thread's wake-up): the next keeps to the schedule, at most
			// the vblank rate on average; later (a frame done after it was due): from now.
			const uint64_t due = r.cfg->vrr_last + VrrInterval(*r.cfg, floor);
			r.cfg->vrr_last    = now - due < VblankPeriodTicks() / 4 ? due : now;
		}
		if (FlipTimesWanted()) NoteFlip(now, r.done_qpc, between_vblanks);
		r.cfg->flip_status.count++;
		r.cfg->last_flip_vblank                     = r.cfg->vblank_status.count;
		r.cfg->flip_status.processTime              = LibKernel::KernelGetProcessTime();
		r.cfg->flip_status.processTimeCounter       = LibKernel::KernelGetProcessTimeCounter();
		r.cfg->flip_status.submitProcessTimeCounter = r.submit_ptc;
		r.cfg->flip_status.flipArg                  = r.flip_arg;
		r.cfg->flip_status.currentBuffer            = r.index;
		r.cfg->flip_status.flipPendingNum = static_cast<int>(m_requests.size() + m_cpu_requests.size());
		if (r.source == FlipRequestSource::GpuEop && r.cfg->flip_status.gcQueueNum > 0) {
			r.cfg->flip_status.gcQueueNum--;
		}
		TriggerVideoOutEvents(*r.cfg, VideoOutEventKind::Flip, reinterpret_cast<void*>(r.flip_arg));
	}

	m_processing = false;
	m_done_cond_var.SignalAll();
	m_submit_slot_cond_var.Signal();
	m_mutex.Unlock();
	r.cfg->mutex.Unlock();

	Graphics::RenderDocOnGuestFlip(m_presenter.Renderer());

	if (Config::GraphicsDebugDumpEnabled() &&
	    Config::GetPrintfDirection() != Config::OutputDirection::Silent) {
		LOGF("Flip done: %d\n", r.index);
	}

	return true;
}

void FlipQueue::GetFlipStatus(VideoOutConfig& cfg, VideoOutFlipStatus& out) {
	Common::LockGuard lock(cfg.mutex);

	out = cfg.flip_status;
}

KYTY_SYSV_ABI int VideoOutOpen(int user_id, int bus_type, int index, const void* param) {
	PRINT_NAME();

	EXIT_NOT_IMPLEMENTED(user_id != 255 && user_id != 0);
	if (bus_type != VIDEO_OUT_BUS_TYPE_MAIN && bus_type != VIDEO_OUT_BUS_TYPE_OVERLAY &&
	    bus_type != VIDEO_OUT_BUS_TYPE_SUB) {
		return VIDEO_OUT_ERROR_INVALID_VALUE;
	}
	EXIT_NOT_IMPLEMENTED(index != 0);

	LOGF("\t param = 0x%016" PRIx64 "\n", reinterpret_cast<uint64_t>(param));

	int handle = DriverState().Open(bus_type);

	if (handle < 0) {
		return VIDEO_OUT_ERROR_RESOURCE_BUSY;
	}

	return handle;
}

KYTY_SYSV_ABI int VideoOutClose(int handle) {
	PRINT_NAME();

	return DriverState().Close(handle) ? OK : VIDEO_OUT_ERROR_INVALID_HANDLE;
}

KYTY_SYSV_ABI void VideoOutSetBufferAttribute2(VideoOutBufferAttribute2* attribute,
                                               uint64_t pixel_format, uint32_t tiling_mode,
                                               uint32_t width, uint32_t height, uint64_t option,
                                               uint32_t dcc_control,
                                               uint64_t dcc_cb_register_clear_color) {
	PRINT_NAME();

	EXIT_NOT_IMPLEMENTED(attribute == nullptr);

	LOGF("\t pixel_format                = %016" PRIx64 "\n"
	     "\t tiling_mode                 = %" PRIu32 "\n"
	     "\t width                       = %" PRIu32 "\n"
	     "\t height                      = %" PRIu32 "\n"
	     "\t option                      = %016" PRIx64 "\n"
	     "\t dcc_control                 = %08" PRIx32 "\n"
	     "\t dcc_cb_register_clear_color = %016" PRIx64 "\n",
	     pixel_format, tiling_mode, width, height, option, dcc_control,
	     dcc_cb_register_clear_color);

	memset(attribute, 0, sizeof(VideoOutBufferAttribute2));

	attribute->tiling_mode                 = tiling_mode;
	attribute->aspect_ratio                = 0;
	attribute->width                       = width;
	attribute->height                      = height;
	attribute->pitch_in_pixel              = 0;
	attribute->option                      = option;
	attribute->pixel_format                = pixel_format;
	attribute->dcc_cb_register_clear_color = dcc_cb_register_clear_color;
	attribute->dcc_control                 = dcc_control;
}

KYTY_SYSV_ABI int VideoOutSetFlipRate(int handle, int rate) {
	PRINT_NAME();

	LOGF("\trate = %d\n", rate);

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	if (rate < 0 || rate > 2) {
		return VIDEO_OUT_ERROR_INVALID_VALUE;
	}

	// (Traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_UNLOCK_30=1: the game's 30 fps flip rate not kept (Unlock30Floor's
	// 60 at most instead). Logged either way.
	std::printf("VideoOut: sceVideoOutSetFlipRate(%d)%s\n", rate, Unlock30() && rate != 0 ? ": unlocked (KYTY_UNLOCK_30), 60 fps at most instead" : "");
	std::fflush(stdout);
	Common::LockGuard lock(ctx->mutex);
	ctx->flip_rate = Unlock30() ? 0 : rate;

	return OK;
}

KYTY_SYSV_ABI int VideoOutDeleteFlipEvent(EventQueue::KernelEqueue eq, int handle) {
	PRINT_NAME();
	return DeleteVideoOutEvent(handle, eq, VideoOutEventKind::Flip);
}

KYTY_SYSV_ABI int VideoOutAddFlipEvent(EventQueue::KernelEqueue eq, int handle, void* udata) {
	PRINT_NAME();
	return RegisterVideoOutEvent(handle, eq, VideoOutEventKind::Flip, udata);
}

KYTY_SYSV_ABI int VideoOutDeleteVblankEvent(EventQueue::KernelEqueue eq, int handle) {
	PRINT_NAME();
	return DeleteVideoOutEvent(handle, eq, VideoOutEventKind::Vblank);
}

KYTY_SYSV_ABI int VideoOutDeletePreVblankStartEvent(EventQueue::KernelEqueue eq, int handle) {
	PRINT_NAME();
	return DeleteVideoOutEvent(handle, eq, VideoOutEventKind::PreVblankStart);
}

KYTY_SYSV_ABI int VideoOutAddVblankEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                         void* udata) {
	PRINT_NAME();
	return RegisterVideoOutEvent(handle, eq, VideoOutEventKind::Vblank, udata);
}

KYTY_SYSV_ABI int VideoOutAddPreVblankStartEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                                 void* udata) {
	PRINT_NAME();
	return RegisterVideoOutEvent(handle, eq, VideoOutEventKind::PreVblankStart, udata);
}

KYTY_SYSV_ABI int VideoOutAddOutputModeEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                             void* udata) {
	PRINT_NAME();
	return RegisterVideoOutEvent(handle, eq, VideoOutEventKind::OutputMode, udata);
}

KYTY_SYSV_ABI int VideoOutRegisterBuffers2(int handle, int set_index, int buffer_index_start,
                                           const VideoOutBuffers* buffers, int buffer_num,
                                           const VideoOutBufferAttribute2* attribute, int category,
                                           void* option) {
	PRINT_NAME();

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	if (buffers == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	if (attribute == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_OPTION;
	}

	if (set_index < 0 || set_index >= VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX ||
	    buffer_index_start < 0 || buffer_index_start >= VIDEO_OUT_BUFFER_NUM_MAX ||
	    buffer_num < 1 || buffer_num > VIDEO_OUT_BUFFER_NUM_MAX ||
	    buffer_index_start + buffer_num > VIDEO_OUT_BUFFER_NUM_MAX) {
		return VIDEO_OUT_ERROR_INVALID_VALUE;
	}

	LOGF("\t start_index    = %d\n"
	     "\t buffer_num     = %d\n"
	     "\t set_index      = %d\n"
	     "\t pixel_format   = 0x%016" PRIx64 "\n"
	     "\t tiling_mode    = %" PRIu32 "\n"
	     "\t aspect_ratio   = %" PRIu32 "\n"
	     "\t width          = %" PRIu32 "\n"
	     "\t height         = %" PRIu32 "\n"
	     "\t pitch_in_pixel = %" PRIu32 "\n"
	     "\t option         = %" PRIu64 "\n"
	     "\t category       = %d\n",
	     buffer_index_start, buffer_num, set_index, attribute->pixel_format, attribute->tiling_mode,
	     attribute->aspect_ratio, attribute->width, attribute->height, attribute->pitch_in_pixel,
	     attribute->option, category);

	if (option != nullptr) {
		return VIDEO_OUT_ERROR_INVALID_OPTION;
	}
	if (category != VIDEO_OUT_BUFFER_ATTRIBUTE_CATEGORY_UNCOMPRESSED &&
	    category != VIDEO_OUT_BUFFER_ATTRIBUTE_CATEGORY_COMPRESSED) {
		return VIDEO_OUT_ERROR_INVALID_CATEGORY;
	}

	BufferAttributeGroup group {
	    .attribute = *attribute,
	    .category  = category,
	    .occupied  = true,
	};
	std::vector<VideoOutBuffer> registrations;
	registrations.reserve(static_cast<size_t>(buffer_num));

	for (int i = 0; i < buffer_num; i++) {
		LOGF("\t buffers[%d]: data=%p metadata=%p\n", i, buffers[i].data, buffers[i].metadata);
		if (buffers[i].reserved[0] != nullptr || buffers[i].reserved[1] != nullptr) {
			LOGF("\t buffers[%d]: ignoring reserved fields {%p, %p}\n", i, buffers[i].reserved[0],
			     buffers[i].reserved[1]);
		}
		const auto data_address     = reinterpret_cast<uint64_t>(buffers[i].data);
		const auto metadata_address = reinterpret_cast<uint64_t>(buffers[i].metadata);
		registrations.push_back({
		    .group_index      = set_index,
		    .data_address     = data_address,
		    .metadata_address = metadata_address,
		});
		(void)group.ImageInfo(registrations.back());
	}

	Common::LockGuard lock(ctx->mutex);
	if (ctx->closing) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	if (ctx->groups[set_index].occupied) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}
	for (int i = 0; i < buffer_num; i++) {
		if (ctx->buffers[buffer_index_start + i].Occupied()) {
			return VIDEO_OUT_ERROR_SLOT_OCCUPIED;
		}
	}

	ctx->groups[set_index] = group;
	for (int i = 0; i < buffer_num; i++) {
		ctx->buffers[buffer_index_start + i] = registrations[static_cast<size_t>(i)];
		const auto& buffer                   = registrations[static_cast<size_t>(i)];
		LOGF("\tbuffers[%d] = %016" PRIx64 " metadata = %016" PRIx64 " dcc = %08" PRIx32 "\n",
		     buffer_index_start + i, buffer.data_address, buffer.metadata_address,
		     attribute->dcc_control);
	}

	return OK;
}

KYTY_SYSV_ABI int VideoOutSubmitChangeBufferAttribute2(int handle, int set_index,
                                                       const VideoOutBufferAttribute2* attribute,
                                                       void*                           option) {
	PRINT_NAME();

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	if (attribute == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_OPTION;
	}
	if (set_index < 0 || set_index >= VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}

	if (option != nullptr) {
		return VIDEO_OUT_ERROR_INVALID_OPTION;
	}

	Common::LockGuard lock(ctx->mutex);
	const auto&       current = ctx->groups[set_index];
	if (ctx->closing || !current.occupied) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}

	BufferAttributeGroup replacement {
	    .attribute = *attribute,
	    .category  = current.category,
	    .occupied  = true,
	};
	for (const auto& buffer: ctx->buffers) {
		if (buffer.group_index == set_index) {
			(void)replacement.ImageInfo(buffer);
		}
	}
	ctx->groups[set_index] = replacement;

	return OK;
}

KYTY_SYSV_ABI int VideoOutUnregisterBuffers(int handle, int set_index) {
	PRINT_NAME();

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	if (set_index < 0 || set_index >= VIDEO_OUT_BUFFER_ATTRIBUTE_NUM_MAX) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}

	Common::LockGuard lock(ctx->mutex);
	if (ctx->closing) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	if (!ctx->groups[set_index].occupied) {
		return VIDEO_OUT_ERROR_INVALID_INDEX;
	}
	ctx->groups[set_index] = BufferAttributeGroup {};
	for (auto& buffer: ctx->buffers) {
		if (buffer.group_index == set_index) {
			buffer = VideoOutBuffer {};
		}
	}

	return OK;
}

KYTY_SYSV_ABI int VideoOutSubmitFlip(int handle, int index, int flip_mode, int64_t flip_arg) {
	PRINT_NAME();

	uint64_t  request_id = 0;
	const int result     = ReserveFlipRequest(DriverState(), handle, index, flip_mode, flip_arg,
	                                          FlipRequestSource::Cpu, request_id);
	if (result == VIDEO_OUT_ERROR_INVALID_VALUE) {
		LOGF("\t unsupported flip_mode = %d\n", flip_mode);
	}
	if (result != OK) {
		return result;
	}
	g_video_out_driver->SubmitFlipPreparation(request_id);

	return OK;
}

int VideoOutDriver::SubmitFlipFromGpu(Graphics::CommandBuffer& buffer, int handle, int index,
                                      int flip_mode, int64_t flip_arg, uint64_t& request_id) {
	EXIT_IF(buffer.IsInvalid());

	const int result = ReserveFlipRequest(*m_impl, handle, index, flip_mode, flip_arg,
	                                      FlipRequestSource::GpuEop, request_id);
	if (result != OK) {
		return result;
	}
	m_impl->GetFlipQueue().Prepare(request_id, buffer);

	return OK;
}

void VideoOutDriver::SubmitFlipPreparation(uint64_t request_id) {
	m_impl->Renderer().GetGpu().SubmitFlipPreparation(request_id);
}

void VideoOutDriver::PrepareFlip(uint64_t request_id, Graphics::CommandBuffer& buffer) {
	m_impl->GetFlipQueue().Prepare(request_id, buffer);
}

void VideoOutDriver::CompleteFlip(uint64_t request_id) {
	LiveTrace::Event(LiveTrace::FlipComplete, request_id);
	m_impl->GetFlipQueue().Complete(request_id);
}

void VideoOutDriver::WaitForSubmitSlot() {
	m_impl->GetFlipQueue().WaitForSubmitSlot();
}

void VideoOutDriver::WaitFlipDone(int handle, int index, bool (*pending)(), void (*serve)()) {
	auto* ctx = m_impl->Get(handle);
	EXIT_IF(ctx == nullptr);

	EXIT_NOT_IMPLEMENTED(!IsValidBufferIndex(index));
	m_impl->GetFlipQueue().Wait(*ctx, index, pending, serve);
}

void VideoOutDriver::InterruptFlipWait() {
	m_impl->GetFlipQueue().InterruptWait();
}

KYTY_SYSV_ABI int VideoOutGetFlipStatus(int handle, VideoOutFlipStatus* status) {
	PRINT_NAME();
	KYTY_TIME_CENSUS(FlipStatus, 0);

	if (status == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	DriverState().GetFlipQueue().GetFlipStatus(*ctx, *status);

	LOGF("\t count = %" PRIu64 "\n"
	     "\t processTime = %" PRIu64 "\n"
	     "\t processTimeCounter = %" PRIu64 "\n"
	     "\t submitProcessTimeCounter = %" PRIu64 "\n"
	     "\t flipArg = %" PRId64 "\n"
	     "\t gcQueueNum = %d\n"
	     "\t flipPendingNum = %d\n"
	     "\t currentBuffer = %d\n",
	     status->count, status->processTime, status->processTimeCounter,
	     status->submitProcessTimeCounter, status->flipArg, status->gcQueueNum,
	     status->flipPendingNum, status->currentBuffer);

	return OK;
}

KYTY_SYSV_ABI int VideoOutIsFlipPending(int handle) {
	PRINT_NAME();

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	VideoOutFlipStatus status {};
	DriverState().GetFlipQueue().GetFlipStatus(*ctx, status);

	LOGF("\t flipPendingNum = %d\n", status.flipPendingNum);

	return status.flipPendingNum;
}

KYTY_SYSV_ABI int VideoOutGetVblankStatus(int handle, VideoOutVblankStatus* status) {
	PRINT_NAME();
	KYTY_TIME_CENSUS(VblankStatus, 0);

	if (status == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	ctx->mutex.Lock();
	*status = ctx->vblank_status;
	ctx->mutex.Unlock();

	LOGF("\t count = %" PRIu64 "\n"
	     "\t processTime = %" PRIu64 "\n"
	     "\t processTimeCounter = %" PRIu64 "\n",
	     status->count, status->processTime, status->processTimeCounter);

	return OK;
}

KYTY_SYSV_ABI int VideoOutGetEventId(const EventQueue::KernelEvent* ev) {
	PRINT_NAME();

	if (ev == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	if (ev->filter != EventQueue::KERNEL_EVFILT_VIDEO_OUT) {
		return VIDEO_OUT_ERROR_INVALID_EVENT;
	}

	switch (ev->ident) {
		case VIDEO_OUT_EVENT_FLIP:
		case VIDEO_OUT_EVENT_VBLANK:
		case VIDEO_OUT_EVENT_PRE_VBLANK_START:
		case VIDEO_OUT_EVENT_SET_MODE: return static_cast<int>(ev->ident);
		default: return VIDEO_OUT_ERROR_INVALID_EVENT;
	}
}

KYTY_SYSV_ABI int VideoOutGetEventData(const EventQueue::KernelEvent* ev, int64_t* data) {
	PRINT_NAME();

	if (ev == nullptr || data == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	if (ev->filter != EventQueue::KERNEL_EVFILT_VIDEO_OUT) {
		return VIDEO_OUT_ERROR_INVALID_EVENT;
	}

	uint64_t event_data = static_cast<uint64_t>(ev->data) >> 16u;
	if (ev->ident == VIDEO_OUT_EVENT_FLIP &&
	    (static_cast<uint64_t>(ev->data) & 0x8000000000000000ULL) != 0) {
		event_data |= 0xffff000000000000ULL;
	}

	*data = static_cast<int64_t>(event_data);

	return OK;
}

KYTY_SYSV_ABI int VideoOutGetEventCount(const EventQueue::KernelEvent* ev) {
	PRINT_NAME();

	if (ev == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	if (ev->filter != EventQueue::KERNEL_EVFILT_VIDEO_OUT) {
		return VIDEO_OUT_ERROR_INVALID_EVENT;
	}

	return static_cast<int>((static_cast<uint64_t>(ev->data) >> 12u) & 0xfu);
}

KYTY_SYSV_ABI int VideoOutWaitVblank(int handle) {
	PRINT_NAME();
	KYTY_TIME_CENSUS(WaitVblank, 0);

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	Common::LockGuard lock(ctx->mutex);
	const auto        count = ctx->vblank_status.count;
	while (ctx->opened && ctx->vblank_status.count == count) {
		ctx->vblank_cond.Wait(&ctx->mutex);
	}

	return OK;
}

KYTY_SYSV_ABI int VideoOutGetOutputStatus(int handle, VideoOutOutputStatus* status) {
	PRINT_NAME();

	if (status == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	// HDR when the title declares it (param ATTRIBUTE bit 29) and --hdr found an HDR10 display:
	// the game then flips BT.2100 PQ buffers, which the HDR10 swapchain shows as they are.
	int32_t    attribute   = 0;
	const bool hdr_allowed = !Loader::SystemContentParamSfoGetInt("ATTRIBUTE", &attribute) ||
	                         (attribute & 0x20000000) != 0;
	ctx->mutex.Lock();
	status->resolution   = (ctx->width >= 3840 || ctx->height >= 2160 ? 2u : 1u);
	status->dynamicRange = hdr_allowed && DriverState().IsHdrSupported() ? 2u : 1u;
	status->refreshRate =
	    (ctx->output_mode == VIDEO_OUT_OUTPUT_MODE_119_88HZ || Config::GetVblankFrequency() >= 119
	         ? VIDEO_OUT_REFRESH_RATE_119_88HZ
	         : VIDEO_OUT_REFRESH_RATE_59_94HZ);
	status->flags       = 0;
	status->reserved[0] = 0;
	status->reserved[1] = 0;
	status->reserved[2] = 0;
	ctx->mutex.Unlock();

	return OK;
}

static int ValidateOutputConfig(int handle, uint64_t mode, const VideoOutOutputOptions* options,
                                void* reserved_ptr, uint64_t reserved) {
	if (!DriverState().IsOpened(handle)) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	if (reserved_ptr != nullptr || reserved != 0) {
		return VIDEO_OUT_ERROR_INVALID_VALUE;
	}

	if (options != nullptr) {
		for (auto v: options->internalData) {
			if (v != 0) {
				return VIDEO_OUT_ERROR_INVALID_OPTION;
			}
		}
	}

	if (mode != VIDEO_OUT_OUTPUT_MODE_DEFAULT && mode != VIDEO_OUT_OUTPUT_MODE_119_88HZ) {
		return VIDEO_OUT_ERROR_UNSUPPORTED_OUTPUT_MODE;
	}

	return OK;
}

KYTY_SYSV_ABI int VideoOutInitializeOutputOptions(VideoOutOutputOptions* options) {
	PRINT_NAME();

	if (options == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	memset(options, 0, sizeof(VideoOutOutputOptions));

	return OK;
}

KYTY_SYSV_ABI int VideoOutIsOutputSupported(int handle, uint64_t mode,
                                            const VideoOutOutputOptions* options,
                                            void* reserved_ptr, uint64_t reserved) {
	PRINT_NAME();

	LOGF("\t mode = 0x%016" PRIx64 "\n", mode);

	int result = ValidateOutputConfig(handle, mode, options, reserved_ptr, reserved);
	if (result != OK) {
		return result;
	}

	if (mode == VIDEO_OUT_OUTPUT_MODE_119_88HZ) {
		return (Config::GetVblankFrequency() >= 119 ? VIDEO_OUT_TRUE : VIDEO_OUT_FALSE);
	}

	return VIDEO_OUT_TRUE;
}

KYTY_SYSV_ABI int VideoOutConfigureOutput(int handle, uint64_t mode,
                                          const VideoOutOutputOptions* options, void* reserved_ptr,
                                          uint64_t reserved) {
	PRINT_NAME();

	LOGF("\t mode = 0x%016" PRIx64 "\n", mode);

	int result = VideoOutIsOutputSupported(handle, mode, options, reserved_ptr, reserved);
	if (result < 0) {
		return result;
	}
	if (result == VIDEO_OUT_FALSE) {
		return VIDEO_OUT_ERROR_UNAVAILABLE_OUTPUT_MODE;
	}

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	ctx->mutex.Lock();
	ctx->output_mode = mode;
	TriggerVideoOutEvents(*ctx, VideoOutEventKind::OutputMode,
	                      reinterpret_cast<void*>(ctx->output_mode));
	ctx->mutex.Unlock();

	return OK;
}

KYTY_SYSV_ABI int VideoOutSetWindowModeMargins(int handle, int top, int bottom) {
	PRINT_NAME();

	[[maybe_unused]] auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	LOGF("\t top    = %d\n"
	     "\t bottom = %d\n",
	     top, bottom);

	return OK;
}

KYTY_SYSV_ABI int VideoOutLatencyControlWaitBeforeInput(int handle) {
	PRINT_NAME();

	[[maybe_unused]] auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	return OK;
}

KYTY_SYSV_ABI int VideoOutLatencyMeasureSetStartPoint(int handle, uint32_t point) {
	PRINT_NAME();

	[[maybe_unused]] auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	LOGF("\t point = %" PRIu32 "\n", point);

	return OK;
}

KYTY_SYSV_ABI int VideoOutColorSettingsSetGamma(VideoOutColorSettings* settings, float gamma) {
	PRINT_NAME();

	if (settings == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	if (gamma < 0.1f || gamma > 2.0f) {
		return VIDEO_OUT_ERROR_INVALID_VALUE;
	}

	settings->gamma = gamma;
	return OK;
}

KYTY_SYSV_ABI int VideoOutAdjustColor(int handle, const VideoOutColorSettings* settings) {
	PRINT_NAME();

	if (settings == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_ADDRESS;
	}

	if (!DriverState().IsOpened(handle)) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}

	auto* ctx = DriverState().Get(handle);
	if (ctx == nullptr) {
		return VIDEO_OUT_ERROR_INVALID_HANDLE;
	}
	ctx->mutex.Lock();
	ctx->gamma = settings->gamma;
	ctx->mutex.Unlock();

	return OK;
}

// (Traído de todojuegos67-bot/kytyps5, GPL-2)
int SetDynamicFlipFps(int fps) {
	if (fps <= 0) {
		g_dynamic_flip_floor.store(0, std::memory_order_relaxed);
		return 0;
	}
	const double hz      = static_cast<double>(std::max(Config::GetVblankFrequency(), 1u));
	const int    periods = std::max(1, static_cast<int>(std::ceil(hz / fps - 1e-6)));
	g_dynamic_flip_floor.store(periods - 1, std::memory_order_relaxed);
	return static_cast<int>(hz / periods);
}

} // namespace Libs::VideoOut
