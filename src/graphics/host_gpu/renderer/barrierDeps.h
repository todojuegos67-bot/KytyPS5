#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERDEPS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERDEPS_H_

#include <cstdint>
#include <cstdlib>

// KYTY_BARRIER_DEPS_STATS=1 (Wolverine, measure only, nothing changes): for every guest
// CS_PARTIAL_FLUSH (EVENT_WRITE 0x46:7) the accesses of the work recorded since the previous
// flush (segment A) are compared with those of the work up to the next flush (segment B):
// buffer ranges from the buffer cache obtains and image slots, read or write. The flush could be
// skipped when B neither reads nor writes what A wrote and does not write what A read. A skipped
// flush merges A into the next one's A (the order with older work is kept by older flushes).
// Line [barrier-deps] every 5 s: flushes per frame, skippable, not judged (segment over the
// range cap), and per shader (the last dispatch before the flush).
// Not seen (so 'skippable' is an upper bound): memory a shader reaches through pointers or the
// bindless heap without an obtain, vertex/index buffers bound without an obtain.
namespace Libs::Graphics::BarrierDeps {

inline bool Enabled() noexcept {
	static const bool enabled = [] {
		const char* v = std::getenv("KYTY_BARRIER_DEPS_STATS");
		return v != nullptr && v[0] == '1';
	}();
	return enabled;
}

namespace Detail {
void NoteSlow(uint64_t begin, uint64_t end, bool write);
void DispatchSlow(uint64_t shader_hash);
void FlushSlow();
void FrameEndSlow();
} // namespace Detail

inline void NoteBuffer(uint64_t vaddr, uint64_t size, bool write) {
	if (Enabled() && size != 0) Detail::NoteSlow(vaddr, vaddr + size, write);
}
inline void NoteImage(uint32_t index, bool write) {
	if (Enabled()) {
		const uint64_t begin = (uint64_t {1} << 62u) | (uint64_t {index} << 12u);
		Detail::NoteSlow(begin, begin + 4096u, write);
	}
}
inline void NoteDispatch(uint64_t shader_hash) {
	if (Enabled()) Detail::DispatchSlow(shader_hash);
}
inline void NoteCsPartialFlush() {
	if (Enabled()) Detail::FlushSlow();
}
inline void FrameEnd() {
	if (Enabled()) Detail::FrameEndSlow();
}

} // namespace Libs::Graphics::BarrierDeps

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERDEPS_H_
