#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_VIDEOOUT_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_VIDEOOUT_H_

#include "common/common.h"
// #include "common/subsystems.h"

#include "common/abi.h"
#include "kernel/eventQueue.h"

#include <memory>

namespace Libs::Graphics {
class CommandBuffer;
class Presenter;
} // namespace Libs::Graphics

namespace Libs::VideoOut {

struct VideoOutBufferAttribute2;
struct VideoOutFlipStatus;
struct VideoOutVblankStatus;
struct VideoOutOutputStatus;
struct VideoOutOutputOptions;
struct VideoOutBuffers;
struct VideoOutColorSettings;

class VideoOutDriver final {
public:
	struct Impl;

	VideoOutDriver(uint32_t width, uint32_t height, Graphics::Presenter& presenter);
	~VideoOutDriver();
	KYTY_CLASS_NO_COPY(VideoOutDriver);

	int  SubmitFlipFromGpu(Graphics::CommandBuffer& buffer, int handle, int index, int flip_mode,
	                       int64_t flip_arg, uint64_t& request_id);
	void PrepareFlip(uint64_t request_id, Graphics::CommandBuffer& buffer);
	void CompleteFlip(uint64_t request_id);
	void SubmitFlipPreparation(uint64_t request_id);
	void WaitForSubmitSlot();
	// `pending` / `serve` (the GPU thread's WAIT_FLIP_DONE): whether guest commands are queued for that thread, and running
	// them; the wait runs them while it would block (its lock released). InterruptFlipWait wakes such a wait, from the
	// thread that queued a command.
	void WaitFlipDone(int handle, int index, bool (*pending)() = nullptr, void (*serve)() = nullptr);
	void InterruptFlipWait();

	[[nodiscard]] Impl& State() noexcept;

private:
	std::unique_ptr<Impl> m_impl;
};

[[nodiscard]] VideoOutDriver& VideoOutInit(uint32_t width, uint32_t height,
                                           Graphics::Presenter& presenter);
void                          VideoOutShutdown();
// (Traído de todojuegos67-bot/kytyps5, GPL-2) Dynamic frame generation: the game's 3D frames held to at most `fps` a
// second on whole vblanks (0: off). Returns the real rate that gives (0: none).
int SetDynamicFlipFps(int fps);
// (Traído de todojuegos67-bot/kytyps5, GPL-2) The presentation of our port (videoOut.cpp): movies decoded (AvPlayer,
// VideoDec2), in-engine cinematics read (libAmpr), a map's load list (the first world), the player's first button and
// sticks (controller.cpp); asked by the flip floor and by frame generation.
void NoteMovieFrame() noexcept;
void NoteCinematic(const char* name) noexcept;
// (11-10, fork viejo) KYTY_SKIP_INTRO: while the start-up movie is being skipped, black is shown and audio is silent.
void SetIntroHidden(bool hidden) noexcept;
bool IntroHidden() noexcept;
void NoteWorldFile(const char* name) noexcept;
void NotePlayerInput() noexcept;
void NotePlayerActivity() noexcept;
[[nodiscard]] bool MoviePlaying() noexcept;
[[nodiscard]] bool CinematicPlaying() noexcept;
[[nodiscard]] bool OpeningCinematicSeen() noexcept; // (17/12) voidwalk o scn020000 vistos (intro)
[[nodiscard]] bool CutsceneHeld() noexcept;
[[nodiscard]] bool CutsceneFgOff() noexcept;
[[nodiscard]] bool PlayerInputSeen() noexcept; // the first world loaded
[[nodiscard]] bool FlipWhenReady() noexcept;   // KYTY_FLIP_WHEN_READY=1 (the fork's KYTY_VRR flips)
// (suavidad) KYTY_PRESENT_PACE (por defecto 1 con KYTY_MODO60=1; 0: apagado; 1 sin KYTY_MODO60: en cualquier camino VRR
// sin frame generation): con el camino VRR cada present sale a una distancia fija (D, adaptativa) de la marca de su flip
// en la rejilla, no cuando el hilo del presentador termina de copiar (eso variaba 0,3-6 ms por la cola de la GPU).
// PresentPaceWanted: el interruptor (estatico, sin el camino). PresentPaceTakeAnchor: la marca del flip que el hilo de
// vblanks acaba de soltar (0: ninguna; solo en ese hilo, antes de Presenter::Submit). PresentPaceHold: en el hilo del
// presentador, tras su copia en la GPU y antes de vkQueuePresentKHR; espera hasta ancla + D. NoteModo60Present: tras
// cada present, `before`: el contador de rendimiento justo antes de la llamada (0: no tomado).
[[nodiscard]] bool     PresentPaceWanted() noexcept;
[[nodiscard]] uint64_t PresentPaceTakeAnchor() noexcept;
void                   PresentPaceHold(uint64_t anchor_qpc) noexcept;
void PresentPaceSoltar() noexcept; // (menu-22)
void                   NoteModo60Present(uint64_t before_qpc) noexcept;

KYTY_SYSV_ABI int  VideoOutOpen(int user_id, int bus_type, int index, const void* param);
KYTY_SYSV_ABI int  VideoOutClose(int handle);
KYTY_SYSV_ABI void VideoOutSetBufferAttribute2(VideoOutBufferAttribute2* attribute,
                                               uint64_t pixel_format, uint32_t tiling_mode,
                                               uint32_t width, uint32_t height, uint64_t option,
                                               uint32_t dcc_control,
                                               uint64_t dcc_cb_register_clear_color);
KYTY_SYSV_ABI int  VideoOutSetFlipRate(int handle, int rate);
KYTY_SYSV_ABI int  VideoOutAddFlipEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                        void* udata);
KYTY_SYSV_ABI int  VideoOutAddVblankEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                          void* udata);
KYTY_SYSV_ABI int VideoOutAddPreVblankStartEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                                 void* udata);
KYTY_SYSV_ABI int VideoOutAddOutputModeEvent(LibKernel::EventQueue::KernelEqueue eq, int handle,
                                             void* udata);
KYTY_SYSV_ABI int VideoOutDeleteFlipEvent(LibKernel::EventQueue::KernelEqueue eq, int handle);
KYTY_SYSV_ABI int VideoOutDeleteVblankEvent(LibKernel::EventQueue::KernelEqueue eq, int handle);
KYTY_SYSV_ABI int VideoOutDeletePreVblankStartEvent(LibKernel::EventQueue::KernelEqueue eq,
                                                    int                                 handle);
KYTY_SYSV_ABI int VideoOutRegisterBuffers2(int handle, int set_index, int buffer_index_start,
                                           const VideoOutBuffers* buffers, int buffer_num,
                                           const VideoOutBufferAttribute2* attribute, int category,
                                           void* option);
KYTY_SYSV_ABI int VideoOutSubmitChangeBufferAttribute2(int handle, int set_index,
                                                       const VideoOutBufferAttribute2* attribute,
                                                       void*                           option);
KYTY_SYSV_ABI int VideoOutUnregisterBuffers(int handle, int set_index);
KYTY_SYSV_ABI int VideoOutSubmitFlip(int handle, int index, int flip_mode, int64_t flip_arg);
KYTY_SYSV_ABI int VideoOutGetFlipStatus(int handle, VideoOutFlipStatus* status);
KYTY_SYSV_ABI int VideoOutIsFlipPending(int handle);
KYTY_SYSV_ABI int VideoOutGetVblankStatus(int handle, VideoOutVblankStatus* status);
KYTY_SYSV_ABI int VideoOutGetEventId(const LibKernel::EventQueue::KernelEvent* ev);
KYTY_SYSV_ABI int VideoOutGetEventData(const LibKernel::EventQueue::KernelEvent* ev, int64_t* data);
KYTY_SYSV_ABI int VideoOutGetEventCount(const LibKernel::EventQueue::KernelEvent* ev);
KYTY_SYSV_ABI int VideoOutWaitVblank(int handle);
KYTY_SYSV_ABI int VideoOutGetOutputStatus(int handle, VideoOutOutputStatus* status);
KYTY_SYSV_ABI int VideoOutInitializeOutputOptions(VideoOutOutputOptions* options);
KYTY_SYSV_ABI int VideoOutIsOutputSupported(int handle, uint64_t mode,
                                            const VideoOutOutputOptions* options,
                                            void* reserved_ptr, uint64_t reserved);
KYTY_SYSV_ABI int VideoOutConfigureOutput(int handle, uint64_t mode,
                                          const VideoOutOutputOptions* options, void* reserved_ptr,
                                          uint64_t reserved);
KYTY_SYSV_ABI int VideoOutSetWindowModeMargins(int handle, int top, int bottom);
KYTY_SYSV_ABI int VideoOutLatencyControlWaitBeforeInput(int handle);
KYTY_SYSV_ABI int VideoOutLatencyMeasureSetStartPoint(int handle, uint32_t point);
KYTY_SYSV_ABI int VideoOutColorSettingsSetGamma(VideoOutColorSettings* settings, float gamma);
KYTY_SYSV_ABI int VideoOutAdjustColor(int handle, const VideoOutColorSettings* settings);

} // namespace Libs::VideoOut

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_VIDEOOUT_H_ */
