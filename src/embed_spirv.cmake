if(NOT DEFINED INPUT OR NOT DEFINED OUTPUT OR NOT DEFINED SYMBOL)
	message(FATAL_ERROR "embed_spirv.cmake requires INPUT, OUTPUT, and SYMBOL")
endif()

# Linear-time conversion (the old per-word string(SUBSTRING ... 8 -1) loop was O(n^2): ~60 s per large shader).
# Output is byte-identical to the previous version.
file(READ "${INPUT}" bytes HEX)
string(LENGTH "${bytes}" length)
math(EXPR remainder "${length} % 8")
if(NOT remainder EQUAL 0)
	message(FATAL_ERROR "SPIR-V byte count is not a multiple of four: ${INPUT}")
endif()

set(h "[0-9a-f][0-9a-f]")
string(REGEX REPLACE "(${h})(${h})(${h})(${h})" "0x\\4\\3\\2\\1u," words "${bytes}")
set(w "0x[0-9a-f]+u,")
string(REGEX REPLACE "(${w}${w}${w}${w}${w}${w}${w}${w})" "\\1\n" words "${words}")
file(WRITE "${OUTPUT}" "#pragma once\n#include <cstdint>\ninline constexpr uint32_t ${SYMBOL}[] = {\n${words}\n};\n")
