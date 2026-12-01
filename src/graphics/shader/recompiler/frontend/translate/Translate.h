#pragma once

#include "graphics/shader/recompiler/frontend/cfg/ShaderCFG.h"
#include "graphics/shader/recompiler/frontend/decode/ShaderDecoder.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Libs::Graphics::ShaderRecompiler::Frontend {

struct EmbeddedFetchLoad {
	uint32_t              pc         = 0;
	int                   attrib_id  = -1;
	uint32_t              components = 0;
	std::vector<uint32_t> prolog_loads;
};

struct EmbeddedFetchPlan {
	std::vector<EmbeddedFetchLoad> loads;
	int32_t                        vertex_offset_sgpr   = -1;
	int32_t                        instance_offset_sgpr = -1;
};

struct TranslateOptions {
	ShaderType                    stage               = ShaderType::Unknown;
	uint32_t                      wave_size           = 64;
	uint64_t                      shader_hash         = 0;
	uint32_t                      user_data_base      = 0;
	uint32_t                      user_data_count     = 64;
	uint32_t                      scratch_dwords      = 0;
	bool                          dispatcher_fallback = false;
	CFG::FailureKind              cfg_failure_kind    = CFG::FailureKind::None;
	std::string_view              fallback_reason;
	const ShaderVertexInputInfo*  vertex         = nullptr;
	const ShaderPixelInputInfo*   pixel          = nullptr;
	const ShaderComputeInputInfo* compute        = nullptr;
	const EmbeddedFetchPlan*      embedded_fetch = nullptr;
};

IR::Program TranslateProgram(const Decoder::Program& decoded, const CFG::Graph& cfg,
                             const TranslateOptions& options);

// A wave64 program whose results in each lane depend on no lane outside its 32-lane half (LaneLocal.cpp): on a host
// with 32-wide subgroups it runs one GCN lane per invocation. `reason`: why not; `uniform_loads`: whether it took a buffer
// load at one address for a value the same in every lane (KYTY_LANE_LOCAL_UNIFORM_LOADS).
bool IsWaveLaneLocal(const Decoder::Program& program, std::string* reason = nullptr, bool* uniform_loads = nullptr);

// What makes a wave64 program lane-local (LaneLocal.cpp): taken buffer loads at one address (uniform_loads), or, for a
// 64-thread group whose two halves cooperate (`cooperative`), the lane reads the wave runs through workgroup memory and
// the lane-mask branches the wave decides (by pc).
struct LaneLocalProof {
	bool                  uniform_loads = false;
	std::vector<uint32_t> exchange_reads;
	std::vector<uint32_t> wave_branches;
	std::vector<uint32_t> lds_barriers; // (TranslatorFeatureLaneLocalWide) PCs a workgroup barrier goes before
	[[nodiscard]] bool    Cooperative() const { return !exchange_reads.empty() || !wave_branches.empty(); }
};
bool ProveWaveLaneLocal(const Decoder::Program& program, bool cooperative, LaneLocalProof& proof,
                        std::string* reason = nullptr);

// Translation features that change the SPIR-V of shaders a static pipeline store holds pipelines for (bits). A store
// made before one keeps its pipelines in use only while the translation leaves that feature out: no update makes a
// player compile pipelines again (the static precompile stamps its store with them: PipelineCache).
constexpr uint32_t TranslatorFeatureCooperativeHalves = 1u; // LaneLocal.cpp's cooperative halves (9935d547)
constexpr uint32_t TranslatorFeatureTableSlotsAtUse   = 2u; // a table mode slot loaded where the shader reads it
// V_MIN/MAX/MIN3/MAX3_F32 as GLSL NMin/NMax, which AMD GPUs execute with the guest GPU's own NaN and signed-zero rules
// (v_min_f32/v_max_f32), in place of an exact emulation (about a dozen instructions each; upstream PR #1761).
constexpr uint32_t TranslatorFeatureNativeFloatMinMax = 4u;
// The lane-local proof's wider rules (LaneLocal.cpp), one bit for all of them. So far: S_GETPC_B64 admitted, the program
// counter being the same in every lane and both halves (the wave64 programs that read it use it for a table of
// constants after their code: s_getpc, s_add_u32 of the table's offset, per-lane loads through it); S_SETPC and the
// subvector loops stay refused; LDS plain reads and writes, a workgroup barrier placed between those another lane may
// meet in one barrier-free stretch (LdsBarriers: the two halves of a lane-local wave are two subgroups, not in lockstep);
// DS_*_ADDTID through the wave's lane (IR WaveLaneId), a lane's own slot of a 64-dword window whose base (M0 a constant
// on every path) the proof knows, so two of one window or of disjoint windows need no barrier; DPP whose row mask treats
// the halves apart refused. Off unless KYTY_LANE_LOCAL_WIDE=1 (not in TranslatorFeatures until measured: it
// changes those programs' SPIR-V).
constexpr uint32_t TranslatorFeatureLaneLocalWide = 128u;
// (up1118, upstream 8fd86d4) A pixel shader that loads an image it also stores through the same descriptor (Demon's
// Souls' deferred decals: they read the G-buffer and write it back, no colour target, no barrier between them) reads it
// as the storage image it writes (coherent), its whole body one critical section of VK_EXT_fragment_shader_interlock,
// ordered per pixel: two overlapping decals run one after the other, as the PS5 runs them. Without it, a GPU that runs
// consecutive draws' pixels together lets the next decal read before the last one's write lands and write back over it:
// holes of 2x2 pixels in the candle wax and wall marks, different every frame (upstream issues #315, #341). Only where
// the device has the pixel interlock and storage reads without a format (TranslatorDeviceFeatures: AMD's Windows driver
// has no interlock). In TranslatorFeatures, but a store made without it keeps it off until KYTY_PIXEL_INTERLOCK=1.
constexpr uint32_t TranslatorFeaturePixelInterlock = 512u;
// (amd-negro) The clamp output modifier / saturate (FPSaturate32) as GLSL NClamp(x, 0, 1): a NaN gives 0, as the guest
// GPU's clamp with DX10_CLAMP does. FClamp leaves NaN undefined: NVIDIA's compiler gives 0, AMD's may keep the NaN, which
// then spreads through the lighting into black pixels (a character's face black at the character selection on AMD only).
// Required on non-NVIDIA GPUs (a store made without it compiles those pipelines at first use); KYTY_SATURATE_NAN0=0/1.
constexpr uint32_t TranslatorFeatureSaturateNanZero = 1024u;
// (niebla, chenxiao c3c8c0a7 / PR #245) V_MAD/V_MAC/V_MADMK/V_MADAK_F32 as the hardware runs them, the product rounded
// before the add (FPMad32 as OpFMul + OpFAdd, both NoContraction; only V_FMA_F32 is fused). Fused, the last bits differ
// where vectors nearly cancel: Demon's Souls' fog particles (0xb943d4cbbb814de7, 0xa392bf632c99d012) picked a wrong
// colour and the loading screen's fog flashed brown patches for one frame (0 of 88 frames unfused, 11-16 fused). On every
// GPU; a store made without it keeps it off (no pipeline compiled in play) and is out of date (StaticCacheCurrent): the
// launcher precompiles again, and the store it makes has it. KYTY_UNFUSED_MAD=0/1 forces either way.
constexpr uint32_t TranslatorFeatureUnfusedMad = 64u;
constexpr uint32_t TranslatorFeatures = TranslatorFeatureCooperativeHalves | TranslatorFeatureTableSlotsAtUse |
                                        TranslatorFeatureNativeFloatMinMax | TranslatorFeaturePixelInterlock |
                                        TranslatorFeatureSaturateNanZero | TranslatorFeatureUnfusedMad;
// Those the translation uses (default: all; the emulator sets those its static store was made with before it translates
// anything). KYTY_LANE_LOCAL_COOP=0/1 overrides the cooperative halves either way, KYTY_TABLE_SLOTS_AT_USE=0/1 the
// table slots' loads, KYTY_NATIVE_FLOAT_MIN_MAX=0/1 the float min/max, KYTY_PIXEL_INTERLOCK=0/1 the pixel interlock
// (1 only where the device has it: whatever the store was made with).
void                   SetTranslatorFeatures(uint32_t features);
[[nodiscard]] uint32_t TranslatorFeatureSet();
// Those this GPU's translation may use (default: all) and those it uses whatever the store was made with (`required`,
// default: none), set with the device before anything is translated: TranslatorFeatureSet() holds no others (but those
// KYTY_LANE_LOCAL_COOP=1 / KYTY_TABLE_SLOTS_AT_USE=1 / KYTY_NATIVE_FLOAT_MIN_MAX=1 force), and a static store made
// without the others is up to date.
void                   SetTranslatorDeviceFeatures(uint32_t features, uint32_t required = 0);
[[nodiscard]] uint32_t TranslatorDeviceFeatures();

} // namespace Libs::Graphics::ShaderRecompiler::Frontend
