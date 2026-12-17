#pragma once
// (fork-weave-negro2) [parpadeo-negro]: images the texture cache made, counted for the detector's line (what happened
// in the frame of a black one). Relaxed increments from any thread; the detector takes differences per frame.
#include <atomic>
#include <cstdint>
namespace NegroDiag {
inline std::atomic<uint64_t> g_creadas {0};        // images made (InsertImage, each made one)
inline std::atomic<uint64_t> g_creadas_grandes {0}; // ... uncompressed, 256x256 or more: render targets most likely
} // namespace NegroDiag
