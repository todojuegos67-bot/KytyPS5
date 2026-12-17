#!/bin/bash
# uso: syn.sh linux|mingw file...
W=/tmp/wt-weave-b; T=$W/3rdparty; mode=$1; shift
INC="-I$W/src -I$W/src/local -I$T/VulkanMemoryAllocator/include -I$T/SPIRV-Tools/include -I$T/SPIRV-Headers/include -I$T/fmt/include -I$T/xxHash -I$T/xxhash -I$T/cpuinfo/include -I$T/renderdoc -I$T/stb -I$T/ffx-api -I$T/magic_enum/include/magic_enum -I$T/magic_enum/include -I$T/Vulkan-Headers/include -I$T/SDL3/include -I/home/claude/tracy-src/public -I/tmp/wb/gen -I/home/claude/xxh -I/tmp/wb/xx -I/tmp/wb/ov -idirafter /tmp/wb/spv -idirafter /tmp/wb/stub -idirafter /tmp/gen"
for f in "$@"; do
 if [ $mode = linux ]; then clang++ -std=c++20 -DTRACY_ENABLE -DKYTY_BUILD=1 -DKYTY_BUILD_RELEASE=2 "-DKYTY_FORMAT_PRINTF(a,b)=" -fsyntax-only -w -ferror-limit=0 -march=x86-64-v3 $INC $W/$f 2>&1 | grep -E "error:" ;
 else clang++ -std=c++20 -DTRACY_ENABLE -DKYTY_BUILD=1 -DKYTY_BUILD_RELEASE=2 "-DKYTY_FORMAT_PRINTF(a,b)=" -fsyntax-only -w -ferror-limit=0 --target=x86_64-w64-mingw32 -march=x86-64-v3 -D_WIN32 -include windows.h $INC $W/$f 2>&1 | grep -E "error:"; fi
done
