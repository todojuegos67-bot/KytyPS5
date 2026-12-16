#include "graphics/guest_gpu/mt/prohibidoGrabar.h" // (mt PROHIBIDO GRABAR)
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/host_gpu/renderer/pipeline/decodificaBufer.h" // (mt paso 5b.2b)
#include "graphics/host_gpu/renderer/pipeline/descriptorsMt.h"
#include "graphics/guest_gpu/mt/bindingsT.h" // [MT-BINDT]
#include "graphics/guest_gpu/mt/mtTrad.h" // [MT-BINDT]
#include "local/cache-mt.h" // (desc-mt: KYTY_CACHE_MT)
#include "graphics/guest_gpu/mt/mtCoste.h" // (int-weave-c: [mt-coste]) // [MT-EJECUTA]
#include "local/malla-nativa.h" // [MT-BINDT]
#include "local/frame-nativo2.h" // [MT-BINDT]
#include "slow-log.h"
#include "local/niebla2.h" // (KYTY_NIEBLA_FIX2: [niebla2], solo mide)
#include "local/niebla-fix.h" // (KYTY_NIEBLA_FIX: sin AF forzado en volumenes / imagenes de la GPU)
#include "local/bda-repite.h" // (bda-repite, KYTY_TECHO: solo mide)
#include "local/ds-nativo-sombras.h" // (F5 pase 2, =2: quien lee la imagen de profundidad de las cascadas)

#include "common/assert.h"
#include "common/common.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/tile.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/hostMemory.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/image/textureCommon.h"
#include "graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "graphics/shader/recompiler/ir/passes/ResourceMaterialization.h"
#include "graphics/shader/shader.h"
#include "kernel/memory.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#include "tex-anticipada.h" // (etapa1) KYTY_TEX_ANTICIPADA
#include "tex-directa.h" // (etapa 2.1) KYTY_TEX_DIRECTA
#include "tex-nativa.h" // (N1) KYTY_TEX_NATIVA
#include "tex-huecos.h" // (TEX-HUECOS)
#include "local/port-live.h" // (menu-nativo-ui) Texturas live from the game's Options
#include "local/subida-carga.h" // (subida-carga, KYTY_SUBIDA_CARGA)
#include "speculation-state.h"  // (subida-carga: Spec::Current)
#include "graphics/host_gpu/renderer/commandScheduler.h" // (subida-carga: ThreadRecorder)
#include <unordered_map>
#endif

#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <mutex> // [MT-BINDT]
#include <fmt/format.h>
#include <limits>
#include <span>
#include <vector>

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

extern "C" {
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_binding_scratch_mode {0};
}

namespace Libs::Graphics {

namespace {

using BindingKind = ShaderRecompiler::IR::DescriptorBindingKind;

} // namespace

vk::DescriptorType NativeDescriptorType(BindingKind kind) {
	const auto image_class = ShaderRecompiler::IR::ImageBindingResourceClass(kind);
	if (image_class == ShaderRecompiler::IR::ImageResourceClass::Sampled) {
		return vk::DescriptorType::eSampledImage;
	}
	if (image_class == ShaderRecompiler::IR::ImageResourceClass::Storage) {
		return vk::DescriptorType::eStorageImage;
	}
	switch (kind) {
		case BindingKind::Samplers: return vk::DescriptorType::eSampler;
		case BindingKind::Buffers:
		case BindingKind::Gds:
		case BindingKind::BdaPagetable:
		case BindingKind::FaultBuffer:
		case BindingKind::FlattenedSrt:
		case BindingKind::ShaderData:
		case BindingKind::LodStats: return vk::DescriptorType::eStorageBuffer;
		case BindingKind::Count: EXIT("invalid native descriptor binding kind");
	}
	EXIT("invalid native descriptor binding kind");
}

uint32_t NativeDescriptorCount(const ShaderRecompiler::IR::DescriptorBinding& binding) {
	return binding.resources.empty() ? 1u : static_cast<uint32_t>(binding.resources.size());
}

vk::DescriptorImageInfo MakeImageInfo(const TextureBinding& texture, uint32_t element) {
	vk::ImageView view = nullptr;
	if (texture.mip_views.empty()) {
		if (element == 0u) {
			view = texture.image_view;
		}
	} else if (element < texture.mip_views.size()) {
		view = texture.mip_views[element];
	}
	EXIT_IF(!texture.image_id || view == nullptr || texture.layout == vk::ImageLayout::eUndefined);
	return {nullptr, view, texture.layout};
}

static const char* ShaderStageResourceName(ShaderType stage) {
	switch (stage) {
		case ShaderType::Vertex: return "Vertex";
		case ShaderType::Mesh: return "Mesh";
		case ShaderType::Pixel: return "Pixel";
		case ShaderType::Compute: return "Compute";
		default: return "Unknown";
	}
}

static vk::ShaderStageFlags NativeShaderStage(ShaderType stage) {
	switch (stage) {
		case ShaderType::Vertex: return vk::ShaderStageFlagBits::eVertex;
		case ShaderType::Mesh: return vk::ShaderStageFlagBits::eMeshEXT;
		case ShaderType::Pixel: return vk::ShaderStageFlagBits::eFragment;
		case ShaderType::Compute: return vk::ShaderStageFlagBits::eCompute;
		default: EXIT("unknown native shader stage\n");
	}
}

static Prospero::ImageType TextureType(const ShaderTextureResource& descriptor) {
	const auto type = descriptor.Type();
	return type == Prospero::ImageType::kCube ? Prospero::ImageType::kColor2DArray : type;
}

static Prospero::ImageType TextureBaseType(Prospero::ImageType type) {
	switch (type) {
		case Prospero::ImageType::kColor1DArray: return Prospero::ImageType::kColor1D;
		case Prospero::ImageType::kColor2DArray:
		case Prospero::ImageType::kColor2DMsaa:
		case Prospero::ImageType::kColor2DMsaaArray: return Prospero::ImageType::kColor2D;
		default: return type;
	}
}

static bool IsMultisampledTexture(Prospero::ImageType type) {
	return type == Prospero::ImageType::kColor2DMsaa ||
	       type == Prospero::ImageType::kColor2DMsaaArray;
}

static vk::DescriptorBufferInfo
NativeStorageBuffer(RenderContext& context, const PreparedBindings::BufferSource& source,
                    const ShaderRecompiler::IR::BufferResource& resource, ShaderType stage,
                    uint32_t slot, uint32_t& buffer_offset) {
	buffer_offset = 0;

	const auto& [address, size, id] = source;
	if (address == 0 || size == 0) {
		return {context.GetBufferCache().GetBuffer(NULL_BUFFER_ID).Handle(), 0, 16};
	}
	const auto& graphics  = context.GetGraphics();
	const auto  alignment = graphics.StorageMinAlignment();
	if (size > graphics.GetPhysicalDeviceProperties().limits.maxStorageBufferRange) {
		EXIT("storage buffer range is unsupported\n");
	}
	auto [buffer, offset] = context.GetBufferCache().ObtainBuffer(address, size, resource.written,
	                                                              resource.formatted, id);
	if (buffer == nullptr && ::Libs::Graphics::Mt::Prohibido::Activo()) return {}; // (mt §24, pg5: ObtainBuffer pidio grabar; sin efectos)
	const auto aligned_offset = offset - offset % alignment;
	const auto adjustment     = offset - aligned_offset;
	const auto max_range      = graphics.GetPhysicalDeviceProperties().limits.maxStorageBufferRange;
	if ((resource.atomic && adjustment % sizeof(uint32_t) != 0) ||
	    adjustment >= 256 || size > max_range - adjustment) {
		EXIT("storage buffer offset adjustment is unsupported: stage=%s slot=%u "
		     "guest=0x%016" PRIx64 " size=0x%" PRIx64 " offset=0x%" PRIx64
		     " alignment=0x%" PRIx64 " adjustment=0x%" PRIx64 " max=0x%" PRIx64 "\n",
		     ShaderStageResourceName(stage), slot, address, size, offset,
		     static_cast<uint64_t>(alignment), adjustment, static_cast<uint64_t>(max_range));
	}
	buffer_offset = static_cast<uint32_t>(adjustment);
	const vk::DescriptorBufferInfo result {buffer->Handle(), aligned_offset, size + adjustment};
	if (resource.formatted && resource.written) {
		context.GetTextureCache().InvalidateMemoryFromGPU(address, size, "storage-buffer");
	}
	const char* access = "Read";
	if (resource.written && resource.read) {
		access = "ReadWrite";
	} else if (resource.written) {
		access = "Write";
	}
	SetVulkanObjectNameF(
	    graphics.device, result.buffer,
	    "Kyty.{}.StorageBuffer[slot={} guest=0x{:016x} size=0x{:x} access={} formatted={}]",
	    ShaderStageResourceName(stage), slot, address, size, access, resource.formatted);
	return result;
}

// (desc-mt) NativeStorageBuffer de un V# de solo lectura, sin crear ni sincronizar (ver ResolveStorageBufferMt).
static bool NativeStorageBufferMt(RenderContext& context, const PreparedBindings::BufferSource& source,
                                  const ShaderRecompiler::IR::BufferResource& resource,
                                  vk::DescriptorBufferInfo& out, uint32_t& buffer_offset) {
	buffer_offset = 0;
	if (resource.written || resource.atomic) return false;
	const auto& [address, size, id] = source;
	auto& cache = context.GetBufferCache();
	if (address == 0 || size == 0) {
		out = {cache.GetBuffer(NULL_BUFFER_ID).Handle(), 0, 16};
		return out.buffer != nullptr;
	}
	const auto& graphics  = context.GetGraphics();
	const auto  alignment = graphics.StorageMinAlignment();
	const auto  max_range = graphics.GetPhysicalDeviceProperties().limits.maxStorageBufferRange;
	vk::Buffer  handle;
	uint64_t    offset = 0;
	if (size > max_range || !cache.FindStorageBufferMt(address, size, handle, offset)) return false;
	const auto aligned_offset = offset - offset % alignment;
	const auto adjustment     = offset - aligned_offset;
	if (adjustment >= 256 || size > max_range - adjustment) return false;
	buffer_offset = static_cast<uint32_t>(adjustment);
	out           = {handle, aligned_offset, size + adjustment};
	return true;
}

bool RenderExecutor::ResolveStorageBufferMt(const PreparedBindings::BufferSource&       source,
                                            const ShaderRecompiler::IR::BufferResource& resource,
                                            vk::DescriptorBufferInfo& out, uint32_t& buffer_offset) const {
	if (CacheMt::Mode() == 0) return false;
	return NativeStorageBufferMt(m_context, source, resource, out, buffer_offset);
}

static bool IsSupportedSampledColorResource(const ShaderRecompiler::IR::ImageResource& resource) {
	bool supported_dimension = false;
	switch (resource.dimension) {
		case ShaderRecompiler::Decoder::ImageDimension::Dim1D:
		case ShaderRecompiler::Decoder::ImageDimension::Dim1DArray:
		case ShaderRecompiler::Decoder::ImageDimension::Dim2D:
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DArray:
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DMsaa:
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DMsaaArray:
			supported_dimension = true;
			break;
		default: break;
	}
	return resource.resource_class == ShaderRecompiler::IR::ImageResourceClass::Sampled &&
	       resource.numeric_class != Prospero::TextureNumericClass::Unsupported &&
	       supported_dimension && resource.mip_mode == ShaderRecompiler::IR::ImageMipMode::None &&
	       resource.read && !resource.written && !resource.atomic && !resource.depth_compare;
}

bool IsSupportedSampledVideoOutView(const ShaderRecompiler::IR::ImageResource& resource,
                                    const ShaderTextureResource& descriptor, const Image& image) {
	return image.usage.video_out && image.info.resources.layers == 1 &&
	       IsSupportedSampledColorResource(resource) &&
	       resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim2D &&
	       descriptor.Type() == Prospero::ImageType::kColor2D && descriptor.Depth() == 0 &&
	       descriptor.BaseArray5() == 0;
}

bool IsSupportedDepthTextureEncoding(const ShaderTextureResource& descriptor, bool r128) {
	constexpr uint32_t field1_reserved_mask = 0x200fff00u;
	constexpr uint32_t field2_reserved_mask = 0xf0003000u;
	const uint32_t     field3_expected = descriptor.DstSelXYZW() |
	                                     (static_cast<uint32_t>(descriptor.BaseLevel()) << 12u) |
	                                     (static_cast<uint32_t>(descriptor.LastLevel()) << 16u) |
	                                     (static_cast<uint32_t>(descriptor.TileMode()) << 20u) |
	                                     (static_cast<uint32_t>(descriptor.Type()) << 28u);
	const uint32_t     field4_expected = descriptor.Depth() | (descriptor.BaseArray5() << 16u);
	const uint32_t     field5_expected = (static_cast<uint32_t>(descriptor.PerfMod5()) << 20u) |
	                                     (static_cast<uint32_t>(descriptor.MaxMip()) << 4u);
	const bool         common          = (descriptor.fields[1] & field1_reserved_mask) == 0 &&
	                                     (descriptor.fields[2] & field2_reserved_mask) == 0 &&
	                                     descriptor.fields[3] == field3_expected;
	if (r128) {
		return common && descriptor.fields[4] == 0 && descriptor.fields[5] == 0 &&
		       descriptor.fields[6] == 0 && descriptor.fields[7] == 0;
	}
	const bool full = common && descriptor.fields[4] == field4_expected &&
	                  descriptor.fields[5] == field5_expected;
	if (!full || (descriptor.fields[6] == 0 && descriptor.fields[7] != 0) ||
	    (descriptor.MsaaDepth() && !IsMultisampledTexture(descriptor.Type()))) {
		return false;
	}
	if (descriptor.fields[6] == 0) {
		return true;
	}
	constexpr uint32_t htile_control = 0x00280000u;
	const uint32_t expected_control  = htile_control | (descriptor.MsaaDepth() ? (1u << 10u) : 0u);
	const auto     metadata_addr     = descriptor.MetaAddr() << 8u;
	return (descriptor.fields[6] & 0x00ffffffu) == expected_control && metadata_addr != 0 &&
	       metadata_addr < TRACKER_ADDRESS_SIZE && (metadata_addr & 0x7fffu) == 0 &&
	       descriptor.TileMode() == Prospero::TileMode::kDepth;
}

// The report of a depth image sampled in a way these paths do not support; empty when supported.
static std::string UnsupportedSampledDepthBinding(const ShaderRecompiler::IR::ImageResource& resource,
                                                  const ShaderTextureResource& descriptor, const Image& image,
                                                  vk::Format view_format, uint64_t size) {
	const bool resource_ok = IsSupportedSampledDepthResource(resource);
	const bool encoding_ok = IsSupportedDepthTextureEncoding(descriptor, resource.r128);
	const bool view_ok =
	    IsSupportedSampledDepthView(image.info.pixel_format, view_format, descriptor.DstSelXYZW());
	if (resource_ok && encoding_ok && view_ok) {
		return {};
	}
	const auto descriptor_pitch =
	    TileGetTexturePitch(descriptor.Format(), static_cast<uint32_t>(descriptor.Width5()) + 1u,
	                        descriptor.TileMode());
	return fmt::format(
	    "unsupported sampled depth image: resource={:d} encoding={:d} view={:d} class={} numeric={} "
	    "dimension={} mip_mode={} read={:d} written={:d} atomic={:d} compare={:d} guest_format={} "
	    "swizzle=0x{:03x} image_format={} view_format={} image_layers={} descriptor_type={} base_array={} "
	    "depth={} descriptor_pitch={} target_pitch={} addr=0x{:016x} size=0x{:016x} "
	    "dwords={:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x}",
	    resource_ok, encoding_ok, view_ok, static_cast<uint32_t>(resource.resource_class),
	    static_cast<uint32_t>(resource.numeric_class), static_cast<uint32_t>(resource.dimension),
	    static_cast<uint32_t>(resource.mip_mode), resource.read, resource.written, resource.atomic,
	    resource.depth_compare, static_cast<uint32_t>(descriptor.Format()), descriptor.DstSelXYZW(),
	    static_cast<int>(image.info.pixel_format), static_cast<int>(view_format), image.info.resources.layers,
	    static_cast<uint32_t>(descriptor.Type()), descriptor.BaseArray5(), descriptor.Depth(), descriptor_pitch,
	    image.info.pitch, descriptor.Base40(), size, descriptor.fields[0], descriptor.fields[1],
	    descriptor.fields[2], descriptor.fields[3], descriptor.fields[4], descriptor.fields[5],
	    descriptor.fields[6], descriptor.fields[7]);
}

static bool IsSupportedStorageTextureDescriptor(const ShaderRecompiler::IR::ImageResource& resource,
                                                const ShaderTextureResource& descriptor) {
	const auto tile              = descriptor.TileMode();
	const bool is_color_1d       = descriptor.Type() == Prospero::ImageType::kColor1D;
	const bool is_color_1d_array = descriptor.Type() == Prospero::ImageType::kColor1DArray;
	const bool valid_1d_slice =
	    (is_color_1d && descriptor.Depth() == 0 && descriptor.BaseArray5() == 0) ||
	    (is_color_1d_array && descriptor.BaseArray5() <= descriptor.Depth());
	const bool is_1d = resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim1D &&
	                   descriptor.Height5() == 0 && valid_1d_slice;
	const bool is_1d_array =
	    resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim1DArray &&
	    is_color_1d_array && descriptor.Height5() == 0 &&
	    descriptor.BaseArray5() <= descriptor.Depth();
	const bool is_color_2d       = descriptor.Type() == Prospero::ImageType::kColor2D;
	const bool is_color_2d_array = descriptor.Type() == Prospero::ImageType::kColor2DArray;
	const bool valid_2d_slice =
	    (is_color_2d && descriptor.Depth() == 0 && descriptor.BaseArray5() == 0) ||
	    (is_color_2d_array && descriptor.BaseArray5() <= descriptor.Depth());
	const bool is_2d =
	    resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim2D && valid_2d_slice;
	const bool is_cube = resource.cube && descriptor.Type() == Prospero::ImageType::kCube &&
	                     descriptor.Width5() == descriptor.Height5() &&
	                     descriptor.BaseArray5() <= descriptor.Depth() &&
	                     (descriptor.Depth() - descriptor.BaseArray5() + 1u) % 6u == 0;
	const bool is_2d_array =
	    resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim2DArray &&
	    ((!resource.cube && is_color_2d_array && descriptor.BaseArray5() <= descriptor.Depth()) ||
	     is_cube);
	const bool is_3d = resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim3D &&
	                   descriptor.Type() == Prospero::ImageType::kColor3D &&
	                   descriptor.BaseArray5() == 0;
	TileTextureBlockLayout tile_layout {};
	bool                   supported_tile = false;
	switch (tile) {
		case Prospero::TileMode::kLinear: supported_tile = true; break;
		case Prospero::TileMode::kDepth:
			// (No atomics. Read, it is a pixel shader's image it stores to as well: TrackResources' `storage_reads`.)
			supported_tile =
			    !resource.atomic && !Prospero::IsFmaskTextureFormat(descriptor.Format()) &&
			    (is_2d || is_2d_array) &&
			    TileGetTextureBlockLayout(descriptor.Format(), tile, false, tile_layout);
			break;
		case Prospero::TileMode::kStandard256B:
			supported_tile =
			    (is_2d || is_2d_array) &&
			    TileGetTextureBlockLayout(descriptor.Format(), tile, false, tile_layout);
			break;
		case Prospero::TileMode::kStandard4KB:
		case Prospero::TileMode::kStandard64KB:
			supported_tile =
			    TileGetTextureBlockLayout(descriptor.Format(), tile, is_3d, tile_layout);
			break;
		case Prospero::TileMode::kRenderTarget:
			supported_tile =
			    TileGetTextureBlockLayout(descriptor.Format(), tile, false, tile_layout);
			break;
		default: break;
	}
	// (A storage image's view takes no swizzle: the shader applies it to what it stores, and to what it reads of one it
	// reads, TrackResources' `storage_reads`.)
	const auto swizzle           = descriptor.DstSelXYZW();
	const bool supported_swizzle = IsValidImageSwizzle(swizzle);
	const auto max_mip = resource.r128 ? descriptor.LastLevel() : descriptor.MaxMip();
	const auto view_last_level =
	    resource.mip_mode == ShaderRecompiler::IR::ImageMipMode::DynamicStorage
	        ? descriptor.LastLevel()
	        : std::min(descriptor.LastLevel(), max_mip);
	return (is_1d || is_1d_array || is_2d || is_2d_array || is_3d) && supported_tile &&
	       descriptor.BaseLevel() <= view_last_level && view_last_level <= max_mip &&
	       descriptor.MinLod() == 0 && supported_swizzle && descriptor.BCSwizzle() == 0 &&
	       !descriptor.MsaaDepth();
}

static bool IsSupportedStorageTextureEncoding(const ShaderRecompiler::IR::ImageResource& resource,
                                              const ShaderTextureResource& descriptor) {
	constexpr uint32_t field1_reserved_mask = 0x200fff00u;
	constexpr uint32_t field2_reserved_mask = 0xf0003000u;
	constexpr uint32_t field5_expected      = 0x00700000u;
	constexpr uint32_t field5_max_mip_mask  = 0x000000f0u;
	const uint32_t     expected_field3 = descriptor.DstSelXYZW() |
	                                     (static_cast<uint32_t>(descriptor.BaseLevel()) << 12u) |
	                                     (static_cast<uint32_t>(descriptor.LastLevel()) << 16u) |
	                                     (static_cast<uint32_t>(descriptor.TileMode()) << 20u) |
	                                     (static_cast<uint32_t>(descriptor.Type()) << 28u);
	const uint32_t     expected_field4 =
	    descriptor.Depth() | (static_cast<uint32_t>(descriptor.BaseArray5()) << 16u);
	const bool common = (descriptor.fields[1] & field1_reserved_mask) == 0 &&
	                    (descriptor.fields[2] & field2_reserved_mask) == 0 &&
	                    descriptor.fields[3] == expected_field3;
	if (resource.r128) {
		return common && descriptor.fields[4] == 0 && descriptor.fields[5] == 0 &&
		       descriptor.fields[6] == 0 && descriptor.fields[7] == 0;
	}
	return common && descriptor.fields[4] == expected_field4 &&
	       (descriptor.fields[5] & ~field5_max_mip_mask) == field5_expected;
}

// The report of a storage texture these paths do not support; empty when supported.
std::string StorageTextureReport(const ShaderRecompiler::IR::ImageResource& resource,
                                 const ShaderTextureResource& descriptor, uint64_t size) {
	const auto format        = descriptor.Format();
	const bool resource_ok   = IsSupportedStorageImageResource(resource);
	const bool descriptor_ok = IsSupportedStorageTextureDescriptor(resource, descriptor);
	const bool encoding_ok   = IsSupportedStorageTextureEncoding(resource, descriptor);
	const bool uint_resource    = resource.numeric_class == Prospero::TextureNumericClass::Uint;
	const bool raw_sint_storage = format == Prospero::BufferFormat::k32SInt && uint_resource &&
	                              resource.written && !resource.atomic;
	const auto numeric_class = Prospero::SampledTextureNumericClass(format);
	const bool format_ok =
	    raw_sint_storage ||
	    (numeric_class != Prospero::TextureNumericClass::Unsupported &&
	     numeric_class != Prospero::TextureNumericClass::Sint &&
	     uint_resource == (numeric_class == Prospero::TextureNumericClass::Uint) &&
	     (!resource.atomic || format == Prospero::BufferFormat::k32UInt));
	if (resource_ok && descriptor_ok && encoding_ok && format_ok && size != 0) {
		return {};
	}
	return fmt::format("unsupported storage texture: resource={:d} descriptor={:d} encoding={:d} format={:d} "
	     "class={} numeric={} dimension={} mip_mode={} atomic={:d} compare={:d} "
	     "base_level={} last_level={} max_mip={} min_lod={} base_array={} bc={} msaa={:d} "
	     "depth_tile_bpe={} swizzle_ok={:d} "
	     "addr=0x{:016x}" " size=0x{:016x}"
	     " extent={}x{}x{} type={} format={} tile={} swizzle=0x{:03x} read={:d} written={:d} "
	     "dwords={:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x}",
	     resource_ok, descriptor_ok, encoding_ok, format_ok,
	     static_cast<uint32_t>(resource.resource_class),
	     static_cast<uint32_t>(resource.numeric_class), static_cast<uint32_t>(resource.dimension),
	     static_cast<uint32_t>(resource.mip_mode), resource.atomic, resource.depth_compare,
	     descriptor.BaseLevel(), descriptor.LastLevel(), descriptor.MaxMip(), descriptor.MinLod(),
	     descriptor.BaseArray5(), descriptor.BCSwizzle(), descriptor.MsaaDepth(),
	     Prospero::RenderTargetBytesPerElement(format),
	     IsValidImageSwizzle(descriptor.DstSelXYZW()), descriptor.Base40(), size,
	     static_cast<uint32_t>(descriptor.Width5()) + 1u,
	     static_cast<uint32_t>(descriptor.Height5()) + 1u,
	     static_cast<uint32_t>(descriptor.Depth()) + 1u, static_cast<uint32_t>(descriptor.Type()),
	     static_cast<uint32_t>(format), static_cast<uint32_t>(descriptor.TileMode()),
	     descriptor.DstSelXYZW(), resource.read, resource.written, descriptor.fields[0],
	     descriptor.fields[1], descriptor.fields[2], descriptor.fields[3], descriptor.fields[4],
	     descriptor.fields[5], descriptor.fields[6], descriptor.fields[7]);
}

static TextureCache::ImageDesc NullTextureDesc(const ShaderRecompiler::IR::ImageResource& resource,
                                               TextureCache::BindingType                  binding) {
	TextureCache::ImageDesc desc {};
	switch (resource.numeric_class) {
		case Prospero::TextureNumericClass::Float:
			desc.info.guest_format = Prospero::BufferFormat::k32Float;
			break;
		case Prospero::TextureNumericClass::Uint:
			desc.info.guest_format = Prospero::BufferFormat::k32UInt;
			break;
		case Prospero::TextureNumericClass::Sint:
			desc.info.guest_format = Prospero::BufferFormat::k32SInt;
			break;
		default: EXIT("null image has unsupported numeric class\n");
	}
	desc.info.pixel_format    = VulkanFormat(desc.info.guest_format);
	desc.info.type            = Prospero::ImageType::kColor2D;
	desc.info.extent          = {1, 1, 1};
	desc.info.resources       = {1, 1};
	desc.info.bytes_per_block = 4;
	desc.info.samples         = 1;
	desc.info.mip_layout[0]   = {0, 0, 1, 1};
	desc.view_info.format     = desc.info.pixel_format;
	desc.view_info.type       = vk::ImageViewType::e2D;
	switch (resource.dimension) {
		case ShaderRecompiler::Decoder::ImageDimension::Dim1D:
			desc.info.type      = Prospero::ImageType::kColor1D;
			desc.view_info.type = vk::ImageViewType::e1D;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim1DArray:
			desc.info.type      = Prospero::ImageType::kColor1D;
			desc.view_info.type = vk::ImageViewType::e1DArray;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim3D:
			desc.info.type      = Prospero::ImageType::kColor3D;
			desc.view_info.type = vk::ImageViewType::e3D;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DArray:
			desc.view_info.type = vk::ImageViewType::e2DArray;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DMsaa:
			desc.info.samples = 4;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DMsaaArray:
			desc.info.samples   = 4;
			desc.view_info.type = vk::ImageViewType::e2DArray;
			break;
		default: break;
	}
	desc.view_info.aspect     = vk::ImageAspectFlagBits::eColor;
	desc.view_info.usage      = binding == TextureCache::BindingType::Storage
	                                ? vk::ImageUsageFlagBits::eStorage
	                                : vk::ImageUsageFlagBits::eSampled;
	desc.type                 = binding;
	return desc;
}

static void PopulateTextureMipLayout(ImageInfo& info) {
	if (info.IsVolume() && info.tile_mode != Prospero::TileMode::kLinear) {
		TileSurfaceLayout            surface {};
		const TileSurfaceDescription description {
		    info.guest_format,  info.tile_mode,    TileSurfaceDimension::Dim3D, info.extent.width,
		    info.extent.height, info.extent.depth, info.resources.levels,       1};
		if (!TileGetTiledTextureLayout(description, surface)) {
			EXIT("unsupported normalized volume texture layout\n");
		}
		for (uint32_t level = 0; level < info.resources.levels; level++) {
			const auto& mip        = surface.mips[level];
			info.mip_layout[level] = {
			    mip.offset,
			    mip.size,
			    mip.padded_width,
			    mip.padded_height,
			};
		}
		return;
	}

	TileSizeOffset levels[16] {};
	TilePaddedSize padded[16] {};
	TileGetTextureSize(info.guest_format, info.extent.width, info.extent.height,
	                   info.resources.levels, info.tile_mode, nullptr, levels, padded);
	const auto texel_shift = info.IsBlock() ? 2u : 0u;
	for (uint32_t level = 0; level < info.resources.levels; level++) {
		const auto offset =
		    levels[level].src_size != 0 ? levels[level].src_offset : levels[level].offset;
		auto size = static_cast<uint64_t>(levels[level].src_size != 0 ? levels[level].src_size
		                                                              : levels[level].size);
		if (info.IsVolume()) {
			size *= std::max(info.extent.depth >> level, 1u);
		} else {
			size *= info.resources.layers;
		}
		info.mip_layout[level] = {
		    offset,
		    size,
		    padded[level].width >> texel_shift,
		    padded[level].height >> texel_shift,
		};
	}
}

// The guest texture of the levels `first`.. of `full`, its larger levels left out: the tiled layout puts the mip tail
// first and then the levels from the smallest up, so a 2D texture's levels from `first` on are the first bytes of its
// memory, laid out as the texture of its size >> first with that many fewer levels. An array's layers lie one after
// another, each with all its levels (TextureCalcUploadLayout's slice stride, the data's size over the layers): the
// smaller array keeps the whole memory, so that stride stays, each layer's kept levels the first bytes of its own.
// False where that does not hold byte for byte (every level's offset, size and padding is compared).
static bool TextureFromLevel(const ImageInfo& full, uint32_t first, ImageInfo& out) {
	if (first == 0 || first >= full.resources.levels || full.resources.levels > full.mip_layout.size()) return false;
	const auto shift = [&](uint32_t value) { return std::max((value + (1u << first) - 1u) >> first, 1u); };
	out                  = full;
	out.extent.width     = shift(full.extent.width);
	out.extent.height    = shift(full.extent.height);
	out.resources.levels = full.resources.levels - first;
	// (A tiling the smaller texture has no layout for: TileGetTextureSize would end the emulator. 10-13, 2-2: format 182,
	// tile 27, the levels from 1 of a texture as 67x1, one level.)
	if (TileSurfaceLayout probe {}; full.tile_mode != Prospero::TileMode::kLinear &&
	                                !TileGetTiledTextureLayout({full.guest_format, full.tile_mode, TileSurfaceDimension::Dim2D,
	                                                            out.extent.width, out.extent.height, 1,
	                                                            out.resources.levels, 1},
	                                                           probe)) {
		return false;
	}
	out.pitch            = TileGetTexturePitch(full.guest_format, out.extent.width, full.tile_mode);
	TileSizeAlign size {};
	if (!TileGetTextureTotalSize(full.guest_format, out.extent.width, out.extent.height, 1, out.resources.levels,
	                             full.tile_mode, false, size) ||
	    size.size == 0 || size.size >= full.data.size || size.align == 0 || full.data.address % size.align != 0) {
		return false;
	}
	const auto layers = full.resources.layers;
	if (layers > 1 && (full.data.size % layers != 0 || size.size > full.data.size / layers)) return false;
	out.data       = {full.data.address, layers > 1 ? full.data.size : size.size};
	out.mip_layout = {};
	PopulateTextureMipLayout(out);
	for (uint32_t level = 0; level < out.resources.levels; ++level) {
		const auto& mip = out.mip_layout[level];
		if (mip != full.mip_layout[first + level] || mip.size == 0 || mip.offset + mip.size > out.data.size) return false;
	}
	return true;
}

// KYTY_TEXTURE_PREFIX=1|0 (default: on with less than 12 GiB of video memory): a sampled 2D texture whose T# starts at
// level k > 0 is held as the texture of its levels k.. (TextureFromLevel), not whole. The game streams a texture in from
// its smallest levels and samples a larger one once it is loaded: at 1-1 on an 8 GB laptop 495 of the 913 textures
// were never sampled from level 0, their larger levels 1.7 GB of the 3.9 GB the textures took, on a card holding 10 GB
// in its 7.3 GB budget. An image of the whole texture, or of the texture from a lower level, serves the view as before;
// when the game samples a larger level, the lookup makes the texture from that level (or the whole), and the smaller
// image goes unused (a new image over its memory ends the resolution cache's hold on it).
// (des-glitch-1111) On with any video memory (KYTY_TEXTURE_PREFIX=0 turns it off). The levels before the T#'s base are
// the ones the game has not streamed in: with "Texturas: Maximo" on a card of 12 GiB or more (KYTY_TEXTURE_REDUCE=0,
// prefix off) the whole texture was made, its non-resident largest levels uploaded from whatever the memory past the
// streamed levels held (the levels kept are the first bytes: the left-out ones lie over other data), and the image's
// range then overlapped the textures there; the Nexus floor's runes and the candles' wax came out as noisy, rippling
// smears. "Alto" (KYTY_TEXTURE_REDUCE=h) held textures of 2048+ texels from level 1 and did not show it. Held from the
// T#'s base, a texture is whole again (and at full detail) as soon as the game samples it from level 0.
static bool TexturePrefixEnabled(bool small_video_memory) {
	(void)small_video_memory;
	static const char* const value = std::getenv("KYTY_TEXTURE_PREFIX");
	return value == nullptr || value[0] == '\0' || value[0] != '0';
}

// KYTY_TEXTURE_REDUCE=0|1|2 (default: 1 with less than 12 GiB of video memory, else 0): a sampled 2D block-compressed
// texture of at least 1024 texels on a side is held without its 1 or 2 largest levels, as a T# from that level would be
// (TextureFromLevel): its kept levels are the first bytes of its memory, so the left-out ones take no video memory and
// are not uploaded when the game writes them. One level left out is a quarter of the texture: at 1-1 its BC textures
// took 3.7 GiB (0.9 reduced), on cards whose budget held about 10 of the 11 GB the level wanted. Arrays too, each
// layer's kept levels the first bytes of its own (the game's writes to the left-out ones then count as the array's: its
// range takes them in): the texture pools' 1024x1024 arrays at 1-1 (256 and 64 layers) took 470 of the 1,313 MiB left
// with one level out. Shaders sample the smaller texture (half the texels across); size queries, explicit levels and
// texel loads see it too (a little blur).
static uint32_t TextureReduceLevels(bool small_video_memory) {
	static const uint32_t levels = [&] {
		const char*    value  = std::getenv("KYTY_TEXTURE_REDUCE");
		const uint32_t chosen = value != nullptr && value[0] != '\0'
		                            ? (value[0] == 'h' ? 1u : value[0] == 'o' ? 2u : static_cast<uint32_t>(std::clamp(std::atoi(value), 0, 2)))
		                            : (small_video_memory ? 1u : 0u);
		if (chosen != 0) {
			std::printf("Textures: large block-compressed textures held without their %u largest level(s) "
			            "(KYTY_TEXTURE_REDUCE=0 keeps them whole)\n",
			            chosen);
			std::fflush(stdout);
		}
		return chosen;
	}();
	return levels;
}

// KYTY_TEXTURE_REDUCE=h (launcher "Alto"): one level left out, only of textures of at least 2048 texels on a side.
static uint32_t TextureReduceMinSize() {
	static const uint32_t size = [] {
		const char* value = std::getenv("KYTY_TEXTURE_REDUCE");
		return (value != nullptr && value[0] == 'h') ? 2048u : 1024u;
	}();
	return size;
}

// (menu-nativo-ui) Texturas changed in the game's Options (PortLive::tex_reduce >= 0): the same levels, sizes and
// Optimizado rule as KYTY_TEXTURE_REDUCE's 0 / h / 1 / o / 2. A texture held already keeps its image (a reduction applies
// to the images made from then on); a texture wanted with MORE levels than the image held for it gets the new image at
// most kUpgradesPerWindow times per 16 ms window (each a new image and its upload, as when the game streams in a larger
// level), the held smaller image serving it meanwhile: no frame makes and uploads every texture of the area at once.
struct LiveReduce {
	bool     live = false;
	uint32_t levels = 0, min_size = 1024;
	bool     optimized = false;
};
static LiveReduce LiveTextureReduce() {
	const int m = PortLive::tex_reduce.load(std::memory_order_relaxed);
	if (m < 0) return {};
	switch (m) {
		case 0: return {true, 0u, 1024u, false};
		case 1: return {true, 1u, 2048u, false};
		case 2: return {true, 1u, 1024u, false};
		case 3: return {true, 2u, 1024u, true};
		default: return {true, 2u, 1024u, false};
	}
}
constexpr int kUpgradesPerWindow = 6;
// (menu-nativo-ui) Texturas lowered live: a texture whose WHOLE image is held gets its reduced image (smaller: its kept
// levels are the first bytes of the same memory) at most kDowngradesPerWindow times per 16 ms window; the whole image,
// then unused, is deleted by the texture cache's own rule (an overlapping image unused for NumFramesBeforeRemoval = 32
// guest frames is removed at the next lookup over it, textureCache.cpp), so the video memory comes down gradually.
constexpr int kDowngradesPerWindow = 6;
static bool LiveDowngradeAllowed() {
	static std::atomic<int64_t>  window {0};
	static std::atomic<int>      used {0};
	static std::atomic<uint64_t> done {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() / 16;
	if (window.exchange(now, std::memory_order_relaxed) != now) used.store(0, std::memory_order_relaxed);
	if (used.fetch_add(1, std::memory_order_relaxed) >= kDowngradesPerWindow) return false;
	const uint64_t d = done.fetch_add(1, std::memory_order_relaxed) + 1;
	if ((d & (d - 1)) == 0) {
		std::printf("[menu-nativo] Texturas en vivo: %llu texturas pasadas a su imagen reducida (como mucho %d cada 16 ms)\n",
		            static_cast<unsigned long long>(d), kDowngradesPerWindow);
		std::fflush(stdout);
	}
	return true;
}
static bool LiveUpgradeAllowed() {
	static std::atomic<int64_t> window {0};
	static std::atomic<int>     used {0};
	static std::atomic<uint64_t> granted {0}, deferred {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() / 16;
	if (window.exchange(now, std::memory_order_relaxed) != now) used.store(0, std::memory_order_relaxed);
	const bool ok = used.fetch_add(1, std::memory_order_relaxed) < kUpgradesPerWindow;
	const uint64_t g = ok ? granted.fetch_add(1, std::memory_order_relaxed) + 1 : granted.load(std::memory_order_relaxed);
	const uint64_t d = ok ? deferred.load(std::memory_order_relaxed) : deferred.fetch_add(1, std::memory_order_relaxed) + 1;
	if (ok && (g & (g - 1)) == 0) {
		std::printf("[menu-nativo] Texturas en vivo: %llu texturas con mas niveles hechas (como mucho %d cada 16 ms), %llu esperas\n",
		            static_cast<unsigned long long>(g), kUpgradesPerWindow, static_cast<unsigned long long>(d));
		std::fflush(stdout);
	}
	return ok;
}

static void HoldFromBaseLevel(TextureCache& cache, TextureCache::ImageDesc& desc, bool small_video_memory) {
	const auto  base = desc.view_info.base_level;
	const auto  last = base + desc.view_info.level_count - 1u;
	const auto& full = desc.info;
	// The levels left out of a large BC texture (none where the view reads only those, nor of one the GPU wrote: the
	// character creator compresses faces on the GPU through texel views of the same memory, which must stay whole).
	// KYTY_TEXTURE_REDUCE=o (launcher "Optimizado", between Medio and Bajo): 2 levels out of textures of 2048+ texels,
	// 1 of those of 1024-2047.
	static const bool optimized = [] {
		const char* value = std::getenv("KYTY_TEXTURE_REDUCE");
		return value != nullptr && value[0] == 'o';
	}();
	const LiveReduce lr       = LiveTextureReduce();
	const bool       opt      = lr.live ? lr.optimized : optimized;
	const auto       min_size = lr.live ? lr.min_size : TextureReduceMinSize();
	const auto reduce = opt && std::max(full.extent.width, full.extent.height) < 2048u ? 1u
	                                                                                  : (lr.live ? lr.levels : TextureReduceLevels(small_video_memory));
	const auto drop   = reduce != 0 && full.IsBlock() && std::max(full.extent.width, full.extent.height) >= min_size &&
	                          full.resources.levels > reduce && last >= reduce &&
	                          !cache.IsRegionGpuModified(full.data.address, full.data.size) &&
	                          !cache.HasGpuWrittenImageOverlap(full.data.address, full.data.size)
	                        ? reduce
	                        : 0u;
	// The first level held: the T#'s base, or past the levels left out.
	const auto first_held = std::max(base, drop);
	// (N1, KYTY_TEX_NATIVA) Textura de una CTexture: la imagen es la cadena de mips ENTERA (dispersa, memoria por mip segun
	// lo que el juego compromete: sparseImage.cpp SparseUpdateLevels) y el draw la ve desde el mip base del T#. Un mip mayor
	// que llega despues cae dentro de la misma imagen (antes: otra imagen desde ese mip). Los niveles que KYTY_TEXTURE_REDUCE
	// deja fuera no se ligan nunca (MinLevel) y la vista empieza despues de ellos, como antes.
	if (TexNativa::IsNative(full.data.address) && full.resources.layers == 1 && full.resources.levels > 1 &&
	    full.type == Prospero::ImageType::kColor2D && !full.IsVolume() && !full.IsDepth() && !full.HasStencil() &&
	    !full.HasMetadata() && full.samples == 1) {
		// (NEGRAS) El nivel fijado de la CTexture (no el `drop` de este T#): la vista nunca incluye un mip sin ligar.
		// (MIP0-NATIVA) Nunca se deja fuera ningun mip de una textura nativa: KYTY_TEXTURE_REDUCE no se aplica aqui (la
		// memoria de video sigue a lo que el juego compromete). Con el nivel fijado >0 el mip 0 que el juego comprometia
		// no se ligaba y sus trozos iban a la RAM (log 205533: 2492 MB 'a un mip sin ligar', cobertura 19,3 %).
		const uint32_t held_min = TexNativa::SetMinLevel(full.data.address, 0u);
		uint32_t       fh       = std::min(std::max(static_cast<uint32_t>(base), held_min), full.resources.levels - 1u);
		// (menu-nativo-ui) Texturas changed in the game's Options: the native texture (all its mips, sparse) is viewed from
		// past the levels the setting leaves out (no image made or uploaded; the game's own streaming keeps its memory).
		if (lr.live && drop > 0) fh = std::min(std::max(fh, static_cast<uint32_t>(drop)), static_cast<uint32_t>(last));
		desc.view_info.base_level  = fh;
		desc.view_info.level_count = std::max(static_cast<uint32_t>(last), fh) - fh + 1u;
		TexNativa::c_views.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	// (menu-nativo-ui) Texturas raised live: the image wanted (whole, or from first_held) is not held yet but one from a later
	// level is (made under the earlier setting): it serves the view until the budget lets the new one be made.
	if (lr.live && base == 0 && full.resources.layers == 1 && full.samples == 1 && full.type == Prospero::ImageType::kColor2D &&
	    full.IsBlock() && !full.IsVolume() && !full.IsDepth() && !full.HasMetadata() && !full.HasStencil() &&
	    full.tile_mode != Prospero::TileMode::kLinear && full.tile_mode != Prospero::TileMode::kDepth &&
	    full.tile_mode != Prospero::TileMode::kRenderTarget) {
		ImageInfo want {};
		const bool want_held = first_held == 0 ? cache.HoldsImage(full) : (TextureFromLevel(full, first_held, want) && cache.HoldsImage(want));
		if (!want_held) {
			for (uint32_t k = first_held + 1; k <= std::min<uint32_t>(first_held + 2u, last); ++k) {
				ImageInfo older {};
				if (TextureFromLevel(full, k, older) && cache.HoldsImage(older)) {
					if (!LiveUpgradeAllowed()) {
						desc.info                  = older;
						desc.view_info.base_level  = 0;
						desc.view_info.level_count = last - k + 1u;
						return;
					}
					break;
				}
			}
		}
	}
	// (menu-nativo-ui) Texturas lowered live: the whole image held is left for the reduced one, within the budget.
	bool       holds_full = cache.HoldsImage(full);
	bool       downgrade  = false;
	if (holds_full && lr.live && drop > 0 && base == 0 && full.resources.layers == 1) {
		ImageInfo reduced {}; // (already made: no budget spent again at each bind)
		const bool reduced_held = TextureFromLevel(full, first_held, reduced) && cache.HoldsImage(reduced);
		downgrade               = reduced_held || LiveDowngradeAllowed();
	}
	if (downgrade) holds_full = false;
	// (An array only for the levels left out: one held from its T#'s later base level is not tried.)
	if (first_held == 0 || (drop == 0 && (!TexturePrefixEnabled(small_video_memory) || full.resources.layers > 1)) ||
	    full.resources.layers == 0 || full.samples != 1 || full.type != Prospero::ImageType::kColor2D ||
	    full.IsVolume() || full.IsDepth() || full.HasMetadata() || full.HasStencil() ||
	    full.tile_mode == Prospero::TileMode::kLinear || full.tile_mode == Prospero::TileMode::kDepth ||
	    full.tile_mode == Prospero::TileMode::kRenderTarget || holds_full) {
		return;
	}
	ImageInfo from {};
	for (uint32_t first = std::max(drop, 1u); !downgrade && first < first_held; ++first) {
		if (TextureFromLevel(full, first, from) && cache.HoldsImage(from)) {
			desc.info                  = from;
			desc.view_info.base_level  = first_held - first;
			desc.view_info.level_count = last - first_held + 1u;
			return;
		}
	}
	if (!TextureFromLevel(full, first_held, from)) return;
	desc.info                  = from;
	desc.view_info.base_level  = 0;
	desc.view_info.level_count = last - first_held + 1u;
}

// KYTY_TEXTURE_LAYER_RANGE=1|0 (default: on): a sampled array texture of one
// level whose view starts past its first layer is held as the array of the layers the view reads, not whole. The
// game's streamed texture pool is one T# of ~1700 1024x1024 BC layers (1.7 GB at 0x1009000000, over the shadow-map
// pool's lent layers) of which a view samples one (base layer 737 at 2-3, 1617 at 4-1): the whole array was made, its
// buffer joined from 8 others (3 s), and that buffer over the shadow-map layers refused their partial uploads, which
// became whole 320 MiB uploads: frames of 5 and 17 s on an 8 GB laptop. Not a view of more than half the layers past
// a few (an array view from layer 17 of 1585 at 4-2): an image of nearly all of it beside the whole one other views
// take; past LayerRangeLeftOut of layers before it the whole is mostly what no view reads (issue #49, a 16 GB RX 9070:
// the 1024x1024 pool's views from layer 1761 of 3633 made the whole 3.6 GB image). An image of more of the pool's
// layers may hold them already, or grow to (TextureCache::HoldLayers). An array of more layers than the GPU's images
// hold (NVIDIA: 2048, the pools after enough streamed in, e.g. a tour ending at Shrine of Storms 4-1) is held so as well
// when the view's layers fit, where the whole view was a null image; a view of more stays one (its later layers would
// clamp to another texture).
// (With any video memory since 10-15, not only below 12 GiB: a 16 GB RTX 4080 froze for seconds and once lost the
// device at 2-3 and 4-1, each new layer count of the pool a whole new image uploaded (issue #9); a 32 GB RTX 5090 held
// no layer range in a 4-1 tour or a 2-3 walk, the same frames and pictures as without.)
static bool TextureLayerRangeEnabled() {
	static const char* const value = std::getenv("KYTY_TEXTURE_LAYER_RANGE");
	return value == nullptr || value[0] != '0';
}

constexpr uint64_t LayerRangeLeftOut = uint64_t {64} << 20u;

static void HoldLayerRange(TextureCache& cache, TextureCache::ImageDesc& desc, uint32_t max_layers) {
	const auto& full  = desc.info;
	const auto  first = desc.view_info.base_layer;
	const auto  count = desc.view_info.layer_count;
	const bool  fits  = full.resources.layers <= max_layers;
	if (count == 0 || full.resources.layers < 2 || first + count > full.resources.layers ||
	    !TextureLayerRangeEnabled() || full.resources.levels != 1 || full.samples != 1 ||
	    full.IsVolume() || full.IsDepth() || full.HasMetadata() || full.HasStencil() ||
	    full.mip_layout[0].offset != 0 || full.mip_layout[0].size != full.data.size ||
	    full.data.size % full.resources.layers != 0 || (fits && (first == 0 || cache.HoldsImage(full)))) {
		return;
	}
	// One level with nothing before or after it: the layers are whole slices, one after another.
	const uint64_t slice = full.data.size / full.resources.layers;
	if ((fits && count > full.resources.layers / 2 && slice * first < LayerRangeLeftOut) || count > max_layers) {
		return;
	}
	ImageInfo from = full;
	from.data             = {full.data.address + slice * first, slice * count};
	from.resources.layers = count;
	from.mip_layout       = {};
	PopulateTextureMipLayout(from);
	if (from.data.address % (uint64_t {64} << 10u) != 0 || from.mip_layout[0].offset != 0 ||
	    from.mip_layout[0].size != from.data.size) {
		return;
	}
	if (full.data.size >= (uint64_t {256} << 20u)) {
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
			std::printf("TextureCache: array view held as layers %u..%u of %u (0x%llx, %llu of %llu MiB)\n", first,
			            first + count - 1, full.resources.layers, static_cast<unsigned long long>(from.data.address),
			            static_cast<unsigned long long>(from.data.size >> 20u),
			            static_cast<unsigned long long>(full.data.size >> 20u));
	}
	uint32_t held_first = 0;
	cache.HoldLayers(from, held_first);
	desc.info                 = from;
	desc.view_info.base_layer = held_first;
}

// A sampled array's view: its layers from the base, no more than the shader can reach (ImageResource::max_array_index).
// The texture-pool views of 1-1 and Stonefang read 256 of up to 2,255 layers; held whole they were images of up to
// 1 GiB, uploaded in seconds (issue #174, an 8 GB card that then lost the device). KYTY_TEXTURE_LAYER_BOUND=0: every
// layer to the T#'s last, as before.
static uint32_t ArrayViewLayers(const ShaderRecompiler::IR::ImageResource& resource, uint32_t layers) {
	static const bool bound = [] {
		const char* value = std::getenv("KYTY_TEXTURE_LAYER_BOUND");
		return value == nullptr || value[0] != '0';
	}();
	return bound && resource.max_array_index < layers ? resource.max_array_index + 1u : layers;
}

static ImageViewInfo TextureViewInfo(const ShaderRecompiler::IR::ImageResource& resource,
                                     const ShaderTextureResource& descriptor, vk::Format format,
                                     const SurfaceFormatInfo& surface_format, bool storage,
                                     uint32_t view_levels, uint32_t image_layers) {
	ImageViewInfo view {};
	view.format      = format;
	view.aspect      = vk::ImageAspectFlagBits::eColor;
	view.base_level  = descriptor.BaseLevel();
	view.level_count = view_levels;
	view.usage = storage ? vk::ImageUsageFlagBits::eStorage : vk::ImageUsageFlagBits::eSampled;
	view.mapping =
	    storage || surface_format.conversion_format != Prospero::BufferFormat::kInvalid
	        ? vk::ComponentMapping {}
	        : TextureGetComponentMapping(descriptor.DstSelXYZW(), surface_format.host_to_storage);
	switch (resource.dimension) {
		case ShaderRecompiler::Decoder::ImageDimension::Dim1D:
			view.type       = vk::ImageViewType::e1D;
			view.base_layer = descriptor.BaseArray5();
			if (view.base_layer >= image_layers) {
				EXIT("texture base layer is out of bounds\n");
			}
			view.layer_count = 1;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim1DArray:
			view.type       = vk::ImageViewType::e1DArray;
			view.base_layer = descriptor.BaseArray5();
			if (view.base_layer >= image_layers) {
				EXIT("texture array base layer is out of bounds\n");
			}
			view.layer_count = ArrayViewLayers(resource, image_layers - view.base_layer);
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim3D:
			view.type        = vk::ImageViewType::e3D;
			view.base_layer  = 0;
			view.layer_count = 1;
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DArray:
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DMsaaArray:
			view.type       = vk::ImageViewType::e2DArray;
			view.base_layer = descriptor.BaseArray5();
			if (view.base_layer >= image_layers) {
				EXIT("texture array base layer is out of bounds\n");
			}
			view.layer_count = ArrayViewLayers(resource, image_layers - view.base_layer);
			break;
		case ShaderRecompiler::Decoder::ImageDimension::Dim2D:
		case ShaderRecompiler::Decoder::ImageDimension::Dim2DMsaa:
			view.type       = vk::ImageViewType::e2D;
			view.base_layer = descriptor.BaseArray5();
			if (view.base_layer >= image_layers) {
				EXIT("texture base layer is out of bounds\n");
			}
			view.layer_count = 1;
			break;
		default: EXIT("unsupported texture view dimension\n");
	}
	return view;
}

// Sampled-texture resolutions, keyed by resource and descriptor words and valid
// while the texture cache's resolution epoch is unchanged.
struct RenderExecutor::TextureResolveCache {
	struct Entry {
		ShaderRecompiler::IR::DescriptorValue value;
		ShaderRecompiler::IR::ImageResource   resource;
		TextureBinding                        binding;
		uint64_t                              epoch = 0;
	};
	std::array<Entry, 4096> entries;
};

// (desc-mt, KYTY_CACHE_MT) Lo que el hilo de render publica para ResolveTextureMt / ResolveSamplerMt. Texturas: una
// entrada INMUTABLE por hueco (la del TextureResolveCache), cambiada entera con un puntero atomico; las viejas se
// liberan solo cuando ningun lector esta dentro (m_readers, todo seq_cst: un lector que entro despues del cambio ya no
// puede ver la vieja). Samplers: decision LOD bias / sin AF forzado por (programa, sampler, S#, imagenes), par
// secuencial (un escritor, lectores sin cerrojo).
struct RenderExecutor::DescMtState {
	struct TexEntry {
		ShaderRecompiler::IR::DescriptorValue value;
		ShaderRecompiler::IR::ImageResource   resource;
		TextureBinding                        binding;
		uint64_t                              epoch = 0;
	};
	std::array<std::atomic<const TexEntry*>, /*<MT-EJ*/ 65536 - 4096 + /*MT-EJ>*/ 4096> tex {};
	// (16/12) 65536 huecos propios (antes 4096, los de la cache de resolucion de la serie): con miles de T# por fotograma se // [MT-EJECUTA]
	// pisaban y T no encontraba la textura ('textura sin publicar'). Dueno de cada hueco por indice (sin busqueda lineal). // [MT-EJECUTA]
	[[nodiscard]] static size_t Hueco(uint64_t hash) noexcept { return static_cast<size_t>((hash ^ (hash >> 32u)) & 0xffffu); } // [MT-EJECUTA]
	std::vector<std::unique_ptr<const TexEntry>> tex_own = std::vector<std::unique_ptr<const TexEntry>>(65536); // [MT-EJECUTA]
	std::vector<std::unique_ptr<const TexEntry>>   tex_live; // (solo el hilo de render)
	// (mt paso 5b.2b) Con KYTY_MT=1 un traductor lee las entradas dentro de la Seccion de su trozo (sin `readers`): una
	// retirada no se libera hasta que ninguna seccion anterior siga abierta. Con KYTY_MT=0: marca 0, como antes.
	TexMt::Retirados<std::unique_ptr<const TexEntry>> tex_retired {TexMt::VistasMtOn()};
	mutable std::atomic<int64_t>                   readers {0};
	std::array<CacheMt::SeqPair, 8192>             sampler_decisions; // (clave, decision | 4)

	struct Reader {
		const DescMtState* s;
		explicit Reader(const DescMtState* state): s(state) {
			if (s != nullptr) s->readers.fetch_add(1, std::memory_order_seq_cst);
		}
		~Reader() {
			if (s != nullptr) s->readers.fetch_sub(1, std::memory_order_seq_cst);
		}
		Reader(const Reader&)            = delete;
		Reader& operator=(const Reader&) = delete;
	};
};

namespace {
// (desc-mt) Contadores de la verificacion (KYTY_CACHE_MT=2), por hilo; linea cada 2^16 draws del hilo de render.
struct DescMtStats {
	uint64_t draws = 0, full = 0;                 // etapas preparadas / con todas sus T# y S# por acierto
	uint64_t t = 0, s = 0, v = 0, v_draws = 0, v_full = 0;
	uint32_t t_max = 0, s_max = 0, v_max = 0;
	uint64_t t_hit = 0, s_hit = 0, v_hit = 0, layout_checked = 0;
	uint64_t diffs = 0;
};
thread_local DescMtStats t_desc_mt;

void DescMtDiff(const char* what, uint64_t a, uint64_t b) {
	t_desc_mt.diffs++;
	CacheMt::t_stats[CacheMt::Descriptors].diffs++;
	if (CacheMt::g_diffs.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::printf("[cache-mt] DIFERENCIA (descriptores, %s): sin hilo de render 0x%llx, via normal 0x%llx\n", what,
		            static_cast<unsigned long long>(a), static_cast<unsigned long long>(b));
		std::fflush(stdout);
	}
}

void DescMtReport() {
	const auto& d = t_desc_mt;
	if (d.draws == 0 || (d.draws & ((1u << 16u) - 1u)) != 0) return;
	const double n = static_cast<double>(d.draws), nv = d.v_draws != 0 ? static_cast<double>(d.v_draws) : 1.0;
	std::printf("[cache-mt] descriptores: %llu etapas, T# media %.1f max %u (acierto %.1f %%), S# media %.1f max %u "
	            "(acierto %.1f %%), V# media %.1f max %u (acierto %.1f %%) | etapas T#+S# completas sin hilo de render "
	            "%.1f %%, V# completos %.1f %% | disposiciones comprobadas %llu | DIFERENCIAS %llu\n",
	            static_cast<unsigned long long>(d.draws), static_cast<double>(d.t) / n, d.t_max,
	            d.t != 0 ? 100.0 * static_cast<double>(d.t_hit) / static_cast<double>(d.t) : 100.0,
	            static_cast<double>(d.s) / n, d.s_max,
	            d.s != 0 ? 100.0 * static_cast<double>(d.s_hit) / static_cast<double>(d.s) : 100.0,
	            static_cast<double>(d.v) / nv, d.v_max,
	            d.v != 0 ? 100.0 * static_cast<double>(d.v_hit) / static_cast<double>(d.v) : 100.0,
	            100.0 * static_cast<double>(d.full) / n, 100.0 * static_cast<double>(d.v_full) / nv,
	            static_cast<unsigned long long>(d.layout_checked), static_cast<unsigned long long>(d.diffs));
	std::fflush(stdout);
}

uint64_t TextureResolveHash(const ShaderRecompiler::IR::ImageResource&   resource,
                            const ShaderRecompiler::IR::DescriptorValue& value) {
	uint64_t hash = resource.source ^ (uint64_t {resource.first_use_pc} << 32u);
	for (const auto word: value.dwords) {
		hash = (hash ^ word) * 0x9e3779b97f4a7c15ull;
	}
	return hash;
}
} // namespace

// (etapa1, KYTY_TEX_ANTICIPADA) Estado del hilo de render: si la resolucion en curso es una anticipada y que imagen se
// creo antes para cada direccion de textura (para contar si el draw la usa).
// (etapa1b) Instalacion temprana de los ganchos: la llama el cargador (Loader::DemonsSoulsCopy::Install) al cargar el
// eboot, antes de que el juego cree ninguna CTexture. Antes se instalaban en el primer draw. InstallOnce es idempotente.
namespace TexAntEarly {
void Install() {
	TexAnt::InstallOnce();
}
} // namespace TexAntEarly

namespace TexAntRender {
inline bool g_in_pre = false;
// (11-25d, revision 7) Con el serial de la imagen (un ImageId se reutiliza tras borrarse: sin serial, una imagen nueva en
// el mismo hueco contaba como "usada") y la hora, para vaciar lo viejo (antes crecia sin limite).
struct PreEntry {
	ImageId  id {};
	uint64_t serial = 0;
	int64_t  t_us   = 0;
};
inline std::unordered_map<uint64_t, PreEntry>& PreMap() {
	static std::unordered_map<uint64_t, PreEntry> m;
	return m;
}
inline void PrePut(TextureCache& cache, uint64_t address, ImageId id) {
	const auto* image = cache.TryGetImage(id);
	PreMap()[address] = {id, image != nullptr ? image->serial : 0, TexAnt::NowUs()};
}
inline bool PreSame(TextureCache& cache, const PreEntry& e, ImageId id) {
	if (!(e.id == id)) return false;
	const auto* image = cache.TryGetImage(id);
	return image != nullptr && image->serial == e.serial;
}
// Cada 10 s: fuera las de mas de 30 s (el draw que las usa llega en ms; si no llego, ya no cuenta) y tope de 65536.
inline void PrePurge() {
	static int64_t last = 0;
	const int64_t  now  = TexAnt::NowUs();
	auto&          m    = PreMap();
	if (now - last < 10000000 && m.size() < 65536) return;
	last = now;
	for (auto it = m.begin(); it != m.end();) it = now - it->second.t_us > 30000000 ? m.erase(it) : std::next(it);
	if (m.size() >= 65536) m.clear();
}
} // namespace TexAntRender

// (etapa1, KYTY_TEX_ANTICIPADA; local/tex-anticipada.h) Antes de cada draw, en el hilo de render: las CTexture que el
// juego creo (eboot+0x8fe750) o cuyo detalle cambio (eboot+0x901330) hace >= 20 ms se resuelven por el mismo camino que
// un draw (ResolveTextureUncached con un recurso muestreado del tipo del T#), con <= 1,5 ms cada vez y una vez cada 4 ms
// como mucho. La imagen queda creada y subida antes de su primer draw; nada mas cambia (la copia en RAM se mantiene).
void RenderExecutor::TexAnticipadaDrain() {
	// (N2+N3, KYTY_TEX_NATIVA) Trozos que el juego copio a texturas nativas sin escribirlos en la RAM emulada: a su mip de
	// la GPU (lo que queda, en la siguiente vuelta).
	// (N2+N3c) Una vez cada 8 ms como mucho (esto corre antes de CADA draw: ~1700 por fotograma) y <= 1,5 ms cada vez.
	// Los bytes ya estan en el anillo de subida de la GPU (los copio el juego): solo el destilado a su mip.
	static int64_t native_last = 0;
	if (TexNativa::On() && TexAnt::NowUs() - native_last >= 8000) {
		TexNativa::Coste coste(TexNativa::kCDrain); // (N2+N3f) todo el bloque
		const int64_t    t0    = TexAnt::NowUs();
		native_last            = t0;
		auto&            cache = m_context.GetTextureCache();
		{
			TexNativa::Coste coste_ring(TexNativa::kCRing); // (N2+N3f)
			cache.NativeRingPrepare();
			cache.NativeRingCollect();
		}
		// (FPS-FIX) Tope por vuelta 1,5 ms -> 0,5 ms (KYTY_TEX_NATIVA_US lo cambia). Log 044349: cada trozo cuesta ahora
		// 25-67 us (antes 3-4 us, log 032808) y el drenaje llega a 99 ms/30 s, en rafagas de 1,5 ms dentro de un draw.
		// Lo que hace falta de media es ~3,3 ms/s; con 0,5 ms cada 8 ms caben ~62 ms/s: la subida no se retrasa,
		// solo se reparte y desaparece el pico de 1,5 ms en el fotograma.
		static const int64_t native_budget_us = [] {
			const char* v = std::getenv("KYTY_TEX_NATIVA_US");
			const long long n = v != nullptr ? std::strtoll(v, nullptr, 10) : 500;
			return static_cast<int64_t>(n > 0 ? n : 500);
		}();
		for (int k = 0; k < 64 && TexNativa::g_pending.load(std::memory_order_acquire) && TexAnt::NowUs() - t0 < native_budget_us; k++) {
			TexNativa::Pending p;
			{
				std::lock_guard<std::mutex> lock(TexNativa::PMutex());
				auto&                       q = TexNativa::PQueue();
				if (q.empty()) {
					TexNativa::g_pending.store(false, std::memory_order_release);
					break;
				}
				p = q.front();
				q.pop_front();
			}
			TexNativa::Coste coste_up(TexNativa::kCUpload); // (N2+N3f)
			cache.NativeUploadHost(p.dest, p.size, p.ring_offset, p.seq, p.base);
		}
	}
	// (etapa 2.1, KYTY_TEX_DIRECTA; local/tex-directa.h) Trozos del streaming que el juego copio a VirtualMemo
	// (memcpy eboot+0x901459): se suben ya a su imagen (mip/capa), antes del draw. <= 128 trozos y <= ~1 ms por draw (etapa 2.1c).
	if (TexDirecta::On()) {
		// (etapa 2.1d) <= 128 trozos y <= ~1 ms por draw. Sin imagen todavia: al final de la cola hasta 3 s (la etapa 1
		// la crea en cuanto el juego crea la CTexture); pasado ese tiempo, camino del draw.
		static std::vector<TexDirecta::Item> items, waiting;
		// Una vez cada 2 ms como mucho (esto corre antes de cada draw: ~1700 por fotograma).
		static int64_t last_run = 0;
		const int64_t  gate     = TexAnt::NowUs();
		if (gate - last_run >= 2000) {
			last_run = gate;
			TexDirecta::Take(items, 128);
		} else {
			items.clear();
		}
		if (!items.empty()) {
			waiting.clear();
			const int64_t  t0  = TexAnt::NowUs();
			const uint64_t now = TexDirecta::NowUs();
			size_t         k   = 0;
			for (; k < items.size(); k++) {
				if (TexAnt::NowUs() - t0 > 1000) break;
				const auto& it = items[k];
				uint32_t    fmt = 0, tile = 0;
				uint64_t    off = 0;
				const int   r   = m_context.GetTextureCache().DirectUploadRange(it.dest, it.size, 0, &fmt, &tile, &off);
				if (r == TexDirecta::kNoImage) {
					if (now - it.t_us < TexDirecta::kWaitImageUs) {
						waiting.push_back(it);
						continue;
					}
					TexDirecta::c_img_never.fetch_add(1, std::memory_order_relaxed);
				} else if (!it.had_image) {
					TexDirecta::c_img_after.fetch_add(1, std::memory_order_relaxed);
					TexDirecta::c_after_wait_us.fetch_add(now - it.t_us, std::memory_order_relaxed);
				} else {
					TexDirecta::c_img_before.fetch_add(1, std::memory_order_relaxed);
				}
				TexDirecta::Account(r, it.size);
			}
			TexDirecta::Requeue(items, k);
			TexDirecta::RequeueBack(waiting);
			TexDirecta::c_render_us.fetch_add(static_cast<uint64_t>(TexAnt::NowUs() - t0), std::memory_order_relaxed);
		}
		TexDirecta::MaybeLog();
	}
	TexAnt::InstallOnce();
	TexAnt::MaybeLog();
	TexNativa::MaybeLog();
	// (11-25c, KYTY_TEX_NATIVA) T# de una CTexture -> su imagen, por el MISMO camino que un draw (misma clave). Devuelve la
	// imagen o un id vacio.
	const auto resolve_ctexture = [&](uint64_t tex, uint64_t* address_out, uint64_t* size_out) -> ImageId {
		uint32_t dw[8];
		if (!TexAnt::ReadTSharp(tex, dw)) return ImageId {};
		ShaderRecompiler::IR::DescriptorValue value {};
		for (int i = 0; i < 8; i++) value.dwords[static_cast<size_t>(i)] = dw[i];
		value.dword_count     = 8;
		const auto descriptor = DecodeNativeDescriptor<ShaderTextureResource>(value);
		if (descriptor.IsNull()) return ImageId {};
		ShaderRecompiler::IR::ImageResource resource {};
		resource.resource_class = ShaderRecompiler::IR::ImageResourceClass::Sampled;
		resource.numeric_class  = Prospero::SampledTextureNumericClass(descriptor.Format());
		resource.read           = true;
		using Dim               = ShaderRecompiler::Decoder::ImageDimension;
		switch (descriptor.Type()) {
			case Prospero::ImageType::kColor2D: resource.dimension = Dim::Dim2D; break;
			case Prospero::ImageType::kColor2DArray: resource.dimension = Dim::Dim2DArray; break;
			default: resource.dimension = Dim::Unknown; break; // las nativas son 2D de una capa (sparseImage.cpp)
		}
		if (resource.dimension == Dim::Unknown || resource.numeric_class == Prospero::TextureNumericClass::Unsupported)
			return ImageId {};
		TexAntRender::g_in_pre = true;
		auto binding           = ResolveTextureUncached(resource, value);
		TexAntRender::g_in_pre = false;
		if (!binding.image_id || binding.desc.info.data.address == 0) return ImageId {};
		*address_out = binding.desc.info.data.address;
		*size_out    = binding.desc.info.data.size;
		return binding.image_id;
	};
	// (subida-carga, KYTY_SUBIDA_CARGA=1; local/subida-carga.h) En la pantalla de carga (el render ocioso): los bufferes que
	// el juego creo con sus datos (salida de CBuffer::Create 0x909460) y las texturas / arrays de pool que cargo (retorno de
	// 0x8fe750) se registran y suben YA, por el mismo camino que el draw del mundo (ObtainBuffer de lectura,
	// ResolveTextureUncached), con la vigilancia de siempre. Solo en el hilo de render propio (ni especulacion, ni grabador
	// de otro hilo, ni papel de trabajador), una vuelta cada 16 ms como mucho y <= KYTY_SUBIDA_CARGA_MS por vuelta.
	if (SubidaCarga::Cargando() && Role() == 0 && Spec::Current() == nullptr && CommandScheduler::ThreadRecorder() == nullptr &&
	    m_context.GetCommandScheduler().Active()) {
		static int64_t sc_last = 0;
		const int64_t  sc_t0   = TexAnt::NowUs();
		// (prepara-mapa, KYTY_PREPARA_MAPA=1: solo con ocio del hilo de render en el fotograma anterior, la mitad como mucho)
		int64_t sc_budget = 0;
		if (sc_t0 - sc_last >= 16000 && (sc_last = sc_t0, sc_budget = SubidaCarga::RoundBudgetUs()) > 0) {
			using LC = LiveCounters::Id;
			const uint64_t sc_bytes0 = LiveCounters::Value(LC::UploadBytes) + LiveCounters::Value(LC::AsyncImageBytes);
			static std::vector<SubidaCarga::Buf> sc_bufs;
			static std::vector<SubidaCarga::Tex> sc_texs;
			SubidaCarga::Tomar(sc_bufs, 512, sc_texs, 64);
			auto&  buffer_cache = m_context.GetBufferCache();
			size_t b = 0;
			for (; b < sc_bufs.size() && TexAnt::NowUs() - sc_t0 < sc_budget; b++) {
				const auto& it = sc_bufs[b];
				if (!Libs::LibKernel::Memory::IsFullyMapped(it.addr, it.bytes)) {
					SubidaCarga::c_fallos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				const auto obtained = buffer_cache.ObtainBuffer(it.addr, it.bytes, false);
				if (obtained.first == nullptr) {
					SubidaCarga::c_fallos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				SubidaCarga::c_buf_hechos.fetch_add(1, std::memory_order_relaxed);
				SubidaCarga::c_buf_bytes.fetch_add(it.bytes, std::memory_order_relaxed);
			}
			size_t t = 0;
			for (; t < sc_texs.size() && TexAnt::NowUs() - sc_t0 < sc_budget; t++) {
				const auto& it   = sc_texs[t];
				const uint64_t base = SubidaCarga::BaseT(it.t);
				// (Las de VirtualMemo son de KYTY_TEX_NATIVA: su propia cola.)
				if (base == 0 || (base >= TexAnt::kVmBegin && base < TexAnt::kVmEnd) ||
				    !Libs::LibKernel::Memory::IsFullyMapped(base, 0x1000)) {
					SubidaCarga::c_fallos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				ShaderRecompiler::IR::DescriptorValue value {};
				for (int i = 0; i < 8; i++) value.dwords[static_cast<size_t>(i)] = it.t[i];
				value.dword_count     = 8;
				const auto descriptor = DecodeNativeDescriptor<ShaderTextureResource>(value);
				if (descriptor.IsNull()) {
					SubidaCarga::c_fallos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				ShaderRecompiler::IR::ImageResource resource {};
				resource.resource_class = ShaderRecompiler::IR::ImageResourceClass::Sampled;
				resource.numeric_class  = Prospero::SampledTextureNumericClass(descriptor.Format());
				resource.read           = true;
				using Dim               = ShaderRecompiler::Decoder::ImageDimension;
				switch (descriptor.Type()) {
					case Prospero::ImageType::kColor2D: resource.dimension = Dim::Dim2D; break;
					case Prospero::ImageType::kColor2DArray: resource.dimension = Dim::Dim2DArray; break;
					case Prospero::ImageType::kColor3D: resource.dimension = Dim::Dim3D; break;
					case Prospero::ImageType::kCube:
						resource.dimension = Dim::Dim2DArray;
						resource.cube      = true;
						break;
					default: resource.dimension = Dim::Unknown; break;
				}
				if (resource.dimension == Dim::Unknown || resource.numeric_class == Prospero::TextureNumericClass::Unsupported) {
					SubidaCarga::c_fallos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				TexAntRender::g_in_pre = true;
				const auto binding     = ResolveTextureUncached(resource, value);
				TexAntRender::g_in_pre = false;
				if (!binding.image_id || binding.desc.info.data.address == 0) {
					SubidaCarga::c_fallos.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				(it.array ? SubidaCarga::c_arr_hechos : SubidaCarga::c_tex_hechas).fetch_add(1, std::memory_order_relaxed);
				(it.array ? SubidaCarga::c_arr_bytes : SubidaCarga::c_tex_bytes)
				    .fetch_add(binding.desc.info.data.size, std::memory_order_relaxed);
			}
			SubidaCarga::Devolver(sc_bufs, b, sc_texs, t);
			const uint64_t sc_bytes1 = LiveCounters::Value(LC::UploadBytes) + LiveCounters::Value(LC::AsyncImageBytes);
			SubidaCarga::c_bytes_subidos.fetch_add(sc_bytes1 - sc_bytes0, std::memory_order_relaxed);
			SubidaCarga::c_vueltas.fetch_add(1, std::memory_order_relaxed);
			SubidaCarga::c_render_us.fetch_add(static_cast<uint64_t>(TexAnt::NowUs() - sc_t0), std::memory_order_relaxed);
			SubidaCarga::g_drain_us_total.fetch_add(static_cast<uint64_t>(TexAnt::NowUs() - sc_t0), std::memory_order_relaxed);
			SubidaCarga::g_drain_rounds_total.fetch_add(1, std::memory_order_relaxed);
		}
	}
	// (11-25e) Presupuesto POR FOTOGRAMA (ventana de 16 ms) comun a la creacion urgente y a la anticipada. Antes cada una
	// tenia 2 ms por LLAMADA y se llama antes de cada draw (~1700 por fotograma): en carga de zona sumaban decenas de ms en
	// un fotograma (log 20261125-101818: render 2108 ms, max 35 ms una vuelta; SLOW Frame 51 -> 116 con queue_run/cpu
	// ~22 ms). Ahora <= KYTY_TEX_NATIVA_PRE_US (por defecto 1500 us) por ventana; lo que no cabe sigue en su cola (los
	// trozos que lleguen antes van por su camino normal: nada se pierde ni queda negro).
	static const int64_t pre_budget_us = [] {
		const char*     v = std::getenv("KYTY_TEX_NATIVA_PRE_US");
		const long long n = v != nullptr ? std::strtoll(v, nullptr, 10) : 1500;
		return static_cast<int64_t>(n > 0 ? n : 1500);
	}();
	static int64_t pre_win_start = 0, pre_win_used = 0;
	{
		const int64_t now_w = TexAnt::NowUs();
		if (now_w - pre_win_start >= 16000) {
			pre_win_start = now_w;
			pre_win_used  = 0;
		}
	}
	const auto pre_left = [&]() -> int64_t { return pre_budget_us - pre_win_used; };
	// (11-25d) Creacion URGENTE (tex-nativa.h, Urgente): un trozo de 0x901330 espera en el hilo del juego a la imagen de SU
	// CTexture. Se atiende en cada llamada (antes de cada draw), sin puerta de tiempo ni tope: cada peticion es una CTexture
	// con un trozo ya en camino, y el hilo del juego esta parado hasta la respuesta.
	if (TexNativa::On() && pre_left() > 0 && TexNativa::g_urgent.load(std::memory_order_acquire)) {
		static std::vector<std::shared_ptr<TexNativa::Urgente>> urgent;
		TexNativa::TakeUrgent(urgent);
		const int64_t t0 = TexAnt::NowUs();
		auto&         texture_cache = m_context.GetTextureCache();
		// (cov1) <= 2 ms por vuelta (log 090852: una vuelta de 60,9 ms en el hilo de render); lo que no cabe, a la cola otra vez.
		size_t done_u = 0;
		const int64_t lim_u = pre_left();
		for (; done_u < urgent.size() && TexAnt::NowUs() - t0 < lim_u; done_u++) {
			const auto& r       = urgent[done_u];
			uint64_t    address = 0, size = 0;
			TexNativa::t_neg_origen = 2; // (NEGRAS-LOG)
			const auto  id      = resolve_ctexture(r->tex, &address, &size);
			TexNativa::t_neg_origen = 0;
			if (id) {
				TexAntRender::PrePut(texture_cache, address, id);
				TexNativa::c_pre_made.fetch_add(1, std::memory_order_relaxed);
				TexNativa::MarkMade(r->tex);
			}
			TexNativa::Responder(r, static_cast<bool>(id));
		}
		if (done_u < urgent.size()) {
			std::lock_guard<std::mutex> lock(TexNativa::UMutex());
			auto& q = TexNativa::UQueue();
			q.insert(q.begin(), urgent.begin() + static_cast<std::ptrdiff_t>(done_u), urgent.end());
			TexNativa::g_urgent.store(true, std::memory_order_release);
		}
		urgent.clear();
		const auto dt = static_cast<uint64_t>(TexAnt::NowUs() - t0);
		pre_win_used += static_cast<int64_t>(dt);
		TexNativa::c_pre_us.fetch_add(dt, std::memory_order_relaxed);
		if (dt > TexNativa::c_pre_max_us.load(std::memory_order_relaxed)) TexNativa::c_pre_max_us.store(dt, std::memory_order_relaxed);
	}
	TexAntRender::PrePurge();
	// (11-25c) Las CTexture nativas: su imagen dispersa (sin memoria ligada) se crea en cuanto el juego crea la CTexture
	// (FTextureFactory 0x901240 pide sus trozos justo despues de 0x8fe750), sin edad minima ni tope de bytes, <= 2 ms por
	// vuelta, una vuelta cada 1 ms como mucho. El trozo que llega encuentra la imagen y va directo a la VRAM.
	if (TexNativa::On() && pre_left() > 0 && TexNativa::g_create_pending.load(std::memory_order_acquire)) {
		static int64_t pre_last = 0;
		const int64_t  t0       = TexAnt::NowUs();
		// (cov1) Sin puerta de 1 ms: la cola se mira antes de cada draw (con la cola vacia no se llega aqui) para que la
		// imagen exista antes que el trozo (el tope de 2 ms por vuelta se mantiene).
		if (t0 - pre_last >= 0) {
			pre_last = t0;
			std::vector<uint64_t> todo;
			{
				std::lock_guard<std::mutex> lock(TexNativa::CreateMutex());
				todo.swap(TexNativa::CreateQueue());
				TexNativa::g_create_pending.store(false, std::memory_order_release);
			}
			auto&  texture_cache = m_context.GetTextureCache();
			size_t done          = 0;
			const int64_t lim_c = pre_left();
			for (; done < todo.size() && TexAnt::NowUs() - t0 < lim_c; done++) {
				uint64_t   address = 0, size = 0;
				TexNativa::t_neg_origen = 1; // (NEGRAS-LOG)
				const auto id      = resolve_ctexture(todo[done], &address, &size);
				TexNativa::t_neg_origen = 0;
				if (!id) {
					TexNativa::c_pre_bad.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				TexAntRender::PrePut(texture_cache, address, id);
				TexNativa::c_pre_made.fetch_add(1, std::memory_order_relaxed);
				TexNativa::MarkMade(todo[done]);
				if (auto* image = texture_cache.TryGetImage(id); image != nullptr && texture_cache.IsNativeSparse(*image))
					TexNativa::c_pre_native.fetch_add(1, std::memory_order_relaxed);
			}
			if (done < todo.size()) {
				std::lock_guard<std::mutex> lock(TexNativa::CreateMutex());
				auto&                       q = TexNativa::CreateQueue();
				q.insert(q.begin(), todo.begin() + static_cast<std::ptrdiff_t>(done), todo.end());
				TexNativa::g_create_pending.store(true, std::memory_order_release);
			}
			const auto dt = static_cast<uint64_t>(TexAnt::NowUs() - t0);
			pre_win_used += static_cast<int64_t>(dt);
			TexNativa::c_pre_us.fetch_add(dt, std::memory_order_relaxed);
			if (dt > TexNativa::c_pre_max_us.load(std::memory_order_relaxed)) TexNativa::c_pre_max_us.store(dt, std::memory_order_relaxed);
		}
	}
	if (!TexAnt::g_pending.load(std::memory_order_acquire) || TexAnt::g_disabled.load(std::memory_order_relaxed)) return;
	static int64_t last = 0;
	const int64_t  start = TexAnt::NowUs();
	// (etapa1d) Una vez por fotograma como mucho (16 ms), <= 1 ms cada vez y <= 64 MB/s creados.
	if (start - last < 16000) return;
	last = start;
	// (P3) Presupuesto adaptativo: en carga de zona la cola crece a cientos de CTexture y 1 ms / 64 MB/s no llegaba (el
	// draw las creaba todas de golpe: fotograma de 971 ms, full_upload_bytes 405 MB, image_init 164 ms). Con cola >= 32:
	// hasta 4 ms por fotograma y 512 MB/s; si no, lo de antes. KYTY_TEX_ANT_US / KYTY_TEX_ANT_MBS fijan el alto (0 = como antes).
	static const int64_t  burst_us = [] {
		const char* v = std::getenv("KYTY_TEX_ANT_US");
		return v != nullptr ? static_cast<int64_t>(std::strtoll(v, nullptr, 10)) : int64_t {4000};
	}();
	static const uint64_t burst_bytes = [] {
		const char* v = std::getenv("KYTY_TEX_ANT_MBS");
		return (v != nullptr ? static_cast<uint64_t>(std::strtoull(v, nullptr, 10)) : uint64_t {512}) << 20u;
	}();
	static bool     burst     = false;
	const int64_t   budget_us = burst && burst_us > 1000 ? burst_us : 1000;
	const uint64_t  cap_bytes = burst && burst_bytes > (64ull << 20u) ? burst_bytes : (64ull << 20u);
	static int64_t  win_start = 0;
	static uint64_t win_bytes = 0;
	if (start - win_start >= 1000000) { win_start = start; win_bytes = 0; }
	if (win_bytes >= cap_bytes) return;
	std::vector<TexAnt::Item> ready;
	{
		std::lock_guard<std::mutex> lock(TexAnt::QMutex());
		auto&                       q = TexAnt::Queue();
		burst                         = q.size() >= 32; // (P3) para la proxima vuelta
		size_t                      keep = 0;
		for (auto& it: q) {
			if (start - it.t_us >= 20000 && ready.size() < 256) ready.push_back(it);
			else q[keep++] = it;
		}
		q.resize(keep);
		TexAnt::g_pending.store(!q.empty(), std::memory_order_release);
	}
	auto&  texture_cache = m_context.GetTextureCache();
	auto&  pre_map       = TexAntRender::PreMap();
	size_t done          = 0;
	for (; done < ready.size(); done++) {
		if (TexAnt::NowUs() - start >= budget_us || win_bytes >= cap_bytes) break; // (P3)
		uint32_t dw[8];
		if (!TexAnt::ReadTSharp(ready[done].tex, dw)) {
			TexAnt::c_bad.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		ShaderRecompiler::IR::DescriptorValue value {};
		for (int i = 0; i < 8; i++) value.dwords[static_cast<size_t>(i)] = dw[i];
		value.dword_count = 8;
		// (etapa1d) La misma CTexture con el mismo T# ya se resolvio: no se vuelve a crear (era la fuente de duplicadas).
		{
			static std::unordered_map<uint64_t, uint64_t> seen;
			uint64_t h = 1469598103934665603ull;
			for (int i = 0; i < 8; i++) h = (h ^ dw[i]) * 1099511628211ull;
			auto [it_seen, fresh] = seen.try_emplace(ready[done].tex, h);
			if (!fresh && it_seen->second == h) {
				TexAnt::c_skip_same.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			it_seen->second = h;
			if (seen.size() > 200000) seen.clear();
		}
		const auto descriptor = DecodeNativeDescriptor<ShaderTextureResource>(value);
		if (descriptor.IsNull()) {
			TexAnt::c_bad.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		ShaderRecompiler::IR::ImageResource resource {};
		resource.resource_class = ShaderRecompiler::IR::ImageResourceClass::Sampled;
		resource.numeric_class  = Prospero::SampledTextureNumericClass(descriptor.Format());
		resource.read           = true;
		using Dim = ShaderRecompiler::Decoder::ImageDimension;
		switch (descriptor.Type()) {
			case Prospero::ImageType::kColor1D: resource.dimension = Dim::Dim1D; break;
			case Prospero::ImageType::kColor1DArray: resource.dimension = Dim::Dim1DArray; break;
			case Prospero::ImageType::kColor2D: resource.dimension = Dim::Dim2D; break;
			case Prospero::ImageType::kColor2DArray: resource.dimension = Dim::Dim2DArray; break;
			case Prospero::ImageType::kColor3D: resource.dimension = Dim::Dim3D; break;
			case Prospero::ImageType::kCube:
				resource.dimension = Dim::Dim2DArray;
				resource.cube      = true;
				break;
			default: resource.dimension = Dim::Unknown; break; // MSAA y otros: no
		}
		if (resource.dimension == Dim::Unknown ||
		    resource.numeric_class == Prospero::TextureNumericClass::Unsupported) {
			TexAnt::c_bad.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		TexAntRender::g_in_pre = true;
		auto binding           = ResolveTextureUncached(resource, value);
		TexAntRender::g_in_pre = false;
		const uint64_t address = binding.desc.info.data.address;
		if (!binding.image_id || address == 0) {
			TexAnt::c_bad.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		if (auto it = pre_map.find(address); it != pre_map.end() && !TexAntRender::PreSame(texture_cache, it->second, binding.image_id) &&
		                                      texture_cache.TryGetImage(it->second.id) != nullptr) {
			TexAnt::c_dup.fetch_add(1, std::memory_order_relaxed);
		}
		TexAntRender::PrePut(texture_cache, address, binding.image_id);
		TexAnt::c_created.fetch_add(1, std::memory_order_relaxed);
		TexAnt::c_created_bytes.fetch_add(binding.desc.info.data.size, std::memory_order_relaxed);
		win_bytes += binding.desc.info.data.size;
	}
	TexAnt::c_render_us.fetch_add(static_cast<uint64_t>(TexAnt::NowUs() - start), std::memory_order_relaxed);
	if (done < ready.size()) {
		std::lock_guard<std::mutex> lock(TexAnt::QMutex());
		auto&                       q = TexAnt::Queue();
		q.insert(q.end(), ready.begin() + static_cast<std::ptrdiff_t>(done), ready.end());
		TexAnt::g_pending.store(true, std::memory_order_release);
	}
	// Seguridad: si los draws no usan lo creado antes (otra clave, p. ej. vistas del pool), se deja de crear para no gastar
	// (etapa1c: 400 desactivaba antes de que el draw llegara a usarlas: log 210417, 143 usadas despues) VRAM: 3000 o mas creadas y menos de 1 de cada 10 usadas.
	const uint64_t created = TexAnt::c_created.load(std::memory_order_relaxed);
	if (created >= 3000 && TexAnt::c_used.load(std::memory_order_relaxed) * 10 < created &&
	    !TexAnt::g_disabled.exchange(true)) {
		std::printf("[anticipada] desactivada: de %llu creadas el draw solo uso %llu (la clave del draw es otra)\n",
		            static_cast<unsigned long long>(created),
		            static_cast<unsigned long long>(TexAnt::c_used.load(std::memory_order_relaxed)));
		std::fflush(stdout);
	}
}

TextureBinding RenderExecutor::ResolveTexture(const ShaderRecompiler::IR::ImageResource&   resource,
                                              const ShaderRecompiler::IR::DescriptorValue& value) {
	if (resource.written || resource.atomic || resource.depth_compare ||
	    resource.resource_class != ShaderRecompiler::IR::ImageResourceClass::Sampled) {
		return ResolveTextureUncached(resource, value);
	}
	if (!m_texture_resolve_cache) {
		m_texture_resolve_cache = std::make_shared<TextureResolveCache>();
	}
	const uint64_t hash        = TextureResolveHash(resource, value);
	auto&          entry       = m_texture_resolve_cache->entries[(hash ^ (hash >> 32u)) & 4095u];
	auto&          cache       = m_context.GetTextureCache();
	const bool     key_matches = entry.epoch && entry.value == value && entry.resource == resource;
	const uint64_t old_epoch   = entry.epoch;
	if (key_matches &&
	    cache.TryReuseSampledImage(entry.binding.image_id, entry.binding.desc, entry.epoch)) {
		if (CacheMt::Mode() != 0 && entry.epoch != old_epoch /*<MT-EJ*/ || (CacheMt::Mode() != 0 && !DescMtPublicada(hash, entry.value, entry.resource, entry.epoch)) /*MT-EJ>*/) // (desc-mt: la prueba paso a la epoca actual)
			DescMtPublishTexture(hash, entry.value, entry.resource, entry.binding, entry.epoch);
		return entry.binding;
	}
	auto epoch  = cache.ResolutionEpoch();
	auto result = ResolveTextureUncached(resource, value);
	// Discovery may insert/merge an owner. Publish only after a lookup with stable identity.
	if (cache.TryReuseSampledImage(result.image_id, result.desc, epoch)) {
		entry = {value, resource, result, epoch};
		if (CacheMt::Mode() != 0) DescMtPublishTexture(hash, value, resource, result, epoch);
	}
	return result;
}

// (16/12, desc-mt) Hilo de render: el hueco de `hash` ya tiene esta entrada (si no, se vuelve a publicar). // [MT-EJECUTA]
bool RenderExecutor::DescMtPublicada(uint64_t hash, const ShaderRecompiler::IR::DescriptorValue& value, // [MT-EJECUTA]
                                     const ShaderRecompiler::IR::ImageResource& resource, uint64_t epoch) const { // [MT-EJECUTA]
	const ::MtCoste::Mide mc(::MtCoste::DescComprueba); // (int-weave-c) [MT-EJECUTA]
	const auto* state = m_desc_mt.load(std::memory_order_acquire); // [MT-EJECUTA]
	if (state == nullptr) return false; // [MT-EJECUTA]
	const auto* e = state->tex_own[DescMtState::Hueco(hash)].get(); // (solo el render la escribe) // [MT-EJECUTA]
	return e != nullptr && e->epoch == epoch && e->value == value && e->resource == resource; // [MT-EJECUTA]
} // [MT-EJECUTA]
// (desc-mt) Hilo de render: publica la entrada (copia inmutable) del hueco de `hash`.
void RenderExecutor::DescMtPublishTexture(uint64_t hash, const ShaderRecompiler::IR::DescriptorValue& value,
                                          const ShaderRecompiler::IR::ImageResource& resource,
                                          const TextureBinding& binding, uint64_t epoch) {
	const ::MtCoste::Mide mc(::MtCoste::DescPublica); // (int-weave-c) [MT-EJECUTA]
	auto* state = m_desc_mt.load(std::memory_order_acquire);
	if (state == nullptr) {
		m_desc_mt_owner = std::make_shared<DescMtState>();
		state           = m_desc_mt_owner.get();
		m_desc_mt.store(state, std::memory_order_seq_cst);
	}
	auto  fresh = std::make_unique<const DescMtState::TexEntry>(DescMtState::TexEntry {value, resource, binding, epoch});
	{ // (16/12) por hueco propio: la anterior del hueco a las retiradas // [MT-EJECUTA]
		const size_t h = DescMtState::Hueco(hash); // [MT-EJECUTA]
		(void)state->tex[h].exchange(fresh.get(), std::memory_order_seq_cst); // [MT-EJECUTA]
		if (state->tex_own[h]) state->tex_retired.Retira(std::move(state->tex_own[h])); // [MT-EJECUTA]
		state->tex_own[h] = std::move(fresh); // [MT-EJECUTA]
		if (state->tex_retired.size() >= 1024) state->tex_retired.Recoge([&] { return state->readers.load(std::memory_order_seq_cst) == 0; }); // [MT-EJECUTA]
		return; // [MT-EJECUTA]
	} // [MT-EJECUTA]
	auto& slot  = state->tex[(hash ^ (hash >> 32u)) & 4095u];
	const DescMtState::TexEntry* old = slot.exchange(fresh.get(), std::memory_order_seq_cst);
	state->tex_live.push_back(std::move(fresh));
	if (old != nullptr) { // (pasa de las vivas a las retiradas)
		auto it = std::find_if(state->tex_live.begin(), state->tex_live.end(),
		                       [old](const auto& p) { return p.get() == old; });
		if (it != state->tex_live.end()) {
			state->tex_retired.Retira(std::move(*it));
			*it = std::move(state->tex_live.back());
			state->tex_live.pop_back();
		}
	}
	// Ningun lector dentro: ninguno puede tener ya una retirada (las quito de los huecos antes de esta lectura).
	if (state->tex_retired.size() >= 1024)
		state->tex_retired.Recoge([&] { return state->readers.load(std::memory_order_seq_cst) == 0; });
}

bool RenderExecutor::ResolveTextureMt(const ShaderRecompiler::IR::ImageResource&   resource,
                                      const ShaderRecompiler::IR::DescriptorValue& value, TextureBinding& out, bool paginas,
                                      int* why) const {
	const auto no = [why](int w) {
		if (why != nullptr) *why = w;
		return false;
	};
	if (CacheMt::Mode() == 0 || resource.written || resource.atomic || resource.depth_compare ||
	    resource.resource_class != ShaderRecompiler::IR::ImageResourceClass::Sampled)
		return no(1);
	const auto*               state = m_desc_mt.load(std::memory_order_seq_cst);
	const DescMtState::Reader reader(state);
	if (state == nullptr) return no(2);
	const uint64_t hash = TextureResolveHash(resource, value);
	const auto*    e    = state->tex[(hash ^ (hash >> 32u)) & /*<MT-EJ*/ (0xffffu | /*MT-EJ>*/ 4095u /*<MT-EJ*/ ) /*MT-EJ>*/].load(std::memory_order_seq_cst);
	if (e == nullptr || !(e->value == value) || !(e->resource == resource)) return no(3);
	vk::ImageLayout layout = vk::ImageLayout::eUndefined;
	if (const int r = m_context.GetTextureCache().PeekSampledImageMt(e->binding.image_id, e->binding.desc, e->epoch, layout,
	                                                                 paginas);
	    r != 1)
		return no(r == 2 ? 4 : 5);
	out        = e->binding;
	out.layout = layout;
	return true;
}

bool RenderExecutor::ResolveTextureDescT(const ShaderRecompiler::IR::ImageResource&   resource,
                                         const ShaderRecompiler::IR::DescriptorValue& value, TextureCache::ImageDesc& desc,
                                         uint32_t& motivo) const {
	if (resource.written || resource.atomic || resource.depth_compare ||
	    resource.resource_class != ShaderRecompiler::IR::ImageResourceClass::Sampled) {
		motivo = 1;
		return false;
	}
	motivo            = 2;
	// (seq_cst, como la Seccion: la carga del hueco va despues de abrirla y la retirada despues de quitarlo del hueco.)
	const auto* state = m_desc_mt.load(std::memory_order_seq_cst);
	if (state == nullptr) return false;
	const uint64_t hash = TextureResolveHash(resource, value);
	const auto*    e    = state->tex[(hash ^ (hash >> 32u)) & /*<MT-EJ*/ (0xffffu | /*MT-EJ>*/ 4095u /*<MT-EJ*/ ) /*MT-EJ>*/].load(std::memory_order_seq_cst);
	if (e == nullptr || !(e->value == value) || !(e->resource == resource)) return false;
	desc   = e->binding.desc;
	motivo = 0;
	return true;
}

// (int-cachet, docs §41) T: el hueco de desc-mt del T#, con la misma carga seq_cst que ResolveTextureDescT. // [MT-EJECUTA]
uint32_t RenderExecutor::DiagnosticaTexturaT(const ShaderRecompiler::IR::ImageResource&   resource, // [MT-EJECUTA]
                                             const ShaderRecompiler::IR::DescriptorValue& value) const { // [MT-EJECUTA]
	const auto* state = m_desc_mt.load(std::memory_order_seq_cst); // [MT-EJECUTA]
	if (state == nullptr) return 0; // [MT-EJECUTA]
	const uint64_t hash = TextureResolveHash(resource, value); // [MT-EJECUTA]
	const auto*    e    = state->tex[DescMtState::Hueco(hash)].load(std::memory_order_seq_cst); // [MT-EJECUTA]
	if (e == nullptr) return 1; // [MT-EJECUTA]
	return e->value == value && e->resource == resource ? 3 : 2; // [MT-EJECUTA]
} // [MT-EJECUTA]
TextureBinding RenderExecutor::ResolveTextureUncached(
    const ShaderRecompiler::IR::ImageResource& resource,
    const ShaderRecompiler::IR::DescriptorValue& value) {
	auto descriptor = DecodeNativeDescriptor<ShaderTextureResource>(value);
	const bool storage = resource.written;
	if (storage) {
		ValidateStorageImageResource(resource);
	}

	auto& texture_cache = m_context.GetTextureCache();
	if (descriptor.IsNull()) {
		auto       desc = NullTextureDesc(resource, storage ? TextureCache::BindingType::Storage
		                                                    : TextureCache::BindingType::Texture);
		const auto id   = texture_cache.FindImage(desc);
		return {id, nullptr, std::move(desc)};
	}

	const auto address      = descriptor.Base40();
	if (DsNativoSombras::Mode() == 2) // (solo el T# ya descodificado: memoria del host)
		DsNativoSombras::NoteTextureRead(address, descriptor.fields, storage);
	const auto width        = static_cast<uint32_t>(descriptor.Width5()) + 1u;
	const auto height       = static_cast<uint32_t>(descriptor.Height5()) + 1u;
	const auto base_level   = descriptor.BaseLevel();
	const auto last_level   = descriptor.LastLevel();
	const auto type         = TextureType(descriptor);
	const bool multisampled = IsMultisampledTexture(type);
	const auto max_mip      = resource.r128 ? last_level : descriptor.MaxMip();
	const auto levels       = multisampled ? 1u : static_cast<uint32_t>(max_mip) + 1u;
	const bool dynamic_storage =
	    storage && resource.mip_mode == ShaderRecompiler::IR::ImageMipMode::DynamicStorage;
	const auto view_last_level =
	    !multisampled && !dynamic_storage ? std::min(last_level, max_mip) : last_level;
	const auto tile       = descriptor.TileMode();
	const bool depth_tile = tile == Prospero::TileMode::kDepth;
	const bool msaa_tile  = depth_tile || tile == Prospero::TileMode::kRenderTarget;
	const bool msaa_array = type == Prospero::ImageType::kColor2DMsaaArray;
	// A stale descriptor in a slot the shader does not sample (seen while a level loads) can be
	// invalid; it is bound as a null image like an unrepresentable one. A storage view loses its writes
	// that way, which beats the game ending over one binding (they exited before).
	const auto bind_null = [&](const std::string& report) -> TextureBinding {
		if (m_unrepresentable_textures.insert(address).second) {
			if (storage) {
				std::printf("TextureCache: %s, storage view bound as null\n", report.c_str());
				std::fflush(stdout);
			}
			LOGF("TextureCache: %s, bound as null\n", report.c_str());
		}
		auto       desc = NullTextureDesc(resource, storage ? TextureCache::BindingType::Storage
		                                                    : TextureCache::BindingType::Texture);
		const auto id   = texture_cache.FindImage(desc);
		return {id, nullptr, std::move(desc)};
	};
	if ((!multisampled && (base_level > view_last_level || view_last_level >= levels)) ||
	    (multisampled &&
	     (base_level != 0 || last_level == 0 || last_level > 3 || max_mip != last_level ||
	      !msaa_tile || (descriptor.MsaaDepth() && !depth_tile) ||
	      (!msaa_array && (descriptor.Depth() != 0 || descriptor.BaseArray5() != 0))))) {
		return bind_null(fmt::format(
		    "unsupported texture mip view: base={} last={} levels={} max={} type={} tile={} class={} "
		    "numeric={} dimension={} mip_mode={} read={} written={} addr=0x{:016x} "
		    "dwords={:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x}",
		    base_level, last_level, levels, descriptor.MaxMip(), static_cast<uint32_t>(descriptor.Type()),
		    static_cast<uint32_t>(tile), static_cast<uint32_t>(resource.resource_class),
		    static_cast<uint32_t>(resource.numeric_class), static_cast<uint32_t>(resource.dimension),
		    static_cast<uint32_t>(resource.mip_mode), resource.read, resource.written, address,
		    descriptor.fields[0], descriptor.fields[1], descriptor.fields[2], descriptor.fields[3],
		    descriptor.fields[4], descriptor.fields[5], descriptor.fields[6], descriptor.fields[7]));
	}
	const auto samples = multisampled ? 1u << last_level : 1u;
	const auto view_levels =
	    multisampled ? 1u : static_cast<uint32_t>(view_last_level - base_level) + 1u;
	const auto depth          = static_cast<uint32_t>(descriptor.Depth()) + 1u;
	const auto format         = descriptor.Format();
	const auto surface_format = TextureGetSurfaceFormatInfo(format);
	const bool shader_conversion =
	    surface_format.conversion_format != Prospero::BufferFormat::kInvalid;
	const bool sampled_numeric_class =
	    storage || resource.numeric_class == Prospero::SampledTextureNumericClass(format);
	if (!storage && resource.resource_class == ShaderRecompiler::IR::ImageResourceClass::Sampled &&
	    !sampled_numeric_class) {
		EXIT("sampled image numeric class mismatch: numeric=%u format=%u addr=0x%016" PRIx64 "\n",
		     static_cast<uint32_t>(resource.numeric_class), static_cast<uint32_t>(format), address);
	}

	const bool    volume       = type == Prospero::ImageType::kColor3D;
	const bool    layered      = type == Prospero::ImageType::kColor1DArray ||
	                             type == Prospero::ImageType::kColor2DArray ||
	                             type == Prospero::ImageType::kColor2DMsaaArray;
	const auto    image_layers = layered ? depth : 1u;
	uint32_t      pitch        = 0;
	TileSizeAlign size {};
	const auto& limits    = m_context.GetGraphics().GetPhysicalDeviceProperties().limits;
	const char* rejection = nullptr;
	// (An array of more layers than the GPU's images hold may still have a view of few enough: HoldLayerRange, below.
	// The game's texture pools pass NVIDIA's 2048 once enough has streamed in, and their views were null images.)
	if (volume && depth > limits.maxImageDimension3D) {
		rejection = "exceeds host image limits";
	} else if (multisampled) {
		const auto bytes = Prospero::NumBytesPerElement(format);
		pitch            = depth_tile ? TileGetDepthPitch(width, bytes, last_level)
		                              : TileGetRenderTargetPitch(width, bytes, last_level);
		if (pitch == 0 || !TileGetRenderTargetSize(width, height, pitch, bytes, size, last_level) ||
		    size.size > UINT32_MAX / image_layers) {
			EXIT("unsupported multisample texture layout\n");
		}
		size.size *= image_layers;
	} else if (TileTextureElementLayout element {}; !TileGetTextureElementLayout(format, element)) {
		// A stale descriptor (a compute pass while Latria loaded, format 129) has no layout to size.
		rejection = "format without a texel layout";
	} else if (TileSurfaceLayout probe {};
	           tile != Prospero::TileMode::kLinear &&
	           !TileGetTiledTextureLayout({format, tile, volume ? TileSurfaceDimension::Dim3D : TileSurfaceDimension::Dim2D,
	                                       width, height, volume ? depth : 1u, levels, 1u},
	                                      probe)) {
		// No layout for the shape in its tiling: TileGetTextureTotalSize would end the emulator (10-15, a Nexus walk: an
		// indirect dispatch's texture of format 128, tile 27, 68x1; the same 67-68x1 tile 27 shape as 10-13's format 182).
		rejection = "tiling without a layout";
	} else {
		pitch = TileGetTexturePitch(format, width, tile);
		if (!TileGetTextureTotalSize(format, width, height, volume ? depth : image_layers, levels,
		                             tile, volume, size)) {
			rejection = "footprint exceeds 32 bits";
		}
	}
	if (rejection != nullptr) {
		const auto report = fmt::format(
		    "unrepresentable texture ({}): {}x{} depth={} layers={} levels={} format={} tile={} "
		    "type={} base_array={} array_pitch={} max_mip={} kind={} dimension={} source={} "
		    "first_use_pc=0x{:08x} indirect_root={} addr=0x{:016x} "
		    "dwords={:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x}",
		    rejection, width, height, depth, image_layers, levels, static_cast<uint32_t>(format),
		    static_cast<uint32_t>(tile), static_cast<uint32_t>(type), descriptor.BaseArray5(),
		    descriptor.ArrayPitch(), descriptor.MaxMip(), static_cast<uint32_t>(resource.resource_class),
		    static_cast<uint32_t>(resource.dimension), resource.source, resource.first_use_pc,
		    resource.indirect_root, address, descriptor.fields[0], descriptor.fields[1],
		    descriptor.fields[2], descriptor.fields[3], descriptor.fields[4], descriptor.fields[5],
		    descriptor.fields[6], descriptor.fields[7]);
		return bind_null(report);
	}
	if (tile == Prospero::TileMode::kDepth && m_depth_tiled_reports.insert(address).second) {
		LOGF("TextureCache: depth-tiled sampled view: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " %ux%u depth=%u layers=%u levels=%u format=%u type=%u base_array=%u kind=%u"
		     " storage=%d dwords=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x\n",
		     address, static_cast<uint64_t>(size.size), width, height, depth, image_layers, levels,
		     static_cast<uint32_t>(format), static_cast<uint32_t>(type), descriptor.BaseArray5(),
		     static_cast<uint32_t>(resource.resource_class), storage ? 1 : 0, descriptor.fields[0],
		     descriptor.fields[1], descriptor.fields[2], descriptor.fields[3], descriptor.fields[4],
		     descriptor.fields[5], descriptor.fields[6], descriptor.fields[7]);
	}
	if (size.size == 0 || size.align == 0 ||
	    (address & (static_cast<uint64_t>(size.align) - 1u)) != 0) {
		// A sampled view whose guest address misses the alignment the tile table
		// asks for cannot be described. Storage views carry compute results back,
		// so they still have to be exact and keep aborting; a sampled view can
		// degrade the same way an unrepresentable one already does, which keeps
		// the emulator running instead of killing the session.
		if (storage) {
			return bind_null(fmt::format("misaligned storage view addr=0x{:016x} size=0x{:x} align=0x{:x}", address,
			                             static_cast<uint64_t>(size.size), static_cast<uint64_t>(size.align)));
		}
		if (m_unrepresentable_textures.insert(address).second) {
			LOGF("TextureCache: misaligned sampled view addr=0x%016" PRIx64
			     " size=0x%016" PRIx64 " align=0x%016" PRIx64 ", bound as null\n",
			     address, static_cast<uint64_t>(size.size),
			     static_cast<uint64_t>(size.align));
		}
		auto       desc = NullTextureDesc(resource, TextureCache::BindingType::Texture);
		const auto id   = texture_cache.FindImage(desc);
		return {id, nullptr, std::move(desc)};
	}
	if (storage) {
		if (auto report = StorageTextureReport(resource, descriptor, size.size); !report.empty()) {
			return bind_null(report);
		}
	}

	auto pixel_format = surface_format.vk_format;
	if (resource.depth_compare) {
		if (const auto* depth_format = FindGuestDepthFormatPolicy(format)) {
			pixel_format = depth_format->depth_attachment_format;
		}
	}
	const auto storage_view_format = storage && format == Prospero::BufferFormat::k32SInt
	                                     ? vk::Format::eR32Uint
	                                     : SrgbStorageViewFormat(pixel_format);
	const auto view_format         = storage && storage_view_format != vk::Format::eUndefined
	                                     ? storage_view_format
	                                     : pixel_format;
	const auto block_bytes         = Prospero::BlockCompressedBytesPerBlock(format);
	// (A descriptor of no guest memory, which the texture cache would stop the emulator over: once in a 1-1 walk a
	// normal-path indirect draw's T# held 0x503f80000000.)
	if (address >= TRACKER_ADDRESS_SIZE || size.size > TRACKER_ADDRESS_SIZE - address) {
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
			std::printf("TextureCache: texture data outside guest memory addr=0x%llx size=0x%llx, bound as null\n",
			            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size.size));
		return bind_null(fmt::format("texture data outside guest memory: addr=0x{:x} size=0x{:x} "
		                             "dwords={:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x},{:08x}",
		                             address, static_cast<uint64_t>(size.size), descriptor.fields[0], descriptor.fields[1],
		                             descriptor.fields[2], descriptor.fields[3], descriptor.fields[4], descriptor.fields[5],
		                             descriptor.fields[6], descriptor.fields[7]));
	}
	TextureCache::ImageDesc desc {};
	desc.info.data         = {address, size.size};
	desc.info.pixel_format = pixel_format;
	desc.info.guest_format = format;
	desc.info.type         = TextureBaseType(type);
	desc.info.extent       = {width, height, volume ? depth : 1u};
	desc.info.resources    = {levels, image_layers};
	desc.info.pitch        = pitch;
	desc.info.bytes_per_block =
	    block_bytes != 0 ? block_bytes : Prospero::NumBytesPerElement(format);
	desc.info.samples   = samples;
	desc.info.tile_mode = tile;
	if (!resource.r128 && descriptor.MetaCompress() && tile != Prospero::TileMode::kDepth &&
	    !desc.info.IsDepth()) {
		TileSizeAlign metadata_size {};
		(void)TileGetDccSize(width, height, volume ? depth : image_layers,
		                     desc.info.bytes_per_block, levels, tile, metadata_size,
		                     std::countr_zero(samples));
		desc.info.metadata.kind          = ImageMetadataKind::Dcc;
		desc.info.metadata.range         = {descriptor.MetaAddr() << 8u, metadata_size.size};
		desc.info.metadata.dcc_alpha_msb = descriptor.DccAlphaPos();
		const auto& meta                 = desc.info.metadata.range;
		if (meta.address == 0 || meta.address >= TRACKER_ADDRESS_SIZE ||
		    meta.size > TRACKER_ADDRESS_SIZE - meta.address) {
			return bind_null(fmt::format("DCC metadata outside guest memory: meta=0x{:x} size=0x{:x} "
			                             "addr=0x{:016x}",
			                             meta.address, meta.size, address));
		}
	}
	if (samples > 1) {
		desc.info.mip_layout[0] = {0, size.size, pitch, height};
	} else {
		PopulateTextureMipLayout(desc.info);
	}
	desc.view_info = TextureViewInfo(resource, descriptor, view_format, surface_format, storage,
	                                 view_levels, desc.info.resources.layers);
	// Shadow-map arrays (a depth-compare sample, a depth image, or memory the GPU renders into: the 80-layer spot-light
	// shadow pool) keep every layer to the T#'s last: the layer bound solved from the shader can miss the light's layer,
	// which then reads a clamped, wrong layer (spot-shadow artifacts, as with the depth-array full re-upload).
	// (vram8, 11-23) KYTY_VRAM8_BC_BOUND (default: on with any video memory since 12-03, POOL-CAPAS below; =1 on
	// any card, =0 off): not for a block-compressed array the GPU's writes are only next to. The GPU renders no BC
	// texture, so "GPU-written" there is another resource over the same memory (the shadow pool's lent layers inside the
	// streamed BC7 texture pool), not a shadow map: such a view keeps the shader's layer bound (ArrayViewLayers, as every
	// other pool view). Log 114208: a 1024x1024 BC7 pool view from layer 2114 of 2785 widened to 671 layers made a
	// 671 MiB image uploaded whole (3.2 s frame, 4 sparse buffers of 64 MiB mapped in 850 ms each) and pushed 671 MiB of
	// other textures out of an 8 GB card at once; bound, the view holds its 256 layers as before.
	static const int bc_bound_env = [] {
		const char* v = std::getenv("KYTY_VRAM8_BC_BOUND");
		return v == nullptr || *v == '\0' ? -1 : (*v == '0' ? 0 : 1);
	}();
	// (etapa2, 11-23) On again by default on a small video memory heap: log 20261123-211651 exercised it, "array view
	// held as layers 2865..3440 of 3441 (0x10bc100000)": the BC7 pool view widened to its last layer, a 576-layer
	// image uploaded whole in 2756 ms (3.2 s frame), the same case as the 671 layers of log 114208.
	// (POOL-CAPAS, 12-03) Encendido con cualquier VRAM (antes solo con poca): log 20261203-024408 (RTX 5080 16 GB, 1440p,
	// Boss Rush, Juez m03_01): las vistas 1024x1024 BC del pool de texturas desde la capa 2145 (0x1089100000 = T#
	// 0x1003000000 + 2145 capas de 1 MiB; 0x10a1500000) se ensancharon por "GPU cerca" (las capas prestadas a las sombras
	// dentro del pool, "chunked upload ... with GPU-written bytes") a 752, 2016 y 1984 capas: arrays dispersos con 512 +
	// 1376 + 1008 MiB de capas ligadas, subidas de 49-125 ms, fotogramas de 2.2 y 3.8 s y el proceso en 14.4 GB (techo
	// 12.5 GB). Ghidra 01.007.000: el juego reparte las capas de cada pool por clases de tamano con un mapa de 512 bits
	// (0xac4980: 8 palabras en clase*0x60+0x10, la capa en CTexture+0x68), compromete la capa con 0x901030 y la suelta
	// con 0x901110 (lista diferida 0xac4e00); la GPU no escribe nunca un formato BC, asi que lo escrito por la GPU en ese
	// rango es otro recurso (sombras) y la vista BC conserva el limite de capas del shader (ArrayViewLayers), como todas
	// las demas vistas del pool (2145..2400 en el mismo log). KYTY_VRAM8_BC_BOUND=0: como antes (ensanchada).
	const bool bc_bound = bc_bound_env != 0;
	if (desc.info.resources.layers > 1 && desc.view_info.base_layer < desc.info.resources.layers &&
	    (resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim2DArray ||
	     resource.dimension == ShaderRecompiler::Decoder::ImageDimension::Dim1DArray)) {
		const bool shadow_like = resource.depth_compare || desc.info.IsDepth();
		const bool gpu_near    = !shadow_like &&
		                      (texture_cache.IsRegionGpuModified(desc.info.data.address, desc.info.data.size) ||
		                       texture_cache.HasGpuWrittenImageOverlap(desc.info.data.address, desc.info.data.size));
		const uint32_t all = desc.info.resources.layers - desc.view_info.base_layer;
		if (shadow_like || (gpu_near && !(bc_bound && block_bytes != 0))) {
			desc.view_info.layer_count = all;
		} else if (gpu_near && all > desc.view_info.layer_count) {
			Vram8::kept_n.fetch_add(1, std::memory_order_relaxed);
			const uint64_t evita = desc.info.data.size / desc.info.resources.layers * (all - desc.view_info.layer_count);
			Vram8::kept_bytes.fetch_add(evita, std::memory_order_relaxed);
			// (POOL-CAPAS) Las primeras, con su rango: la vista queda en su limite de capas del shader.
			if (evita >= (uint64_t {64} << 20u)) {
				static std::atomic<uint32_t> reports {0};
				if (reports.fetch_add(1, std::memory_order_relaxed) < 16) {
					std::printf("[pool-capas] vista BC del pool sin ensanchar: 0x%llx %ux%u capas %u..%u de %u (limite del shader; "
					            "ensanchada serian %u capas, %llu MiB mas)\n",
					            static_cast<unsigned long long>(desc.info.data.address), width, height, desc.view_info.base_layer,
					            desc.view_info.base_layer + desc.view_info.layer_count - 1u, desc.info.resources.layers, all,
					            static_cast<unsigned long long>(evita >> 20u));
					std::fflush(stdout);
				}
			}
		}
	}
	desc.type = storage ? TextureCache::BindingType::Storage : TextureCache::BindingType::Texture;
	if (static const bool log_views = std::getenv("KYTY_UPLOAD_LOG") != nullptr; log_views && levels > 1 && !storage) {
		std::printf("[tsc %llu] TSHARP addr=0x%llx size=0x%llx fmt=%u %ux%u levels=%u base=%u last=%u min_lod=%u warn=%u "
		            "stats=%d\n",
		            static_cast<unsigned long long>(__rdtsc()), static_cast<unsigned long long>(address),
		            static_cast<unsigned long long>(size.size), static_cast<uint32_t>(format), width, height, levels,
		            static_cast<uint32_t>(base_level), static_cast<uint32_t>(view_last_level),
		            static_cast<uint32_t>(descriptor.MinLod()), static_cast<uint32_t>(descriptor.MinLodWarn5()),
		            descriptor.MipStatsCntEn() ? 1 : 0);
	}
	// (Diagnostics: a view of 1 GiB or more, a few, with its T#: 10-11 a 1649-layer view of the 0x1009000000 pool.)
	if (size.size >= (uint64_t {1} << 30u)) {
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 8) {
			std::printf("TextureCache: large texture view addr=0x%llx size=0x%llx %ux%u layers=%u levels=%u base_array=%u view_layers=%u "
			            "fmt=%u tile=%u type=%u storage=%d pc=0x%x dwords=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x\n",
			            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size.size), width, height,
			            image_layers, levels, static_cast<uint32_t>(descriptor.BaseArray5()), desc.view_info.layer_count,
			            static_cast<uint32_t>(format),
			            static_cast<uint32_t>(tile), static_cast<uint32_t>(type), storage ? 1 : 0, resource.first_use_pc,
			            descriptor.fields[0], descriptor.fields[1], descriptor.fields[2], descriptor.fields[3],
			            descriptor.fields[4], descriptor.fields[5], descriptor.fields[6], descriptor.fields[7]);
			std::fflush(stdout);
		}
	}

	// (des-glitch-1111) How the game streams its large textures: sampled 2D block-compressed views of 1024+ texels whose
	// T# starts past level 0, or clamps with its MIN_LOD field (not applied here), every 30 s.
	if (!storage && levels > 1 && block_bytes != 0 && std::max(width, height) >= 1024u) {
		static std::atomic<uint64_t> seen {0}, based {0}, min_lod {0}, max_min_lod {0};
		static std::atomic<int64_t>  next_log {0};
		seen.fetch_add(1, std::memory_order_relaxed);
		if (base_level > 0) based.fetch_add(1, std::memory_order_relaxed);
		if (const uint64_t ml = descriptor.MinLod(); ml != 0) {
			min_lod.fetch_add(1, std::memory_order_relaxed);
			uint64_t cur = max_min_lod.load(std::memory_order_relaxed);
			while (ml > cur && !max_min_lod.compare_exchange_weak(cur, ml)) {}
		}
		const int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
		                        std::chrono::steady_clock::now().time_since_epoch())
		                        .count();
		int64_t due = next_log.load(std::memory_order_relaxed);
		if (now >= due && next_log.compare_exchange_strong(due, now + 30)) {
			std::printf("Textures (des-glitch-1111): large BC views %llu: from a base level > 0 %llu, with a T# MIN_LOD %llu "
			            "(largest %.2f); held from the base level: %s\n",
			            static_cast<unsigned long long>(seen.load()), static_cast<unsigned long long>(based.load()),
			            static_cast<unsigned long long>(min_lod.load()), static_cast<double>(max_min_lod.load()) / 256.0,
			            TexturePrefixEnabled(m_context.GetGraphics().small_video_memory) ? "yes" : "no (KYTY_TEXTURE_PREFIX=0)");
			std::fflush(stdout);
		}
	}
	if (!storage && (type == Prospero::ImageType::kColor2D || type == Prospero::ImageType::kColor2DArray)) {
		HoldFromBaseLevel(texture_cache, desc, m_context.GetGraphics().small_video_memory);
	}
	// KYTY_TEST_MAX_ARRAY_LAYERS=<n>: textures held as if the GPU's images held no more than n layers. 2048 = NVIDIA's: an
	// AMD GPU (8192) then binds the texture-pool views past it null as NVIDIA does (issue #24: a picture broken on AMD
	// alone, after some play); with KYTY_TEXTURE_LAYER_RANGE=0 too, every view of such a pool, as before c3a332ba.
	static const uint32_t test_max_layers = [] {
		const char* value = std::getenv("KYTY_TEST_MAX_ARRAY_LAYERS");
		return value != nullptr ? static_cast<uint32_t>(std::strtoul(value, nullptr, 10)) : 0u;
	}();
	const uint32_t max_layers =
	    test_max_layers != 0 ? std::min(test_max_layers, limits.maxImageArrayLayers) : limits.maxImageArrayLayers;
	if (!storage) HoldLayerRange(texture_cache, desc, max_layers);
	if (desc.info.resources.layers > max_layers) {
		return bind_null(fmt::format("unrepresentable texture (exceeds host image limits): {}x{} layers={} levels={} "
		                             "format={} base_array={} addr=0x{:016x}",
		                             width, height, desc.info.resources.layers, levels, static_cast<uint32_t>(format),
		                             descriptor.BaseArray5(), address));
	}
	// (A texture or storage image the GPU cannot make, its memory full: a null image, not the end of the emulator; a
	// storage view loses its writes until the collector made room. Issue #53: a 320x180x61 storage image of the cinematic
	// mode on a 16 GB RX 7800 XT whose video memory the 4K targets had filled.)
	// (etapa1, KYTY_TEX_ANTICIPADA) Un draw: cuanto tarda aqui la creacion (FindImage crea y sube la imagen nueva) y si
	// encontro la imagen que TexAnticipadaDrain creo antes para la misma direccion (usada) o hizo otra (descartada:
	// formato, tiling o mips distintos de los del T# de la CTexture).
	const bool    tex_ant_pre = TexAntRender::g_in_pre;
	const int64_t tex_ant_t0  = tex_ant_pre ? 0 : TexAnt::NowUs();
	auto id = texture_cache.FindImage(desc, shader_conversion, true);
	if (!tex_ant_pre) {
		if (const int64_t dt = TexAnt::NowUs() - tex_ant_t0; dt >= 1000) {
			TexAnt::c_draw_inits.fetch_add(1, std::memory_order_relaxed);
			TexAnt::c_draw_init_us.fetch_add(static_cast<uint64_t>(dt), std::memory_order_relaxed);
		}
		auto& pre_map = TexAntRender::PreMap();
		if (!pre_map.empty()) {
			if (auto it = pre_map.find(desc.info.data.address); it != pre_map.end()) {
				const bool same = TexAntRender::PreSame(texture_cache, it->second, id); // (11-25d) mismo id Y mismo serial
				(same ? TexAnt::c_used : TexAnt::c_discard).fetch_add(1, std::memory_order_relaxed);
				// (etapa2, KYTY_TEX_SOLO_GPU) usada con la misma imagen: candidata a vivir solo en la GPU
				if (same && TexAnt::SoloGpu()) TexAnt::MarkUsed(desc.info.data.address);
				pre_map.erase(it);
			}
		}
	}
	if (!id) {
		return bind_null(fmt::format("no image could be made for the texture: {}x{} layers={} levels={} format={} "
		                             "addr=0x{:016x} size=0x{:x}",
		                             width, height, desc.info.resources.layers, desc.info.resources.levels,
		                             static_cast<uint32_t>(format), desc.info.data.address, desc.info.data.size));
	}
	auto*      image               = &texture_cache.GetImage(id);
	const bool stencil_association = static_cast<bool>(image->depth_id);
	if (stencil_association) {
		id    = image->depth_id;
		image = &texture_cache.GetImage(id);
	} else if (image->info.IsDepth()) {
		if (storage) {
			return bind_null(fmt::format("depth target bound as a storage image addr=0x{:016x}", address));
		}
		if (auto report = UnsupportedSampledDepthBinding(resource, descriptor, *image, pixel_format, size.size);
		    !report.empty()) {
			return bind_null(report);
		}
	} else if (storage) {
		ValidateStorageColorView(image->info.pixel_format, view_format, descriptor.DstSelXYZW());
	} else if (resource.depth_compare && image->info.pixel_format == vk::Format::eR32Sfloat &&
	           desc.view_info.format == vk::Format::eD32Sfloat) {
		// The spot-shadow pool kept as R32 float (TextureCache::R32DepthCompareSupported): its compare sample reads
		// the R32 view, the reference compared by the sampler as on a D32 view.
		desc.view_info.format  = vk::Format::eR32Sfloat;
		desc.view_info.aspect  = vk::ImageAspectFlagBits::eColor;
		desc.view_info.mapping = vk::ComponentMapping {};
	} else {
		(void)SelectSampledColorView(image->info.pixel_format, pixel_format,
		                             descriptor.DstSelXYZW());
	}
	return {id, nullptr, std::move(desc)};
}

static ShaderSamplerResource NativeSamplerDescriptor(const ShaderRecompiler::IR::CompiledShaderInfo& program,
                                                     uint32_t index, const ShaderRecompiler::IR::DescriptorValue& value) {
	auto descriptor = DecodeNativeDescriptor<ShaderSamplerResource>(value);
	if (!program.info.samplers[index].depth_compare) {
		descriptor.fields[0] &= ~(0x7u << 12u);
	}
	if (program.info.samplers[index].force_point_filtering) {
		descriptor.SetPointFiltering();
	}
	return descriptor;
}

static vk::Sampler NativeSampler(RenderContext&                       context,
                                 const ShaderRecompiler::IR::CompiledShaderInfo& program,
                                 uint32_t index,
                                 const ShaderRecompiler::IR::DescriptorValue& value, bool lod_bias = false,
                                 bool no_force_af = false) {
	return context.GetSamplerCache().GetSampler(NativeSamplerDescriptor(program, index, value), lod_bias, no_force_af);
}

// KYTY_NIEBLA_FIX (local/niebla-fix.h): no forced AF on a sampler paired with a 3D/volume, cube, 1D, many-layer or
// storage image, or one the GPU wrote (render target, compute output: the fog's froxel volumes).
static bool NoForcedAfForSampler(TextureCache& cache, const ShaderRecompiler::IR::CompiledShaderInfo& program,
                                 const PreparedBindings& prepared, uint32_t index) {
	if (Kyty::NieblaFix::Mode() == 0 || SamplerCache::ForcedAf() <= 0.0f) return false;
	for (const auto& pair: program.info.sampled_pairs) {
		if (pair.sampler != index || pair.image >= prepared.images.size()) continue;
		const auto& binding = prepared.images[pair.image];
		const auto& info    = binding.desc.info;
		const auto& res     = program.info.images[pair.image];
		if (info.IsVolume() || res.cube || info.type == Prospero::ImageType::kCube ||
		    info.type == Prospero::ImageType::kColor1D || info.type == Prospero::ImageType::kColor1DArray ||
		    info.resources.layers > 6 || binding.desc.type == TextureCache::BindingType::Storage)
			return true;
		auto* image = binding.image_id ? cache.TryGetImage(binding.image_id) : nullptr;
		if (image != nullptr && (image->binding.is_target || image->binding.shader_write)) return true;
		if (info.tile_mode == Prospero::TileMode::kRenderTarget || info.tile_mode == Prospero::TileMode::kDepth ||
		    cache.IsRegionGpuModified(info.data.address, info.data.size) ||
		    cache.HasGpuWrittenImageOverlap(info.data.address, info.data.size))
			return true;
	}
	return false;
}

// KYTY_TEXTURE_LOD_BIAS: decided per bound IMAGE + sampler pair (the sampler cache never sees the image). A sampler
// gets the biased variant only when every image the shader samples with it is a 2D (not 3D, cube or array of more
// than 6 layers) block-compressed color texture of at least 512 texels on a side and 8 mips that the GPU never wrote
// (no render target, nothing IsRegionGpuModified / HasGpuWrittenImageOverlap), and the sampler passes the scene-texture
// test. Demon's Souls' volumetric fog/smoke/noise is 3D, small, uncompressed or GPU-written: a negative bias sharpened
// its blurred low mips into hard, bright puffs. Counts logged once and every 30 s.
enum LodBiasReason : uint32_t { LbBiased, Lb3d, LbSmall, LbFewMips, LbNotBc, LbGpuWritten, LbSampler, LbCount };

static uint32_t LodBiasImageReason(TextureCache& cache, const ShaderRecompiler::IR::ImageResource& resource,
                                   const TextureBinding& binding) {
	const auto& info = binding.desc.info;
	if (info.IsVolume() || resource.cube || info.type == Prospero::ImageType::kCube ||
	    info.type == Prospero::ImageType::kColor1D || info.type == Prospero::ImageType::kColor1DArray ||
	    info.resources.layers > 6 || binding.desc.type == TextureCache::BindingType::Storage) {
		return Lb3d;
	}
	if (!info.IsBlock() || info.IsDepth() || info.samples != 1) return LbNotBc;
	if (std::max(info.extent.width, info.extent.height) < 512u) return LbSmall;
	if (info.resources.levels < 8u) return LbFewMips;
	auto* image = binding.image_id ? cache.TryGetImage(binding.image_id) : nullptr;
	if (image == nullptr || image->binding.is_target || info.tile_mode == Prospero::TileMode::kRenderTarget ||
	    info.tile_mode == Prospero::TileMode::kDepth || cache.IsRegionGpuModified(info.data.address, info.data.size) ||
	    cache.HasGpuWrittenImageOverlap(info.data.address, info.data.size)) {
		return LbGpuWritten;
	}
	return LbBiased;
}

static bool LodBiasForSampler(TextureCache& cache, const ShaderRecompiler::IR::CompiledShaderInfo& program,
                              const PreparedBindings& prepared, uint32_t index,
                              const ShaderRecompiler::IR::DescriptorValue& value) {
	const float extra = SamplerCache::TextureLodBias();
	if (extra == 0.0f || SamplerCache::LodBiasLegacyAll()) return false;
	uint32_t reason = LbCount;
	bool     paired = false;
	for (const auto& pair: program.info.sampled_pairs) {
		if (pair.sampler != index || pair.image >= prepared.images.size()) continue;
		paired = true;
		const auto r = LodBiasImageReason(cache, program.info.images[pair.image], prepared.images[pair.image]);
		if (r != LbBiased) {
			reason = r;
			break;
		}
	}
	if (!paired) return false; // no image known for it: plain sampler, not counted
	if (reason == LbCount) {
		auto descriptor = DecodeNativeDescriptor<ShaderSamplerResource>(value);
		reason          = SamplerCache::IsSceneSampler(descriptor) ? LbBiased : LbSampler;
	}
	static std::atomic<uint64_t> counts[LbCount] {};
	static std::atomic<int64_t>  next_log {0};
	counts[reason].fetch_add(1, std::memory_order_relaxed);
	const int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
	                        std::chrono::steady_clock::now().time_since_epoch())
	                        .count();
	int64_t due = next_log.load(std::memory_order_relaxed);
	if (now >= due && next_log.compare_exchange_strong(due, now + 30)) {
		std::printf("Texture LOD bias %.3f (image+sampler): biased %llu, skipped: 3d %llu, small %llu, few-mips %llu, "
		            "not-bc %llu, gpu-written %llu, sampler %llu\n",
		            extra, static_cast<unsigned long long>(counts[LbBiased].load()),
		            static_cast<unsigned long long>(counts[Lb3d].load()),
		            static_cast<unsigned long long>(counts[LbSmall].load()),
		            static_cast<unsigned long long>(counts[LbFewMips].load()),
		            static_cast<unsigned long long>(counts[LbNotBc].load()),
		            static_cast<unsigned long long>(counts[LbGpuWritten].load()),
		            static_cast<unsigned long long>(counts[LbSampler].load()));
		std::fflush(stdout);
	}
	return reason == LbBiased;
}

// (desc-mt) Las decisiones de LodBiasForSampler / NoForcedAfForSampler leen el estado de las imagenes (escritas por la
// GPU, destino...) en el hilo de render: fuera de el solo se usa la que el hilo de render tomo para la misma clave
// (programa, sampler, S#, imagenes emparejadas con su tipo, AF y bias en vigor). Sin bias ni AF forzado no dependen de
// nada (ambas falsas).
static bool SamplerDecisionTrivial() {
	const bool af = Kyty::NieblaFix::Mode() != 0 && SamplerCache::ForcedAf() > 0.0f;
	const bool lb = SamplerCache::TextureLodBias() != 0.0f && !SamplerCache::LodBiasLegacyAll();
	return !af && !lb;
}

static uint64_t SamplerDecisionKey(const ShaderRecompiler::IR::CompiledShaderInfo& program, uint32_t index,
                                   const ShaderRecompiler::IR::DescriptorValue& value,
                                   std::span<const TextureBinding> images) {
	uint64_t h = program.shader_hash ^ (uint64_t {index} * 0x9e3779b97f4a7c15ull);
	auto     mix = [&](uint64_t w) { h = (h ^ w) * 0xff51afd7ed558ccdull; h ^= h >> 29u; };
	for (const auto word: value.dwords) mix(word);
	for (const auto& pair: program.info.sampled_pairs) {
		if (pair.sampler != index || pair.image >= images.size()) continue;
		const auto& b = images[pair.image];
		mix((uint64_t {b.image_id.index} << 32u) | b.image_id.generation);
		mix(static_cast<uint64_t>(b.desc.type));
	}
	uint32_t bias_bits = 0;
	const float bias   = SamplerCache::TextureLodBias();
	std::memcpy(&bias_bits, &bias, sizeof(bias_bits));
	mix((uint64_t {static_cast<uint32_t>(SamplerCache::ForcedAf())} << 32u) | bias_bits);
	return h | 1u; // (0 = hueco vacio)
}

void RenderExecutor::DescMtPublishSampler(const ShaderRecompiler::IR::CompiledShaderInfo& program, uint32_t index,
                                          const ShaderRecompiler::IR::DescriptorValue& value,
                                          std::span<const TextureBinding> images, bool lod_bias, bool no_force_af) {
	if (SamplerDecisionTrivial()) return;
	auto* state = m_desc_mt.load(std::memory_order_acquire);
	if (state == nullptr) {
		m_desc_mt_owner = std::make_shared<DescMtState>();
		state           = m_desc_mt_owner.get();
		m_desc_mt.store(state, std::memory_order_seq_cst);
	}
	const uint64_t key  = SamplerDecisionKey(program, index, value, images);
	auto&          slot = state->sampler_decisions[(key ^ (key >> 32u)) & 8191u];
	slot.Store(key, 4u | (lod_bias ? 1u : 0u) | (no_force_af ? 2u : 0u));
}

bool RenderExecutor::ResolveSamplerMt(const ShaderRecompiler::IR::CompiledShaderInfo& program, uint32_t index,
                                      const ShaderRecompiler::IR::DescriptorValue& value,
                                      std::span<const TextureBinding> images, vk::Sampler& out) const {
	if (CacheMt::Mode() == 0 || index >= program.info.samplers.size()) return false;
	bool lod_bias = false, no_force_af = false;
	if (!SamplerDecisionTrivial()) {
		const auto* state = m_desc_mt.load(std::memory_order_acquire);
		if (state == nullptr) return false;
		const uint64_t key = SamplerDecisionKey(program, index, value, images);
		uint64_t       k = 0, d = 0;
		if (!state->sampler_decisions[(key ^ (key >> 32u)) & 8191u].Load(k, d) || k != key || (d & 4u) == 0)
			return false;
		lod_bias    = (d & 1u) != 0;
		no_force_af = (d & 2u) != 0;
	}
	out = m_context.GetSamplerCache().FindSamplerMt(NativeSamplerDescriptor(program, index, value), lod_bias,
	                                                no_force_af);
	return out != nullptr;
}

static vk::DescriptorBufferInfo NativeUpload(RenderContext&            context,
                                             std::span<const uint32_t> data) {
	EXIT_IF(data.empty());
	auto& command_buffer = context.GetCommandScheduler().Current();
	EXIT_IF(command_buffer.IsInvalid());
	auto&      buffer = context.GetBufferCache().GetShaderUploadBuffer();
	const auto offset = buffer.Copy(data.data(), data.size_bytes(), 256);
	if (::Libs::Graphics::Mt::Prohibido::Activo()) return {}; // (mt §24, pg4: Copy pidio grabar y dio 0; el valor no se usa)
	return {buffer.Handle(), offset, data.size_bytes()};
}

void RenderExecutor::TrackImageBinding(ImageId id) {
	EXIT_IF(m_context.GetTextureCache().m_slot_images.try_get(id) == nullptr);
	if (std::ranges::find(m_bound_images, id) == m_bound_images.end()) {
		m_bound_images.push_back(id);
	}
}

void RenderExecutor::BindImage(ImageId id, bool storage) {
	auto& image = m_context.GetTextureCache().GetImage(id);
	if (image.info.data.Empty()) {
		return;
	}
	if (image.binding.is_bound) {
		image.binding.force_general |= image.binding.shader_write != storage;
	}
	image.binding.is_bound = true;
	image.binding.shader_write |= storage;
	TrackImageBinding(id);
}

void RenderExecutor::BindRenderTarget(ImageId id) {
	auto& image             = m_context.GetTextureCache().GetImage(id);
	if (!image.binding.is_target) ++image.validity;
	image.binding.is_target = true;
	TrackImageBinding(id);
}

void RenderExecutor::ResetBindings() {
	for (const auto id: m_bound_images) {
		if (auto* image = m_context.GetTextureCache().m_slot_images.try_get(id); image != nullptr) {
			image->binding = {};
		}
	}
	m_bound_images.clear();
}

// [MT-BINDT] (paso 2 del enganche, docs §29) PreparedBindings en T: mt/bindingsT.h::Compone con los resolutores sin hilo
// [MT-BINDT] de render. KYTY_MT_BINDT=1 (necesita KYTY_CACHE_MT >= 1): antes de cada etapa de la serie se compone en T con
// [MT-BINDT] el mismo runtime y, cuando la serie acaba (RebindBuffers incluido), se compara campo a campo; log [mt-bindt].
// [MT-BINDT] Apagado: una lectura de un bool estatico por etapa; la serie no cambia.
int RenderExecutor::BindTModo() noexcept { // [MT-BINDT]
	static const int modo = [] { // [MT-BINDT]
		const char* v = std::getenv("KYTY_MT_BINDT"); // [MT-BINDT]
		const int   m = v != nullptr && (v[0] == '1' || v[0] == '2') ? v[0] - '0' : 0; // [MT-BINDT]
		if (m != 0) // [MT-BINDT]
			std::printf("[mt-bindt] KYTY_MT_BINDT=%d: PreparedBindings en T comparados con la serie%s (KYTY_CACHE_MT=%d)\n", m, // [MT-BINDT]
			            m == 2 ? " y los de la foto (hilo Kyty.Foto, con KYTY_MT=1 KYTY_MT_VERIFICA=1)" : "", CacheMt::Mode()); // [MT-BINDT]
		return m; // [MT-BINDT]
	}(); // [MT-BINDT]
	return modo; // [MT-BINDT]
} // [MT-BINDT]
bool RenderExecutor::BindTActivo() noexcept { return BindTModo() != 0; } // [MT-BINDT]
uint64_t RenderExecutor::HashBindings(const PreparedBindings& v, const PreparedBindings* p) { // [MT-BINDT]
	uint64_t h = 0xcbf29ce484222325ull; // [MT-BINDT]
	const auto mezcla = [&](uint64_t x) { h = (h ^ x) * 0x100000001b3ull; }; // [MT-BINDT]
	const auto etapa  = [&](const PreparedBindings& b) { // [MT-BINDT]
		mezcla(b.images.size()); // [MT-BINDT]
		for (const auto& t: b.images) { // [MT-BINDT]
			mezcla((uint64_t {t.image_id.index} << 32u) | t.image_id.generation); // [MT-BINDT]
			const auto& vi = t.desc.view_info; // (sin las vistas: son de la M, AcquireImages) // [MT-BINDT]
			mezcla(static_cast<uint64_t>(vi.format)), mezcla(vi.base_level), mezcla(vi.level_count), mezcla(vi.base_layer), mezcla(vi.layer_count); // [MT-BINDT]
			mezcla(static_cast<uint64_t>(t.desc.type)); // [MT-BINDT]
		} // [MT-BINDT]
		mezcla(b.samplers.size()); // [MT-BINDT]
		for (const auto& smp: b.samplers) mezcla(reinterpret_cast<uint64_t>(static_cast<VkSampler>(smp))); // [MT-BINDT]
		mezcla(b.buffer_sources.size()); // [MT-BINDT]
		for (const auto& src: b.buffer_sources) mezcla(src.address), mezcla(src.size), mezcla((uint64_t {src.id.index} << 32u) | src.id.generation); // [MT-BINDT]
		for (const auto& buf: b.buffers) mezcla(reinterpret_cast<uint64_t>(static_cast<VkBuffer>(buf.buffer))), mezcla(buf.offset), mezcla(buf.range); // [MT-BINDT]
		mezcla(b.shader_data.size()); // [MT-BINDT]
		for (const auto w: b.shader_data) mezcla(w); // [MT-BINDT]
		mezcla(reinterpret_cast<uint64_t>(static_cast<VkBuffer>(b.gds.buffer))); // [MT-BINDT]
	}; // [MT-BINDT]
	etapa(v); // [MT-BINDT]
	mezcla(p != nullptr); // [MT-BINDT]
	if (p != nullptr) etapa(*p); // [MT-BINDT]
	return h; // [MT-BINDT]
} // [MT-BINDT]
namespace { // [MT-BINDT]
struct FuenteBindT { // [MT-BINDT]
	const RenderExecutor&                           ex; // [MT-BINDT]
	RenderContext&                                  ctx; // [MT-BINDT]
	const ShaderRecompiler::IR::CompiledShaderInfo& program; // [MT-BINDT]
	const ShaderRecompiler::IR::ResourceSnapshot&   snapshot; // [MT-BINDT]
	Mt::BindingsT::AnilloT*                         anillo = nullptr; // (d5 por anillo; nulo: sin anillo) // [MT-BINDT]
	std::vector<Mt::BindingsT::Pendiente>*          pend   = nullptr; // [MT-BINDT]
	// (d5) Lo que ObtainBuffer podria copiar al bufer de subida: V# de lectura <= 16 KiB (lo decide la M, en orden). // [MT-BINDT]
	bool Pequeno(uint32_t i, const PreparedBindings::BufferSource& src) const { // [MT-BINDT]
		const auto& r = program.info.buffers[i]; // [MT-BINDT]
		return anillo != nullptr && src.address != 0 && src.size != 0 && src.size <= BufferCache::CACHING_PAGESIZE && !r.written && !r.atomic; // [MT-BINDT]
	} // [MT-BINDT]
	// (alineado como la subida de ObtainBuffer y el VkBuffer de almacenamiento: desplazamiento 0, como la serie) // [MT-BINDT]
	bool Reserva(uint32_t i, const PreparedBindings::BufferSource& src, vk::DescriptorBufferInfo& v) const { // [MT-BINDT]
		const auto&    g    = ctx.GetGraphics(); // [MT-BINDT]
		const uint64_t alin = std::max<uint64_t>({g.physical_device_properties.limits.minUniformBufferOffsetAlignment, 4, g.StorageMinAlignment()}); // [MT-BINDT]
		uint64_t off = 0; // [MT-BINDT]
		if (!anillo->Reserva(src.size, alin, off)) return detalle = 6, false; // [MT-BINDT]
		v = vk::DescriptorBufferInfo {nullptr, off, src.size}; // (el VkBuffer del anillo: con la grabacion, el del Hilo) // [MT-BINDT]
		pend->push_back({i, src.address, src.size, off}); // [MT-BINDT]
		return true; // [MT-BINDT]
	} // [MT-BINDT]
	uint32_t NumImagenes() const { return static_cast<uint32_t>(program.info.images.size()); } // [MT-BINDT]
	uint32_t NumSamplers() const { return static_cast<uint32_t>(program.info.samplers.size()); } // [MT-BINDT]
	uint32_t NumBuferes() const { return static_cast<uint32_t>(program.info.buffers.size()); } // [MT-BINDT]
	mutable uint32_t detalle = 0; // (mt/bindingsT.h: el detalle del motivo) // [MT-BINDT]
	bool     Imagen(uint32_t i, TextureBinding& t) const { // [MT-BINDT]
		int why = 0; // [MT-BINDT]
		// (log 20261216-015835: d4 epoca 69 278) `paginas`: una entrada de otra epoca de resolucion vale si ninguna imagen se // [MT-BINDT]
		// [MT-BINDT] registro ni se quito sobre sus paginas desde entonces (PeekSampledImageMt, anillo de registros sin cerrojo). // [MT-BINDT]
		if (ex.ResolveTextureMt(program.info.images[i], snapshot.images[i], t, true, &why)) return true; // [MT-BINDT]
		return detalle = static_cast<uint32_t>(why), false; // [MT-BINDT]
	} // [MT-BINDT]
	// (log 20261216-011931: 31 038 V# distintos) NativeStorageBuffer -> ObtainBuffer de un V# de solo lectura sin formato // [MT-BINDT]
	// [MT-BINDT] prueba antes MallaNativa::Lookup y FrameNativo2Obtain: su VkBuffer propio (bloque de malla / arena importado), // [MT-BINDT]
	// [MT-BINDT] no el de la pagina que da FindStorageBufferMt; los dos preparan/importan (M). T no puede saberlo: no compone. // [MT-BINDT]
	bool Nativo(uint32_t i, const PreparedBindings::BufferSource& src) const { // [MT-BINDT]
		const auto& r = program.info.buffers[i]; // [MT-BINDT]
		return src.address != 0 && src.size != 0 && !r.written && !r.formatted && (MallaNativa::On() || FrameNativo2::Wanted()); // [MT-BINDT]
	} // [MT-BINDT]
	bool     Sampler(uint32_t i, const PreparedBindings& p, vk::Sampler& s) const { // [MT-BINDT]
		return ex.ResolveSamplerMt(program, i, snapshot.samplers[i], p.images, s); // [MT-BINDT]
	} // [MT-BINDT]
	// (PrepareBindingsInto: user data y gds; RebindBuffers: ceros desde memory_offset_dword y LodStats) // [MT-BINDT]
	void Datos(PreparedBindings& p) const { // [MT-BINDT]
		const auto& layout = program.bindings; // [MT-BINDT]
		p.shader_data.clear(); // [MT-BINDT]
		for (const auto reg: layout.user_data_registers) p.shader_data.push_back(snapshot.user_data[reg - program.user_data_base]); // [MT-BINDT]
		p.shader_data.resize(layout.ShaderDataDwords()); // [MT-BINDT]
		std::fill(p.shader_data.begin() + layout.memory_offset_dword, p.shader_data.end(), 0); // [MT-BINDT]
		for (uint32_t i = 0; i < layout.lod_stats_count; ++i) { // [MT-BINDT]
			const auto desc = DecodeNativeDescriptor<ShaderTextureResource>(snapshot.images[i]); // [MT-BINDT]
			p.shader_data[layout.LodStatsDword() + i] = desc.MipStatsCntEn() // [MT-BINDT]
			    ? (0x80000000u | desc.MipStatsCntId() | (uint32_t(desc.BaseLevel()) << 8u) | (uint32_t(desc.MinLodWarn5()) << 12u)) : 0u; // [MT-BINDT]
		} // [MT-BINDT]
		p.gds = vk::DescriptorBufferInfo {nullptr, 0, VK_WHOLE_SIZE}; // [MT-BINDT]
		if (ShaderRecompiler::IR::FindBinding(layout, ShaderRecompiler::IR::DescriptorBindingKind::Gds) != nullptr) // [MT-BINDT]
			p.gds.buffer = ctx.GetBufferCache().GetGdsBuffer()->Handle(); // [MT-BINDT]
	} // [MT-BINDT]
	// (FindBuffers: sin ClampRangeSize en T; un rango no comprometido entero falla) // [MT-BINDT]
	bool FuenteBufer(uint32_t i, PreparedBindings::BufferSource& src) const { // [MT-BINDT]
		const auto [address, size] = DecodificaBufer(snapshot.buffers[i]); // [MT-BINDT]
		if (address == 0 || size == 0) return src = {}, true; // [MT-BINDT]
		if (!Libs::LibKernel::Memory::FullyCommittedMt(address, size)) return false; // [MT-BINDT]
		const BufferId id = ctx.GetBufferCache().FindBufferMt(address, size); // [MT-BINDT]
		if (!id) return false; // [MT-BINDT]
		src = {address, size, id}; // [MT-BINDT]
		return true; // [MT-BINDT]
	} // [MT-BINDT]
	bool Bufer(uint32_t i, const PreparedBindings::BufferSource& src, vk::DescriptorBufferInfo& v, uint32_t& desp) const { // [MT-BINDT]
		const auto& r = program.info.buffers[i]; // [MT-BINDT]
		if (r.written || r.atomic) return detalle = r.written ? 1u : 2u, false; // [MT-BINDT]
		// (log 20261216-015835: 20 500 V# con formato, 0x3000 bytes: la serie en un mismo VkBuffer con desplazamiento creciente) // [MT-BINDT]
		// [MT-BINDT] ObtainBuffer copia un rango de solo lectura <= 16 KiB que la CPU ensucio (y la GPU no) al bufer de subida de // [MT-BINDT]
		// [MT-BINDT] shaders (GetShaderUploadBuffer: subida = M). La suciedad la decide el hilo de render en ese momento // [MT-BINDT]
		// [MT-BINDT] (IsRegionCpuModified toca el rastreador: no es T): T no compone ningun V# de lectura de ese tamano. // [MT-BINDT]
		if (src.address != 0 && src.size <= BufferCache::CACHING_PAGESIZE) return detalle = 5, false; // (sin anillo: no) // [MT-BINDT]
		if (ex.ResolveStorageBufferMt(src, r, v, desp)) return true; // [MT-BINDT]
		return detalle = 3, false; // (sin VkBuffer registrado, lectura de vuelta pendiente o rango) // [MT-BINDT]
	} // [MT-BINDT]
	void Desplazamiento(PreparedBindings& p, uint32_t i, uint32_t desp) const { // [MT-BINDT]
		p.shader_data[program.bindings.memory_offset_dword + i / 4u] |= desp << ((i % 4u) * 8u); // [MT-BINDT]
	} // [MT-BINDT]
	void Palabras(PreparedBindings& p) const { // [MT-BINDT]
		for (uint32_t i = 0; i < program.bindings.buffer_word_count; i++) // [MT-BINDT]
			p.shader_data[program.bindings.BufferWordDword() + i] = ShaderRecompiler::IR::BufferDescriptorWord(snapshot.buffers[i]); // [MT-BINDT]
	} // [MT-BINDT]
}; // [MT-BINDT]
Mt::BindingsT::Campo BindTCompara(const PreparedBindings& t, const PreparedBindings& s) { // [MT-BINDT]
	using namespace Mt::BindingsT; // [MT-BINDT]
	if (t.images.size() != s.images.size()) return CImagen; // [MT-BINDT]
	for (size_t i = 0; i < t.images.size(); ++i) { // [MT-BINDT]
		if (t.images[i].image_id != s.images[i].image_id) return CImagen; // [MT-BINDT]
		// (log 20261216-011931: 167 987 "vista/mips") Las vistas (image_view, mip_views) las pone AcquireImages (RebindImages: // [MT-BINDT]
		// [MT-BINDT] FindTexture las crea = M) despues de resolver; lo publicado por desc-mt es lo de ResolveTexture, sin ellas. // [MT-BINDT]
		// [MT-BINDT] T da la imagen y el rango de vista; la vista es de la M. Se compara eso. // [MT-BINDT]
		if (!(t.images[i].desc.view_info == s.images[i].desc.view_info) || t.images[i].desc.type != s.images[i].desc.type) return CVista; // [MT-BINDT]
	} // [MT-BINDT]
	if (t.samplers != s.samplers) return CSampler; // [MT-BINDT]
	if (t.buffer_sources.size() != s.buffer_sources.size()) return CFuente; // [MT-BINDT]
	for (size_t i = 0; i < t.buffer_sources.size(); ++i) // [MT-BINDT]
		if (t.buffer_sources[i].address != s.buffer_sources[i].address || t.buffer_sources[i].size != s.buffer_sources[i].size || // [MT-BINDT]
		    t.buffer_sources[i].id != s.buffer_sources[i].id) // [MT-BINDT]
			return CFuente; // [MT-BINDT]
	if (t.buffers.size() != s.buffers.size()) return CBufer; // [MT-BINDT]
	for (size_t i = 0; i < t.buffers.size(); ++i) // [MT-BINDT]
		if (t.buffers[i].buffer != s.buffers[i].buffer || t.buffers[i].offset != s.buffers[i].offset || t.buffers[i].range != s.buffers[i].range) // [MT-BINDT]
			return CBufer; // [MT-BINDT]
	if (t.shader_data != s.shader_data) return CDatos; // [MT-BINDT]
	if (t.gds.buffer != s.gds.buffer) return CGds; // [MT-BINDT]
	return Igual; // [MT-BINDT]
} // [MT-BINDT]
thread_local bool     t_bindt_foto = false; // (hilo de render: hay foto para la draw que viene) // [MT-BINDT]
thread_local uint32_t t_bindt_foto_motivo = 0; // [MT-BINDT]
thread_local uint64_t t_bindt_foto_hash = 0; // [MT-BINDT]
struct BindTFotoStats { // (la foto: compuesta en el hilo Kyty.Foto con la memoria de la pasada) // [MT-BINDT]
	uint64_t draws = 0, compuestas = 0, iguales = 0, dif = 0, sin_usar = 0; // [MT-BINDT]
	uint64_t motivo[160] {}; // [MT-BINDT]
}; // [MT-BINDT]
BindTFotoStats g_bindt_foto; // [MT-BINDT]
std::mutex           g_bindt_mutex; // [MT-BINDT]
Mt::BindingsT::Stats g_bindt; // [MT-BINDT]
uint32_t             g_bindt_rastros = 0; // [MT-BINDT]
} // namespace // [MT-BINDT]
void RenderExecutor::BindTFoto(uint32_t motivo, uint64_t hash) noexcept { // [MT-BINDT]
	if (t_bindt_foto) { const std::lock_guard lock(g_bindt_mutex); ++g_bindt_foto.sin_usar; } // [MT-BINDT]
	t_bindt_foto = true, t_bindt_foto_motivo = motivo, t_bindt_foto_hash = hash; // [MT-BINDT]
} // [MT-BINDT]
uint32_t RenderExecutor::PrepareBindingsT(const ShaderStageRuntime& runtime, PreparedBindings& out, // [MT-BINDT]
                                          std::vector<Mt::BindingsT::Pendiente>* pend) const { // [MT-BINDT]
	if (!runtime) return Mt::BindingsT::Textura; // [MT-BINDT]
	// (verificador: un anillo de memoria del hilo por etapa; con la grabacion T sera el del Hilo, con su valla) // [MT-BINDT]
	thread_local std::vector<uint8_t> mem(uint64_t {8} << 20u); // [MT-BINDT]
	thread_local Mt::BindingsT::AnilloT anillo = [] { Mt::BindingsT::AnilloT a; a.Configura(mem.data(), mem.size()); return a; }(); // [MT-BINDT]
	if (pend != nullptr) { // [MT-BINDT]
		pend->clear(); // [MT-BINDT]
		if (anillo.Marca() > mem.size() - (uint64_t {1} << 20u)) anillo.Reinicia(); // (vuelta: el verificador ya copio lo anterior) // [MT-BINDT]
	} // [MT-BINDT]
	const uint64_t marca = anillo.Marca(); // [MT-BINDT]
	FuenteBindT f {*this, m_context, *runtime.program, runtime.resources, pend != nullptr ? &anillo : nullptr, pend}; // [MT-BINDT]
	out.runtime = &runtime; // [MT-BINDT]
	const uint32_t m = Mt::BindingsT::Compone(f, out); // [MT-BINDT]
	if (m != Mt::BindingsT::Ok && pend != nullptr) anillo.Vuelve(marca), pend->clear(); // (la etapa corta: su hueco se devuelve) // [MT-BINDT]
	return m | (std::min<uint32_t>(f.detalle, Mt::BindingsT::NumDetalles - 1) << 8u); // (detalle en el byte 1) // [MT-BINDT]
} // [MT-BINDT]
void RenderExecutor::VerificaBindingsT(PreparedBindings& t, uint32_t motivo, const PreparedBindings& serie, char etapa, // [MT-BINDT]
                                       const std::vector<Mt::BindingsT::Pendiente>& pend) { // [MT-BINDT]
	using namespace Mt::BindingsT; // [MT-BINDT]
	uint32_t det = motivo >> 8u; // [MT-BINDT]
	motivo &= 0xffu; // [MT-BINDT]
	// (d5 por anillo) La M, en orden: sucio -> los bytes del juego al hueco de T; limpio -> el V# de la cache. // [MT-BINDT]
	thread_local std::vector<uint8_t> copiados; // (el V# i fue al anillo) // [MT-BINDT]
	copiados.assign(t.buffers.size(), 0); // [MT-BINDT]
	if (motivo == Ok && !pend.empty()) { // [MT-BINDT]
		auto& cache = m_context.GetBufferCache(); // [MT-BINDT]
		struct Mf { // [MT-BINDT]
			RenderExecutor& ex; // [MT-BINDT]
			BufferCache&    cache; // [MT-BINDT]
			const ShaderRecompiler::IR::CompiledShaderInfo& program; // [MT-BINDT]
			std::vector<uint8_t>& copiados; // [MT-BINDT]
			bool Sucio(const Pendiente& p) { return !cache.IsRegionGpuModified(p.dir, p.tam) && cache.IsRegionCpuModified(p.dir, p.tam); } // [MT-BINDT]
			bool Copia(const Pendiente& p) { // [MT-BINDT]
				thread_local std::vector<uint8_t> hueco; // (verificador: el hueco del anillo ya se reutilizo; se copia aparte) // [MT-BINDT]
				hueco.resize(p.tam); // [MT-BINDT]
				copiados[p.i] = 1; // [MT-BINDT]
				return Libs::LibKernel::Memory::TryReadBackingToHost(p.dir, hueco.data(), p.tam); // [MT-BINDT]
			} // [MT-BINDT]
			bool Cache(uint32_t i, const PreparedBindings::BufferSource& src, vk::DescriptorBufferInfo& v, uint32_t& desp) { // [MT-BINDT]
				return ex.ResolveStorageBufferMt(src, program.info.buffers[i], v, desp); // [MT-BINDT]
			} // [MT-BINDT]
			void ReponeDesp(PreparedBindings& p, uint32_t i, uint32_t desp) { // [MT-BINDT]
				auto& w = p.shader_data[program.bindings.memory_offset_dword + i / 4u]; // [MT-BINDT]
				w = (w & ~(0xffu << ((i % 4u) * 8u))) | (desp << ((i % 4u) * 8u)); // [MT-BINDT]
			} // [MT-BINDT]
		} mf {*this, cache, *serie.runtime->program, copiados}; // [MT-BINDT]
		if (!MaterializaSubidas(mf, std::span<const Pendiente>(pend), t)) motivo = Bufer, det = 7; // (la M no pudo: a la serie) // [MT-BINDT]
	} // [MT-BINDT]
	// (un V# copiado: la serie lo da del bufer de subida de shaders con el mismo rango; el VkBuffer del anillo es otro) // [MT-BINDT]
	const vk::Buffer subida = m_context.GetBufferCache().GetShaderUploadBuffer().Handle(); // [MT-BINDT]
	for (size_t i = 0; motivo == Ok && i < copiados.size() && i < serie.buffers.size(); ++i) // [MT-BINDT]
		if (copiados[i] != 0) { // [MT-BINDT]
			if (serie.buffers[i].buffer != subida || serie.buffers[i].range != t.buffers[i].range) { // [MT-BINDT]
				t.buffers[i].buffer = vk::Buffer {}; // (queda distinto: se cuenta y sale en el rastro) // [MT-BINDT]
			} else { // [MT-BINDT]
				t.buffers[i] = serie.buffers[i]; // (equivalente: misma copia de los mismos bytes, en otro sitio) // [MT-BINDT]
			} // [MT-BINDT]
		} // [MT-BINDT]
	const Campo c = motivo == Ok ? BindTCompara(t, serie) : Igual; // [MT-BINDT]
	const std::lock_guard lock(g_bindt_mutex); // [MT-BINDT]
	g_bindt.Nota(static_cast<Motivo>(motivo), c, det); // [MT-BINDT]
	if (c != Igual && g_bindt_rastros < 16) { // [MT-BINDT]
		++g_bindt_rastros; // [MT-BINDT]
		char que[256] = ""; // (el primer elemento distinto, con los dos valores) // [MT-BINDT]
		for (size_t i = 0; que[0] == 0 && i < t.images.size() && i < serie.images.size(); ++i) { // [MT-BINDT]
			const auto &a = t.images[i], &b = serie.images[i]; // [MT-BINDT]
			const auto &va = a.desc.view_info, &vb = b.desc.view_info; // [MT-BINDT]
			if (a.image_id != b.image_id || !(va == vb) || a.desc.type != b.desc.type) // [MT-BINDT]
				std::snprintf(que, sizeof que, "T#%zu id %u/%u, T: fmt %d mips %u+%u capas %u+%u tipo %d | serie: fmt %d mips %u+%u capas %u+%u tipo %d", i, // [MT-BINDT]
				              a.image_id.index, b.image_id.index, static_cast<int>(va.format), va.base_level, va.level_count, va.base_layer, // [MT-BINDT]
				              va.layer_count, static_cast<int>(a.desc.type), static_cast<int>(vb.format), vb.base_level, vb.level_count, // [MT-BINDT]
				              vb.base_layer, vb.layer_count, static_cast<int>(b.desc.type)); // [MT-BINDT]
		} // [MT-BINDT]
		for (size_t i = 0; que[0] == 0 && i < t.buffers.size() && i < serie.buffers.size(); ++i) { // [MT-BINDT]
			const auto &a = t.buffers[i], &b = serie.buffers[i]; // [MT-BINDT]
			if (a.buffer != b.buffer || a.offset != b.offset || a.range != b.range) // [MT-BINDT]
				std::snprintf(que, sizeof que, "V#%zu guest 0x%llx+0x%llx formato %d: T VkBuffer %p +0x%llx/0x%llx | serie %p +0x%llx/0x%llx", i, // [MT-BINDT]
				              static_cast<unsigned long long>(serie.buffer_sources[i].address), static_cast<unsigned long long>(serie.buffer_sources[i].size), // [MT-BINDT]
				              static_cast<int>(serie.runtime->program->info.buffers[i].formatted), static_cast<const void*>(static_cast<VkBuffer>(a.buffer)), // [MT-BINDT]
				              static_cast<unsigned long long>(a.offset), static_cast<unsigned long long>(a.range), // [MT-BINDT]
				              static_cast<const void*>(static_cast<VkBuffer>(b.buffer)), static_cast<unsigned long long>(b.offset), // [MT-BINDT]
				              static_cast<unsigned long long>(b.range)); // [MT-BINDT]
		} // [MT-BINDT]
		std::printf("[mt-bindt] diferencia %u, etapa %c shader 0x%016llx: %s (T# %zu, S# %zu, V# %zu, shader_data %zu/%zu dwords) %s\n", g_bindt_rastros, // [MT-BINDT]
		            etapa, static_cast<unsigned long long>(serie.runtime->program->shader_hash), NombreCampo(c), serie.images.size(), // [MT-BINDT]
		            serie.samplers.size(), serie.buffers.size(), t.shader_data.size(), serie.shader_data.size(), que); // [MT-BINDT]
	} // [MT-BINDT]
	static auto ultimo = std::chrono::steady_clock::now(); // [MT-BINDT]
	const auto  ahora  = std::chrono::steady_clock::now(); // [MT-BINDT]
	if (ahora - ultimo >= std::chrono::seconds(5)) { // [MT-BINDT]
		ultimo = ahora, g_bindt.Log("5 s, acumulado, en la serie"); // [MT-BINDT]
		if (BindTModo() == 2) { // [MT-BINDT]
			const auto& b = g_bindt_foto; // [MT-BINDT]
			std::printf("[mt-bindt] desde la foto: draws %llu, compuestas %llu, iguales %llu, DIFERENCIAS %llu, fotos sin draw %llu | sin componer:", // [MT-BINDT]
			            static_cast<unsigned long long>(b.draws), static_cast<unsigned long long>(b.compuestas), static_cast<unsigned long long>(b.iguales), // [MT-BINDT]
			            static_cast<unsigned long long>(b.dif), static_cast<unsigned long long>(b.sin_usar)); // [MT-BINDT]
			for (uint32_t m = 1; m < 160; ++m) // [MT-BINDT]
				if (b.motivo[m] != 0) // [MT-BINDT]
					std::printf(" [%s %llu]", m >= 100 ? Mt::Trad::Nombre(static_cast<Mt::Trad::Motivo>(m - 100)) : Mt::BindingsT::NombreMotivo(m), // [MT-BINDT]
					            static_cast<unsigned long long>(b.motivo[m])); // [MT-BINDT]
			std::printf("\n"); // [MT-BINDT]
			std::fflush(stdout); // [MT-BINDT]
		} // [MT-BINDT]
	} // [MT-BINDT]
} // [MT-BINDT]
// [MT-BINDT]
PreparedBindings RenderExecutor::PrepareBindings(const ShaderStageRuntime& runtime) {
	PreparedBindings prepared;
	PrepareBindingsInto(runtime, prepared);
	return prepared;
}

void RenderExecutor::PrepareBindingsInto(const ShaderStageRuntime& runtime,
                                         PreparedBindings& prepared) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(!runtime);
	// (frame-nativo2 v19) Texturas de bloques del arena que cambiaron de dueno, invalidadas ANTES de resolver imagenes.
	m_context.GetBufferCache().FrameNativo2Pump();
	const auto& program  = *runtime.program;
	const auto& snapshot = runtime.resources;
	SlowLog::Scope slow([&](double ms) {
		std::printf("SLOW PrepareBindingsInto %.1f ms shader=0x%016llx images=%zu buffers=%zu samplers=%zu\n", ms,
		            static_cast<unsigned long long>(program.shader_hash), snapshot.images.size(),
		            snapshot.buffers.size(), snapshot.samplers.size());
	});
	// Retain vector capacity only. Every resource and upload belongs to this
	// invocation; previous handles, shader data and stage associations are stale.
	prepared.buffer_sources.clear();
	prepared.buffers.clear();
	prepared.images.clear();
	prepared.samplers.clear();
	prepared.shader_data.clear();
	prepared.gds = vk::DescriptorBufferInfo {nullptr, 0, VK_WHOLE_SIZE};
	prepared.flattened_srt = vk::DescriptorBufferInfo {};
	prepared.shader_data_buffer = vk::DescriptorBufferInfo {};
	prepared.runtime = &runtime;
	prepared.images.reserve(program.info.images.size());
	const bool mt_check = CacheMt::Mode() == 2; // (desc-mt: la via sin hilo de render, comparada con esta)
	bool       mt_full  = true;
	for (uint32_t i = 0; i < program.info.images.size(); i++) {
		TextureBinding mt_tex;
		const bool     mt_hit  = mt_check && ResolveTextureMt(program.info.images[i], snapshot.images[i], mt_tex);
		auto           binding = ResolveTexture(program.info.images[i], snapshot.images[i]);
		if (mt_check) {
			mt_full = mt_full && mt_hit;
			if (mt_hit) {
				t_desc_mt.t_hit++;
				if (mt_tex.image_id != binding.image_id)
					DescMtDiff("T# imagen", mt_tex.image_id.index, binding.image_id.index);
				else if (mt_tex.image_view != binding.image_view || mt_tex.mip_views != binding.mip_views)
					DescMtDiff("T# vista", reinterpret_cast<uint64_t>(static_cast<VkImageView>(mt_tex.image_view)),
					           reinterpret_cast<uint64_t>(static_cast<VkImageView>(binding.image_view)));
			}
		}
		if (Kyty::Niebla2::Mode() != 0 && binding.desc.info.IsVolume()) { // ([niebla2]: the fog's froxel volumes)
			const auto& gi    = binding.desc.info;
			auto*       image = binding.image_id ? m_context.GetTextureCache().TryGetImage(binding.image_id) : nullptr;
			const auto  he    = image != nullptr ? image->info.extent : vk::Extent3D {0, 0, 0};
			Kyty::Niebla2::NoteVolume(gi.extent.width, gi.extent.height, gi.extent.depth, he.width, he.height, he.depth,
			                          static_cast<uint32_t>(gi.guest_format),
			                          binding.desc.type == TextureCache::BindingType::Storage);
		}
		BindImage(binding.image_id, binding.desc.type == TextureCache::BindingType::Storage);
		prepared.images.push_back(std::move(binding));
	}
	prepared.samplers.reserve(program.info.samplers.size());
	for (uint32_t i = 0; i < program.info.samplers.size(); i++) {
		vk::Sampler mt_sampler;
		const bool  mt_hit = mt_check && ResolveSamplerMt(program, i, snapshot.samplers[i], prepared.images, mt_sampler);
		const bool  lod_bias = LodBiasForSampler(m_context.GetTextureCache(), program, prepared, i, snapshot.samplers[i]);
		const bool  no_force_af = NoForcedAfForSampler(m_context.GetTextureCache(), program, prepared, i);
		prepared.samplers.push_back(NativeSampler(m_context, program, i, snapshot.samplers[i], lod_bias, no_force_af));
		if (CacheMt::Mode() != 0)
			DescMtPublishSampler(program, i, snapshot.samplers[i], prepared.images, lod_bias, no_force_af);
		if (mt_check) {
			mt_full = mt_full && mt_hit;
			if (mt_hit) {
				t_desc_mt.s_hit++;
				if (mt_sampler != prepared.samplers.back())
					DescMtDiff("S#", reinterpret_cast<uint64_t>(static_cast<VkSampler>(mt_sampler)),
					           reinterpret_cast<uint64_t>(static_cast<VkSampler>(prepared.samplers.back())));
			}
		}
	}
	if (mt_check) {
		auto&          d  = t_desc_mt;
		const uint32_t nt = static_cast<uint32_t>(program.info.images.size());
		const uint32_t ns = static_cast<uint32_t>(program.info.samplers.size());
		d.draws++;
		d.t += nt;
		d.s += ns;
		d.t_max = std::max(d.t_max, nt);
		d.s_max = std::max(d.s_max, ns);
		if (mt_full) d.full++;
		CacheMt::Note(mt_full, CacheMt::Descriptors);
		DescMtReport();
	}
	prepared.shader_data.reserve(program.bindings.ShaderDataDwords());
	for (const auto reg: program.bindings.user_data_registers) {
		prepared.shader_data.push_back(snapshot.user_data[reg - program.user_data_base]);
	}
	prepared.shader_data.resize(program.bindings.ShaderDataDwords());
	if (ShaderRecompiler::IR::FindBinding(
	        program.bindings, ShaderRecompiler::IR::DescriptorBindingKind::Gds) != nullptr) {
		prepared.gds.buffer = m_context.GetBufferCache().GetGdsBuffer()->Handle();
	}
}

void RenderExecutor::FindBuffers(PreparedBindings& prepared) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(prepared.runtime == nullptr || !*prepared.runtime);
	const auto& program  = *prepared.runtime->program;
	const auto& snapshot = prepared.runtime->resources;
	auto&       cache    = m_context.GetBufferCache();

	prepared.buffer_sources.clear();
	prepared.buffer_sources.reserve(program.info.buffers.size());
	for (uint32_t i = 0; i < program.info.buffers.size(); i++) {
		// (mt paso 5b.2b) La decodificacion del V# (pura) en decodificaBufer.h: la usa tambien el traductor.
		const auto [address, requested_size] = DecodificaBufer(snapshot.buffers[i]);
		if (address == 0 || requested_size == 0) {
			prepared.buffer_sources.push_back({});
			continue;
		}
		const auto size = Libs::LibKernel::Memory::ClampRangeSize(address, requested_size);
		if (size == 0) { // unmapped: bound as a null buffer
			prepared.buffer_sources.push_back({});
			continue;
		}
		prepared.buffer_sources.push_back({address, size, cache.FindBuffer(address, size)});
	}
}

void RenderExecutor::RebindBuffers(PreparedBindings& prepared) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(prepared.runtime == nullptr || !*prepared.runtime);
	const auto& program   = *prepared.runtime->program;
	const auto& snapshot  = prepared.runtime->resources;
	const auto& layout    = program.bindings;
	EXIT_IF(prepared.buffer_sources.size() != program.info.buffers.size());

	prepared.buffers.clear();
	prepared.buffers.reserve(program.info.buffers.size());
	EXIT_IF(prepared.shader_data.size() != layout.ShaderDataDwords());
	std::fill(prepared.shader_data.begin() + layout.memory_offset_dword,
	          prepared.shader_data.end(), 0);
	for (uint32_t i = 0; i < layout.lod_stats_count; ++i) {
		const auto desc = DecodeNativeDescriptor<ShaderTextureResource>(snapshot.images[i]);
		prepared.shader_data[layout.LodStatsDword() + i] = desc.MipStatsCntEn()
		    ? (0x80000000u | desc.MipStatsCntId() | (uint32_t(desc.BaseLevel()) << 8u) |
		       (uint32_t(desc.MinLodWarn5()) << 12u)) : 0u;
	}
	auto pack_memory_offset = [&](uint32_t index, uint32_t offset) {
		const auto dword = layout.memory_offset_dword + index / 4u;
		const auto shift = (index % 4u) * 8u;
		prepared.shader_data[dword] |= offset << shift;
	};
	const bool mt_check = CacheMt::Mode() == 2; // (desc-mt)
	bool       mt_full  = true;
	for (uint32_t i = 0; i < program.info.buffers.size(); i++) {
		uint32_t                 buffer_offset = 0;
		vk::DescriptorBufferInfo mt_view;
		uint32_t                 mt_offset = 0;
		const bool mt_hit = mt_check && ResolveStorageBufferMt(prepared.buffer_sources[i], program.info.buffers[i],
		                                                       mt_view, mt_offset);
		prepared.buffers.push_back(NativeStorageBuffer(m_context, prepared.buffer_sources[i],
		                                               program.info.buffers[i], program.stage, i,
		                                               buffer_offset));
		pack_memory_offset(i, buffer_offset);
		if (mt_check) {
			mt_full = mt_full && mt_hit;
			if (mt_hit) {
				t_desc_mt.v_hit++;
				const auto& view = prepared.buffers.back();
				if (mt_view.buffer != view.buffer)
					DescMtDiff("V# bufer", reinterpret_cast<uint64_t>(static_cast<VkBuffer>(mt_view.buffer)),
					           reinterpret_cast<uint64_t>(static_cast<VkBuffer>(view.buffer)));
				else if (mt_view.offset != view.offset || mt_view.range != view.range || mt_offset != buffer_offset)
					DescMtDiff("V# desplazamiento", mt_view.offset, view.offset);
			}
		}
	}
	if (mt_check) {
		auto&          d  = t_desc_mt;
		const uint32_t nv = static_cast<uint32_t>(program.info.buffers.size());
		d.v_draws++;
		d.v += nv;
		d.v_max = std::max(d.v_max, nv);
		if (mt_full) d.v_full++;
	}
	for (uint32_t i = 0; i < layout.buffer_word_count; i++) {
		prepared.shader_data[layout.BufferWordDword() + i] =
		    ShaderRecompiler::IR::BufferDescriptorWord(snapshot.buffers[i]);
	}
	if (ShaderRecompiler::IR::FindBinding(
	        layout, ShaderRecompiler::IR::DescriptorBindingKind::FlattenedSrt) != nullptr) {
		prepared.flattened_srt = NativeUpload(m_context, snapshot.flattened_srt);
	}
	if (ShaderRecompiler::IR::FindBinding(
	        program.bindings, ShaderRecompiler::IR::DescriptorBindingKind::ShaderData) != nullptr) {
		prepared.shader_data_buffer = NativeUpload(m_context, prepared.shader_data);
	}
}

// What FindTexture requires of a bound image.
bool RenderExecutor::AcquirableImage(const TextureBinding& binding) {
	const auto* image = m_context.GetTextureCache().m_slot_images.try_get(binding.image_id);
	return image != nullptr && !image->binding.needs_rebind &&
	       (image->info.data.Empty() || (image->registered && !image->depth_id));
}

void RenderExecutor::RebindImages(PreparedBindings& prepared) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(prepared.runtime == nullptr || !*prepared.runtime);
	const auto& program  = *prepared.runtime->program;
	const auto& snapshot = prepared.runtime->resources;
	auto&       images   = prepared.images;
	EXIT_IF(images.size() != program.info.images.size());
	auto&      texture_cache = m_context.GetTextureCache();
	const auto acquirable    = [&](const TextureBinding& binding) { return AcquirableImage(binding); };
	// (Diagnostics: the views that take each other's away, once per binding that falls back, for a few bindings.)
	bool       reported = false;
	const auto report   = [&] {
		static std::atomic<uint32_t> bindings {0};
		if (reported || bindings.fetch_add(1, std::memory_order_relaxed) >= 6) return;
		reported = true;
		for (uint32_t j = 0; j < images.size(); j++) {
			const auto& info  = images[j].desc.info;
			bool        alias = !acquirable(images[j]);
			for (uint32_t k = 0; k < images.size() && !alias; k++) {
				const auto& other = images[k].desc.info;
				alias = k != j && !acquirable(images[k]) && !info.data.Empty() && !other.data.Empty() &&
				        info.data.address < other.data.End() && other.data.address < info.data.End();
			}
			if (!alias) continue;
			const auto& w    = snapshot.images[j].dwords;
			const auto& view = images[j].desc.view_info;
			std::printf("RebindImages: shader 0x%016" PRIx64 " image %u held=%d addr=0x%llx size=0x%llx fmt=%u %ux%u "
			            "levels=%u layers=%u tile=%u binding=%u view=%u+%u/%u+%u "
			            "dwords=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x\n",
			            program.shader_hash, j, acquirable(images[j]) ? 1 : 0,
			            static_cast<unsigned long long>(info.data.address),
			            static_cast<unsigned long long>(info.data.size), static_cast<uint32_t>(info.guest_format),
			            info.extent.width, info.extent.height, info.resources.levels, info.resources.layers,
			            static_cast<uint32_t>(info.tile_mode), static_cast<uint32_t>(images[j].desc.type),
			            view.base_level, view.level_count, view.base_layer, view.layer_count, w[0], w[1], w[2], w[3],
			            w[4], w[5], w[6], w[7]);
		}
		std::fflush(stdout);
	};
	// Resolving one image (discovery can merge or replace owners) or acquiring one (a refresh) can take
	// another one's away: both repeat until every image holds (a stale image met only at its acquisition
	// ended a load at 1-1 with "texture requires rediscovery"). Views of aliased memory that the texture cache
	// cannot keep as one image take each other's away for ever (the Shrine, 10-05): past half the passes, an
	// image that still does not hold is bound as a null image.
	for (uint32_t attempt = 0;; ++attempt) {
		for (uint32_t pass = 0; !std::ranges::all_of(images, acquirable); ++pass) {
			if (pass + attempt == 16) EXIT("RebindImages: the images of a binding do not settle\n");
			const bool null = pass + attempt >= 8;
			for (uint32_t i = 0; i < program.info.images.size(); i++) {
				if (acquirable(images[i])) continue;
				if (auto* old_image = texture_cache.m_slot_images.try_get(images[i].image_id)) {
					old_image->binding = {};
				}
				if (null) {
					report();
					static std::atomic<uint32_t> reports {0};
					if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
						std::printf("RebindImages: shader 0x%016" PRIx64 " image %u does not settle, bound as null\n",
						            program.shader_hash, i);
					const auto& resource = program.info.images[i];
					auto        desc     = NullTextureDesc(resource, resource.written ? TextureCache::BindingType::Storage
					                                                                  : TextureCache::BindingType::Texture);
					const auto  id       = texture_cache.FindImage(desc);
					images[i]            = {id, nullptr, std::move(desc)};
				} else {
					images[i] = ResolveTexture(program.info.images[i], snapshot.images[i]);
				}
				BindImage(images[i].image_id, images[i].desc.type == TextureCache::BindingType::Storage);
			}
		}
		if (AcquireImages(prepared) && std::ranges::all_of(images, acquirable)) return;
	}
}

// A dynamic storage binding's levels and the level of its view `mip`: a null image's (bind_null: no image could be made,
// issue #53) one level stands for each level the shader picks. (Out of AcquireImages, whose control flow and so its PGO
// profile stay as they were.)
[[gnu::noinline]] static uint32_t DynamicStorageLevels(const TextureBinding& binding, uint32_t mip_count) {
	return binding.desc.info.data.Empty() ? mip_count : binding.desc.view_info.level_count;
}
[[gnu::noinline]] static uint32_t DynamicStorageLevel(const TextureBinding& binding, uint32_t mip) {
	return binding.desc.info.data.Empty() ? 0u : mip;
}

bool RenderExecutor::AcquireImages(PreparedBindings& prepared) {
	const auto& program       = *prepared.runtime->program;
	auto&       images        = prepared.images;
	auto&       texture_cache = m_context.GetTextureCache();
	if (TexHuecos::On()) TexHuecos::t_shader = program.shader_hash; // (TEX-HUECOS)
	for (uint32_t i = 0; i < program.info.images.size(); i++) {
		auto& binding = images[i];
		// An earlier acquisition took this image away: RebindImages resolves and acquires again.
		if (!AcquirableImage(binding)) return false;
		binding.mip_views.clear();
		const auto& resource = program.info.images[i];
		if (resource.mip_mode == ShaderRecompiler::IR::ImageMipMode::DynamicStorage) {
			EXIT_IF(resource.mip_count == 0u ||
			        resource.mip_count != DynamicStorageLevels(binding, resource.mip_count));
			binding.mip_views.reserve(resource.mip_count);
			for (uint32_t mip = 0; mip < resource.mip_count; mip++) {
				auto desc = binding.desc;
				desc.view_info.base_level += DynamicStorageLevel(binding, mip);
				desc.view_info.level_count = 1;
				binding.mip_views.push_back(texture_cache.FindTexture(binding.image_id, desc));
			}
			binding.image_view = binding.mip_views.front();
		} else {
			auto desc = binding.desc;
			if (desc.type == TextureCache::BindingType::Storage) {
				desc.view_info.level_count = 1;
			}
			binding.image_view = texture_cache.FindTexture(binding.image_id, desc);
		}
		auto&      image   = texture_cache.GetImage(binding.image_id);
		const bool storage = binding.desc.type == TextureCache::BindingType::Storage;
		if (storage && !image.usage.storage) ++image.validity;
		image.usage.storage |= storage;
		image.usage.texture |= !storage;
		const auto host_view =
		    std::ranges::find(image.views, binding.image_view, &CachedImageView::view);
		if (host_view != image.views.end()) {
			auto& sampled = program.stage == ShaderType::Pixel
			                    ? image.binding.pixel_sampled_aspects
			                    : image.binding.other_sampled_aspects;
			sampled |= host_view->info.aspect;
		}
	}
	return true;
}

RenderExecutor::GraphicsBindings
RenderExecutor::PrepareGraphicsBindings(const ShaderStageRuntime& vertex,
                                        const ShaderStageRuntime& pixel, bool pixel_active) {
	GraphicsBindings bindings;
	PrepareGraphicsBindingsInto(vertex, pixel, pixel_active, bindings);
	return bindings;
}

void RenderExecutor::PrepareGraphicsBindingsInto(const ShaderStageRuntime& vertex,
                                                  const ShaderStageRuntime& pixel,
                                                  bool pixel_active, GraphicsBindings& bindings) {
	thread_local PreparedBindings bindt_v, bindt_p; // [MT-BINDT]
	thread_local std::vector<Mt::BindingsT::Pendiente> bindt_pv, bindt_pp; // [MT-BINDT]
	uint32_t bindt_mv = 0, bindt_mp = 0; // [MT-BINDT]
	const bool bindt = BindTActivo(); // [MT-BINDT]
	if (bindt) bindt_mv = PrepareBindingsT(vertex, bindt_v, &bindt_pv), bindt_mp = pixel_active ? PrepareBindingsT(pixel, bindt_p, &bindt_pp) : 0; // [MT-BINDT]
	PrepareBindingsInto(vertex, bindings.vertex);
	if (pixel_active) {
		if (!bindings.pixel) bindings.pixel.emplace();
		PrepareBindingsInto(pixel, *bindings.pixel);
	} else {
		bindings.pixel.reset();
	}
	FindBuffers(bindings.vertex);
	if (bindings.pixel) {
		FindBuffers(*bindings.pixel);
	}
	PrepareBdaBindings(bindings.vertex, bindings.pixel ? &*bindings.pixel : nullptr);
	auto&    cache = m_context.GetBufferCache();
	uint64_t epoch = cache.UnregisterEpoch();
	RebindBuffers(bindings.vertex);
	if (bindings.pixel) {
		RebindBuffers(*bindings.pixel);
	}
	RebindImages(bindings.vertex);
	if (bindings.pixel) {
		RebindImages(*bindings.pixel);
	}
	// A buffer resolved here can be joined into a new one by what comes after it (a later buffer's lookup, an image's
	// refresh asking the buffer cache for its bytes): the old Vulkan buffer no longer owns the bytes, and the draw's writes
	// there are lost (an 8 GB laptop's culling chain hung on counts it read later, 10-18). Resolved again until nothing was
	// unregistered meanwhile.
	for (uint32_t attempt = 0; attempt < 4 && cache.UnregisterEpoch() != epoch; ++attempt) {
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
			std::printf("Bindings: a buffer was unregistered while a draw's bindings were made (VS 0x%016llx), resolved again\n",
			            static_cast<unsigned long long>(bindings.vertex.runtime->program->shader_hash));
		epoch = cache.UnregisterEpoch();
		RebindBuffers(bindings.vertex);
		if (bindings.pixel) {
			RebindBuffers(*bindings.pixel);
		}
	}
	if (bindt) VerificaBindingsT(bindt_v, bindt_mv, bindings.vertex, 'v', bindt_pv); // [MT-BINDT]
	if (bindt && bindings.pixel) VerificaBindingsT(bindt_p, bindt_mp, *bindings.pixel, 'p', bindt_pp); // [MT-BINDT]
	if (bindt && t_bindt_foto) { // (la foto de esta draw, compuesta en T antes: mismo resumen que la serie) // [MT-BINDT]
		t_bindt_foto = false; // [MT-BINDT]
		const uint64_t h = HashBindings(bindings.vertex, bindings.pixel ? &*bindings.pixel : nullptr); // [MT-BINDT]
		const std::lock_guard lock(g_bindt_mutex); // [MT-BINDT]
		auto& b = g_bindt_foto; // [MT-BINDT]
		++b.draws, ++b.motivo[std::min<uint32_t>(t_bindt_foto_motivo, 159)]; // [MT-BINDT]
		if (t_bindt_foto_motivo == 0) ++b.compuestas, ++(t_bindt_foto_hash == h ? b.iguales : b.dif); // [MT-BINDT]
	} // [MT-BINDT]
}

void RenderExecutor::PrepareBdaBindings(const PreparedBindings& first, const PreparedBindings* second) {
	const bool first_dma = first.runtime->program->info.uses_dma;
	const bool second_dma = second && second->runtime->program->info.uses_dma;
	if (!first_dma && !second_dma) return;
	// (Reused per thread: every dispatch with flat or global reads prepares them.)
	thread_local std::vector<GuestRange> first_ranges, second_ranges;
	first_ranges.clear();
	second_ranges.clear();
	BdaRepite::Scope repite; // (bda-repite, KYTY_TECHO: solo mide)
	if (repite.on) {
		if (first_dma)
			BdaRepite::AddStage(repite.key, 0, first.runtime->program->bda_read_plan, first.runtime->resources.user_data,
			                    first.runtime->resources.flattened_srt);
		if (second_dma)
			BdaRepite::AddStage(repite.key, 1, second->runtime->program->bda_read_plan, second->runtime->resources.user_data,
			                    second->runtime->resources.flattened_srt);
	}
	const bool bounded = (!first_dma || ShaderRecompiler::IR::EvaluateBdaReadPlan(
	    first.runtime->program->bda_read_plan, first.runtime->resources, first_ranges)) &&
	    (!second_dma || ShaderRecompiler::IR::EvaluateBdaReadPlan(
	    second->runtime->program->bda_read_plan, second->runtime->resources, second_ranges));
	if (bounded) {
		first_ranges.insert(first_ranges.end(), second_ranges.begin(), second_ranges.end());
		repite.Eval(true, first_ranges);
		if (m_context.GetGpuResources().PrepareBdaReadRanges(first_ranges)) return;
	} else {
		repite.Eval(false, {});
	}
	m_context.GetGpuResources().PrepareBda();
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-descriptor-packet.inc"
#endif

// The descriptor writes of one stage, in the translated pipeline's layout (set 0: one binding per stage and kind, the
// resources in program.bindings.descriptors order). The vectors are reserved by the caller (pointers into them stay).
// (desc-mt) Shared by CommitBindings and DescriptorSetBuilderMt: the same layout by construction.
static void AppendNativeWrites(RenderContext& context, const PreparedBindings& descriptors,
                               std::vector<vk::DescriptorBufferInfo>& out_buffers,
                               std::vector<vk::DescriptorImageInfo>& out_images,
                               std::vector<vk::WriteDescriptorSet>& out_writes, std::vector<uint32_t>& occurrences) {
	const auto& program = *descriptors.runtime->program;

	occurrences.assign(descriptors.images.size(), 0);
	for (const auto& binding: program.bindings.descriptors) {
		vk::WriteDescriptorSet write {};
		write.dstBinding     = ShaderRecompiler::IR::NativeBinding(program.stage, binding.kind);
		write.descriptorType = NativeDescriptorType(binding.kind);
		write.descriptorCount   = NativeDescriptorCount(binding);
		const auto buffer_start = out_buffers.size();
		const auto image_start  = out_images.size();
		if (ShaderRecompiler::IR::ImageBindingResourceClass(binding.kind) !=
		    ShaderRecompiler::IR::ImageResourceClass::None) {
			for (const auto resource: binding.resources) {
				out_images.push_back(MakeImageInfo(
				    descriptors.images.at(resource), occurrences.at(resource)++));
			}
		} else {
			switch (binding.kind) {
				case BindingKind::Buffers:
					for (const auto resource: binding.resources) {
						const auto& view = descriptors.buffers.at(resource);
						EXIT_IF(view.buffer == nullptr);
						out_buffers.push_back(view);
					}
					break;
				case BindingKind::LodStats: {
					const auto* buffer = context.GetBufferCache().GetLodStatsBuffer();
					out_buffers.emplace_back(buffer->Handle(), 0, buffer->Size());
					break;
				}
				case BindingKind::BdaPagetable:
				case BindingKind::FaultBuffer: {
					auto&       cache      = context.GetBufferCache();
					const auto* bda_buffer = binding.kind == BindingKind::BdaPagetable
					                             ? cache.GetBdaPageTableBuffer()
					                             : cache.GetFaultBuffer();
					out_buffers.emplace_back(bda_buffer->Handle(), 0,
					                                  bda_buffer->Size());
					break;
				}
				case BindingKind::FlattenedSrt:
				case BindingKind::ShaderData:
				case BindingKind::Gds: {
					const vk::DescriptorBufferInfo* view = &descriptors.gds;
					if (binding.kind == BindingKind::FlattenedSrt) {
						view = &descriptors.flattened_srt;
					} else if (binding.kind == BindingKind::ShaderData) {
						view = &descriptors.shader_data_buffer;
					}
					EXIT_IF(view->buffer == nullptr);
					out_buffers.push_back(*view);
					break;
				}
				case BindingKind::Samplers:
					for (const auto resource: binding.resources) {
						const auto sampler = descriptors.samplers.at(resource);
						EXIT_IF(sampler == nullptr);
						out_images.emplace_back(sampler, nullptr,
						                                 vk::ImageLayout::eUndefined);
					}
					break;
				case BindingKind::Count: EXIT("invalid descriptor binding kind");
			}
		}
		if (out_buffers.size() != buffer_start) {
			write.pBufferInfo = out_buffers.data() + buffer_start;
		}
		if (out_images.size() != image_start) {
			write.pImageInfo = out_images.data() + image_start;
		}
		out_writes.push_back(write);
	}
	for (uint32_t i = 0; i < descriptors.images.size(); i++) {
		const auto expected =
		    descriptors.images[i].mip_views.empty()
		        ? 1u
		        : static_cast<uint32_t>(descriptors.images[i].mip_views.size());
		EXIT_IF(occurrences[i] != expected);
	}
}

void RenderExecutor::CommitBindings(CommandBuffer&                     buffer,
                                    vk::PipelineBindPoint              pipeline_bind_point,
                                    const PipelineCache::Pipeline&     pipeline,
                                    std::span<PreparedBindings* const> prepared_bindings, bool compute_chain) {
	// Every transition below prepares the one draw or dispatch that follows this
	// call, and none of them records a command, so repeats inside it are safe to
	// drop.
	const TransitGroup transit_group;
	KYTY_PROFILER_FUNCTION();
	auto   vk_buffer        = compute_chain ? buffer.ChainHandle() : buffer.Handle();
	size_t descriptor_count = 0;
	size_t write_count      = 0;
	ShaderRecompiler::IR::PushData push_data;
	bool                           has_push_data = false;
	constexpr auto                 GraphicsStages = vk::ShaderStageFlagBits::eVertex |
	                                                vk::ShaderStageFlagBits::eMeshEXT |
	                                                vk::ShaderStageFlagBits::eFragment;
	vk::ShaderStageFlags push_stages = pipeline_bind_point == vk::PipelineBindPoint::eGraphics
	                                       ? vk::ShaderStageFlagBits::eFragment
	                                       : vk::ShaderStageFlags {};
	for (const auto* prepared: prepared_bindings) {
		EXIT_IF(prepared == nullptr || prepared->runtime == nullptr || !*prepared->runtime);
		const auto& program = *prepared->runtime->program;
		write_count += program.bindings.descriptors.size();
		for (const auto& binding: program.bindings.descriptors) {
			descriptor_count += NativeDescriptorCount(binding);
		}
		const auto shader_stage = NativeShaderStage(program.stage);
		push_stages |= shader_stage;
		EXIT_IF((pipeline_bind_point == vk::PipelineBindPoint::eGraphics &&
		         (shader_stage & GraphicsStages) == vk::ShaderStageFlags {}) ||
		        (pipeline_bind_point == vk::PipelineBindPoint::eCompute &&
		         shader_stage != vk::ShaderStageFlagBits::eCompute));
	}
	m_descriptor_buffers.clear();
	m_descriptor_images.clear();
	m_descriptor_writes.clear();
	m_descriptor_buffers.reserve(descriptor_count);
	m_descriptor_images.reserve(descriptor_count);
	m_descriptor_writes.reserve(write_count);

	for (auto* prepared: prepared_bindings) {
		const auto& program       = *prepared->runtime->program;
		auto&       descriptors   = *prepared;
		const auto  shader_stage  = NativeShaderStage(program.stage);
		const auto  shader_stages = ShaderPipelineStages(shader_stage);
		if (descriptors.gds.buffer != nullptr) {
			buffer.EndRendering();
			const auto barrier = MakeGdsDependency(descriptors.gds.buffer);
			vk_buffer.pipelineBarrier(
			    vk::PipelineStageFlagBits::eHost | vk::PipelineStageFlagBits::eTransfer |
			        vk::PipelineStageFlagBits::eAllGraphics |
			        vk::PipelineStageFlagBits::eComputeShader,
			    shader_stages, vk::DependencyFlags {}, 0, nullptr, 1, &barrier, 0, nullptr);
		}

		for (uint32_t i = 0; i < program.info.images.size(); i++) {
			auto& image   = m_context.GetTextureCache().GetImage(descriptors.images[i].image_id);
			auto& binding = descriptors.images[i];
			const auto&                 view = binding.desc.view_info;
			const ImageSubresourceRange range {view.base_level, view.level_count, view.base_layer,
			                                   view.layer_count};
			const bool storage = binding.desc.type == TextureCache::BindingType::Storage;
			if (image.info.data.Empty()) {
				image.Transit(vk::ImageLayout::eGeneral,
				              storage ? vk::AccessFlagBits2::eShaderRead |
				                            vk::AccessFlagBits2::eShaderWrite
				                      : vk::AccessFlagBits2::eShaderRead,
				              range, vk_buffer);
			} else if (image.binding.is_target) {
				const auto layout = image.binding.attachment_layout;
				EXIT_IF(layout == vk::ImageLayout::eUndefined);
				if (image.info.IsDepth()) {
					const auto host_view =
					    std::ranges::find(image.views, binding.image_view, &CachedImageView::view);
					EXIT_IF(storage || host_view == image.views.end());
					const auto aspect = host_view->info.aspect;
					const bool depth_feedback =
					    layout == vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT &&
					    program.stage == ShaderType::Pixel;
					const bool general = layout == vk::ImageLayout::eGeneral;
					const bool depth_read =
					    general || depth_feedback || layout == vk::ImageLayout::eDepthReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthStencilReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal;
					const bool stencil_read =
					    general || layout == vk::ImageLayout::eStencilReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthStencilReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal;
					if ((aspect & vk::ImageAspectFlagBits::eDepth && !depth_read) ||
					    (aspect & vk::ImageAspectFlagBits::eStencil && !stencil_read)) {
						EXIT("sampling a writable depth/stencil attachment aspect\n");
					}
				}
				image.Transit(layout,
				              image.binding.attachment_access | vk::AccessFlagBits2::eShaderRead |
				                  (image.binding.shader_write ? vk::AccessFlagBits2::eShaderWrite
				                                              : vk::AccessFlags2 {}),
				              {}, vk_buffer);
			} else if (image.binding.force_general && !image.info.IsDepth()) {
				const vk::AccessFlags2 storage_access = image.binding.shader_write
				                                            ? vk::AccessFlagBits2::eShaderWrite
				                                            : vk::AccessFlags2 {};
				// (velas-amd) A draw's shader reads the image it writes (the deferred decals' G-buffer): ordered after
				// the last draw's write with KYTY_DRAW_READ_AFTER_WRITE (Image::GetBarriers). A dispatch is ordered by
				// the game's own barriers.
				const bool read_after_write =
				    image.binding.shader_write && pipeline_bind_point == vk::PipelineBindPoint::eGraphics;
				if (read_after_write) Image::SetDrawReadAfterWrite(true);
				image.Transit(vk::ImageLayout::eGeneral,
				              vk::AccessFlagBits2::eShaderRead | storage_access, {}, vk_buffer);
				if (read_after_write) Image::SetDrawReadAfterWrite(false);
			} else if (storage) {
				image.Transit(vk::ImageLayout::eGeneral,
				              vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite,
				              range, vk_buffer);
			} else {
				image.Transit(image.info.IsDepth() ? vk::ImageLayout::eDepthStencilReadOnlyOptimal
				                                   : vk::ImageLayout::eShaderReadOnlyOptimal,
				              vk::AccessFlagBits2::eShaderRead, range, vk_buffer);
			}
			binding.layout = image.backing.state.layout;
			if (CacheMt::Mode() == 2 && !storage) { // (desc-mt: la disposicion que da ResolveTextureMt)
				TextureBinding mt_tex;
				if (ResolveTextureMt(program.info.images[i], prepared->runtime->resources.images[i], mt_tex) &&
				    mt_tex.image_id == binding.image_id) {
					t_desc_mt.layout_checked++;
					if (mt_tex.layout != binding.layout)
						DescMtDiff("T# disposicion", static_cast<uint64_t>(mt_tex.layout),
						           static_cast<uint64_t>(binding.layout));
				}
			}
		}

	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	if (RecordLocalDescriptors(m_context, vk_buffer, pipeline_bind_point, pipeline,
	                           prepared_bindings, m_descriptor_buffers, m_descriptor_images)) return;
#endif

	for (auto* prepared: prepared_bindings) {
		const auto& program = *prepared->runtime->program;
		AppendNativeWrites(m_context, *prepared, m_descriptor_buffers, m_descriptor_images, m_descriptor_writes,
		                   m_image_occurrences);

		const auto shader_data_dwords = program.bindings.ShaderDataDwords();
		EXIT_IF(prepared->shader_data.size() != shader_data_dwords);
		if (program.bindings.UsesPushData()) {
			std::ranges::copy(prepared->shader_data,
			                  push_data.dwords.begin() + program.bindings.push_data_start_dword);
			has_push_data = true;
		}
	}

	if (has_push_data) {
		vk_buffer.pushConstants(pipeline.pipeline_layout, push_stages, 0, sizeof(push_data),
		                        push_data.dwords.data());
	}

	if (!m_descriptor_writes.empty()) {
		EXIT_IF(pipeline.descriptor_set_layout == nullptr);
		if (pipeline.uses_push_descriptors) {
			vk_buffer.pushDescriptorSetKHR(pipeline_bind_point, pipeline.pipeline_layout, 0,
			                               static_cast<uint32_t>(m_descriptor_writes.size()),
			                               m_descriptor_writes.data());
		} else {
			const auto set = m_context.GetDescriptorHeap().Commit(pipeline.descriptor_set_layout);
			for (auto& write: m_descriptor_writes) {
				write.dstSet = set;
			}
			m_context.GetGraphics().device.updateDescriptorSets(
			    static_cast<uint32_t>(m_descriptor_writes.size()), m_descriptor_writes.data(), 0,
			    nullptr);
			vk_buffer.bindDescriptorSets(pipeline_bind_point, pipeline.pipeline_layout, 0, 1, &set,
			                             0, nullptr);
		}
	}
}

// (pg5) GetImage toca la LRU (TouchImage): con el modo activo (prevalidacion), TryGetImage, sin efectos.
static Image& ImagenCommitMt(TextureCache& cache, ImageId id) {
	if (::Libs::Graphics::Mt::Prohibido::Activo()) {
		Image* image = cache.TryGetImage(id);
		EXIT_IF(image == nullptr);
		return *image;
	}
	return cache.GetImage(id);
}

// (mt PROHIBIDO GRABAR, pg5, docs §25 B2) Los Transit de TEXTURAS de CommitBindings, sin el resto de CommitBindings: la
// fase en orden MT los hace al materializar una draw (modo apagado: la misma llamada que la serie, con todos sus efectos
// sin comando) porque la grabacion T del secundario no transita; y la prevalidacion los consulta con el modo activo (Transit
// solo pregunta). El bloque es COPIA LITERAL del de CommitBindings (tests/TexturasCommitCheck.py lo compara). `apunta`:
// binding.layout como CommitBindings (falso al prevalidar: sin efectos). Nadie lo llama con KYTY_MT=0.
void RenderExecutor::TransitaTexturasCommit(vk::CommandBuffer vk_buffer, vk::PipelineBindPoint pipeline_bind_point,
                                            std::span<PreparedBindings* const> prepared_bindings, bool apunta) {
	const TransitGroup transit_group;
	for (auto* prepared: prepared_bindings) {
		const auto& program     = *prepared->runtime->program;
		auto&       descriptors = *prepared;
		if (descriptors.gds.buffer != nullptr && ::Libs::Graphics::Mt::Prohibido::Necesita(::Libs::Graphics::Mt::Prohibido::Punto::Barrera))
			return; // (la barrera de GDS de CommitBindings; con el modo apagado la pone CommitBindings, no esto)
		for (uint32_t i = 0; i < program.info.images.size(); i++) {
			auto& image   = ImagenCommitMt(m_context.GetTextureCache(), descriptors.images[i].image_id);
			auto& binding = descriptors.images[i];
			const auto&                 view = binding.desc.view_info;
			const ImageSubresourceRange range {view.base_level, view.level_count, view.base_layer,
			                                   view.layer_count};
			const bool storage = binding.desc.type == TextureCache::BindingType::Storage;
			if (image.info.data.Empty()) {
				image.Transit(vk::ImageLayout::eGeneral,
				              storage ? vk::AccessFlagBits2::eShaderRead |
				                            vk::AccessFlagBits2::eShaderWrite
				                      : vk::AccessFlagBits2::eShaderRead,
				              range, vk_buffer);
			} else if (image.binding.is_target) {
				const auto layout = image.binding.attachment_layout;
				EXIT_IF(layout == vk::ImageLayout::eUndefined);
				if (image.info.IsDepth()) {
					const auto host_view =
					    std::ranges::find(image.views, binding.image_view, &CachedImageView::view);
					EXIT_IF(storage || host_view == image.views.end());
					const auto aspect = host_view->info.aspect;
					const bool depth_feedback =
					    layout == vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT &&
					    program.stage == ShaderType::Pixel;
					const bool general = layout == vk::ImageLayout::eGeneral;
					const bool depth_read =
					    general || depth_feedback || layout == vk::ImageLayout::eDepthReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthStencilReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal;
					const bool stencil_read =
					    general || layout == vk::ImageLayout::eStencilReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthStencilReadOnlyOptimal ||
					    layout == vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal;
					if ((aspect & vk::ImageAspectFlagBits::eDepth && !depth_read) ||
					    (aspect & vk::ImageAspectFlagBits::eStencil && !stencil_read)) {
						EXIT("sampling a writable depth/stencil attachment aspect\n");
					}
				}
				image.Transit(layout,
				              image.binding.attachment_access | vk::AccessFlagBits2::eShaderRead |
				                  (image.binding.shader_write ? vk::AccessFlagBits2::eShaderWrite
				                                              : vk::AccessFlags2 {}),
				              {}, vk_buffer);
			} else if (image.binding.force_general && !image.info.IsDepth()) {
				const vk::AccessFlags2 storage_access = image.binding.shader_write
				                                            ? vk::AccessFlagBits2::eShaderWrite
				                                            : vk::AccessFlags2 {};
				// (velas-amd) A draw's shader reads the image it writes (the deferred decals' G-buffer): ordered after
				// the last draw's write with KYTY_DRAW_READ_AFTER_WRITE (Image::GetBarriers). A dispatch is ordered by
				// the game's own barriers.
				const bool read_after_write =
				    image.binding.shader_write && pipeline_bind_point == vk::PipelineBindPoint::eGraphics;
				if (read_after_write) Image::SetDrawReadAfterWrite(true);
				image.Transit(vk::ImageLayout::eGeneral,
				              vk::AccessFlagBits2::eShaderRead | storage_access, {}, vk_buffer);
				if (read_after_write) Image::SetDrawReadAfterWrite(false);
			} else if (storage) {
				image.Transit(vk::ImageLayout::eGeneral,
				              vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite,
				              range, vk_buffer);
			} else {
				image.Transit(image.info.IsDepth() ? vk::ImageLayout::eDepthStencilReadOnlyOptimal
				                                   : vk::ImageLayout::eShaderReadOnlyOptimal,
				              vk::AccessFlagBits2::eShaderRead, range, vk_buffer);
			}
			if (apunta) binding.layout = image.backing.state.layout;
		}
	}
}

// (desc-mt) DescriptorSetBuilderMt: ver descriptorsMt.h.
namespace {
constexpr uint32_t   DescMtPoolSets  = 1024;
constexpr std::array DescMtPoolSizes = {
    vk::DescriptorPoolSize {vk::DescriptorType::eStorageBuffer, 8192},
    vk::DescriptorPoolSize {vk::DescriptorType::eSampledImage, 8192},
    vk::DescriptorPoolSize {vk::DescriptorType::eStorageImage, 1024},
    vk::DescriptorPoolSize {vk::DescriptorType::eSampler, 1024},
}; // (los mismos que DescriptorHeap)
} // namespace

DescriptorSetBuilderMt::DescriptorSetBuilderMt(RenderContext& context): m_context(context) {}

DescriptorSetBuilderMt::~DescriptorSetBuilderMt() {
	auto& device = m_context.GetGraphics().device;
	if (m_pool) device.destroyDescriptorPool(m_pool, nullptr);
	for (const auto& [pool, tick]: m_used) device.destroyDescriptorPool(pool, nullptr);
	for (const auto pool: m_free) device.destroyDescriptorPool(pool, nullptr);
}

void DescriptorSetBuilderMt::Recycle(uint64_t completed_tick) {
	auto& device = m_context.GetGraphics().device;
	while (!m_used.empty() && m_used.front().second <= completed_tick) {
		EXIT_IF(device.resetDescriptorPool(m_used.front().first, {}) != vk::Result::eSuccess);
		m_free.push_back(m_used.front().first);
		m_used.pop_front();
	}
}

void DescriptorSetBuilderMt::NewPool() {
	if (m_pool) m_used.emplace_back(m_pool, m_pool_tick);
	m_pool_tick = 0;
	if (!m_free.empty()) {
		m_pool = m_free.back();
		m_free.pop_back();
		return;
	}
	vk::DescriptorPoolCreateInfo create {};
	create.maxSets       = DescMtPoolSets;
	create.poolSizeCount = static_cast<uint32_t>(DescMtPoolSizes.size());
	create.pPoolSizes    = DescMtPoolSizes.data();
	EXIT_IF(m_context.GetGraphics().device.createDescriptorPool(&create, nullptr, &m_pool) != vk::Result::eSuccess);
}

vk::DescriptorSet DescriptorSetBuilderMt::Allocate(vk::DescriptorSetLayout layout, uint64_t tick) {
	for (int attempt = 0; attempt < 2; attempt++) {
		if (!m_pool) NewPool();
		vk::DescriptorSetAllocateInfo allocate {};
		allocate.descriptorPool     = m_pool;
		allocate.descriptorSetCount = 1;
		allocate.pSetLayouts        = &layout;
		vk::DescriptorSet set;
		const auto        result = m_context.GetGraphics().device.allocateDescriptorSets(&allocate, &set);
		if (result == vk::Result::eSuccess) {
			m_pool_tick = std::max(m_pool_tick, tick);
			return set;
		}
		EXIT_IF(result != vk::Result::eErrorOutOfPoolMemory && result != vk::Result::eErrorFragmentedPool);
		NewPool();
	}
	return nullptr;
}

bool DescriptorSetBuilderMt::BuildWrites(vk::PipelineBindPoint bind_point, std::span<const PreparedBindings* const> prepared,
                                         Output& out) {
	out = Output {};
	// (mt, revision M2) La generacion de la tabla BDA ANTES de leer nada (GrowBdaTable publica la tabla y luego sube la
	// generacion): si la tabla cambia despues, la union ve otra generacion y descarta.
	out.globales[0] = BufferCache::BdaTableGeneration();
	out.push_stages = bind_point == vk::PipelineBindPoint::eGraphics ? vk::ShaderStageFlagBits::eFragment
	                                                                  : vk::ShaderStageFlags {};
	size_t descriptor_count = 0, write_count = 0;
	for (const auto* p: prepared) {
		if (p == nullptr || p->runtime == nullptr || !*p->runtime) return false;
		if (p->gds.buffer != nullptr) return false; // (barrera de GDS: hilo de render)
		const auto& program = *p->runtime->program;
		for (const auto& image: p->images)
			if (!image.image_id || image.layout == vk::ImageLayout::eUndefined ||
			    image.desc.type == TextureCache::BindingType::Storage)
				return false;
		for (const auto sampler: p->samplers)
			if (sampler == nullptr) return false;
		if (p->buffers.size() != program.info.buffers.size() || p->images.size() != program.info.images.size() ||
		    p->samplers.size() != program.info.samplers.size())
			return false;
		for (const auto& view: p->buffers)
			if (view.buffer == nullptr) return false;
		// (12-08c, log 20261208-095908-717: Fatal en MakeImageInfo desde la escena nativa) Cada vista que AppendNativeWrites
		// va a pedir (la misma cuenta de apariciones por recurso), comprobada aqui: sin vista / sin mip / indefinida = false
		// (el que llama descarta su draw), nunca EXIT en un hilo del juego. Y los buferes / shader data que exige.
		if (p->shader_data.size() != program.bindings.ShaderDataDwords()) return false;
		m_occurrences.assign(p->images.size(), 0);
		for (const auto& binding: program.bindings.descriptors) {
			if (ShaderRecompiler::IR::ImageBindingResourceClass(binding.kind) != ShaderRecompiler::IR::ImageResourceClass::None) {
				for (const auto resource: binding.resources) {
					if (resource >= p->images.size()) return false;
					const auto&    t       = p->images[resource];
					const uint32_t element = m_occurrences[resource]++;
					const vk::ImageView view = t.mip_views.empty() ? (element == 0u ? t.image_view : vk::ImageView {})
					                                               : (element < t.mip_views.size() ? t.mip_views[element] : vk::ImageView {});
					if (!t.image_id || view == nullptr || t.layout == vk::ImageLayout::eUndefined) return false;
				}
			} else if (binding.kind == BindingKind::Buffers) {
				for (const auto resource: binding.resources)
					if (resource >= p->buffers.size() || p->buffers[resource].buffer == nullptr) return false;
			} else if (binding.kind == BindingKind::Samplers) {
				for (const auto resource: binding.resources)
					if (resource >= p->samplers.size() || p->samplers[resource] == nullptr) return false;
			}
		}
		for (uint32_t i = 0; i < p->images.size(); ++i) // (la cuenta final de AppendNativeWrites: una por mip)
			if (m_occurrences[i] != (p->images[i].mip_views.empty() ? 1u : static_cast<uint32_t>(p->images[i].mip_views.size())))
				return false;
		for (const auto& binding: program.bindings.descriptors) { // (lo que AppendNativeWrites exige: aqui, sin EXIT)
			if (binding.kind == BindingKind::FlattenedSrt && p->flattened_srt.buffer == nullptr) return false;
			if (binding.kind == BindingKind::ShaderData && p->shader_data_buffer.buffer == nullptr) return false;
			if (binding.kind == BindingKind::Gds) return false;
			if (binding.kind == BindingKind::BdaPagetable &&
			    m_context.GetBufferCache().GetBdaPageTableBuffer() == nullptr)
				return false;
		}
		write_count += program.bindings.descriptors.size();
		for (const auto& binding: program.bindings.descriptors) descriptor_count += NativeDescriptorCount(binding);
		out.push_stages |= NativeShaderStage(program.stage);
	}
	m_buffers.clear();
	m_images.clear();
	m_writes.clear();
	m_buffers.reserve(descriptor_count);
	m_images.reserve(descriptor_count);
	m_writes.reserve(write_count);
	for (const auto* p: prepared) {
		const auto& program = *p->runtime->program;
		AppendNativeWrites(m_context, *p, m_buffers, m_images, m_writes, m_occurrences);
		EXIT_IF(p->shader_data.size() != program.bindings.ShaderDataDwords());
		if (program.bindings.UsesPushData()) {
			std::ranges::copy(p->shader_data, out.push_data.dwords.begin() + program.bindings.push_data_start_dword);
			out.has_push_data = true;
		}
	}
	out.writes = m_writes;
	{
		auto& cache     = m_context.GetBufferCache();
		out.globales[1] = reinterpret_cast<uintptr_t>(cache.GetBdaPageTableBuffer());
		out.globales[2] = reinterpret_cast<uintptr_t>(cache.GetFaultBuffer());
		out.globales[3] = reinterpret_cast<uintptr_t>(cache.GetLodStatsBuffer());
	}
	return true;
}

bool DescriptorSetBuilderMt::Build(vk::PipelineBindPoint bind_point, const PipelineCache::Pipeline& pipeline,
                                   std::span<const PreparedBindings* const> prepared, uint64_t tick, Output& out) {
	if (!BuildWrites(bind_point, prepared, out)) return false;
	out.writes = {};
	if (m_writes.empty()) return true;
	if (pipeline.descriptor_set_layout == nullptr) return false;
	if (pipeline.uses_push_descriptors) {
		out.push   = true;
		out.writes = m_writes;
		return true;
	}
	out.set = Allocate(pipeline.descriptor_set_layout, tick);
	if (!out.set) return false;
	for (auto& write: m_writes) write.dstSet = out.set;
	// (vkUpdateDescriptorSets: sets distintos desde hilos distintos, el pool de este hilo: sin sincronizacion externa)
	m_context.GetGraphics().device.updateDescriptorSets(static_cast<uint32_t>(m_writes.size()), m_writes.data(), 0,
	                                                     nullptr);
	out.writes = m_writes;
	return true;
}

void DescriptorSetBuilderMt::Record(vk::CommandBuffer cb, vk::PipelineBindPoint bind_point,
                                    const PipelineCache::Pipeline& pipeline, const Output& out) {
	if (out.has_push_data)
		cb.pushConstants(pipeline.pipeline_layout, out.push_stages, 0, sizeof(out.push_data),
		                 out.push_data.dwords.data());
	if (out.push) {
		cb.pushDescriptorSetKHR(bind_point, pipeline.pipeline_layout, 0, static_cast<uint32_t>(out.writes.size()),
		                        out.writes.data());
	} else if (out.set) {
		cb.bindDescriptorSets(bind_point, pipeline.pipeline_layout, 0, 1, &out.set, 0, nullptr);
	}
}

} // namespace Libs::Graphics
