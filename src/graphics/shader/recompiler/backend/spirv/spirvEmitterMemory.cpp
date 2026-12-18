#include "graphics/host_gpu/renderer/cache/bufferCachePages.h"
#include "graphics/shader/recompiler/frontend/decode/ShaderDecoder.h"
#include "graphics/shader/recompiler/backend/spirv/spirvEmitterInstructions.h"
#include "graphics/shader/recompiler/backend/spirv/SpirvEmitter.h"

#include <algorithm>
#include <bit>
#include <utility>

namespace Libs::Graphics::ShaderRecompiler::Spirv::Emitter {
namespace {

uint32_t AndCondition(EmitterState& state, uint32_t lhs, uint32_t rhs) {
	return Binary(state, spv::OpLogicalAnd, TypeBool(state), lhs, rhs);
}

uint32_t EmitDsMaskedLaneRead(EmitterState& state, uint32_t source, uint32_t target,
                              uint32_t exec) {
	if (state.lane_count == 2) {
		target = Binary(state, spv::OpBitwiseAnd, TypeU32(state), target, ConstantU32(state, 31));
	}
	const auto shuffled = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpGroupNonUniformShuffle, TypeU32(state), shuffled,
	                          ConstantU32(state, spv::ScopeSubgroup), source, target);
	const auto source_exec = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpGroupNonUniformShuffle, TypeBool(state), source_exec,
	                          ConstantU32(state, spv::ScopeSubgroup), exec, target);
	const auto source_active =
	    AndCondition(state, source_exec, EmitSubgroupLaneActiveBool(state, target));
	return Select(state, TypeU32(state), source_active, shuffled, ConstantU32(state, 0));
}

struct BufferAddress {
	uint32_t offset;
	uint32_t byte;
};

BufferAddress CalculateBufferAddress(EmitterState& state, uint32_t index, uint32_t offset,
                                     uint32_t soffset, uint32_t immediate, uint32_t stride,
                                     uint32_t swizzle, uint32_t index_stride) {
	const auto zero = ConstantU32(state, 0);
	const auto one  = ConstantU32(state, 1);
	const auto add  = [&](uint32_t lhs, uint32_t rhs) {
		return lhs == zero   ? rhs
		       : rhs == zero ? lhs
		                     : Binary(state, spv::OpIAdd, TypeU32(state), lhs, rhs);
	};
	const auto mul = [&](uint32_t lhs, uint32_t rhs) {
		return lhs == zero || rhs == zero ? zero
		       : lhs == one               ? rhs
		       : rhs == one               ? lhs
		                                  : Binary(state, spv::OpIMul, TypeU32(state), lhs, rhs);
	};
	if (immediate != 0u) {
		offset = add(offset, ConstantU32(state, immediate));
	}
	auto address = add(mul(index, stride), offset);
	if (swizzle != 0u) {
		const auto index_shift =
		    Binary(state, spv::OpIAdd, TypeU32(state), index_stride, ConstantU32(state, 3));
		const auto indices = Binary(state, spv::OpShiftLeftLogical, TypeU32(state),
		                            ConstantU32(state, 1), index_shift);
		const auto index_msb =
		    Binary(state, spv::OpShiftRightLogical, TypeU32(state), index, index_shift);
		const auto index_lsb =
		    Binary(state, spv::OpBitwiseAnd, TypeU32(state), index,
		           Binary(state, spv::OpISub, TypeU32(state), indices, ConstantU32(state, 1)));
		const auto offset_msb =
		    Binary(state, spv::OpBitwiseAnd, TypeU32(state), offset, ConstantU32(state, ~3u));
		const auto offset_lsb =
		    Binary(state, spv::OpBitwiseAnd, TypeU32(state), offset, ConstantU32(state, 3u));
		const auto msb = mul(add(mul(index_msb, stride), offset_msb), indices);
		const auto lsb = add(Binary(state, spv::OpShiftLeftLogical, TypeU32(state), index_lsb,
		                            ConstantU32(state, 2u)),
		                     offset_lsb);
		address        = Select(state, TypeU32(state), swizzle, add(msb, lsb), address);
	}
	return {offset, add(address, soffset)};
}

uint32_t BufferLane(EmitterState& state) {
	return Binary(state, spv::OpBitwiseAnd, TypeU32(state), EmitSubgroupLocalInvocationId(state),
	              ConstantU32(state, 63));
}

uint32_t BufferByteAddress(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem) {
	auto&      state  = ctx.state;
	const auto packed = StorageBufferPackedStride(state, mem);
	const auto stride = packed & 0x3fffu;
	auto       index  = ctx.Arg(inst, 1);
	if ((packed & (1u << 20u)) != 0u) {
		index = Binary(state, spv::OpIAdd, TypeU32(state), index, BufferLane(state));
	}
	if (const auto data = StorageBufferStrideData(state, mem); data != 0u) {
		// v424: stride and index stride from the draw (BindingLayout::buffer_stride_count); the
		// swizzle enable stays static and applies only to a non-zero stride, as materialized.
		const auto stride_id = Binary(state, spv::OpBitwiseAnd, TypeU32(state), data, ConstantU32(state, 0x3fffu));
		uint32_t   swizzle_id = 0u;
		if ((packed & (1u << 14u)) != 0u) {
			swizzle_id = Binary(state, spv::OpINotEqual, TypeBool(state), stride_id, ConstantU32(state, 0));
		}
		const auto index_stride_id = Binary(
		    state, spv::OpBitwiseAnd, TypeU32(state),
		    Binary(state, spv::OpShiftRightLogical, TypeU32(state), data, ConstantU32(state, 16u)),
		    ConstantU32(state, 3u));
		return CalculateBufferAddress(state, index, ctx.Arg(inst, 2), ctx.Arg(inst, 3), mem.offset,
		                              stride_id, swizzle_id, index_stride_id)
		    .byte;
	}
	const bool swizzle = stride != 0u && (packed & (1u << 14u)) != 0u;
	return CalculateBufferAddress(state, index, ctx.Arg(inst, 2), ctx.Arg(inst, 3), mem.offset,
	                              ConstantU32(state, stride),
	                              swizzle ? ConstantBool(state, true) : 0u,
	                              ConstantU32(state, (packed >> 16u) & 3u))
	    .byte;
}

uint32_t AddU64Low(EmitterState& state, uint32_t low, uint32_t high, uint32_t add_low,
                   uint32_t add_high, uint32_t& out_high) {
	const auto result = Binary(state, spv::OpIAdd, TypeU32(state), low, add_low);
	const auto carry  = Binary(state, spv::OpULessThan, TypeBool(state), result, low);
	out_high =
	    Binary(state, spv::OpIAdd, TypeU32(state),
	           Binary(state, spv::OpIAdd, TypeU32(state), high, add_high),
	           Select(state, TypeU32(state), carry, ConstantU32(state, 1), ConstantU32(state, 0)));
	return result;
}

uint32_t AddAddressOffset(EmitterState& state, const IR::MemoryInfo& mem, uint32_t low,
                          uint32_t& high) {
	const auto immediate = static_cast<int32_t>(mem.offset);
	if (immediate == 0) return low;
	const auto immediate_low  = ConstantU32(state, static_cast<uint32_t>(immediate));
	const auto immediate_high = ConstantU32(state, immediate < 0 ? UINT32_MAX : 0u);
	return AddU64Low(state, low, high, immediate_low, immediate_high, high);
}

uint32_t ScratchByteAddress(ValueEmitContext& ctx, const IR::MemoryInfo& mem, uint32_t low,
                            uint32_t high) {
	auto& state = ctx.state;
	low = AddAddressOffset(state, mem, low, high);
	const auto valid = Binary(state, spv::OpIEqual, TypeBool(state), high, ConstantU32(state, 0));
	return Select(state, TypeU32(state), valid, low, ConstantU32(state, UINT32_MAX));
}

uint32_t GuestAddress(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem) {
	auto& state = ctx.state;
	auto  low   = ctx.Arg(inst, 1);
	if (mem.kind == IR::ResourceKind::ScalarAddress) {
		low = Binary(state, spv::OpBitwiseAnd, TypeU32(state), low, ConstantU32(state, ~3u));
	}
	uint32_t address = 0;
	if (mem.address_is_full) {
		address = DeviceAddressFromWords(state, low, ctx.Arg(inst, 2));
	} else {
		const auto* handle = inst.Arg(0).Resolve().TryInstruction();
		if (handle == nullptr || handle->GetOpcode() != IR::ValueOpcode::GetAddressResource ||
		    handle->NumArgs() != 2) {
			ctx.Fail(inst, "has no address base pair");
			return ConstantDeviceAddress(state, 0);
		}
		auto base_low = ctx.Arg(*handle, 0);
		if (mem.kind == IR::ResourceKind::ScalarAddress) {
			base_low = Binary(state, spv::OpBitwiseAnd, TypeU32(state), base_low,
			                  ConstantU32(state, ~3u));
		}
		const auto base = DeviceAddressFromWords(state, base_low, ctx.Arg(*handle, 1));
		address         = Binary(state, spv::OpIAdd, TypeScalarU64(state), base,
		                         Unary(state, spv::OpUConvert, TypeScalarU64(state), low));
	}
	auto immediate = static_cast<int32_t>(mem.offset);
	if (mem.kind == IR::ResourceKind::ScalarAddress) {
		immediate = static_cast<int32_t>(static_cast<uint32_t>(immediate) & ~3u);
	}
	return immediate == 0
	           ? address
	           : Binary(state, spv::OpIAdd, TypeScalarU64(state), address,
	                    ConstantDeviceAddress(
	                        state, static_cast<uint64_t>(static_cast<int64_t>(immediate))));
}

uint32_t FaultElementPointer(EmitterState& state, uint32_t index) {
	const auto pointer = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpAccessChain, TypeStorageBufferElementPointer(state), pointer,
	                          state.fault_buffer_variable, ConstantU32(state, 0), index);
	return pointer;
}

void RecordBdaFault(EmitterState& state, uint32_t page) {
	const auto word =
	    Binary(state, spv::OpShiftRightLogical, TypeU32(state), page, ConstantU32(state, 5));
	const auto bit =
	    Binary(state, spv::OpShiftLeftLogical, TypeU32(state), ConstantU32(state, 1),
	           Binary(state, spv::OpBitwiseAnd, TypeU32(state), page, ConstantU32(state, 31)));
	const auto pointer = FaultElementPointer(state, word);
	const auto value   = state.builder.AllocateId();
	// Different invocations can fault on distinct pages in the same bitset word.
	// A load/OR/store loses one of those pages, preventing a complete retry.
	state.builder.AddFunction(spv::OpAtomicOr, TypeU32(state), value, pointer,
	                          ConstantU32(state, spv::ScopeDevice), ConstantU32(state, 0), bit);
}

// coherent: the guest load bypasses L0/GL1 (GLC/DLC), as a polling loop's does (a flag another
// workgroup, queue or the CPU publishes). Volatile, like the host binding's coherent load: a plain
// load in a loop with no stores is loop-invariant, so the driver may hoist it and the loop never
// sees the new value (the G6 device losses, 11-09: one ~3 KB block spinning at the gameplay load).
uint32_t LoadBdaDword(ValueEmitContext& ctx, uint32_t address, bool coherent = false) {
	auto&      state   = ctx.state;
	const auto bda     = GetBdaPointer(state, address);
	const auto present =
	    Binary(state, spv::OpINotEqual, TypeBool(state), bda, ConstantDeviceAddress(state, 0));
	return EmitValueOrZeroIfCondition(state, present, [&]() {
		const auto pointer = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpConvertUToPtr, TypePhysicalU32Pointer(state), pointer,
		                          bda);
		const auto         value     = state.builder.AllocateId();
		constexpr uint32_t alignment = sizeof(uint32_t);
		state.builder.AddFunction(
		    spv::OpLoad, TypeU32(state), value, pointer,
		    coherent ? (spv::MemoryAccessAlignedMask | spv::MemoryAccessVolatileMask)
		             : spv::MemoryAccessAlignedMask,
		    alignment);
		if (coherent && GetCoherentLoadAcquire()) {
			EmitAtomicMemoryBarrier(state, IR::ResourceKind::Buffer);
		}
		return value;
	});
}

uint32_t LoadBda(ValueEmitContext& ctx, uint32_t address, uint32_t active, uint32_t bits) {
	auto& state = ctx.state;
	return EmitValueOrZeroIfCondition(state, active, [&]() {
		const auto aligned = Binary(state, spv::OpBitwiseAnd, TypeScalarU64(state), address,
		                            ConstantDeviceAddress(state, ~uint64_t {3}));
		const auto first   = LoadBdaDword(ctx, aligned);
		const auto byte =
		    Binary(state, spv::OpBitwiseAnd, TypeU32(state),
		           Unary(state, spv::OpUConvert, TypeU32(state), address), ConstantU32(state, 3));
		const auto crosses =
		    bits == 8u ? ConstantBool(state, false)
		               : Binary(state, bits == 16u ? spv::OpUGreaterThan : spv::OpINotEqual,
		                        TypeBool(state), byte, ConstantU32(state, bits == 16u ? 2u : 0u));
		const auto second = EmitValueOrZeroIfCondition(state, crosses, [&]() {
			return LoadBdaDword(ctx, Binary(state, spv::OpIAdd, TypeScalarU64(state), aligned,
			                                ConstantDeviceAddress(state, sizeof(uint32_t))));
		});
		const auto shift =
		    Binary(state, spv::OpShiftLeftLogical, TypeU32(state), byte, ConstantU32(state, 3));
		const auto upper_shift =
		    Binary(state, spv::OpShiftLeftLogical, TypeU32(state),
		           Binary(state, spv::OpBitwiseAnd, TypeU32(state),
		                  Binary(state, spv::OpISub, TypeU32(state), ConstantU32(state, 4), byte),
		                  ConstantU32(state, 3)),
		           ConstantU32(state, 3));
		const auto merged =
		    Binary(state, spv::OpBitwiseOr, TypeU32(state),
		           Binary(state, spv::OpShiftRightLogical, TypeU32(state), first, shift),
		           Binary(state, spv::OpShiftLeftLogical, TypeU32(state), second, upper_shift));
		return bits == 32u ? merged
		                   : Binary(state, spv::OpBitwiseAnd, TypeU32(state), merged,
		                            ConstantU32(state, bits == 8u ? 0xffu : 0xffffu));
	});
}

uint32_t ByteAddress(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem) {
	if (mem.kind == IR::ResourceKind::Buffer) {
		const auto resource = ResourceForDescriptor(ctx.state, IR::DescriptorBindingKind::Buffers,
		                                            mem.resource);
		const auto prefix = MemoryByteOffset(ctx.state, resource);
		const auto address = Binary(ctx.state, spv::OpIAdd, TypeU32(ctx.state),
		                            BufferByteAddress(ctx, inst, mem), prefix);
		// The host binding prefix must not wrap an out-of-range guest address into the buffer.
		return Select(ctx.state, TypeU32(ctx.state),
		              Binary(ctx.state, spv::OpUGreaterThanEqual, TypeBool(ctx.state), address, prefix),
		              address, ConstantU32(ctx.state, UINT32_MAX));
	}
	if (mem.kind == IR::ResourceKind::Lds || mem.kind == IR::ResourceKind::Gds) {
		if (mem.offset == 0u) {
			return ctx.Arg(inst, 0);
		}
		return Binary(ctx.state, spv::OpIAdd, TypeU32(ctx.state), ctx.Arg(inst, 0),
		              ConstantU32(ctx.state, mem.offset));
	}
	if (mem.kind != IR::ResourceKind::Scratch) {
		EXIT("physical address memory must use the BDA emitter\n");
	}
	return ScratchByteAddress(ctx, mem, ctx.Arg(inst, 1), ctx.Arg(inst, 2));
}

uint32_t DwordIndex(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem) {
	auto address = ByteAddress(ctx, inst, mem);
	if (mem.kind == IR::ResourceKind::Lds || mem.kind == IR::ResourceKind::Gds) {
		// RDNA2 DS region addresses retain bits [15:2] after adding the byte offset.
		address = Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state), address,
		                 ConstantU32(ctx.state, 0xffffu));
	}
	return Binary(ctx.state, spv::OpShiftRightLogical, TypeU32(ctx.state),
	              address, ConstantU32(ctx.state, 2));
}

uint32_t LoadWordInBounds(ValueEmitContext& ctx, const MemoryResourceAccess& resource,
                          uint32_t index);
void StoreWordInBounds(ValueEmitContext& ctx, const MemoryResourceAccess& resource, uint32_t index,
                       uint32_t data);

uint32_t LoadSubwordInBounds(ValueEmitContext& ctx, const MemoryResourceAccess& resource,
                             uint32_t address, uint32_t index, uint32_t bits, bool sign_extend);

uint32_t LoadWordPrepared(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem,
                          const MemoryResourceAccess& resource) {
	const auto index = DwordIndex(ctx, inst, mem);
	if (resource.device_bounded) {
		return LoadWordInBounds(ctx, resource, DeviceBoundedIndex(ctx.state, resource, index));
	}
	return EmitValueOrZeroIfCondition(
	    ctx.state, EmitMemoryElementInBounds(ctx.state, resource, index),
	    [&]() { return LoadWordInBounds(ctx, resource, index); });
}

uint32_t LoadWord(ValueEmitContext& ctx, const IR::Inst& inst, IR::MemoryInfo mem) {
	return EmitValueOrZeroIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto resource = PrepareMemoryResourceAccess(ctx.state, mem);
		return LoadWordPrepared(ctx, inst, mem, resource);
	});
}

uint32_t LoadSubwordPrepared(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem,
                             const MemoryResourceAccess& resource, uint32_t bits,
                             bool sign_extend) {
	const auto address = ByteAddress(ctx, inst, mem);
	const auto index = Binary(
	    ctx.state, spv::OpShiftRightLogical, TypeU32(ctx.state), address,
	    ConstantU32(ctx.state, std::countr_zero(resource.element_bits / 8u)));
	if (resource.device_bounded) {
		return LoadSubwordInBounds(ctx, resource, address,
		                           DeviceBoundedIndex(ctx.state, resource, index), bits,
		                           sign_extend);
	}
	return EmitValueOrZeroIfCondition(
	    ctx.state, EmitMemoryElementInBounds(ctx.state, resource, index),
	    [&]() { return LoadSubwordInBounds(ctx, resource, address, index, bits, sign_extend); });
}

uint32_t LoadWordInBounds(ValueEmitContext& ctx, const MemoryResourceAccess& resource,
                          uint32_t index) {
	const auto value   = ctx.state.builder.AllocateId();
	const auto pointer = EmitMemoryElementPointer(ctx.state, resource, index);
	ctx.state.builder.AddFunction(spv::OpLoad, TypeU32(ctx.state), value, pointer,
	                              resource.memory_access);
	if (resource.memory_access != spv::MemoryAccessMaskNone && GetCoherentLoadAcquire()) {
		EmitAtomicMemoryBarrier(ctx.state, IR::ResourceKind::Buffer);
	}
	return value;
}

uint32_t LoadSubwordInBounds(ValueEmitContext& ctx, const MemoryResourceAccess& resource,
                             uint32_t address, uint32_t index, uint32_t bits, bool sign_extend) {
	uint32_t value;
	if (resource.element_bits < 32u) {
		const auto loaded = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(spv::OpLoad, TypeStorageBufferElement(ctx.state, bits), loaded,
		                              EmitMemoryElementPointer(ctx.state, resource, index),
		                              resource.memory_access);
		value = Unary(ctx.state, spv::OpUConvert, TypeU32(ctx.state), loaded);
	} else {
		const auto word = LoadWordInBounds(ctx, resource, index);
		const auto byte = Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state), address,
		                         ConstantU32(ctx.state, 3));
		const auto shift = Binary(ctx.state, spv::OpShiftLeftLogical, TypeU32(ctx.state), byte,
		                          ConstantU32(ctx.state, 3));
		value = Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state),
		               Binary(ctx.state, spv::OpShiftRightLogical, TypeU32(ctx.state), word, shift),
		               ConstantU32(ctx.state, bits == 8u ? 0xffu : 0xffffu));
	}
	if (!sign_extend) return value;
	const auto left = Binary(ctx.state, spv::OpShiftLeftLogical, TypeU32(ctx.state), value,
	                         ConstantU32(ctx.state, 32u - bits));
	return Binary(ctx.state, spv::OpShiftRightArithmetic, TypeU32(ctx.state), left,
	              ConstantU32(ctx.state, 32u - bits));
}

// Cargas crudas de 8/16 bits (buffer_load_ubyte/ushort) de un bufer enlazado: se leen como el
// DWORD que las contiene, desplazado y enmascarado, en vez de un OpLoad de 8/16 bits por el alias
// buffers_u8/buffers_u16. El driver de NVIDIA (NVVM) no compilaba el unico compute con cargas de
// 16 bits de un SSBO (b9a6aa9f70477c6d, adyacencia de triangulos: "NVVM compilation failed: 3",
// sus dispatches se saltaban). Mismo resultado: los limites del alias ya salen de los DWORD del
// rango (longitud u16 = dwords << 1). Las escrituras siguen por el alias (no hay RMW sin atomicas).
// KYTY_SUBWORD_LOAD_NATIVE=1 vuelve al OpLoad de 8/16 bits (diagnostico).
static bool SubwordLoadThroughDword() {
	static const bool value = [] {
		const char* env = std::getenv("KYTY_SUBWORD_LOAD_NATIVE");
		return env == nullptr || env[0] != '1';
	}();
	return value;
}

uint32_t LoadSubword(ValueEmitContext& ctx, const IR::Inst& inst, IR::MemoryInfo mem, uint32_t bits,
                     bool sign_extend) {
	return EmitValueOrZeroIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		auto resource_mem = mem;
		if (SubwordLoadThroughDword() && mem.kind == IR::ResourceKind::Buffer && !mem.formatted &&
		    mem.data_bits < 32u) {
			resource_mem.data_bits = 32u;
		}
		const auto resource = PrepareMemoryResourceAccess(ctx.state, resource_mem);
		return LoadSubwordPrepared(ctx, inst, mem, resource, bits, sign_extend);
	});
}

Prospero::BufferFormat BufferFormat(const ValueEmitContext& ctx, const IR::MemoryInfo& mem) {
	return mem.typed ? Format::DecodeTBufferFormat(mem.data_format, mem.number_format)
	                 : StorageBufferFormat(ctx.state, mem);
}

IR::MemoryInfo RebaseRawComponent(IR::MemoryInfo mem, uint32_t component) {
	mem.offset += component * 4u;
	mem.data_dwords     = 1u;
	mem.component_index = component;
	return mem;
}

using Format::FormattedSource;
using Format::FormattedSourceKind;

FormattedSource ResolveFormattedSource(ValueEmitContext& ctx, const IR::MemoryInfo& mem,
                                       const Format::BufferFormatInfo& info,
                                       uint32_t                        output_component) {
	if (mem.typed) {
		return output_component < info.component_count
		           ? FormattedSource {FormattedSourceKind::Memory, output_component}
		           : FormattedSource {};
	}
	const auto selector = GetDstSel(ctx.state.program.info.buffers[mem.resource].descriptor_swizzle,
	                                output_component);
	const auto source   = Format::ResolveFormattedSource(info, selector);
	if (source.kind == FormattedSourceKind::Invalid) {
		ExitDescriptorBindingFailure(ctx.state, IR::DescriptorBindingKind::Buffers, mem.resource,
		                             "buffer descriptor has reserved dst_sel");
	}
	return source;
}

uint32_t FormattedConstant(ValueEmitContext& ctx, const Format::BufferFormatInfo& info,
                           FormattedSourceKind kind) {
	return ConstantU32(ctx.state, Format::FormattedConstantBits(info, kind));
}

template <typename LoadWordFn, typename LoadSubwordFn>
uint32_t LoadFormattedComponent(ValueEmitContext& ctx, const Format::BufferFormatInfo& info,
                                FormattedSource source, LoadWordFn&& load_word,
                                LoadSubwordFn&& load_subword) {
	if (source.kind != FormattedSourceKind::Memory) {
		return FormattedConstant(ctx, info, source.kind);
	}
	const auto component = source.component;
	const auto bits      = info.component_bits[component];
	auto raw = info.packed_bitfield || bits == 32u ? load_word(component)
	                                                : load_subword(component, bits);
	if (info.packed_bitfield || (bits < 32u && IsSignedFormatComponent(info.type))) {
		const auto type =
		    IsSignedFormatComponent(info.type) ? TypeI32(ctx.state) : TypeU32(ctx.state);
		const auto source_value =
		    type == TypeI32(ctx.state) ? Unary(ctx.state, spv::OpBitcast, type, raw) : raw;
		const auto extracted = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(IsSignedFormatComponent(info.type) ? spv::OpBitFieldSExtract
		                                                                 : spv::OpBitFieldUExtract,
		                              type, extracted, source_value,
		                              ConstantU32(ctx.state, info.packed_bitfield
		                                                         ? info.component_bit_offset[component]
		                                                         : 0u),
		                              ConstantU32(ctx.state, bits));
		raw = type == TypeI32(ctx.state)
		          ? Unary(ctx.state, spv::OpBitcast, TypeU32(ctx.state), extracted)
		          : extracted;
	}
	return NormalizeFormatComponent(ctx.state, info, component, raw);
}

void StoreSubwordInBounds(ValueEmitContext& ctx, const IR::MemoryInfo& mem,
                          const MemoryResourceAccess& resource, uint32_t address, uint32_t index,
                          uint32_t bits, uint32_t data) {
	const auto pointer = EmitMemoryElementPointer(ctx.state, resource, index);
	if (resource.element_bits < 32u) {
		ctx.state.builder.AddFunction(
		    spv::OpStore, pointer,
		    Unary(ctx.state, spv::OpUConvert, TypeStorageBufferElement(ctx.state, bits), data),
		    resource.memory_access);
		return;
	}
	const auto shift   = Binary(ctx.state, spv::OpShiftLeftLogical, TypeU32(ctx.state),
	                            Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state), address,
	                                   ConstantU32(ctx.state, 3)),
	                            ConstantU32(ctx.state, 3));
	const auto mask    = Binary(ctx.state, spv::OpShiftLeftLogical, TypeU32(ctx.state),
	                            ConstantU32(ctx.state, bits == 8u ? 0xffu : 0xffffu), shift);
	const auto value   = Binary(ctx.state, spv::OpShiftLeftLogical, TypeU32(ctx.state),
	                            Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state), data,
	                                   ConstantU32(ctx.state, bits == 8u ? 0xffu : 0xffffu)),
	                            shift);
	const auto merge   = [&](uint32_t old) {
		return Binary(ctx.state, spv::OpBitwiseOr, TypeU32(ctx.state),
		              Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state), old,
		                     Unary(ctx.state, spv::OpNot, TypeU32(ctx.state), mask)),
		              value);
	};
	if (mem.kind == IR::ResourceKind::Scratch) {
		const auto old = ctx.state.builder.AllocateId();
		ctx.state.builder.AddFunction(spv::OpLoad, TypeU32(ctx.state), old, pointer);
		ctx.state.builder.AddFunction(spv::OpStore, pointer, merge(old));
	} else {
		AtomicUpdate(ctx.state, pointer, mem.kind, merge);
	}
}

void StoreSubwordPrepared(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem,
                          const MemoryResourceAccess& resource, uint32_t bits, uint32_t data) {
	const auto address = ByteAddress(ctx, inst, mem);
	const auto index = Binary(
	    ctx.state, spv::OpShiftRightLogical, TypeU32(ctx.state), address,
	    ConstantU32(ctx.state, std::countr_zero(resource.element_bits / 8u)));
	// Native 8/16-bit storage only: a 32-bit view merges the subword into its dword with a
	// compare-exchange loop, and out-of-range atomics return undefined values.
	if (resource.device_bounded && resource.element_bits < 32u && resource.write_base == 0u) {
		StoreSubwordInBounds(ctx, mem, resource, address,
		                     DeviceBoundedIndex(ctx.state, resource, index), bits, data);
		return;
	}
	EmitIfCondition(
	    ctx.state, EmitMemoryElementInBounds(ctx.state, resource, index), [&]() {
		    StoreSubwordInBounds(ctx, mem, resource, address, index, bits, data);
	    });
}

void StoreSubword(ValueEmitContext& ctx, const IR::Inst& inst, IR::MemoryInfo mem, uint32_t bits) {
	EmitIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto resource = PrepareMemoryResourceAccess(ctx.state, mem);
		StoreSubwordPrepared(ctx, inst, mem, resource, bits, ctx.Arg(inst, inst.NumArgs() - 2));
	});
}

void StoreWordInBounds(ValueEmitContext& ctx, const MemoryResourceAccess& resource, uint32_t index,
                       uint32_t data) {
	ctx.state.builder.AddFunction(spv::OpStore,
	                              EmitMemoryElementPointer(ctx.state, resource, index), data,
	                              resource.memory_access);
}

template <typename Fn>
void ForEachLocalFlatAccess(ValueEmitContext& ctx, const IR::Inst& inst, Fn&& emit) {
	auto& state = ctx.state;
	auto mem = ctx.Memory(inst);
	auto high = ctx.Arg(inst, 2);
	const auto low = AddAddressOffset(state, mem, ctx.Arg(inst, 1), high);
	const auto index = Binary(state, spv::OpShiftRightLogical, TypeU32(state), low, ConstantU32(state, 2));
	const auto aligned = Binary(state, spv::OpIEqual, TypeBool(state), ConstantU32(state, 0),
	    Binary(state, spv::OpBitwiseAnd, TypeU32(state), low, ConstantU32(state, 3)));
	for (const auto kind: {IR::ResourceKind::Scratch, IR::ResourceKind::Lds}) {
		mem.kind = kind;
		const auto resource = PrepareMemoryResourceAccess(state, mem);
		const auto aperture = kind == IR::ResourceKind::Scratch ? Decoder::PrivateApertureHigh
		                                                       : Decoder::SharedApertureHigh;
		const auto selected = Binary(state, spv::OpIEqual, TypeBool(state), high, ConstantU32(state, aperture));
		const auto valid = AndCondition(state, aligned,
		    AndCondition(state, selected, EmitMemoryElementInBounds(state, resource, index)));
		emit(resource, index, valid);
	}
}

uint32_t LoadLocalFlat(ValueEmitContext& ctx, const IR::Inst& inst) {
	return EmitValueOrZeroIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		uint32_t result = 0;
		ForEachLocalFlatAccess(ctx, inst, [&](const auto& resource, uint32_t index, uint32_t valid) {
			const auto value = EmitValueOrZeroIfCondition(ctx.state, valid, [&]() {
				return LoadWordInBounds(ctx, resource, index);
			});
			result = result == 0 ? value : Binary(ctx.state, spv::OpBitwiseOr, TypeU32(ctx.state), result, value);
		});
		return result;
	});
}

void StoreLocalFlat(ValueEmitContext& ctx, const IR::Inst& inst) {
	EmitIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		ForEachLocalFlatAccess(ctx, inst, [&](const auto& resource, uint32_t index, uint32_t valid) {
			EmitIfCondition(ctx.state, valid, [&]() {
				StoreWordInBounds(ctx, resource, index, ctx.Arg(inst, inst.NumArgs() - 2));
			});
		});
	});
}

void StoreWordPrepared(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem,
                       const MemoryResourceAccess& resource, uint32_t data) {
	const auto index = DwordIndex(ctx, inst, mem);
	// A write-tracked store marks the write bitmap at its index: only in-range ones may.
	if (resource.device_bounded && resource.write_base == 0u) {
		StoreWordInBounds(ctx, resource, DeviceBoundedIndex(ctx.state, resource, index), data);
		return;
	}
	EmitIfCondition(ctx.state, EmitMemoryElementInBounds(ctx.state, resource, index), [&]() {
		StoreWordInBounds(ctx, resource, index, data);
	});
}

void StoreWord(ValueEmitContext& ctx, const IR::Inst& inst, IR::MemoryInfo mem) {
	auto& state = ctx.state;
	EmitIfCondition(state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto data = ctx.Arg(inst, inst.NumArgs() - 2);
		const auto store = [&](uint32_t resource) {
			if (mem.kind == IR::ResourceKind::Buffer) {
				const auto& buffer = state.program.info.buffers[resource];
				const bool indirect = buffer.source < state.program.descriptor_sources.size() &&
				                      state.program.descriptor_sources[buffer.source].indirect_descriptor;
				if (indirect && state.program.bindings.buffer_stride_count > resource) {
					// v424: the stride is per-draw data: skip the store at run time when the draw's
					// canonical packed stride is zero (as the constant check did).
					IR::MemoryInfo stride_mem = mem;
					stride_mem.resource       = resource;
					const auto keep = Binary(state, spv::OpINotEqual, TypeBool(state),
					                         StorageBufferStrideData(state, stride_mem), ConstantU32(state, 0));
					EmitIfCondition(state, keep, [&]() {
						mem.resource = resource;
						const auto access = PrepareMemoryResourceAccess(state, mem);
						StoreWordPrepared(ctx, inst, mem, access, data);
					});
					return;
				}
				if (buffer.packed_stride == 0u && indirect) return;
			}
			mem.resource = resource;
			const auto access = PrepareMemoryResourceAccess(state, mem);
			StoreWordPrepared(ctx, inst, mem, access, data);
		};
		if (mem.kind != IR::ResourceKind::Buffer ||
		    state.program.info.buffers[mem.resource].indirect_root != mem.resource) {
			store(mem.resource);
			return;
		}
		const auto& buffer = state.program.info.buffers[mem.resource];
		const auto* handle = inst.Arg(0).ResolveInstruction();
		if (handle == nullptr || buffer.indirect_resources.empty() ||
		    state.flattened_srt_variable == 0 || buffer.indirect_search_iterations == 0u) {
			ctx.Fail(inst, "has no indirect buffer runtime mapping");
			return;
		}
		const auto selected = EmitIndirectResourceIndex(
		    state, ctx.Arg(*handle, 0), buffer.indirect_mapping_offset,
		    buffer.indirect_search_iterations, UINT32_MAX);
		const auto merge = state.builder.AllocateId();
		std::vector<uint32_t> labels(buffer.indirect_resources.size());
		std::vector<uint32_t> branches {spv::OpSwitch, selected, merge};
		for (uint32_t i = 0; i < labels.size(); ++i) {
			labels[i] = state.builder.AllocateId();
			branches.push_back(i);
			branches.push_back(labels[i]);
		}
		state.builder.AddFunction(spv::OpSelectionMerge, merge, spv::SelectionControlMaskNone);
		state.builder.AddFunction(branches);
		for (uint32_t i = 0; i < labels.size(); ++i) {
			EmitLabel(state, labels[i]);
			store(buffer.indirect_resources[i]);
			state.builder.AddFunction(spv::OpBranch, merge);
		}
		EmitLabel(state, merge);
	});
}

template <typename Fn>
uint32_t EmitAtomicAccess(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem,
                          Fn&& operation) {
	return EmitValueOrZeroIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto index = DwordIndex(ctx, inst, mem);
		const auto resource = PrepareMemoryResourceAccess(ctx.state, mem);
		return EmitValueOrZeroIfCondition(
		    ctx.state, EmitMemoryElementInBounds(ctx.state, resource, index), [&]() {
			    return operation(EmitMemoryElementPointer(ctx.state, resource, index));
		    });
	});
}

template <typename Fn>
uint32_t EmitAtomicUpdate(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem,
                          Fn&& replacement) {
	const auto value = ctx.Arg(inst, inst.NumArgs() - 2);
	return EmitAtomicAccess(ctx, inst, mem, [&](uint32_t pointer) {
		return AtomicUpdate(ctx.state, pointer, mem.kind,
		                    [&](uint32_t old) { return replacement(ctx.state, old, value); });
	});
}

uint32_t AtomicIncrement(EmitterState& state, uint32_t old, uint32_t limit) {
	// old >= limit ? 0 : old + 1 (unsigned).
	const auto wrap = Binary(state, spv::OpUGreaterThanEqual, TypeBool(state), old, limit);
	const auto next = Binary(state, spv::OpIAdd, TypeU32(state), old, ConstantU32(state, 1));
	return Select(state, TypeU32(state), wrap, ConstantU32(state, 0), next);
}

uint32_t AtomicDecrement(EmitterState& state, uint32_t old, uint32_t limit) {
	// old == 0 || old > limit ? limit : old - 1 (unsigned).
	const auto zero  = Binary(state, spv::OpIEqual, TypeBool(state), old, ConstantU32(state, 0));
	const auto above = Binary(state, spv::OpUGreaterThan, TypeBool(state), old, limit);
	const auto wrap  = Binary(state, spv::OpLogicalOr, TypeBool(state), zero, above);
	const auto next  = Binary(state, spv::OpISub, TypeU32(state), old, ConstantU32(state, 1));
	return Select(state, TypeU32(state), wrap, limit, next);
}

struct PreparedFormattedMemory {
	Format::BufferFormatInfo info;
	MemoryResourceAccess     resource;
	uint32_t                 base = 0;
	uint32_t                 in_bounds = 0;
};

PreparedFormattedMemory PrepareFormattedMemory(ValueEmitContext& ctx, const IR::Inst& inst,
                                               const IR::MemoryInfo& mem,
                                               const MemoryResourceAccess& resource,
                                               const Format::BufferFormatInfo& info) {
	PreparedFormattedMemory plan;
	plan.info      = info;
	plan.resource  = resource;
	const auto start = ByteAddress(ctx, inst, mem);
	// Check the whole, unaligned format span before aligning the actual memory address.
	const auto end = Binary(ctx.state, spv::OpIAdd, TypeU32(ctx.state), start,
	                        ConstantU32(ctx.state, info.byte_size - 1u));
	const auto last_index = Binary(ctx.state, spv::OpShiftRightLogical, TypeU32(ctx.state), end,
	                               ConstantU32(ctx.state, std::countr_zero(resource.element_bits / 8u)));
	plan.in_bounds = AndCondition(
	    ctx.state, Binary(ctx.state, spv::OpUGreaterThanEqual, TypeBool(ctx.state), end, start),
	    EmitMemoryElementInBounds(ctx.state, plan.resource, last_index));
	plan.base = Binary(ctx.state, spv::OpBitwiseAnd, TypeU32(ctx.state), start,
	                   ConstantU32(ctx.state, ~(std::min(4u, info.byte_size) - 1u)));
	return plan;
}

std::pair<uint32_t, uint32_t> FormattedComponentAddress(EmitterState& state,
                                                       const PreparedFormattedMemory& plan,
                                                       uint32_t component) {
	// Components advance sequentially from one address; do not reapply buffer swizzling.
	const auto offset = Format::GetFormatComponentByteOffset(plan.info, component);
	const auto address = offset == 0u ? plan.base : Binary(
	    state, spv::OpIAdd, TypeU32(state), plan.base, ConstantU32(state, offset));
	return {address, Binary(state, spv::OpShiftRightLogical, TypeU32(state), address,
	                        ConstantU32(state, std::countr_zero(plan.resource.element_bits / 8u)))};
}

uint32_t LoadFormattedInBounds(ValueEmitContext& ctx, const IR::MemoryInfo& mem,
                               const PreparedFormattedMemory& plan, uint32_t output_component) {
	return LoadFormattedComponent(
	    ctx, plan.info, ResolveFormattedSource(ctx, mem, plan.info, output_component),
	    [&](uint32_t component) {
		    return LoadWordInBounds(ctx, plan.resource,
		                            FormattedComponentAddress(ctx.state, plan, component).second);
	    },
	    [&](uint32_t component, uint32_t bits) {
		    const auto [address, index] = FormattedComponentAddress(ctx.state, plan, component);
		    return LoadSubwordInBounds(ctx, plan.resource, address, index, bits, false);
	    });
}

uint32_t ConstructU32Composite(EmitterState& state, uint32_t components,
                               const std::array<uint32_t, 4>& values) {
	if (components == 1u) return values[0];
	const auto            result = state.builder.AllocateId();
	std::vector<uint32_t> words {spv::OpCompositeConstruct, TypeU32Composite(state, components),
	                             result};
	words.insert(words.end(), values.begin(), values.begin() + components);
	state.builder.AddFunction(words);
	return result;
}

uint32_t FormattedOutOfBoundsValue(ValueEmitContext& ctx, const IR::MemoryInfo& mem,
                                   const PreparedFormattedMemory& plan, uint32_t components) {
	std::array<uint32_t, 4> values {};
	for (uint32_t component = 0; component < components; component++) {
		const auto source = ResolveFormattedSource(ctx, mem, plan.info, component);
		values[component] = FormattedConstant(ctx, plan.info, source.kind);
	}
	return ConstructU32Composite(ctx.state, components, values);
}

uint32_t FormattedLoad(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem) {
	return EmitValueOrZeroIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto resource = PrepareMemoryResourceAccess(ctx.state, mem);
		const auto info = Format::GetFormatInfo(BufferFormat(ctx, mem));
		if (info.type == Format::ComponentType::Unknown) {
			return LoadWordPrepared(ctx, inst, RebaseRawComponent(mem, 0u), resource);
		}
		const auto plan = PrepareFormattedMemory(ctx, inst, mem, resource, info);
		return EmitValueOrDefaultIfCondition(
		    ctx.state, plan.in_bounds, TypeU32(ctx.state),
		    FormattedOutOfBoundsValue(ctx, mem, plan, 1u),
		    [&]() { return LoadFormattedInBounds(ctx, mem, plan, 0u); });
	});
}

uint32_t EncodeFormattedStoreComponent(ValueEmitContext& ctx,
                                       const Format::BufferFormatInfo& info,
                                       uint32_t component, uint32_t data) {
	auto& state = ctx.state;
	const auto bits = info.component_bits[component];
	const bool normalized = info.type == Format::ComponentType::Unorm ||
	                        info.type == Format::ComponentType::Snorm;
	const bool scaled = info.type == Format::ComponentType::Uscaled ||
	                    info.type == Format::ComponentType::Sscaled;
	if (normalized || scaled) {
		// Two-bit packed channels are unsigned even in signed formats.
		const bool is_signed = bits != 2u && (info.type == Format::ComponentType::Snorm ||
		                                      info.type == Format::ComponentType::Sscaled);
		const auto max_value = static_cast<float>((1u << (bits - (is_signed ? 1u : 0u))) - 1u);
		const auto lower = normalized ? (is_signed ? -1.0f : 0.0f)
		                              : (is_signed ? -max_value - 1.0f : 0.0f);
		const auto upper = normalized ? 1.0f : max_value;
		auto value = Select(state, TypeF32(state), EmitClassifyF32Bits(state, data).nan,
		                    ConstantF32Value(state, 0.0f), EmitBitCastF32U32(state, data));
		value = EmitGlsl<GLSLstd450FClamp, IR::Type::F32>(
		    state, value, ConstantF32Value(state, lower), ConstantF32Value(state, upper));
		if (normalized) {
			value = EmitFPRoundEven32(
			    state, EmitFPMul32(state, value, ConstantF32Value(state, max_value)));
		}
		// Float-to-integer conversion truncates scaled values toward zero.
		value = Unary(state, is_signed ? spv::OpConvertFToS : spv::OpConvertFToU,
		              is_signed ? TypeI32(state) : TypeU32(state), value);
		return is_signed ? Unary(state, spv::OpBitcast, TypeU32(state), value) : value;
	}
	if (bits == 16u && info.type == Format::ComponentType::Float) {
		const auto pair = EmitCompositeConstructF32x2(
		    state, EmitBitCastF32U32(state, data), ConstantF32Value(state, 0.0f));
		return EmitPackHalf2x16(state, pair);
	}
	return data;
}

void StoreFormattedPrepared(ValueEmitContext& ctx, const IR::Inst& inst,
                             const IR::MemoryInfo& mem, const MemoryResourceAccess& resource,
                             const Format::BufferFormatInfo& info, uint32_t data,
                             uint32_t components) {
	// RDNA2 formatted stores transfer the entire format, zero-filling missing VGPRs.
	const auto plan = PrepareFormattedMemory(ctx, inst, mem, resource, info);
	EmitIfCondition(ctx.state, plan.in_bounds, [&]() {
		auto packed = ConstantU32(ctx.state, 0);
		for (uint32_t component = 0; component < info.component_count; component++) {
			auto value = ConstantU32(ctx.state, 0);
			if (component < components) {
				value = data;
				if (components != 1u) {
					value = ctx.state.builder.AllocateId();
					ctx.state.builder.AddFunction(spv::OpCompositeExtract, TypeU32(ctx.state),
					                              value, data, component);
				}
			}
			value = EncodeFormattedStoreComponent(ctx, info, component, value);
			const auto bits = info.component_bits[component];
			if (info.packed_bitfield) {
				packed = EmitBitFieldInsert(
				    ctx.state, packed, value,
				    ConstantU32(ctx.state, info.component_bit_offset[component]),
				    ConstantU32(ctx.state, bits));
			} else {
				const auto [address, index] = FormattedComponentAddress(ctx.state, plan, component);
				if (bits == 8u || bits == 16u) {
					StoreSubwordInBounds(ctx, mem, plan.resource, address, index, bits, value);
				} else {
					StoreWordInBounds(ctx, plan.resource, index, value);
				}
			}
		}
		if (info.packed_bitfield) {
			StoreWordInBounds(ctx, plan.resource,
			                  FormattedComponentAddress(ctx.state, plan, 0u).second, packed);
		}
	});
}

void FormattedStore(ValueEmitContext& ctx, const IR::Inst& inst, const IR::MemoryInfo& mem) {
	EmitIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto resource = PrepareMemoryResourceAccess(ctx.state, mem);
		const auto data     = ctx.Arg(inst, inst.NumArgs() - 2);
		const auto info     = Format::GetFormatInfo(BufferFormat(ctx, mem));
		if (info.type == Format::ComponentType::Unknown) {
			StoreWordPrepared(ctx, inst, RebaseRawComponent(mem, 0u), resource, data);
			return;
		}
		StoreFormattedPrepared(ctx, inst, mem, resource, info, data, 1u);
	});
}

uint32_t LoadIndirectScalarBuffer(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto&       state  = ctx.state;
	const auto& handle = *inst.Arg(0).ResolveInstruction();
	const auto  word1  = ctx.Arg(handle, 1);
	const auto  stride = EmitBitFieldUExtract(state, word1, ConstantU32(state, 16),
	                                         ConstantU32(state, 14));
	const auto size = Binary(
	    state, spv::OpIMul, TypeScalarU64(state),
	    Unary(state, spv::OpUConvert, TypeScalarU64(state),
	          EmitUMax32(state, stride, ConstantU32(state, 1))),
	    Unary(state, spv::OpUConvert, TypeScalarU64(state), ctx.Arg(handle, 2)));
	const auto offset = Binary(
	    state, spv::OpIAdd, TypeScalarU64(state),
	    Unary(state, spv::OpUConvert, TypeScalarU64(state),
	          Binary(state, spv::OpBitwiseAnd, TypeU32(state), ctx.Arg(inst, 1),
	                 ConstantU32(state, ~3u))),
	    ConstantDeviceAddress(state, ctx.Memory(inst).offset & ~3u));
	const auto end = Binary(state, spv::OpIAdd, TypeScalarU64(state), offset,
	                        ConstantDeviceAddress(state, sizeof(uint32_t)));
	const auto base_low  = Binary(state, spv::OpBitwiseAnd, TypeU32(state), ctx.Arg(handle, 0),
	                              ConstantU32(state, ~3u));
	const auto base_high = Binary(state, spv::OpBitwiseAnd, TypeU32(state), word1,
	                              ConstantU32(state, 0xffffu));
	// A V# with base 0 reads zero, as the host binding does (the null buffer): page 0 never has a
	// table entry, so loading through it would fault and retry forever.
	const auto non_null = Binary(state, spv::OpINotEqual, TypeBool(state),
	                             Binary(state, spv::OpBitwiseOr, TypeU32(state), base_low, base_high),
	                             ConstantU32(state, 0));
	return EmitValueOrZeroIfCondition(
	    state,
	    AndCondition(state, non_null,
	                 Binary(state, spv::OpULessThanEqual, TypeBool(state), end, size)),
	    [&]() {
		    const auto base = DeviceAddressFromWords(state, base_low, base_high);
		    return LoadBdaDword(ctx, Binary(state, spv::OpIAdd, TypeScalarU64(state), base, offset));
	    });
}

struct IndirectBufferAccess {
	uint32_t address;
	uint32_t offset;
	uint32_t stride;
	uint32_t swizzle;
	uint32_t format;
	uint32_t selector;
	uint32_t mode;
	uint32_t records;
	uint32_t index_in_bounds;
	uint32_t scalar_in_bounds;
	uint32_t raw_records;
	uint32_t raw_index_in_bounds;
};

IndirectBufferAccess PrepareIndirectBuffer(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto&       state  = ctx.state;
	const auto& handle = *inst.Arg(0).ResolveInstruction();
	const auto word1   = ctx.Arg(handle, 1);
	const auto word3   = ctx.Arg(handle, 3);
	const auto field = [&](uint32_t word, uint32_t first, uint32_t count) {
		return EmitBitFieldUExtract(state, word, ConstantU32(state, first), ConstantU32(state, count));
	};
	const auto nonzero = [&](uint32_t value) {
		return Binary(state, spv::OpINotEqual, TypeBool(state), value, ConstantU32(state, 0));
	};
	// A V# with base 0 holds no records, so every access is out of bounds and reads zero, as the
	// host binding does (the null buffer): page 0 never has a table entry, so loading through it
	// would fault and retry forever.
	const auto base_nonzero = nonzero(Binary(state, spv::OpBitwiseOr, TypeU32(state), ctx.Arg(handle, 0),
	                                         field(word1, 0, 16)));
	const auto records = Select(state, TypeU32(state), base_nonzero, ctx.Arg(handle, 2),
	                            ConstantU32(state, 0));
	const auto stride  = field(word1, 16, 14);
	const auto swizzle = AndCondition(state, nonzero(stride), nonzero(field(word1, 31, 1)));
	const auto index = Binary(
	    state, spv::OpIAdd, TypeU32(state), ctx.Arg(inst, 1),
	    Select(state, TypeU32(state), nonzero(field(word3, 23, 1)), BufferLane(state),
	           ConstantU32(state, 0)));
	const auto soffset = ctx.Arg(inst, 3);
	const auto address = CalculateBufferAddress(state, index, ctx.Arg(inst, 2), soffset,
	                                            ctx.Memory(inst).offset, stride, swizzle,
	                                            field(word3, 21, 2));
	const auto base = DeviceAddressFromWords(state, ctx.Arg(handle, 0), field(word1, 0, 16));
	const auto raw_records = Binary(state, spv::OpISub, TypeU32(state), records, soffset);
	return {
	    .address = Binary(state, spv::OpIAdd, TypeScalarU64(state), base,
	                      Unary(state, spv::OpUConvert, TypeScalarU64(state), address.byte)),
	    .offset = address.offset,
	    .stride = stride,
	    .swizzle = swizzle,
	    .format = field(word3, 12, 7),
	    .selector = ctx.Memory(inst).formatted ? field(word3, 0, 3) : 0u,
	    .mode = field(word3, 28, 2),
	    .records = records,
	    .index_in_bounds = Binary(state, spv::OpULessThan, TypeBool(state), index, records),
	    .scalar_in_bounds = Binary(state, spv::OpULessThanEqual, TypeBool(state), soffset, records),
	    .raw_records = raw_records,
	    .raw_index_in_bounds = Binary(state, spv::OpULessThan, TypeBool(state), index, raw_records),
	};
}

uint32_t IndirectBufferInBounds(EmitterState& state, const IndirectBufferAccess& buffer,
                                uint32_t displacement, uint32_t bytes, bool formatted) {
	const auto offset = displacement == 0u ? buffer.offset : Binary(
	    state, spv::OpIAdd, TypeU32(state), buffer.offset, ConstantU32(state, displacement));
	const auto has_payload = [&](uint32_t size) {
		return AndCondition(
		    state, Binary(state, spv::OpUGreaterThanEqual, TypeBool(state), size,
		                  ConstantU32(state, bytes)),
		    Binary(state, spv::OpULessThanEqual, TypeBool(state), offset,
		           Binary(state, spv::OpISub, TypeU32(state), size, ConstantU32(state, bytes))));
	};
	const auto structured = AndCondition(
	    state, buffer.index_in_bounds,
	    formatted ? has_payload(buffer.stride)
	              : Binary(state, spv::OpULessThan, TypeBool(state), offset, buffer.stride));
	// OOB_SELECT=3 reduces NUM_RECORDS by SOFFSET before its offset/index checks.
	const auto raw = AndCondition(
	    state, buffer.scalar_in_bounds,
	    Select(state, TypeBool(state), buffer.swizzle,
	           AndCondition(state, buffer.raw_index_in_bounds, has_payload(buffer.stride)),
	           has_payload(buffer.raw_records)));
	auto in_bounds = Select(
	    state, TypeBool(state),
	    Binary(state, spv::OpIEqual, TypeBool(state), buffer.mode, ConstantU32(state, 0)),
	    structured, buffer.index_in_bounds);
	in_bounds = Select(
	    state, TypeBool(state),
	    Binary(state, spv::OpULessThan, TypeBool(state), buffer.mode, ConstantU32(state, 2)),
	    in_bounds,
	    Select(state, TypeBool(state),
	           Binary(state, spv::OpIEqual, TypeBool(state), buffer.mode, ConstantU32(state, 2)),
	           Binary(state, spv::OpINotEqual, TypeBool(state), buffer.records, ConstantU32(state, 0)),
	           raw));
	return in_bounds;
}

// An 8- or 16-bit raw load through a GPU-selected descriptor: the DWORD that holds the address
// (and the next one when the value crosses into it), shifted and masked. The IR widens the result
// (sign extension included) after the load, as for host bindings.
uint32_t LoadIndirectSubword(ValueEmitContext& ctx, const IndirectBufferAccess& buffer, uint32_t bits,
                             uint32_t valid_format, bool coherent) {
	auto&      state = ctx.state;
	const auto bytes = bits / 8u;
	const auto in_bounds =
	    AndCondition(state, valid_format, IndirectBufferInBounds(state, buffer, 0u, bytes, false));
	const auto aligned = Binary(state, spv::OpBitwiseAnd, TypeScalarU64(state), buffer.address,
	                            ConstantDeviceAddress(state, ~uint64_t {3}));
	const auto low_bits = Binary(state, spv::OpBitwiseAnd, TypeU32(state),
	                             Unary(state, spv::OpUConvert, TypeU32(state), buffer.address),
	                             ConstantU32(state, 3));
	const auto shift = Binary(state, spv::OpShiftLeftLogical, TypeU32(state), low_bits, ConstantU32(state, 3));
	const auto crosses = Binary(state, spv::OpUGreaterThan, TypeBool(state), low_bits, ConstantU32(state, 4u - bytes));
	const auto low = EmitValueOrZeroIfCondition(state, in_bounds,
	                                            [&]() { return LoadBdaDword(ctx, aligned, coherent); });
	const auto high = EmitValueOrZeroIfCondition(state, AndCondition(state, in_bounds, crosses), [&]() {
		return LoadBdaDword(ctx, Binary(state, spv::OpIAdd, TypeScalarU64(state), aligned,
		                                ConstantDeviceAddress(state, 4u)),
		                    coherent);
	});
	const auto shifted_low = Binary(state, spv::OpShiftRightLogical, TypeU32(state), low, shift);
	// The high DWORD's bits above the low ones; a shift by 32 is undefined, so only when crossing.
	const auto shifted_high = Select(
	    state, TypeU32(state), crosses,
	    Binary(state, spv::OpShiftLeftLogical, TypeU32(state), high,
	           Binary(state, spv::OpISub, TypeU32(state), ConstantU32(state, 32), shift)),
	    ConstantU32(state, 0));
	return Binary(state, spv::OpBitwiseAnd, TypeU32(state),
	              Binary(state, spv::OpBitwiseOr, TypeU32(state), shifted_low, shifted_high),
	              ConstantU32(state, (1u << bits) - 1u));
}

uint32_t LoadIndirectBuffer(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto& state = ctx.state;
	const auto buffer = PrepareIndirectBuffer(ctx, inst);
	const bool coherent = ctx.Memory(inst).coherent;
	const auto valid_format = Binary(state, spv::OpINotEqual, TypeBool(state), buffer.format,
	                                  ConstantU32(state, 0));
	if (inst.GetOpcode() == IR::ValueOpcode::LoadBufferU8 || inst.GetOpcode() == IR::ValueOpcode::LoadBufferU16) {
		return LoadIndirectSubword(ctx, buffer, inst.GetOpcode() == IR::ValueOpcode::LoadBufferU8 ? 8u : 16u,
		                           valid_format, coherent);
	}
	const auto base = Binary(state, spv::OpBitwiseAnd, TypeScalarU64(state), buffer.address,
	                         ConstantDeviceAddress(state, ~uint64_t {3}));
	std::array<uint32_t, 4> values {};
	for (uint32_t component = 0; component < components; ++component) {
		const auto address = component == 0u ? base : Binary(
		    state, spv::OpIAdd, TypeScalarU64(state), base,
		    ConstantDeviceAddress(state, component * 4u));
		values[component] = EmitValueOrZeroIfCondition(
		    state, AndCondition(state, valid_format,
		                        IndirectBufferInBounds(state, buffer, component * 4u, 4u, false)),
		    [&]() { return LoadBdaDword(ctx, address, coherent); });
	}
	return components == 1u ? values[0] : ConstructU32Composite(state, components, values);
}

// v447: a raw DWORD x1/x2/x3/x4 store through a GPU-selected descriptor
// (MemoryInfo::SupportsIndirectBufferWrite): each DWORD in bounds (the descriptor's own rules, as
// the loads check them) is written through the address table. A page that is not there is asked
// for (GetBdaPointer records the fault) and the store is skipped, as a load reads zero; the
// dispatch recovery then runs the dispatch again with the page present.
void StoreIndirectBuffer(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto& state = ctx.state;
	EmitIfCondition(state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto buffer = PrepareIndirectBuffer(ctx, inst);
		const auto data   = ctx.Arg(inst, inst.NumArgs() - 2);
		const auto valid_format =
		    Binary(state, spv::OpINotEqual, TypeBool(state), buffer.format, ConstantU32(state, 0));
		const auto base = Binary(state, spv::OpBitwiseAnd, TypeScalarU64(state), buffer.address,
		                         ConstantDeviceAddress(state, ~uint64_t {3}));
		for (uint32_t component = 0; component < components; ++component) {
			uint32_t value = data;
			if (components > 1u) {
				value = state.builder.AllocateId();
				state.builder.AddFunction(spv::OpCompositeExtract, TypeU32(state), value, data, component);
			}
			const auto address = component == 0u ? base : Binary(
			    state, spv::OpIAdd, TypeScalarU64(state), base, ConstantDeviceAddress(state, component * 4u));
			EmitIfCondition(
			    state,
			    AndCondition(state, valid_format, IndirectBufferInBounds(state, buffer, component * 4u, 4u, false)),
			    [&]() {
				    const auto bda     = GetBdaPointer(state, address);
				    const auto present = Binary(state, spv::OpINotEqual, TypeBool(state), bda,
				                                ConstantDeviceAddress(state, 0));
				    EmitIfCondition(state, present, [&]() {
					    const auto pointer =
					        Unary(state, spv::OpConvertUToPtr, TypePhysicalU32Pointer(state), bda);
					    state.builder.AddFunction(spv::OpStore, pointer, value, spv::MemoryAccessAlignedMask,
					                              uint32_t {sizeof(uint32_t)});
				    });
			    });
		}
	});
}

// One component of a formatted load through a GPU-selected descriptor: the format and the
// component's destination select (DST_SEL_X/Y/Z/W) come from the descriptor's third word, so
// every format the hardware knows is decoded behind a switch (about 80 cases, each with its own
// loads and bounds check).
static uint32_t IndirectFormattedSwitch(ValueEmitContext& ctx, const IndirectBufferAccess& buffer,
                                        uint32_t selector) {
	auto& state = ctx.state;
	return EmitIndexSwitch(
	    state, buffer.format, static_cast<uint32_t>(Prospero::BufferFormat::k32_32_32_32Float) + 1u,
	    TypeU32(state), [&](uint32_t format) {
		    const auto info = Format::GetFormatInfo(static_cast<Prospero::BufferFormat>(format));
		    if (info.type == Format::ComponentType::Unknown) return ConstantU32(state, 0);
		    const auto constant = Select(
		        state, TypeU32(state),
		        Binary(state, spv::OpIEqual, TypeBool(state), selector, ConstantU32(state, 1)),
		        FormattedConstant(ctx, info, FormattedSourceKind::One), ConstantU32(state, 0));
		    return EmitValueOrDefaultIfCondition(
		        state, Binary(state, spv::OpUGreaterThanEqual, TypeBool(state), selector,
		                      ConstantU32(state, 4)),
		        TypeU32(state), constant, [&]() {
			        const auto in_bounds = IndirectBufferInBounds(state, buffer, 0u, info.byte_size, true);
			        const auto base = Binary(
			            state, spv::OpBitwiseAnd, TypeScalarU64(state), buffer.address,
			            ConstantDeviceAddress(state, ~(uint64_t(std::min(4u, info.byte_size)) - 1u)));
			        const auto load = [&](uint32_t source, uint32_t bits) {
				        const auto offset = Format::GetFormatComponentByteOffset(info, source);
				        const auto address = offset == 0u ? base : Binary(
				            state, spv::OpIAdd, TypeScalarU64(state), base,
				            ConstantDeviceAddress(state, offset));
				        return LoadBda(ctx, address, in_bounds, bits);
			        };
			        const auto emit_component = [&](uint32_t source) {
				        return LoadFormattedComponent(
				            ctx, info, {FormattedSourceKind::Memory, source},
				            [&](uint32_t from) { return load(from, 32u); }, load);
			        };
			        if (info.component_count == 1u) return emit_component(0u);
			        const auto source = Binary(
			            state, spv::OpUMod, TypeU32(state),
			            Binary(state, spv::OpISub, TypeU32(state), selector, ConstantU32(state, 4)),
			            ConstantU32(state, info.component_count));
			        return EmitIndexSwitch(state, source, info.component_count, TypeU32(state),
			                               emit_component);
		        });
	    });
}

// The switch is emitted once, in a function every such load calls: inline, a shader with a few
// dozen of these loads became millions of SPIR-V words (the sewer scent trail's mesh shader
// d1ea70c7117d4d3a: 6.3 MB), which NVIDIA's compiler never finished. KYTY_INDIRECT_FORMAT_INLINE=1
// emits it inline again (diagnostics).
static bool IndirectFormattedInline() {
	static const bool value = [] {
		const char* env = std::getenv("KYTY_INDIRECT_FORMAT_INLINE");
		return env != nullptr && env[0] == '1';
	}();
	return value;
}

static uint32_t IndirectFormattedFunctionType(EmitterState& state) {
	const auto u32  = TypeU32(state);
	const auto b    = TypeBool(state);
	const auto u64  = TypeScalarU64(state);
	// address, format, selector, offset, stride, swizzle, mode, records, index_in_bounds,
	// scalar_in_bounds, raw_records, raw_index_in_bounds
	return state.builder.Type(spv::OpTypeFunction, u32, u64, u32, u32, u32, u32, b, u32, u32, b, b,
	                          u32, b);
}

} // namespace

void DefineIndirectFormattedFunction(ValueEmitContext& ctx) {
	auto& state = ctx.state;
	if (state.indirect_formatted_function == 0) {
		return;
	}
	const auto u32 = TypeU32(state);
	const auto b   = TypeBool(state);
	const auto u64 = TypeScalarU64(state);
	state.builder.AddName(state.indirect_formatted_function, "indirect_formatted_component");
	// DontInline: inlined at every call, the driver compiles the switch dozens of times again.
	state.builder.AddFunction(spv::OpFunction, u32, state.indirect_formatted_function,
	                          spv::FunctionControlDontInlineMask,
	                          IndirectFormattedFunctionType(state));
	const auto param = [&](uint32_t type) {
		const auto id = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpFunctionParameter, type, id);
		return id;
	};
	IndirectBufferAccess buffer {};
	buffer.address             = param(u64);
	buffer.format              = param(u32);
	buffer.selector            = param(u32);
	buffer.offset              = param(u32);
	buffer.stride              = param(u32);
	buffer.swizzle             = param(b);
	buffer.mode                = param(u32);
	buffer.records             = param(u32);
	buffer.index_in_bounds     = param(b);
	buffer.scalar_in_bounds    = param(b);
	buffer.raw_records         = param(u32);
	buffer.raw_index_in_bounds = param(b);
	EmitLabel(state, state.builder.AllocateId());
	const auto value = IndirectFormattedSwitch(ctx, buffer, buffer.selector);
	state.builder.AddFunction(spv::OpReturnValue, value);
	state.builder.AddFunction(spv::OpFunctionEnd);
}

namespace {

uint32_t LoadIndirectFormattedComponent(ValueEmitContext& ctx, const IR::Inst& inst,
                                        const IndirectBufferAccess& buffer, uint32_t component) {
	auto&      state    = ctx.state;
	const auto selector = component == 0u
	                          ? buffer.selector
	                          : EmitBitFieldUExtract(state, ctx.Arg(*inst.Arg(0).ResolveInstruction(), 3),
	                                                 ConstantU32(state, component * 3u),
	                                                 ConstantU32(state, 3u));
	if (IndirectFormattedInline()) {
		return IndirectFormattedSwitch(ctx, buffer, selector);
	}
	if (state.indirect_formatted_function == 0) {
		state.indirect_formatted_function = state.builder.AllocateId();
	}
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpFunctionCall, TypeU32(state), result,
	                          state.indirect_formatted_function, buffer.address, buffer.format,
	                          selector, buffer.offset, buffer.stride, buffer.swizzle, buffer.mode,
	                          buffer.records, buffer.index_in_bounds, buffer.scalar_in_bounds,
	                          buffer.raw_records, buffer.raw_index_in_bounds);
	return result;
}

uint32_t LoadIndirectFormattedX(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto& state = ctx.state;
	return EmitValueOrZeroIfCondition(state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto buffer = PrepareIndirectBuffer(ctx, inst);
		return LoadIndirectFormattedComponent(ctx, inst, buffer, 0u);
	});
}

// BUFFER_LOAD_FORMAT_XY/XYZ/XYZW through a GPU-selected descriptor (the caller checks EXEC).
uint32_t LoadIndirectFormatted(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto&                   state  = ctx.state;
	const auto              buffer = PrepareIndirectBuffer(ctx, inst);
	std::array<uint32_t, 4> values {};
	for (uint32_t component = 0; component < components; component++) {
		values[component] = LoadIndirectFormattedComponent(ctx, inst, buffer, component);
	}
	return ConstructU32Composite(state, components, values);
}

// v432 (IR::DynamicBufferFormat): BUFFER_LOAD_FORMAT_* on a bound buffer whose format and
// destination selects are per-draw data, in the high bits of its stride word
// (IR::BufferFormatData). The format is decoded at run time, as the hardware does: one function
// per shader (and per coherence) switches on the draw's format, loads the format's components
// and returns the four selected ones.
static uint32_t BoundFormattedFunctionType(EmitterState& state) {
	const auto u32 = TypeU32(state);
	// buffer array index, start byte, bound in dwords, stride word
	return state.builder.Type(spv::OpTypeFunction, TypeU32Composite(state, 4), u32, u32, u32, u32);
}

// The raw, zero-extended bits of each component: a switch on the format's memory layout
// (Format::kBufferLayouts: its loads and bounds check); the component type is applied after it
// (BoundFormattedConvert).
static uint32_t BoundFormattedRaw(ValueEmitContext& ctx, const MemoryResourceAccess& resource,
                                  uint32_t start, uint32_t layout) {
	auto&      state = ctx.state;
	const auto u32   = TypeU32(state);
	const auto u32x4 = TypeU32Composite(state, 4);
	return EmitIndexSwitch(state, layout, 16u, u32x4, [&](uint32_t value) {
		const auto info = Format::kBufferLayouts.info[value];
		if (value == 0u || value > Format::kBufferLayouts.count || info.component_count == 0u) {
			return ConstantU32CompositeZero(state, 4);
		}
		// The whole, unaligned format span is checked before the address is aligned
		// (PrepareFormattedMemory), against the bound in dwords.
		const auto end = Binary(state, spv::OpIAdd, u32, start, ConstantU32(state, info.byte_size - 1u));
		const auto in_bounds = AndCondition(
		    state, Binary(state, spv::OpUGreaterThanEqual, TypeBool(state), end, start),
		    EmitMemoryElementInBounds(
		        state, resource,
		        Binary(state, spv::OpShiftRightLogical, u32, end, ConstantU32(state, 2u))));
		const auto base = Binary(state, spv::OpBitwiseAnd, u32, start,
		                         ConstantU32(state, ~(std::min(4u, info.byte_size) - 1u)));
		return EmitValueOrDefaultIfCondition(
		    state, in_bounds, u32x4, ConstantU32CompositeZero(state, 4), [&]() {
			    const auto address = [&](uint32_t component) {
				    const auto offset = Format::GetFormatComponentByteOffset(info, component);
				    return offset == 0u ? base
				                        : Binary(state, spv::OpIAdd, u32, base, ConstantU32(state, offset));
			    };
			    const auto dword = [&](uint32_t byte) {
				    return Binary(state, spv::OpShiftRightLogical, u32, byte, ConstantU32(state, 2u));
			    };
			    std::array<uint32_t, 4> values {};
			    values.fill(ConstantU32(state, 0));
			    uint32_t packed = 0;
			    for (uint32_t component = 0; component < info.component_count && component < 4u; component++) {
				    const auto bits = info.component_bits[component];
				    if (info.packed_bitfield) {
					    if (packed == 0) packed = LoadWordInBounds(ctx, resource, dword(address(0u)));
					    values[component] = EmitBitFieldUExtract(
					        state, packed, ConstantU32(state, info.component_bit_offset[component]),
					        ConstantU32(state, bits));
				    } else if (bits == 32u) {
					    values[component] = LoadWordInBounds(ctx, resource, dword(address(component)));
				    } else {
					    const auto byte   = address(component);
					    values[component] = LoadSubwordInBounds(ctx, resource, byte, dword(byte), bits, false);
				    }
			    }
			    return ConstructU32Composite(state, 4, values);
		    });
	});
}

// The component type applied to the raw components, with each component's width from the draw's
// layout (`widths`: 8 bits per component), as NormalizeFormatComponent does for a known format.
static uint32_t BoundFormattedConvert(ValueEmitContext& ctx, uint32_t raw, uint32_t widths,
                                      uint32_t component_type) {
	auto&      state = ctx.state;
	const auto u32   = TypeU32(state);
	const auto i32   = TypeI32(state);
	const auto f32   = TypeF32(state);
	const auto b     = TypeBool(state);
	const auto u32x4 = TypeU32Composite(state, 4);
	std::array<uint32_t, 4> raws {};
	std::array<uint32_t, 4> bits {};
	for (uint32_t component = 0; component < 4u; component++) {
		raws[component] = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpCompositeExtract, u32, raws[component], raw, component);
		bits[component] = EmitBitFieldUExtract(state, widths, ConstantU32(state, component * 8u),
		                                       ConstantU32(state, 8u));
	}
	const auto to_u32 = [&](uint32_t value) { return EmitBitcastF32ToU32(state, value); };
	const auto signed_value = [&](uint32_t component) {
		const auto value = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpBitFieldSExtract, i32, value,
		                          EmitTBufferBitcastU32ToI32(state, raws[component]), ConstantU32(state, 0u),
		                          bits[component]);
		return value;
	};
	const auto max_of = [&](uint32_t width) {
		// (1 << width) - 1 as a float; widths are 1-31 here (32-bit components are not normalized).
		const auto value = Binary(state, spv::OpISub, u32,
		                          Binary(state, spv::OpShiftLeftLogical, u32, ConstantU32(state, 1u), width),
		                          ConstantU32(state, 1u));
		return Unary(state, spv::OpConvertUToF, f32, value);
	};
	return EmitIndexSwitch(state, component_type, 8u, u32x4, [&](uint32_t value) {
		const auto type = static_cast<Format::ComponentType>(value);
		std::array<uint32_t, 4> out {};
		for (uint32_t component = 0; component < 4u; component++) {
			const auto r = raws[component];
			switch (type) {
				case Format::ComponentType::Sint:
					out[component] = Unary(state, spv::OpBitcast, u32, signed_value(component));
					break;
				case Format::ComponentType::Uscaled:
					out[component] = to_u32(Unary(state, spv::OpConvertUToF, f32, r));
					break;
				case Format::ComponentType::Sscaled:
					out[component] = to_u32(Unary(state, spv::OpConvertSToF, f32, signed_value(component)));
					break;
				case Format::ComponentType::Unorm:
					out[component] = to_u32(Binary(state, spv::OpFDiv, f32,
					                               Unary(state, spv::OpConvertUToF, f32, r),
					                               max_of(bits[component])));
					break;
				case Format::ComponentType::Snorm: {
					const auto normalized = Binary(
					    state, spv::OpFDiv, f32, Unary(state, spv::OpConvertSToF, f32, signed_value(component)),
					    max_of(Binary(state, spv::OpISub, u32, bits[component], ConstantU32(state, 1u))));
					const auto clamped = state.builder.AllocateId();
					state.builder.AddFunction(spv::OpExtInst, f32, clamped, GlslStd450(state), GLSLstd450FMax,
					                          normalized, ConstantF32Value(state, -1.0f));
					out[component] = to_u32(clamped);
					break;
				}
				case Format::ComponentType::Float: {
					const auto is = [&](uint32_t width) {
						return Binary(state, spv::OpIEqual, b, bits[component], ConstantU32(state, width));
					};
					const auto half = to_u32(EmitF16BitsToF32(state, r));
					out[component] = Select(
					    state, u32, is(32u), r,
					    Select(state, u32, is(16u), half,
					           Select(state, u32, is(11u), EmitUFloatToF32Bits(state, r, 11u),
					                  EmitUFloatToF32Bits(state, r, 10u))));
					break;
				}
				default: out[component] = r; break;
			}
		}
		return ConstructU32Composite(state, 4, out);
	});
}

static uint32_t BoundFormattedComponents(ValueEmitContext& ctx, const MemoryResourceAccess& resource,
                                         uint32_t start, uint32_t layout, uint32_t type) {
	auto&      state = ctx.state;
	const auto raw   = BoundFormattedRaw(ctx, resource, start, layout);
	// Each layout's component widths, 8 bits per component.
	const auto widths = EmitIndexSwitch(state, layout, 16u, TypeU32(state), [&](uint32_t value) {
		uint32_t word = 0;
		if (value != 0u && value <= Format::kBufferLayouts.count) {
			const auto& info = Format::kBufferLayouts.info[value];
			for (uint32_t component = 0; component < info.component_count && component < 4u; component++) {
				word |= info.component_bits[component] << (component * 8u);
			}
		}
		return ConstantU32(state, word);
	});
	return BoundFormattedConvert(ctx, raw, widths, type);
}

static void DefineBoundFormattedFunction(ValueEmitContext& ctx, uint32_t coherent) {
	auto&      state    = ctx.state;
	const auto function = state.bound_formatted_function[coherent];
	if (function == 0) {
		return;
	}
	const auto u32   = TypeU32(state);
	const auto b     = TypeBool(state);
	const auto u32x4 = TypeU32Composite(state, 4);
	state.builder.AddName(function, coherent != 0u ? "bound_formatted_coherent" : "bound_formatted");
	state.builder.AddFunction(spv::OpFunction, u32x4, function, spv::FunctionControlDontInlineMask,
	                          BoundFormattedFunctionType(state));
	const auto param = [&]() {
		const auto id = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpFunctionParameter, u32, id);
		return id;
	};
	const auto array_index = param();
	const auto start       = param();
	const auto dwords      = param();
	const auto word        = param();
	EmitLabel(state, state.builder.AllocateId());
	MemoryResourceAccess resource {
	    .kind          = IR::ResourceKind::Buffer,
	    .element_bits  = 32u,
	    .memory_access = coherent != 0u ? spv::MemoryAccessVolatileMask : spv::MemoryAccessMaskNone};
	resource.object_pointer = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpAccessChain, TypeStorageBufferPointer(state, 32u),
	                          resource.object_pointer, state.storage_buffer_variable, array_index);
	resource.length = dwords;
	const auto field = [&](uint32_t value, uint32_t offset, uint32_t bits) {
		return EmitBitFieldUExtract(state, value, ConstantU32(state, offset), ConstantU32(state, bits));
	};
	const auto layout     = field(word, 14u, 4u);
	const auto type       = field(word, 18u, 3u);
	const auto code       = field(word, 21u, 11u);
	const auto components = BoundFormattedComponents(ctx, resource, start, layout, type);
	// No valid format (layout 0, ComponentType::Unknown): zeros where the selects read memory.
	const auto valid = Binary(state, spv::OpINotEqual, b, layout, ConstantU32(state, 0u));
	// The constant 1 of a select: integer for UINT/SINT formats, 1.0f otherwise.
	const auto integer = Binary(
	    state, spv::OpLogicalOr, b,
	    Binary(state, spv::OpIEqual, b, type, ConstantU32(state, static_cast<uint32_t>(Format::ComponentType::Uint))),
	    Binary(state, spv::OpIEqual, b, type, ConstantU32(state, static_cast<uint32_t>(Format::ComponentType::Sint))));
	const auto one = Select(state, u32, integer, ConstantU32(state, 1u), ConstantU32(state, 0x3f800000u));
	// U32 composites are structures: extract the four components, select among them.
	std::array<uint32_t, 4> loaded {};
	for (uint32_t component = 0; component < 4u; component++) {
		loaded[component] = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpCompositeExtract, u32, loaded[component], components, component);
	}
	std::array<uint32_t, 4> values {};
	uint32_t                scale = 1u;
	for (uint32_t component = 0; component < 4u; component++) {
		const auto select = Binary(state, spv::OpUMod, u32,
		                           scale == 1u ? code
		                                       : Binary(state, spv::OpUDiv, u32, code, ConstantU32(state, scale)),
		                           ConstantU32(state, 6u));
		scale *= 6u;
		const auto source = Binary(state, spv::OpBitwiseAnd, u32,
		                           Binary(state, spv::OpISub, u32, select, ConstantU32(state, 2u)),
		                           ConstantU32(state, 3u));
		auto memory = loaded[3];
		for (uint32_t i = 3; i-- > 0;) {
			memory = Select(state, u32, Binary(state, spv::OpIEqual, b, source, ConstantU32(state, i)),
			                loaded[i], memory);
		}
		const auto constant = Select(state, u32, Binary(state, spv::OpIEqual, b, select, ConstantU32(state, 1u)),
		                             one, ConstantU32(state, 0u));
		values[component] = Select(state, u32,
		                           Binary(state, spv::OpUGreaterThanEqual, b, select, ConstantU32(state, 2u)),
		                           Select(state, u32, valid, memory, ConstantU32(state, 0u)), constant);
	}
	state.builder.AddFunction(spv::OpReturnValue, ConstructU32Composite(state, 4, values));
	state.builder.AddFunction(spv::OpFunctionEnd);
}

} // namespace

void DefineBoundFormattedFunctions(ValueEmitContext& ctx) {
	DefineBoundFormattedFunction(ctx, 0u);
	DefineBoundFormattedFunction(ctx, 1u);
}

namespace {

static bool DynamicFormatBuffer(const ValueEmitContext& ctx, const IR::MemoryInfo& mem) {
	return mem.kind == IR::ResourceKind::Buffer && mem.formatted && !mem.typed &&
	       mem.resource < ctx.state.program.info.buffers.size() &&
	       ctx.state.program.info.buffers[mem.resource].dynamic_format;
}

// The first `components` of the four the decode function returns (the caller checks EXEC).
static uint32_t BoundFormattedLoad(ValueEmitContext& ctx, const IR::Inst& inst,
                                   const IR::MemoryInfo& mem, uint32_t components) {
	auto&      state    = ctx.state;
	const auto coherent = mem.coherent ? 1u : 0u;
	if (mem.resource >= state.program.bindings.buffer_stride_count) {
		ExitDescriptorBindingFailure(state, IR::DescriptorBindingKind::Buffers, mem.resource,
		                             "dynamic-format buffer has no stride word");
	}
	if (state.bound_formatted_function[coherent] == 0) {
		state.bound_formatted_function[coherent] = state.builder.AllocateId();
	}
	const auto resource = PrepareMemoryResourceAccess(state, mem);
	const auto start    = ByteAddress(ctx, inst, mem);
	const auto word     = StorageBufferStrideData(state, mem);
	const auto array_index =
	    ResourceForDescriptor(state, IR::DescriptorBindingKind::Buffers, mem.resource);
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpFunctionCall, TypeU32Composite(state, 4), result,
	                          state.bound_formatted_function[coherent],
	                          BufferBindingIndex(state, array_index), start, resource.length, word);
	if (components == 4u) {
		return result;
	}
	std::array<uint32_t, 4> values {};
	for (uint32_t i = 0; i < components; i++) {
		values[i] = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpCompositeExtract, TypeU32(state), values[i], result, i);
	}
	return ConstructU32Composite(state, components, values);
}

uint32_t LoadBuffer(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto& state = ctx.state;
	return EmitValueOrDefaultIfCondition(
	    state, ctx.Arg(inst, inst.NumArgs() - 1), TypeU32Composite(state, components),
	    ConstantU32CompositeZero(state, components), [&]() {
		    const auto mem = ctx.Memory(inst);
		    if (mem.kind == IR::ResourceKind::IndirectBuffer) {
			    return mem.formatted ? LoadIndirectFormatted(ctx, inst, components)
			                         : LoadIndirectBuffer(ctx, inst, components);
		    }
		    if (DynamicFormatBuffer(ctx, mem)) {
			    return BoundFormattedLoad(ctx, inst, mem, components);
		    }
		    const auto resource = PrepareMemoryResourceAccess(state, mem);
		    const auto info     = Format::GetFormatInfo(
		        mem.formatted ? BufferFormat(ctx, mem) : Prospero::BufferFormat::kInvalid);
		    if (info.type != Format::ComponentType::Unknown) {
			    const auto plan = PrepareFormattedMemory(ctx, inst, mem, resource, info);
			    return EmitValueOrDefaultIfCondition(
			        state, plan.in_bounds, TypeU32Composite(state, components),
			        FormattedOutOfBoundsValue(ctx, mem, plan, components), [&]() {
				        std::array<uint32_t, 4> values {};
				        for (uint32_t component = 0; component < components; component++) {
					        values[component] = LoadFormattedInBounds(ctx, mem, plan, component);
				        }
				        return ConstructU32Composite(state, components, values);
			        });
		    }
		    std::array<uint32_t, 4> values {};
		    for (uint32_t component = 0; component < components; component++) {
			    values[component] =
			        LoadWordPrepared(ctx, inst, RebaseRawComponent(mem, component), resource);
		    }
		    return ConstructU32Composite(state, components, values);
	    });
}

void StoreWideBuffer(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto& state = ctx.state;
	EmitIfCondition(state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto mem       = ctx.Memory(inst);
		const auto resource  = PrepareMemoryResourceAccess(state, mem);
		const auto composite = ctx.Arg(inst, inst.NumArgs() - 2);
		const auto info = Format::GetFormatInfo(mem.formatted ? BufferFormat(ctx, mem)
		                                                      : Prospero::BufferFormat::kInvalid);
		if (info.type != Format::ComponentType::Unknown) {
			StoreFormattedPrepared(ctx, inst, mem, resource, info, composite, components);
			return;
		}
		for (uint32_t component = 0; component < components; component++) {
			const auto data = state.builder.AllocateId();
			state.builder.AddFunction(spv::OpCompositeExtract, TypeU32(state), data, composite,
			                          component);
			StoreWordPrepared(ctx, inst, RebaseRawComponent(mem, component), resource, data);
		}
	});
}

uint32_t LoadWideShared(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto& state = ctx.state;
	return EmitValueOrDefaultIfCondition(
	    state, ctx.Arg(inst, inst.NumArgs() - 1), TypeU32Composite(state, components),
	    ConstantU32CompositeZero(state, components), [&]() {
		    const auto              mem      = ctx.Memory(inst);
		    const auto              resource = PrepareMemoryResourceAccess(state, mem);
		    const auto              base     = ByteAddress(ctx, inst, mem);
		    std::array<uint32_t, 4> values {};
		    for (uint32_t component = 0; component < components; component++) {
			    const auto address   = component == 0u
			                               ? base
			                               : Binary(state, spv::OpIAdd, TypeU32(state), base,
			                                        ConstantU32(state, component * 4u));
			    const auto index = Binary(state, spv::OpShiftRightLogical, TypeU32(state),
			                                  address, ConstantU32(state, 2));
			    values[component]    = EmitValueOrZeroIfCondition(
			        state, EmitMemoryElementInBounds(state, resource, index),
			        [&]() { return LoadWordInBounds(ctx, resource, index); });
		    }
		    return ConstructU32Composite(state, components, values);
	    });
}

void StoreWideShared(ValueEmitContext& ctx, const IR::Inst& inst, uint32_t components) {
	auto& state = ctx.state;
	EmitIfCondition(state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
		const auto mem      = ctx.Memory(inst);
		const auto resource = PrepareMemoryResourceAccess(state, mem);
		const auto base     = ByteAddress(ctx, inst, mem);
		for (uint32_t component = 0; component < components; component++) {
			const auto address = component == 0u ? base
			                                     : Binary(state, spv::OpIAdd, TypeU32(state), base,
			                                              ConstantU32(state, component * 4u));
			const auto index = Binary(state, spv::OpShiftRightLogical, TypeU32(state), address,
			                              ConstantU32(state, 2));
			EmitIfCondition(state, EmitMemoryElementInBounds(state, resource, index),
			                [&]() {
				                StoreWordInBounds(ctx, resource, index, ctx.Arg(inst, component + 1u));
			                });
		}
	});
}

} // namespace

uint32_t ConstantDeviceAddress(EmitterState& state, uint64_t value) {
	return state.builder.Constant(spv::OpConstant, TypeScalarU64(state),
	                              static_cast<uint32_t>(value),
	                              static_cast<uint32_t>(value >> 32u));
}

uint32_t DeviceAddressFromWords(EmitterState& state, uint32_t low, uint32_t high) {
	const auto low64  = Unary(state, spv::OpUConvert, TypeScalarU64(state), low);
	const auto high64 = Binary(state, spv::OpShiftLeftLogical, TypeScalarU64(state),
	                           Unary(state, spv::OpUConvert, TypeScalarU64(state), high),
	                           ConstantDeviceAddress(state, 32));
	return Binary(state, spv::OpBitwiseOr, TypeScalarU64(state), low64, high64);
}

uint32_t GetBdaPointer(EmitterState& state, uint32_t address) {
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpFunctionCall, TypeScalarU64(state), result,
	                          state.bda_pointer_function, address);
	return result;
}

void EmitShaderTrap(EmitterState& state, uint32_t pc, uint32_t code) {
	constexpr auto record_word = BufferCachePages::kNumPages / 8 / sizeof(uint32_t);
	const auto     pointer     = FaultElementPointer(state, ConstantU32(state, record_word));
	const auto     old         = state.builder.AllocateId();
	// Only the winning invocation writes the payload. Queue completion, rather
	// than another shader invocation, publishes those writes to the host.
	state.builder.AddFunction(spv::OpAtomicCompareExchange, TypeU32(state), old, pointer,
	                          ConstantU32(state, spv::ScopeDevice), ConstantU32(state, 0),
	                          ConstantU32(state, 0), ConstantU32(state, 1), ConstantU32(state, 0));
	const auto won = Binary(state, spv::OpIEqual, TypeBool(state), old, ConstantU32(state, 0));
	EmitIfCondition(state, won, [&]() {
		const auto store = [&](size_t offset, uint32_t value) {
			state.builder.AddFunction(
			    spv::OpStore,
			    FaultElementPointer(state,
			                        ConstantU32(state, record_word + offset / sizeof(uint32_t))),
			    value);
		};
		store(offsetof(ShaderTrapRecord, shader_hash_low),
		      ConstantU32(state, static_cast<uint32_t>(state.program.shader_hash)));
		store(offsetof(ShaderTrapRecord, shader_hash_high),
		      ConstantU32(state, static_cast<uint32_t>(state.program.shader_hash >> 32)));
		store(offsetof(ShaderTrapRecord, pc), pc);
		store(offsetof(ShaderTrapRecord, code), code);
	});
}

// EmitShaderTrap plus three values in the record's reserved words (KYTY_G6_VERIFY).
void EmitShaderTrapValues(EmitterState& state, uint32_t pc, uint32_t code, uint32_t v0, uint32_t v1,
                          uint32_t v2) {
	constexpr auto record_word = BufferCachePages::kNumPages / 8 / sizeof(uint32_t);
	const auto     pointer     = FaultElementPointer(state, ConstantU32(state, record_word));
	const auto     old         = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpAtomicCompareExchange, TypeU32(state), old, pointer,
	                          ConstantU32(state, spv::ScopeDevice), ConstantU32(state, 0),
	                          ConstantU32(state, 0), ConstantU32(state, 1), ConstantU32(state, 0));
	const auto won = Binary(state, spv::OpIEqual, TypeBool(state), old, ConstantU32(state, 0));
	EmitIfCondition(state, won, [&]() {
		const auto store = [&](size_t offset, uint32_t value) {
			state.builder.AddFunction(
			    spv::OpStore,
			    FaultElementPointer(state,
			                        ConstantU32(state, record_word + offset / sizeof(uint32_t))),
			    value);
		};
		store(offsetof(ShaderTrapRecord, shader_hash_low),
		      ConstantU32(state, static_cast<uint32_t>(state.program.shader_hash)));
		store(offsetof(ShaderTrapRecord, shader_hash_high),
		      ConstantU32(state, static_cast<uint32_t>(state.program.shader_hash >> 32)));
		store(offsetof(ShaderTrapRecord, pc), pc);
		store(offsetof(ShaderTrapRecord, code), code);
		store(offsetof(ShaderTrapRecord, reserved), v0);
		store(offsetof(ShaderTrapRecord, reserved) + 4u, v1);
		store(offsetof(ShaderTrapRecord, reserved) + 8u, v2);
	});
}

void DefineGetBdaPointer(EmitterState& state) {
	// v442: every module of a callable split with the fixed layout has it (the layout always has
	// its two buffers), whether or not another module already uses addresses.
	if (!state.program.info.uses_dma && !state.program.bindings.rt_fixed) {
		return;
	}
	const auto type            = TypeScalarU64(state);
	const auto function_type   = state.builder.Type(spv::OpTypeFunction, type, type);
	state.bda_pointer_function = state.builder.AllocateId();
	const auto address         = state.builder.AllocateId();
	const auto entry_label     = state.builder.AllocateId();
	state.builder.AddName(state.bda_pointer_function, "get_bda_pointer");
	state.builder.AddFunction(spv::OpFunction, type, state.bda_pointer_function,
	                          spv::FunctionControlMaskNone, function_type);
	state.builder.AddFunction(spv::OpFunctionParameter, type, address);
	EmitLabel(state, entry_label);

	const auto extended = Binary(state, spv::OpUGreaterThanEqual, TypeBool(state), address,
	                             ConstantDeviceAddress(state, BufferCachePages::kExtendedMemoryBase));
	const auto packed = Select(state, type, extended,
	                           Binary(state, spv::OpISub, type, address,
	                                  ConstantDeviceAddress(state,
	                                      BufferCachePages::kExtendedMemoryBase - BufferCachePages::kLowerAddressSize)),
	                           address);
	const auto page64        = Binary(state, spv::OpShiftRightLogical, type, packed,
	                                  ConstantDeviceAddress(state, BufferCachePages::kPageBits));
	auto page = Unary(state, spv::OpUConvert, TypeU32(state), page64);
	// v443i, a callable split's modules: an address past the table's pages (a pointer made of
	// whatever a hit shader was handed) reads no entry and is no page fault: it is not there.
	// Without this the index kept its low 32 bits and the read relied on the device's bounds check.
	// v443p, KYTY_BDA_PAGE_BOUND=1 (a test; every shader that reads through the table changes): the
	// same for every shader, not only a split's modules. Without it a shader's page index is the
	// address's page cut to 32 bits: an address that is no guest address (a pointer a shader was
	// handed by another shader's wrong output) indexes up to 32 GiB past the table, and its "not
	// there" bit is written up to 512 MB past the fault buffer, both left to the device's bounds
	// check; if the atomic write is not checked, it sets bits in whatever memory follows, the
	// table included (g443m's entries, 0x50000009b and 0x30000009a, look like such bits).
	static const bool bound_all = [] {
		const char* value = std::getenv("KYTY_BDA_PAGE_BOUND");
		return value != nullptr && value[0] == '1';
	}();
	const bool rt       = state.program.rt_role != IR::RtRole::None;
	const bool bounded  = rt || bound_all;
	uint32_t   in_range = 0;
	if (bounded) {
		// The page table packs the lower and extended memory regions together. Addresses
		// in the gap between them are not guest memory; their unadjusted page number
		// would otherwise alias the first entries of the extended region.
		const auto lower = Binary(state, spv::OpULessThan, TypeBool(state), address,
		                          ConstantDeviceAddress(state, BufferCachePages::kLowerAddressSize));
		const auto valid_region = Binary(state, spv::OpLogicalOr, TypeBool(state), lower, extended);
		in_range = Binary(state, spv::OpLogicalAnd, TypeBool(state), valid_region,
		                  Binary(state, spv::OpULessThan, TypeBool(state), page64,
		                         ConstantDeviceAddress(state, BufferCachePages::kNumPages)));
		page     = Select(state, TypeU32(state), in_range, page, ConstantU32(state, 0));
	}
	const auto entry_pointer = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpAccessChain, TypeStorageBufferElementPointer(state, 64),
	                          entry_pointer, state.bda_pagetable_variable, ConstantU32(state, 0),
	                          page);
	auto base = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpLoad, type, base, entry_pointer);
	// v443o: without KYTY_RT_TRAP_REPORT the trap is here, with no branch of its own: an entry it
	// stops reads as no entry, and takes the "not there" path below like any missing page.
	const bool report = rt && IR::RtAddressTrapReport() &&
	                    state.program.bindings.dispatch_thread_dword != IR::PushData::NoStart;
	if (bounded) {
		auto usable = in_range;
		if (IR::RtAddressTrap() && !report) {
			const auto u32 = TypeU32(state), boolean = TypeBool(state);
			const auto entry_low = Unary(state, spv::OpUConvert, u32, base);
			usable = Binary(state, spv::OpLogicalAnd, boolean, usable,
			                Binary(state, spv::OpUGreaterThanEqual, boolean, entry_low,
			                       ConstantU32(state, IR::RtTrapPageBytes)));
			usable = Binary(state, spv::OpLogicalAnd, boolean, usable,
			                Binary(state, spv::OpIEqual, boolean,
			                       Binary(state, spv::OpBitwiseAnd, u32, entry_low, ConstantU32(state, 3u)),
			                       ConstantU32(state, 0u)));
		}
		base = Select(state, type, usable, base, ConstantDeviceAddress(state, 0));
	}
	const auto missing =
	    Binary(state, spv::OpIEqual, TypeBool(state), base, ConstantDeviceAddress(state, 0));
	const auto fault_label     = state.builder.AllocateId();
	const auto available_label = state.builder.AllocateId();
	const auto merge_label     = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpSelectionMerge, merge_label, spv::SelectionControlMaskNone);
	state.builder.AddFunction(spv::OpBranchConditional, missing, fault_label, available_label);

	EmitLabel(state, fault_label);
	if (bounded) {
		// An invalid address has no guest page to make resident. Do not mark page zero.
		EmitIfCondition(state, in_range, [&]() { RecordBdaFault(state, page); });
	} else {
		RecordBdaFault(state, page);
	}
	const auto fault_exit = state.current_label;
	state.builder.AddFunction(spv::OpBranch, merge_label);

	EmitLabel(state, available_label);
	const auto offset    = Binary(state, spv::OpBitwiseAnd, type, address,
	                              ConstantDeviceAddress(state, BufferCachePages::kPageSize - 1));
	auto available = Binary(state, spv::OpIAdd, type, base, offset);
	if (report) {
		// v443j, the address trap (IR/RtCallable.h): every device loss of the callable splits was a
		// read at N * 4 GiB plus less than a page, where nothing the host knows of ever was. A
		// translation that lands there is not read (it is a page that is not there), and the
		// binding table's counters keep the last one for the host to print.
		// v443l: judged by the entry, not by entry + offset (an entry of 0x9a with an offset near the
		// page's end passed), and an entry that is no dword address is never a buffer's. The page is
		// also asked for, as one that is not there is: the host then registers a buffer for it and
		// writes the entry, if the address is guest memory.
		const auto u32 = TypeU32(state), boolean = TypeBool(state);
		const auto low = Unary(state, spv::OpUConvert, u32, available);
		const auto entry_low = Unary(state, spv::OpUConvert, u32, base);
		const auto trapped =
		    Binary(state, spv::OpLogicalOr, boolean,
		           Binary(state, spv::OpULessThan, boolean, entry_low, ConstantU32(state, IR::RtTrapPageBytes)),
		           Binary(state, spv::OpINotEqual, boolean,
		                  Binary(state, spv::OpBitwiseAnd, u32, entry_low, ConstantU32(state, 3u)),
		                  ConstantU32(state, 0u)));
		EmitIfCondition(state, trapped, [&]() {
			RecordBdaFault(state, page);
			const auto dword = state.program.bindings.dispatch_thread_dword;
			const auto table = Binary(state, spv::OpBitwiseOr, type,
			                          Unary(state, spv::OpUConvert, type, EmitShaderDataDwordLoad(state, dword + 3u)),
			                          Binary(state, spv::OpShiftLeftLogical, type,
			                                 Unary(state, spv::OpUConvert, type, EmitShaderDataDwordLoad(state, dword + 4u)),
			                                 ConstantDeviceAddress(state, 32)));
			// The table's own address is the host's (a buffer of its own); one that is no address is
			// left alone.
			const auto known = Binary(state, spv::OpUGreaterThanEqual, boolean, Unary(state, spv::OpUConvert, u32, table),
			                          ConstantU32(state, IR::RtTrapPageBytes));
			EmitIfCondition(state, known, [&]() {
				const auto atomic = [&](spv::Op op, uint32_t word_offset, uint32_t value) {
					const auto at = Binary(state, spv::OpIAdd, type, table,
					                       ConstantDeviceAddress(state, IR::RtTargetSlots * IR::RtTargetWords * 4u + word_offset));
					const auto pointer = Unary(state, spv::OpConvertUToPtr, TypePhysicalU32Pointer(state), at);
					const auto result  = state.builder.AllocateId();
					state.builder.AddFunction(op, u32, result, pointer, ConstantU32(state, spv::ScopeDevice),
					                          ConstantU32(state, 0u), value);
				};
				const auto high_of = [&](uint32_t value) {
					return Unary(state, spv::OpUConvert, u32,
					             Binary(state, spv::OpShiftRightLogical, type, value, ConstantDeviceAddress(state, 32)));
				};
				atomic(spv::OpAtomicExchange, 80u, low);
				atomic(spv::OpAtomicExchange, 84u, high_of(available));
				atomic(spv::OpAtomicExchange, 88u, Unary(state, spv::OpUConvert, u32, address));
				atomic(spv::OpAtomicExchange, 92u, high_of(address));
				atomic(spv::OpAtomicExchange, 96u,
				       ConstantU32(state, state.program.rt_role == IR::RtRole::Callable
				                              ? state.program.rt_code_hash
				                              : static_cast<uint32_t>(state.program.shader_hash)));
				atomic(spv::OpAtomicExchange, 100u, ConstantU32(state, 0u)); // site: the address table
				atomic(spv::OpAtomicIAdd, 76u, ConstantU32(state, 1u));
			});
		});
		available = Select(state, type, trapped, ConstantDeviceAddress(state, 0), available);
	}
	const auto available_exit = state.current_label;
	state.builder.AddFunction(spv::OpBranch, merge_label);

	EmitLabel(state, merge_label);
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpPhi, type, result, ConstantDeviceAddress(state, 0),
	                          fault_exit, available, available_exit);
	state.builder.AddFunction(spv::OpReturnValue, result);
	state.builder.AddFunction(spv::OpFunctionEnd);
}

uint32_t EmitAtomic32(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto& mem = ctx.Memory(inst);
	if (mem.kind == IR::ResourceKind::IndirectBuffer && mem.SupportsIndirectBufferWrite(inst.GetOpcode())) {
		// v447: through a GPU-selected descriptor, on the DWORD the address table gives (as
		// StoreIndirectBuffer); out of bounds or not present, nothing changes and it returns 0.
		auto& state = ctx.state;
		return EmitValueOrZeroIfCondition(state, ctx.Arg(inst, inst.NumArgs() - 1), [&]() {
			const auto buffer = PrepareIndirectBuffer(ctx, inst);
			const auto valid  = AndCondition(
			    state, Binary(state, spv::OpINotEqual, TypeBool(state), buffer.format, ConstantU32(state, 0)),
			    IndirectBufferInBounds(state, buffer, 0u, 4u, false));
			return EmitValueOrZeroIfCondition(state, valid, [&]() {
				const auto aligned = Binary(state, spv::OpBitwiseAnd, TypeScalarU64(state), buffer.address,
				                            ConstantDeviceAddress(state, ~uint64_t {3}));
				const auto bda     = GetBdaPointer(state, aligned);
				const auto present = Binary(state, spv::OpINotEqual, TypeBool(state), bda,
				                            ConstantDeviceAddress(state, 0));
				return EmitValueOrZeroIfCondition(state, present, [&]() {
					const auto pointer = Unary(state, spv::OpConvertUToPtr, TypePhysicalU32Pointer(state), bda);
					const auto old     = EmitAtomicOperation(ctx, inst, pointer, spv::ScopeDevice);
					EmitAtomicMemoryBarrier(state, IR::ResourceKind::Buffer);
					return old;
				});
			});
		});
	}
	return EmitAtomicAccess(ctx, inst, mem, [&](uint32_t pointer) {
		const auto scope =
		    mem.kind == IR::ResourceKind::Lds ? LdsMemoryScope(ctx.state) : spv::ScopeDevice;
		const auto old = EmitAtomicOperation(ctx, inst, pointer, scope);
		EmitAtomicMemoryBarrierIfOrdered(ctx.state, inst, mem.kind);
		return old;
	});
}

uint32_t EmitBufferAtomic64(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto& mem   = ctx.Memory(inst);
	auto&       state = ctx.state;
	return EmitValueOrDefaultIfCondition(
	    state, ctx.Arg(inst, inst.NumArgs() - 1), TypeU64(state), ConstantU64(state, 0), [&]() {
		    const auto resource = PrepareStorageBufferResourceAccess(
		        state, mem, state.storage_buffer_u64_variable, TypeStorageBufferPointer(state, 64), 64);
		    const auto byte_address = ByteAddress(ctx, inst, mem);
		    const auto index = Binary(state, spv::OpShiftRightLogical, TypeU32(state), byte_address,
		                              ConstantU32(state, 3u));
		    return EmitValueOrDefaultIfCondition(
		        state, EmitMemoryElementInBounds(state, resource, index), TypeU64(state),
		        ConstantU64(state, 0), [&]() {
			        const auto pointer = EmitStorageBufferElementPointer(
			            state, resource, index, TypeStorageBufferElementPointer(state, 64));
			        const auto old = EmitAtomicOperation(ctx, inst, pointer, spv::ScopeDevice);
			        EmitAtomicMemoryBarrierIfOrdered(state, inst, mem.kind);
			        return old;
		        });
	    });
}

void EmitSharedAtomic64(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto& state = ctx.state;
	const auto& mem = ctx.Memory(inst);
	EnsureLdsStorage(state);
	EmitIfCondition(state, ctx.Arg(inst, 2), [&]() {
		const auto address = Binary(state, spv::OpBitwiseAnd, TypeU32(state),
		                            ByteAddress(ctx, inst, mem), ConstantU32(state, 0xfff8u));
		const auto index = Binary(state, spv::OpShiftRightLogical, TypeU32(state), address,
		                          ConstantU32(state, 3u));
		const auto in_bounds = Binary(state, spv::OpULessThan, TypeBool(state), index,
		                              ConstantU32(state, LdsDwordCount(state) / 2u));
		EmitIfCondition(state, in_bounds, [&]() {
			auto native_index = index;
			auto semantics = spv::MemorySemanticsWorkgroupMemoryMask;
			if (state.lds_storage_class == spv::StorageClassStorageBuffer) {
				native_index = EmitAddU32(state, index, EmitBinaryU32(
				    state, spv::OpShiftRightLogical, state.lds_base_dwords, ConstantU32(state, 1)));
				semantics = spv::MemorySemanticsUniformMemoryMask;
			}
			const auto pointer = state.builder.AllocateId();
			state.builder.AddFunction(spv::OpAccessChain,
			                          TypePointer(state, state.lds_storage_class, TypeScalarU64(state)),
			                          pointer, state.lds_u64_variable, ConstantU32(state, 0), native_index);
			const auto value = Unary(state, spv::OpBitcast, TypeScalarU64(state), ctx.Arg(inst, 1));
			state.builder.AddFunction(
			    SpirvAtomicOpcode(inst.GetOpcode()), TypeScalarU64(state), state.builder.AllocateId(),
			    pointer, ConstantU32(state, LdsMemoryScope(state)),
			    ConstantU32(state, spv::MemorySemanticsAcquireReleaseMask | semantics), value);
		});
	});
}

uint32_t EmitBufferFloatAtomic(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto& mem       = ctx.Memory(inst);
	const bool  max_value = inst.GetOpcode() == IR::ValueOpcode::BufferAtomicFMax32;
	return EmitAtomicUpdate(ctx, inst, mem,
	                        [max_value](EmitterState& state, uint32_t old, uint32_t value) {
		                        return EmitFloatAtomicReplacement(state, old, value, max_value);
	                        });
}

void EmitSharedFloatAtomic(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto& mem       = ctx.Memory(inst);
	const bool  max_value = inst.GetOpcode() == IR::ValueOpcode::SharedAtomicFMax32;
	EmitAtomicUpdate(ctx, inst, mem,
	                 [max_value](EmitterState& state, uint32_t old, uint32_t value) {
		                 return EmitDsFloatAtomicReplacement(state, old, value, max_value);
	                 });
}

uint32_t EmitAppendConsume(ValueEmitContext& ctx, const IR::Inst& inst) {
	const bool append = inst.GetOpcode() == IR::ValueOpcode::DataAppend;
	auto&      state  = ctx.state;
	if (ctx.half == 1) {
		return ctx.other_half->Def(IR::Value(const_cast<IR::Inst*>(&inst)));
	}
	const auto mem           = ctx.Memory(inst);
	const auto offset        = mem.offset & 0xfffcu;
	auto       address       = ConstantU32(state, offset);
	uint32_t   region_bounds = 0;
	if (mem.kind == IR::ResourceKind::Gds) {
		const auto m0 = ctx.Arg(inst, 0);
		const auto base =
		    Binary(state, spv::OpShiftRightLogical, TypeU32(state), m0, ConstantU32(state, 16));
		const auto size =
		    Binary(state, spv::OpBitwiseAnd, TypeU32(state), m0, ConstantU32(state, 0xffffu));
		address = Binary(state, spv::OpIAdd, TypeU32(state), base, address);
		// The entire M0 region must fit the PS5's 48 KiB GDS partition.
		region_bounds = AndCondition(
		    state, Binary(state, spv::OpULessThan, TypeBool(state),
		                  ConstantU32(state, offset + 3u), size),
		    Binary(state, spv::OpULessThanEqual, TypeBool(state),
		           Binary(state, spv::OpIAdd, TypeU32(state), base, size),
		           ConstantU32(state, 0xc000u)));
	}
	const auto index =
	    Binary(state, spv::OpShiftRightLogical, TypeU32(state), address, ConstantU32(state, 2));
	const auto access = PrepareMemoryResourceAccess(state, mem);
	const auto exec   = ctx.Arg(inst, 1);
	const auto ballot = ctx.Ballot(inst.Arg(1));
	const auto low    = state.builder.AllocateId();
	const auto high   = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpCompositeExtract, TypeU32(state), low, ballot, 0);
	state.builder.AddFunction(spv::OpCompositeExtract, TypeU32(state), high, ballot, 1);
	const auto count = Binary(state, spv::OpIAdd, TypeU32(state),
	                          Unary(state, spv::OpBitCount, TypeU32(state), low),
	                          Unary(state, spv::OpBitCount, TypeU32(state), high));
	const auto first = ctx.FirstLane(ballot);
	const auto source_lane =
	    state.lane_count == 2
	        ? Binary(state, spv::OpBitwiseAnd, TypeU32(state), first, ConstantU32(state, 31))
	        : first;
	const auto is_first       = Binary(state, spv::OpIEqual, TypeBool(state),
	                                   EmitSubgroupLocalInvocationId(state), source_lane);
	auto bounds = EmitMemoryElementInBounds(state, access, index);
	if (mem.kind == IR::ResourceKind::Gds) {
		bounds = AndCondition(state, bounds, region_bounds);
	}
	const auto condition = AndCondition(
	    state, is_first,
	    AndCondition(state,
	                 state.lane_count == 2 ? Binary(state, spv::OpINotEqual, TypeBool(state), count,
	                                                ConstantU32(state, 0))
	                                       : exec,
	                 bounds));
	const auto atomic = EmitValueOrZeroIfCondition(state, condition, [&]() {
		const auto value = state.builder.AllocateId();
		state.builder.AddFunction(append ? spv::OpAtomicIAdd : spv::OpAtomicISub, TypeU32(state),
		                          value, EmitMemoryElementPointer(state, access, index),
		                          ConstantU32(state, mem.kind == IR::ResourceKind::Gds
		                                                 ? spv::ScopeDevice
		                                                 : LdsMemoryScope(state)),
		                          ConstantU32(state, spv::MemorySemanticsMaskNone), count);
		return value;
	});
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpGroupNonUniformShuffle, TypeU32(state), result,
	                          ConstantU32(state, spv::ScopeSubgroup), atomic, source_lane);
	return result;
}

uint32_t EmitReadConst(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto& state = ctx.state;
	if (state.flattened_srt_variable == 0) {
		ctx.Fail(inst, "requires the flattened SRT descriptor");
	}
	const auto pointer = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpAccessChain, TypeStorageBufferElementPointer(state), pointer,
	                          state.flattened_srt_variable, ConstantU32(state, 0),
	                          ctx.Arg(inst, 1));
	return EmitNative<spv::OpLoad, IR::Type::U32>(state, pointer);
}

// A planning-only read emits no load. If a phi web with no other consumer still references it,
// the read gets an undefined value, so that the phis have one to name. (Other references, such
// as planning references, emit nothing and need none.)
static void DefinePlanningOnlyRead(ValueEmitContext& ctx, const IR::Inst& inst) {
	if (std::ranges::none_of(inst.Uses(), [](const IR::Use& use) {
		    return use.user->GetOpcode() == IR::ValueOpcode::Phi;
	    })) {
		return;
	}
	const auto undefined = ctx.state.builder.AllocateId();
	ctx.state.builder.AddFunction(spv::OpUndef, TypeId(ctx.state, inst.GetType()), undefined);
	ctx.Define(inst, undefined);
}

// The host-binding scalar load (S_BUFFER_LOAD through a bound buffer resource).
static uint32_t HostReadConstBuffer(ValueEmitContext& ctx, const IR::Inst& inst, IR::MemoryInfo mem) {
	auto& state        = ctx.state;
	mem.kind           = IR::ResourceKind::ScalarBuffer;
	auto index = Binary(state, spv::OpShiftRightLogical, TypeU32(state), ctx.Arg(inst, 1),
	                    ConstantU32(state, 2));
	if (mem.offset >= 4u) {
		index = Binary(state, spv::OpIAdd, TypeU32(state), index, ConstantU32(state, mem.offset >> 2u));
	}
	const auto access    = PrepareMemoryResourceAccess(state, mem);
	// Scalar buffer addressing aligns the base and each offset independently.
	const auto element = Binary(
	    state, spv::OpIAdd, TypeU32(state), index,
	    Binary(state, spv::OpShiftRightLogical, TypeU32(state), access.byte_offset, ConstantU32(state, 2)));
	const auto load_scalar = [&](uint32_t element_index) {
		const auto pointer = EmitMemoryElementPointer(state, access, element_index);
		if (access.memory_access == spv::MemoryAccessMaskNone) {
			return EmitNative<spv::OpLoad, IR::Type::U32>(state, pointer);
		}
		const auto value = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpLoad, TypeU32(state), value, pointer,
		                          spv::MemoryAccessVolatileMask);
		if (GetCoherentLoadAcquire()) {
			EmitAtomicMemoryBarrier(state, IR::ResourceKind::Buffer);
		}
		return value;
	};
	if (access.device_bounded) {
		return load_scalar(DeviceBoundedIndex(state, access, element));
	}
	const auto condition = EmitMemoryElementInBounds(state, access, element);
	return EmitValueOrZeroIfCondition(state, condition, [&]() { return load_scalar(element); });
}

void EmitReadConstBuffer(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto mem = ctx.Memory(inst);
	if (mem.planning_only) {
		DefinePlanningOnlyRead(ctx, inst);
		return;
	}
	if (mem.kind == IR::ResourceKind::IndirectBuffer) {
		const auto table = LoadIndirectScalarBuffer(ctx, inst);
		if (IR::G6Verify() && mem.table_resource != UINT32_MAX) {
			// KYTY_G6_VERIFY: the same load through the host binding; trap on the first difference.
			auto& state = ctx.state;
			auto  bound = mem;
			bound.resource = mem.table_resource;
			const auto host   = HostReadConstBuffer(ctx, inst, bound);
			const auto differ = Binary(state, spv::OpINotEqual, TypeBool(state), table, host);
			const auto& handle = *inst.Arg(0).ResolveInstruction();
			EmitIfCondition(state, differ, [&]() {
				EmitShaderTrapValues(state, ConstantU32(state, inst.Flags<IR::MemoryFlags>().pc),
				                     Binary(state, spv::OpIAdd, TypeU32(state), ctx.Arg(inst, 1),
				                            ConstantU32(state, mem.offset)),
				                     table, host, ctx.Arg(handle, 0));
			});
		}
		ctx.Define(inst, table);
		return;
	}
	ctx.Define(inst, HostReadConstBuffer(ctx, inst, mem));
}

void EmitLoadMemory(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto  op  = inst.GetOpcode();
	const auto& mem = ctx.Memory(inst);
	if (op == IR::ValueOpcode::LoadAddressU32 && mem.planning_only) {
		DefinePlanningOnlyRead(ctx, inst);
		return;
	}
	const auto buffer_components = IR::BufferComponentCount(op);
	const auto shared_components = IR::SharedComponentCount(op);
	const auto address_info      = IR::AddressOpcodeInfoOf(op);
	uint32_t   value;
	if (mem.kind == IR::ResourceKind::FlatLocal)
		value = LoadLocalFlat(ctx, inst);
	else if (buffer_components > 1u ||
	         (buffer_components == 1u && mem.kind == IR::ResourceKind::IndirectBuffer && !mem.formatted))
		value = LoadBuffer(ctx, inst, buffer_components);
	else if (shared_components > 1u)
		value = LoadWideShared(ctx, inst, shared_components);
	else if (mem.kind == IR::ResourceKind::ScalarAddress)
		value = LoadBdaDword(ctx, GuestAddress(ctx, inst, mem));
	else if (address_info.access == IR::AddressAccess::Read &&
	         mem.kind != IR::ResourceKind::Scratch)
		value = LoadBda(ctx, GuestAddress(ctx, inst, mem), ctx.Arg(inst, inst.NumArgs() - 1),
		                address_info.data_bits);
	else if (op == IR::ValueOpcode::LoadBufferU32 && mem.formatted && DynamicFormatBuffer(ctx, mem))
		value = EmitValueOrZeroIfCondition(ctx.state, ctx.Arg(inst, inst.NumArgs() - 1),
		                                   [&]() { return BoundFormattedLoad(ctx, inst, mem, 1u); });
	else if (op == IR::ValueOpcode::LoadBufferU32 && mem.formatted)
		value = mem.kind == IR::ResourceKind::IndirectBuffer ? LoadIndirectFormattedX(ctx, inst)
		                                                     : FormattedLoad(ctx, inst, mem);
	else if (inst.GetType() == IR::Type::U8)
		value = LoadSubword(ctx, inst, mem, 8, false);
	else if (inst.GetType() == IR::Type::U16)
		value = LoadSubword(ctx, inst, mem, 16, false);
	else
		value = LoadWord(ctx, inst, mem);
	ctx.Define(inst, value);
}

void EmitStoreMemory(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto  op                = inst.GetOpcode();
	const auto& mem               = ctx.Memory(inst);
	const auto  buffer_components = IR::BufferComponentCount(op);
	const auto  shared_components = IR::SharedComponentCount(op);
	const auto  type              = inst.Arg(inst.NumArgs() - 2).GetType();
	if (mem.kind == IR::ResourceKind::IndirectBuffer && mem.SupportsIndirectBufferWrite(op))
		StoreIndirectBuffer(ctx, inst, std::max(buffer_components, 1u));
	else if (mem.kind == IR::ResourceKind::FlatLocal)
		StoreLocalFlat(ctx, inst);
	else if (buffer_components > 1u)
		StoreWideBuffer(ctx, inst, buffer_components);
	else if (shared_components > 1u)
		StoreWideShared(ctx, inst, shared_components);
	else if (op == IR::ValueOpcode::StoreBufferU32 && mem.formatted)
		FormattedStore(ctx, inst, mem);
	else if (type == IR::Type::U8)
		StoreSubword(ctx, inst, mem, 8);
	else if (type == IR::Type::U16)
		StoreSubword(ctx, inst, mem, 16);
	else
		StoreWord(ctx, inst, mem);
}

uint32_t EmitSharedIncDec(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto replacement =
	    inst.GetOpcode() == IR::ValueOpcode::SharedAtomicInc32 ? AtomicIncrement : AtomicDecrement;
	return EmitAtomicUpdate(ctx, inst, ctx.Memory(inst), replacement);
}

void EmitSharedAtomicMaskedOr32(ValueEmitContext& ctx, const IR::Inst& inst) {
	const auto keep = Unary(ctx.state, spv::OpNot, TypeU32(ctx.state), ctx.Arg(inst, 1));
	EmitAtomicUpdate(ctx, inst, ctx.Memory(inst),
	                 [keep](EmitterState& state, uint32_t old, uint32_t value) {
		                 return Binary(state, spv::OpBitwiseOr, TypeU32(state),
		                               Binary(state, spv::OpBitwiseAnd, TypeU32(state), old, keep), value);
	                 });
}

uint32_t EmitSwizzleU32(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto& state = ctx.state;
	state.builder.AddFunction(spv::OpStore, ctx.scratch_u32_variable, ctx.Arg(inst, 0));
	const auto source = EmitNative<spv::OpLoad, IR::Type::U32>(state, ctx.scratch_u32_variable);
	const auto target = EmitDsSwizzleTargetLane(state, EmitSubgroupLocalInvocationId(state),
	                                            inst.Arg(1).IsImmediate() ? inst.Arg(1).U32() : 0);
	return EmitDsMaskedLaneRead(state, source, target, ctx.Arg(inst, 2));
}

uint32_t EmitPermuteU32(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto&      state   = ctx.state;
	auto       lane    = EmitSubgroupLocalInvocationId(state);
	if (state.lane_count == 2) {
		lane = Binary(state, spv::OpBitwiseAnd, TypeU32(state), lane, ConstantU32(state, 31));
	}
	const auto address = ctx.Arg(inst, 1);
	const auto word    = Binary(state, spv::OpShiftRightLogical, TypeU32(state), lane,
	                            ConstantU32(state, 5));
	const auto ballot_word = [&](uint32_t predicate) {
		const auto ballot = state.builder.AllocateId();
		const auto result = state.builder.AllocateId();
		state.builder.AddFunction(spv::OpGroupNonUniformBallot, TypeU32Vector(state, 4), ballot,
		                          ConstantU32(state, spv::ScopeSubgroup), predicate);
		state.builder.AddFunction(spv::OpVectorExtractDynamic, TypeU32(state), result, ballot, word);
		return result;
	};
	// RDNA2 permutes independently within each 32-lane half. Intersect the source
	// address bit ballots to find this destination's enabled writers without LDS.
	auto writers = ballot_word(ctx.Arg(inst, 2));
	for (uint32_t bit = 0; bit < 5; ++bit) {
		const auto address_bit = Binary(state, spv::OpBitwiseAnd, TypeU32(state), address,
		                                ConstantU32(state, 1u << (bit + 2)));
		const auto mask = ballot_word(Binary(state, spv::OpINotEqual, TypeBool(state),
		                                      address_bit, ConstantU32(state, 0)));
		const auto lane_bit = Binary(state, spv::OpBitwiseAnd, TypeU32(state), lane,
		                             ConstantU32(state, 1u << bit));
		const auto selected = Select(
		    state, TypeU32(state),
		    Binary(state, spv::OpINotEqual, TypeBool(state), lane_bit, ConstantU32(state, 0)),
		    mask, Unary(state, spv::OpNot, TypeU32(state), mask));
		writers = Binary(state, spv::OpBitwiseAnd, TypeU32(state), writers, selected);
	}
	const auto active = Binary(state, spv::OpINotEqual, TypeBool(state), writers,
	                           ConstantU32(state, 0));
	const auto base = Binary(state, spv::OpBitwiseAnd, TypeU32(state), lane,
	                         ConstantU32(state, ~31u));
	const auto source = Select(state, TypeU32(state), active,
	                           Binary(state, spv::OpBitwiseOr, TypeU32(state), base,
	                                  EmitFindUMsb32(state, writers)), lane);
	const auto result = state.builder.AllocateId();
	state.builder.AddFunction(spv::OpGroupNonUniformShuffle, TypeU32(state), result,
	                          ConstantU32(state, spv::ScopeSubgroup), ctx.Arg(inst, 0), source);
	return Select(state, TypeU32(state), active, result, ConstantU32(state, 0));
}

uint32_t EmitBpermuteU32(ValueEmitContext& ctx, const IR::Inst& inst) {
	auto&      state  = ctx.state;
	const auto source = ctx.Arg(inst, 0);
	const auto index  = Binary(state, spv::OpBitwiseAnd, TypeU32(state),
	                           Binary(state, spv::OpShiftRightLogical, TypeU32(state),
	                                  ctx.Arg(inst, 1), ConstantU32(state, 2)),
	                           ConstantU32(state, 31));
	const auto base   = Binary(state, spv::OpBitwiseAnd, TypeU32(state),
	                           EmitSubgroupLocalInvocationId(state), ConstantU32(state, ~31u));
	const auto target = Binary(state, spv::OpBitwiseOr, TypeU32(state), base, index);
	return EmitDsMaskedLaneRead(state, source, target, ctx.Arg(inst, 2));
}

} // namespace Libs::Graphics::ShaderRecompiler::Spirv::Emitter
