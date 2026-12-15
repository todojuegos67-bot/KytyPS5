#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERSKIP_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERSKIP_H_

#include "graphics/host_gpu/renderer/barrierSkipCore.h"

#include <cstdint>

// KYTY_BARRIER_SKIP=1 (off by default): a guest CS_PARTIAL_FLUSH is held by the Vulkan layer
// (barrierSink.cpp) and recorded only before the first command that may depend on the work before
// it. A dispatch of the same renderer thread passes it only when barrierSkipCore.h judges it free of
// RAW/WAR/WAW against that work (guest ranges of every bound buffer and image). Anything not judged
// (flat/BDA memory, GDS, LDS buffer, bindless heaps, table/indirect buffers, image aliases, indirect
// dispatches, ray tracing, draws, copies, other threads) gets the barrier as before.
// Line [barrier-skip] every 5 s.
namespace Libs::Graphics::BarrierSkip {

[[nodiscard]] bool Enabled(); // KYTY_BARRIER_SKIP=1 or KYTY_EMU_BARRIER_SKIP=1

// KYTY_EMU_BARRIER_SKIP=1 (off by default, implies KYTY_BARRIER_SKIP): the emulator's own barriers
// around a judged direct dispatch (ShaderWriteHazardBarrier before a writing dispatch, ShaderAccessBarrier
// after every dispatch) are recorded as full barriers that the layer may hold exactly like a guest
// CS_PARTIAL_FLUSH: each one is a Flush() of this thread's core, so a dispatch passes everything held
// (emulator barriers and the guest flush between them) only when it is independent of all the work since
// the last recorded barrier; otherwise one barrier covering all of it is recorded right before it.
[[nodiscard]] bool EmuEnabled();

struct Mark {
	uint32_t tag         = 0; // 0: none (not a judged dispatch)
	uint64_t seq         = 0;
	bool     independent = false;
};

// Renderer thread.
[[nodiscard]] Mark NoteFlush();       // guest CS_PARTIAL_FLUSH: the barrier's tag and seq
void               NoteFullBarrier(); // any other guest barrier, recorded at once
[[nodiscard]] Mark NoteEmuBarrier();  // KYTY_EMU_BARRIER_SKIP: an emulator dispatch barrier (see EmuEnabled)
[[nodiscard]] Mark JudgeDispatch(const Access& access);
void               SetNextDispatch(const Mark& mark) noexcept; // right before Recorder().dispatch
[[nodiscard]] Mark TakeNextDispatch() noexcept;                // CommandRecorder::dispatch

// Recording thread, around the Vulkan command.
void               SetCommandDispatch(const Mark& mark) noexcept;
void               SetCommandFlush(const Mark& mark) noexcept;
[[nodiscard]] Mark TakeCommandDispatch() noexcept;
[[nodiscard]] Mark TakeCommandFlush() noexcept;

void NoteHeld(bool held) noexcept; // statistics: a flush held, or recorded at once
void NotePassed() noexcept;        // a dispatch passed a held flush
void NoteSkipped() noexcept;       // a held flush covered by a later one (never recorded)

} // namespace Libs::Graphics::BarrierSkip

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERSKIP_H_
