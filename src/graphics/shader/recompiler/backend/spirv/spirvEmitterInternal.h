#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SPIRVEMITTER_INTERNAL_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SPIRVEMITTER_INTERNAL_H_

#include "common/common.h"
#include "common/stringUtils.h"
#include "graphics/shader/recompiler/BufferFormat.h"
#include "graphics/shader/recompiler/backend/spirv/SpirvBuilder.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "graphics/shader/recompiler/ir/passes/ResourceMaterialization.h"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <map>
#include <spirv/unified1/GLSL.std.450.h>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Libs::Graphics::ShaderRecompiler::Spirv::Emitter {

struct InputBinding : IR::StageInput {
	uint32_t variable_id = 0;
};

struct OutputBinding : IR::StageOutput {
	uint32_t variable_id        = 0;
	uint32_t mesh_data_variable = 0;
};

using ImageDimension = Decoder::ImageDimension;

struct ImageDimensionInfo {
	ImageDimension dimension;
	uint32_t       spirv_dimension;
	uint32_t       coordinate_components;
	uint32_t       spatial_components;
	uint32_t       arrayed;
	uint32_t       multisampled;
};

constexpr std::array<ImageDimensionInfo, 7> ImageDimensions {{
    {ImageDimension::Dim1D, spv::Dim1D, 1, 1, 0, 0},
    {ImageDimension::Dim1DArray, spv::Dim1D, 2, 1, 1, 0},
    {ImageDimension::Dim2D, spv::Dim2D, 2, 2, 0, 0},
    {ImageDimension::Dim2DArray, spv::Dim2D, 3, 2, 1, 0},
    {ImageDimension::Dim3D, spv::Dim3D, 3, 3, 0, 0},
    {ImageDimension::Dim2DMsaa, spv::Dim2D, 2, 2, 0, 1},
    {ImageDimension::Dim2DMsaaArray, spv::Dim2D, 3, 2, 1, 1},
}};

const ImageDimensionInfo& ImageDimensionInfoFor(ImageDimension dimension);

struct SpirvRequirements {
	bool bvh                          = false;
	bool subgroup_ballot              = false;
	bool subgroup_barrier             = false;
	bool subgroup_shuffle             = false;
	bool subgroup_local_invocation_id = false;
	bool subgroup_arithmetic          = false;
	bool compute_derivatives          = false;
	bool image_gather_extended        = false;
	bool function_lds                 = false;
	// Dwords the function-scope LDS array needs, from bounds on every LDS address; 0 when some
	// address is unbounded.
	uint32_t function_lds_dwords      = 0;
	bool function_scratch             = false;
	bool pixel_valid_mask             = false;
	bool buffer_int64_atomics         = false;
	bool buffer_u8                    = false;
	bool buffer_u16                   = false;
	bool shared_int64_atomics         = false;
	bool coherent_buffers             = false;
	bool float64                      = false;
	bool shader_clock                 = false;
};

SpirvRequirements AnalyzeProgramRequirements(const IR::Program& program);

// The id of a descriptor variable. Everywhere but in a callable split it is a plain id. A module of
// a callable split with the fixed layout (BindingLayout::rt_fixed) must declare only what its own
// code uses, in an order its own code decides (IR/RtCallable.h): the ids are reserved before any
// code is emitted (ReserveRtDescriptors) and the variables whose id was read are declared after it
// (DefineUsedRtDescriptors). Reading the id (the conversion) marks it; a comparison does not.
class DescriptorVariable {
public:
	DescriptorVariable()                                     = default;
	DescriptorVariable(const DescriptorVariable&)            = delete;
	DescriptorVariable& operator=(const DescriptorVariable&) = delete;
	DescriptorVariable& operator=(uint32_t id) {
		m_id = id;
		return *this;
	}
	// NOLINTNEXTLINE(google-explicit-constructor)
	operator uint32_t() const {
		m_used = true;
		return m_id;
	}
	[[nodiscard]] bool operator==(uint32_t id) const { return m_id == id; }
	[[nodiscard]] bool operator==(int id) const { return m_id == static_cast<uint32_t>(id); }
	[[nodiscard]] uint32_t Id() const { return m_id; }
	[[nodiscard]] bool     Used() const { return m_used; }

private:
	uint32_t     m_id   = 0;
	mutable bool m_used = false;
};

// KYTY_NO_FLOAT_CONTROLS: shaders built without SignedZeroInfNanPreserve (spirvEmitterModule.cpp).
bool FloatControlsDisabled(uint64_t shader_hash);

struct ValueEmitContext;

struct EmitterState {
	EmitterState(const IR::Program& program_, ShaderStageInputInfo input_info_)
	    : builder(program_.stage == ShaderType::Mesh || program_.rt_role != IR::RtRole::None ? 0x00010400u
	                                                                                        : 0x00010300u),
	      program(program_), input_info(input_info_),
	      requirements(AnalyzeProgramRequirements(program_)) {
		if (ShaderWorkgroupInput(program.stage, input_info) != nullptr) {
			lds_storage_class = spv::StorageClassWorkgroup;
		}
		if (IR::FindBinding(program.bindings, IR::DescriptorBindingKind::SharedMemory) != nullptr) {
			lds_storage_class = spv::StorageClassStorageBuffer;
		}
		rt_relocate = program.bindings.rt_shared && program.rt_role == IR::RtRole::Callable;
		if (program.bindings.rt_fixed) {
			// v442: what this module itself reads and writes (program.blocks is its range).
			rt_shared = IR::CollectMemoryResources(program, program.blocks, rt_module_buffers);
			if (input_info.compute != nullptr && input_info.compute->lds_storage) {
				lds_storage_class = spv::StorageClassStorageBuffer; // not the other modules' business
			}
		}
	}

	Builder                                          builder;
	const IR::Program&                               program;
	ShaderStageInputInfo                             input_info;
	uint32_t                                        void_type = 0;
	uint32_t                                        bool_type = 0;
	uint32_t                                        u32_type = 0;
	uint32_t                                        native_u64_type = 0;
	uint32_t                                        i32_type = 0;
	uint32_t                                        f32_type = 0;
	uint32_t                                        f64_type = 0;
	uint32_t                                        u32_pair_type = 0;
	uint32_t                                        i32_pair_type = 0;
	uint32_t                                        function_type = 0;
	std::array<uint32_t, 3>                          bool_vector_types {};
	std::array<uint32_t, 3>                          u32_vector_types {};
	std::array<uint32_t, 3>                          i32_vector_types {};
	std::array<uint32_t, 3>                          f32_vector_types {};
	std::array<uint32_t, 6>                          tess_variables {};
	uint32_t                                         tess_inner_variable = 0;
	uint32_t                                         tess_patch_base     = 0;

	const SpirvRequirements                          requirements;
	// SignedZeroInfNanPreserve for 32-bit floats: NaN-aware GLSL.std.450 operations (NMin, NMax,
	// OpIsNan) then have the defined results the guest's IEEE instructions need.
	const bool float_controls = !FloatControlsDisabled(program.shader_hash);
	// SPIR-V ids whose FP32 value is known to carry no denormal: results of the software flush
	// (EmitFlushF32DenormAlways), and bitcasts, negations and selects of such ids. Flushing one
	// again is the identity, so it is skipped (the legacy MAD chains flushed each operand that the
	// previous MAD had just flushed).
	std::unordered_set<uint32_t> f32_flushed;
	uint32_t                                         lane_count              = 1;
	// Execution scope of the barriers that keep one guest wave's LDS accesses in order across
	// host invocations (WaveLdsScope in SpirvEmitter.cpp); 0 when none are emitted.
	uint32_t                                         wave_lds_scope          = 0;
	uint32_t                                         lane_half               = 0;
	DescriptorVariable                               storage_buffer_variable;
	DescriptorVariable                               storage_buffer_u8_variable;
	DescriptorVariable                               storage_buffer_u16_variable;
	DescriptorVariable                               storage_buffer_u64_variable;
	std::array<uint32_t, IR::ShaderInfo::MaxBuffers> memory_byte_offsets {};
	std::array<uint32_t, IR::ShaderInfo::MaxBuffers> memory_dword_lengths {};
	// v424g: the per-draw stride data words (BindingLayout::BufferStrideDword), loaded once at
	// function entry (EmitMemoryOffsets) so accesses inside loops do not reload them.
	std::array<uint32_t, IR::ShaderInfo::MaxBuffers> buffer_stride_values {};
	// Write bitmap (BindingLayout::write_tracking): the bitmap's device address, each memory
	// binding's guest base (u64 ids; a base of 0 is not tracked in that draw), and whether the
	// instruction being emitted writes memory.
	uint32_t                                         write_bitmap_address    = 0;
	std::array<uint32_t, IR::ShaderInfo::MaxBuffers> write_track_bases {};
	bool                                             emitting_write          = false;
	// The instruction EmitDirectInstruction is emitting, and its lane (gpu_records_ssa bounds).
	const IR::Inst*                                  emitting_inst           = nullptr;
	ValueEmitContext*                                emitting_ctx            = nullptr;
	DescriptorVariable                               bda_pagetable_variable;
	DescriptorVariable                               fault_buffer_variable;
	uint32_t                                         bda_pointer_function    = 0;
	uint32_t                                         bvh_intersect_function  = 0;
	// One formatted component through a GPU-selected descriptor (see spirvEmitterMemory.cpp);
	// allocated on first use, defined after the program's functions.
	uint32_t                                         indirect_formatted_function = 0;
	// v432: BoundFormattedLoad's decode function, without and with coherent (volatile) loads.
	std::array<uint32_t, 2>                          bound_formatted_function {};
	// v446a: which branch blocks of this wave32 program take per-lane EXEC/VCC branches
	// (spirvEmitterFlow.cpp WaveUniformBranch; the others stay wave-uniform); filled when the first
	// branch asks. wave_per_lane_all: every branch per-lane.
	bool                                             wave_uniform_ready = false;
	bool                                             wave_per_lane_all  = false;
	std::unordered_set<const IR::Block*>             wave_per_lane_blocks;
	DescriptorVariable                               gds_variable;
	uint32_t                                         gds_length              = 0;
	uint32_t                                         push_constant_variable  = 0;
	DescriptorVariable                               shader_data_storage_variable;
	DescriptorVariable shader_data_uniform_variable; // KYTY_SHADER_DATA_UBO
	DescriptorVariable                               flattened_srt_variable;
	spv::StorageClass                                lds_storage_class = spv::StorageClassFunction;
	// v440 callable split: the payload variable (CallableDataKHR in the ray-generation shader,
	// IncomingCallableDataKHR in a callable) and the launch built-ins.
	uint32_t                                         rt_payload_variable = 0;
	uint32_t                                         rt_launch_id        = 0;
	uint32_t                                         rt_launch_size      = 0;
	uint32_t                                         lds_base_dwords         = 0;
	DescriptorVariable                               lds_variable;
	DescriptorVariable                               lds_u64_variable;
	std::array<uint32_t, 2>                          scratch_variable {};
	std::array<DescriptorVariable, IR::ImageBindingCount> image_variables {};
	// Bindless images: set-1 runtime arrays by image type, the key -> slot translation buffer,
	// and the slot EmitImage computed for the instruction being emitted (0 when none).
	std::map<uint32_t, uint32_t>                     bindless_image_variables;
	DescriptorVariable                               bindless_translation_variable;
	DescriptorVariable                               bindless_feedback_variable;
	uint32_t                                         bindless_slot                 = 0;
	// The raw translation entry behind bindless_slot (BindlessSlotArrayFlag marks a 2D or 2D-array
	// texture a 3D image instruction samples).
	uint32_t                                         bindless_translation_raw      = 0;
	// v448: for a bindless 2D-array image, the bool "the slot holds a cube T#"
	// (BindlessSlotCubeFlag); the coordinates are then cube face coordinates. 0 when none.
	uint32_t                                         bindless_cube                 = 0;
	// While image_override_index names a resource, ImageResourceAt() returns image_override for
	// it: the same instruction emitted against another view type of its texture.
	uint32_t                                         image_override_index          = UINT32_MAX;
	IR::ImageResource                                image_override {};
	DescriptorVariable                               bindless_sampler_variable;
	uint32_t                                         bindless_sampler_slot         = 0;
	DescriptorVariable         sampler_variable;
	uint32_t                   main_func                             = 0;
	uint32_t                   mesh_guest_func                       = 0;
	// POPS with the fragment interlock: the guest code is this function (it returns whether the
	// pixel stays: the valid mask); main begins the interlock, calls it, ends the interlock once,
	// then kills. One Begin/End pair in main's only block: uniform control flow, exactly once.
	uint32_t                   pops_body_func                        = 0;
	uint32_t                   mesh_allocation                       = 0;
	uint32_t                   mesh_primitive_data                   = 0;
	uint32_t                   mesh_primitives                       = 0;
	uint32_t                   mesh_cull                             = 0;
	uint32_t                   mesh_zero_position_mask               = 0;
	uint32_t                   mesh_zero_position_words              = 0;
	// A subgroup larger than the host workgroup runs in mesh_passes passes (ShaderMeshInputInfo):
	// mesh_pass_variable holds the current pass, and the guest program is cut at its barriers
	// into mesh_segment_funcs, each called once per pass.
	uint32_t                   mesh_passes                           = 1;
	uint32_t                   mesh_pass_variable                    = 0;
	std::vector<uint32_t>      mesh_segment_funcs;
	uint32_t                   entry_label                           = 0;
	uint32_t                   current_label                         = 0;
	const IR::Block*           current_block                         = nullptr;
	uint32_t                   pixel_valid_mask_variable             = 0;
	// KYTY_LOOP_GUARD_HASHES: a per-invocation count of loop-exit decisions; past the limit every
	// loop exit is taken, so a loop whose trip count comes from bad data ends instead of hanging
	// the GPU (structured loops; the dispatcher has its own bound).
	uint32_t                   loop_guard_variable                   = 0;
	// v443 (a ray-generation module with loops, KYTY_RT_MISSING_CALL=0: none): function-local,
	// set once a lane's call target was not in the pipeline's target table (EmitExecuteCallable).
	uint32_t                   rt_missing_call_variable              = 0;
	uint32_t                   loop_guard_report_function            = 0; // void(u32 decisions)
	// v443e: a callable's loop cap (IR::RtCallableLoopLimit) uses the guard's counter with its own
	// limit and report: void(u32 decisions, u32 pc) (DefineRtLoopCapReport, spirvEmitterRt.cpp).
	uint32_t                   rt_loop_cap                           = 0;
	uint32_t                   rt_loop_cap_report_function           = 0;
	uint32_t                   rt_entry_lanes_variable               = 0; // function-local: the subgroup's lanes at the callable's start
	std::vector<uint32_t>      loop_guard_merges;
	std::vector<uint32_t>      rt_call_loop_merges; // v443: the merge blocks of the loops the call is in
	uint32_t                   subgroup_local_invocation_id_variable = 0;
	// KYTY_PROBE_TESS_LEVELS=1 with a probed evaluation shader: gl_TessLevelOuter / Inner inputs.
	uint32_t                   probe_tess_outer_variable = 0;
	uint32_t                   probe_tess_inner_variable = 0;
	uint32_t                   per_vertex_variable                   = 0;
	uint32_t                   point_size_variable                   = 0;
	uint32_t                   clip_distance_variable                = 0;
	uint32_t                   invalid_position_clip_distance        = UINT32_MAX;
	uint32_t                   cull_distance_variable                = 0;
	uint32_t                   layer_variable                        = 0;
	uint32_t                   viewport_index_variable               = 0;
	uint32_t                   depth_variable                        = 0;
	uint32_t                   sample_mask_variable                  = 0;
	std::vector<InputBinding>  inputs;
	std::vector<OutputBinding> outputs;
	std::vector<uint32_t>      interface_variables;
	// v442, a module of a callable split with the fixed layout (BindingLayout::rt_fixed): the
	// buffers (resource indices) its own code accesses and whether it uses LDS or GDS.
	std::vector<uint32_t>      rt_module_buffers;
	IR::SharedMemoryResources  rt_shared;
	// v443, a shared callable (BindingLayout::rt_shared, IR/RtCallable.h): the numbers that depend
	// on its place in the merged program come from its shader record (RtPlaced). The record's
	// variable, its words so far and the slot of each number by what it means.
	bool                       rt_relocate        = false;
	uint32_t                   rt_record_variable = 0;
	std::vector<uint32_t>      rt_record_words;
	std::map<std::pair<uint32_t, uint32_t>, uint32_t> rt_record_slots;
	// The binding index of each memory binding as a value (EmitMemoryOffsets), by binding index.
	std::array<uint32_t, IR::ShaderInfo::MaxBuffers> rt_buffer_index_ids {};
	std::unordered_map<const IR::Block*, uint32_t> labels;
	uint32_t                   rt_trace_mark_function                = 0;
};

uint32_t TypeVoid(EmitterState& state);
uint32_t TypeBool(EmitterState& state);
uint32_t TypeBoolVector(EmitterState& state, uint32_t components);
uint32_t TypeU32(EmitterState& state);
uint32_t TypeU64(EmitterState& state);
uint32_t TypeScalarU64(EmitterState& state);
uint32_t TypeU32Pair(EmitterState& state);
uint32_t TypeI32(EmitterState& state);
uint32_t TypeI32Pair(EmitterState& state);
uint32_t TypeF32(EmitterState& state);
uint32_t TypeF64(EmitterState& state);
uint32_t TypeU32Vector(EmitterState& state, uint32_t components);

uint32_t TypeU32Composite(EmitterState& state, uint32_t components);
uint32_t TypeI32Vector(EmitterState& state, uint32_t components);
uint32_t TypeF32Vector(EmitterState& state, uint32_t components);
uint32_t TypePointer(EmitterState& state, spv::StorageClass storage_class, uint32_t pointee);
uint32_t TypeFunction(EmitterState& state);
uint32_t TypeStorageBufferElement(EmitterState& state, uint32_t bits);
uint32_t TypeStorageBufferPointer(EmitterState& state, uint32_t bits = 32);
uint32_t TypeStorageBufferElementPointer(EmitterState& state, uint32_t bits = 32);
uint32_t TypePhysicalU32Pointer(EmitterState& state);
uint32_t TypePushConstantElementPointer(EmitterState& state);
uint32_t TypeU32ArrayPointer(EmitterState& state, spv::StorageClass storage_class, uint32_t dwords);
uint32_t TypeU32ElementPointer(EmitterState& state, spv::StorageClass storage_class);

// Diagnostics: KYTY_PROBE_RECT is set and KYTY_PROBE_PC names this non-pixel shader, so it
// appends its probed values to the bindless feedback buffer (EmitProbeAppend).
inline bool ProbeTessLevelsWanted() {
	static const bool wanted = [] {
		const char* value = std::getenv("KYTY_PROBE_TESS_LEVELS");
		return value != nullptr && value[0] == '1';
	}();
	return wanted;
}

inline bool ProbeAppendWanted(const EmitterState& state) {
	static const uint64_t hash = [] {
		const char* probe = std::getenv("KYTY_PROBE_PC");
		return probe != nullptr && std::getenv("KYTY_PROBE_RECT") != nullptr
		           ? std::strtoull(probe, nullptr, 16)
		           : 0ull;
	}();
	return hash != 0 && hash == state.program.shader_hash && state.program.stage != ShaderType::Pixel;
}

// A bindless sampled 3D image: its key may name a 2D or 2D-array texture instead.
inline bool BindlessVolumeMayBeArray(const IR::ImageResource& image) {
	return image.bindless && !image.cube && image.resource_class == IR::ImageResourceClass::Sampled &&
	       image.dimension == Decoder::ImageDimension::Dim3D;
}

// v448: a bindless sampled 2D-array image: its key may name a cube T# (BindlessSlotCubeFlag).
inline bool BindlessArrayMayBeCube(const IR::ImageResource& image) {
	return image.bindless && !image.cube && image.resource_class == IR::ImageResourceClass::Sampled &&
	       image.dimension == Decoder::ImageDimension::Dim2DArray;
}

inline const IR::ImageResource& ImageResourceAt(const EmitterState& state, uint32_t index) {
	return index == state.image_override_index ? state.image_override
	                                           : state.program.info.images.at(index);
}

inline void EmitLabel(EmitterState& state, uint32_t label) {
	state.current_label = label;
	state.builder.AddFunction(spv::OpLabel, label);
}

uint32_t TypeId(EmitterState& state, IR::Type type);

// Shared instruction construction; typed aliases add no forwarding functions.
template <spv::Op opcode, IR::Type type, typename... Args>
uint32_t EmitNative(EmitterState& state, Args... args) {
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(opcode, TypeId(state, type), result, args...);
	if constexpr ((std::is_same_v<Args, uint32_t> && ...)) {
		// Same bits (bitcast), sign flip (negate) or one of two flushed values (select): flushed.
		if constexpr ((opcode == spv::OpBitcast || opcode == spv::OpFNegate) && sizeof...(Args) == 1) {
			const uint32_t ids[] = {args...};
			if (state.f32_flushed.contains(ids[0])) {
				state.f32_flushed.insert(result);
			}
		} else if constexpr (opcode == spv::OpSelect && sizeof...(Args) == 3) {
			const uint32_t ids[] = {args...};
			if (state.f32_flushed.contains(ids[1]) && state.f32_flushed.contains(ids[2])) {
				state.f32_flushed.insert(result);
			}
		}
	}
	if constexpr (type == IR::Type::F64 &&
	              (opcode == spv::OpFMul || opcode == spv::OpFDiv || opcode == spv::OpExtInst)) {
		state.builder.AddAnnotation(spv::OpDecorate, result, spv::DecorationNoContraction);
	}
	return result;
}

uint32_t GlslStd450(EmitterState& state);

template <GLSLstd450 opcode, IR::Type type, typename... Args>
uint32_t EmitGlsl(EmitterState& state, Args... args) {
	return EmitNative<spv::OpExtInst, type>(state, GlslStd450(state), opcode, args...);
}

inline uint32_t Unary(EmitterState& state, spv::Op opcode, uint32_t type, uint32_t value) {
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(opcode, type, result, value);
	return result;
}

inline uint32_t Binary(EmitterState& state, spv::Op opcode, uint32_t type, uint32_t lhs,
                       uint32_t rhs) {
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(opcode, type, result, lhs, rhs);
	return result;
}

inline uint32_t Select(EmitterState& state, uint32_t type, uint32_t condition, uint32_t true_value,
                       uint32_t false_value) {
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpSelect, type, result, condition, true_value, false_value);
	return result;
}

struct ValueEmitContext {
	explicit ValueEmitContext(EmitterState& state_): state(state_) {}

	uint32_t              Def(IR::Value value);
	uint32_t              Arg(const IR::Inst& inst, size_t index);
	uint32_t              HalfArg(const IR::Inst& inst, size_t index, uint32_t half);
	uint32_t              Ballot(IR::Value predicate);
	uint32_t              FirstLane(uint32_t ballot);
	uint32_t              Shuffle(const IR::Inst& inst, size_t index, uint32_t lane);
	uint32_t              Result(const IR::Inst& inst);
	uint32_t              Define(const IR::Inst& inst, uint32_t value);
	uint32_t              ResourceIndex(IR::Value value, IR::ValueOpcode opcode);
	const IR::Inst*       ImageAddress(IR::Value value);
	const IR::MemoryInfo& Memory(const IR::Inst& inst) const;
	const IR::ExportInfo& Export(const IR::Inst& inst) const;
	uint32_t              Label(const IR::Block* block) const;
	[[noreturn]] void     Fail(const char* reason) const;
	[[noreturn]] void     Fail(const IR::Inst& inst, const char* reason) const;

	EmitterState&                                                      state;
	std::unordered_map<const IR::Inst*, uint32_t>                      definitions;
	const std::unordered_map<const IR::Inst*, uint32_t>*               dispatcher_spills = nullptr;
	std::unordered_map<const IR::Inst*, std::pair<uint32_t, uint32_t>> dispatcher_block_loads;
	uint32_t                                                           scratch_u32_variable = 0;
	ValueEmitContext*                                                  other_half = nullptr;
	uint32_t                                                           half       = 0;
};

enum class VertexInputScalarKind { Float, Sint, Uint };

constexpr uint32_t NoImageComponent = 0xffffffffu;

struct DppTargetLane {
	uint32_t lane  = 0;
	uint32_t valid = 0;
};

struct ImageSampleLayout {
	uint32_t offset = NoImageComponent;
	uint32_t dref   = NoImageComponent;
	uint32_t bias   = NoImageComponent;
	uint32_t coord  = 0;
	uint32_t lod    = NoImageComponent;
	uint32_t grad_x = NoImageComponent;
	uint32_t grad_y = NoImageComponent;
	uint32_t clamp  = NoImageComponent; // IMAGE_SAMPLE*_CL minimum LOD, the last component
};

struct F32Class {
	uint32_t bits = 0;
	uint32_t nan  = 0;
	uint32_t zero = 0;
};

uint32_t PixelParameterLocation(const EmitterState& state, uint32_t attr);

bool PixelParameterIsFlat(const EmitterState& state, uint32_t attr);

bool PixelParameterIsCustom(const EmitterState& state, uint32_t attr);

VertexInputScalarKind VertexParameterScalarKind(const EmitterState& state, uint32_t location);

uint32_t VertexParameterComponentCount(const InputBinding& input);

uint32_t VertexParameterScalarType(EmitterState& state, VertexInputScalarKind kind);


uint32_t OutputVariableForExport(const EmitterState& state, const IR::ExportInfo& exp);

uint32_t ConstantU32(EmitterState& state, uint32_t value);

uint32_t EmitSubgroupLocalInvocationId(EmitterState& state);

[[noreturn]] void ExitDescriptorBindingFailure(const EmitterState&       state,
                                               IR::DescriptorBindingKind kind, uint32_t resource,
                                               const char* reason);

uint32_t ResourceForDescriptor(const EmitterState& state, IR::DescriptorBindingKind kind,
                               uint32_t resource);

uint32_t DescriptorElementPointer(EmitterState& state, uint32_t result_ptr_type,
                                  uint32_t variable_id, uint32_t array_index,
                                  IR::DescriptorBindingKind kind, uint32_t resource,
                                  const char* variable_name);

uint32_t ImageScalarType(EmitterState& state, Prospero::TextureNumericClass numeric_class);

uint32_t ImageVectorType(EmitterState& state, Prospero::TextureNumericClass numeric_class,
                         uint32_t components);

// A bindless 1D image: the host keeps 1D textures in the 2D bindless array as 2D views of height
// 1, so the shader declares it 2D and samples row 0 (y at the row's centre).
bool     BindlessAs2D(const IR::ImageResource& image);
uint32_t ImageType(EmitterState& state, const IR::ImageResource& image);

uint32_t ImageViewSizeType(EmitterState& state, ImageDimension dimension);

uint32_t ImageDescriptorPointer(EmitterState& state, uint32_t resource, uint32_t mip = 0,
                                uint32_t array_index = 0);

// v429 (ImageResource::dynamic_class): the image's uint binding, the per-draw class bit, and a
// component-wise select of two 4 x u32 results.
uint32_t LoadDynamicClassUintDescriptor(EmitterState& state, uint32_t resource);
uint32_t DynamicClassIsUint(EmitterState& state, uint32_t resource);
// v430 (ImageResource::dynamic_layer): the per-draw bit "the T# is a plain 2D texture".
uint32_t DynamicLayerIs2D(EmitterState& state, uint32_t resource);
// v431 (ImageResource::dynamic_cube): the per-draw bit "the T# is a cube", and a select of two
// values of `type` with `components` components.
uint32_t DynamicCubeIs(EmitterState& state, uint32_t resource);
// v433: the draw's bit for a dynamic_3d image (ImageDim3DDword): its T# is a 2D texture.
uint32_t DynamicImage3DIs2D(EmitterState& state, uint32_t resource);
uint32_t SelectVector(EmitterState& state, uint32_t type, uint32_t components, uint32_t condition,
                      uint32_t if_true, uint32_t if_false);
uint32_t SelectU32x4(EmitterState& state, uint32_t condition, uint32_t if_true, uint32_t if_false);
uint32_t LoadImageDescriptor(EmitterState& state, uint32_t resource, uint32_t mip = 0,
                             uint32_t array_index = 0);

uint32_t LoadSamplerDescriptor(EmitterState& state, uint32_t sampler);

uint32_t MakeSampledImage(EmitterState& state, uint32_t resource, uint32_t sampler_id,
                          uint32_t mip = 0, uint32_t array_index = 0);

void EmitStorageImageWrite(EmitterState& state, uint32_t resource, uint32_t mip_lod, uint32_t coord,
                           uint32_t texel);

spv::ExecutionModel ExecutionModelForStage(ShaderType stage);

uint32_t ConstantU32(EmitterState& state, uint32_t value);

uint32_t ConstantI32(EmitterState& state, int32_t value);

uint32_t ConstantF32(EmitterState& state, uint32_t bits);

uint32_t ConstantF32Value(EmitterState& state, float value);

uint32_t ConstantBool(EmitterState& state, bool value);

uint32_t ConstantU64(EmitterState& state, uint64_t value);

uint32_t ConstantU32CompositeZero(EmitterState& state, uint32_t components);

uint32_t DefineInterfaceVariable(EmitterState& state, uint32_t type, spv::StorageClass storage,
                                 const char* name);
void     DefineModule(EmitterState& state);
// v442 (BindingLayout::rt_fixed): declares the descriptor variables the emitted code named.
void     DefineUsedRtDescriptors(EmitterState& state);
// The set-1 runtime array of a bindless image's type; a callable split's module declares it at its
// first use.
uint32_t BindlessImageVariable(EmitterState& state, const IR::ImageResource& image);
void     DefineTessellationInterfaces(EmitterState& state);
void     DefineTessellationExecutionModes(EmitterState& state);
void     DefineMeshOutputs(EmitterState& state, uint32_t clip_distance_count,
                           uint32_t cull_distance_count);
void     EmitMeshEntryPoint(EmitterState& state);
void     EmitMeshAllocate(ValueEmitContext& ctx, const IR::Inst& inst);
uint32_t MeshOutputPointer(EmitterState& state, IR::StageOutputKind kind, uint32_t index = 0);
uint32_t MeshPrimitivePointer(EmitterState& state);
uint32_t MeshLaneSlot(EmitterState& state);

DppTargetLane EmitDppPermTargetLane(EmitterState& state, uint32_t subid, uint32_t control,
                                    uint32_t lane_bits);

DppTargetLane EmitDppRowShiftTargetLane(EmitterState& state, uint32_t subid, uint32_t amount,
                                        bool left);

DppTargetLane EmitDppRowRotateRightTargetLane(EmitterState& state, uint32_t subid, uint32_t amount);

DppTargetLane EmitDppMirrorTargetLane(EmitterState& state, uint32_t subid, bool half_row);

DppTargetLane EmitDppTargetLane(EmitterState& state, const IR::DppMoveFlags& flags);

uint32_t EmitSubgroupLocalInvocationId(EmitterState& state);

uint32_t InputVariableForKind(const EmitterState& state, IR::StageInputKind kind);

const InputBinding* InputBindingForParameter(const EmitterState& state, uint32_t location);

uint32_t EmitVertexParameterComponentU32(EmitterState& state, const InputBinding& input,
                                         uint32_t component);

uint32_t EmitInputComponentU32(EmitterState& state, IR::StageInputKind kind, uint32_t component);

uint32_t EmitLocalInvocationIndex(EmitterState& state);

uint32_t EmitBallotLaneActiveBool(EmitterState& state, uint32_t ballot, uint32_t lane);

uint32_t EmitSubgroupLaneActiveBool(EmitterState& state, uint32_t lane);

inline constexpr auto EmitAddU32 = EmitNative<spv::OpIAdd, IR::Type::U32, uint32_t, uint32_t>;

uint32_t EmitBinaryU32(EmitterState& state, spv::Op opcode, uint32_t lhs, uint32_t rhs);

uint32_t EmitShaderDataDwordLoad(EmitterState& state, uint32_t dword_index);
// The shader data dword `base` + `index` (a value): only where the data is in the ShaderData
// storage buffer (a callable split).
uint32_t EmitShaderDataDwordLoadAt(EmitterState& state, uint32_t base, uint32_t index);

// v443 (shared callables, IR/RtCallable.h): what a number in a callable's module means when it
// depends on the callable's place in the merged program. The key is the merged index it is about.
enum class RtRecordSlot : uint32_t {
	BufferBinding,  // the index of a memory binding (the buffer array, the offsets and lengths)
	BufferResource, // the index of a buffer resource (its stride word)
	ImageArray,     // the index of an image in its kind's array (key: kind << 16 | index)
	ImageResource,  // the index of an image resource (its bit in the per-draw image flags)
	ImageMapping,   // the first flattened-SRT word of a bindless image (key: image resource)
	SamplerArray,   // the index of a sampler in the sampler array (key: sampler resource)
	SamplerMapping, // the first flattened-SRT word of a bindless sampler (key: sampler resource)
	UserData,       // the shader-data word of a user-data register (key: the register)
};
// A value equal to `value`: the constant, or in a shared callable a load of the shader record's
// word for (kind, key), which the host fills with `value` for this split.
uint32_t RtPlaced(EmitterState& state, RtRecordSlot kind, uint32_t key, uint32_t value);
// Declares the shader record a shared callable's code read (after the code).
void     DefineRtRecord(EmitterState& state);
void     DefineRtLoopCapReport(EmitterState& state);
// KYTY_RT_TRACE_PC=1 in a callable (IR/RtCallable.h): the marks at its start, its end and the end
// of each guest block.
enum class RtTraceMark : uint32_t { Start, End, Block };
uint32_t EmitRtAddressUsable(EmitterState& state, uint32_t address);
void     EmitRtAddressTrapped(EmitterState& state, uint32_t address, uint32_t site, uint32_t guest = 0);
bool     RtTracePc(const EmitterState& state);
void     DefineRtTraceMark(EmitterState& state);
void     EmitRtTraceMark(EmitterState& state, RtTraceMark mark, uint32_t pc = 0);
// The index of memory binding `index` in the buffer arrays, as a value.
uint32_t BufferBindingIndex(EmitterState& state, uint32_t index);

// v440 callable split: a compute workgroup built-in from the ray-tracing launch (spirvEmitterRt.cpp).
uint32_t EmitRtWorkgroupInput(EmitterState& state, IR::StageInputKind kind, uint32_t component);
void     DefineRtInterface(EmitterState& state);
uint32_t EmitDispatchThreadCount(EmitterState& state, uint32_t axis);

// A thread-dimension compute dispatch whose counts the shader reads from GPU memory.
[[nodiscard]] bool DispatchDimensionsIndirect(const EmitterState& state);
// Guest DMA, or DispatchDimensionsIndirect: the module uses physical storage buffer pointers.
[[nodiscard]] bool UsesPhysicalAddresses(const EmitterState& state);

uint32_t StorageBufferPackedStride(const EmitterState& state, const IR::MemoryInfo& mem);
// v424: the buffer's per-draw canonical packed stride (BindingLayout::buffer_stride_count), or 0
// when the layout has none for it; and records x stride in bytes from such a value.
uint32_t StorageBufferStrideData(EmitterState& state, const IR::MemoryInfo& mem);
uint32_t RecordBytes(EmitterState& state, uint32_t records, uint32_t stride_data);

Prospero::BufferFormat StorageBufferFormat(const EmitterState& state, const IR::MemoryInfo& mem);
uint32_t StorageBufferElementBits(const IR::Program& program, const IR::MemoryInfo& mem);

void EmitMemoryOffsets(EmitterState& state);
// The byte offset of memory binding `index`'s guest base in its bound range (preloaded by
// EmitMemoryOffsets).
uint32_t MemoryByteOffset(EmitterState& state, uint32_t index);
void EmitSrtVerify(EmitterState& state);

uint32_t LdsDwordCount(const EmitterState& state);
void EnsureLdsStorage(EmitterState& state);

struct MemoryResourceAccess {
	IR::ResourceKind      kind             = IR::ResourceKind::None;
	uint32_t              object_pointer   = 0;
	uint32_t              length           = 0;
	uint32_t              byte_offset      = 0;
	uint32_t              element_bits     = 32;
	spv::MemoryAccessMask memory_access    = spv::MemoryAccessMaskNone;
	// Write-tracked binding, while a writing instruction is emitted: its guest base (u64 id).
	uint32_t              write_base       = 0;
	// The length is the descriptor range and the device bounds-checks it (GetRobustBufferAccess).
	bool                  device_bounded   = false;
};

// For a device_bounded access: the element index, clamped so that the device's 32-bit byte
// offset cannot wrap back into the range (every clamped index is past the range anyway).
uint32_t DeviceBoundedIndex(EmitterState& state, const MemoryResourceAccess& access, uint32_t index);

uint32_t EmitIndirectResourceIndex(EmitterState& state, uint32_t key, uint32_t mapping_offset,
                                   uint32_t search_iterations, uint32_t default_resource);
MemoryResourceAccess PrepareMemoryResourceAccess(EmitterState& state, const IR::MemoryInfo& mem);

MemoryResourceAccess PrepareStorageBufferResourceAccess(EmitterState&         state,
                                                        const IR::MemoryInfo& mem,
                                                        uint32_t variable, uint32_t pointer_type,
                                                        uint32_t element_bits = 32);

uint32_t EmitMemoryElementInBounds(EmitterState& state, const MemoryResourceAccess& access,
                                   uint32_t index);

uint32_t EmitMemoryElementPointer(EmitterState& state, const MemoryResourceAccess& access,
                                  uint32_t index);

uint32_t EmitStorageBufferElementPointer(EmitterState& state, const MemoryResourceAccess& access,
                                         uint32_t index, uint32_t pointer_type);

uint32_t EmitTBufferBitcastU32ToI32(EmitterState& state, uint32_t value);

inline constexpr auto EmitTBufferSelectF32 =
    EmitNative<spv::OpSelect, IR::Type::F32, uint32_t, uint32_t, uint32_t>;

bool IsSignedFormatComponent(Format::ComponentType type);

uint32_t EmitUFloatToF32Bits(EmitterState& state, uint32_t raw, uint32_t bits);

uint32_t NormalizeFormatComponent(EmitterState& state, const Format::BufferFormatInfo& info,
                                  uint32_t component, uint32_t raw);

spv::Op SpirvAtomicOpcode(IR::ValueOpcode opcode);

uint32_t EmitAtomicOperation(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t pointer,
                             uint32_t scope);

void EmitAtomicMemoryBarrier(EmitterState& state, IR::ResourceKind kind);
// The device-scope fence after a buffer/image atomic whose returned value the guest never reads
// (no GLC), in a program with no S_WAITCNT_VSCNT 0 (StoreCompletion): RDNA2 tracks such an atomic
// only with VSCNT, so without that wait the guest orders it against nothing. The fence is then
// dropped (KYTY_ATOMIC_FENCE=1 keeps it everywhere). LDS/GDS atomics keep theirs.
void EmitAtomicMemoryBarrierIfOrdered(EmitterState& state, const IR::Inst& inst,
                                      IR::ResourceKind kind);

uint32_t EmitFloatAtomicReplacement(EmitterState& state, uint32_t old, uint32_t source,
                                    bool max_value);

uint32_t EmitDsFloatAtomicReplacement(EmitterState& state, uint32_t old, uint32_t source,
                                      bool max_value);

uint32_t EmitDsSwizzleTargetLane(EmitterState& state, uint32_t subid, uint32_t control);

inline constexpr auto EmitSelectValueU32 =
    EmitNative<spv::OpSelect, IR::Type::U32, uint32_t, uint32_t, uint32_t>;

uint32_t EmitAndConstant(EmitterState& state, uint32_t value, uint32_t mask);

uint32_t EmitShiftRightConstant(EmitterState& state, uint32_t value, uint32_t shift);

inline constexpr auto EmitOrU32 = EmitNative<spv::OpBitwiseOr, IR::Type::U32, uint32_t, uint32_t>;

uint32_t EmitCompareU32Constant(EmitterState& state, spv::Op opcode, uint32_t value,
                                uint32_t constant);

uint32_t EmitSubConstantMinusU32(EmitterState& state, uint32_t constant, uint32_t value);

uint32_t EmitF32ToF16RtzBits(EmitterState& state, uint32_t f32);

uint32_t EmitMinMaxU32Value(EmitterState& state, uint32_t lhs, uint32_t rhs, bool max_value);

uint32_t EmitMinMaxI32Value(EmitterState& state, uint32_t lhs, uint32_t rhs, bool max_value);

inline constexpr auto EmitBitcastF32ToU32 = EmitNative<spv::OpBitcast, IR::Type::U32, uint32_t>;

inline constexpr auto EmitBitcastU32ToF32 = EmitNative<spv::OpBitcast, IR::Type::F32, uint32_t>;

inline constexpr auto EmitAndU32 = EmitNative<spv::OpBitwiseAnd, IR::Type::U32, uint32_t, uint32_t>;

inline constexpr auto EmitLogicalAndBool =
    EmitNative<spv::OpLogicalAnd, IR::Type::U1, uint32_t, uint32_t>;

inline constexpr auto EmitLogicalOrBool =
    EmitNative<spv::OpLogicalOr, IR::Type::U1, uint32_t, uint32_t>;

inline constexpr auto EmitLogicalNotBool = EmitNative<spv::OpLogicalNot, IR::Type::U1, uint32_t>;

F32Class EmitClassifyF32Bits(EmitterState& state, uint32_t bits);

F32Class EmitClassifyF32(EmitterState& state, uint32_t value);

uint32_t EmitClassMaskBitMatch(EmitterState& state, uint32_t mask, uint32_t bit,
                               uint32_t class_match);

uint32_t EmitClassMaskF32(EmitterState& state, uint32_t value, uint32_t mask);

uint32_t EmitMinMaxF32Value(EmitterState& state, uint32_t lhs, uint32_t rhs, bool max_value);

// Whether a 32-bit float is a NaN.
uint32_t EmitIsNanF32(EmitterState& state, uint32_t value);

inline constexpr auto EmitTruncF32Value = EmitGlsl<GLSLstd450Trunc, IR::Type::F32, uint32_t>;

uint32_t EmitFlushF32DenormToSignedZero(EmitterState& state, uint32_t value);
// The software flush even under DenormFlushToZero (compare operands, which the mode leaves).
uint32_t EmitFlushF32DenormAlways(EmitterState& state, uint32_t value);
// Whether this shader declares DenormFlushToZero for 32-bit floats (SetDenormFlushToZero32).
bool     HostFlushesF32Denorms(const EmitterState& state);

uint32_t EmitTrigCycleF32(EmitterState& state, uint32_t src, bool preserve_signed_zero);

inline constexpr auto EmitFNegateValue = EmitNative<spv::OpFNegate, IR::Type::F32, uint32_t>;

inline constexpr auto EmitFAbsValue = EmitGlsl<GLSLstd450FAbs, IR::Type::F32, uint32_t>;

uint32_t EmitF16BitsToF32(EmitterState& state, uint32_t bits);

void EmitProgram(EmitterState& state);

void DefineGetBdaPointer(EmitterState& state);
void DefineBvhIntersect(EmitterState& state);
void DefineIndirectFormattedFunction(ValueEmitContext& ctx);
void DefineBoundFormattedFunctions(ValueEmitContext& ctx);
uint32_t GetBdaPointer(EmitterState& state, uint32_t address);
uint32_t ConstantDeviceAddress(EmitterState& state, uint64_t value);
uint32_t DeviceAddressFromWords(EmitterState& state, uint32_t low, uint32_t high);

// These templates accept local lambdas from several emitter translation units.
template <typename Fn>
auto EmitIndexSwitch(EmitterState& state, uint32_t index, uint32_t count,
                        uint32_t result_type, Fn&& emit) {
	constexpr bool has_result = !std::is_void_v<std::invoke_result_t<Fn, uint32_t>>;
	EXIT_IF(count == 0u);
	const auto merge_label = state.builder.AllocateId();
	std::vector<uint32_t> labels(count);
	std::vector<uint32_t> words {spv::OpSwitch, index, merge_label};
	for (uint32_t item = 0; item < count; item++) {
		labels[item] = state.builder.AllocateId();
		words.push_back(item);
		words.push_back(labels[item]);
	}
	if constexpr (has_result) {
		words[2] = labels.front();
	}
	state.builder.AddFunction(spv::OpSelectionMerge, merge_label, spv::SelectionControlMaskNone);
	state.builder.AddFunction(words);
	std::vector<uint32_t> phi;
	if constexpr (has_result) {
		phi = {spv::OpPhi, result_type, state.builder.AllocateId()};
	}
	for (uint32_t item = 0; item < count; item++) {
		EmitLabel(state, labels[item]);
		if constexpr (has_result) {
			phi.push_back(emit(item));
			phi.push_back(state.current_label);
		} else {
			emit(item);
		}
		state.builder.AddFunction(spv::OpBranch, merge_label);
	}
	EmitLabel(state, merge_label);
	if constexpr (has_result) {
		state.builder.AddFunction(phi);
		return phi[2];
	}
}

template <typename Fn>
void EmitIfCondition(EmitterState& state, uint32_t condition, Fn&& fn) {
	const auto then_label  = state.builder.AllocateId();
	const auto merge_label = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpSelectionMerge, merge_label, spv::SelectionControlMaskNone);
	state.builder.AddFunction(spv::OpBranchConditional, condition, then_label, merge_label);
	EmitLabel(state, then_label);
	fn();
	state.builder.AddFunction(spv::OpBranch, merge_label);
	EmitLabel(state, merge_label);
}

template <typename Fn>
uint32_t EmitValueOrDefaultIfCondition(EmitterState& state, uint32_t condition, uint32_t type,
                                       uint32_t default_value, Fn&& fn) {
	const auto then_label  = state.builder.AllocateId();
	const auto header     = state.current_label;
	const auto merge_label = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpSelectionMerge, merge_label, spv::SelectionControlMaskNone);
	state.builder.AddFunction(spv::OpBranchConditional, condition, then_label, merge_label);
	EmitLabel(state, then_label);
	const auto then_value = fn();
	const auto then_exit  = state.current_label;
	state.builder.AddFunction(spv::OpBranch, merge_label);
	EmitLabel(state, merge_label);
	const auto value = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpPhi, type, value, then_value, then_exit, default_value,
	                          header);
	return value;
}

template <typename Fn>
uint32_t EmitValueOrZeroIfCondition(EmitterState& state, uint32_t condition, Fn&& fn) {
	return EmitValueOrDefaultIfCondition(state, condition, TypeU32(state), ConstantU32(state, 0),
	                                     std::forward<Fn>(fn));
}

// The memory scope of LDS accesses: Workgroup, or Device in the ray-tracing stages of a callable
// split (no Workgroup scope there; their LDS is a storage-buffer region, shared within a wave).
inline spv::Scope LdsMemoryScope(const EmitterState& state) {
	return state.program.rt_role != IR::RtRole::None ? spv::ScopeDevice : spv::ScopeWorkgroup;
}

template <typename Fn>
uint32_t AtomicUpdate(EmitterState& state, uint32_t pointer, IR::ResourceKind kind, Fn&& desired) {
	const auto scope     = kind == IR::ResourceKind::Lds ? LdsMemoryScope(state) : spv::ScopeDevice;
	const auto preheader = state.builder.AllocateId();
	const auto header    = state.builder.AllocateId();
	const auto cont      = state.builder.AllocateId();
	const auto merge     = state.builder.AllocateId();
	const auto initial   = state.builder.AllocateId();
	const auto observed  = state.builder.AllocateId();
	const auto exchanged = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpBranch, preheader);
	EmitLabel(state, preheader);
	state.builder.AddFunction(spv::OpAtomicLoad, TypeU32(state), initial, pointer,
	                          ConstantU32(state, scope),
	                          ConstantU32(state, spv::MemorySemanticsMaskNone));
	state.builder.AddFunction(spv::OpBranch, header);
	EmitLabel(state, header);
	state.builder.AddFunction(spv::OpPhi, TypeU32(state), observed, initial, preheader, exchanged,
	                          cont);
	const auto next = desired(observed);
	state.builder.AddFunction(spv::OpAtomicCompareExchange, TypeU32(state), exchanged, pointer,
	                          ConstantU32(state, scope),
	                          ConstantU32(state, spv::MemorySemanticsMaskNone),
	                          ConstantU32(state, spv::MemorySemanticsMaskNone), next, observed);
	const auto success = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpIEqual, TypeBool(state), success, exchanged, observed);
	state.builder.AddFunction(spv::OpLoopMerge, merge, cont, spv::LoopControlMaskNone);
	state.builder.AddFunction(spv::OpBranchConditional, success, merge, cont);
	EmitLabel(state, cont);
	state.builder.AddFunction(spv::OpBranch, header);
	EmitLabel(state, merge);
	EmitAtomicMemoryBarrier(state, kind);
	return observed;
}

// v446o (spirvEmitterFlow.cpp): whether the program may take per-lane EXEC/VCC branches.
bool MayUsePerLaneBranches(EmitterState& state);

} // namespace Libs::Graphics::ShaderRecompiler::Spirv::Emitter

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SPIRVEMITTER_INTERNAL_H_ */
