#!/bin/sh
# Builds the KYTY_EMU_BARRIER_SKIP validators. Needs the fmt and Vulkan-Headers submodules.
# A cmake_config.h for Linux and a stub tracy/Tracy.hpp are generated into $OUT/inc.
set -e
cd "$(dirname "$0")/../.."
OUT=${OUT:-/tmp/emu-sim}
mkdir -p "$OUT/inc/tracy"
printf '#define KYTY_VERSION "sim"\n#define KYTY_BUILD_REPOSITORY "sim"\n#define KYTY_RELEASE_TAG "sim"\n#define KYTY_ENDIAN KYTY_ENDIAN_LITTLE\n#define KYTY_PLATFORM KYTY_PLATFORM_LINUX\n#define KYTY_COMPILER KYTY_COMPILER_CLANG\n#define KYTY_LINKER KYTY_LINKER_LLD\n#define KYTY_BUILD KYTY_BUILD_RELEASE\n' > "$OUT/inc/cmake_config.h"
printf '#pragma once\n#include <cstdint>\n#include <cstddef>\n#define TracyFunction __func__\n#define TracyFile __FILE__\n#define TRACY_CALLSTACK 0\nnamespace tracy { struct SourceLocationData { const char* name; const char* function; const char* file; uint32_t line; uint32_t color; }; inline bool ProfilerAvailable() { return false; } struct ScopedZone { ScopedZone(const SourceLocationData*, int, bool) {} ScopedZone(const SourceLocationData*, bool = true) {} void Color(uint32_t) {} void Text(const char*, size_t) {} }; }\n' > "$OUT/inc/tracy/Tracy.hpp"
R=src/graphics/host_gpu/renderer
clang++ -std=c++20 -O2 -I src tools/wolverine/emu_barrier_skip_sim.cpp -o "$OUT/emu_sim"
clang++ -std=c++20 -O2 -Isrc -I"$OUT/inc" -I3rdparty/Vulkan-Headers/include -I3rdparty/VulkanMemoryAllocator/include \
  -I3rdparty/fmt/include -DFMT_HEADER_ONLY tools/wolverine/emu_barrier_layer_sim.cpp tools/wolverine/emu_layer_sim_stubs.cpp \
  $R/barrierSink.cpp $R/barrierSkip.cpp $R/barrierMerge.cpp src/graphics/host_gpu/vulkanCommon.cpp -o "$OUT/emu_layer_sim"
echo "built $OUT/emu_sim $OUT/emu_layer_sim"
