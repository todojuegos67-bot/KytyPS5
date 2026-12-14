#pragma once

#include "graphics/shader/recompiler/ir/RtCallable.h"
#include "graphics/shader/recompiler/frontend/translate/Translate.h"
#include "graphics/shader/recompiler/ir/IREmitter.h"

#include <array>
#include <vector>

namespace Libs::Graphics::ShaderRecompiler::Frontend {

struct ProbePc {
	uint64_t hash = 0;
	uint32_t pc   = 0;
	// Up to three registers, shown as red, green and blue (one register: grey). v<n> raw bits;
	// u<n> (VGPR) and s<n> (SGPR, vcc = s106) as unsigned integers scaled by 1/8.
	uint32_t vgprs[3] = {0, 0, 0};
	char     kinds[3] = {'v', 'v', 'v'};
	uint32_t count    = 0;
};
// KYTY_PROBE_PC (Translate.cpp).
const ProbePc& ProbePcSetting();
constexpr uint32_t ProbeVgpr = 253; // 253..255
// Diagnostics: KYTY_EXPORT_PATCH_UV=<hash>@<pc>:v<x>,v<z>,v<u>,v<v>:<export target> (hex hash,
// pc and target; u<n> in place of v<n> converts an unsigned integer). After <pc>, v250 = v<x> + 0.5*v<u> and v251 = v<z> + 0.5*v<v> (floats); the
// export to <target> then writes them as components 0 and 2. With a patch corner in x/z and
// gl_TessCoord in u/v, a pixel probe of that attribute names the patch and (u, v) that drew it.
struct ExportPatchUv {
	uint64_t hash   = 0;
	uint32_t pc     = 0;
	uint32_t regs[4] = {0, 0, 0, 0};
	bool     as_uint[4] = {false, false, false, false}; // u<n>: the register holds an integer
	uint32_t target = 0;
	bool     valid  = false;
};
const ExportPatchUv& ExportPatchUvSetting();
constexpr uint32_t PatchUvVgpr = 250; // 250..251

class Translator {
public:
	Translator(IR::Program& program, IR::Block* block, uint32_t vector_limit,
	           bool flush_f32_inputs)
	    : program(program), ir(block), current_vector_limit(vector_limit),
	      flush_f32_inputs(flush_f32_inputs) {}

	void TranslateInstruction(const Decoder::Instruction& inst);
	void TranslateEmbeddedFetch(const Decoder::Instruction& inst, uint32_t attribute,
	                            uint32_t component_count, const ShaderBufferResource& resource);
	void AddBranchCondition(const CFG::Graph& graph, const CFG::BasicBlock& source, IR::BlockInfo& info);
	// Diagnostics (KYTY_FORCE_PC): overwrites the first destination dwords of an instruction
	// with constants after it is translated.
	void ForceDestination(const Decoder::Instruction& inst, const std::vector<uint32_t>& values);
	void ForceVectorRegisters(uint32_t first, const std::vector<uint32_t>& values);
	// v440 callable split (IR/RtCallable.h): the guest call as a callable call (ray-generation
	// side), the register state from and to the payload (callee entry and exit).
	void EmitCallableCall(const IR::RtCallInfo& rt);
	void LoadPayloadRegisters(const IR::RtCallInfo& rt, IR::U1 call_exec = IR::U1(IR::Value(true)));
	void StorePayloadRegisters(const IR::RtCallInfo& rt);
	// Diagnostics (KYTY_SCALE_PC): multiplies an instruction's F32 destination by a factor.
	void ScaleDestination(const Decoder::Instruction& inst, uint32_t factor_bits);
	// Diagnostics (KYTY_PROBE_PC): copies the probed registers to v253..v255.
	void ProbeCopy(const ProbePc& probe);
	void PatchUvCopy(const ExportPatchUv& setting);

private:
	const Decoder::Operand& SourceAt(const Decoder::Instruction& inst, uint32_t index);
	Decoder::Operand DestinationOperand(const Decoder::Instruction& inst);
	Decoder::Operand OffsetOperand(const Decoder::Operand& operand, uint32_t offset);
	Decoder::Operand ScalarDestinationOperand(const Decoder::Operand& operand, uint32_t offset);
	Decoder::Operand PlainOperand(const Decoder::Operand& operand);
	std::array<IR::U32, 2> BallotMask(IR::U1 value);
	IR::U32                ReadRawU32(const Decoder::Operand& operand);
	IR::U32                ReadScalarCode(uint32_t code);
	IR::U32                ApplyBitSourceModifiers(const Decoder::Operand& operand, IR::U32 value);
	IR::Value              ReadOperand(const Decoder::Operand& operand, IR::Type type);
	IR::U1                 ThreadBit(const std::array<IR::U32, 2>& mask);
	void                   WriteRawU32(const Decoder::Operand& operand, IR::U32 value);
	IR::F32                ApplyF32ResultModifiers(const Decoder::Operand& operand, IR::F32 value);
	void                   WriteOperand(const Decoder::Operand& operand, IR::Value value);
	IR::U32                PackHalf2x16(IR::F32 low, IR::F32 high);
	void                   Write16Bits(const Decoder::Operand& operand, IR::U32 value);
	void                   WriteF16(const Decoder::Operand& operand, IR::F32 value);
	IR::U32                ReadU32(const Decoder::Operand& operand);
	std::array<IR::U32, 2> ReadU32Pair(const Decoder::Operand& operand);
	IR::U64                ReadU64(const Decoder::Operand& operand);
	IR::F32 ReadF16LaneAsF32(const Decoder::Operand& operand, bool high_lane, bool packed = false);
	IR::F32 ReadF16AsF32(const Decoder::Operand& operand);
	IR::F32 ReadMixF32(const Decoder::Operand& operand);
	IR::U32 ReadU16LaneRaw(const Decoder::Operand& operand, bool high_lane);
	IR::U32 ReadU16LaneAsU32(const Decoder::Operand& operand, bool high_lane, bool sign_extend);
	IR::U32 ReadU16AsU32(const Decoder::Operand& operand, bool sign_extend);
	IR::U32 Read16LaneBits(const Decoder::Operand& operand, bool high_lane);
	std::array<IR::U32, 2> ExtractU64(IR::U64 value);
	void    WriteU32Pair(const Decoder::Operand& operand, const std::array<IR::U32, 2>& value);
	IR::U32 ConditionBit(const Decoder::Operand& operand);
	IR::U1  ReadMask(const Decoder::Operand& operand);
	IR::U1  ReadMaskValid(const Decoder::Operand& operand);
	std::array<IR::U32, 2> WriteMask(const Decoder::Operand& operand, IR::U1 value,
	                                 bool write_64 = false);
	void    WriteCompareResult(const Decoder::Operand& operand, IR::U1 value);

	IR::MemoryFlags AddMemoryInfo(const IR::MemoryInfo& memory, uint32_t pc);
	IR::ExportFlags AddExportInfo(const Decoder::Instruction& inst);
	struct AddressOperands {
		IR::Value resource;
		IR::Value low;
		IR::Value high;
	};
	struct BufferAddress {
		IR::U32 index;
		IR::U32 offset;
		IR::U32 soffset;
	};
	AddressOperands ReadAddressOperands(const Decoder::Instruction& inst, uint32_t first_source);
	IR::U32         GetResourceDword(uint32_t index, uint32_t dword);
	IR::Value       GetBufferResource(const IR::MemoryInfo& memory);
	IR::Value       GetAddressResource(IR::Value low, IR::Value high);
	IR::Value       GetScalarAddressResource(uint32_t base);
	IR::Value       GetImageResource(const IR::MemoryInfo& memory);
	IR::Value       GetSamplerResource(const IR::MemoryInfo& memory);
	IR::Value     MakeImageAddress(const Decoder::Instruction& inst, const Decoder::Operand& base);
	IR::Value     ConstructU32x4(const Decoder::Operand& base, uint32_t count);
	void          WriteImageComponents(const Decoder::Operand& dst, IR::Value value,
	                                   const IR::MemoryInfo& memory, uint32_t component_limit);
	BufferAddress ReadBufferAddress(const Decoder::Instruction& inst, uint32_t source_offset);
	IR::U32       WidenSubdword(IR::Value value, uint32_t bits, bool sign);
	IR::Value     NarrowSubdword(IR::U32 value, uint32_t bits);
	void          S_LOAD(const Decoder::Instruction& inst, bool raw);
	void          BUFFER_LOAD(const Decoder::Instruction& inst);
	void          BUFFER_STORE(const Decoder::Instruction& inst);
	void          BUFFER_ATOMIC(const Decoder::Instruction& inst, IR::ValueOpcode opcode);
	void          IMAGE_ATOMIC(const Decoder::Instruction& inst, IR::ValueOpcode opcode32,
	                           IR::ValueOpcode opcode64 = IR::ValueOpcode::Count);
	void DS_ATOMIC(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool returns_value);
	void DS_ADD_U64(const Decoder::Instruction& inst);
	void FLAT_LOAD(const Decoder::Instruction& inst);
	void IMAGE_BVH_INTERSECT_RAY(const Decoder::Instruction& inst);
	void FLAT_APERTURE(const Decoder::Instruction& inst, bool store);
	void FLAT_STORE(const Decoder::Instruction& inst);
	void IMAGE_GET_RESINFO(const Decoder::Instruction& inst);
	void IMAGE_GET_LOD(const Decoder::Instruction& inst);
	void IMAGE_LOAD(const Decoder::Instruction& inst);
	void IMAGE_STORE(const Decoder::Instruction& inst);
	void IMAGE_SAMPLE(const Decoder::Instruction& inst);
	void IMAGE_GATHER(const Decoder::Instruction& inst);
	IR::Value LoadSharedU32(uint32_t width, IR::U32 address, const IR::MemoryInfo& memory,
	                        uint32_t pc);
	IR::Value ExtractSharedU32(IR::Value value, uint32_t width, uint32_t index);
	void WriteSharedU32(uint32_t width, IR::U32 address, const std::array<IR::Value, 4>& values,
	                    const IR::MemoryInfo& memory, uint32_t pc);
	void DS_READ(const Decoder::Instruction& inst);
	void DS_READ2(const Decoder::Instruction& inst);
	void DS_WRITE(const Decoder::Instruction& inst);
	void DS_WRITE2(const Decoder::Instruction& inst);
	void DS_APPEND_CONSUME(const Decoder::Instruction& inst, IR::ValueOpcode opcode);
	void DS_ADDTID(const Decoder::Instruction& inst, bool write);
	void DS_SWIZZLE_B32(const Decoder::Instruction& inst);
	void DS_PERMUTE(const Decoder::Instruction& inst, bool backward);

	IR::F32 SelectF32(IR::U1 condition, IR::F32 true_value, IR::F32 false_value);
	IR::U32 ConvertF32ToU32Saturated(IR::F32 value, float upper_bound, float safe_upper,
	                                 uint32_t high_result);
	IR::U32 ConvertF32ToI32Saturated(IR::F32 value, float lower_bound, float upper_bound,
	                                 float safe_upper, uint32_t lower_result,
	                                 uint32_t upper_result);
	IR::U32 PackU16Lanes(IR::U32 low, IR::U32 high);
	void EmitCompareResult(const Decoder::Instruction& inst, IR::U1 value, bool scalar, bool cmpx);
	void EmitCompareConstant(const Decoder::Instruction& inst, bool value, bool scalar, bool cmpx);
	void EmitIntegerCompare(const Decoder::Instruction& inst, IR::ValueOpcode opcode, IR::Type type,
	                        bool scalar, bool cmpx);
	// A 64-bit compare the IR has no opcode for, as another one with swapped operands and/or a
	// negated result (a >= b is !(a < b); a <= b is !(b < a) or !(a > b)).
	void EmitInteger64CompareVia(const Decoder::Instruction& inst, IR::ValueOpcode opcode,
	                             bool swap, bool negate, bool cmpx);
	void EmitInteger16Compare(const Decoder::Instruction& inst, IR::ValueOpcode opcode,
	                          bool signed_value, bool cmpx);
	void EmitFloatCompare(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool half,
	                      bool cmpx);
	void EmitFloatOrderedCompare(const Decoder::Instruction& inst, bool ordered, bool cmpx);
	void EmitFloat64Compare(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool cmpx);
	void EmitFloat64Equal(const Decoder::Instruction& inst);
	void EmitFloatClassCompare(const Decoder::Instruction& inst, bool cmpx);
	void V_CVT_F32_UBYTE(const Decoder::Instruction& inst, uint32_t byte_index);
	void V_CVT_F32_U32(const Decoder::Instruction& inst);
	void V_CVT_F32_I32(const Decoder::Instruction& inst);
	void V_CVT_U32_F32(const Decoder::Instruction& inst);
	void V_CVT_I32_F32(const Decoder::Instruction& inst);
	void V_CVT_F16_F32(const Decoder::Instruction& inst);
	void V_CVT_F32_F16(const Decoder::Instruction& inst);
	void V_CVT_F16_16(const Decoder::Instruction& inst, bool signed_value);
	void V_CVT_16_F16(const Decoder::Instruction& inst, bool signed_value);
	void V_CVT_RPI_I32_F32(const Decoder::Instruction& inst);
	void V_CVT_FLR_I32_F32(const Decoder::Instruction& inst);
	void V_FREXP_EXP_I32_F32(const Decoder::Instruction& inst);
	void V_CVT_OFF_F32_I4(const Decoder::Instruction& inst);
	void V_CVT_PKRTZ_F16_F32(const Decoder::Instruction& inst);
	void V_CVT_PKNORM_F32(const Decoder::Instruction& inst, IR::ValueOpcode opcode);
	void V_CVT_PK_U8_F32(const Decoder::Instruction& inst);
	void V_PACK_B32_F16(const Decoder::Instruction& inst);
	void PackedFloat16(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool accumulator,
	                   bool quiet_snan);
	void Float16Unary(const Decoder::Instruction& inst, IR::ValueOpcode opcode,
	                  bool invalid_negative);
	void Float16Trig(const Decoder::Instruction& inst, IR::ValueOpcode opcode);
	void Float16Binary(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool reverse);
	void Float16Ternary(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool accumulator,
	                    bool mix);
	void FloatUnary(const Decoder::Instruction& inst, IR::ValueOpcode opcode);
	void V_FRACT(const Decoder::Instruction& inst, IR::Type type);
	void FloatBinary(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool reverse);
	void FloatTernary(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool accumulator,
	                  bool mix);
	void V_FREXP_MANT_F32(const Decoder::Instruction& inst);
	void V_DOT2C_F32_F16(const Decoder::Instruction& inst);
	void V_CUBEID_F32(const Decoder::Instruction& inst);
	void V_CUBESC_F32(const Decoder::Instruction& inst);
	void V_CUBETC_F32(const Decoder::Instruction& inst);
	void V_CUBEMA_F32(const Decoder::Instruction& inst);
	void FloatCube(const Decoder::Instruction& inst, uint32_t result_kind);
	void Integer16Shift(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool arithmetic);
	void Integer16Binary(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool sign);
	void V_MAD_I16(const Decoder::Instruction& inst);
	void V_MED3_I16(const Decoder::Instruction& inst);
	void PackedInteger16Shift(const Decoder::Instruction& inst, IR::ValueOpcode opcode,
	                          bool arithmetic);
	void PackedInteger16Binary(const Decoder::Instruction& inst, IR::ValueOpcode opcode);
	void PackedInteger16Mad(const Decoder::Instruction& inst, bool sign);
	void PackedInteger16MinMax(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool sign);
	void S_U64_MASK(const Decoder::Instruction& inst, IR::ValueOpcode logical_opcode,
	                IR::ValueOpcode bit_opcode, bool negate_rhs, bool negate_result, bool unary);
	IR::U1 U64MaskBinary(const Decoder::Instruction& inst, IR::ValueOpcode opcode, bool negate_rhs,
	                     bool negate_result);
	void SimpleInteger(const Decoder::Instruction& inst, IR::ValueOpcode opcode, IR::Type type,
	                   bool reverse, bool mask_shift_count, bool update_scc);
	void S_ASHR_I64(const Decoder::Instruction& inst);
	void ComposedIntegerBinary(const Decoder::Instruction& inst, IR::ValueOpcode opcode,
	                           bool negate_rhs, bool negate_result, bool update_scc);
	void V_AND_OR_B32(const Decoder::Instruction& inst);
	void V_OR3_B32(const Decoder::Instruction& inst);
	void V_XOR3_B32(const Decoder::Instruction& inst);
	void S_FF1_I32_B64(const Decoder::Instruction& inst);
	void V_FFBH_32(const Decoder::Instruction& inst, bool sign);
	void S_FLBIT_I32_B64(const Decoder::Instruction& inst);
	void Integer24(const Decoder::Instruction& inst, bool sign, bool addend);
	void V_MAD_U64_U32(const Decoder::Instruction& inst);
	void V_SAD_U32(const Decoder::Instruction& inst);
	void V_ADD3_U32(const Decoder::Instruction& inst);
	void S_BITSET_B32(const Decoder::Instruction& inst, bool set);
	void S_BITSET_B64(const Decoder::Instruction& inst, bool set);
	void V_BCNT_U32_B32(const Decoder::Instruction& inst);
	void V_MBCNT_U32_B32(const Decoder::Instruction& inst, bool low);
	void S_BITREPLICATE_B64_B32(const Decoder::Instruction& inst);
	void S_QUADMASK_B64(const Decoder::Instruction& inst);
	void BFM_B32(const Decoder::Instruction& inst);
	IR::U32 RightMask32(IR::U32 count);
	IR::U64 RightMask64(IR::U32 count);
	void    S_BFM_B64(const Decoder::Instruction& inst);
	void    S_BFE_U32(const Decoder::Instruction& inst, bool sign);
	void    S_BFE_U64(const Decoder::Instruction& inst);
	void    V_BFE_U32(const Decoder::Instruction& inst, bool sign);
	void    V_BFI_B32(const Decoder::Instruction& inst);
	void    S_BITCMP_B32(const Decoder::Instruction& inst, bool expected);
	void    S_BITCMP_B64(const Decoder::Instruction& inst, bool expected);
	void    V_ALIGN_B32(const Decoder::Instruction& inst, bool byte_offset);
	void    V_LSHL_ADD_U32(const Decoder::Instruction& inst);
	void    V_ADD_LSHL_U32(const Decoder::Instruction& inst);
	void    V_XAD_U32(const Decoder::Instruction& inst);
	void    V_LSHL_OR_B32(const Decoder::Instruction& inst);
	void    V_CNDMASK_B32(const Decoder::Instruction& inst);
	void    PackB16(const Decoder::Instruction& inst, bool high0, bool high1);

	void S_SUBVECTOR_LOOP(const Decoder::Instruction& inst, bool begin);
	void S_SAVEEXEC(const Decoder::Instruction& inst, IR::ValueOpcode operation, bool negate_exec,
	                bool negate_source, bool write_64);
	void ADD_U32(const Decoder::Instruction& inst, bool vector, bool use_carry_in);
	void SUB_U32(const Decoder::Instruction& inst, bool vector, bool reverse);
	void SUBB_U32(const Decoder::Instruction& inst, bool vector, bool reverse);
	void S_ABSDIFF_I32(const Decoder::Instruction& inst);
	void S_ADD_SUB_I32(const Decoder::Instruction& inst, bool subtract);
	void S_LSHL_ADD_U32(const Decoder::Instruction& inst, uint32_t shift_amount);
	void ScalarMinMax32(const Decoder::Instruction& inst, IR::ValueOpcode value_opcode,
	                    IR::ValueOpcode compare_opcode);
	void EmitControlNop();
	void S_WAITCNT_VSCNT(const Decoder::Instruction& inst);
	void S_BARRIER();
	void S_SENDMSG(const Decoder::Instruction& inst);
	void S_TTRACEDATA();
	void S_INST_PREFETCH();
	void S_GETPC_B64(const Decoder::Instruction& inst);
	void S_CSELECT_B32(const Decoder::Instruction& inst);
	void ScalarSelect64(const Decoder::Instruction& inst, const Decoder::Operand& false_source);
	void MOV_B32(const Decoder::Instruction& inst, bool apply_float_modifiers);
	void S_MOV_B64(const Decoder::Instruction& inst);
	void S_WQM(const Decoder::Instruction& inst, bool wide);
	void NoteExecWidening(const Decoder::Instruction& inst);
	void V_MOVRELS_B32(const Decoder::Instruction& inst);
	void V_MOVRELD_B32(const Decoder::Instruction& inst);
	void V_READFIRSTLANE_B32(const Decoder::Instruction& inst);
	void V_READLANE_B32(const Decoder::Instruction& inst);
	void V_WRITELANE_B32(const Decoder::Instruction& inst);
	void V_PERMLANE16_B32(const Decoder::Instruction& inst, bool x16);
	void V_INTERP_P1_F32();
	void V_INTERP_P2_F32(const Decoder::Instruction& inst);
	void V_INTERP_MOV_F32(const Decoder::Instruction& inst);
	void EXP(const Decoder::Instruction& inst);

	void EmitScalar(const Decoder::Instruction& inst);
	void EmitVector(const Decoder::Instruction& inst);
	void EmitInterpolation(const Decoder::Instruction& inst);
	void EmitMemory(const Decoder::Instruction& inst);
	static void FailMissingTranslation(const Decoder::Instruction& inst);

	IR::Program&    program;
	IR::IREmitter   ir;
	IR::U1          instruction_branch_condition;
	Decoder::Opcode current_opcode       = Decoder::Opcode::UNKNOWN;
	uint32_t        current_pc           = 0;
	uint32_t        current_vector_limit = 1;
	bool            flush_f32_inputs;
};

inline bool& TranslationNonFatalFlag() {
	static thread_local bool value = false;
	return value;
}

inline bool& TranslationUnsupportedFlag() {
	static thread_local bool value = false;
	return value;
}

// Scope the non-fatal mode to a single compile. Left set on the thread it leaks into
// whatever runs next, which silently disarms every later EXIT on that thread.
class TranslationNonFatalScope {
public:
	explicit TranslationNonFatalScope(bool enabled)
	    : m_previous(TranslationNonFatalFlag()) {
		TranslationNonFatalFlag()    = enabled;
		TranslationUnsupportedFlag() = false;
	}
	~TranslationNonFatalScope() {
		TranslationNonFatalFlag() = m_previous;
	}
	TranslationNonFatalScope(const TranslationNonFatalScope&)            = delete;
	TranslationNonFatalScope& operator=(const TranslationNonFatalScope&) = delete;

private:
	bool m_previous;
};

inline void SetTranslationNonFatal(bool enabled) {
	TranslationNonFatalFlag()    = enabled;
	TranslationUnsupportedFlag() = false;
}

inline bool TranslationUnsupported() {
	return TranslationUnsupportedFlag();
}

inline bool TranslationNonFatal() {
	return TranslationNonFatalFlag();
}

} // namespace Libs::Graphics::ShaderRecompiler::Frontend
