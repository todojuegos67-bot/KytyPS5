#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/shader/recompiler/backend/spirv/spirvEmitterInternal.h"
#include "graphics/shader/recompiler/frontend/decode/ImageOps.h"

#include "parpadeos.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstdio>

namespace Libs::Graphics::ShaderRecompiler::Spirv::Emitter {
namespace {

// Experimental PS5 feedback path. The report packing is inferred from the game's
// consumer; only implicit-LOD 2D pixel samples are instrumented for now.
void EmitLodStats(EmitterState& state, uint32_t resource, uint32_t sampled,
                  uint32_t coordinate, uint32_t bias) {
	if (state.lod_stats_variable == 0) return;
	// (KYTY_SPEC_PAIR_DENSE_INDIRECT: a table program's words in its block, BindingLayout::lod_stats_in_block.)
	const auto metadata =
	    state.program.bindings.lod_stats_in_block
	        ? EmitTableBlockLoad(state, ConstantU32(state, state.program.table_plan.LodStatsBlockDword() + resource))
	        : EmitShaderDataDwordLoad(state, state.program.bindings.LodStatsDword() + resource);
	const auto enabled = state.builder.AllocateId();
	state.builder.AddFunction({OpINotEqual, TypeBool(state), enabled,
	    EmitBinaryU32(state, OpBitwiseAnd, metadata, ConstantU32(state, 0x80000000u)), ConstantU32(state, 0)});
	// Keep the derivative query outside the enable branch. Vulkan's second
	// component is unclamped, relative to the image view's base mip.
	const auto query = state.builder.AllocateId();
	state.builder.AddFunction({OpImageQueryLod, TypeF32Vector(state, 2), query, sampled, coordinate});
	auto lod = state.builder.AllocateId();
	state.builder.AddFunction({OpCompositeExtract, TypeF32(state), lod, query, 1});
	if (bias != 0) {
		const auto sum = state.builder.AllocateId();
		state.builder.AddFunction({OpFAdd, TypeF32(state), sum, lod, bias});
		lod = sum;
	}
	const auto base = EmitBinaryU32(state, OpBitwiseAnd,
	    EmitBinaryU32(state, OpShiftRightLogical, metadata, ConstantU32(state, 8)), ConstantU32(state, 15));
	const auto base_f = state.builder.AllocateId();
	state.builder.AddFunction({OpConvertUToF, TypeF32(state), base_f, base});
	const auto absolute = state.builder.AllocateId();
	state.builder.AddFunction({OpFAdd, TypeF32(state), absolute, lod, base_f});
	const auto isnan = state.builder.AllocateId();
	state.builder.AddFunction({OpIsNan, TypeBool(state), isnan, absolute});
	const auto finite = state.builder.AllocateId();
	state.builder.AddFunction({OpSelect, TypeF32(state), finite, isnan, ConstantF32Value(state, 15), absolute});
	const auto clamped = state.builder.AllocateId();
	state.builder.AddFunction({OpExtInst, TypeF32(state), clamped, GlslStd450(state), GlslFClamp,
	    finite, ConstantF32Value(state, 0), ConstantF32Value(state, 15)});
	const auto mip = state.builder.AllocateId();
	state.builder.AddFunction({OpConvertFToU, TypeU32(state), mip, clamped});
	auto active = enabled;
	if (state.pixel_valid_mask_variable != 0) {
		const auto mask = state.builder.AllocateId();
		state.builder.AddFunction({OpLoad, TypeU32(state), mask, state.pixel_valid_mask_variable});
		const auto valid = state.builder.AllocateId();
		state.builder.AddFunction({OpINotEqual, TypeBool(state), valid, mask, ConstantU32(state, 0)});
		active = state.builder.AllocateId();
		state.builder.AddFunction({OpLogicalAnd, TypeBool(state), active, enabled, valid});
	}
	if (state.lod_helper_variable != 0) {
		const auto helper = state.builder.AllocateId();
		state.builder.AddFunction({OpLoad, TypeBool(state), helper, state.lod_helper_variable});
		const auto real = state.builder.AllocateId();
		state.builder.AddFunction({OpLogicalNot, TypeBool(state), real, helper});
		const auto real_active = state.builder.AllocateId();
		state.builder.AddFunction({OpLogicalAnd, TypeBool(state), real_active, active, real});
		active = real_active;
	}
	EmitIfCondition(state, active, [&] {
		const auto counter = EmitBinaryU32(state, OpShiftLeftLogical,
		    EmitBinaryU32(state, OpBitwiseAnd, metadata, ConstantU32(state, 255)), ConstantU32(state, 2));
		const auto atomic = [&](uint32_t offset, uint32_t opcode, uint32_t value) {
			const auto ptr = state.builder.AllocateId();
			state.builder.AddFunction({OpAccessChain, TypeStorageBufferElementPointer(state), ptr,
			    state.lod_stats_variable, ConstantU32(state, 0), EmitAddU32(state, counter, ConstantU32(state, offset))});
			state.builder.AddFunction({opcode, TypeU32(state), state.builder.AllocateId(), ptr,
			    ConstantU32(state, ScopeDevice), ConstantU32(state, MemorySemanticsNone), value});
		};

		const auto threshold = EmitBinaryU32(state, OpBitwiseAnd,
		    EmitBinaryU32(state, OpShiftRightLogical, metadata, ConstantU32(state, 12)), ConstantU32(state, 4095));
		const auto threshold_f = state.builder.AllocateId();
		state.builder.AddFunction({OpConvertUToF, TypeF32(state), threshold_f, threshold});
		const auto scaled = state.builder.AllocateId();
		state.builder.AddFunction({OpFMul, TypeF32(state), scaled, clamped, ConstantF32Value(state, 256)});
		const auto warn = state.builder.AllocateId();
		state.builder.AddFunction({OpFOrdLessThan, TypeBool(state), warn, scaled, threshold_f});
		const auto increment = state.builder.AllocateId();
		state.builder.AddFunction({OpSelect, TypeU32(state), increment, warn, ConstantU32(state, 1), ConstantU32(state, 0)});
		auto output_mip = mip;
		auto output_count = ConstantU32(state, 1);
		auto output_warn = increment;
		auto write = ConstantBool(state, true);
		if (state.lod_stats_subgroup) {
			const auto scope = ConstantU32(state, ScopeSubgroup);
			const auto same_counter = state.builder.AllocateId();
			state.builder.AddFunction({OpGroupNonUniformAllEqual, TypeBool(state), same_counter, scope, counter});
			const auto reduce = [&](uint32_t op, uint32_t value) {
				const auto id = state.builder.AllocateId();
				state.builder.AddFunction({op, TypeU32(state), id, scope, 0, value});
				return id;
			};
			const auto select = [&](uint32_t grouped, uint32_t single) {
				const auto id = state.builder.AllocateId();
				state.builder.AddFunction({OpSelect, TypeU32(state), id, same_counter, grouped, single});
				return id;
			};
			output_mip = select(reduce(OpGroupNonUniformUMin, mip), mip);
			output_count = select(reduce(OpGroupNonUniformIAdd, output_count), output_count);
			output_warn = select(reduce(OpGroupNonUniformIAdd, increment), increment);
			const auto elected = state.builder.AllocateId();
			state.builder.AddFunction({OpGroupNonUniformElect, TypeBool(state), elected, scope});
			write = state.builder.AllocateId();
			// Different counters in a subgroup fall back to independent lane writes.
			state.builder.AddFunction({OpSelect, TypeBool(state), write, same_counter, elected, ConstantBool(state, true)});
		}
		const auto publish = [&] {
			atomic(0, OpAtomicUMin, output_mip);
			atomic(1, OpAtomicIAdd, output_count);
			atomic(2, OpAtomicIAdd, output_warn);
		};
		if (state.lod_stats_subgroup) EmitIfCondition(state, write, publish);
		else publish();
	});
}

uint32_t DmaskComponentIndex(uint32_t dmask, uint32_t component) {
	uint32_t index = 0;
	for (uint32_t i = 0; i < component; i++) {
		index += (dmask >> i) & 1u;
	}
	return index;
}

uint32_t DmaskComponent(uint32_t dmask, uint32_t index) {
	for (uint32_t component = 0; component < 4u; component++) {
		if (((dmask >> component) & 1u) != 0u && index-- == 0u) return component;
	}
	return 0u;
}

uint32_t ImageGatherComponent(uint32_t dmask) {
	switch (dmask) {
		case 0x2u: return 1;
		case 0x4u: return 2;
		case 0x8u: return 3;
		default: return 0;
	}
}

bool HasFlag(const IR::MemoryInfo& mem, uint32_t flag) {
	return (mem.image_sample_flags & flag) != 0u;
}

uint32_t AddressU32(ValueEmitContext& ctx, const IR::MemoryInfo& mem, const IR::Inst& address,
                    uint32_t component) {
	const auto layout = Decoder::ImageAddressComponentLayout(mem.image_sample_flags, component);
	const auto packed = layout.bit_offset / 32u;
	if (packed >= address.NumArgs()) return ConstantU32(ctx.state, 0);
	auto value = ctx.Def(address.Arg(packed));
	if (layout.bit_width == 16u) {
		if ((layout.bit_offset & 31u) != 0u) {
			value = Binary(ctx.state, OpShiftRightLogical, TypeU32(ctx.state), value,
			               ConstantU32(ctx.state, 16));
		}
		value = Binary(ctx.state, OpBitwiseAnd, TypeU32(ctx.state), value,
		               ConstantU32(ctx.state, 0xffffu));
	}
	return value;
}

uint32_t AddressF32(ValueEmitContext& ctx, const IR::MemoryInfo& mem, const IR::Inst& address,
                    uint32_t component) {
	const auto value = AddressU32(ctx, mem, address, component);
	return Decoder::ImageAddressComponentLayout(mem.image_sample_flags, component).bit_width == 16u
	           ? EmitF16BitsToF32(ctx.state, value)
	           : Unary(ctx.state, OpBitcast, TypeF32(ctx.state), value);
}

ImageSampleLayout Layout(const IR::MemoryInfo& mem, ImageDimension dimension) {
	ImageSampleLayout layout;
	uint32_t          cursor = 0;
	const auto&       info   = ImageDimensionInfoFor(dimension);
	if (HasFlag(mem, Decoder::ImageSampleFlagOffset)) layout.offset = cursor++;
	if (HasFlag(mem, Decoder::ImageSampleFlagBias)) layout.bias = cursor++;
	if (HasFlag(mem, Decoder::ImageSampleFlagCompare)) layout.dref = cursor++;
	if (HasFlag(mem, Decoder::ImageSampleFlagDerivative)) {
		layout.grad_x = cursor;
		cursor += info.spatial_components;
		layout.grad_y = cursor;
		cursor += info.spatial_components;
	}
	layout.coord = cursor;
	cursor += info.coordinate_components;
	if (HasFlag(mem, Decoder::ImageSampleFlagLod)) layout.lod = cursor++;
	return layout;
}

uint32_t ZeroF32(EmitterState& state) {
	return ConstantF32(state, 0);
}

uint32_t CubeAxis(EmitterState& state, uint32_t value) {
	return Binary(state, OpFSub, TypeF32(state), value, ConstantF32(state, 0x3f800000u));
}

uint32_t CubeLayer(EmitterState& state, uint32_t value) {
	const auto guest = state.builder.AllocateId();
	state.builder.AddFunction({OpConvertFToU, TypeU32(state), guest, value});
	const auto padding =
	    Binary(state, OpShiftLeftLogical, TypeU32(state),
	           Binary(state, OpShiftRightLogical, TypeU32(state), guest, ConstantU32(state, 3)),
	           ConstantU32(state, 1));
	const auto host   = Binary(state, OpISub, TypeU32(state), guest, padding);
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction({OpConvertUToF, TypeF32(state), result, host});
	return result;
}

uint32_t CoordF32(ValueEmitContext& ctx, const IR::MemoryInfo& mem, const IR::Inst& address,
                  uint32_t first, uint32_t components) {
	const bool cube = ctx.state.program.info.images.at(mem.resource).cube;
	auto x = AddressF32(ctx, mem, address, first);
	if (components == 1u) return x;
	auto y = mem.image_address_components > first + 1u ? AddressF32(ctx, mem, address, first + 1u)
	                                                   : ZeroF32(ctx.state);
	if (cube) {
		x = CubeAxis(ctx.state, x);
		y = CubeAxis(ctx.state, y);
	}
	const auto result = ctx.state.builder.AllocateId();
	if (components == 3u) {
		auto z = mem.image_address_components > first + 2u
		             ? AddressF32(ctx, mem, address, first + 2u)
		             : ZeroF32(ctx.state);
		if (cube) z = CubeLayer(ctx.state, z);
		ctx.state.builder.AddFunction(
		    {OpCompositeConstruct, TypeF32Vector(ctx.state, 3), result, x, y, z});
	} else {
		ctx.state.builder.AddFunction(
		    {OpCompositeConstruct, TypeF32Vector(ctx.state, 2), result, x, y});
	}
	return result;
}

// KYTY_CUBE_SEAM_FIX (encendido salvo 0): un cubo de la consola (T# de tipo kCube) se lee aqui como un array 2D de caras
// (CubeAxis/CubeLayer: s,t de V_CUBESC/TC en [0,1] y la cara como capa). En la GPU de la PS5 un cubo no usa el modo de
// borde del sampler (con DISABLE_CUBE_WRAP=0 filtra a traves de las caras); aqui el array 2D si lo usa, y los CS que leen el
// cubo (iluminacion diferida y niebla, volcado de fork-weave.log) traen como sampler trilineal uno en repetir (clamp 0/0/0):
// el filtro bilineal del medio texel junto al borde de una cara mezclaba el borde CONTRARIO de esa misma cara (con borde:
// el color de borde). La linea [cubo] de descriptors.cpp (NoteCubeSamplers) dice en el log que sampler lee cada cubo. Demon's Souls:
// los gobos de las luces puntuales (ETextureArrayCategory::LightGoboCube, el array de cubos 128x128x192 BC1 sRGB, 8 mips,
// que el CS de la iluminacion diferida lee por luz; r_enableGobos en FUN_00a44dc0) -> una linea fina en las paredes a lo
// largo de cada plano entre caras que pasa por la luz: la antorcha que lleva el jugador la mueve consigo. Arreglo: las
// coordenadas de la cara se sujetan a [medio texel, 1 - medio texel] del nivel mas grueso que lee la muestra (ceil del
// LOD), asi el filtro no sale nunca de la cara: el borde de la cara como el de la consola salvo el medio texel de la
// costura (sin la mezcla entre caras), nunca el del otro lado. Solo cambian los shaders que leen cubos; apagado: el SPIR-V
// de siempre (y la cache de traducciones lo lleva en su clave: PrefetchCacheKey).
bool CubeSeamFixOn() {
	static const bool on = Parpadeos::Encendido("KYTY_CUBE_SEAM_FIX");
	return on;
}

// `coord` (vec3: s, t de la cara en [0,1], capa) sujeto dentro de la cara para una muestra cuyo nivel mas fino es
// `level` (f32; 0 para el nivel 0): medio texel del nivel ceil(level) (el mas grueso de un filtrado entre mips), dentro de
// [0, niveles-1]. Un descriptor nulo (tamano 0) cuenta como 1 texel (sin infinitos).
uint32_t ClampCubeFace(EmitterState& state, uint32_t resource, uint32_t coord, uint32_t level) {
	auto&      b     = state.builder;
	const auto f32   = TypeF32(state);
	const auto u32   = TypeU32(state);
	b.RequireCapability(CapabilityImageQuery);
	const auto image  = LoadSampledImageDescriptor(state, resource);
	const auto levels = b.AllocateId();
	b.AddFunction({OpImageQueryLevels, u32, levels, image});
	// (El ultimo nivel; 0 con 0 niveles, un descriptor nulo: nunca un nivel fuera de la imagen en QuerySizeLod.)
	const auto no_levels = b.AllocateId();
	b.AddFunction({OpIEqual, TypeBool(state), no_levels, levels, ConstantU32(state, 0)});
	const auto last_u = b.AllocateId();
	b.AddFunction({OpSelect, u32, last_u, no_levels, ConstantU32(state, 0),
	               Binary(state, OpISub, u32, levels, ConstantU32(state, 1))});
	const auto last_f = b.AllocateId();
	b.AddFunction({OpConvertUToF, f32, last_f, last_u});
	const auto ceil = b.AllocateId();
	b.AddFunction({OpExtInst, f32, ceil, GlslStd450(state), GlslCeil, level});
	const auto hi_f = b.AllocateId();
	b.AddFunction({OpExtInst, f32, hi_f, GlslStd450(state), GlslNClamp, ceil, ConstantF32Value(state, 0.0f), last_f});
	const auto hi_u = b.AllocateId();
	b.AddFunction({OpConvertFToU, u32, hi_u, hi_f});
	const auto size = b.AllocateId();
	b.AddFunction({OpImageQuerySizeLod, ImageViewSizeType(state, ImageDimension::Dim2DArray), size, image, hi_u});
	uint32_t out[3] {};
	for (uint32_t axis = 0; axis < 2u; ++axis) {
		const auto extent_u = b.AllocateId();
		b.AddFunction({OpCompositeExtract, u32, extent_u, size, axis});
		const auto extent_f = b.AllocateId();
		b.AddFunction({OpConvertUToF, f32, extent_f, extent_u});
		const auto extent = b.AllocateId();
		b.AddFunction({OpExtInst, f32, extent, GlslStd450(state), GlslFMax, extent_f, ConstantF32Value(state, 1.0f)});
		const auto half_texel = Binary(state, OpFDiv, f32, ConstantF32Value(state, 0.5f), extent);
		const auto upper      = Binary(state, OpFSub, f32, ConstantF32Value(state, 1.0f), half_texel);
		const auto value      = b.AllocateId();
		b.AddFunction({OpCompositeExtract, f32, value, coord, axis});
		out[axis] = b.AllocateId();
		b.AddFunction({OpExtInst, f32, out[axis], GlslStd450(state), GlslNClamp, value, half_texel, upper});
	}
	out[2] = b.AllocateId();
	b.AddFunction({OpCompositeExtract, f32, out[2], coord, 2});
	const auto result = b.AllocateId();
	b.AddFunction({OpCompositeConstruct, TypeF32Vector(state, 3), result, out[0], out[1], out[2]});
	return result;
}

// Una linea por programa que lee cubos (las 64 primeras): que shader es y que se le hizo (el detector de este caso).
void NoteCubeSeamFix(const EmitterState& state, uint32_t resource, const char* kind) {
	Parpadeos::Nota(Parpadeos::CubeSeamFix);
	static std::atomic<uint32_t> lines {0};
	static std::atomic<uint64_t> last_hash {0};
	const uint64_t hash = state.program.shader_hash;
	if (last_hash.exchange(hash, std::memory_order_relaxed) == hash) return;
	if (lines.fetch_add(1, std::memory_order_relaxed) >= 64) return;
	const char* stage = state.program.stage == ShaderType::Compute ? "CS"
	                    : state.program.stage == ShaderType::Pixel ? "PS"
	                                                               : "VS";
	std::printf("[cubo] %s 0x%016llx: lee el cubo del recurso %u (%s) como array 2D de caras: coordenadas sujetas dentro de "
	            "la cara (KYTY_CUBE_SEAM_FIX; sin el, el sampler en repetir/borde de la consola pinta lineas en las costuras "
	            "entre caras)\n",
	            stage, static_cast<unsigned long long>(hash), resource, kind);
	std::fflush(stdout);
}

uint32_t CoordU32(ValueEmitContext& ctx, const IR::MemoryInfo& mem, const IR::Inst& address,
                  ImageDimension dimension) {
	const auto components = ImageDimensionInfoFor(dimension).coordinate_components;
	const auto x          = AddressU32(ctx, mem, address, 0);
	if (components == 1u) return x;
	const auto y      = mem.image_address_components > 1u ? AddressU32(ctx, mem, address, 1)
	                                                      : ConstantU32(ctx.state, 0);
	const auto result = ctx.state.builder.AllocateId();
	if (components == 3u) {
		const auto z = mem.image_address_components > 2u ? AddressU32(ctx, mem, address, 2)
		                                                 : ConstantU32(ctx.state, 0);
		ctx.state.builder.AddFunction(
		    {OpCompositeConstruct, TypeU32Vector(ctx.state, 3), result, x, y, z});
	} else {
		ctx.state.builder.AddFunction(
		    {OpCompositeConstruct, TypeU32Vector(ctx.state, 2), result, x, y});
	}
	return result;
}

uint32_t LodU32(ValueEmitContext& ctx, const IR::MemoryInfo& mem, const IR::Inst& address,
                ImageDimension dimension) {
	const auto component = ImageDimensionInfoFor(dimension).coordinate_components;
	return mem.image_has_mip && mem.image_address_components > component
	           ? AddressU32(ctx, mem, address, component)
	           : ConstantU32(ctx.state, 0);
}

uint32_t FloatBits(ValueEmitContext& ctx, uint32_t value) {
	return Unary(ctx.state, OpBitcast, TypeU32(ctx.state), value);
}

uint32_t SampledComponentBits(ValueEmitContext& ctx, uint32_t value,
                              Prospero::TextureNumericClass numeric_class) {
	if (numeric_class == Prospero::TextureNumericClass::Uint) {
		return value;
	}
	return Unary(ctx.state, OpBitcast, TypeU32(ctx.state), value);
}

uint32_t SampledComponentZero(EmitterState& state, Prospero::TextureNumericClass numeric_class) {
	switch (numeric_class) {
		case Prospero::TextureNumericClass::Float: return ZeroF32(state);
		case Prospero::TextureNumericClass::Uint: return ConstantU32(state, 0);
		case Prospero::TextureNumericClass::Sint: return ConstantI32(state, 0);
		case Prospero::TextureNumericClass::Unsupported: break;
	}
	EXIT("invalid sampled image numeric class");
}

uint32_t ResultVector(ValueEmitContext& ctx, uint32_t value,
                      Prospero::TextureNumericClass numeric_class, bool dref,
                      const IR::MemoryInfo& mem, bool gather = false) {
	auto value_class = numeric_class;
	if (dref) {
		value_class = Prospero::TextureNumericClass::Float;
	}
	const bool integer = value_class == Prospero::TextureNumericClass::Uint ||
	                     value_class == Prospero::TextureNumericClass::Sint;
	if (mem.data_bits == 16u) {
		uint32_t   packed[4] = {ConstantU32(ctx.state, 0), ConstantU32(ctx.state, 0),
		                        ConstantU32(ctx.state, 0), ConstantU32(ctx.state, 0)};
		const auto scalar    = [&](uint32_t index) {
			if (dref) return value;
			const auto component = gather ? index : DmaskComponent(mem.dmask, index);
			const auto result    = ctx.state.builder.AllocateId();
			ctx.state.builder.AddFunction({OpCompositeExtract,
			                               ImageScalarType(ctx.state, value_class), result, value,
			                               component});
			return result;
		};
		for (uint32_t word = 0; word < mem.data_dwords; word++) {
			const auto low_index  = word * 2u;
			const auto high_index = low_index + 1u;
			const auto low        = scalar(low_index);
			const auto high       = high_index < mem.component_count
			                            ? scalar(high_index)
			                            : SampledComponentZero(ctx.state, value_class);
			if (integer) {
				const auto low_bits  = SampledComponentBits(ctx, low, value_class);
				const auto high_bits = SampledComponentBits(ctx, high, value_class);
				const auto mask      = ConstantU32(ctx.state, 0xffffu);
				packed[word]         = Binary(
				    ctx.state, OpBitwiseOr, TypeU32(ctx.state),
				    Binary(ctx.state, OpBitwiseAnd, TypeU32(ctx.state), low_bits, mask),
				    Binary(ctx.state, OpShiftLeftLogical, TypeU32(ctx.state),
				           Binary(ctx.state, OpBitwiseAnd, TypeU32(ctx.state), high_bits, mask),
				           ConstantU32(ctx.state, 16u)));
			} else {
				const auto pair = ctx.state.builder.AllocateId();
				ctx.state.builder.AddFunction(
				    {OpCompositeConstruct, TypeF32Vector(ctx.state, 2), pair, low, high});
				packed[word] = ctx.state.builder.AllocateId();
				ctx.state.builder.AddFunction({OpExtInst, TypeU32(ctx.state), packed[word],
				                               GlslStd450(ctx.state), GlslPackHalf2x16, pair});
			}
		}
		const auto result = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction({OpCompositeConstruct, TypeU32Vector(ctx.state, 4), result,
		                               packed[0], packed[1], packed[2], packed[3]});
		return result;
	}
	uint32_t component[4] {};
	for (uint32_t index = 0; index < 4u; index++) {
		if (dref) {
			component[index] = index == 0u ? FloatBits(ctx, value) : ConstantU32(ctx.state, 0);
			continue;
		}
		const auto scalar = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(
		    {OpCompositeExtract, ImageScalarType(ctx.state, value_class), scalar, value, index});
		component[index] = SampledComponentBits(ctx, scalar, value_class);
	}
	const auto result = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction({OpCompositeConstruct, TypeU32Vector(ctx.state, 4), result,
	                               component[0], component[1], component[2], component[3]});
	return result;
}

uint32_t QueryDimensions(ValueEmitContext& ctx, const IR::MemoryInfo& mem,
                         const IR::Inst& address) {
	const auto  dimension = ctx.state.program.info.images.at(mem.resource).dimension;
	const auto& info      = ImageDimensionInfoFor(dimension);
	const auto  image     = LoadSampledImageDescriptor(ctx.state, mem.resource);
	const auto  size      = ctx.state.builder.AllocateId();
	if (info.multisampled != 0u) {
		ctx.state.builder.AddFunction(
		    {OpImageQuerySize, ImageViewSizeType(ctx.state, dimension), size, image});
	} else {
		ctx.state.builder.AddFunction({OpImageQuerySizeLod, ImageViewSizeType(ctx.state, dimension),
		                               size, image, AddressU32(ctx, mem, address, 0)});
	}
	const auto components = info.coordinate_components;
	uint32_t   result[4]  = {ConstantU32(ctx.state, 0), ConstantU32(ctx.state, 0),
	                         ConstantU32(ctx.state, 0), ConstantU32(ctx.state, 0)};
	if (components == 1u) {
		result[0] = size;
	} else {
		for (uint32_t index = 0; index < components; index++) {
			result[index] = ctx.state.builder.AllocateId();
			ctx.state.builder.AddFunction(
			    {OpCompositeExtract, TypeU32(ctx.state), result[index], size, index});
		}
	}
	if (info.multisampled == 0u) {
		result[3] = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction({OpImageQueryLevels, TypeU32(ctx.state), result[3], image});
	}
	const auto vector = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction({OpCompositeConstruct, TypeU32Vector(ctx.state, 4), vector,
	                               result[0], result[1], result[2], result[3]});
	return vector;
}

uint32_t PackedOffset(ValueEmitContext& ctx, const IR::MemoryInfo& mem, const IR::Inst& address,
                      const ImageSampleLayout& layout, ImageDimension dimension) {
	const auto components = ImageDimensionInfoFor(dimension).spatial_components;
	const auto zero       = ConstantI32(ctx.state, 0);
	if (layout.offset == NoImageComponent || mem.image_address_components <= layout.offset) {
		if (components == 1u) return zero;
		const auto result = ctx.state.builder.AllocateId();
		if (components == 3u) {
			ctx.state.builder.AddFunction(
			    {OpCompositeConstruct, TypeI32Vector(ctx.state, 3), result, zero, zero, zero});
		} else {
			ctx.state.builder.AddFunction(
			    {OpCompositeConstruct, TypeI32Vector(ctx.state, 2), result, zero, zero});
		}
		return result;
	}
	const auto packed    = Unary(ctx.state, OpBitcast, TypeI32(ctx.state),
	                             AddressU32(ctx, mem, address, layout.offset));
	uint32_t   values[3] = {zero, zero, zero};
	for (uint32_t index = 0; index < components; index++) {
		values[index] = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction({OpBitFieldSExtract, TypeI32(ctx.state), values[index],
		                               packed, ConstantU32(ctx.state, index * 8u),
		                               ConstantU32(ctx.state, 6)});
	}
	if (components == 1u) return values[0];
	const auto result = ctx.state.builder.AllocateId();
	if (components == 3u) {
		ctx.state.builder.AddFunction({OpCompositeConstruct, TypeI32Vector(ctx.state, 3), result,
		                               values[0], values[1], values[2]});
	} else {
		ctx.state.builder.AddFunction(
		    {OpCompositeConstruct, TypeI32Vector(ctx.state, 2), result, values[0], values[1]});
	}
	return result;
}

uint32_t HorizontalOffsets(EmitterState& state, ImageDimension dimension) {
	const auto components   = ImageDimensionInfoFor(dimension).spatial_components;
	const auto count        = ConstantU32(state, 4);
	const auto element_type = components == 1u ? TypeI32(state) : TypeI32Vector(state, 2);
	const auto array_type   = state.builder.Type(OpTypeArray, {element_type, count});
	uint32_t   offsets[4] {};
	for (uint32_t index = 0; index < 4u; index++) {
		const auto x = ConstantI32(state, static_cast<int32_t>(index) - 1);
		if (components == 1u) {
			offsets[index] = x;
		} else {
			offsets[index] = state.builder.Constant(OpConstantComposite, TypeI32Vector(state, 2),
			                                        {x, ConstantI32(state, 0)});
		}
	}
	return state.builder.Constant(OpConstantComposite, array_type,
	                              {offsets[0], offsets[1], offsets[2], offsets[3]});
}

uint32_t InverseSwizzle(uint32_t swizzle, uint32_t component) {
	for (uint32_t source = 0; source < 4u; source++) {
		if (((swizzle >> (source * 3u)) & 7u) == 4u + component) return source;
	}
	return UINT32_MAX;
}

Format::BufferFormatInfo ImageConversionFormat(const EmitterState&   state,
                                               const IR::MemoryInfo& mem) {
	const auto format = state.program.info.images[mem.resource].conversion_format;
	if (format == Prospero::BufferFormat::kInvalid) return {};
	const auto info = Format::GetFormatInfo(format);
	EXIT_IF(Prospero::SampledTextureNumericClass(format) != Prospero::TextureNumericClass::Uint ||
	        Prospero::RemapTextureFormat(format) == format ||
	        info.type != Format::ComponentType::Uint || !info.packed_bitfield ||
	        info.byte_size != sizeof(uint32_t) || info.component_count == 0u ||
	        info.component_count > 4u);
	return info;
}

uint32_t UnpackImageTexel(ValueEmitContext& ctx, const IR::MemoryInfo& mem, uint32_t texel) {
	const auto info = ImageConversionFormat(ctx.state, mem);
	if (info.format == Prospero::BufferFormat::kInvalid) return texel;

	const auto packed = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction({OpCompositeExtract, TypeU32(ctx.state), packed, texel, 0u});
	uint32_t components[4] = {ConstantU32(ctx.state, 0), ConstantU32(ctx.state, 0),
	                          ConstantU32(ctx.state, 0), ConstantU32(ctx.state, 0)};
	for (uint32_t component = 0; component < info.component_count; component++) {
		components[component] = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction({OpBitFieldUExtract, TypeU32(ctx.state),
		                               components[component], packed,
		                               ConstantU32(ctx.state, info.component_bit_offset[component]),
		                               ConstantU32(ctx.state, info.component_bits[component])});
	}
	for (uint32_t component = info.component_count; component < 4u; component++) {
		components[component] = components[component % info.component_count];
	}

	const auto swizzle = ctx.state.program.info.images[mem.resource].shader_swizzle;
	uint32_t   selected[4] {};
	for (uint32_t component = 0; component < 4u; component++) {
		const auto selector = (swizzle >> (component * 3u)) & 7u;
		if (selector == 1u) {
			selected[component] = ConstantU32(ctx.state, 1u);
		} else if (selector >= 4u) {
			selected[component] = components[selector - 4u];
		} else {
			selected[component] = ConstantU32(ctx.state, 0u);
		}
	}
	const auto result = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction({OpCompositeConstruct, TypeU32Vector(ctx.state, 4), result,
	                               selected[0], selected[1], selected[2], selected[3]});
	return result;
}

// A texel read of a storage image (EmitStorageImageRead), as a sampled image's view would give it: a format the device
// converts unpacked (UnpackImageTexel, its swizzle with it); otherwise the swizzle a storage view cannot take, each
// component the channel its selector names, or 0 or 1 of the image's class.
uint32_t StorageReadTexel(ValueEmitContext& ctx, const IR::MemoryInfo& mem, uint32_t texel) {
	if (ImageConversionFormat(ctx.state, mem).format != Prospero::BufferFormat::kInvalid) {
		return UnpackImageTexel(ctx, mem, texel);
	}
	auto&       state   = ctx.state;
	const auto& image   = state.program.info.images[mem.resource];
	const auto  swizzle = image.shader_swizzle;
	if (swizzle == IR::ShaderImageIdentitySwizzle) return texel;
	const bool integer     = image.numeric_class == Prospero::TextureNumericClass::Uint;
	const auto scalar_type = ImageScalarType(state, image.numeric_class);
	uint32_t   selected[4] {};
	for (uint32_t component = 0; component < 4u; component++) {
		const auto selector = (swizzle >> (component * 3u)) & 7u;
		if (selector >= 4u) {
			selected[component] = state.builder.AllocateId();
			state.builder.AddFunction({OpCompositeExtract, scalar_type, selected[component], texel, selector - 4u});
		} else if (selector == 1u) {
			selected[component] = integer ? ConstantU32(state, 1u) : ConstantF32(state, 0x3f800000u);
		} else {
			selected[component] = integer ? ConstantU32(state, 0u) : ZeroF32(state);
		}
	}
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction({OpCompositeConstruct, ImageVectorType(state, image.numeric_class, 4), result,
	                           selected[0], selected[1], selected[2], selected[3]});
	return result;
}

uint32_t UnpackImageGather(ValueEmitContext& ctx, const IR::MemoryInfo& mem, uint32_t gathered) {
	const auto info = ImageConversionFormat(ctx.state, mem);
	if (info.format == Prospero::BufferFormat::kInvalid) return gathered;

	const auto component = ImageGatherComponent(mem.dmask);
	const auto selector =
	    (ctx.state.program.info.images[mem.resource].shader_swizzle >> (component * 3u)) & 7u;
	if (selector < 4u) {
		const auto value = ConstantU32(ctx.state, selector == 1u ? 1u : 0u);
		return ctx.state.builder.Constant(OpConstantComposite, TypeU32Vector(ctx.state, 4),
		                                  {value, value, value, value});
	}

	uint32_t values[4] {};
	for (uint32_t lane = 0; lane < 4u; lane++) {
		const auto packed = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(
		    {OpCompositeExtract, TypeU32(ctx.state), packed, gathered, lane});
		values[lane]        = ctx.state.builder.AllocateId();
		const auto physical = (selector - 4u) % info.component_count;
		ctx.state.builder.AddFunction({OpBitFieldUExtract, TypeU32(ctx.state), values[lane], packed,
		                               ConstantU32(ctx.state, info.component_bit_offset[physical]),
		                               ConstantU32(ctx.state, info.component_bits[physical])});
	}
	const auto result = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction({OpCompositeConstruct, TypeU32Vector(ctx.state, 4), result,
	                               values[0], values[1], values[2], values[3]});
	return result;
}

uint32_t EmitOneDimensionalGatherLz(ValueEmitContext& ctx, const IR::MemoryInfo& mem,
                                    uint32_t coord, Prospero::TextureNumericClass numeric_class) {
	auto& state = ctx.state;
	state.builder.RequireCapability(CapabilityImageQuery);
	const auto image = LoadSampledImageDescriptor(state, mem.resource);
	const auto width = state.builder.AllocateId();
	state.builder.AddFunction(
	    {OpImageQuerySizeLod, TypeU32(state), width, image, ConstantU32(state, 0)});
	const auto width_f32 = state.builder.AllocateId();
	state.builder.AddFunction({OpConvertUToF, TypeF32(state), width_f32, width});
	const auto left = state.builder.AllocateId();
	state.builder.AddFunction({OpExtInst, TypeF32(state), left, GlslStd450(state), GlslFloor,
	                           Binary(state, OpFSub, TypeF32(state),
	                                  Binary(state, OpFMul, TypeF32(state), coord, width_f32),
	                                  ConstantF32(state, 0x3f000000u))});

	const auto sampled     = MakeSampledImage(state, mem.resource, mem.sampler);
	const auto vector_type = ImageVectorType(state, numeric_class, 4);
	const auto scalar_type = ImageScalarType(state, numeric_class);
	const auto component =
	    ImageConversionFormat(state, mem).format == Prospero::BufferFormat::kInvalid
	        ? ImageGatherComponent(mem.dmask)
	        : 0u;
	uint32_t values[2] {};
	for (uint32_t index = 0; index < 2u; index++) {
		const auto sample_coord =
		    Binary(state, OpFDiv, TypeF32(state),
		           Binary(state, OpFAdd, TypeF32(state), left,
		                  ConstantF32(state, index == 0u ? 0x3f000000u : 0x3fc00000u)),
		           width_f32);
		const auto texel = state.builder.AllocateId();
		state.builder.AddFunction({OpImageSampleExplicitLod, vector_type, texel, sampled,
		                           sample_coord, ImageOperandsLodMask, ZeroF32(state)});
		values[index] = state.builder.AllocateId();
		state.builder.AddFunction(
		    {OpCompositeExtract, scalar_type, values[index], texel, component});
	}
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(
	    {OpCompositeConstruct, vector_type, result, values[0], values[1], values[1], values[0]});
	return result;
}

uint32_t PackImageTexel(ValueEmitContext& ctx, const IR::MemoryInfo& mem, uint32_t texel) {
	const auto info = ImageConversionFormat(ctx.state, mem);
	if (info.format == Prospero::BufferFormat::kInvalid) return texel;

	auto packed = ConstantU32(ctx.state, 0u);
	for (uint32_t component = 0; component < info.component_count; component++) {
		const auto value = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(
		    {OpCompositeExtract, TypeU32(ctx.state), value, texel, component});
		const auto maximum =
		    ConstantU32(ctx.state, info.component_bits[component] == 32u
		                               ? UINT32_MAX
		                               : (1u << info.component_bits[component]) - 1u);
		const auto within  = Binary(ctx.state, OpULessThan, TypeBool(ctx.state), value, maximum);
		const auto clamped = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(
		    {OpSelect, TypeU32(ctx.state), clamped, within, value, maximum});
		const auto shifted =
		    info.component_bit_offset[component] == 0u
		        ? clamped
		        : Binary(ctx.state, OpShiftLeftLogical, TypeU32(ctx.state), clamped,
		                 ConstantU32(ctx.state, info.component_bit_offset[component]));
		packed = Binary(ctx.state, OpBitwiseOr, TypeU32(ctx.state), packed, shifted);
	}
	const auto zero   = ConstantU32(ctx.state, 0u);
	const auto result = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction(
	    {OpCompositeConstruct, TypeU32Vector(ctx.state, 4), result, packed, zero, zero, zero});
	return result;
}

uint32_t StoreTexel(ValueEmitContext& ctx, const IR::MemoryInfo& mem, uint32_t data, bool integer) {
	const auto swizzle = ctx.state.program.info.images[mem.resource].shader_swizzle;
	uint32_t   values[4] {};
	const auto dmask = mem.dmask != 0u ? mem.dmask : 1u;
	for (uint32_t component = 0; component < 4u; component++) {
		const auto source = InverseSwizzle(swizzle, component);
		uint32_t   raw    = ConstantU32(ctx.state, 0);
		if (source < 4u && ((dmask >> source) & 1u) != 0u) {
			const auto packed_index = DmaskComponentIndex(dmask, source);
			raw                     = ctx.state.builder.AllocateId();
			ctx.state.builder.AddFunction(
			    {OpCompositeExtract, TypeU32(ctx.state), raw, data,
			     mem.data_bits == 16u ? packed_index / 2u : packed_index});
			if (mem.data_bits == 16u) {
				if ((packed_index & 1u) != 0u) {
					raw = Binary(ctx.state, OpShiftRightLogical, TypeU32(ctx.state), raw,
					             ConstantU32(ctx.state, 16u));
				}
				raw = Binary(ctx.state, OpBitwiseAnd, TypeU32(ctx.state), raw,
				             ConstantU32(ctx.state, 0xffffu));
			}
		}
		values[component] = integer ? raw
		                    : mem.data_bits == 16u
		                        ? EmitF16BitsToF32(ctx.state, raw)
		                        : Unary(ctx.state, OpBitcast, TypeF32(ctx.state), raw);
	}
	const auto texel = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction(
	    {OpCompositeConstruct, integer ? TypeU32Vector(ctx.state, 4) : TypeF32Vector(ctx.state, 4),
	     texel, values[0], values[1], values[2], values[3]});
	return PackImageTexel(ctx, mem, texel);
}

uint32_t ImageAtomicOpcode(IR::ValueOpcode opcode) {
	switch (opcode) {
		case IR::ValueOpcode::ImageAtomicSwap32: return OpAtomicExchange;
		case IR::ValueOpcode::ImageAtomicIAdd32: return OpAtomicIAdd;
		case IR::ValueOpcode::ImageAtomicUMin32: return OpAtomicUMin;
		case IR::ValueOpcode::ImageAtomicUMax32: return OpAtomicUMax;
		case IR::ValueOpcode::ImageAtomicAnd32: return OpAtomicAnd;
		case IR::ValueOpcode::ImageAtomicOr32: return OpAtomicOr;
		case IR::ValueOpcode::ImageAtomicXor32: return OpAtomicXor;
		default: return 0;
	}
}

} // namespace

bool EmitValueImage(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto op         = inst.GetOpcode();
	const auto image_info = IR::ImageOpcodeInfoOf(op);
	if (image_info.access == IR::ImageAccess::None) {
		return false;
	}
	auto&       state     = ctx.state;
	const auto& mem       = ctx.Memory(inst);
	const auto  image_arg = inst.Arg(0);
	ctx.ResourceIndex(image_arg, IR::ValueOpcode::GetImageResource);
	const auto& image   = state.program.info.images.at(mem.resource);
	const auto* address = ctx.ImageAddress(inst.Arg(image_info.needs_sampler ? 2 : 1));
	if (address == nullptr) return true;
	if (op == IR::ValueOpcode::ImageQueryDimensions) {
		state.builder.RequireCapability(CapabilityImageQuery);
		ctx.Define(inst, QueryDimensions(ctx, mem, *address));
		return true;
	}
	if (op == IR::ValueOpcode::ImageQueryLod) {
		state.builder.RequireCapability(CapabilityImageQuery);
		const auto dimension = image.dimension;
		const auto sampled   = MakeSampledImage(state, mem.resource, mem.sampler);
		const auto lod       = state.builder.AllocateId();
		state.builder.AddFunction(
		    {OpImageQueryLod, TypeF32Vector(state, 2), lod, sampled,
		     CoordF32(ctx, mem, *address, 0, ImageDimensionInfoFor(dimension).spatial_components)});
		uint32_t values[4] = {ConstantU32(state, 0), ConstantU32(state, 0), ConstantU32(state, 0),
		                      ConstantU32(state, 0)};
		for (uint32_t index = 0; index < 2u; index++) {
			const auto component = state.builder.AllocateId();
			state.builder.AddFunction({OpCompositeExtract, TypeF32(state), component, lod, index});
			values[index] = FloatBits(ctx, component);
		}
		const auto result = state.builder.AllocateId();
		state.builder.AddFunction({OpCompositeConstruct, TypeU32Vector(state, 4), result, values[0],
		                           values[1], values[2], values[3]});
		ctx.Define(inst, result);
		return true;
	}
	if (op == IR::ValueOpcode::ImageRead) {
		const auto  dimension      = image.dimension;
		const auto& dimension_info = ImageDimensionInfoFor(dimension);
		const auto  numeric_class  = image.numeric_class;
		const auto  condition      = ctx.Arg(inst, 2);
		ctx.Define(
		    inst,
		    EmitValueOrDefaultIfCondition(
		        state, condition, TypeU32Vector(state, 4), ConstantU32CompositeZero(state, 4),
		        [&]() {
			        if (image.resource_class == IR::ImageResourceClass::Storage) {
				        // The storage image it stores to as well (IR::TrackResources' `storage_reads`), in the pixel
				        // interlock: coherent, so a later decal reads what an earlier one wrote.
				        const auto texel =
				            EmitStorageImageRead(state, mem.resource, CoordU32(ctx, mem, *address, dimension));
				        return ResultVector(ctx, StorageReadTexel(ctx, mem, texel), numeric_class, false, mem);
			        }
			        const auto descriptor = LoadSampledImageDescriptor(state, mem.resource);
			        const auto color      = state.builder.AllocateId();
			        const auto coord      = CoordU32(ctx, mem, *address, dimension);
			        if (dimension_info.multisampled != 0u) {
				        state.builder.AddFunction(
				            {OpImageFetch, ImageVectorType(state, numeric_class, 4), color,
				             descriptor, coord, ImageOperandsSampleMask,
				             AddressU32(ctx, mem, *address, dimension_info.coordinate_components)});
			        } else {
				        state.builder.AddFunction({OpImageFetch,
				                                   ImageVectorType(state, numeric_class, 4), color,
				                                   descriptor, coord, ImageOperandsLodMask,
				                                   LodU32(ctx, mem, *address, dimension)});
			        }
			        return ResultVector(ctx, UnpackImageTexel(ctx, mem, color), numeric_class,
			                            false, mem);
		        }));
		return true;
	}
	if (op == IR::ValueOpcode::ImageWrite) {
		const bool uint_image = image.numeric_class == Prospero::TextureNumericClass::Uint;
		const auto dimension  = image.dimension;
		EmitIfCondition(state, ctx.Arg(inst, 3), [&]() {
			const auto mip_lod =
			    state.program.info.images[mem.resource].mip_mode == IR::ImageMipMode::DynamicStorage
			        ? LodU32(ctx, mem, *address, dimension)
			        : 0u;
			const auto coord = CoordU32(ctx, mem, *address, dimension);
			const auto texel = StoreTexel(ctx, mem, ctx.Arg(inst, 2), uint_image);
			EmitStorageImageWrite(state, mem.resource, mip_lod, coord, texel);
		});
		return true;
	}
	if (op == IR::ValueOpcode::ImageSampleRaw || op == IR::ValueOpcode::ImageGatherRaw) {
		const auto  dimension      = image.dimension;
		const auto& dimension_info = ImageDimensionInfoFor(dimension);
		const auto  layout         = Layout(mem, dimension);
		const auto  numeric_class  = image.numeric_class;
		const bool  dref           = HasFlag(mem, Decoder::ImageSampleFlagCompare);
		if (dref && state.program.info.images[mem.resource].conversion_format !=
		                Prospero::BufferFormat::kInvalid) {
			ctx.Fail(inst, "uses depth comparison with a packed integer image");
			return true;
		}
		auto coord =
		    CoordF32(ctx, mem, *address, layout.coord, dimension_info.coordinate_components);
		// (KYTY_CUBE_SEAM_FIX) Un cubo directo (no una tabla indirecta de imagenes): el nivel mas fino que lee la muestra -
		// su LOD explicito, 0 (nivel cero, gather sin LOD, derivadas, comparacion de profundidad -mapas de un nivel- o un
		// shader que no es de pixeles, que aqui siempre lee con LOD explicito), o en un PS con LOD implicito el que da
		// ImageQueryLod (mas su sesgo).
		if (image.cube && dimension == ImageDimension::Dim2DArray && image.indirect_root != mem.resource &&
		    CubeSeamFixOn()) {
			uint32_t level = ZeroF32(state);
			const bool lod_operand = HasFlag(mem, Decoder::ImageSampleFlagLod) && layout.lod != NoImageComponent;
			const bool implicit    = op == IR::ValueOpcode::ImageSampleRaw && state.stage == ShaderType::Pixel && !dref &&
			                      !HasFlag(mem, Decoder::ImageSampleFlagDerivative) &&
			                      !HasFlag(mem, Decoder::ImageSampleFlagLod) &&
			                      !HasFlag(mem, Decoder::ImageSampleFlagLevelZero);
			if (lod_operand && !HasFlag(mem, Decoder::ImageSampleFlagDerivative)) {
				level = AddressF32(ctx, mem, *address, layout.lod);
			} else if (implicit) {
				state.builder.RequireCapability(CapabilityImageQuery);
				const auto sampled = MakeSampledImage(state, mem.resource, mem.sampler);
				const auto face_st = state.builder.AllocateId();
				state.builder.AddFunction({OpVectorShuffle, TypeF32Vector(state, 2), face_st, coord, coord, 0, 1});
				const auto query = state.builder.AllocateId();
				state.builder.AddFunction({OpImageQueryLod, TypeF32Vector(state, 2), query, sampled, face_st});
				level = state.builder.AllocateId();
				state.builder.AddFunction({OpCompositeExtract, TypeF32(state), level, query, 0});
				if (layout.bias != NoImageComponent) {
					level = Binary(state, OpFAdd, TypeF32(state), level, AddressF32(ctx, mem, *address, layout.bias));
				}
			}
			coord = ClampCubeFace(state, mem.resource, coord, level);
			NoteCubeSeamFix(state, mem.resource, op == IR::ValueOpcode::ImageGatherRaw ? "gather" : dref ? "comparacion" : "muestra");
		}
		if (op == IR::ValueOpcode::ImageGatherRaw) {
			if (dimension == ImageDimension::Dim1D) {
				if (dref || !HasFlag(mem, Decoder::ImageSampleFlagLevelZero) ||
				    HasFlag(mem, Decoder::ImageSampleFlagOffset) ||
				    HasFlag(mem, Decoder::ImageSampleFlagGatherHorizontal)) {
					ctx.Fail(inst, "has an unsupported 1D gather variant");
					return true;
				}
				const auto sample = EmitOneDimensionalGatherLz(ctx, mem, coord, numeric_class);
				ctx.Define(inst, ResultVector(ctx, UnpackImageGather(ctx, mem, sample),
				                              numeric_class, false, mem, true));
				return true;
			}
			if (dimension == ImageDimension::Dim1DArray) {
				ctx.Fail(inst, "has an unsupported 1D-array gather");
				return true;
			}
			const auto            sampled = MakeSampledImage(state, mem.resource, mem.sampler);
			const auto            sample  = state.builder.AllocateId();
			std::vector<uint32_t> words;
			if (dref) {
				auto dref_value = ZeroF32(state);
				if (layout.dref != NoImageComponent) {
					dref_value = AddressF32(ctx, mem, *address, layout.dref);
				}
				words = {OpImageDrefGather, TypeF32Vector(state, 4), sample, sampled, coord,
				         dref_value};
			} else {
				uint32_t component = 0;
				if (ImageConversionFormat(state, mem).format == Prospero::BufferFormat::kInvalid) {
					component = ImageGatherComponent(mem.dmask);
				}
				words = {OpImageGather, ImageVectorType(state, numeric_class, 4),
				         sample,        sampled,
				         coord,         ConstantU32(state, component)};
			}
			if (HasFlag(mem, Decoder::ImageSampleFlagGatherHorizontal)) {
				words.push_back(ImageOperandsConstOffsetsMask);
				words.push_back(HorizontalOffsets(state, dimension));
			} else if (layout.offset != NoImageComponent) {
				words.push_back(ImageOperandsOffsetMask);
				words.push_back(PackedOffset(ctx, mem, *address, layout, dimension));
			}
			state.builder.AddFunction(words);
			auto result_numeric_class = numeric_class;
			if (dref) {
				result_numeric_class = Prospero::TextureNumericClass::Float;
			}
			ctx.Define(inst, ResultVector(ctx, UnpackImageGather(ctx, mem, sample),
			                              result_numeric_class, false, mem, true));
			return true;
		}
		const bool explicit_lod = HasFlag(mem, Decoder::ImageSampleFlagDerivative) ||
		                          HasFlag(mem, Decoder::ImageSampleFlagLod) ||
		                          HasFlag(mem, Decoder::ImageSampleFlagLevelZero) ||
		                          state.stage != ShaderType::Pixel;
		uint32_t opcode = OpImageSampleImplicitLod;
		if (explicit_lod) {
			opcode = dref ? OpImageSampleDrefExplicitLod : OpImageSampleExplicitLod;
		} else if (dref) {
			opcode = OpImageSampleDrefImplicitLod;
		}
		uint32_t result_type = ImageVectorType(state, numeric_class, 4);
		uint32_t dref_value  = 0;
		if (dref) {
			result_type = TypeF32(state);
			dref_value  = ZeroF32(state);
			if (layout.dref != NoImageComponent) {
				dref_value = AddressF32(ctx, mem, *address, layout.dref);
			}
		}
		uint32_t              operand_mask = 0;
		std::vector<uint32_t> operands;
		if (HasFlag(mem, Decoder::ImageSampleFlagDerivative)) {
			operand_mask |= ImageOperandsGradMask;
			operands.push_back(
			    CoordF32(ctx, mem, *address, layout.grad_x, dimension_info.spatial_components));
			operands.push_back(
			    CoordF32(ctx, mem, *address, layout.grad_y, dimension_info.spatial_components));
		} else if (explicit_lod) {
			operand_mask |= ImageOperandsLodMask;
			auto lod = ZeroF32(state);
			if (HasFlag(mem, Decoder::ImageSampleFlagLod) && layout.lod != NoImageComponent) {
				lod = AddressF32(ctx, mem, *address, layout.lod);
			}
			operands.push_back(lod);
		} else if (layout.bias != NoImageComponent) {
			operand_mask |= ImageOperandsBiasMask;
			operands.push_back(AddressF32(ctx, mem, *address, layout.bias));
		}
		const auto EmitSample = [&](uint32_t resource) {
			const auto            sampled = MakeSampledImage(state, resource, mem.sampler);
			const auto            sample  = state.builder.AllocateId();
			std::vector<uint32_t> words {opcode, result_type, sample, sampled, coord};
			if (dref) {
				words.push_back(dref_value);
			}
			if (operand_mask != 0u) {
				words.push_back(operand_mask);
				words.insert(words.end(), operands.begin(), operands.end());
			}
			state.builder.AddFunction(words);
			if (!explicit_lod && (dimension == ImageDimension::Dim2D || dimension == ImageDimension::Dim2DArray)) {
				const auto stats_coord = CoordF32(ctx, mem, *address, layout.coord, 2);
				const auto bias = layout.bias != NoImageComponent ? AddressF32(ctx, mem, *address, layout.bias) : 0u;
				EmitLodStats(state, resource, sampled, stats_coord, bias);
			}
			return sample;
		};
		if (image.indirect_root != mem.resource) {
			const auto sample = EmitSample(mem.resource);
			auto       result = sample;
			if (!dref) {
				result = UnpackImageTexel(ctx, mem, sample);
			}
			ctx.Define(inst, ResultVector(ctx, result, numeric_class, dref, mem));
			return true;
		}
		const auto* handle = image_arg.ResolveInstruction();
		const auto* source = image.source < state.program.descriptor_sources.size()
		                         ? &state.program.descriptor_sources[image.source]
		                         : nullptr;
		if (handle == nullptr || source == nullptr || !source->indirect_image.has_value() ||
		    source->indirect_image->key_arg >= handle->NumArgs()) {
			ctx.Fail(inst, "has invalid indirect image key provenance");
			return true;
		}
		const auto key = ctx.Def(handle->Arg(source->indirect_image->key_arg));
		// (A table program's mapping is in its block, at the root's indirect_mapping_offset: IR::TablePlan::IndirectImage.)
		const bool table = state.program.table_mode;
		if ((!table && state.flattened_srt_variable == 0) || image.indirect_search_iterations == 0u ||
		    image.indirect_resources.size() < 2u ||
		    (table && image.indirect_search_iterations != IR::ImageResource::RuntimeIndirectSearch)) {
			ctx.Fail(inst, "has no indirect image runtime mapping");
			return true;
		}
		const auto LoadMapping = [&](uint32_t index) {
			if (table) return EmitTableBlockLoad(state, index);
			const auto pointer = state.builder.AllocateId();
			state.builder.AddFunction({OpAccessChain, TypeStorageBufferElementPointer(state),
			                           pointer, state.flattened_srt_variable, ConstantU32(state, 0),
			                           index});
			const auto value = state.builder.AllocateId();
			state.builder.AddFunction({OpLoad, TypeU32(state), value, pointer});
			return value;
		};
		auto selected = ConstantU32(state, 0u);
		if (image.indirect_search_iterations == IR::ImageResource::RuntimeIndirectSearch) {
			// A portable table: the key mapping's offset from its flattened-SRT word, and the steps
			// of the unrolled search below in a loop run while the range is non-empty (the same
			// steps: the unrolled search idles once its range is empty).
			const auto mapping    = table ? ConstantU32(state, image.indirect_mapping_offset)
			                              : LoadMapping(ConstantU32(state, image.indirect_mapping_offset));
			const auto count      = LoadMapping(mapping);
			const auto preheader  = state.builder.AllocateId();
			const auto header     = state.builder.AllocateId();
			const auto body       = state.builder.AllocateId();
			const auto cont       = state.builder.AllocateId();
			const auto merge      = state.builder.AllocateId();
			const auto low        = state.builder.AllocateId();
			const auto high       = state.builder.AllocateId();
			const auto found      = state.builder.AllocateId();
			const auto next_low   = state.builder.AllocateId();
			const auto next_high  = state.builder.AllocateId();
			const auto next_found = state.builder.AllocateId();
			state.builder.AddFunction({OpBranch, preheader});
			EmitLabel(state, preheader);
			state.builder.AddFunction({OpBranch, header});
			EmitLabel(state, header);
			state.builder.AddFunction(
			    {OpPhi, TypeU32(state), low, ConstantU32(state, 0u), preheader, next_low, cont});
			state.builder.AddFunction({OpPhi, TypeU32(state), high, count, preheader, next_high, cont});
			state.builder.AddFunction(
			    {OpPhi, TypeU32(state), found, ConstantU32(state, 0u), preheader, next_found, cont});
			const auto active = Binary(state, OpULessThan, TypeBool(state), low, high);
			state.builder.AddFunction({OpLoopMerge, merge, cont, LoopControlNone});
			state.builder.AddFunction({OpBranchConditional, active, body, merge});
			EmitLabel(state, body);
			const auto mid = Binary(state, OpShiftRightLogical, TypeU32(state),
			                        Binary(state, OpIAdd, TypeU32(state), low, high), ConstantU32(state, 1u));
			const auto entry = Binary(
			    state, OpIAdd, TypeU32(state), mapping,
			    Binary(state, OpIAdd, TypeU32(state),
			           Binary(state, OpShiftLeftLogical, TypeU32(state), mid, ConstantU32(state, 1u)),
			           ConstantU32(state, 1u)));
			const auto mapped_key = LoadMapping(entry);
			const auto candidate =
			    LoadMapping(Binary(state, OpIAdd, TypeU32(state), entry, ConstantU32(state, 1u)));
			const auto equal = Binary(state, OpIEqual, TypeBool(state), mapped_key, key);
			state.builder.AddFunction({OpSelect, TypeU32(state), next_found, equal, candidate, found});
			const auto less = Binary(state, OpULessThan, TypeBool(state), mapped_key, key);
			state.builder.AddFunction({OpSelect, TypeU32(state), next_low, less,
			                           Binary(state, OpIAdd, TypeU32(state), mid, ConstantU32(state, 1u)), low});
			state.builder.AddFunction({OpSelect, TypeU32(state), next_high, less, high, mid});
			state.builder.AddFunction({OpBranch, cont});
			EmitLabel(state, cont);
			state.builder.AddFunction({OpBranch, header});
			EmitLabel(state, merge);
			selected = found;
		}
		const auto mapping  = ConstantU32(state, image.indirect_mapping_offset);
		auto       low      = ConstantU32(state, 0u);
		auto       high     = image.indirect_search_iterations != IR::ImageResource::RuntimeIndirectSearch
		                          ? LoadMapping(mapping)
		                          : low;
		for (uint32_t iteration = 0;
		     image.indirect_search_iterations != IR::ImageResource::RuntimeIndirectSearch &&
		     iteration < image.indirect_search_iterations;
		     iteration++) {
			const auto active = Binary(state, OpULessThan, TypeBool(state), low, high);
			const auto mid =
			    Binary(state, OpShiftRightLogical, TypeU32(state),
			           Binary(state, OpIAdd, TypeU32(state), low, high), ConstantU32(state, 1u));
			const auto probe = state.builder.AllocateId();
			state.builder.AddFunction(
			    {OpSelect, TypeU32(state), probe, active, mid, ConstantU32(state, 0u)});
			const auto entry      = Binary(state, OpIAdd, TypeU32(state), mapping,
			                               Binary(state, OpIAdd, TypeU32(state),
			                                      Binary(state, OpShiftLeftLogical, TypeU32(state),
			                                             probe, ConstantU32(state, 1u)),
			                                      ConstantU32(state, 1u)));
			const auto mapped_key = LoadMapping(entry);
			const auto candidate =
			    LoadMapping(Binary(state, OpIAdd, TypeU32(state), entry, ConstantU32(state, 1u)));
			const auto equal         = Binary(state, OpIEqual, TypeBool(state), mapped_key, key);
			const auto match         = Binary(state, OpLogicalAnd, TypeBool(state), active, equal);
			const auto next_selected = state.builder.AllocateId();
			state.builder.AddFunction(
			    {OpSelect, TypeU32(state), next_selected, match, candidate, selected});
			selected              = next_selected;
			const auto less       = Binary(state, OpULessThan, TypeBool(state), mapped_key, key);
			const auto take_upper = Binary(state, OpLogicalAnd, TypeBool(state), active, less);
			const auto take_lower = Binary(state, OpLogicalAnd, TypeBool(state), active,
			                               Unary(state, OpLogicalNot, TypeBool(state), less));
			const auto next_low   = state.builder.AllocateId();
			state.builder.AddFunction(
			    {OpSelect, TypeU32(state), next_low, take_upper,
			     Binary(state, OpIAdd, TypeU32(state), mid, ConstantU32(state, 1u)), low});
			low                  = next_low;
			const auto next_high = state.builder.AllocateId();
			state.builder.AddFunction({OpSelect, TypeU32(state), next_high, take_lower, mid, high});
			high = next_high;
		}
		const auto            default_label = state.builder.AllocateId();
		const auto            merge_label   = state.builder.AllocateId();
		std::vector<uint32_t> labels(image.indirect_resources.size() - 1u);
		std::vector<uint32_t> switch_words {OpSwitch, selected, default_label};
		for (uint32_t candidate = 1; candidate < image.indirect_resources.size(); candidate++) {
			labels[candidate - 1u] = state.builder.AllocateId();
			switch_words.push_back(candidate);
			switch_words.push_back(labels[candidate - 1u]);
		}
		state.builder.AddFunction({OpSelectionMerge, merge_label, SelectionControlNone});
		state.builder.AddFunction(switch_words);
		std::vector<uint32_t> phi_words {OpPhi, result_type, state.builder.AllocateId()};
		EmitLabel(state, default_label);
		phi_words.push_back(EmitSample(image.indirect_resources[0]));
		phi_words.push_back(state.current_label);
		state.builder.AddFunction({OpBranch, merge_label});
		for (uint32_t candidate = 1; candidate < image.indirect_resources.size(); candidate++) {
			EmitLabel(state, labels[candidate - 1u]);
			phi_words.push_back(EmitSample(image.indirect_resources[candidate]));
			phi_words.push_back(state.current_label);
			state.builder.AddFunction({OpBranch, merge_label});
		}
		EmitLabel(state, merge_label);
		state.builder.AddFunction(phi_words);
		auto result = phi_words[2];
		if (!dref) {
			result = UnpackImageTexel(ctx, mem, result);
		}
		ctx.Define(inst, ResultVector(ctx, result, numeric_class, dref, mem));
		return true;
	}
	const auto atomic_opcode = ImageAtomicOpcode(op);
	if (atomic_opcode != 0u) {
		const auto dimension = image.dimension;
		ctx.Define(inst, EmitValueOrZeroIfCondition(state, ctx.Arg(inst, 3), [&]() {
			           const auto pointer = state.builder.AllocateId();
			           const auto pointer_type =
			               state.builder.Type(OpTypePointer, {StorageClassImage, TypeU32(state)});
			           state.builder.AddFunction(
			               {OpImageTexelPointer, pointer_type, pointer,
			                StorageImageDescriptorPointer(state, mem.resource),
			                CoordU32(ctx, mem, *address, dimension), ConstantU32(state, 0)});
			           const auto old = state.builder.AllocateId();
			           state.builder.AddFunction({atomic_opcode, TypeU32(state), old, pointer,
			                                      ConstantU32(state, ScopeDevice),
			                                      ConstantU32(state, MemorySemanticsNone),
			                                      ctx.Arg(inst, 2)});
			           EmitDeviceAtomicMemoryBarrier(state);
			           return old;
		           }));
		return true;
	}
	return false;
}

} // namespace Libs::Graphics::ShaderRecompiler::Spirv::Emitter
