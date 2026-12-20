cmake_minimum_required(VERSION 3.19...4.3)

if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0)
	set(CMAKE_POLICY_VERSION_MINIMUM 3.10 CACHE STRING "Minimum policy version for bundled dependencies")
endif()

get_property(KYTY_GENERATOR_IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT KYTY_GENERATOR_IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build" FORCE)
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

project(Kyty)

find_program(SCCACHE_PROGRAM sccache)
find_program(CCACHE_PROGRAM ccache)

foreach(lang IN ITEMS C CXX)
    # An explicitly empty launcher disables caching for this language.
    if(NOT DEFINED CMAKE_${lang}_COMPILER_LAUNCHER)
        if(SCCACHE_PROGRAM)
            set(CMAKE_${lang}_COMPILER_LAUNCHER "${SCCACHE_PROGRAM}")
            message(STATUS "sccache enabled for ${lang}: ${SCCACHE_PROGRAM}")
        elseif(CCACHE_PROGRAM)
            set(CMAKE_${lang}_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
            message(STATUS "ccache enabled for ${lang}: ${CCACHE_PROGRAM}")
        endif()
    endif()
endforeach()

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
	${KYTY_THIRD_PARTY_DIR}/gtest/include
	${KYTY_THIRD_PARTY_DIR}/gtest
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
	BYPRODUCTS ${PROJECT_BINARY_DIR}/kytyGitVersion.h
	COMMENT "Generate kytyGitVersion.h"
)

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

config_compiler_and_linker()

# __FILE__ in assert and log messages names files from the source root (src/...), not the path of
# the machine that built the release (fetched dependencies: from the build directory). Debug info
# keeps full paths, so the PDB still finds the sources; the exe names its PDB without a directory.
if(CLANG OR GCC)
	# Both spellings: the generator passes some sources with backslashes.
	string(REPLACE "/" "\\" kyty_source_dir_bs "${CMAKE_SOURCE_DIR}")
	string(REPLACE "/" "\\" kyty_binary_dir_bs "${CMAKE_BINARY_DIR}")
	foreach(kyty_prefix "${CMAKE_SOURCE_DIR}/" "${CMAKE_BINARY_DIR}/" "${kyty_source_dir_bs}\\" "${kyty_binary_dir_bs}\\")
		if(KYTY_CLANG_CL)
			add_compile_options("/clang:-fmacro-prefix-map=${kyty_prefix}=")
		else()
			add_compile_options("-fmacro-prefix-map=${kyty_prefix}=")
		endif()
	endforeach()
	if(KYTY_CLANG_CL)
		add_link_options("/PDBALTPATH:%_PDB%")
	endif()
endif()

add_subdirectory("${KYTY_THIRD_PARTY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/3rdparty")

# Profile-guided optimization (clang and clang-cl), after Jetsku's U59 build. Use a separate build
# directory for each step:
# 1. KYTY_PGO_GENERATE=ON builds an instrumented emulator. Run it with KYTY_PGO_FILE=<x.profraw>:
#    it writes its counters every KYTY_PGO_DUMP_SECONDS (default 20) to that file (main.cpp), so a
#    run stopped with TerminateProcess keeps its last complete dump.
# 2. llvm-profdata merge -o <x.profdata> <dumps>, with the llvm-profdata of the compiler's version.
# 3. KYTY_PGO_USE=<x.profdata> builds the optimized emulator.
# Only Kyty's own targets (declared below) get the flags: third-party code a training run does not
# exercise (the SPIR-V optimizer, ...) keeps its normal optimization instead of being treated as
# cold. They are compile options, not CMAKE_CXX_FLAGS.
option(KYTY_PGO_GENERATE "Instrumented build for profile-guided optimization (clang)" OFF)
set(KYTY_PGO_USE "" CACHE FILEPATH "llvm-profdata output to optimize with (clang; empty: none)")
set(KYTY_PGO_RUNTIME "" CACHE FILEPATH "clang_rt.profile-x86_64.lib (clang-cl; empty: search)")
if(KYTY_PGO_GENERATE OR KYTY_PGO_USE)
	if(NOT CLANG)
		message(FATAL_ERROR "KYTY_PGO_GENERATE/KYTY_PGO_USE need clang or clang-cl")
	endif()
	if(KYTY_PGO_GENERATE AND KYTY_PGO_USE)
		message(FATAL_ERROR "KYTY_PGO_GENERATE and KYTY_PGO_USE are separate builds")
	endif()
endif()
if(KYTY_PGO_GENERATE)
	add_compile_options(-fprofile-instr-generate)
	add_compile_definitions(KYTY_PGO_GENERATE=1)
	if(KYTY_CLANG_CL)
		# lld-link is called directly, so the profile runtime has to be named. Some clang-cl
		# distributions do not ship it; the one of Visual Studio's LLVM of the same major version
		# works too (KYTY_PGO_RUNTIME).
		set(kyty_profile_runtime "${KYTY_PGO_RUNTIME}")
		if(NOT kyty_profile_runtime)
			cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH kyty_llvm_bin)
			file(GLOB kyty_profile_runtime "${kyty_llvm_bin}/../lib/clang/*/lib/windows/clang_rt.profile-x86_64.lib")
		endif()
		if(NOT kyty_profile_runtime)
			message(FATAL_ERROR "KYTY_PGO_GENERATE: clang_rt.profile-x86_64.lib not found next to ${CMAKE_CXX_COMPILER}; set KYTY_PGO_RUNTIME")
		endif()
		list(GET kyty_profile_runtime 0 kyty_profile_runtime)
		link_libraries("${kyty_profile_runtime}")
		# clang 19 also asks for the runtime by its new name (clang_rt.profile.lib), which the
		# older-layout runtimes do not have; the one named above provides the same symbols.
		add_link_options("/NODEFAULTLIB:clang_rt.profile.lib")
	else()
		add_link_options(-fprofile-instr-generate)
	endif()
	message(STATUS "PGO: instrumented build (run with KYTY_PGO_FILE=<file.profraw>)")
elseif(KYTY_PGO_USE)
	if(NOT EXISTS "${KYTY_PGO_USE}")
		message(FATAL_ERROR "KYTY_PGO_USE: ${KYTY_PGO_USE} does not exist")
	endif()
	# No warnings for sources without profile data (launcher, tests) or per function.
	add_compile_options("-fprofile-instr-use=${KYTY_PGO_USE}" -Wno-profile-instr-unprofiled
	                    -Wno-profile-instr-out-of-date -Wno-backend-plugin)
	message(STATUS "PGO: optimizing with ${KYTY_PGO_USE}")
endif()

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
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/upscaler/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/upscaler/*.h"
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
set(gpu_tiler_shader_names
	standard256
	standard4
	standard4_3d
	standard64
	standard64_3d
	prt
	prt_3d
	render_target
	depth
	promote_d16
	demote_d16
	color_transform
)
file(GLOB gpu_tiler_shader_includes CONFIGURE_DEPENDS "${gpu_tiler_shader_dir}/gpu_tiler_*.inc")
foreach(shader_name IN LISTS gpu_tiler_shader_names)
	set(shader_source "${gpu_tiler_shader_dir}/gpu_tiler_${shader_name}.comp")
	set(shader_spv "${gpu_tiler_generated_dir}/gpu_tiler_${shader_name}.spv")
	set(shader_header "${gpu_tiler_generated_dir}/gpu_tiler_${shader_name}_spv.h")
	string(TOUPPER "GPU_TILER_${shader_name}_SPV" shader_symbol)
	add_custom_command(
		OUTPUT "${shader_header}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
		COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
		        "-I${gpu_tiler_shader_dir}" -o "${shader_spv}" "${shader_source}"
		COMMAND ${CMAKE_COMMAND} -DINPUT=${shader_spv} -DOUTPUT=${shader_header}
		        -DSYMBOL=${shader_symbol} -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
		DEPENDS "${shader_source}" ${gpu_tiler_shader_includes}
		VERBATIM
	)
	list(APPEND gpu_tiler_shader_headers "${shader_header}")
endforeach()

set(fault_buffer_shader_source "${gpu_tiler_shader_dir}/fault_buffer_process.comp")
set(fault_buffer_shader_spv "${gpu_tiler_generated_dir}/fault_buffer_process.spv")
set(fault_buffer_shader_header "${gpu_tiler_generated_dir}/fault_buffer_process_spv.h")
add_custom_command(
	OUTPUT "${fault_buffer_shader_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -DCACHING_PAGEBITS=14 -DMAX_PAGE_FAULTS=1024
	        -o "${fault_buffer_shader_spv}" "${fault_buffer_shader_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${fault_buffer_shader_spv} -DOUTPUT=${fault_buffer_shader_header}
	        -DSYMBOL=FAULT_BUFFER_PROCESS_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${fault_buffer_shader_source}"
	VERBATIM
)
list(APPEND kyty_emulator_src "${fault_buffer_shader_header}")

set(local_memory_warmup_shader_source "${gpu_tiler_shader_dir}/local_memory_warmup.comp")
set(local_memory_warmup_shader_spv "${gpu_tiler_generated_dir}/local_memory_warmup.spv")
set(local_memory_warmup_shader_header "${gpu_tiler_generated_dir}/local_memory_warmup_spv.h")
add_custom_command(
	OUTPUT "${local_memory_warmup_shader_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${local_memory_warmup_shader_spv}" "${local_memory_warmup_shader_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${local_memory_warmup_shader_spv}
	        -DOUTPUT=${local_memory_warmup_shader_header}
	        -DSYMBOL=LOCAL_MEMORY_WARMUP_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${local_memory_warmup_shader_source}"
	VERBATIM
)
list(APPEND kyty_emulator_src "${local_memory_warmup_shader_header}")

set(bindless_sweep_shader_source "${gpu_tiler_shader_dir}/bindless_sweep.comp")
set(bindless_sweep_shader_spv "${gpu_tiler_generated_dir}/bindless_sweep.spv")
set(bindless_sweep_shader_header "${gpu_tiler_generated_dir}/bindless_sweep_spv.h")
add_custom_command(
	OUTPUT "${bindless_sweep_shader_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${bindless_sweep_shader_spv}" "${bindless_sweep_shader_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${bindless_sweep_shader_spv}
	        -DOUTPUT=${bindless_sweep_shader_header}
	        -DSYMBOL=BINDLESS_SWEEP_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${bindless_sweep_shader_source}"
	VERBATIM
)
list(APPEND kyty_emulator_src "${bindless_sweep_shader_header}")

# wolv-weave: nucleo del weave (render multihilo) del fork de DevList1454 (KYTY_WEAVE, apagado por defecto).
list(APPEND kyty_emulator_src
	"${KYTY_SOURCE_DIR}/local/weave.h"
	"${KYTY_SOURCE_DIR}/local/weave-parcel.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/weavePipelineLookup.h"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h"
	"${KYTY_SOURCE_DIR}/local/weave.cpp"
	"${KYTY_SOURCE_DIR}/local/weave-walk.h"
	"${KYTY_SOURCE_DIR}/local/weave-cut.h"
	"${KYTY_SOURCE_DIR}/local/weave-draw.h"
	"${KYTY_SOURCE_DIR}/local/weave-draw.cpp"
	"${KYTY_SOURCE_DIR}/local/weave-debts.h"
	"${KYTY_SOURCE_DIR}/local/spin-gate.h"
	"${KYTY_SOURCE_DIR}/local/live-counters.h"
	"${KYTY_SOURCE_DIR}/local/local-platform.h"
	"${KYTY_SOURCE_DIR}/local/local-platform.cpp"
	"${KYTY_SOURCE_DIR}/local/weave-switches.cpp"
	"${KYTY_SOURCE_DIR}/local/write-guard.h"
	"${KYTY_SOURCE_DIR}/local/fresh-memory.h"
	"${KYTY_SOURCE_DIR}/local/hoist-watch.h"
	"${KYTY_SOURCE_DIR}/local/live-switch.h"
	"${KYTY_SOURCE_DIR}/local/mode-toggle.h"
	# wolv-weave-b pieza (b): grabacion por hilo (del fork, GPL-2). local-vulkan-recording.inc va generado y versionado
	# (generate-vulkan-recording.py): no hace falta python para compilar.
	"${KYTY_SOURCE_DIR}/local/vulkan-recording.h"
	"${KYTY_SOURCE_DIR}/local/vulkan-recording.cpp"
	"${KYTY_SOURCE_DIR}/local/weave-recording.inc"
	"${KYTY_SOURCE_DIR}/local/weave-recording-api.inc"
	"${KYTY_SOURCE_DIR}/local/local-vulkan-recording.inc")
if(NOT MSVC)
	# weave.cpp arranca sus hilos dentro de try/catch (std::system_error)
	set_source_files_properties("${KYTY_SOURCE_DIR}/local/weave.cpp" PROPERTIES COMPILE_OPTIONS "-fexceptions")
	# wolv-weave-b: un Recorder rechaza lo que no puede grabar lanzando CommandScheduler::RecorderRefusal, y (2f) una
	# busqueda de cache que un worker del weave no puede hacer sin crear lanza Weave::Refused; el worker los coge en
	# weave-draw.cpp. Cada .cpp con un marco entre el throw y el catch necesita excepciones (sin ellas el unwinder cruza
	# sin destructores: candados cogidos, scopes sin cerrar). La lista sale del grafo de llamadas real
	# (tools/weave-b/grafo-2f/grafo.py, modo eh). clang-cl: /EHsc (el CMAKE_CXX_FLAGS por defecto) ya las tiene.
	foreach(kyty_weave_eh_source
			local/weave-draw.cpp
			graphics/guest_gpu/graphicsRun.cpp
			graphics/guest_gpu/weaveTurn.cpp
			graphics/guest_gpu/command_processor/pm4Handlers.cpp
			graphics/host_gpu/renderer/commandScheduler.cpp
			graphics/host_gpu/renderer/context.cpp
			graphics/host_gpu/renderer/renderContext.cpp
			graphics/host_gpu/renderer/renderDraw.cpp
			graphics/host_gpu/renderer/renderCompute.cpp
			graphics/host_gpu/renderer/drawPrep.cpp
			graphics/host_gpu/renderer/sync.cpp
			graphics/host_gpu/renderer/colorRenderTarget.cpp
			graphics/host_gpu/renderer/depthRenderTarget.cpp
			graphics/host_gpu/renderer/occlusionQueries.cpp
			graphics/host_gpu/renderer/drawStats.cpp
			graphics/host_gpu/renderer/gpuTiming.cpp
			graphics/host_gpu/renderer/pickShader.cpp
			graphics/host_gpu/renderer/rtSnap.cpp
			graphics/host_gpu/renderer/indirectDispatch.cpp
			graphics/host_gpu/renderer/wolverineHudless.cpp
			graphics/host_gpu/renderer/weaveImageDebts.cpp
			graphics/host_gpu/renderer/cache/bufferCache.cpp
			graphics/host_gpu/renderer/cache/textureCache.cpp
			graphics/host_gpu/renderer/cache/streamBuffer.cpp
			graphics/host_gpu/renderer/cache/faultManager.cpp
			graphics/host_gpu/renderer/image/image.cpp
			graphics/host_gpu/renderer/image/tiler.cpp
			graphics/host_gpu/renderer/image/blitHelper.cpp
			graphics/host_gpu/renderer/pipeline/descriptors.cpp
			graphics/host_gpu/renderer/pipeline/descriptorHeap.cpp
			graphics/host_gpu/renderer/pipeline/pipelineCache.cpp
			graphics/host_gpu/renderer/pipeline/bindlessTable.cpp
			graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.cpp)
		set_source_files_properties("${KYTY_SOURCE_DIR}/${kyty_weave_eh_source}" PROPERTIES COMPILE_OPTIONS "-fexceptions")
	endforeach()
endif()

set(dispatch_indirect_groups_shader_source "${gpu_tiler_shader_dir}/dispatch_indirect_groups.comp")
set(dispatch_indirect_groups_shader_spv "${gpu_tiler_generated_dir}/dispatch_indirect_groups.spv")
set(dispatch_indirect_groups_shader_header
	"${gpu_tiler_generated_dir}/dispatch_indirect_groups_spv.h")
add_custom_command(
	OUTPUT "${dispatch_indirect_groups_shader_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${dispatch_indirect_groups_shader_spv}" "${dispatch_indirect_groups_shader_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${dispatch_indirect_groups_shader_spv}
	        -DOUTPUT=${dispatch_indirect_groups_shader_header}
	        -DSYMBOL=DISPATCH_INDIRECT_GROUPS_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${dispatch_indirect_groups_shader_source}"
	VERBATIM
)
list(APPEND kyty_emulator_src "${dispatch_indirect_groups_shader_header}")

set(mesh_indirect_args_shader_source "${gpu_tiler_shader_dir}/mesh_indirect_args.comp")
set(mesh_indirect_args_shader_spv "${gpu_tiler_generated_dir}/mesh_indirect_args.spv")
set(mesh_indirect_args_shader_header "${gpu_tiler_generated_dir}/mesh_indirect_args_spv.h")
add_custom_command(
	OUTPUT "${mesh_indirect_args_shader_header}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${gpu_tiler_generated_dir}"
	COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -Os
	        -o "${mesh_indirect_args_shader_spv}" "${mesh_indirect_args_shader_source}"
	COMMAND ${CMAKE_COMMAND} -DINPUT=${mesh_indirect_args_shader_spv}
	        -DOUTPUT=${mesh_indirect_args_shader_header}
	        -DSYMBOL=MESH_INDIRECT_ARGS_SPV -P "${KYTY_SOURCE_DIR}/embed_spirv.cmake"
	DEPENDS "${mesh_indirect_args_shader_source}"
	VERBATIM
)
list(APPEND kyty_emulator_src "${mesh_indirect_args_shader_header}")
list(APPEND kyty_emulator_src ${gpu_tiler_shader_headers})

set(gpu_blit_generated_dir "${PROJECT_BINARY_DIR}/gpu_blit_shaders")
set(gpu_blit_shader_sources
	"${gpu_tiler_shader_dir}/gpu_blit_fs_triangle.vert"
	"${gpu_tiler_shader_dir}/gpu_blit_color_to_ms_depth.frag"
	"${gpu_tiler_shader_dir}/gpu_video_out_overlay.frag"
	"${gpu_tiler_shader_dir}/gpu_pssr_linear.comp"
	"${gpu_tiler_shader_dir}/fsr4_prep.comp"
	"${gpu_tiler_shader_dir}/upscale_sharpen.comp"
	"${gpu_tiler_shader_dir}/taa_encode.comp"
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

# FSR 3.1's passes (3rdparty/FidelityFX-SDK), one SPIR-V per permutation Kyty's contexts ask for:
# HDR colour and render-size motion vectors without jitter; inverted depth and the Lanczos LUT vary.
set(fsr3_shader_dir "${KYTY_THIRD_PARTY_DIR}/FidelityFX-SDK/sdk/src/backends/vk/shaders/fsr3upscaler")
set(fsr3_gpu_dir "${KYTY_THIRD_PARTY_DIR}/FidelityFX-SDK/sdk/include/FidelityFX/gpu")
set(fsr3_generated_dir "${PROJECT_BINARY_DIR}/fsr3_shaders")
file(GLOB_RECURSE fsr3_shader_includes CONFIGURE_DEPENDS "${fsr3_gpu_dir}/*.h")
set(fsr3_headers "")
set(fsr3_includes "")
set(fsr3_table "")
# FfxFsr3UpscalerPass ids and their shaders; 7 is the accumulate pass with sharpening.
foreach(entry "0:prepare_inputs" "1:luma_pyramid" "2:shading_change_pyramid" "3:shading_change"
              "4:prepare_reactivity" "5:luma_instability" "6:accumulate" "7:accumulate" "8:rcas"
              "9:debug_view" "10:autogen_reactive")
	string(REPLACE ":" ";" entry "${entry}")
	list(GET entry 0 pass)
	list(GET entry 1 pass_file)
	set(sharpen 0)
	if(pass EQUAL 7)
		set(sharpen 1)
	endif()
	foreach(inverted 0 1)
		foreach(lut 0 1)
			# FSR3UPSCALER_SHADER_PERMUTATION_*: LUT 1, HDR 2, low-res motion 4, inverted depth 16, sharpening 32.
			math(EXPR bits "${lut} + 2 + 4 + ${inverted} * 16 + ${sharpen} * 32")
			set(symbol "FSR3_${pass}_${bits}")
			set(header "${fsr3_generated_dir}/fsr3_${pass}_${bits}.h")
			set(source "${fsr3_shader_dir}/ffx_fsr3upscaler_${pass_file}_pass.glsl")
			# The defines the SDK's own build passes (CMakeCompileFSR3UpscalerShaders.txt), then the permutation's.
			add_custom_command(
				OUTPUT "${header}"
				COMMAND ${CMAKE_COMMAND} -E make_directory "${fsr3_generated_dir}"
				COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -S comp -e main -Os
				        -DFFX_GLSL=1 -DFFX_GPU=1
				        -DFFX_FSR3UPSCALER_OPTION_UPSAMPLE_SAMPLERS_USE_DATA_HALF=0
				        -DFFX_FSR3UPSCALER_OPTION_ACCUMULATE_SAMPLERS_USE_DATA_HALF=0
				        -DFFX_FSR3UPSCALER_OPTION_REPROJECT_SAMPLERS_USE_DATA_HALF=1
				        -DFFX_FSR3UPSCALER_OPTION_POSTPROCESSLOCKSTATUS_SAMPLERS_USE_DATA_HALF=0
				        -DFFX_FSR3UPSCALER_OPTION_UPSAMPLE_USE_LANCZOS_TYPE=2
				        -DFFX_FSR3UPSCALER_OPTION_REPROJECT_USE_LANCZOS_TYPE=${lut}
				        -DFFX_FSR3UPSCALER_OPTION_HDR_COLOR_INPUT=1
				        -DFFX_FSR3UPSCALER_OPTION_LOW_RESOLUTION_MOTION_VECTORS=1
				        -DFFX_FSR3UPSCALER_OPTION_JITTERED_MOTION_VECTORS=0
				        -DFFX_FSR3UPSCALER_OPTION_INVERTED_DEPTH=${inverted}
				        -DFFX_FSR3UPSCALER_OPTION_APPLY_SHARPENING=${sharpen}
				        "-I${fsr3_gpu_dir}" "-I${fsr3_gpu_dir}/fsr3upscaler" --vn ${symbol}
				        -o "${header}" "${source}"
				DEPENDS "${source}" ${fsr3_shader_includes}
				VERBATIM
			)
			list(APPEND fsr3_headers "${header}")
			string(APPEND fsr3_includes "#include \"fsr3_${pass}_${bits}.h\"\n")
			string(APPEND fsr3_table "\t{${pass}, ${bits}, ${symbol}, sizeof(${symbol})},\n")
		endforeach()
	endforeach()
endforeach()
file(CONFIGURE OUTPUT "${fsr3_generated_dir}/fsr3_permutations.h" @ONLY CONTENT
"#pragma once\n#include <cstddef>\n#include <cstdint>\n${fsr3_includes}
struct Fsr3Permutation {\n\tuint32_t pass;\n\tuint32_t bits;\n\tconst uint32_t* code;\n\tsize_t size;\n};
static const Fsr3Permutation FSR3_PERMUTATIONS[] = {\n${fsr3_table}};\n")
list(APPEND kyty_emulator_src ${fsr3_headers})

# Frame generation's passes (3rdparty/FidelityFX-SDK, FSR 3.1): frame interpolation with
# render-size motion vectors without jitter, inverted depth varying; optical flow with SDR input
# bits (its colour is read through a transfer function at run time).
set(fsr3_fg_headers "")
set(fsr3_fg_includes "")
set(fsr3_fi_table "")
set(fsr3_of_table "")
# FfxFrameInterpolationPass ids and their shaders.
foreach(entry "0:reconstruct_and_dilate" "1:setup" "2:reconstruct_previous_depth" "3:game_motion_vector_field"
              "4:optical_flow_vector_field" "5:disocclusion_mask" "6:-" "7:compute_inpainting_pyramid" "8:inpainting"
              "9:compute_game_vector_field_inpainting_pyramid" "10:debug_view")
	string(REPLACE ":" ";" entry "${entry}")
	list(GET entry 0 pass)
	list(GET entry 1 pass_file)
	if(NOT pass_file STREQUAL "-") # pass 6, interpolation itself, is ffx_frameinterpolation_pass.glsl
		set(source "${KYTY_THIRD_PARTY_DIR}/FidelityFX-SDK/sdk/src/backends/vk/shaders/frameinterpolation/ffx_frameinterpolation_${pass_file}_pass.glsl")
	else()
		set(source "${KYTY_THIRD_PARTY_DIR}/FidelityFX-SDK/sdk/src/backends/vk/shaders/frameinterpolation/ffx_frameinterpolation_pass.glsl")
	endif()
	foreach(inverted 0 1)
		# FRAMEINTERPOLATION_SHADER_PERMUTATION_*: low-res motion 1, jittered motion 2, inverted depth 4.
		math(EXPR bits "1 + ${inverted} * 4")
		set(symbol "FSR3_FI_${pass}_${bits}")
		set(header "${fsr3_generated_dir}/fsr3_fi_${pass}_${bits}.h")
		# The defines of the SDK's build (CMakeCompileFrameinterpolationShaders.txt), then the permutation's.
		add_custom_command(
			OUTPUT "${header}"
			COMMAND ${CMAKE_COMMAND} -E make_directory "${fsr3_generated_dir}"
			COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -S comp -e main -Os
			        -DFFX_GLSL=1 -DFFX_GPU=1
			        -DFFX_FRAMEINTERPOLATION_OPTION_UPSAMPLE_SAMPLERS_USE_DATA_HALF=0
			        -DFFX_FRAMEINTERPOLATION_OPTION_ACCUMULATE_SAMPLERS_USE_DATA_HALF=0
			        -DFFX_FRAMEINTERPOLATION_OPTION_REPROJECT_SAMPLERS_USE_DATA_HALF=1
			        -DFFX_FRAMEINTERPOLATION_OPTION_POSTPROCESSLOCKSTATUS_SAMPLERS_USE_DATA_HALF=0
			        -DFFX_FRAMEINTERPOLATION_OPTION_UPSAMPLE_USE_LANCZOS_TYPE=2
			        -DFFX_FRAMEINTERPOLATION_OPTION_LOW_RES_MOTION_VECTORS=1
			        -DFFX_FRAMEINTERPOLATION_OPTION_JITTER_MOTION_VECTORS=0
			        -DFFX_FRAMEINTERPOLATION_OPTION_INVERTED_DEPTH=${inverted}
			        "-I${fsr3_gpu_dir}" "-I${fsr3_gpu_dir}/frameinterpolation" --vn ${symbol}
			        -o "${header}" "${source}"
			DEPENDS "${source}" ${fsr3_shader_includes}
			VERBATIM
		)
		list(APPEND fsr3_fg_headers "${header}")
		string(APPEND fsr3_fg_includes "#include \"fsr3_fi_${pass}_${bits}.h\"\n")
		string(APPEND fsr3_fi_table "\t{${pass}, ${bits}, ${symbol}, sizeof(${symbol})},\n")
	endforeach()
endforeach()
# FfxOpticalflowPass ids and their shaders.
foreach(entry "0:prepare_luma" "1:compute_luminance_pyramid" "2:generate_scd_histogram" "3:compute_scd_divergence"
              "4:compute_optical_flow_advanced_pass_v5" "5:filter_optical_flow_pass_v5" "6:scale_optical_flow_advanced_pass_v5")
	string(REPLACE ":" ";" entry "${entry}")
	list(GET entry 0 pass)
	list(GET entry 1 pass_file)
	string(REGEX REPLACE "_pass_v5$" "" pass_stem "${pass_file}")
	if(pass_stem STREQUAL pass_file)
		set(source "${KYTY_THIRD_PARTY_DIR}/FidelityFX-SDK/sdk/src/backends/vk/shaders/opticalflow/ffx_opticalflow_${pass_file}_pass.glsl")
	else()
		set(source "${KYTY_THIRD_PARTY_DIR}/FidelityFX-SDK/sdk/src/backends/vk/shaders/opticalflow/ffx_opticalflow_${pass_file}.glsl")
	endif()
	set(symbol "FSR3_OF_${pass}_0")
	set(header "${fsr3_generated_dir}/fsr3_of_${pass}_0.h")
	add_custom_command(
		OUTPUT "${header}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${fsr3_generated_dir}"
		COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V --target-env vulkan1.3 -S comp -e main -Os
		        -DFFX_GLSL=1 -DFFX_GPU=1 -DFFX_OPTICALFLOW_OPTION_HDR_COLOR_INPUT=0
		        "-I${fsr3_gpu_dir}" "-I${fsr3_gpu_dir}/opticalflow" --vn ${symbol}
		        -o "${header}" "${source}"
		DEPENDS "${source}" ${fsr3_shader_includes}
		VERBATIM
	)
	list(APPEND fsr3_fg_headers "${header}")
	string(APPEND fsr3_fg_includes "#include \"fsr3_of_${pass}_0.h\"\n")
	string(APPEND fsr3_of_table "\t{${pass}, 0, ${symbol}, sizeof(${symbol})},\n")
endforeach()
file(CONFIGURE OUTPUT "${fsr3_generated_dir}/fsr3_fg_permutations.h" @ONLY CONTENT
"#pragma once\n#include \"fsr3_permutations.h\"\n${fsr3_fg_includes}
static const Fsr3Permutation FSR3_FI_PERMUTATIONS[] = {\n${fsr3_fi_table}};
static const Fsr3Permutation FSR3_OF_PERMUTATIONS[] = {\n${fsr3_of_table}};\n")
list(APPEND kyty_emulator_src ${fsr3_fg_headers})

# The shader disk cache's source version (src/shader_cache_version.cmake): a hash over the files
# the shader recompiler is built from and the project headers they include, computed at build
# time whenever one of them may have changed.
file(GLOB_RECURSE shader_cache_seeds CONFIGURE_DEPENDS
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/*.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/*.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/*.inc"
)
list(APPEND shader_cache_seeds
	"${KYTY_SOURCE_DIR}/graphics/shader/shader.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/shaderBindings.h"
	"${KYTY_SOURCE_DIR}/graphics/shader/shaderBindings.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/shaderPixelParameter.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/gpu_format.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/shaderDiskCache.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/pipeline/shaderDiskCache.h"
)
list(SORT shader_cache_seeds)
# Headers the seeds may include: the step reruns when one of them changes, and fails when the
# recompiler includes a header outside these directories.
set(shader_cache_roots
	"${KYTY_SOURCE_DIR}/graphics"
	"${KYTY_SOURCE_DIR}/common"
	"${KYTY_SOURCE_DIR}/kernel"
)
# "|"-separated: a ";" would split the custom command's argument.
list(JOIN shader_cache_roots "|" shader_cache_roots_arg)
file(GLOB_RECURSE shader_cache_headers CONFIGURE_DEPENDS
	"${KYTY_SOURCE_DIR}/graphics/*.h"
	"${KYTY_SOURCE_DIR}/graphics/*.inc"
	"${KYTY_SOURCE_DIR}/common/*.h"
	"${KYTY_SOURCE_DIR}/kernel/*.h"
)
set(shader_cache_seeds_file "${PROJECT_BINARY_DIR}/shaderCacheSeeds.txt")
list(JOIN shader_cache_seeds "\n" shader_cache_seeds_text)
file(CONFIGURE OUTPUT "${shader_cache_seeds_file}" CONTENT "${shader_cache_seeds_text}\n" @ONLY)
set(shader_cache_version_header "${PROJECT_BINARY_DIR}/shaderCacheVersion.h")
set(shader_cache_version_stamp "${PROJECT_BINARY_DIR}/shaderCacheVersion.stamp")
add_custom_command(
	OUTPUT "${shader_cache_version_stamp}"
	BYPRODUCTS "${shader_cache_version_header}"
	COMMAND ${CMAKE_COMMAND}
	        "-DSOURCE_DIR=${KYTY_SOURCE_DIR}"
	        "-DSEEDS_FILE=${shader_cache_seeds_file}"
	        "-DROOTS=${shader_cache_roots_arg}"
	        "-DEXTRA=${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} ${CMAKE_BUILD_TYPE} ${CMAKE_SYSTEM_PROCESSOR}"
	        "-DOUTPUT=${shader_cache_version_header}"
	        "-DSTAMP=${shader_cache_version_stamp}"
	        -P "${KYTY_SOURCE_DIR}/shader_cache_version.cmake"
	DEPENDS ${shader_cache_seeds} ${shader_cache_headers} "${shader_cache_seeds_file}"
	        "${KYTY_SOURCE_DIR}/shader_cache_version.cmake"
	COMMENT "Hashing the shader recompiler sources for the shader disk cache"
	VERBATIM
)
list(APPEND kyty_emulator_src "${shader_cache_version_stamp}" "${shader_cache_version_header}")

list(APPEND kyty_emulator_src
	"${KYTY_SOURCE_DIR}/emulator.h"
	"${KYTY_SOURCE_DIR}/emulator.cpp"
)
list(REMOVE_DUPLICATES kyty_emulator_src)

if (KYTY_CLANG_CL)
	set_source_files_properties(${kyty_emulator_src} PROPERTIES COMPILE_FLAGS "-Wno-pragma-pack -Wno-deprecated-declarations -D_TIMESPEC_DEFINED")
endif()

set(kyty_emulator_link_libraries common Vulkan::Headers fidelityfx_fsr3 spirv-tools-opt spirv-tools SDL3::SDL3-static imgui xxhash FFmpeg::ffmpeg fmt::fmt nlohmann_json::nlohmann_json LibAtrac9 kyty_git_version Zydis::Zydis xbyak::xbyak opus)

# Linux system libraries.
if(LINUX)
	find_package(Threads REQUIRED)
	list(APPEND kyty_emulator_link_libraries m ${CMAKE_DL_LIBS} Threads::Threads)
endif()

set(inc_headers
	${KYTY_SOURCE_DIR}
	${KYTY_THIRD_PARTY_DIR}/VulkanMemoryAllocator/include
	${KYTY_THIRD_PARTY_DIR}/SPIRV-Tools/include
	${KYTY_THIRD_PARTY_DIR}/SPIRV-Headers/include
	${KYTY_THIRD_PARTY_DIR}/fmt/include
	${KYTY_THIRD_PARTY_DIR}/xxhash
	${KYTY_THIRD_PARTY_DIR}/cpuinfo/include
	${KYTY_THIRD_PARTY_DIR}/renderdoc
	${KYTY_THIRD_PARTY_DIR}/stb
	${KYTY_THIRD_PARTY_DIR}/ffx-api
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
	if (WIN32)
		target_link_libraries(${target} iphlpapi)
	endif()
	if (KYTY_CLANG_CL)
		target_link_libraries(${target} onecore)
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
# Offline batch translation of shaders extracted from game files; a tool, not a test.
add_kyty_full_emulator_test(shader_batch_tool "${KYTY_TESTS_DIR}/ShaderBatchTool.cpp")
if(KYTY_CLANG_CL)
	# Symbols for the stack it prints when a shader crashes it.
	target_link_options(shader_batch_tool PRIVATE "/DEBUG:FULL"
		"/PDB:${CMAKE_CURRENT_BINARY_DIR}/shader_batch_tool.pdb")
endif()
# Times the driver's compile of SPIR-V modules, offline; a tool, not a test.
add_executable(pipeline_build_timer EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/PipelineBuildTimer.cpp")
target_link_libraries(pipeline_build_timer Vulkan::Headers)
# Checks the emitter's float min/max on the GPU (tests/data/float_minmax_check.spvasm); a tool.
add_executable(float_minmax_check EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/FloatMinMaxCheck.cpp")
target_link_libraries(float_minmax_check Vulkan::Headers)

add_executable(scalar_provenance_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ScalarProvenanceTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ReadLaneElimination.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNative.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNativeMemory.cpp"
)
target_link_libraries(scalar_provenance_tests fmt::fmt common)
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

add_executable(avplayer_file_tests EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/AvPlayerFileTests.cpp")
target_link_libraries(avplayer_file_tests common FFmpeg::ffmpeg ZArchive::zarchive)
target_include_directories(avplayer_file_tests PRIVATE ${inc_headers})

if (WIN32)
	# Guest loads from protected pages, completed by the instruction emulator (Windows contexts).
	add_executable(x64_load_emulation_tests EXCLUDE_FROM_ALL
		"${KYTY_TESTS_DIR}/X64LoadEmulationTests.cpp"
		"${KYTY_SOURCE_DIR}/loader/x64InstructionEmulator.cpp"
	)
	target_link_libraries(x64_load_emulation_tests common Zydis::Zydis)
	target_include_directories(x64_load_emulation_tests PRIVATE ${inc_headers})
endif()

add_executable(bit_array_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/BitArrayTests.cpp"
)
target_include_directories(bit_array_tests PRIVATE ${inc_headers})

add_executable(lru_cache_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/LruCacheTests.cpp"
)
target_include_directories(lru_cache_tests PRIVATE ${inc_headers})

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
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/gpu_format.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceMaterialization.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNative.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNativeMemory.cpp"
)
target_link_libraries(resource_materialization_tests fmt::fmt Tracy::TracyClient)
target_include_directories(resource_materialization_tests PRIVATE ${inc_headers})

add_executable(srt_native_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/SrtNativeTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/gpu_format.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceMaterialization.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNative.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNativeMemory.cpp"
)
target_link_libraries(srt_native_tests fmt::fmt Tracy::TracyClient)
target_include_directories(srt_native_tests PRIVATE ${inc_headers})

add_executable(resource_tracking_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ResourceTrackingTests.cpp"
	"${KYTY_SOURCE_DIR}/graphics/guest_gpu/gpu_format.cpp"
	"${KYTY_SOURCE_DIR}/graphics/host_gpu/hostMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/shaderPixelParameter.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtWalker.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNative.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/SrtNativeMemory.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceTracking.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceMaterialization.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ShaderInfoCollection.cpp"
	"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/BindingLayout.cpp"
)
target_link_libraries(resource_tracking_tests fmt::fmt common)
target_include_directories(resource_tracking_tests PRIVATE ${inc_headers})

add_executable(audio_out2_port_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/AudioOut2PortTests.cpp"
	"${KYTY_SOURCE_DIR}/libs/libAudio2.cpp"
	"${KYTY_SOURCE_DIR}/loader/timer.cpp"
)
target_link_libraries(audio_out2_port_tests common fmt::fmt)
target_include_directories(audio_out2_port_tests PRIVATE ${inc_headers})

add_executable(audio_out_timing_tests EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/AudioOutTimingTests.cpp")
target_link_libraries(audio_out_timing_tests common fmt::fmt SDL3::SDL3-static)
target_include_directories(audio_out_timing_tests PRIVATE ${inc_headers})

add_executable(ngs2_sampler_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/Ngs2SamplerTests.cpp"
	"${KYTY_SOURCE_DIR}/loader/timer.cpp"
)
target_link_libraries(ngs2_sampler_tests common fmt::fmt LibAtrac9)
target_include_directories(ngs2_sampler_tests PRIVATE ${inc_headers})

add_executable(pad_haptics_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/PadHapticsTests.cpp"
)
target_link_libraries(pad_haptics_tests common fmt::fmt SDL3::SDL3-static opus)
target_include_directories(pad_haptics_tests PRIVATE ${inc_headers})

add_executable(controller_settings_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/ControllerSettingsTests.cpp"
)
target_link_libraries(controller_settings_tests common fmt::fmt SDL3::SDL3-static)
target_include_directories(controller_settings_tests PRIVATE ${inc_headers})

add_executable(save_data_memory_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/SaveDataMemoryTests.cpp"
)
target_link_libraries(save_data_memory_tests common fmt::fmt)
target_include_directories(save_data_memory_tests PRIVATE ${inc_headers})

add_executable(png_enc_tests EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/PngEncTests.cpp")
target_link_libraries(png_enc_tests common fmt::fmt)
target_include_directories(png_enc_tests PRIVATE ${inc_headers})

add_executable(ces_tests EXCLUDE_FROM_ALL "${KYTY_TESTS_DIR}/CesTests.cpp")
target_link_libraries(ces_tests common fmt::fmt SDL3::SDL3-static)
target_include_directories(ces_tests PRIVATE ${inc_headers})

add_executable(save_data_dialog_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/SaveDataDialogTests.cpp"
	"${KYTY_SOURCE_DIR}/libs/dialog.cpp"
)
target_link_libraries(save_data_dialog_tests common fmt::fmt)
target_include_directories(save_data_dialog_tests PRIVATE ${inc_headers})

add_kyty_full_emulator_test(http_uri_parse_tests
	"${KYTY_TESTS_DIR}/HttpUriParseTests.cpp")

add_executable(event_queue_lifetime_tests EXCLUDE_FROM_ALL
	"${KYTY_TESTS_DIR}/EventQueueLifetimeTests.cpp"
	"${KYTY_SOURCE_DIR}/kernel/eventQueue.cpp"
	"${KYTY_SOURCE_DIR}/loader/timer.cpp"
)
target_link_libraries(event_queue_lifetime_tests common fmt::fmt)
target_include_directories(event_queue_lifetime_tests PRIVATE ${inc_headers})

add_kyty_full_emulator_test(kernel_file_system_tests
	"${KYTY_TESTS_DIR}/KernelFileSystemTests.cpp")
target_link_libraries(kernel_file_system_tests ZArchive::zarchive)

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
	# Resource tracking gives a shader up by throwing (Fail, caught in TrackResources); utils.cmake
	# turns exceptions off for clang and GCC, while clang-cl builds have them on (/EHsc). Every
	# target that compiles the file, the emulator included, needs them on.
	set_source_files_properties(
		"${KYTY_SOURCE_DIR}/graphics/shader/recompiler/ir/passes/ResourceTracking.cpp"
		PROPERTIES COMPILE_OPTIONS -fexceptions)
endif()

if(BUILD_TESTING)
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
	add_test(NAME avplayer_file COMMAND $<TARGET_FILE:avplayer_file_tests>)
	if (WIN32)
		add_test(NAME x64_load_emulation COMMAND $<TARGET_FILE:x64_load_emulation_tests>)
	endif()
	add_test(NAME bit_array COMMAND $<TARGET_FILE:bit_array_tests>)
	add_test(NAME lru_cache COMMAND $<TARGET_FILE:lru_cache_tests>)
	add_test(NAME shader_vertex_metadata COMMAND $<TARGET_FILE:shader_vertex_metadata_tests>)
	add_test(NAME resource_materialization COMMAND $<TARGET_FILE:resource_materialization_tests>)
	add_test(NAME srt_native COMMAND $<TARGET_FILE:srt_native_tests>)
	add_test(NAME resource_tracking COMMAND $<TARGET_FILE:resource_tracking_tests>)
	add_test(NAME event_queue_lifetime COMMAND $<TARGET_FILE:event_queue_lifetime_tests>)
	add_test(NAME kernel_file_system COMMAND $<TARGET_FILE:kernel_file_system_tests>)
	add_test(NAME sync_on_address COMMAND $<TARGET_FILE:sync_on_address_tests>)
	add_test(NAME audio_out2_port COMMAND $<TARGET_FILE:audio_out2_port_tests>)
	add_test(NAME audio_out_timing COMMAND $<TARGET_FILE:audio_out_timing_tests>)
	add_test(NAME ngs2_sampler COMMAND $<TARGET_FILE:ngs2_sampler_tests>)
	add_test(NAME pad_haptics COMMAND $<TARGET_FILE:pad_haptics_tests>)
	add_test(NAME controller_settings COMMAND $<TARGET_FILE:controller_settings_tests>)
	add_test(NAME save_data_memory COMMAND $<TARGET_FILE:save_data_memory_tests>)
	add_test(NAME png_enc COMMAND $<TARGET_FILE:png_enc_tests>)
	add_test(NAME ces COMMAND $<TARGET_FILE:ces_tests>)
	add_test(NAME save_data_dialog COMMAND $<TARGET_FILE:save_data_dialog_tests>)
	add_test(NAME http_uri_parse COMMAND $<TARGET_FILE:http_uri_parse_tests>)
	add_test(NAME shader_recompiler_compute COMMAND $<TARGET_FILE:shader_recompiler_compute_tests>)
	add_test(NAME shader_recompiler_alignbyte
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --alignbyte-only)
	add_test(NAME graphics_pipeline_rasterization
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --polygon-mode-only)
	add_test(NAME graphics_draw_offsets
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --draw-offset-only)
	add_test(NAME virtual_memory_allocation
		COMMAND $<TARGET_FILE:virtual_memory_allocation_tests>)
	add_test(NAME guest_red_zone_patcher
		COMMAND $<TARGET_FILE:virtual_memory_allocation_tests> --red-zone-patcher-only)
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
	add_test(NAME color_render_target_1d
		COMMAND $<TARGET_FILE:shader_recompiler_compute_tests> --rt1d-only)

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
		avplayer_file_tests
		bit_array_tests
		lru_cache_tests
		shader_vertex_metadata_tests
		resource_materialization_tests
		srt_native_tests
		resource_tracking_tests
		event_queue_lifetime_tests
		kernel_file_system_tests
		sync_on_address_tests
		shader_recompiler_compute_tests
		virtual_memory_allocation_tests
		audio_out2_port_tests
		audio_out_timing_tests
		ngs2_sampler_tests
		pad_haptics_tests
		controller_settings_tests
		save_data_memory_tests
		png_enc_tests
		ces_tests
		save_data_dialog_tests
		http_uri_parse_tests
	)
	if (WIN32)
		add_dependencies(kyty_tests x64_load_emulation_tests)
	endif()
endif()

# Test Darwin signal-context restoration for SSE4a instructions.
if(APPLE AND (CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64" OR
		(NOT CMAKE_OSX_ARCHITECTURES AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")))
	add_executable(macos_sse4a_tests EXCLUDE_FROM_ALL
		"${KYTY_TESTS_DIR}/macosSse4aTests.cpp"
		"${KYTY_SOURCE_DIR}/loader/x64InstructionEmulator.cpp"
	)
	target_link_libraries(macos_sse4a_tests common fmt::fmt Zydis::Zydis)
	target_include_directories(macos_sse4a_tests PRIVATE ${inc_headers})
	if(BUILD_TESTING)
		add_test(NAME macos_sse4a COMMAND $<TARGET_FILE:macos_sse4a_tests>)
		set_tests_properties(macos_sse4a PROPERTIES TIMEOUT 15)
		add_dependencies(kyty_tests macos_sse4a_tests)
	endif()
endif()

# -DKYTY_WOLV_PORT=ON (Windows): kyty_emulator built as the Marvel's Wolverine PC port (src/port-wolv): Wolverine.exe,
# a Windows program without a console, with its launcher, settings.ini and the in-game F1 menu. Off: as before.
option(KYTY_WOLV_PORT "Build kyty_emulator as Wolverine.exe, the Marvel's Wolverine PC port (Windows)" OFF)
set(kyty_emulator_main "${KYTY_SOURCE_DIR}/main.cpp")
if (KYTY_WOLV_PORT AND WIN32)
	enable_language(RC)
	set(kyty_wolv_dir "${KYTY_SOURCE_DIR}/port-wolv")
	set(kyty_emulator_main
		"${kyty_wolv_dir}/wv-main.cpp"
		"${kyty_wolv_dir}/wv-menu.cpp"
		"${kyty_wolv_dir}/wv-gpu-fx.cpp"
		"${kyty_wolv_dir}/wv-settings.cpp"
		"${kyty_wolv_dir}/wv-i18n.cpp"
		"${kyty_wolv_dir}/wv-precompile.cpp"
		"${kyty_wolv_dir}/wv-shaderprep.cpp"
		"${kyty_wolv_dir}/wv-shaderprep.h"
		"${kyty_wolv_dir}/wv-port.h"
		"${kyty_wolv_dir}/wv-settings.h"
		"${kyty_wolv_dir}/wv-i18n.h"
		"${kyty_wolv_dir}/wv-style.h"
		"${kyty_wolv_dir}/wv-port.rc"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdl3.cpp"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdlgpu3.cpp"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdlrenderer3.cpp")
	set_source_files_properties(
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdl3.cpp"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdlgpu3.cpp"
		"${KYTY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdlrenderer3.cpp"
		PROPERTIES COMPILE_OPTIONS "/W0")
	set_property(SOURCE "${kyty_wolv_dir}/wv-port.rc" APPEND PROPERTY INCLUDE_DIRECTORIES "${kyty_wolv_dir}")
	# The resource compiler does not track the icon/manifest: rebuild the .rc when they change (new icon in the exe).
	set_property(SOURCE "${kyty_wolv_dir}/wv-port.rc" APPEND PROPERTY OBJECT_DEPENDS
	             "${kyty_wolv_dir}/wolverine.ico" "${kyty_wolv_dir}/wv-port.manifest")
	message(STATUS "Building the Marvel's Wolverine PC port (KYTY_WOLV_PORT): Wolverine.exe")
endif()
add_executable(kyty_emulator ${kyty_emulator_main} ${kyty_emulator_src})
if (KYTY_WOLV_PORT AND WIN32)
	set_target_properties(kyty_emulator PROPERTIES WIN32_EXECUTABLE ON OUTPUT_NAME "Wolverine")
	set(wolv_shader_files)
	foreach(stage IN ITEMS vert frag)
		set(shader_src "${kyty_wolv_dir}/wv-volfog.${stage}")
		set(shader_bin "${CMAKE_CURRENT_BINARY_DIR}/wv-shaders/WolverineVolFog.${stage}.spv")
		add_custom_command(OUTPUT "${shader_bin}"
			COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/wv-shaders"
			COMMAND "${KYTY_GLSLANG_VALIDATOR}" -V "${shader_src}" -o "${shader_bin}"
			DEPENDS "${shader_src}" VERBATIM)
		list(APPEND wolv_shader_files "${shader_bin}")
	endforeach()
	add_custom_target(wolv_menu_shaders
		COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:kyty_emulator>"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different ${wolv_shader_files} "$<TARGET_FILE_DIR:kyty_emulator>"
		DEPENDS ${wolv_shader_files} VERBATIM)
	add_dependencies(kyty_emulator wolv_menu_shaders)
	target_compile_definitions(kyty_emulator PRIVATE KYTY_WOLV_PORT=1)
	target_include_directories(kyty_emulator PRIVATE "${KYTY_THIRD_PARTY_DIR}/imgui" "${KYTY_THIRD_PARTY_DIR}/imgui/backends")
	if (MSVC)
		# A Windows program with the emulator's wmain (wv-main.cpp): no console window.
		target_link_options(kyty_emulator PRIVATE "/ENTRY:wmainCRTStartup" "/MANIFEST:NO")
	endif()
	target_link_libraries(kyty_emulator ole32 oleaut32 shell32 uuid gdi32 user32 dxgi)
	# "cmake --build . --target Wolverine" builds it too.
	add_custom_target(Wolverine DEPENDS kyty_emulator)
endif()
configure_macos_guest_address_space(kyty_emulator)

set(KYTY_TROPHY_UNLOCK_SOUND "${CMAKE_CURRENT_SOURCE_DIR}/assets/sounds/trophy-unlock.wav")
add_custom_target(kyty_trophy_sound
	COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:kyty_emulator>/assets/sounds"
	COMMAND ${CMAKE_COMMAND} -E copy_if_different "${KYTY_TROPHY_UNLOCK_SOUND}"
		"$<TARGET_FILE_DIR:kyty_emulator>/assets/sounds/trophy-unlock.wav"
	VERBATIM)
add_dependencies(kyty_emulator kyty_trophy_sound)
install(FILES "${KYTY_TROPHY_UNLOCK_SOUND}" DESTINATION assets/sounds)

target_link_libraries(kyty_emulator ${kyty_emulator_link_libraries})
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

clang_tidy_check(kyty_emulator "" "${check_headers}" "${inc_headers}")

include_what_you_use(kyty_emulator "${inc_headers}")

set(KYTY_EMULATOR_MAP_NAME "kyty_emulator_${KYTY_COMPILER_ID}_${KYTY_LINKER_ID}.map")

set(KYTY_EMULATOR_MAP_LINK_PATH "${CMAKE_CURRENT_BINARY_DIR}/${KYTY_EMULATOR_MAP_NAME}")
set(KYTY_EMULATOR_PDB_LINK_PATH "${CMAKE_CURRENT_BINARY_DIR}/kyty_emulator.pdb")

if(KYTY_CLANG_CL)
	target_link_options(kyty_emulator PRIVATE
		"/DYNAMICBASE:NO"
		"/DEBUG:FULL"
		"/PDB:${KYTY_EMULATOR_PDB_LINK_PATH}"
		"/lldmap:${KYTY_EMULATOR_MAP_LINK_PATH}"
	)
	add_custom_command(TARGET kyty_emulator POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${KYTY_THIRD_PARTY_DIR}/winpthread/bin/libwinpthread-1.dll" $<TARGET_FILE_DIR:kyty_emulator>/libwinpthread-1.dll)
elseif(WIN32 OR LINUX)
	set_target_properties(kyty_emulator PROPERTIES LINK_FLAGS "${KYTY_LD_OPTIONS}")
	# LINK_FLAGS is a space-delimited string: a -Map path containing spaces would
	# be split into bogus arguments, so pass it as a discrete link option instead.
	target_link_options(kyty_emulator PRIVATE "-Wl,-Map=${KYTY_EMULATOR_MAP_LINK_PATH}")
endif()

if(LINUX)
    target_link_options(kyty_emulator PRIVATE
        $<$<CONFIG:Release>:-Wl,--strip-all>
    )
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

# wolv-upscalers (src/graphics/host_gpu/renderer/upscaler/upscaleOptions.h), located as the earlier port did:
# Intel XeSS SR (xess.cpp): the XeSS SDK's headers when fetched beside the build (_Build/deps/xess); libxess.dll is
# loaded at run time from next to the emulator.
set(KYTY_XESS_SDK "${CMAKE_CURRENT_SOURCE_DIR}/_Build/deps/xess" CACHE PATH "Intel XeSS SDK (inc/xess/xess_vk.h)")
if (WIN32 AND EXISTS "${KYTY_XESS_SDK}/inc/xess/xess_vk.h")
	set_property(SOURCE "${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/upscaler/xess.cpp" APPEND PROPERTY
	             INCLUDE_DIRECTORIES "${KYTY_XESS_SDK}/inc")
	set_property(SOURCE "${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/upscaler/xess.cpp" APPEND PROPERTY
	             COMPILE_DEFINITIONS KYTY_XESS=1)
	message(STATUS "XeSS SDK: ${KYTY_XESS_SDK}")
else()
	message(STATUS "XeSS SDK not found (${KYTY_XESS_SDK}/inc/xess/xess_vk.h): --pssr-upscaler xess stays linear")
endif()
# DLSS Frame Generation (dlssg.cpp): the NVIDIA Streamline SDK when unpacked under _Build/deps (never part of the
# repository). Its DLLs are loaded at run time (--streamline-dir).
if (WIN32)
	set(KYTY_STREAMLINE_SDK "${CMAKE_CURRENT_SOURCE_DIR}/_Build/deps/streamline/sdk" CACHE PATH
	    "NVIDIA Streamline SDK (include/sl.h) for KYTY_FRAMEGEN_BACKEND=dlssg")
	if (EXISTS "${KYTY_STREAMLINE_SDK}/include/sl.h")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/upscaler/dlssg.cpp" APPEND PROPERTY
		             INCLUDE_DIRECTORIES "${KYTY_STREAMLINE_SDK}/include")
		set_property(SOURCE "${KYTY_SOURCE_DIR}/graphics/host_gpu/renderer/upscaler/dlssg.cpp" APPEND PROPERTY
		             COMPILE_DEFINITIONS KYTY_FRAMEGEN_STREAMLINE=1)
		message(STATUS "Streamline SDK: ${KYTY_STREAMLINE_SDK}")
	else()
		message(STATUS "Streamline SDK not found (${KYTY_STREAMLINE_SDK}/include/sl.h): DLSS-G off in this build")
	endif()
endif()
# AMD FSR 4 (fsr4.cpp): the model's SPIR-V, weights and manifests (MIT, fsr4_shaders/LICENSE-FSR4-v07.txt) next to the
# emulator, read at run time.
add_custom_command(TARGET kyty_emulator POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory
	"${CMAKE_CURRENT_SOURCE_DIR}/fsr4_shaders" $<TARGET_FILE_DIR:kyty_emulator>/fsr4_shaders)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/fsr4_shaders" DESTINATION .)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSES/Streamline-MIT.txt" DESTINATION LICENSES)

install(TARGETS kyty_emulator DESTINATION .)
# Wolverine: the shipped shader list without the game's code (shaderListHints.h). The emulator completes it from the
# player's game files into _ShaderList/PPSA03671/list.bin at the first start, then precompiles every shader in it.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/wolv-seeds/PPSA03671/list.hints")
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/wolv-seeds/PPSA03671/list.hints" DESTINATION _ShaderList/PPSA03671)
endif()
if(KYTY_BUILD_LAUNCHER)
	add_subdirectory("${KYTY_SOURCE_DIR}/launcher" "${CMAKE_CURRENT_BINARY_DIR}/launcher")

	if(LINUX)
		target_link_options(launcher PRIVATE $<$<CONFIG:Release>:-Wl,--strip-all>)
	endif()
endif()
if(KYTY_CLANG_CL)
	install(FILES "${KYTY_THIRD_PARTY_DIR}/winpthread/bin/libwinpthread-1.dll" DESTINATION .)
endif()
