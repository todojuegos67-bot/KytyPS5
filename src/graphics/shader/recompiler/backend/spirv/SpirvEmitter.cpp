#include "graphics/shader/recompiler/backend/spirv/SpirvEmitter.h"

#include "common/assert.h"
#include "graphics/shader/recompiler/backend/spirv/spirvEmitterInternal.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "graphics/shader/recompiler/ir/passes/ReadLaneElimination.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <bit>
#include <optional>
#include <vector>

namespace Libs::Graphics::ShaderRecompiler::Spirv {

namespace {

[[noreturn]] void Fail(const IR::Program& program, const char* reason) {
	EXIT("SPIR-V validation failed: hash=0x%016" PRIx64 " stage=%u reason=%s\n",
	     program.shader_hash, static_cast<unsigned>(program.stage), reason);
	std::abort();
}

void ValidateNativeProgram(const IR::Program& program, bool lds_storage) {
	using Kind                                             = IR::DescriptorBindingKind;
	constexpr auto                               KindCount = static_cast<size_t>(Kind::Count);
	std::array<std::vector<uint32_t>, KindCount> expected;
	std::array<bool, KindCount>                  present {};
	const auto                                   Dense = [](size_t size) {
		std::vector<uint32_t> values(size);
		for (uint32_t i = 0; i < values.size(); i++) {
			values[i] = i;
		}
		return values;
	};
	auto Expect = [&](Kind kind, std::vector<uint32_t> resources = {}) {
		const auto index = static_cast<size_t>(kind);
		present[index]   = true;
		expected[index]  = std::move(resources);
	};
	for (uint32_t i = 0; i < program.info.images.size(); i++) {
		const auto kind = IR::DescriptorBindingForImage(program.info.images[i]);
		if (!kind.has_value()) {
			Fail(program, "native shader plan has an invalid image class");
		}
		present[static_cast<size_t>(*kind)] = true;
		const auto dynamic = program.info.images[i].mip_mode == IR::ImageMipMode::Dynamic;
		const auto count   = dynamic ? program.info.images[i].mip_count : 1u;
		if (count == 0u || (!dynamic && program.info.images[i].mip_count != 1u)) {
			Fail(program, "native shader plan has an invalid image mip descriptor count");
		}
		expected[static_cast<size_t>(*kind)].insert(expected[static_cast<size_t>(*kind)].end(),
		                                            count, i);
		if (program.info.images[i].dynamic_class) {
			// v429: also in the uint group (BindingLayout).
			auto as_uint          = program.info.images[i];
			as_uint.numeric_class = Prospero::TextureNumericClass::Uint;
			const auto uint_kind  = IR::DescriptorBindingForImage(as_uint);
			if (!uint_kind.has_value()) {
				Fail(program, "native shader plan has a dynamic-class image without a uint group");
			}
			present[static_cast<size_t>(*uint_kind)] = true;
			expected[static_cast<size_t>(*uint_kind)].push_back(i);
		}
		if (program.info.images[i].dynamic_3d) {
			// v433: also in the 2D group of its class (BindingLayout).
			auto as_2d      = program.info.images[i];
			as_2d.dimension = Decoder::ImageDimension::Dim2D;
			const auto kind_2d = IR::DescriptorBindingForImage(as_2d);
			if (!kind_2d.has_value()) {
				Fail(program, "native shader plan has a dynamic-3D image without a 2D group");
			}
			present[static_cast<size_t>(*kind_2d)] = true;
			expected[static_cast<size_t>(*kind_2d)].push_back(i);
		}
	}
	if (!program.info.samplers.empty()) {
		Expect(Kind::Samplers, Dense(program.info.samplers.size()));
	}
	auto& buffers = expected[static_cast<size_t>(Kind::Buffers)];
	const auto shared = IR::CollectMemoryResources(program, buffers);
	present[static_cast<size_t>(Kind::Buffers)] = !buffers.empty();
	if (shared.gds) {
		Expect(Kind::Gds);
	}
	if (shared.lds && lds_storage) {
		Expect(Kind::SharedMemory);
	}
	if (program.info.uses_dma) {
		Expect(Kind::BdaPagetable);
		Expect(Kind::FaultBuffer);
	}
	if (IR::UsesFlattenedSrt(program) || program.bindings.srt_verify) {
		Expect(Kind::FlattenedSrt);
	}
	if (program.bindings.ShaderDataDwords() != 0 && !program.bindings.UsesPushData()) {
		Expect(Kind::ShaderData);
	}

	std::array<bool, KindCount> seen {};
	for (const auto& binding: program.bindings.descriptors) {
		const auto kind = static_cast<size_t>(binding.kind);
		if (kind >= KindCount || seen[kind] || !present[kind] ||
		    binding.resources != expected[kind]) {
			Fail(program, "native descriptor groups do not match shader topology");
		}
		seen[kind] = true;
	}
	for (size_t i = 0; i < KindCount; i++) {
		if (present[i] != seen[i]) {
			Fail(program, "native shader plan is missing a required descriptor group");
		}
	}
	const auto has_shader_data_storage = present[static_cast<size_t>(Kind::ShaderData)];
	const auto shader_data_dwords = program.bindings.ShaderDataDwords();
	const auto user_data_dwords = program.bindings.UserDataDwords();
	const bool has_dispatch_threads = program.bindings.dispatch_thread_dword != IR::PushData::NoStart;
	if ((program.bindings.UsesPushData() &&
	     !IR::PushData::CanFit(program.bindings.push_data_start_dword, shader_data_dwords)) ||
	    (has_dispatch_threads && (program.stage != ShaderType::Compute ||
	                              program.bindings.dispatch_thread_dword != user_data_dwords)) ||
	    program.bindings.memory_offset_dword !=
	        user_data_dwords + (has_dispatch_threads ? (program.rt_role != IR::RtRole::None ? IR::RtShaderDataDwords : 3u) : 0u) ||
	    program.bindings.memory_offset_count != buffers.size() ||
	    has_shader_data_storage != (shader_data_dwords != 0 && !program.bindings.UsesPushData()) ||
	    !std::is_sorted(program.bindings.user_data_registers.begin(),
	                    program.bindings.user_data_registers.end()) ||
	    std::adjacent_find(program.bindings.user_data_registers.begin(),
	                       program.bindings.user_data_registers.end()) !=
	        program.bindings.user_data_registers.end()) {
		Fail(program, "native shader-data layout is inconsistent");
	}

	const auto planning_only_handle = [&](const IR::Inst& handle) {
		return !handle.Uses().empty() &&
		       std::ranges::all_of(handle.Uses(), [&](const IR::Use& use) {
			       const auto op = use.user->GetOpcode();
			       if (op != IR::ValueOpcode::LoadAddressU32 &&
			           op != IR::ValueOpcode::ReadConstBuffer) {
				       return false;
			       }
			       const auto index = use.user->Flags<IR::MemoryFlags>().index;
			       return index < program.memory_info.size() &&
			              program.memory_info[index].planning_only;
		       });
	};
	const auto indirect_buffer_handle = [&](const IR::Inst& handle) {
		return program.info.uses_dma && handle.NumArgs() == 4u && !handle.Uses().empty() &&
		       std::ranges::all_of(handle.Uses(), [&](const IR::Use& use) {
			       const auto access = IR::BufferAccessOf(use.user->GetOpcode());
			       if (access == IR::BufferAccess::None) {
				       return false;
			       }
			       const auto index = use.user->Flags<IR::MemoryFlags>().index;
			       // v447: a store or atomic only as MemoryInfo::SupportsIndirectBufferWrite allows.
			       return index < program.memory_info.size() &&
			              program.memory_info[index].kind == IR::ResourceKind::IndirectBuffer &&
			              (access == IR::BufferAccess::Read ||
			               program.memory_info[index].SupportsIndirectBufferWrite(use.user->GetOpcode()));
		       });
	};
	const auto local_flat_handle = [&](const IR::Inst& handle) {
		return !handle.Uses().empty() &&
		       std::ranges::all_of(handle.Uses(), [&](const IR::Use& use) {
			       if (IR::AddressOpcodeInfoOf(use.user->GetOpcode()).access == IR::AddressAccess::None)
				       return false;
			       const auto index = use.user->Flags<IR::MemoryFlags>().index;
			       return index < program.memory_info.size() &&
			              program.memory_info[index].kind == IR::ResourceKind::FlatLocal;
		       });
	};
	for (const auto* block: program.blocks) {
		for (const auto& inst: *block) {
			const auto dense = inst.Flags<uint32_t>();
			switch (inst.GetOpcode()) {
				case IR::ValueOpcode::GetBufferResource:
					if (planning_only_handle(inst) || indirect_buffer_handle(inst)) {
						break;
					}
					if (dense >= program.info.buffers.size()) {
						Fail(program, "typed buffer handle has an invalid dense resource");
					}
					break;
				case IR::ValueOpcode::GetAddressResource:
					if (planning_only_handle(inst)) {
						break;
					}
					if (inst.NumArgs() != 2 || (!program.info.uses_dma && !local_flat_handle(inst))) {
						Fail(program, "typed address handle has invalid DMA metadata");
					}
					break;
				case IR::ValueOpcode::GetScratchResource:
					if (inst.NumArgs() != 0 || program.scratch_dwords == 0) {
						Fail(program, "typed scratch handle has invalid shader metadata");
					}
					break;
				case IR::ValueOpcode::GetImageResource:
					if (dense >= program.info.images.size()) {
						Fail(program, "typed image handle has an invalid dense resource");
					}
					break;
				case IR::ValueOpcode::GetSamplerResource:
					if (dense >= program.info.samplers.size()) {
						Fail(program, "typed sampler handle has an invalid dense resource");
					}
					break;
				case IR::ValueOpcode::ReadConst: {
					const auto slot = inst.Arg(1).Resolve();
					if (!slot.IsImmediate() || slot.GetType() != IR::Type::U32 ||
					    slot.U32() >= program.srt_reads.size()) {
						Fail(program, "flattened SRT read has an invalid dense slot");
					}
					break;
				}
				default: break;
			}
		}
	}
}

// An upper bound of a U32 value built from constants, the lane id and simple integer arithmetic,
// or nothing. Phi cycles (a loop-carried address) are unbounded.
std::optional<uint64_t> UpperBoundU32(IR::Value value, uint32_t wave_size,
                                      std::vector<const IR::Inst*>& visiting) {
	value = value.Resolve();
	if (value.IsImmediate()) {
		return value.GetType() == IR::Type::U32 ? std::optional<uint64_t>(value.U32())
		                                        : std::nullopt;
	}
	const auto* inst = value.TryInstruction();
	if (inst == nullptr || visiting.size() > 64u || std::ranges::find(visiting, inst) != visiting.end()) {
		return std::nullopt;
	}
	visiting.push_back(inst);
	const auto arg = [&](size_t index) { return UpperBoundU32(inst->Arg(index), wave_size, visiting); };
	const auto immediate = [&](size_t index) -> std::optional<uint32_t> {
		const auto operand = inst->Arg(index).Resolve();
		return operand.IsImmediate() && operand.GetType() == IR::Type::U32
		           ? std::optional<uint32_t>(operand.U32())
		           : std::nullopt;
	};
	std::optional<uint64_t> result;
	switch (inst->GetOpcode()) {
		case IR::ValueOpcode::LaneId: result = wave_size - 1u; break;
		case IR::ValueOpcode::IAdd32:
			if (const auto a = arg(0), b = arg(1); a && b) {
				result = *a + *b;
			}
			break;
		case IR::ValueOpcode::IMul32:
			if (const auto a = arg(0), b = arg(1); a && b) {
				result = *a * *b;
			}
			break;
		case IR::ValueOpcode::ShiftLeftLogical32:
		case IR::ValueOpcode::ShiftRightLogical32: {
			const auto a = arg(0);
			const auto b = immediate(1);
			if (a && b && *b < 32u) {
				result = inst->GetOpcode() == IR::ValueOpcode::ShiftLeftLogical32 ? *a << *b : *a >> *b;
			}
			break;
		}
		case IR::ValueOpcode::BitwiseAnd32: {
			const auto a = arg(0), b = arg(1);
			if (a || b) {
				result = std::min(a.value_or(UINT32_MAX), b.value_or(UINT32_MAX));
			}
			break;
		}
		case IR::ValueOpcode::BitwiseOr32:
		case IR::ValueOpcode::BitwiseXor32:
			if (const auto a = arg(0), b = arg(1); a && b) {
				result = std::bit_ceil(std::max(*a, *b) + 1u) - 1u;
			}
			break;
		case IR::ValueOpcode::SelectU32:
			if (const auto a = arg(1), b = arg(2); a && b) {
				result = std::max(*a, *b);
			}
			break;
		case IR::ValueOpcode::Phi: {
			uint64_t bound = 0;
			bool     known = inst->NumArgs() != 0;
			for (size_t index = 0; known && index < inst->NumArgs(); index++) {
				const auto incoming = arg(index);
				known               = incoming.has_value();
				bound               = known ? std::max(bound, *incoming) : bound;
			}
			if (known) {
				result = bound;
			}
			break;
		}
		default: break;
	}
	visiting.pop_back();
	return result && *result <= UINT32_MAX ? result : std::nullopt;
}

} // namespace

Emitter::SpirvRequirements Emitter::AnalyzeProgramRequirements(const IR::Program& program) {
	SpirvRequirements requirements {};
	// A non-compute stage keeps LDS in a function-scope array of its own, which NVIDIA places in
	// local memory: at the 8192-dword default that is 32 KB per invocation, several GB across the
	// GPU. Size it from the addresses the shader can form instead.
	uint64_t function_lds_bytes     = 0;
	bool     function_lds_unbounded = false;
	for (const auto* block: program.blocks) {
		for (const auto& inst: *block) {
			requirements.float64 |= inst.GetType() == IR::Type::F64;
			if (IR::BufferAccessOf(inst.GetOpcode()) == IR::BufferAccess::Atomic &&
			    inst.GetType() == IR::Type::U64) {
				requirements.buffer_int64_atomics = true;
			}
			const auto address_access = IR::AddressOpcodeInfoOf(inst.GetOpcode()).access;
			if (address_access != IR::AddressAccess::None) {
				const auto memory_index = inst.Flags<IR::MemoryFlags>().index;
				if (memory_index >= program.memory_info.size()) {
					Fail(program, "address operation has invalid memory metadata");
				}
				const auto kind = program.memory_info[memory_index].kind;
				if (kind == IR::ResourceKind::Scratch || kind == IR::ResourceKind::FlatLocal) {
					if (program.scratch_dwords == 0) {
						Fail(program, "scratch operation has no per-thread storage");
					}
					requirements.function_scratch = true;
					if (kind == IR::ResourceKind::FlatLocal && program.stage != ShaderType::Compute &&
					    program.stage != ShaderType::Mesh) {
						requirements.function_lds = true;
					}
				} else if (address_access == IR::AddressAccess::Write) {
					Fail(program, "writable FLAT/GLOBAL addresses require GPU ownership tracking");
				}
			}
			if (IR::BufferAccessOf(inst.GetOpcode()) != IR::BufferAccess::None) {
				const auto memory_index = inst.Flags<IR::MemoryFlags>().index;
				if (memory_index >= program.memory_info.size()) {
					Fail(program, "buffer operation has invalid memory metadata");
				}
				const auto& memory = program.memory_info[memory_index];
				if (memory.kind == IR::ResourceKind::IndirectBuffer &&
				    inst.GetOpcode() != IR::ValueOpcode::ReadConstBuffer) {
					requirements.subgroup_local_invocation_id = true;
					// A coherent table read polls memory the host-bound stores publish: those
					// bindings stay Coherent, as when the load itself was a host binding.
					requirements.coherent_buffers |= memory.coherent;
				}
				if (memory.kind == IR::ResourceKind::Buffer) {
					requirements.coherent_buffers |= memory.coherent;
					if (memory.resource >= program.info.buffers.size()) {
						Fail(program, "buffer operation has invalid resource metadata");
					}
					auto bits = StorageBufferElementBits(program, memory);
					// Las cargas crudas de 8/16 bits se leen por el DWORD (LoadSubword, NVVM): sin
					// alias de 8/16 bits si solo hay lecturas. KYTY_SUBWORD_LOAD_NATIVE=1: como antes.
					static const bool subword_load_dword = [] {
						const char* env = std::getenv("KYTY_SUBWORD_LOAD_NATIVE");
						return env == nullptr || env[0] != '1';
					}();
					if (subword_load_dword && !memory.formatted && bits < 32u &&
					    IR::BufferAccessOf(inst.GetOpcode()) == IR::BufferAccess::Read) {
						bits = 32u;
					}
					requirements.buffer_u8 |= bits == 8u;
					requirements.buffer_u16 |= bits == 16u;
					if ((program.info.buffers[memory.resource].packed_stride & (1u << 20u)) != 0u) {
						if (program.stage != ShaderType::Compute) {
							Fail(program, "buffer ADD_TID is only valid for compute shaders");
						}
						requirements.subgroup_local_invocation_id = true;
					}
				}
			}
			const auto shared_access = IR::SharedAccessOf(inst.GetOpcode());
			if (shared_access != IR::SharedAccess::None) {
				const auto index = inst.Flags<IR::MemoryFlags>().index;
				if (index >= program.memory_info.size()) {
					Fail(program, "shared operation has invalid memory metadata");
				}
				const auto kind = program.memory_info[index].kind;
				if (kind != IR::ResourceKind::Lds && kind != IR::ResourceKind::Gds) {
					Fail(program, "shared operation has invalid resource kind");
				}
				if (shared_access == IR::SharedAccess::Atomic &&
				    IR::SharedComponentCount(inst.GetOpcode()) == 2u) {
					if (kind != IR::ResourceKind::Lds || program.stage != ShaderType::Compute) {
						Fail(program, "64-bit shared atomics require compute LDS");
					}
					requirements.shared_int64_atomics = true;
				}
				if (program.stage != ShaderType::Compute && program.stage != ShaderType::Mesh &&
				    kind == IR::ResourceKind::Lds) {
					requirements.function_lds = true;
					std::vector<const IR::Inst*> visiting;
					const auto address = UpperBoundU32(inst.Arg(0), program.wave_size, visiting);
					if (address.has_value()) {
						const auto& memory = program.memory_info[index];
						function_lds_bytes = std::max(
						    function_lds_bytes, *address + std::max(memory.offset, memory.secondary_offset) +
						                            4u * IR::SharedComponentCount(inst.GetOpcode()));
					} else {
						function_lds_unbounded = true;
					}
				}
				if (shared_access == IR::SharedAccess::Append ||
				    shared_access == IR::SharedAccess::Consume) {
					requirements.subgroup_ballot              = true;
					requirements.subgroup_shuffle             = true;
					requirements.subgroup_local_invocation_id = true;
				}
			}
			switch (inst.GetOpcode()) {
				case IR::ValueOpcode::StoreCompletion: requirements.subgroup_barrier = true; break;
				case IR::ValueOpcode::BvhIntersect: requirements.bvh = true; break;
				case IR::ValueOpcode::Ballot: requirements.subgroup_ballot = true; break;
				case IR::ValueOpcode::ReadClockRealtime64: requirements.shader_clock = true; break;
				case IR::ValueOpcode::DppMoveU32:
				case IR::ValueOpcode::ReadFirstLane:
				case IR::ValueOpcode::ReadLane: {
					requirements.subgroup_ballot  = true;
					requirements.subgroup_shuffle = true;
					if (inst.GetOpcode() == IR::ValueOpcode::DppMoveU32) {
						requirements.subgroup_local_invocation_id = true;
					}
					if (inst.GetOpcode() == IR::ValueOpcode::ReadLane &&
					    IR::MatchLaneReduction(inst, program.wave_size)) {
						requirements.subgroup_arithmetic          = true;
						requirements.subgroup_local_invocation_id = true;
					}
					break;
				}
				case IR::ValueOpcode::DppUpdateU32:
				case IR::ValueOpcode::WriteLane: {
					requirements.subgroup_ballot              = true;
					requirements.subgroup_local_invocation_id = true;
					break;
				}
				case IR::ValueOpcode::Permlane16U32: {
					requirements.subgroup_ballot              = true;
					requirements.subgroup_shuffle             = true;
					requirements.subgroup_local_invocation_id = true;
					break;
				}
				case IR::ValueOpcode::SwizzleU32:
				case IR::ValueOpcode::PermuteU32:
				case IR::ValueOpcode::BpermuteU32: {
					requirements.subgroup_ballot              = true;
					requirements.subgroup_shuffle             = true;
					requirements.subgroup_local_invocation_id = true;
					break;
				}
				case IR::ValueOpcode::LaneId:
					requirements.subgroup_local_invocation_id |=
					    program.stage != ShaderType::TessellationControl;
					break;
				case IR::ValueOpcode::ImageQueryLod: requirements.compute_derivatives = true; break;
				case IR::ValueOpcode::ImageGatherRaw:
					requirements.image_gather_extended = true;
					break;
				case IR::ValueOpcode::SetAttribute: {
					const auto index = inst.Flags<IR::ExportFlags>().index;
					if (index >= program.export_info.size()) {
						Fail(program, "attribute export has invalid metadata");
					}
					if (program.stage == ShaderType::Pixel &&
					    program.export_info[index].vm) {
						requirements.pixel_valid_mask = true;
					}
					break;
				}
				default: break;
			}
		}
	}
	if (requirements.function_lds && !function_lds_unbounded &&
	    function_lds_bytes < 8192u * sizeof(uint32_t)) {
		requirements.function_lds_dwords =
		    static_cast<uint32_t>((function_lds_bytes + sizeof(uint32_t) - 1u) / sizeof(uint32_t));
	}
	return requirements;
}

namespace {
// The scope of the barriers that keep one guest wave's LDS accesses in order (EmitBlock). The
// guest's lanes run in lockstep and its LDS accesses complete in program order; host invocations
// need a barrier. It can be issued wherever the guest wave's control flow is uniform across the
// barrier's scope, which holds everywhere at block level (divergence is emulated with EXEC):
// - a single-wave workgroup gets the workgroup scope (on NVIDIA a subgroup-scope barrier did not
//   make one lane's LDS writes visible to the others, as AnyPS5 found);
// - otherwise the host subgroup scope, when one host subgroup holds exactly one guest wave;
// - otherwise none (a barrier that other waves of the scope may not reach could hang).
// Compute shaders that write LDS only. KYTY_WAVE_LDS_ORDER=0 turns it off.
uint32_t WaveLdsScope(const IR::Program& program, const ShaderWorkgroupInputInfo* workgroup,
                      uint32_t lane_count) {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_WAVE_LDS_ORDER");
		return value == nullptr || value[0] != '0';
	}();
	if (!enabled || program.stage != ShaderType::Compute || workgroup == nullptr) {
		return 0;
	}
	bool writes = false;
	for (const auto* block: program.blocks) {
		for (const auto& inst: *block) {
			const auto access = IR::SharedAccessOf(inst.GetOpcode());
			writes |= access != IR::SharedAccess::None && access != IR::SharedAccess::Read;
		}
	}
	if (!writes) {
		return 0;
	}
	const auto threads = std::max(workgroup->threads_num[0], 1u) *
	                     std::max(workgroup->threads_num[1], 1u) *
	                     std::max(workgroup->threads_num[2], 1u);
	if (program.rt_role != IR::RtRole::None) {
		return spv::ScopeSubgroup; // no workgroup in the ray-tracing stages (one wave shares its LDS region)
	}
	if (threads <= program.wave_size) {
		return spv::ScopeWorkgroup;
	}
	if (lane_count == 2u || (program.wave_size == workgroup->host_subgroup_size &&
	                         workgroup->host_subgroup_size <= 32u)) {
		return spv::ScopeSubgroup;
	}
	return 0;
}

std::atomic_bool     g_image_min_lod {false};
std::atomic_bool     g_pixel_interlock {false};
std::atomic<float>   g_max_sampler_lod_bias {0.0f};
std::atomic_uint32_t g_device_clock_shift {3};
std::atomic_bool     g_coherent_load_acquire {false};
std::atomic_bool     g_denorm_ftz32 {false};
std::atomic_bool     g_robust_buffer_access {false};
} // namespace

void SetRobustBufferAccess(bool supported) {
	g_robust_buffer_access.store(supported, std::memory_order_relaxed);
}

bool GetRobustBufferAccess() {
	static const bool allowed = [] {
		const char* value = std::getenv("KYTY_ROBUST_BUFFER_BOUNDS");
		return value == nullptr || value[0] != '0';
	}();
	return allowed && g_robust_buffer_access.load(std::memory_order_relaxed);
}

void SetCoherentLoadAcquire(bool enabled) {
	g_coherent_load_acquire.store(enabled, std::memory_order_relaxed);
}

std::atomic<bool> g_rt_maximal_reconvergence {false};

void SetRtMaximalReconvergence(bool supported) {
	g_rt_maximal_reconvergence.store(supported, std::memory_order_relaxed);
}

bool GetRtMaximalReconvergence() {
	return g_rt_maximal_reconvergence.load(std::memory_order_relaxed);
}

void SetDenormFlushToZero32(bool supported) {
	g_denorm_ftz32.store(supported, std::memory_order_relaxed);
}

bool GetDenormFlushToZero32() {
	static const bool allowed = [] {
		const char* value = std::getenv("KYTY_DENORM_FTZ_MODE");
		return value == nullptr || value[0] != '0';
	}();
	return allowed && g_denorm_ftz32.load(std::memory_order_relaxed);
}

bool GetCoherentLoadAcquire() {
	static const int forced = [] {
		const char* value = std::getenv("KYTY_COHERENT_LOAD_ACQUIRE");
		return value == nullptr ? -1 : (std::strcmp(value, "0") != 0 ? 1 : 0);
	}();
	return forced >= 0 ? forced == 1 : g_coherent_load_acquire.load(std::memory_order_relaxed);
}

void SetDeviceClockShift(uint32_t shift) {
	g_device_clock_shift.store(shift, std::memory_order_relaxed);
}

uint32_t GetDeviceClockShift() {
	return g_device_clock_shift.load(std::memory_order_relaxed);
}

void SetHostImageFeatures(const HostImageFeatures& features) {
	g_image_min_lod.store(features.min_lod, std::memory_order_relaxed);
	g_pixel_interlock.store(features.pixel_interlock, std::memory_order_relaxed);
	g_max_sampler_lod_bias.store(features.max_sampler_lod_bias, std::memory_order_relaxed);
}

HostImageFeatures GetHostImageFeatures() {
	return {.min_lod         = g_image_min_lod.load(std::memory_order_relaxed),
	        .pixel_interlock = g_pixel_interlock.load(std::memory_order_relaxed),
	        .max_sampler_lod_bias = g_max_sampler_lod_bias.load(std::memory_order_relaxed)};
}

bool UsesPixelInterlock(const IR::Program& program) {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_POPS_INTERLOCK");
		return value == nullptr || value[0] != '0';
	}();
	return enabled && program.uses_pops && program.stage == ShaderType::Pixel &&
	       g_pixel_interlock.load(std::memory_order_relaxed);
}

std::vector<uint32_t> EmitProgram(const IR::Program& program, ShaderStageInputInfo input_info,
                                  std::vector<uint32_t>* rt_record) {
	using namespace Emitter;

	if (program.stage != ShaderType::Compute && program.stage != ShaderType::Vertex &&
	    program.stage != ShaderType::Pixel && program.stage != ShaderType::Mesh &&
	    program.stage != ShaderType::Local && program.stage != ShaderType::TessellationControl &&
	    program.stage != ShaderType::TessellationEvaluation) {
		Fail(program, "binary SPIR-V emitter received an unsupported shader stage");
	}
	if (!program.srt_plan_complete || !program.resource_tracking_complete ||
	    !program.shader_info_complete || !program.binding_layout_complete) {
		Fail(program, "SPIR-V emitter requires a fully planned native shader program");
	}
	ValidateNativeProgram(program, program.stage == ShaderType::Compute &&
	                                   input_info.compute != nullptr && input_info.compute->lds_storage);
	if (IR::IrValidationEnabled()) {
		IR::ValidateProgram(program, true);
	}
	EmitterState state(program, input_info);
	const auto* workgroup = ShaderWorkgroupInput(program.stage, input_info);
	state.lane_count =
	    workgroup != nullptr && program.wave_size == 64u && workgroup->host_subgroup_size == 32u
	        ? 2u
	        : 1u;
	if (program.stage == ShaderType::Mesh) {
		state.mesh_passes = std::max(input_info.vertex->mesh.passes, 1u);
	}
	state.wave_lds_scope = WaveLdsScope(program, workgroup, state.lane_count);
	DefineModule(state);
	EmitProgram(state);
	DefineUsedRtDescriptors(state);
	DefineRtRecord(state);
	if (rt_record != nullptr) {
		*rt_record = std::move(state.rt_record_words);
	}
	const auto model = state.program.rt_role == IR::RtRole::Raygen   ? spv::ExecutionModelRayGenerationKHR
	                   : state.program.rt_role == IR::RtRole::Callable ? spv::ExecutionModelCallableKHR
	                                                                   : ExecutionModelForStage(state.program.stage);
	state.builder.AddEntryPoint(model, state.main_func, "main", state.interface_variables);

	return state.builder.Build();
}

} // namespace Libs::Graphics::ShaderRecompiler::Spirv
