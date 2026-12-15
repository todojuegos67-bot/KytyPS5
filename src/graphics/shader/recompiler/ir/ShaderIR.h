#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SHADERIR_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SHADERIR_H_

#include "graphics/shader/recompiler/ir/RtCallable.h"
#include "common/common.h"
#include "common/stringUtils.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/shader/recompiler/frontend/cfg/ShaderCFG.h"
#include "graphics/shader/recompiler/frontend/decode/ShaderDecoder.h"
#include "graphics/shader/recompiler/ir/Block.h"
#include "graphics/shader/recompiler/ir/ResourceSnapshot.h"
#include "graphics/shader/recompiler/ir/opcodes/ValueOpcodes.h"
#include "graphics/shader/shader.h"

#include <array>
#include <bit>
#include <deque>
#include <list>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace Libs::Graphics::ShaderRecompiler::IR {

// Emulated 64-bit FLAT apertures. Each contains 4 GiB of byte offsets and is
// outside guest global VA space. Keep queries and FLAT routing consistent: the values are
// upstream's Decoder::SharedApertureHigh / PrivateApertureHigh (ShaderDecoder.h).
// KYTY_G6_VERIFY=1 (diagnosis, 11-11): every G6 scalar table read is done twice, through the table
// and through a host binding of the same buffer resource (which stays bound); the first invocation
// whose two values differ writes a shader trap (hash, pc, byte offset, table value, binding value,
// the V# base the GPU used), and the emulator stops with it. The renderer binds the resource
// normally in this mode (the descriptor the host evaluated).
inline bool G6Verify() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_G6_VERIFY");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}

inline constexpr uint32_t SharedApertureHigh = 0x80000000u;
inline constexpr uint32_t PrivateApertureHigh = 0x70000000u;

enum class ResourceKind {
	None,
	ScalarBuffer,
	ScalarAddress,
	Buffer,
	IndirectBuffer,
	Flat,
	FlatLocal,
	Global,
	Scratch,
	Lds,
	Gds,
	Image,
	Sampler
};

[[nodiscard]] constexpr bool IsAddressResourceKind(ResourceKind kind) {
	return kind == ResourceKind::ScalarAddress || kind == ResourceKind::Flat ||
	       kind == ResourceKind::FlatLocal || kind == ResourceKind::Global ||
	       kind == ResourceKind::Scratch;
}

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct MemoryInfo {
	ResourceKind            kind                     = ResourceKind::None;
	uint32_t                resource                 = 0;
	uint32_t                sampler                  = 0;
	uint32_t                offset                   = 0;
	uint32_t                secondary_offset         = 0;
	uint32_t                dmask                    = 0;
	uint32_t                data_dwords              = 1;
	uint32_t                data_bits                = 32;
	uint32_t                component_index          = 0;
	uint32_t                component_count          = 1;
	uint32_t                data_format              = 0;
	uint32_t                number_format            = 0;
	uint32_t                image_sample_flags       = 0;
	Decoder::ImageDimension image_dimension          = Decoder::ImageDimension::Unknown;
	uint32_t                image_address_components = 0;
	bool                    address_is_full                                       = false;
	bool                    data_signed                                           = false;
	bool                    typed                                                 = false;
	bool                    formatted                                             = false;
	bool                    image_has_mip                                         = false;
	bool                    image_r128                                            = false;
	bool                    idxen                                                 = false;
	bool                    offen                                                 = false;
	bool                    coherent                                              = false;
	bool                    planning_only                                         = false;
	// G6 table read (ResourceKind::IndirectBuffer through the GPU address table): the buffer
	// resource it reads, for KYTY_G6_VERIFY. UINT32_MAX otherwise.
	uint32_t                table_resource                                        = UINT32_MAX;

	[[nodiscard]] bool SupportsIndirectBufferLoad(ValueOpcode opcode) const {
		// Formatted loads of any width decode the descriptor's format in the shader
		// (LoadIndirectFormatted).
		return !typed && data_bits == 32u &&
		       (formatted ? opcode == ValueOpcode::LoadBufferU32 ||
		                        opcode == ValueOpcode::LoadBufferU32x2 ||
		                        opcode == ValueOpcode::LoadBufferU32x3 ||
		                        opcode == ValueOpcode::LoadBufferU32x4
		                  : opcode == ValueOpcode::ReadConstBuffer ||
		                        opcode == ValueOpcode::LoadBufferU32 ||
		                        opcode == ValueOpcode::LoadBufferU32x2 ||
		                        opcode == ValueOpcode::LoadBufferU32x3 ||
		                        opcode == ValueOpcode::LoadBufferU32x4);
	}

	// v439g: an 8- or 16-bit raw load through a GPU-selected descriptor (a ray-tracing shader
	// reading packed vertex data through a V# taken from its geometry records). Only where the
	// descriptor is not a valid runtime value: the host-binding paths keep their rules.
	[[nodiscard]] bool SupportsIndirectSubwordLoad(ValueOpcode opcode) const {
		return !typed && !formatted &&
		       ((data_bits == 8u && opcode == ValueOpcode::LoadBufferU8) ||
		        (data_bits == 16u && opcode == ValueOpcode::LoadBufferU16));
	}

	// v447: a raw DWORD x1/x2/x3/x4 store (or 32-bit integer atomic) through a GPU-selected descriptor (a V# built from a
	// pointer the shader reads from memory: 10 Wolverine compute shaders that write their results
	// through it, given up before). Written through the address table, as the loads read.
	[[nodiscard]] bool SupportsIndirectBufferWrite(ValueOpcode opcode) const {
		// The 32-bit integer atomics too (append counters, flags), on the same DWORD.
		return !typed && !formatted && data_bits == 32u &&
		       (opcode == ValueOpcode::StoreBufferU32 || opcode == ValueOpcode::StoreBufferU32x2 ||
		        opcode == ValueOpcode::StoreBufferU32x3 || opcode == ValueOpcode::StoreBufferU32x4 ||
		        opcode == ValueOpcode::BufferAtomicSwap32 || opcode == ValueOpcode::BufferAtomicCmpSwap32 ||
		        opcode == ValueOpcode::BufferAtomicIAdd32 || opcode == ValueOpcode::BufferAtomicISub32 ||
		        opcode == ValueOpcode::BufferAtomicSMin32 || opcode == ValueOpcode::BufferAtomicUMin32 ||
		        opcode == ValueOpcode::BufferAtomicSMax32 || opcode == ValueOpcode::BufferAtomicUMax32 ||
		        opcode == ValueOpcode::BufferAtomicAnd32 || opcode == ValueOpcode::BufferAtomicOr32 ||
		        opcode == ValueOpcode::BufferAtomicXor32);
	}

	bool operator==(const MemoryInfo& other) const = default;
};

enum class ExportTargetKind { Unknown, Null, Position, Primitive, Parameter, Mrt, MrtZ };

struct ExportInfo {
	ExportTargetKind kind   = ExportTargetKind::Unknown;
	uint32_t         target = 0;
	uint32_t         index  = 0;
	uint32_t         en     = 0;
	bool             done   = false;
	bool             compr  = false;
	bool             vm     = false;

	bool operator==(const ExportInfo& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct BufferResource {
	static constexpr uint32_t NoImageAlias = UINT32_MAX;
	static constexpr uint32_t NoIndirectBuffer = UINT32_MAX;
	static constexpr uint32_t NoGpuRecords     = UINT32_MAX;

	uint32_t               source             = 0;
	uint32_t               first_use_pc       = 0;
	uint32_t               max_byte_extent    = 0;
	uint32_t               packed_stride      = 0;
	Prospero::BufferFormat descriptor_format  = Prospero::BufferFormat::kInvalid;
	uint32_t               descriptor_swizzle = DstSel(4, 5, 6, 7);
	uint32_t               image_alias        = NoImageAlias;
	bool                   read               = false;
	bool                   written            = false;
	bool                   atomic             = false;
	bool                   formatted          = false;
	bool                   scalar             = false;
	// From ResourceSpecialization::Buffer::write_tracked.
	bool                   write_tracked      = false;
	uint32_t               indirect_root              = NoIndirectBuffer;
	uint32_t               indirect_mapping_offset    = 0;
	uint32_t               indirect_search_iterations = 0;
	// Bound with a conservative record count (KYTY_GPU_SIZED_DYNAMIC): the flattened SRT dword that
	// holds the exact count (V# dword 2); the shader bounds its accesses by it.
	uint32_t               gpu_records_flat           = NoGpuRecords;
	// The count is flat[gpu_records_flat] + flat[gpu_records_add_flat] (when set) + gpu_records_add.
	uint32_t               gpu_records_add_flat       = NoGpuRecords;
	uint32_t               gpu_records_add            = 0;
	// KYTY_GPU_SIZED_DYNAMIC, a count no flat slot holds: the shader bounds its accesses by the
	// count its own descriptor carries (the handle's dword 2, computed in the shader).
	bool                   gpu_records_ssa            = false;
	// G6 S1 (KYTY_G6): every use reads through the GPU address table (ResourceKind::IndirectBuffer)
	// with the descriptor words the host also evaluates; the host keeps the buffer present but
	// binds no descriptor for it.
	bool                   table_read                 = false;
	// v432: a read-only formatted buffer whose format and destination selects are per-draw data
	// (DynamicBufferFormat): the specialization keeps them canonical, and the shader decodes
	// the format the draw writes in the high bits of its stride word (BufferFormatData).
	bool                   dynamic_format             = false;
	std::vector<uint32_t>  indirect_resources;

	bool operator==(const BufferResource& other) const = default;
};

enum class ImageMipMode { None, Dynamic };

constexpr uint32_t ShaderImageIdentitySwizzle = 0x00000facu;

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct ImageResource {
	static constexpr uint32_t NoIndirectImage = UINT32_MAX;

	uint32_t                      source            = 0;
	uint32_t                      first_use_pc      = 0;
	ImageResourceClass            resource_class    = ImageResourceClass::None;
	Prospero::TextureNumericClass numeric_class     = Prospero::TextureNumericClass::Unsupported;
	Decoder::ImageDimension       dimension         = Decoder::ImageDimension::Unknown;
	ImageMipMode                  mip_mode          = ImageMipMode::None;
	uint32_t                      mip_count         = 1;
	Prospero::BufferFormat        conversion_format = Prospero::BufferFormat::kInvalid;
	uint32_t                      shader_swizzle    = ShaderImageIdentitySwizzle;
	bool                          read              = false;
	bool                          written           = false;
	bool                          atomic            = false;
	bool                          atomic64          = false;
	bool                          depth_compare     = false;
	bool                          cube              = false;
	bool                          r128              = false;
	uint32_t                      indirect_root     = NoIndirectImage;
	uint32_t                      indirect_mapping_offset   = 0;
	uint32_t                      indirect_search_iterations = 0;
	// Sampled through the bindless image arrays (descriptor set 1) at the slot the translation
	// table gives for the handle's key; the mapping offset locates the heap's region and size.
	bool                          bindless          = false;
	// Read without filtering (texel load or size query; ImageRead, ImageQueryDimensions): an
	// out-of-range array layer is undefined there, so a 2D T# keeps the 2D type (v418 collapse,
	// KYTY_IMAGE_2D_AS_ARRAY).
	bool                          unfiltered        = false;
	// v429 (zero-compile plan step 5): a load-only sampled image whose T# may be float or unsigned
	// integer (DynamicImageClass): it is bound twice, as a float image (its numeric_class) and as a
	// uint image (the uint binding group), the host binds the real view in the group of the T#'s
	// class and a null image in the other, and the shader reads both and selects by the class bit
	// the draw writes (BindingLayout::ImageClassDword).
	bool                          dynamic_class     = false;
	// v430: a load-only slot of an array instruction whose T# may be a 2D texture or a 2D array
	// (DynamicImageLayer): declared as a 2D array (the host binds a 2D T# as its one layer), and
	// the draw's layer bit makes the shader read layer 0 and report no layers for a 2D T#, as the
	// hardware does when it addresses by the T#'s type.
	bool                          dynamic_layer     = false;
	// v431: an array instruction's slot whose T# may be a 2D array or a cube (DynamicImageCube):
	// float coordinates are built both ways (cube faces as layers, CoordF32) and the draw's cube
	// bit picks one; a sample with offsets (ignored on a cube) is emitted both ways and selected.
	bool                          dynamic_cube      = false;
	// v433: a 3D instruction's sampled slot whose T# may be a 3D texture or a 2D one
	// (DynamicImage3D): bound twice, as a 3D image (its dimension) and in the 2D group of its class;
	// the host binds the real view in the group of the T#'s type and a null image in the other, and
	// the shader emits the instruction for both (as the 2D-specialized module would for a 2D T#) and
	// selects by the draw's bit (BindingLayout::ImageDim3DDword: 1 = the T# is 2D).
	bool                          dynamic_3d        = false;
	// v439: the bindless key is the T#'s own guest address, computed by the shader (handle
	// arguments 0-2: address low, high, byte offset); see BindlessAddressBlockBits.
	bool                          bindless_address  = false;
	// v439b: the bindless key is the T#'s eight words (the handle's arguments, as the shader
	// built them); see BindlessValueEntries.
	bool                          bindless_value    = false;
	std::vector<uint32_t>         indirect_resources;

	bool operator==(const ImageResource& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct SamplerResource {
	uint32_t source                = 0;
	uint32_t first_use_pc          = 0;
	// Native filtering/border variants share the original sampler's runtime descriptor.
	uint32_t snapshot_index        = 0;
	bool     force_point_filtering = false;
	bool     depth_compare         = false;
	bool     integer_border        = false;
	bool     gather_lod            = false;
	// Selected per draw by a GPU-computed key from a guest sampler heap: the shader indexes the
	// bindless sampler array with the region base and entry count at bindless_mapping_offset.
	bool     bindless                = false;
	uint32_t bindless_mapping_offset = 0;

	bool operator==(const SamplerResource& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct SampledResourcePair {
	uint32_t image        = 0;
	uint32_t sampler      = 0;
	uint32_t first_use_pc = 0;

	bool operator==(const SampledResourcePair& other) const = default;
};

enum class TessellationAttribute {
	LocalOutput,
	ControlInput,
	ControlOutput,
	EvaluationInput,
	PatchOutput,
	Factor
};

enum class StageInputKind {
	VertexIndex,
	InvocationId,
	PrimitiveId,
	TessCoord,
	InstanceIndex,
	FragCoord,
	FrontFacing,
	PackedAncillary,
	Layer,
	SampleId,
	BaryCoordSmooth,
	BaryCoordSmoothCentroid,
	BaryCoordNoPerspective,
	WorkgroupId,
	NumWorkgroups,
	LocalInvocationId,
	LocalInvocationIndex,
	GlobalInvocationId,
	Parameter,
	DispatchThreadCount,
};

enum class StageOutputKind {
	Position,
	Parameter,
	Mrt,
	Depth,
	SampleMask,
	PointSize,
	ClipDistance,
	CullDistance,
	Layer,
	ViewportIndex
};

struct PositionExportComponent {
	uint32_t clip_distance = UINT32_MAX;
	uint32_t cull_distance = UINT32_MAX;
	bool     point_size     = false;
	bool     layer          = false;
	bool     viewport       = false;
};

inline PositionExportComponent DecodePositionExportComponent(uint32_t control,
	                                                           uint32_t pos_index,
	                                                           uint32_t component) {
	PositionExportComponent result;
	if (pos_index == 0 || component >= 4) {
		return result;
	}

	uint32_t slot   = pos_index - 1;
	uint32_t vector = 3;
	for (uint32_t i = 0; i < 3; i++) {
		if ((control & (1u << (21u + i))) != 0) {
			if (slot == 0) {
				vector = i;
				break;
			}
			slot--;
		}
	}
	if (vector == 3) {
		return result;
	}

	if (vector == 0) {
		result.point_size = component == 0 && (control & (1u << 16u)) != 0;
		result.layer      = component == 2 && (control & (1u << 18u)) != 0;
		result.viewport   = component == 2 && (control & (1u << 19u)) != 0;
		return result;
	}

	const auto scalar = (vector - 1) * 4 + component;
	const auto lower  = (1u << scalar) - 1u;
	const auto clip   = control & 0xffu;
	const auto cull   = (control >> 8u) & 0xffu;
	if ((clip & (1u << scalar)) != 0) {
		result.clip_distance = std::popcount(clip & lower);
	}
	if ((cull & (1u << scalar)) != 0) {
		result.cull_distance = std::popcount(cull & lower);
	}
	return result;
}

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct StageInput {
	StageInputKind kind            = StageInputKind::VertexIndex;
	uint32_t       location        = 0;
	uint32_t       component_count = 1;
	std::string    debug_name;
	bool           per_vertex = false;

	bool operator==(const StageInput& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct StageOutput {
	StageOutputKind kind     = StageOutputKind::Parameter;
	uint32_t        index    = 0;
	uint32_t        location = 0;
	std::string     debug_name;

	bool operator==(const StageOutput& other) const = default;
};

inline constexpr uint32_t FirstImageBinding           = 1u;
inline constexpr uint32_t FirstComparisonImageBinding = 22u;
inline constexpr uint32_t FirstStorageImageBinding    = 29u;
inline constexpr uint32_t ImageBindingCount           = 48u;

enum class DescriptorBindingKind : uint32_t {
	Buffers  = 0u,
	Samplers = FirstImageBinding + ImageBindingCount,
	Gds,
	BdaPagetable,
	FaultBuffer,
	FlattenedSrt,
	ShaderData,
	SharedMemory,
	Count,
};

static_assert(static_cast<uint32_t>(DescriptorBindingKind::Samplers) == 49u);
static_assert(static_cast<uint32_t>(DescriptorBindingKind::Count) == 56u);

struct PushData {
	// v426: 64 dwords (256 bytes, what desktop GPUs report as maxPushConstantsSize; vulkanWindow.cpp
	// checks it). At 32 the per-draw shader data of many stages spilled into the ShaderData storage
	// buffer, which cost fps (v424).
	static constexpr uint32_t DwordCount = 64;
	static constexpr uint32_t MeshDrawDwordCount = 7;
	static constexpr uint32_t NoStart    = UINT32_MAX;
	std::array<uint32_t, DwordCount> dwords {};

	[[nodiscard]] static constexpr bool CanFit(uint32_t start, uint32_t size) {
		return size != 0 && start <= DwordCount && size <= DwordCount - start;
	}
	// v434 (cursor-free modules, Fable): a pixel shader's data is anchored at the top (it ends at
	// the last dword, above the mesh draw words), the stage before it starts at 0 (7 under a mesh
	// shader), so neither module depends on the other's size. A pair whose data overlap takes the
	// other stage's NoPush variant (its data in the ShaderData buffer).
	static constexpr uint32_t TopAnchor = 0x10000u;
	static constexpr uint32_t NoPush    = 0x10001u;
	[[nodiscard]] static constexpr uint32_t StartFor(uint32_t cursor, uint32_t size) {
		if (cursor == NoPush) return NoStart;
		if (cursor == TopAnchor) {
			return size != 0 && size <= DwordCount - MeshDrawDwordCount ? DwordCount - size : NoStart;
		}
		return CanFit(cursor, size) ? cursor : NoStart;
	}
};

static_assert(sizeof(PushData) == 256);
constexpr uint32_t NativePushConstantSize = sizeof(PushData);

[[nodiscard]] constexpr uint32_t NativeBinding(ShaderType stage, DescriptorBindingKind kind) {
	const uint32_t group = stage == ShaderType::Pixel                    ? 1u
	                       : stage == ShaderType::TessellationControl    ? 2u
	                       : stage == ShaderType::TessellationEvaluation ? 3u
	                                                                     : 0u;
	return static_cast<uint32_t>(kind) +
	       group * static_cast<uint32_t>(DescriptorBindingKind::Count);
}

// v442: the descriptor count of a binding kind in a callable split's fixed set layout
// (BindingLayout::rt_fixed, IR/RtCallable.h), for the kind's count in the merged program. The SPIR-V
// arrays have the same lengths.
[[nodiscard]] constexpr uint32_t RtFixedDescriptorCount(DescriptorBindingKind kind, uint32_t count) {
	if (kind == DescriptorBindingKind::Buffers) {
		return RtBufferCapacity;
	}
	const auto value = static_cast<uint32_t>(kind);
	if (kind == DescriptorBindingKind::Samplers ||
	    (value >= FirstImageBinding && value < FirstImageBinding + ImageBindingCount)) {
		return RtArrayCapacity(count);
	}
	return 1u;
}

[[nodiscard]] constexpr ImageResourceClass ImageBindingResourceClass(DescriptorBindingKind kind) {
	const auto value = static_cast<uint32_t>(kind);
	if (value >= FirstImageBinding && value < FirstStorageImageBinding) {
		return ImageResourceClass::Sampled;
	}
	if (value >= FirstStorageImageBinding &&
	    value < static_cast<uint32_t>(DescriptorBindingKind::Samplers)) {
		return ImageResourceClass::Storage;
	}
	return ImageResourceClass::None;
}

[[nodiscard]] constexpr uint32_t ImageBindingIndex(DescriptorBindingKind kind) {
	return static_cast<uint32_t>(kind) - FirstImageBinding;
}

[[nodiscard]] constexpr std::optional<DescriptorBindingKind>
DescriptorBindingForImage(const ImageResource& image) {
	constexpr uint32_t SampledFloatBinding = 1u;
	constexpr uint32_t SampledUintBinding  = 8u;
	constexpr uint32_t SampledSintBinding  = 15u;
	constexpr uint32_t StorageFloatBinding = FirstStorageImageBinding;
	constexpr uint32_t StorageUintBinding  = StorageFloatBinding + 5u;
	constexpr uint32_t AtomicUintBinding   = StorageUintBinding + 5u;

	uint32_t base    = 0;
	bool     sampled = false;
	if (image.resource_class == ImageResourceClass::Sampled) {
		if (image.atomic) {
			return std::nullopt;
		}
		sampled = true;
		switch (image.numeric_class) {
			case Prospero::TextureNumericClass::Float:
				base = image.depth_compare ? FirstComparisonImageBinding : SampledFloatBinding;
				break;
			case Prospero::TextureNumericClass::Uint: base = SampledUintBinding; break;
			case Prospero::TextureNumericClass::Sint: base = SampledSintBinding; break;
			case Prospero::TextureNumericClass::Unsupported: return std::nullopt;
			default: return std::nullopt;
		}
		if (image.depth_compare && image.numeric_class != Prospero::TextureNumericClass::Float) {
			return std::nullopt;
		}
	} else if (image.resource_class == ImageResourceClass::Storage) {
		if (image.atomic) {
			if (image.numeric_class != Prospero::TextureNumericClass::Uint) {
				return std::nullopt;
			}
			base = AtomicUintBinding + (image.atomic64 ? 5u : 0u);
		} else {
			switch (image.numeric_class) {
				case Prospero::TextureNumericClass::Float: base = StorageFloatBinding; break;
				case Prospero::TextureNumericClass::Uint: base = StorageUintBinding; break;
				case Prospero::TextureNumericClass::Sint:
				case Prospero::TextureNumericClass::Unsupported: return std::nullopt;
				default: return std::nullopt;
			}
		}
	} else {
		return std::nullopt;
	}

	uint32_t dimension = 0;
	switch (image.dimension) {
		case Decoder::ImageDimension::Dim1D: break;
		case Decoder::ImageDimension::Dim1DArray: dimension = 1u; break;
		case Decoder::ImageDimension::Dim2D: dimension = 2u; break;
		case Decoder::ImageDimension::Dim2DArray: dimension = 3u; break;
		case Decoder::ImageDimension::Dim2DMsaa:
			if (!sampled) {
				return std::nullopt;
			}
			dimension = 4u;
			break;
		case Decoder::ImageDimension::Dim2DMsaaArray:
			if (!sampled) {
				return std::nullopt;
			}
			dimension = 5u;
			break;
		case Decoder::ImageDimension::Dim3D: dimension = sampled ? 6u : 4u; break;
		case Decoder::ImageDimension::Unknown: return std::nullopt;
		default: return std::nullopt;
	}
	return static_cast<DescriptorBindingKind>(base + dimension);
}

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct DescriptorBinding {
	DescriptorBindingKind kind = DescriptorBindingKind::Buffers;
	std::vector<uint32_t> resources;

	bool operator==(const DescriptorBinding& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
bool ClipSpaceData(); // KYTY_CLIP_SPACE_DATA (default on), BindingLayout::clip_space
bool ExportMappingData(); // KYTY_EXPORT_MAPPING_DATA (default on), BindingLayout::export_mapping
// Experiments (zero-compile plan, cursor-free modules): KYTY_PUSH_DATA=0 puts every stage's
// shader data in the ShaderData buffer; KYTY_SHADER_DATA_UBO=1 makes that buffer a uniform buffer
// (constant cache) instead of a storage buffer.
bool PushDataEnabled();
// KYTY_STAGE_SETS=1 (graphics pipeline library, step A): a pixel shader's own descriptors are in
// set 2 (the stage before it keeps set 0, bindless stays set 1), so each stage's set layout depends
// only on its own module (independent sets).
bool StageDescriptorSets();
inline constexpr uint32_t PixelDescriptorSet = 2;
bool ShaderDataUniform();
bool BufferStrideAsData(); // KYTY_BUFFER_STRIDE_DATA (v428: default on again; =0 off), BindingLayout::buffer_stride_count

struct BindingLayout {
	uint32_t                       push_data_start_dword = PushData::NoStart;
	uint32_t                       dispatch_thread_dword = PushData::NoStart;
	uint32_t                       memory_offset_dword = 0;
	uint32_t                       memory_offset_count = 0;
	// Some memory binding is write-tracked: WriteTrackDword() holds the bitmap's device address
	// (2 dwords), then the guest address of each memory binding's range start (2 dwords each; 0 =
	// not tracked in this draw).
	bool                           write_tracking      = false;
	// KYTY_SRT_VERIFY (ResourceSnapshot.h, SrtVerify): VerifyDword() holds the flattened SRT dword
	// where the pairs start, their count, and the device address of the report buffer (2 dwords).
	bool                           srt_verify          = false;
	// KYTY_LOOP_GUARD_HASHES applies to the program (LoopGuard.h): GuardDword() holds the device
	// address of the guard-trip report (2 dwords); an invocation whose guard exhausts writes the
	// shader hash there once.
	bool                           loop_guard          = false;
	// v422 (zero-compile plan step 1): the screen-space position transform of a clip-disabled
	// draw reads its viewport scale, offset and half extent (x, y each) from ClipSpaceDword()
	// (6 floats the host writes per draw, PreparedBindings::clip_space) instead of constants, so
	// the viewport stays out of the shader key. KYTY_CLIP_SPACE_DATA=0: constants as before.
	bool                           clip_space          = false;
	// v423 (zero-compile plan step 1): the pixel shader's colour export channel mapping per render
	// target (8 x ColorComponentMapping::packed) is read from ExportMappingDword() (2 dwords the
	// host writes per draw, PreparedBindings::export_mapping) instead of being baked in.
	// KYTY_EXPORT_MAPPING_DATA=0: constants as before.
	bool                           export_mapping      = false;
	// v429: some image has dynamic_class: ImageClassDword() holds one bit per image (1: the T# is
	// an unsigned-integer format), written per draw. v430: some image has dynamic_layer:
	// ImageLayerDword() holds one bit per image (1: the T# is a plain 2D texture).
	// v431: some image has dynamic_cube: ImageCubeDword() holds one bit per image (1: the T# is a
	// cube). One byte for the three (layout size).
	uint8_t                        image_flags         = 0;
	static constexpr uint8_t       ImageClassFlags     = 1u;
	static constexpr uint8_t       ImageLayerFlags     = 2u;
	static constexpr uint8_t       ImageCubeFlags      = 4u;
	static constexpr uint8_t       ImageDim3DFlags     = 8u; // v433: ImageDim3DDword()
	// v424 (zero-compile plan step 2a): each buffer's stride and index stride (canonical packed
	// stride, BufferStrideData) are read from BufferStrideDword() + buffer index (written per
	// draw by RebindBuffers) instead of being baked in; the specialization keeps only the static
	// bits (swizzle enable, ADD_TID). KYTY_BUFFER_STRIDE_DATA=0: constants as before.
	uint8_t                        buffer_stride_count = 0; // (8 bits, MaxBuffers 64: keeps the layout's size)
	// v442 (incremental generations, IR/RtCallable.h): the layout of a callable split. A module's
	// SPIR-V must not change when later call targets add resources, so nothing in it may depend on
	// the merged program's counts: every optional part of the shader data is present, the per-buffer
	// parts have RtBufferCapacity entries (the counts above still say how many the host writes),
	// the data is never pushed, and the host's descriptor set has fixed capacities
	// (RtFixedDescriptorCount). KYTY_RT_FIXED_LAYOUT=0: the layout of the merged counts, as before.
	bool                           rt_fixed            = false;
	// v443 (shared callables, IR/RtCallable.h): the user data has RtUserDataDwords, and a callable
	// module reads its place-dependent numbers from its shader record. rt_image_kinds: bit i set
	// when the fixed set layout has image binding FirstImageBinding + i (this program's kinds and
	// those any callable split had before it, RtImageKinds).
	bool                           rt_shared           = false;
	uint64_t                       rt_image_kinds      = 0;
	std::vector<uint32_t>          user_data_registers;
	std::vector<DescriptorBinding> descriptors;

	[[nodiscard]] uint32_t BufferSlots() const { return rt_fixed ? RtBufferCapacity : memory_offset_count; }
	// The shader data starts with the user data registers.
	[[nodiscard]] uint32_t UserDataDwords() const {
		return rt_shared ? RtUserDataDwords : static_cast<uint32_t>(user_data_registers.size());
	}
	[[nodiscard]] uint32_t BufferLengthDword() const {
		return memory_offset_dword + (BufferSlots() + 3u) / 4u;
	}
	[[nodiscard]] uint32_t WriteTrackDword() const {
		return BufferLengthDword() + BufferSlots();
	}
	[[nodiscard]] uint32_t VerifyDword() const {
		return WriteTrackDword() + (write_tracking || rt_fixed ? 2u + 2u * BufferSlots() : 0u);
	}
	[[nodiscard]] uint32_t GuardDword() const {
		return VerifyDword() + (srt_verify || rt_fixed ? 4u : 0u);
	}
	[[nodiscard]] uint32_t ClipSpaceDword() const {
		return GuardDword() + (loop_guard || rt_fixed ? 2u : 0u);
	}
	[[nodiscard]] uint32_t ExportMappingDword() const {
		return ClipSpaceDword() + (clip_space ? 6u : 0u);
	}
	[[nodiscard]] uint32_t BufferStrideDword() const {
		return ExportMappingDword() + (export_mapping ? 2u : 0u);
	}
	[[nodiscard]] uint32_t ImageClassDword() const {
		return BufferStrideDword() + (rt_fixed ? RtBufferCapacity : buffer_stride_count);
	}
	[[nodiscard]] uint32_t ImageLayerDword() const {
		return ImageClassDword() + ((image_flags & ImageClassFlags) != 0 || rt_fixed ? 1u : 0u);
	}
	[[nodiscard]] uint32_t ImageCubeDword() const {
		return ImageLayerDword() + ((image_flags & ImageLayerFlags) != 0 || rt_fixed ? 1u : 0u);
	}
	[[nodiscard]] uint32_t ImageDim3DDword() const {
		return ImageCubeDword() + ((image_flags & ImageCubeFlags) != 0 || rt_fixed ? 1u : 0u);
	}
	[[nodiscard]] uint32_t ShaderDataDwords() const {
		return ImageDim3DDword() + ((image_flags & ImageDim3DFlags) != 0 || rt_fixed ? 1u : 0u);
	}
	[[nodiscard]] bool UsesPushData() const {
		return push_data_start_dword != PushData::NoStart;
	}
	void AdvancePushData(uint32_t& cursor) const {
		if (UsesPushData()) {
			cursor = push_data_start_dword + ShaderDataDwords();
		}
	}

	bool operator==(const BindingLayout& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct ShaderInfo {
	static constexpr uint32_t MaxBuffers      = 64;
	static constexpr uint32_t MaxImages       = 64;
	static constexpr uint32_t MaxSamplers     = 32;
	static constexpr uint32_t MaxSampledPairs = 64;
	static_assert(RtBufferCapacity == MaxBuffers);

	std::vector<BufferResource>      buffers;
	std::vector<ImageResource>       images;
	std::vector<SamplerResource>     samplers;
	std::vector<SampledResourcePair> sampled_pairs;
	std::vector<StageInput>          inputs;
	std::vector<StageOutput>         outputs;
	std::array<uint8_t, 32>          vertex_fetch_components {};
	int32_t                          vertex_offset_sgpr = -1;
	int32_t                          instance_offset_sgpr = -1;
	bool                             has_bitwise_xor    = false;
	bool                             uses_dma           = false;
	// v446h: ShaderComputeInputInfo::translation_variant of the translation (in memory only: such
	// programs never reach the shader disk cache, so the disk Visit leaves it out).
	uint8_t                          translation_variant = 0;
	// v446j: this program's formatted buffers keep their format in the program instead of reading
	// it per dispatch (DynamicBufferFormat off): compute programs, KYTY_COMPUTE_STATIC_FORMATS
	// (default on). On disk with the program.
	uint8_t                          static_buffer_formats = 0;

	bool operator==(const ShaderInfo& other) const = default;
};

struct BlockInfo {
	uint32_t        id       = 0;
	uint32_t        start_pc = 0;
	uint32_t        end_pc   = 0;
	CFG::Terminator terminator;
	Value           condition;
	Value           indirect_target;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct DescriptorSource {
	struct IndirectDescriptor {
		uint32_t material_source = UINT32_MAX;
		uint32_t table_source    = 0;
		uint32_t selector_stride = 0;
		uint32_t selector_offset = 0;
		uint32_t table_offset    = 0;
		uint32_t table_stride    = 0;
		uint32_t workgroup_axis  = UINT32_MAX;
		uint32_t selector_shift  = 0;
		// The key is (material word >> key_shift) & key_mask; identity unless the shader packs
		// two keys into one word.
		uint32_t key_shift = 0;
		uint32_t key_mask  = UINT32_MAX;
		// No enumeration: the shader looks the key up in the bindless translation table.
		bool     bindless  = false;
		// Bindless through the storage array (BindlessStorage2D): the stores to a GPU-selected
		// image, and the loads of the same descriptor in a pixel-ordered (POPS) section.
		bool     storage   = false;
		// v439: looked up by the T#'s guest address (ImageResource::bindless_address); no table.
		bool     address   = false;
		// v439b: looked up by the T#'s eight words (ImageResource::bindless_value); no table.
		bool     value     = false;
		Value    key_count;
		Value                 selector_first;
		Value    selector_mask;
		std::vector<uint32_t> sources;

		bool operator==(const IndirectDescriptor& other) const = default;
	};

	// A sampler read from a sampler heap at a GPU-computed key: dwords 0-2 are the heap's V#
	// (dword 3 is left 0), the S# records start table_offset bytes into it.
	struct BindlessSampler {
		uint32_t table_offset = 0;

		bool operator==(const BindlessSampler& other) const = default;
	};

	std::array<Value, 8>         dwords {};
	uint32_t                     dword_count = 0;
	std::optional<IndirectDescriptor> indirect_descriptor;
	std::optional<BindlessSampler>    bindless_sampler;

	bool operator==(const DescriptorSource& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct SrtRead {
	Value    value;
	uint32_t flat_offset = 0;

	bool operator==(const SrtRead& other) const = default;
};

// A store or atomic on a written buffer whose address operands the host can bound: immediates,
// values it evaluates, compute invocation IDs, and a few integer operations on them.
// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct BufferWrite {
	uint32_t buffer    = 0;
	uint32_t immediate = 0;
	Value    index;
	Value    offset;
	Value    soffset;
	// The store's lane predicate: a select on it takes the stored lanes' operand.
	Value    predicate;

	bool operator==(const BufferWrite& other) const = default;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct ResourceBlock {
	// Conditional successors are ordered true, false; an empty condition follows every edge.
	Value                 condition;
	std::vector<uint32_t> successors;
	std::vector<uint32_t> sources;
	std::vector<uint32_t> srt_reads;
};

// Stable shader metadata consumed by the renderer after native IR has been discarded.
// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct CompiledShaderInfo {
	ShaderType                    stage               = ShaderType::Unknown;
	uint64_t                      shader_hash         = 0;
	uint32_t                      wave_size           = 64;
	uint32_t                      user_data_base      = 0;
	uint32_t                      user_data_count     = 64;
	uint32_t                      scratch_dwords      = 0;
	uint32_t                      param_export_mask   = 0;
	bool                          has_address_writes  = false;
	ShaderInfo                    info;
	BindingLayout                 bindings;
};

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct UniformFillPlan {
	UniformFill          fill;
	std::array<Value, 4> values;
};

// Resource analysis retained by the shader cache. It owns immutable descriptor/SRT,
// condition and fill values without translated blocks, plus reusable evaluation scratch.
class SrtNativeCode;
struct SrtTrace;

// Serialized by the shader disk cache (shaderDiskCache.cpp, Visit): a new field goes there too.
struct ResourcePlan {
	struct EvaluationContext {
		struct Entry {
			uint64_t value      = 0;
			uint64_t generation = 0;
		};

		std::vector<Entry> values;
		uint64_t           generation = 0;
	};

	ResourcePlan() = default;
	~ResourcePlan();

	ResourcePlan(const ResourcePlan&)            = delete;
	ResourcePlan& operator=(const ResourcePlan&) = delete;
	ResourcePlan(ResourcePlan&&) noexcept         = default;
	ResourcePlan& operator=(ResourcePlan&& other) noexcept;

	ShaderType                    stage           = ShaderType::Unknown;
	uint64_t                      shader_hash     = 0;
	uint32_t                      user_data_base  = 0;
	uint32_t                      user_data_count = 64;
	std::list<Inst>                     value_storage;
	std::vector<MemoryInfo>             memory_info;
	std::vector<DescriptorSource>       descriptor_sources;
	std::vector<ResourceBlock>          control_flow;
	std::vector<SrtRead>                srt_reads;
	// Per buffer of info.buffers: every store to it is in buffer_writes (bounded write extent).
	std::vector<uint8_t>                buffer_writes_bounded;
	std::vector<BufferWrite>            buffer_writes;
	std::vector<uint8_t>                clean_flat_slots;
	// Flat slots only the shader uses (GpuFillSlots): a raw read whose address comes from user data
	// and immediates alone, which no host-evaluated value refers to.
	std::vector<uint8_t>                gpu_fill_slots;
	bool                                requires_specialization_memory = false;
	bool                                capture_specialization_reads = false;
	// The device supports bindless images: an indirect image the enumeration cannot cover
	// becomes a bindless one instead of failing tracking.
	bool                                bindless_images = false;
	bool                                srt_plan_complete          = false;
	bool                                resource_tracking_complete = false;
	ShaderInfo                          info;
	UniformFillPlan                     uniform_fill;
	// GPU-thread scratch for nested clean/EXEC memos, activity and material keys.
	mutable std::deque<EvaluationContext> evaluation_contexts;
	mutable uint32_t                       evaluation_value_count = 0;
	mutable uint32_t                       evaluation_depth       = 0;
	mutable std::vector<uint8_t>            active_sources;
	// active_sources before the walk (sources no block guards), built once per plan.
	mutable std::vector<uint8_t>            active_initial;
	mutable std::vector<uint8_t>            visited_blocks;
	mutable std::vector<uint32_t>           pending_blocks;
	mutable std::vector<uint32_t>           material_keys;
	// The plan compiled into x86-64 code (SrtNative.h) once it is refreshed often enough.
	// SrtWalker::RefreshFlatBuffer's last walk: the visited blocks that have a condition, with
	// its outcome (0 false, 1 true, 2 not known), the reads it evaluated (each once, in order),
	// the active sources it left and the reader setup it ran with. A walk whose conditions give
	// the same outcomes visits the same blocks.
	mutable std::vector<std::pair<uint32_t, uint8_t>> active_walk;
	mutable std::vector<uint8_t>                      active_walk_result;
	mutable std::vector<uint32_t>                     walk_slots;
	mutable std::vector<uint32_t>                     walk_slot_stamps;
	mutable uint32_t                                  walk_generation   = 0;
	mutable uint8_t                                   walk_key          = 0;
	mutable bool                                      active_walk_valid = false;
	mutable std::shared_ptr<const SrtNativeCode> native_code;
	mutable uint32_t                             native_uses      = 0;
	mutable bool                                 native_attempted = false;
	// The replay trace of the last refresh (SrtWalker.h, SrtTraceSession), and how recording went.
	mutable std::shared_ptr<SrtTrace> srt_trace;
	mutable uint32_t                  srt_trace_uses    = 0;
	mutable uint32_t                  srt_trace_misses  = 0;
	mutable uint32_t                  srt_trace_backoff = 0;
};

struct Program: ResourcePlan {
	Program() = default;
	~Program();

	Program(const Program&)            = delete;
	Program& operator=(const Program&) = delete;
	Program(Program&&) noexcept         = default;
	Program& operator=(Program&& other) noexcept;
	CompiledShaderInfo TakeCompiledInfo() &&;

	std::vector<std::unique_ptr<Block>> block_storage;
	BlockList                           blocks;
	uint32_t                      wave_size      = 64;
	uint32_t                      scratch_dwords = 0;
	bool                          dispatcher_fallback = false;
	// v440 callable split (IR/RtCallable.h): the ray-generation or callable half, and the payload
	// size in 32-bit slots.
	RtRole                        rt_role          = RtRole::None;
	uint32_t                      rt_payload_words = 0;
	uint64_t                      rt_code_address  = 0; // callable: its guest code address (S_GETPC base)
	uint32_t                      rt_code_hash     = 0; // callable: RtCodeHash of its code (v443e)
	// A merged callable split (MergeRtCallables): the modules, ray generation first. Empty otherwise.
	std::vector<RtModule>         rt_modules;
	// While one module of a merged split is emitted (program.blocks its range): every module's
	// blocks, which the binding layout was made from (CollectMemoryResources, UsesFlattenedSrt).
	const BlockList*              layout_blocks    = nullptr;
	CFG::FailureKind              cfg_failure_kind    = CFG::FailureKind::None;
	std::string                   fallback_reason;
	std::vector<BlockInfo>        block_info;
	struct ScalarWrite { uint32_t pc; ScalarReg reg; };
	std::vector<ScalarWrite>      scalar_writes;
	// Typed memory and export instructions reference shader-local metadata by dense index.
	// Decoder-only details (such as NSA register numbers) have already become IR operands.
	std::vector<ExportInfo>       export_info;
	bool                          has_address_writes = false;
	// The shader reads POPS_EXITING_WAVE_ID: a primitive-ordered pixel shader (POPS), whose
	// overlapping pixels must run in primitive order (the emitter adds a fragment interlock).
	bool                          uses_pops          = false;
	// v446a: an EXEC write that can turn on lanes the current EXEC lacks inside a region
	// (S_ORN2_SAVEEXEC, S_ORN2/S_NOT/S_WQM into EXEC, a nonzero constant into EXEC). With it, or a
	// cross-lane read, a wave32 shader keeps wave-uniform EXEC branches (spirvEmitterFlow.cpp).
	bool                          exec_widens_lanes  = false;
	bool                          shader_info_complete = false;
	BindingLayout                 bindings;
	bool                          binding_layout_complete = false;

};

std::string ProgramToString(const Program& program);
bool        HasShaderMemoryWrites(const Program& program);

void  ValidateProgram(const Program& program, bool require_ssa);
// Whether the translation path validates the IR (debug builds, or KYTY_VALIDATE_IR=1).
bool  IrValidationEnabled();
void  ResolveControlFlowIdentities(Program& program);
bool  EquivalentValue(const ResourcePlan& program, Value left, Value right);
Value ResolveInvariantPhi(const ResourcePlan& program, Value value);
Value ResolveActiveU32(Value value, Value active);

} // namespace Libs::Graphics::ShaderRecompiler::IR

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_SHADERIR_H_ */
