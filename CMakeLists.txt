cmake_minimum_required(VERSION 3.18...4.3)

if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0)
	set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for bundled dependencies")
endif()

get_property(KYTY_GENERATOR_IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT KYTY_GENERATOR_IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build" FORCE)
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

project(Kyty)

set(KYTY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(KYTY_TESTS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests")
set(KYTY_THIRD_PARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty")

if(CMAKE_SYSTEM_NAME MATCHES ".*Linux")
	set(LINUX TRUE)
endif()

if (NOT (WIN32 OR LINUX OR APPLE))
    message(FATAL_ERROR "only Windows, Linux, and macOS builds are supported")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

include("${KYTY_SOURCE_DIR}/utils.cmake")
include(CTest)

option(KYTY_ENABLE_CLANG_TIDY "Run clang-tidy checks during builds" OFF)

set(KYTY_BUILD_ORIGIN "Source" CACHE STRING "Build provenance shown in diagnostics")
set_property(CACHE KYTY_BUILD_ORIGIN PROPERTY STRINGS Source Official Fork)
if(NOT KYTY_BUILD_ORIGIN STREQUAL "Source" AND NOT KYTY_BUILD_ORIGIN STREQUAL "Official" AND
   NOT KYTY_BUILD_ORIGIN STREQUAL "Fork")
	message(FATAL_ERROR "KYTY_BUILD_ORIGIN must be Source, Official, or Fork")
endif()

set(KYTY_RELEASE_TAG "" CACHE STRING "Release tag embedded in official builds")
set(KYTY_BUILD_REPOSITORY "" CACHE STRING "GitHub repository embedded in fork builds")
set(KYTY_OFFICIAL_BUILD OFF)
set(KYTY_FORK_BUILD OFF)
if(KYTY_BUILD_ORIGIN STREQUAL "Official")
	if(KYTY_RELEASE_TAG STREQUAL "")
		message(FATAL_ERROR "Official builds require KYTY_RELEASE_TAG")
	endif()
	set(KYTY_OFFICIAL_BUILD ON)
elseif(KYTY_BUILD_ORIGIN STREQUAL "Fork")
	if(KYTY_BUILD_REPOSITORY STREQUAL "")
		message(FATAL_ERROR "Fork builds require KYTY_BUILD_REPOSITORY")
	endif()
	set(KYTY_FORK_BUILD ON)
endif()

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(WIN32)
	# xbyak.h includes <windows.h> itself; keep its min/max macros away from std::min/std::max.
	add_compile_definitions(NOMINMAX)
endif()

include(TestBigEndian)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(FATAL_ERROR "only 64-bit builds are supported")
endif()

test_big_endian(BIG_ENDIAN)
if(BIG_ENDIAN)
	set(KYTY_ENDIAN KYTY_ENDIAN_BIG)
else()
	set(KYTY_ENDIAN KYTY_ENDIAN_LITTLE)
endif()

if(CMAKE_BUILD_TYPE MATCHES Debug)
	set(KYTY_BUILD KYTY_BUILD_DEBUG)
else()
	set(KYTY_BUILD KYTY_BUILD_RELEASE)
endif()

if(LINUX OR APPLE)
	# macOS rides the POSIX/Linux code paths until it gets a dedicated platform
	set(KYTY_PLATFORM KYTY_PLATFORM_LINUX)
else()
	set(KYTY_PLATFORM KYTY_PLATFORM_WINDOWS)
endif()

set(CLANG FALSE)
set(GCC FALSE)
set(KYTY_CLANG_CL FALSE)
get_filename_component(KYTY_CXX_COMPILER_NAME "${CMAKE_CXX_COMPILER}" NAME_WE)
string(TOLOWER "${KYTY_CXX_COMPILER_NAME}" KYTY_CXX_COMPILER_NAME)

if(CMAKE_CXX_COMPILER_ID MATCHES "^(Apple)?Clang$")
	set(CLANG TRUE)
	set(KYTY_COMPILER CLANG)
	if(WIN32 AND KYTY_CXX_COMPILER_NAME STREQUAL "clang-cl")
		set(KYTY_CLANG_CL TRUE)
		set(KYTY_LINKER LLD_LINK)
	elseif(APPLE)
		set(KYTY_LINKER LD64) # Apple's default linker; lld flags don't apply
	else()
		set(KYTY_LINKER LLD)
	endif()
	if ((CMAKE_AR MATCHES "llvm") AND (CMAKE_CXX_COMPILER_VERSION VERSION_LESS 12.0.0) AND (CMAKE_CXX_COMPILER MATCHES "winlibs"))
		string(REPLACE "llvm-ar.exe" "ar.exe" CMAKE_AR ${CMAKE_AR}) # llvm-ar.exe 11.0.0 from winlibs is broken
	endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	set(GCC TRUE)
	set(KYTY_COMPILER GCC)
	set(KYTY_LINKER LD)
else()
	message(FATAL_ERROR "only Clang and GCC are supported; found ${CMAKE_CXX_COMPILER_ID}")
endif()

set(KYTY_PROJECT_NAME "Emulator" CACHE STRING "Project name suffix")

string(TOLOWER ${KYTY_COMPILER} KYTY_COMPILER_ID)
string(TOLOWER ${KYTY_LINKER} KYTY_LINKER_ID)

if (CLANG AND (KYTY_LINKER STREQUAL LLD))
	set(KYTY_LD_OPTIONS "-fuse-ld=lld")
endif()

if (KYTY_LINKER STREQUAL LD AND NOT LINUX)
	set(KYTY_LD_OPTIONS "-Wl,--image-base=0x100000000000")
endif()

project(Kyty${KYTY_PROJECT_NAME}${CMAKE_BUILD_TYPE}${KYTY_COMPILER} VERSION 0.3.0)

include_directories(
	${KYTY_THIRD_PARTY_DIR}/fmt/include
	${KYTY_THIRD_PARTY_DIR}/magic_enum/include/magic_enum
	${PROJECT_BINARY_DIR}
	${KYTY_SOURCE_DIR}
)

set(KYTY_VERSION "${PROJECT_VERSION}")

configure_file(
  ${KYTY_SOURCE_DIR}/cmake_config.h.in
  ${PROJECT_BINARY_DIR}/cmake_config.h
  )

find_package(Git)

add_custom_target(KytyGitVersion
	COMMAND ${CMAKE_COMMAND}
		-D INPUT_FILE=${KYTY_SOURCE_DIR}/kytyGitVersion.h.in
		-D OUTPUT_FILE=${PROJECT_BINARY_DIR}/kytyGitVersion.h
		-D GIT_EXECUTABLE=${GIT_EXECUTABLE}
		-D GIT_WORKING_DIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}
		-P ${KYTY_SOURCE_DIR}/generate_version.cmake
	# (ram-23) The shader translator's identity (KYTY_TRANSLATOR_ID): the prefetch cache's key instead of the commit.
	COMMAND ${CMAKE_COMMAND}
		-D SOURCE_DIR=${KYTY_SOURCE_DIR}
		-D OUTPUT_FILE=${PROJECT_BINARY_DIR}/kytyTranslatorId.h
		-D GIT_EXECUTABLE=${GIT_EXECUTABLE}
		-D GIT_WORKING_DIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}
		-D "COMPILER=${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} ${CMAKE_SYSTEM_NAME} ${CMAKE_BUILD_TYPE}"
		-P ${KYTY_SOURCE_DIR}/generate_translator_id.cmake
	BYPRODUCTS ${PROJECT_BINARY_DIR}/kytyGitVersion.h ${PROJECT_BINARY_DIR}/kytyTranslatorId.h
	COMMENT "Generate kytyGitVersion.h and kytyTranslatorId.h"
	VERBATIM
)

# (precomp-causa) pass-states.json inside kyty_shader_precompile.exe (static-seeds.cpp EmbeddedStates): the release's zip of
# 12/2026 came without tools/local/static-precompile, no seed file was made and every shard of "Preparar shaders" failed
# ("shard0of512-seeds"). Its bytes as a C array, remade whenever the file changes (written only when they differ).
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/kyty-pass-states.cmake)
kyty_pass_states_inc("${CMAKE_CURRENT_SOURCE_DIR}/tools/local/static-precompile/pass-states.json" "${PROJECT_BINARY_DIR}/kytyPassStates.inc")

add_library(kyty_git_version INTERFACE)
add_dependencies(kyty_git_version KytyGitVersion)

if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 12.0.0)
	list(APPEND KYTY_IWYU
		kyty_emulator
		common
		#launcher
	)
	list(APPEND KYTY_CLANG_TIDY
		kyty_emulator
		#common
		launcher
	)
endif()

option(KYTY_BUILD_LAUNCHER "Build Qt launcher" ON)

# Windows: the emulator's operator new/delete from mimalloc under KYTY_SPECULATE=4 (src/main.cpp; KYTY_MIMALLOC=0 / 1
# at run time chooses the CRT heap / mimalloc; mode 0 keeps the CRT heap). Vendored: 3rdparty/mimalloc, v2.5.2.
# (Linux: not built; preload libmimalloc.so instead.)
if(WIN32)
	set(kyty_mimalloc_default ON)
else()
	set(kyty_mimalloc_default OFF)
endif()
option(KYTY_MIMALLOC "Windows: operator new/delete from mimalloc (vendored, v2.5.2)" ${kyty_mimalloc_default})
if(KYTY_MIMALLOC AND NOT WIN32)
	message(FATAL_ERROR "KYTY_MIMALLOC is Windows-only (src/main.cpp); on Linux preload libmimalloc.so")
endif()

# A build for the Steam Deck (tools/local/deck/build-deck.sh: -march=znver2, Linux): KYTY_STEAM_DECK=1 in the code
# selects its defaults and code paths: four Zen 2 cores, an RDNA 2 GPU of 8 compute units, 16 GB of memory the two
# share.
option(KYTY_STEAM_DECK "Build for the Steam Deck" OFF)
if(KYTY_STEAM_DECK)
	add_compile_definitions(KYTY_STEAM_DECK=1)
endif()

config_compiler_and_linker()

# KYTY_PGO_GENERATE's counters: fe, clang's front-end kind, or ir, LLVM's IR-level kind. KYTY_PGO_USE reads either
# (llvm-profdata files of the two kinds don't merge, so a profile is trained all in one kind).
set(KYTY_PGO_KIND "fe" CACHE STRING "Instrumented build's profile kind: fe or ir")
set_property(CACHE KYTY_PGO_KIND PROPERTY STRINGS fe ir)
if(KYTY_PGO_KIND STREQUAL "ir")
	set(kyty_pgo_generate_flag -fprofile-generate)
elseif(KYTY_PGO_KIND STREQUAL "fe")
	set(kyty_pgo_generate_flag -fprofile-instr-generate)
else()
	message(FATAL_ERROR "KYTY_PGO_KIND: fe or ir, not ${KYTY_PGO_KIND}")
endif()

if(KYTY_CLANG_CL)
	# The Linux release is built with -O3 -march=native, ThinLTO and a PGO profile; the same for
	# Windows Release builds (clang-cl + lld-link + llvm-lib).
	option(KYTY_NATIVE_OPT "Release: -O3 -march=KYTY_MARCH" ON)
	# A build for other PCs: x86-64-v3 (AVX2, FMA, BMI2). native also takes this CPU's newer
	# extensions (GFNI, AVX-VNNI), which crash CPUs without them at the first use.
	set(KYTY_MARCH "x86-64-v3" CACHE STRING "Release: the -march of KYTY_NATIVE_OPT (x86-64-v3 for other PCs)") # (11-23) AVX2: native put AVX-512 in the exe and it died at start (0xc000001d) on CPUs without it. Traido de todojuegos67-bot/kytyps5 (GPL-2)
	if(NOT KYTY_MARCH MATCHES "^x86-64(-v2|-v3)?$")
		message(WARNING "KYTY_MARCH=${KYTY_MARCH} not allowed: x86-64-v3 used")
		set(KYTY_MARCH "x86-64-v3" CACHE STRING "Release: the -march of KYTY_NATIVE_OPT (x86-64-v3 for other PCs)" FORCE)
	endif()
	option(KYTY_THIN_LTO "Release: ThinLTO" ON)
	option(KYTY_PGO_GENERATE "Instrumented build; the live command `pgo <file>` writes the profile" OFF)
	set(KYTY_PGO_USE "" CACHE FILEPATH "llvm-profdata output to optimize with (empty: none)")
	if(KYTY_NATIVE_OPT)
		add_compile_options("$<$<CONFIG:Release>:/clang:-O3>" "$<$<CONFIG:Release>:/clang:-march=${KYTY_MARCH}>")
	endif()
	if(KYTY_THIN_LTO)
		add_compile_options("$<$<CONFIG:Release>:-flto=thin>")
		add_link_options("$<$<CONFIG:Release>:/opt:lldltojobs=all>")
	endif()
	if(KYTY_PGO_GENERATE)
		cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH kyty_llvm_bin)
		file(GLOB kyty_profile_runtime "${kyty_llvm_bin}/../lib/clang/*/lib/windows/clang_rt.profile-x86_64.lib")
		if(NOT kyty_profile_runtime)
			message(FATAL_ERROR "KYTY_PGO_GENERATE: clang_rt.profile-x86_64.lib not found next to ${CMAKE_CXX_COMPILER}")
		endif()
		list(GET kyty_profile_runtime 0 kyty_profile_runtime)
		add_compile_options(${kyty_pgo_generate_flag})
		add_compile_definitions(KYTY_PGO_GENERATE=1)
		link_libraries("${kyty_profile_runtime}")
	elseif(KYTY_PGO_USE)
		add_compile_options("-fprofile-instr-use=${KYTY_PGO_USE}" -Wno-profile-instr-unprofiled
		                    -Wno-profile-instr-out-of-date -Wno-backend-plugin)
	endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	# Linux: the same PGO switches. The profile must be made on Linux (tools/pgo is clang-cl's).
	option(KYTY_PGO_GENERATE "Instrumented build; the live command `pgo <file>` writes the profile" OFF)
	set(KYTY_PGO_USE "" CACHE FILEPATH "llvm-profdata output to optimize with (empty: none)")
	if(KYTY_PGO_GENERATE)
		add_compile_options(${kyty_pgo_generate_flag})
		add_link_options(${kyty_pgo_generate_flag})
		add_compile_definitions(KYTY_PGO_GENERATE=1)
	elseif(KYTY_PGO_USE)
		add_compile_options("-fprofile-instr-use=${KYTY_PGO_USE}" -Wno-profile-instr-unprofiled
		                    -Wno-profile-instr-out-of-date -Wno-backend-plugin)
	endif()
endif()

add_subdirectory("${KYTY_THIRD_PARTY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/3rdparty")
add_subdirectory("${KYTY_SOURCE_DIR}/common" "${CMAKE_CURRENT_BINARY_DIR}/common")

file(GLOB kyty_emulator_src CONFIGURE_DEPENDS
	"${KYTY_SOURCE_DIR}/libs/*.cpp"
	"${KYTY_SOURCE_DIR}/libs/*.h"
	"${KYTY_SOURCE_DIR}/graphics/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/*.h"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/*.h"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/command_processor/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/command_processor/*.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/*.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/*.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/cache/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/cache/*.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/image/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/image/*.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/cfg/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/cfg/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/translate/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/translate/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/backend/spirv/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/backend/spirv/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/opcodes/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/opcodes/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/opcodes/*.inc"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/*.h"
	"${KYTY_SOURCE_DIR}/graphics/presentation/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/presentation/*.h"
	"${KYTY_SOURCE_DIR}/graphics/presentation/window/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/presentation/window/*.h"
	"${KYTY_SOURCE_DIR}/kernel/*.cpp"
	"${KYTY_SOURCE_DIR}/kernel/*.h"
	"${KYTY_SOURCE_DIR}/loader/*.cpp"
	"${KYTY_SOURCE_DIR}/loader/*.h"
)

find_program(KYTY_GLSLANG_VALIDATOR glslangValidator REQUIRED)
set(gpu_tiler_shader_dir "${KYTY_SOURCE_DIR}/graphics/host_gpu/shaders")
set(gpu_tiler_generated_dir "${PROJECT_BINARY_DIR}/gpu_tiler_shaders")
file(GLOB gpu_tiler_shader_includes CONFIGURE_DEPENDS "${gpu_tiler_shader_dir}/gpu_tiler_*.inc")
# A SPIR-V module of gpu_tiler_<source>.comp compiled with the defines that follow, embedded as GPU_TILER_<NAME>_SPV.
function(kyty_gpu_tiler_shader name source)
	set(shader_source "${gpu_tiler_shader_dir}/gpu_tiler_${source}.comp")
	set(shader_spv "${gpu_tiler_generated_dir}/gpu_tiler_${name}.spv")
	set(shader_header "${gpu_tiler_generated_dir}/gpu_tiler_${name}_spv.h")
	string(TOUPPER "GPU_TILER_${name}_SPV" shader_symbol)
	add_custom_command(
		OUTPUT "${shader_header}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
		COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os ${ARGN}
		        "-I${gpu_tiler_shader_dir}" -o "${shader_spv}" "${shader_source}"
		COMMAND ${CMAKE_COMMAND} -DINPUT=${shader_spv} -DOUTPUT=${shader_header}
		        -DSYMBOL=${shader_symbol} -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
		DEPENDS "${shader_source}" ${gpu_tiler_shader_includes}
		VERBATIM
	)
	set(gpu_tiler_shader_headers ${gpu_tiler_shader_headers} "${shader_header}" PARENT_SCOPE)
endfunction()
# The tile/detile modules: one per direction, block family (TileBlockFamily's order) and element size, listed in
# gpu_tiler_variants.h in TileManager's pipeline slot order. Constants, not specialization constants (issue #43).
set(gpu_tiler_families standard256 standard4 standard4_3d standard64 standard64_3d prt prt_3d render_target depth)
set(gpu_tiler_variant_includes "")
set(gpu_tiler_variant_entries "")
foreach(tile 0 1)
	foreach(family IN LISTS gpu_tiler_families)
		foreach(element 1 2 4 8 16)
			set(variant "${family}_e${element}_t${tile}")
			kyty_gpu_tiler_shader(${variant} ${family} -DTILER_ELEMENT_BYTES=${element}u -DTILER_TILE=${tile}u)
			string(TOUPPER "GPU_TILER_${variant}_SPV" variant_symbol)
			string(APPEND gpu_tiler_variant_includes "#include \"gpu_tiler_shaders/gpu_tiler_${variant}_spv.h\"\n")
			string(APPEND gpu_tiler_variant_entries "\t{${variant_symbol}, std::size(${variant_symbol})},\n")
		endforeach()
	endforeach()
endforeach()
file(MAKE_DIRECTORY "${gpu_tiler_generated_dir}")
file(CONFIGURE OUTPUT "${gpu_tiler_generated_dir}/gpu_tiler_variants.h" @ONLY CONTENT
"#pragma once
// Generated by CMakeLists.txt: the tiler's modules in TileManager's pipeline slot order.
#include <cstddef>
#include <cstdint>
#include <iterator>
${gpu_tiler_variant_includes}
struct GpuTilerModule {
	const uint32_t* code;
	size_t          words;
};
inline constexpr GpuTilerModule GPU_TILER_VARIANTS[] = {
${gpu_tiler_variant_entries}};
")
kyty_gpu_tiler_shader(promote_d16_to_d24 promote_d16 -DTILER_D32=0u)
kyty_gpu_tiler_shader(promote_d16_to_d32 promote_d16 -DTILER_D32=1u)
kyty_gpu_tiler_shader(demote_d24_to_d16 demote_d16 -DTILER_D32=0u)
kyty_gpu_tiler_shader(demote_d32_to_d16 demote_d16 -DTILER_D32=1u)
kyty_gpu_tiler_shader(swap_bgra16 swap_bgra16)

set(fault_buffer_shader_source "${gpu_tiler_shader_dir}/fault_buffer_process.comp")
set(fault_buffer_shader_spv "${gpu_tiler_generated_dir}/fault_buffer_process.spv")
set(fault_buffer_shader_header "${gpu_tiler_generated_dir}/fault_buffer_process_spv.h")
add_custom_command(
	OUTPUT "${fault_buffer_shader_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -DCACHING_PAGEBITS=14 -DMAX_PAGE_FAULTS=1024 -DFAULT_WORDS_PER_INVOCATION=16u
	        -o "${fault_buffer_shader_spv}" "${fault_buffer_shader_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${fault_buffer_shader_spv} -DOUTPUT=${fault_buffer_shader_header}
	        -DSYMBOL=FAULT_BUFFER_PROCESS_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${fault_buffer_shader_source}"
	VERBATIM
)
list(APPEND kyty_emulator_src "${fault_buffer_shader_header}")
list(APPEND kyty_emulator_src ${gpu_tiler_shader_headers})

# Packed LOD report shader used by the buffer cache's report path.
set(lod_stats_pack_source "${KYTY_SOURCE_DIR}/local/lod-stats-pack.comp")
set(lod_stats_pack_spv "${gpu_tiler_generated_dir}/lod_stats_pack.spv")
set(lod_stats_pack_header "${gpu_tiler_generated_dir}/lod_stats_pack_spv.h")
add_custom_command(
	OUTPUT "${lod_stats_pack_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${lod_stats_pack_spv}" "${lod_stats_pack_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${lod_stats_pack_spv} -DOUTPUT=${lod_stats_pack_header}
	        -DSYMBOL=LOD_STATS_PACK_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${lod_stats_pack_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${lod_stats_pack_header}")

# The game's exposure on the upscaled image of its super resolution path (renderSuperResolution.cpp).
set(sr_exposure_source "${KYTY_SOURCE_DIR}/local/sr-exposure.comp")
set(sr_exposure_spv "${gpu_tiler_generated_dir}/sr_exposure.spv")
set(sr_exposure_header "${gpu_tiler_generated_dir}/sr_exposure_spv.h")
add_custom_command(
	OUTPUT "${sr_exposure_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${sr_exposure_spv}" "${sr_exposure_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${sr_exposure_spv} -DOUTPUT=${sr_exposure_header}
	        -DSYMBOL=SR_EXPOSURE_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${sr_exposure_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${sr_exposure_header}")
# ... and with DLSS's sharpening (KYTY_DLSS_SHARPNESS, sr-sharpen.comp).
set(sr_sharpen_source "${KYTY_SOURCE_DIR}/local/sr-sharpen.comp")
set(sr_sharpen_spv "${gpu_tiler_generated_dir}/sr_sharpen.spv")
set(sr_sharpen_header "${gpu_tiler_generated_dir}/sr_sharpen_spv.h")
add_custom_command(
	OUTPUT "${sr_sharpen_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${sr_sharpen_spv}" "${sr_sharpen_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${sr_sharpen_spv} -DOUTPUT=${sr_sharpen_header}
	        -DSYMBOL=SR_SHARPEN_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${sr_sharpen_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${sr_sharpen_header}")
# (fork) Nuestro FSR 4's input pass (fsr4-prep.comp: the depth copy and the game's exposure for the model).
set(fsr4_prep_source "${KYTY_SOURCE_DIR}/local/fsr4-prep.comp")
set(fsr4_prep_spv "${gpu_tiler_generated_dir}/fsr4_prep.spv")
set(fsr4_prep_header "${gpu_tiler_generated_dir}/fsr4_prep_spv.h")
add_custom_command(
	OUTPUT "${fsr4_prep_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${fsr4_prep_spv}" "${fsr4_prep_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${fsr4_prep_spv} -DOUTPUT=${fsr4_prep_header}
	        -DSYMBOL=FSR4_PREP_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${fsr4_prep_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${fsr4_prep_header}")
# Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_DOF, la profundidad de campo del lanzador (dof.comp).
set(dof_source "${KYTY_SOURCE_DIR}/local/dof.comp")
set(dof_spv "${gpu_tiler_generated_dir}/dof.spv")
set(dof_header "${gpu_tiler_generated_dir}/dof_spv.h")
add_custom_command(
	OUTPUT "${dof_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${dof_spv}" "${dof_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${dof_spv} -DOUTPUT=${dof_header}
	        -DSYMBOL=DOF_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${dof_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${dof_header}")
# Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_GTAO, la oclusión ambiental avanzada (gtao.comp).
set(gtao_source "${KYTY_SOURCE_DIR}/local/gtao.comp")
set(gtao_spv "${gpu_tiler_generated_dir}/gtao.spv")
set(gtao_header "${gpu_tiler_generated_dir}/gtao_spv.h")
add_custom_command(
	OUTPUT "${gtao_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${gtao_spv}" "${gtao_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${gtao_spv} -DOUTPUT=${gtao_header}
	        -DSYMBOL=GTAO_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${gtao_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${gtao_header}")
# Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSGI, la luz RT en pantalla (ssgi.comp).
set(ssgi_source "${KYTY_SOURCE_DIR}/local/ssgi.comp")
set(ssgi_spv "${gpu_tiler_generated_dir}/ssgi.spv")
set(ssgi_header "${gpu_tiler_generated_dir}/ssgi_spv.h")
add_custom_command(
	OUTPUT "${ssgi_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${ssgi_spv}" "${ssgi_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${ssgi_spv} -DOUTPUT=${ssgi_header}
	        -DSYMBOL=SSGI_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${ssgi_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${ssgi_header}")
# (fork-weave-rt2, trozo 1) KYTY_HWRT: el gather a mundo de la captura de la escena (src/local/hwrt-scene.cpp).
set(hwrt_gather_source "${KYTY_SOURCE_DIR}/local/hwrt-gather.comp")
set(hwrt_gather_spv "${gpu_tiler_generated_dir}/hwrt_gather.spv")
set(hwrt_gather_header "${gpu_tiler_generated_dir}/hwrt_gather_spv.h")
add_custom_command(
	OUTPUT "${hwrt_gather_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${hwrt_gather_spv}" "${hwrt_gather_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${hwrt_gather_spv} -DOUTPUT=${hwrt_gather_header}
	        -DSYMBOL=HWRT_GATHER_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${hwrt_gather_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${hwrt_gather_header}")
# (fork-weave-rt3) Traído de kyty-base-multihilo: KYTY_RT_REFLECTIONS, los Reflejos RT en pantalla (src/local/rt-reflections.cpp).
set(rt_reflections_source "${KYTY_SOURCE_DIR}/local/rt-reflections.comp")
set(rt_reflections_spv "${gpu_tiler_generated_dir}/rt_reflections.spv")
set(rt_reflections_header "${gpu_tiler_generated_dir}/rt_reflections_spv.h")
add_custom_command(
	OUTPUT "${rt_reflections_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${rt_reflections_spv}" "${rt_reflections_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${rt_reflections_spv} -DOUTPUT=${rt_reflections_header}
	        -DSYMBOL=RT_REFLECTIONS_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${rt_reflections_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${rt_reflections_header}")
# (fork-weave-rt3) Traído de kyty-base-multihilo: KYTY_RT_REFLECTIONS, el relleno por TLAS del Hibrido (src/local/rt-reflections.cpp).
set(rt_refl_hw_source "${KYTY_SOURCE_DIR}/local/rt-refl-hw.comp")
set(rt_refl_hw_spv "${gpu_tiler_generated_dir}/rt_refl_hw.spv")
set(rt_refl_hw_header "${gpu_tiler_generated_dir}/rt_refl_hw_spv.h")
add_custom_command(
	OUTPUT "${rt_refl_hw_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${rt_refl_hw_spv}" "${rt_refl_hw_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${rt_refl_hw_spv} -DOUTPUT=${rt_refl_hw_header}
	        -DSYMBOL=RT_REFL_HW_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${rt_refl_hw_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${rt_refl_hw_header}")
# Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSR, los reflejos en pantalla (ssr.comp).
set(ssr_source "${KYTY_SOURCE_DIR}/local/ssr.comp")
set(ssr_spv "${gpu_tiler_generated_dir}/ssr.spv")
set(ssr_header "${gpu_tiler_generated_dir}/ssr_spv.h")
add_custom_command(
	OUTPUT "${ssr_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${ssr_spv}" "${ssr_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${ssr_spv} -DOUTPUT=${ssr_header}
	        -DSYMBOL=SSR_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${ssr_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${ssr_header}")
# (fork-weave) Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_RT_SHADOWS, el sol de la luz volumétrica (cshadow.comp).
set(cshadow_source "${KYTY_SOURCE_DIR}/local/cshadow.comp")
set(cshadow_spv "${gpu_tiler_generated_dir}/cshadow.spv")
set(cshadow_header "${gpu_tiler_generated_dir}/cshadow_spv.h")
add_custom_command(
	OUTPUT "${cshadow_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${cshadow_spv}" "${cshadow_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${cshadow_spv} -DOUTPUT=${cshadow_header}
	        -DSYMBOL=CSHADOW_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${cshadow_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${cshadow_header}")
# Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_GODRAYS, la luz volumétrica y las motas (godrays.comp).
set(godrays_source "${KYTY_SOURCE_DIR}/local/godrays.comp")
set(godrays_spv "${gpu_tiler_generated_dir}/godrays.spv")
set(godrays_header "${gpu_tiler_generated_dir}/godrays_spv.h")
add_custom_command(
	OUTPUT "${godrays_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${godrays_spv}" "${godrays_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${godrays_spv} -DOUTPUT=${godrays_header}
	        -DSYMBOL=GODRAYS_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${godrays_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${godrays_header}")
# Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_KBM_WARP, la cámara instantánea (kbm-warp.comp).
set(kbm_warp_source "${KYTY_SOURCE_DIR}/local/kbm-warp.comp")
set(kbm_warp_spv "${gpu_tiler_generated_dir}/kbm_warp.spv")
set(kbm_warp_header "${gpu_tiler_generated_dir}/kbm_warp_spv.h")
add_custom_command(
	OUTPUT "${kbm_warp_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${kbm_warp_spv}" "${kbm_warp_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${kbm_warp_spv} -DOUTPUT=${kbm_warp_header}
	        -DSYMBOL=KBM_WARP_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${kbm_warp_source}" "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	VERBATIM
)
list(APPEND kyty_emulator_src "${kbm_warp_header}")

set(gpu_blit_generated_dir "${PROJECT_BINARY_DIR}/gpu_blit_shaders")
set(gpu_blit_shader_sources
	"${gpu_tiler_shader_dir}/gpu_blit_fs_triangle.vert"
	"${gpu_tiler_shader_dir}/gpu_blit_color_to_ms_depth.frag"
	"${gpu_tiler_shader_dir}/gpu_imgui_hdr.frag"
	"${gpu_tiler_shader_dir}/fsr_hud_mask.frag"
	"${gpu_tiler_shader_dir}/present_dither.frag"
	"${gpu_tiler_shader_dir}/present_hdr_tonemap.frag"
)
foreach(shader_source IN LISTS gpu_blit_shader_sources)
	get_filename_component(shader_name "${shader_source}" NAME_WE)
	set(shader_spv "${gpu_blit_generated_dir}/${shader_name}.spv")
	set(shader_header "${gpu_blit_generated_dir}/${shader_name}_spv.h")
	string(TOUPPER "${shader_name}_SPV" shader_symbol)
	add_custom_command(
		OUTPUT "${shader_header}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_blit_generated_dir}"
		COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
		        "-I${gpu_tiler_shader_dir}" -o "${shader_spv}" "${shader_source}"
		COMMAND ${CMAKE_COMMAND} -DINPUT=${shader_spv} -DOUTPUT=${shader_header}
		        -DSYMBOL=${shader_symbol} -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
		DEPENDS "${shader_source}"
		VERBATIM
	)
	list(APPEND gpu_blit_shader_headers "${shader_header}")
endforeach()
list(APPEND kyty_emulator_src ${gpu_blit_shader_headers})

list(APPEND kyty_emulator_src
	"${KYTY_SOURCE_DIR}/emulator.h"
	"${KYTY_SOURCE_DIR}/emulator.cpp"
	"${KYTY_SOURCE_DIR}/local/local-platform.h"
	"${KYTY_SOURCE_DIR}/local/local-platform.cpp"
	"${KYTY_SOURCE_DIR}/local/frame-gen.h"
	"${KYTY_SOURCE_DIR}/local/frame-gen.cpp"
	"${KYTY_SOURCE_DIR}/local/frame-gen-hudless.h"
	"${KYTY_SOURCE_DIR}/local/frame-gen-hudless.cpp"
	"${KYTY_SOURCE_DIR}/local/screenshot.h"
	"${KYTY_SOURCE_DIR}/local/screenshot.cpp"
	"${KYTY_SOURCE_DIR}/local/anti-lag.h"
	"${KYTY_SOURCE_DIR}/local/anti-lag.cpp"
	"${KYTY_SOURCE_DIR}/local/textura-final-registro.h" # (textura-final) una sola copia de las texturas del streaming
	"${KYTY_SOURCE_DIR}/local/textura-final.h"
	"${KYTY_SOURCE_DIR}/local/textura-final.cpp"
	"${KYTY_SOURCE_DIR}/local/fsr-native.h"
	"${KYTY_SOURCE_DIR}/local/fsr-native.cpp"
	"${KYTY_SOURCE_DIR}/local/xess-sr.cpp" # Traído de todojuegos67-bot/kytyps5 (GPL-2): XeSS
	"${KYTY_SOURCE_DIR}/local/fsr4-linux.h"
	"${KYTY_SOURCE_DIR}/local/fsr4-linux.cpp"
	"${KYTY_SOURCE_DIR}/local/fsr4-sr.h" # (fork) nuestro FSR 4, traído de todojuegos67-bot/kytyps5 (GPL-2)
	"${KYTY_SOURCE_DIR}/local/fsr4-sr.cpp"
	"${KYTY_SOURCE_DIR}/local/dof.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_DOF
	"${KYTY_SOURCE_DIR}/local/dof.cpp"
	"${KYTY_SOURCE_DIR}/local/gtao.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_GTAO
	"${KYTY_SOURCE_DIR}/local/gtao.cpp"
	"${KYTY_SOURCE_DIR}/local/efectos-comun.h" # (fork-weave-efectos)
	"${KYTY_SOURCE_DIR}/local/gbuf-captura.h"
	"${KYTY_SOURCE_DIR}/local/gbuf-captura.cpp"
	"${KYTY_SOURCE_DIR}/local/rt-weave.h"
	"${KYTY_SOURCE_DIR}/local/rt-dispositivo.h"
	"${KYTY_SOURCE_DIR}/local/rt-dispositivo.cpp"
	"${KYTY_SOURCE_DIR}/local/hwrt-puro.h"
	"${KYTY_SOURCE_DIR}/local/hwrt-scene.h"
	"${KYTY_SOURCE_DIR}/local/hwrt-scene.cpp"
	"${KYTY_SOURCE_DIR}/local/rt-reflections.h" # (fork-weave-rt3) Traído de kyty-base-multihilo: KYTY_RT_REFLECTIONS
	"${KYTY_SOURCE_DIR}/local/rt-reflections.cpp"
	"${KYTY_SOURCE_DIR}/local/rt-refl-captura.cpp"
	"${KYTY_SOURCE_DIR}/local/ssgi.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSGI
	"${KYTY_SOURCE_DIR}/local/ssgi.cpp"
	"${KYTY_SOURCE_DIR}/local/ssr.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSR
	"${KYTY_SOURCE_DIR}/local/ssr.cpp"
	"${KYTY_SOURCE_DIR}/local/cshadow.h" # (fork-weave) Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_RT_SHADOWS (el sol de la luz volumétrica)
	"${KYTY_SOURCE_DIR}/local/cshadow.cpp"
	"${KYTY_SOURCE_DIR}/local/godrays.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_GODRAYS / KYTY_MOTES
	"${KYTY_SOURCE_DIR}/local/godrays.cpp"
	"${KYTY_SOURCE_DIR}/local/kbm-warp.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_KBM_WARP
	"${KYTY_SOURCE_DIR}/local/kbm-warp.cpp"
	"${KYTY_SOURCE_DIR}/local/perf-overlay.h"
	"${KYTY_SOURCE_DIR}/local/perf-overlay.cpp"
	"${KYTY_SOURCE_DIR}/local/audio-vigia.h" # Traído de todojuegos67-bot/kytyps5 (GPL-2): [audio-hueco]
	"${KYTY_SOURCE_DIR}/local/audio-vigia.cpp"
	"${KYTY_SOURCE_DIR}/local/perfil-juego.cpp"
	"${KYTY_SOURCE_DIR}/local/resource-plan-serial.h"
	"${KYTY_SOURCE_DIR}/local/resource-plan-serial.cpp"
	"${KYTY_SOURCE_DIR}/local/jit-arena.h"
	"${KYTY_SOURCE_DIR}/local/jit-arena.cpp"
	"${KYTY_SOURCE_DIR}/local/weave.h"
	"${KYTY_SOURCE_DIR}/local/weave-parcel.h"
	"${KYTY_SOURCE_DIR}/local/weave.cpp"
)
list(REMOVE_DUPLICATES kyty_emulator_src)

if (KYTY_CLANG_CL)
	set_source_files_properties(${kyty_emulator_src} PROPERTIES COMPILE_FLAGS "-Wno-pragma-pack -Wno-deprecated-declarations -D_TIMESPEC_DEFINED")
endif()

set(kyty_emulator_link_libraries common Vulkan::Headers spirv-tools-opt spirv-tools SDL2-static imgui xxhash FFmpeg::ffmpeg fmt::fmt nlohmann_json::nlohmann_json LibAtrac9 kyty_git_version Zydis::Zydis xbyak::xbyak opus libzstd_static)
# Linux and Windows: AMD FidelityFX FSR 3 built from source (3rdparty/fidelityfx) for KYTY_UPSCALER=fsr
# (src/local/fsr-native.h); Windows' FSR frame generation loads AMD's runtime instead (frame-gen.cpp).
if (LINUX OR WIN32)
	list(APPEND kyty_emulator_link_libraries kyty_fidelityfx)
endif()

# Linux system libraries required by the static FFmpeg archive.
if(LINUX)
	find_package(Threads REQUIRED)
	list(APPEND kyty_emulator_link_libraries m ${CMAKE_DL_LIBS} Threads::Threads)

	# Optional FFmpeg dependencies.
	find_package(ZLIB)
	if(ZLIB_FOUND)
		list(APPEND kyty_emulator_link_libraries ZLIB::ZLIB)
	endif()
	find_library(KYTY_BZ2_LIBRARY bz2)
	if(KYTY_BZ2_LIBRARY)
		list(APPEND kyty_emulator_link_libraries ${KYTY_BZ2_LIBRARY})
	endif()
	find_library(KYTY_LZMA_LIBRARY lzma)
	if(KYTY_LZMA_LIBRARY)
		list(APPEND kyty_emulator_link_libraries ${KYTY_LZMA_LIBRARY})
	endif()
endif()

set(inc_headers
	${KYTY_SOURCE_DIR}
	${KYTY_SOURCE_DIR}/local
	${KYTY_THIRD_PARTY_DIR}/SDL2/include
	${KYTY_THIRD_PARTY_DIR}/VulkanMemoryAllocator/include
	${KYTY_THIRD_PARTY_DIR}/SPIRV-Tools/include
	${KYTY_THIRD_PARTY_DIR}/fmt/include
	${KYTY_THIRD_PARTY_DIR}/xxhash
	${KYTY_THIRD_PARTY_DIR}/cpuinfo/include
	${KYTY_THIRD_PARTY_DIR}/renderdoc
	${KYTY_THIRD_PARTY_DIR}/stb
)

if (KYTY_CLANG_CL)
	list(APPEND kyty_emulator_link_libraries winpthread)
	list(APPEND inc_headers
		${KYTY_THIRD_PARTY_DIR}/winpthread/include
	)
endif()

list(APPEND check_headers
	${KYTY_SOURCE_DIR}
)

function(add_kyty_full_emulator_test target source)
	add_executable(${target} EXCLUDE_FROM_ALL ${source} ${kyty_emulator_src})
	target_link_libraries(${target} ${kyty_emulator_link_libraries})
	target_include_directories(${target} PRIVATE ${inc_headers})
	# These targets share the emulator's sources: give them its linker too, or ThinLTO objects
	# fail to resolve on a stock toolchain (GNU ld has no ThinLTO without the LLVM plugin).
	if(KYTY_LD_OPTIONS)
		target_link_options(${target} PRIVATE ${KYTY_LD_OPTIONS})
	endif()
	if (WIN32)
		target_link_libraries(${target} iphlpapi)
	endif()
	if (KYTY_CLANG_CL)
		target_link_libraries(${target} onecore)
		# The threads' stacks as the emulator's (below): the driver compiles pipelines on the calling thread.
		target_link_options(${target} PRIVATE "/STACK:16777216")
		add_custom_command(TARGET ${target} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${KYTY_THIRD_PARTY_DIR}/winpthread/bin/libwinpthread-1.dll" $<TARGET_FILE_DIR:${target}>/libwinpthread-1.dll)
	endif()
	# The macOS x86_64 guest address space needs its .zerofill segments anchored
	# by linker flags, or the kernel kills the binary on load (posix_spawn EIO).
	configure_macos_guest_address_space(${target})
endfunction()

function(configure_macos_guest_address_space target)
	if(APPLE AND (CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64" OR
			(NOT CMAKE_OSX_ARCHITECTURES AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")))
		target_sources(${target} PRIVATE "${KYTY_SOURCE_DIR}/kernel/macosGuestAddressSpace.cpp")
		target_compile_definitions(${target} PRIVATE KYTY_LINKED_GUEST_ADDRESS_SPACE=1)
		target_link_options(${target} PRIVATE
			-Wl,-ld_classic,-no_pie,-no_fixup_chains,-no_huge,-pagezero_size,0x40000,-segaddr,SYSTEM_MANAGED,0x40000,-segaddr,SYSTEM_RESERVED,0x7ffffc000,-segaddr,USER_AREA,0x7000000000,-image_base,0x700000000000)
	endif()
endfunction()

add_kyty_full_emulator_test(shader_cfg_tests "${KYTY_TESTS_DIR}/shaderCfgTests.cpp")
add_kyty_full_emulator_test(xpr_replay_tests "${KYTY_TESTS_DIR}/XprReplayTests.cpp")
# The static shader precompile, a program of its own (src/local/shader-precompile.cpp): the emulator's
# sources, built like the emulator (the same SPIR-V), with the precompile code of pipelineCache.cpp.
add_kyty_full_emulator_test(kyty_shader_precompile "${KYTY_SOURCE_DIR}/local/shader-precompile.cpp")
target_compile_definitions(kyty_shader_precompile PRIVATE KYTY_STATIC_PRECOMPILE=1)
# --make-seeds: the seed file from the game's files (the port of tools/local/static-precompile/precompile.py
# seeds); in the precompile program only, the emulator does not read the game's shader bundles.
target_sources(kyty_shader_precompile PRIVATE "${KYTY_SOURCE_DIR}/local/static-seeds.h"
	"${KYTY_SOURCE_DIR}/local/static-seeds.cpp")
# --make-hints and --apply-hints: the specialization hints a release ships (zstd-compressed, as .zar games are).
target_sources(kyty_shader_precompile PRIVATE "${KYTY_SOURCE_DIR}/local/shader-hints.h"
	"${KYTY_SOURCE_DIR}/local/shader-hints.cpp")
target_link_libraries(kyty_shader_precompile libzstd_static)
if (WIN32)
	target_link_libraries(kyty_shader_precompile opengl32 setupapi ws2_32 shell32) # (shell32: CommandLineToArgvW)
endif()

add_executable(lane_local_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/LaneLocalTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/cfg/ShaderCFG.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/ExportOps.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/ImageOps.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/MemoryOps.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/ScalarAluOps.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/ShaderDecoder.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/decode/VectorAluOps.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/frontend/translate/LaneLocal.cpp"
)
target_link_libraries(lane_local_tests fmt::fmt)
target_include_directories(lane_local_tests PRIVATE ${inc_headers})

add_executable(scalar_provenance_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ScalarProvenanceTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/BdaReadPlan.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ReadLaneElimination.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/local/jit-arena.cpp"
)
target_link_libraries(scalar_provenance_tests fmt::fmt xbyak::xbyak)
target_include_directories(scalar_provenance_tests PRIVATE ${inc_headers})

add_executable(page_manager_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/PageManagerTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/pageManager.cpp"
)
target_link_libraries(page_manager_tests common)
target_include_directories(page_manager_tests PRIVATE ${inc_headers})

add_executable(archive_file_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ArchiveFileTests.cpp"
)
target_link_libraries(archive_file_tests common ZArchive::zarchive)
target_include_directories(archive_file_tests PRIVATE ${inc_headers})

# (exfat) The exFAT image reader (local/exfat-imagen) and the same image through common/archive.cpp: images of its own
# generator (fsck.exfat checks them when installed) and of mkfs.exfat, read byte by byte, from several threads, damaged.
add_executable(exfat_imagen_tests EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/ExfatImagenTests.cpp")
target_compile_definitions(exfat_imagen_tests PRIVATE KYTY_EXFAT_TEST_ARCHIVE)
target_link_libraries(exfat_imagen_tests common ZArchive::zarchive)
target_include_directories(exfat_imagen_tests PRIVATE ${inc_headers})

add_executable(demons_souls_copy_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/DemonsSoulsCopyTests.cpp")
target_link_libraries(demons_souls_copy_tests xbyak::xbyak)
target_include_directories(demons_souls_copy_tests PRIVATE ${inc_headers})

add_executable(demons_souls_idle_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/DemonsSoulsIdleTests.cpp")
target_link_libraries(demons_souls_idle_tests xbyak::xbyak)
target_include_directories(demons_souls_idle_tests PRIVATE ${inc_headers})

add_executable(page_protection_table_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/PageProtectionTableTests.cpp")
target_link_libraries(page_protection_table_tests fmt::fmt common)
target_include_directories(page_protection_table_tests PRIVATE ${inc_headers})

add_executable(bit_array_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/BitArrayTests.cpp"
)
target_include_directories(bit_array_tests PRIVATE ${inc_headers})

add_executable(ime_dialog_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ImeDialogTests.cpp"
	"${KYTY_SOURCE_DIR}/libs/imeCommon.cpp"
	"${KYTY_SOURCE_DIR}/libs/imeDialog.cpp"
)
target_include_directories(ime_dialog_tests PRIVATE ${inc_headers})

add_executable(memory_tracker_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/MemoryTrackerTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/pageManager.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/memoryTracker.cpp"
)
target_link_libraries(memory_tracker_tests fmt::fmt common)
target_include_directories(memory_tracker_tests PRIVATE ${inc_headers})

add_executable(shader_vertex_metadata_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ShaderVertexMetadataTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/shaderVertexMetadata.cpp"
)
target_include_directories(shader_vertex_metadata_tests PRIVATE ${inc_headers})

add_executable(resource_materialization_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ResourceMaterializationTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/BdaReadPlan.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/gpu_format.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceMaterialization.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/local/jit-arena.cpp"
)
target_link_libraries(resource_materialization_tests fmt::fmt xbyak::xbyak)
target_include_directories(resource_materialization_tests PRIVATE ${inc_headers})

add_executable(resource_tracking_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ResourceTrackingTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/BdaReadPlan.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/gpu_format.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/shaderPixelParameter.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/local/jit-arena.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceTracking.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/WaterfallDescriptor.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceMaterialization.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ShaderInfoCollection.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/BindingLayout.cpp"
)
target_link_libraries(resource_tracking_tests fmt::fmt xbyak::xbyak)
target_include_directories(resource_tracking_tests PRIVATE ${inc_headers})

add_executable(audio_out2_port_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/AudioOut2PortTests.cpp"
	"${KYTY_SOURCE_DIR}/libs/libAudio2.cpp"
	"${KYTY_SOURCE_DIR}/loader/timer.cpp"
)
target_link_libraries(audio_out2_port_tests common fmt::fmt)
target_include_directories(audio_out2_port_tests PRIVATE ${inc_headers})

add_executable(event_queue_lifetime_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/EventQueueLifetimeTests.cpp"
	"${KYTY_SOURCE_DIR}/kernel/eventQueue.cpp"
	"${KYTY_SOURCE_DIR}/loader/timer.cpp"
)
target_link_libraries(event_queue_lifetime_tests common fmt::fmt)
target_include_directories(event_queue_lifetime_tests PRIVATE ${inc_headers})

add_kyty_full_emulator_test(kernel_file_system_tests
	"${KYTY_TESTS_DIR}/KernelFileSystemTests.cpp")
add_kyty_full_emulator_test(pad_input_tests "${KYTY_TESTS_DIR}/PadInputTests.cpp")
add_executable(save_data_capacity_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/SaveDataCapacityTests.cpp")
target_include_directories(save_data_capacity_tests PRIVATE ${inc_headers})
add_executable(save_data_backup_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/SaveDataBackupTests.cpp"
	"${KYTY_SOURCE_DIR}/libs/saveDataBackup.cpp")
target_include_directories(save_data_backup_tests PRIVATE ${inc_headers})
add_kyty_full_emulator_test(fiber_migration_tests
	"${KYTY_TESTS_DIR}/FiberMigrationTests.cpp")

add_executable(sync_on_address_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/SyncOnAddressTests.cpp"
	"${KYTY_SOURCE_DIR}/kernel/syncOnAddress.cpp"
)
target_link_libraries(sync_on_address_tests common)
target_include_directories(sync_on_address_tests PRIVATE ${inc_headers})

add_executable(image_page_table_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ImagePageTableTests.cpp"
)
target_link_libraries(image_page_table_tests common fmt::fmt)
target_include_directories(image_page_table_tests PRIVATE ${inc_headers})

add_kyty_full_emulator_test(shader_recompiler_compute_tests "${KYTY_TESTS_DIR}/ShaderRecompilerComputeTests.cpp")

set(gpu_test_generated_dir "${PROJECT_BINARY_DIR}/gpu_test_shaders")
set(gpu_test_ms_depth_source
	"${gpu_tiler_shader_dir}/gpu_test_ms_depth.comp")
set(gpu_test_ms_depth_spv
	"${gpu_test_generated_dir}/gpu_test_ms_depth.spv")
set(gpu_test_ms_depth_header
	"${gpu_test_generated_dir}/gpu_test_ms_depth_spv.h")
add_custom_command(
	OUTPUT "${gpu_test_ms_depth_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_test_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${gpu_test_ms_depth_spv}" "${gpu_test_ms_depth_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${gpu_test_ms_depth_spv}
	        -DOUTPUT=${gpu_test_ms_depth_header} -DSYMBOL=GPU_TEST_MS_DEPTH_SPV
	        -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${gpu_test_ms_depth_source}"
	VERBATIM
)
target_sources(shader_recompiler_compute_tests PRIVATE
	"${gpu_test_ms_depth_header}")

add_kyty_full_emulator_test(virtual_memory_allocation_tests "${KYTY_TESTS_DIR}/VirtualMemoryAllocationTests.cpp")
target_compile_definitions(virtual_memory_allocation_tests PRIVATE
	KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS=1)

# These tests use exceptions.
if(NOT KYTY_CLANG_CL)
	foreach(kyty_exception_test scalar_provenance_tests resource_tracking_tests
			virtual_memory_allocation_tests)
		target_compile_options(${kyty_exception_test} PRIVATE -fexceptions)
	endforeach()
endif()

if(BUILD_TESTING)
	find_package(Threads REQUIRED)
	add_executable(atrac9_initialization_tests EXCLUDE_FROM_ALL tests/Atrac9InitializationTests.cpp)
	target_link_libraries(atrac9_initialization_tests PRIVATE LibAtrac9 Threads::Threads)
	add_test(NAME atrac9_initialization COMMAND $<TARGET_FILE:atrac9_initialization_tests>)
	add_test(NAME emulator_user_name_cli
	         COMMAND $<TARGET_FILE:kyty_emulator> --help --user-name 1234567890123456)
	add_test(NAME emulator_user_name_too_long
	         COMMAND $<TARGET_FILE:kyty_emulator> --help --user-name 12345678901234567)
	set_tests_properties(emulator_user_name_too_long PROPERTIES WILL_FAIL TRUE)
	add_test(NAME emulator_present_mode_cli
	         COMMAND $<TARGET_FILE:kyty_emulator> --help --present-mode Immediate)
	add_test(NAME emulator_present_mode_invalid
	         COMMAND $<TARGET_FILE:kyty_emulator> --help --present-mode Invalid)
	set_tests_properties(emulator_present_mode_invalid PROPERTIES WILL_FAIL TRUE)
	add_test(NAME ime_dialog COMMAND $<TARGET_FILE:ime_dialog_tests>)
	add_test(NAME shader_cfg COMMAND $<TARGET_FILE:shader_cfg_tests>)
	add_test(NAME scalar_provenance COMMAND $<TARGET_FILE:scalar_provenance_tests>)
	add_test(NAME image_page_table COMMAND $<TARGET_FILE:image_page_table_tests>)
	add_test(NAME memory_tracker COMMAND $<TARGET_FILE:memory_tracker_tests>)
	add_test(NAME page_manager COMMAND $<TARGET_FILE:page_manager_tests>)
	add_test(NAME archive_file COMMAND $<TARGET_FILE:archive_file_tests>)
	add_test(NAME exfat_imagen COMMAND $<TARGET_FILE:exfat_imagen_tests>)
	add_test(NAME demons_souls_copy COMMAND $<TARGET_FILE:demons_souls_copy_tests>)
	add_test(NAME demons_souls_idle COMMAND $<TARGET_FILE:demons_souls_idle_tests>)
	add_test(NAME page_protection_table COMMAND $<TARGET_FILE:page_protection_table_tests>)
	add_test(NAME bit_array COMMAND $<TARGET_FILE:bit_array_tests>)
	add_test(NAME shader_vertex_metadata COMMAND $<TARGET_FILE:shader_vertex_metadata_tests>)
	add_test(NAME resource_materialization COMMAND $<TARGET_FILE:resource_materialization_tests>)
	add_test(NAME resource_tracking COMMAND $<TARGET_FILE:resource_tracking_tests>)
	add_test(NAME event_queue_lifetime COMMAND $<TARGET_FILE:event_queue_lifetime_tests>)
	add_test(NAME kernel_file_system COMMAND $<TARGET_FILE:kernel_file_system_tests>)
	add_test(NAME pad_input COMMAND $<TARGET_FILE:pad_input_tests>)
	add_test(NAME save_data_capacity COMMAND $<TARGET_FILE:save_data_capacity_tests>)
	add_test(NAME save_data_backup COMMAND $<TARGET_FILE:save_data_backup_tests>)
	add_test(NAME fiber_migration COMMAND $<TARGET_FILE:fiber_migration_tests>)
	add_test(NAME sync_on_address COMMAND $<TARGET_FILE:sync_on_address_tests>)
	add_test(NAME audio_out2_port COMMAND $<TARGET_FILE:audio_out2_port_tests>)
	add_test(NAME shader_recompiler_compute COMMAND $<TARGET_FILE:shader_recompiler_compute_tests>)
	add_test(NAME native_dispatch_indirect
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --native-dispatch-indirect-only)
	add_test(NAME cpu_write_window COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --cpu-write-window-only)
	add_test(NAME shader_recompiler_alignbyte
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --alignbyte-only)
	add_test(NAME guest_stack_exit
		COMMAND $<TARGET_FILE:virtual_memory_allocation_tests> --guest-stack-exit-only)
	add_test(NAME virtual_memory_allocation
		COMMAND $<TARGET_FILE:virtual_memory_allocation_tests>)
	add_test(NAME guest_red_zone_patcher
		COMMAND $<TARGET_FILE:virtual_memory_allocation_tests> --red-zone-patcher-only)
	add_test(NAME shader_lod_feedback
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --lodstats-gpu-only)
	add_test(NAME demons_souls_compute_chain
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --demons-compute-chain-only)
	add_test(NAME compute_stream_submission
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --streaming-compute-only)
	add_test(NAME command_scheduler_timeline
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --scheduler-only)
	add_test(NAME stream_buffer_ring
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --stream-buffer-only)
	add_test(NAME gpu_command_lane
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --gpu-command-lane-only)
	add_test(NAME pm4_context_state
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --context-state-only)
	add_test(NAME gpu_tiler
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --gpu-tiler-only)

	add_test(NAME texture_resolution_cache
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --texture-resolve-cache-only)
	add_test(NAME texture_cache_layered_image
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --layered-image-only)
	add_test(NAME host_image_allocation
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --host-image-allocation-only)
	add_test(NAME texture_cache_image_views
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --image-view-cache-only)
	add_test(NAME texture_cache_storage_sampled
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --storage-sampled-only)
	add_test(NAME texture_cache_depth_readback
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --depth-readback-only)
	add_test(NAME compute_meta_clear_classification
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --compute-meta-clear-only)
	add_test(NAME buffer_cache_dirty_gc
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --buffer-cache-gc-only)

	if(WIN32)
		# These tests still depend on the Windows multisample-depth path.
		add_test(NAME texture_cache_image_overlap
			COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --image-overlap-only)
		add_test(NAME texture_cache_htile_clear
			COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --htile-clear-only)
		add_test(NAME buffer_cache_ranges
			COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --buffer-cache-range-only)
	endif()

	add_custom_target(kyty_tests DEPENDS
		ime_dialog_tests
		shader_cfg_tests
		scalar_provenance_tests
		image_page_table_tests
		memory_tracker_tests
		page_manager_tests
		archive_file_tests
		exfat_imagen_tests
		demons_souls_copy_tests
		demons_souls_idle_tests
		page_protection_table_tests
		atrac9_initialization_tests
		bit_array_tests
		shader_vertex_metadata_tests
		resource_materialization_tests
		resource_tracking_tests
		event_queue_lifetime_tests
		kernel_file_system_tests
		pad_input_tests
		fiber_migration_tests
		save_data_capacity_tests
		save_data_backup_tests
		sync_on_address_tests
		shader_recompiler_compute_tests
		virtual_memory_allocation_tests
		audio_out2_port_tests
	)
endif()


# Traído de todojuegos67-bot/kytyps5 (GPL-2): -DKYTY_DS_PORT=ON (Windows) builds kyty_emulator as the "Demon's Souls" PC
# port (src/port): a Windows program without a console that starts with the port's launcher (settings.ini next to the exe,
# its graphics modes, upscalers, frame generation, online), the in-game options menu and the game's icon. Off: the
# emulator as the fork builds it.
option(KYTY_DS_PORT "Build kyty_emulator as the Demon's Souls PC port (Windows)" OFF)
option(KYTY_NO_ONLINE "Build the Demon's Souls port without the embedded online server" OFF)
if (KYTY_NO_ONLINE)
	add_compile_definitions(KYTY_NO_ONLINE=1)
endif()
set(kyty_emulator_main "${KYTY_SOURCE_DIR}/main.cpp")
if (KYTY_DS_PORT AND WIN32)
	enable_language(RC)
	set(kyty_emulator_main
		"${KYTY_SOURCE_DIR}/port/ds-main.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-menu.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-fork-stubs.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-settings.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-update.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-update.h"
		"${KYTY_SOURCE_DIR}/port/ds-precompile.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-steam.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-steam.h"
		"${KYTY_SOURCE_DIR}/port/ds-i18n.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-i18n.h"
		"${KYTY_SOURCE_DIR}/port/ds-resume.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-bossrush.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-resume.h"
		"${KYTY_SOURCE_DIR}/port/ds-online.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-online.h"
		"${KYTY_SOURCE_DIR}/port/ds-online-core.inc"
		"${KYTY_SOURCE_DIR}/port/ds-voz.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-voz.h"
		"${KYTY_SOURCE_DIR}/port/ds-ping.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-ping.h"
		"${KYTY_SOURCE_DIR}/port/ds-telemetria.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-telemetria.h"
		"${KYTY_SOURCE_DIR}/port/ds-precompile.h"
		"${KYTY_SOURCE_DIR}/port/ds-port.h"
		"${KYTY_SOURCE_DIR}/port/ds-settings.h"
		"${KYTY_SOURCE_DIR}/port/ds-tables.h"
		"${KYTY_SOURCE_DIR}/port/ds-cpu-guard.cpp"
		"${KYTY_SOURCE_DIR}/port/ds-port.rc"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdl2.cpp"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdlrenderer2.cpp")
	if (KYTY_CLANG_CL)
		set_source_files_properties("${KYTY_SOURCE_DIR}/port/ds-main.cpp" "${KYTY_SOURCE_DIR}/port/ds-menu.cpp" "${KYTY_SOURCE_DIR}/port/ds-settings.cpp" "${KYTY_SOURCE_DIR}/port/ds-update.cpp" "${KYTY_SOURCE_DIR}/port/ds-precompile.cpp" "${KYTY_SOURCE_DIR}/port/ds-steam.cpp" "${KYTY_SOURCE_DIR}/port/ds-i18n.cpp" "${KYTY_SOURCE_DIR}/port/ds-resume.cpp" "${KYTY_SOURCE_DIR}/port/ds-bossrush.cpp" "${KYTY_SOURCE_DIR}/port/ds-online.cpp" "${KYTY_SOURCE_DIR}/port/ds-voz.cpp" "${KYTY_SOURCE_DIR}/port/ds-ping.cpp" "${KYTY_SOURCE_DIR}/port/ds-telemetria.cpp" PROPERTIES COMPILE_FLAGS "-Wno-pragma-pack -Wno-deprecated-declarations -D_TIMESPEC_DEFINED")
	endif()
	if (KYTY_CLANG_CL AND KYTY_NATIVE_OPT AND KYTY_MARCH STREQUAL "x86-64-v3")
		# (11-27) TLS callback at plain x86-64 without LTO: starts the -compat exe on CPUs without AVX2. Traido de todojuegos67-bot/kytyps5 (GPL-2)
		set_source_files_properties("${KYTY_SOURCE_DIR}/port/ds-cpu-guard.cpp" PROPERTIES
			COMPILE_DEFINITIONS "KYTY_DS_CPU_GUARD=1"
			COMPILE_OPTIONS "/clang:-march=x86-64;-fno-lto")
	endif()
	set_property(SOURCE "${KYTY_SOURCE_DIR}/port/ds-port.rc" APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/resources")
	message(STATUS "Building the Demon's Souls PC port (KYTY_DS_PORT)")
endif()
add_executable(kyty_emulator ${kyty_emulator_main} ${kyty_emulator_src})
if (KYTY_DS_PORT AND WIN32)
	set_target_properties(kyty_emulator PROPERTIES WIN32_EXECUTABLE ON)
	target_compile_definitions(kyty_emulator PRIVATE KYTY_DS_PORT=1)
	target_include_directories(kyty_emulator PRIVATE "${KYTY_THIRD_PARTY_DIR}/imgui" "${KYTY_THIRD_PARTY_DIR}/imgui/backends")
	if (MSVC)
		target_link_options(kyty_emulator PRIVATE "/ENTRY:mainCRTStartup")
		# ds-port.rc embeds ds-port.manifest as RT_MANIFEST 1: no linker-made manifest.
		target_link_options(kyty_emulator PRIVATE "/MANIFEST:NO")
	endif()
	target_link_libraries(kyty_emulator ole32 oleaut32 shell32 uuid gdi32 user32 winhttp dxgi advapi32 windowscodecs pdh)
	set(KYTY_DS_PORT_VERSION "" CACHE STRING "Demon's Souls PC port version (its release tag)")
	if (KYTY_DS_PORT_VERSION)
		target_compile_definitions(kyty_emulator PRIVATE "KYTY_DS_PORT_VERSION=\"${KYTY_DS_PORT_VERSION}\"")
	endif()
endif()
configure_macos_guest_address_space(kyty_emulator)

# The core reservation's helper (tools/core-reserve/core-reserve.cpp; Windows): a small program of its own, which
# run-windows.ps1 -ReserveCore (the launcher's Experimental page) starts with administrator rights. It shares src/local/core-reserve.h with the emulator
# and nothing else. Built by name, as the precompile program (build-windows.cmd kyty_core_reserve).
if(WIN32)
	add_executable(kyty_core_reserve EXCLUDE_FROM_ALL "${CMAKE_CURRENT_SOURCE_DIR}/tools/core-reserve/core-reserve.cpp")
	target_include_directories(kyty_core_reserve PRIVATE "${KYTY_SOURCE_DIR}/local")
	target_link_libraries(kyty_core_reserve advapi32)
endif()

# Windows: the programs' version information (src/kyty.rc.in; a program without any looked more like a trojan to
# antivirus programs' machine learning, issue #135).
if(WIN32)
	string(REPLACE "." "," KYTY_RC_VERSION_COMMAS "${KYTY_VERSION}.0")
	foreach(program kyty_emulator kyty_shader_precompile kyty_core_reserve)
		if(TARGET ${program} AND NOT (KYTY_DS_PORT AND program STREQUAL "kyty_emulator")) # (the port: ds-port.rc's)
			# (The precompile program runs as the emulator, a link named kyty_emulator.exe - precompile-windows.ps1: AMD's
			# driver keys its pipelines by the program's name -, so it is named the same here too.)
			set(KYTY_RC_NAME kyty_emulator)
			if(program STREQUAL "kyty_emulator")
				set(KYTY_RC_DESCRIPTION "KytyPS5 PS5 emulator")
			elseif(program STREQUAL "kyty_core_reserve")
				set(KYTY_RC_NAME kyty_core_reserve)
				set(KYTY_RC_DESCRIPTION "KytyPS5 core reservation")
			else()
				set(KYTY_RC_DESCRIPTION "KytyPS5 shader precompile")
			endif()
			configure_file("${KYTY_SOURCE_DIR}/kyty.rc.in" "${PROJECT_BINARY_DIR}/${program}.rc" @ONLY)
			target_sources(${program} PRIVATE "${PROJECT_BINARY_DIR}/${program}.rc")
		endif()
	endforeach()
endif()

if(LINUX)
	set_property(SOURCE
		"${KYTY_SOURCE_DIR}/graphics/guest_gpu/graphicsRun.cpp"
		"${KYTY_SOURCE_DIR}/graphics/guest_gpu/speculation.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/commandScheduler.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/renderDraw.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/pipelineCache.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/descriptors.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/cache/textureCache.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/image/image.cpp"
		"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/image/tiler.cpp"
		"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
		"${KYTY_SOURCE_DIR}/local/jit-arena.cpp"
		"${KYTY_SOURCE_DIR}/graphics/shader/shader.cpp"
		"${KYTY_SOURCE_DIR}/loader/redZonePatcher.cpp"
		"${KYTY_SOURCE_DIR}/local/local-platform.cpp"
		"${KYTY_SOURCE_DIR}/local/static-seeds.cpp"
		"${KYTY_SOURCE_DIR}/local/weave.cpp"
		"${KYTY_SOURCE_DIR}/libs/libAudio2.cpp"
		"${KYTY_SOURCE_DIR}/libs/libKernel.cpp"
		"${KYTY_SOURCE_DIR}/kernel/syncOnAddress.cpp"
		APPEND PROPERTY COMPILE_OPTIONS -fexceptions)
endif()

target_link_libraries(kyty_emulator ${kyty_emulator_link_libraries})
if(KYTY_MIMALLOC)
	# main.cpp replaces operator new/delete for this executable only. (Redirecting every module's malloc as well,
	# mimalloc.dll + mimalloc-redirect.dll, measured no faster: stone arch 55.8-56.2 fps on, 55.9-57.1 off.)
	target_link_libraries(kyty_emulator mimalloc-static)
	set_property(SOURCE "${KYTY_SOURCE_DIR}/main.cpp" APPEND PROPERTY COMPILE_DEFINITIONS KYTY_MIMALLOC=1)
endif()
if (WIN32)
	target_link_libraries(kyty_emulator opengl32)
	target_link_libraries(kyty_emulator iphlpapi)
	target_link_libraries(kyty_emulator setupapi)
	target_link_libraries(kyty_emulator ws2_32)
endif()
if (KYTY_CLANG_CL)
	target_link_libraries(kyty_emulator onecore)
endif()
if (CLANG AND NOT KYTY_CLANG_CL)
	target_link_libraries(kyty_emulator pthread)
endif()
# dlopen/dlsym/dladdr for RenderDoc.
target_link_libraries(kyty_emulator ${CMAKE_DL_LIBS})
target_include_directories(kyty_emulator PRIVATE ${inc_headers})

# Frame generation (src/local/frame-gen.cpp): the NVIDIA Streamline SDK when it was unpacked under _Build/deps
# (never part of the repository). Its DLLs are loaded at run time.
if (WIN32)
	set(KYTY_STREAMLINE_SDK "${CMAKE_CURRENT_SOURCE_DIR}/_Build/deps/streamline/sdk" CACHE PATH
	    "NVIDIA Streamline SDK for KYTY_FRAMEGEN (local only)")
	if (EXISTS "${KYTY_STREAMLINE_SDK}/include/sl.h")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/frame-gen.cpp" APPEND PROPERTY
		             INCLUDE_DIRECTORIES "${KYTY_STREAMLINE_SDK}/include")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/frame-gen.cpp" APPEND PROPERTY
		             COMPILE_DEFINITIONS KYTY_FRAMEGEN_STREAMLINE=1)
		message(STATUS "Streamline (DLSS, DLSS-G): ${KYTY_STREAMLINE_SDK}")
	else()
		# (Traído de todojuegos67-bot/kytyps5) Said loudly: without it the exe has no DLSS ("this build has no Streamline").
		message(WARNING "Streamline: no ${KYTY_STREAMLINE_SDK}/include/sl.h: this build has NO DLSS nor DLSS-G")
	endif()
	# (Traído de todojuegos67-bot/kytyps5 GPL-2) Intel XeSS super resolution (src/local/xess-sr.cpp): the XeSS SDK's
	# headers under _Build/deps/xess (build-port-windows.cmd fetches them); libxess.dll is loaded at run time.
	set(KYTY_XESS_SDK "${CMAKE_CURRENT_SOURCE_DIR}/_Build/deps/xess" CACHE PATH "Intel XeSS SDK (inc/xess/xess_vk.h)")
	if (EXISTS "${KYTY_XESS_SDK}/inc/xess/xess_vk.h")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/xess-sr.cpp" APPEND PROPERTY INCLUDE_DIRECTORIES "${KYTY_XESS_SDK}/inc")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/xess-sr.cpp" APPEND PROPERTY COMPILE_DEFINITIONS KYTY_XESS=1)
		message(STATUS "XeSS SDK: ${KYTY_XESS_SDK}")
	else()
		message(WARNING "XeSS: no ${KYTY_XESS_SDK}/inc/xess/xess_vk.h: this build has no XeSS")
	endif()
	# AMD's FSR runtime (KYTY_FRAMEGEN_BACKEND=fsr, and KYTY_UPSCALER=fsr with FSR SDK 2's): AMD FSR SDK 2.4's API
	# headers (Kits/FidelityFX/api, framegeneration and upscalers include folders, MIT) when unpacked under
	# _Build/deps/fsr-sdk; the runtime (amd_fidelityfx_loader_vk.dll with its effect DLLs, or FidelityFX SDK 1.1.4's
	# amd_fidelityfx_vk.dll, signed by AMD) is the user's, next to the emulator.
	set(KYTY_FSR_SDK "${CMAKE_CURRENT_SOURCE_DIR}/_Build/deps/fsr-sdk" CACHE PATH
	    "AMD FSR SDK 2 (its Kits/FidelityFX headers) for AMD's FSR runtime")
	if (EXISTS "${KYTY_FSR_SDK}/Kits/FidelityFX/api/include/ffx_api.h")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/frame-gen.cpp" APPEND PROPERTY
		             INCLUDE_DIRECTORIES "${KYTY_FSR_SDK}/Kits/FidelityFX")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/frame-gen.cpp" APPEND PROPERTY
		             COMPILE_DEFINITIONS KYTY_FRAMEGEN_FSR=1)
	endif()
elseif (LINUX)
	# Linux has no Streamline: DLSS (KYTY_UPSCALER=dlss) through NVIDIA's NGX, by the bridge libkyty_dlss.so that
	# tools/local/dlss-bridge/build-dlss-linux.sh builds apart; loaded at run time (dlopen), the emulator links no NVIDIA
	# code.
	set_property(SOURCE "${KYTY_SOURCE_DIR}/local/frame-gen.cpp" APPEND PROPERTY
	             COMPILE_DEFINITIONS KYTY_FRAMEGEN_NGX=1)
	# FSR 4 (KYTY_FSR4=1, src/local/fsr4-linux.h): AMD's Windows FSR SDK 2.4 DLLs run natively by ffx-vk-linux
	# (github.com/DuIslingr/ffx-vk-linux, MIT), the library loaded at run time (dlopen): only its headers, and AMD's API
	# headers it carries (MIT), are used here. get-fsr4-linux.sh checks it out under _Build/deps and builds the library.
	# The DLLs are the user's, never part of the repository.
	set(KYTY_FFX_VK_LINUX "${CMAKE_CURRENT_SOURCE_DIR}/_Build/deps/ffx-vk-linux" CACHE PATH
	    "ffx-vk-linux checkout (its include and third_party/ffx headers) for FSR 4 on Linux")
	if (EXISTS "${KYTY_FFX_VK_LINUX}/include/ffx_vk_linux.h" AND
	    EXISTS "${KYTY_FFX_VK_LINUX}/third_party/ffx/api/include/ffx_api.h")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/fsr4-linux.cpp" APPEND PROPERTY
		             INCLUDE_DIRECTORIES "${KYTY_FFX_VK_LINUX}/include"
		             "${KYTY_FFX_VK_LINUX}/third_party/ffx/api/include"
		             "${KYTY_FFX_VK_LINUX}/third_party/ffx/upscalers/include")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/local/fsr4-linux.cpp" APPEND PROPERTY
		             COMPILE_DEFINITIONS KYTY_FSR4_LINUX=1)
		message(STATUS "FSR 4 on Linux: ffx-vk-linux headers found in ${KYTY_FFX_VK_LINUX}")
	else()
		message(STATUS "FSR 4 on Linux: off (run get-fsr4-linux.sh, then configure again)")
	endif()
endif()

clang_tidy_check(kyty_emulator "" "${check_headers}" "${inc_headers}")

include_what_you_use(kyty_emulator "${inc_headers}")

set(KYTY_EMULATOR_MAP_NAME "kyty_emulator_${KYTY_COMPILER_ID}_${KYTY_LINKER_ID}.map")

set(KYTY_EMULATOR_MAP_LINK_PATH "${CMAKE_CURRENT_BINARY_DIR}/${KYTY_EMULATOR_MAP_NAME}")
set(KYTY_EMULATOR_PDB_LINK_PATH "${CMAKE_CURRENT_BINARY_DIR}/kyty_emulator.pdb")

if(KYTY_CLANG_CL)
	# /STACK: 16 MiB reserved for each thread that does not ask for a size (committed only as it is used), not
	# Windows' 1 MiB. The driver compiles a pipeline on the thread that creates it: NVIDIA 566.07's compiler ran a
	# wave64 compute shader's cooperative halves (9935d547) past 1 MiB (STATUS_STACK_OVERFLOW in nvoglv64.dll, a
	# precompile shard on an RTX 3080 Laptop) and through it at 16 MiB.
	target_link_options(kyty_emulator PRIVATE
		"/STACK:16777216"
		"/DYNAMICBASE:NO"
		"/DEBUG:FULL"
		"/PDB:${KYTY_EMULATOR_PDB_LINK_PATH}"
		"/lldmap:${KYTY_EMULATOR_MAP_LINK_PATH}"
	)
	add_custom_command(TARGET kyty_emulator POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${KYTY_THIRD_PARTY_DIR}/winpthread/bin/libwinpthread-1.dll" $<TARGET_FILE_DIR:kyty_emulator>/libwinpthread-1.dll)
elseif(WIN32 OR LINUX)
	set_target_properties(kyty_emulator PROPERTIES LINK_FLAGS "${KYTY_LD_OPTIONS} -Wl,-Map=${KYTY_EMULATOR_MAP_LINK_PATH}")
endif()

if(APPLE)
	# The emulator writes x86-64 trampolines/PLT stubs into memory and executes them, and
	# runs guest code under Rosetta. That requires the JIT / unsigned-executable-memory
	# entitlements, so re-sign the binary after every link (an unsigned/relinked binary
	# reverts to the hardened defaults and aborts when it first executes written code).
	add_custom_command(TARGET kyty_emulator POST_BUILD
		COMMAND codesign -s - --force --options runtime
			--entitlements "${KYTY_SOURCE_DIR}/macos_jit.entitlements"
			$<TARGET_FILE:kyty_emulator>
		COMMENT "Codesign kyty_emulator with JIT entitlements (macOS)")
endif()

install(TARGETS kyty_emulator DESTINATION .)

# x86_64 Linux and Windows: the Vulkan recording worker (KYTY_VULKAN_RECORDING, with the
# native XPR draws built on it) and the native resource preparation tests.
if((LINUX OR WIN32) AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
	find_package(Python3 REQUIRED COMPONENTS Interpreter)
	set(recording_generated "${CMAKE_CURRENT_BINARY_DIR}/local-vulkan-recording.inc")
	set(recording_generator "${KYTY_SOURCE_DIR}/local/generate-vulkan-recording.py")
	set(vulkan_registry "${KYTY_THIRD_PARTY_DIR}/Vulkan-Headers/registry/vk.xml")
	set(vulkan_hpp "${KYTY_THIRD_PARTY_DIR}/Vulkan-Headers/include/vulkan/vulkan.hpp")
	add_custom_command(OUTPUT "${recording_generated}"
		COMMAND "${Python3_EXECUTABLE}" "${recording_generator}" "${vulkan_registry}" "${vulkan_hpp}"
			"${recording_generated}"
		DEPENDS "${recording_generator}" "${vulkan_registry}" "${vulkan_hpp}"
		VERBATIM)
	foreach(recording_target kyty_emulator kyty_shader_precompile shader_recompiler_compute_tests xpr_replay_tests
			virtual_memory_allocation_tests pad_input_tests shader_cfg_tests)
		target_sources(${recording_target} PRIVATE
			"${KYTY_SOURCE_DIR}/local/vulkan-recording.cpp" "${recording_generated}")
		target_include_directories(${recording_target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
		target_compile_definitions(${recording_target} PRIVATE KYTY_LOCAL_VULKAN_RECORDING=1)
	endforeach()
	add_executable(vulkan_recording_tests EXCLUDE_FROM_ALL
		"${KYTY_TESTS_DIR}/VulkanRecordingTests.cpp"
		"${KYTY_SOURCE_DIR}/local/vulkan-recording.cpp" "${recording_generated}")
	target_include_directories(vulkan_recording_tests PRIVATE ${inc_headers} "${CMAKE_CURRENT_BINARY_DIR}")
	target_link_libraries(vulkan_recording_tests PRIVATE Threads::Threads Vulkan::Headers)

	foreach(native_resource_target kyty_emulator kyty_shader_precompile shader_recompiler_compute_tests shader_cfg_tests
			resource_tracking_tests resource_materialization_tests virtual_memory_allocation_tests pad_input_tests)
		target_sources(${native_resource_target} PRIVATE "${lod_stats_pack_header}")
		target_compile_definitions(${native_resource_target} PRIVATE KYTY_LOCAL_NATIVE_RESOURCES=1)
	endforeach()
	if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_LINKER MATCHES "ld.lld$")
		# Clang otherwise selected GNU ld/LLVMgold despite CMAKE_LINKER, which
		# crashed linking these large ThinLTO test executables. LLVM 18's
		# optimized ThinLTO backend also crashes selecting instructions for
		# GetGraphicsPrograms in the GPU fixture: tests use the smaller pass set.
		target_link_options(shader_recompiler_compute_tests PRIVATE "-fuse-ld=${CMAKE_LINKER}" "-Wl,--lto-O1")
		target_link_options(shader_cfg_tests PRIVATE "-fuse-ld=${CMAKE_LINKER}")
	endif()

	if(BUILD_TESTING)
		add_dependencies(kyty_tests vulkan_recording_tests)
		add_test(NAME vulkan_recording COMMAND vulkan_recording_tests)
		add_test(NAME specialization_guard
			COMMAND shader_recompiler_compute_tests --specialization-guard-only)
		add_test(NAME native_pipeline_index
			COMMAND shader_recompiler_compute_tests --native-pipeline-index-only)
		add_test(NAME draw_run_ranges COMMAND shader_recompiler_compute_tests --draw-run-ranges-only)
		add_test(NAME binding_scratch COMMAND shader_recompiler_compute_tests --binding-scratch-only)
		add_test(NAME portable_formats_emission COMMAND shader_recompiler_compute_tests --portable-formats-emission-only)
		add_test(NAME portable_formats COMMAND shader_recompiler_compute_tests --portable-formats-only)
		add_test(NAME shader_upload_ring COMMAND shader_recompiler_compute_tests --shader-upload-ring-only)
		add_test(NAME host_backing_read COMMAND shader_recompiler_compute_tests --host-backing-read-only)
		add_test(NAME buffer_cache_guest_readback
			COMMAND shader_recompiler_compute_tests --guest-readback-only)
		add_test(NAME copy_feedback COMMAND shader_recompiler_compute_tests --copy-feedback-only)
		add_test(NAME write_window_handoff
			COMMAND shader_recompiler_compute_tests --write-window-handoff-only)
		add_test(NAME async_write_readback
			COMMAND shader_recompiler_compute_tests --async-write-readback-only)
	endif()
endif()

if(KYTY_BUILD_LAUNCHER)
	add_subdirectory("${KYTY_SOURCE_DIR}/launcher" "${CMAKE_CURRENT_BINARY_DIR}/launcher")
endif()
# The Linux settings window (launcher-linux/): SDL2 and Dear ImGui, linked statically; build-linux.sh builds it with the
# emulator and the Linux package carries it.
if(LINUX)
	option(KYTY_BUILD_LINUX_LAUNCHER "Build the Linux settings window (launcher-linux)" ON)
	if(KYTY_BUILD_LINUX_LAUNCHER)
		add_subdirectory(launcher-linux)
	endif()
endif()
if(KYTY_CLANG_CL)
	install(FILES "${KYTY_THIRD_PARTY_DIR}/winpthread/bin/libwinpthread-1.dll" DESTINATION .)
endif()
