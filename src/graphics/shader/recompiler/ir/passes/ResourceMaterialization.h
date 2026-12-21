#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_RESOURCEMATERIALIZATION_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_RESOURCEMATERIALIZATION_H_

#include "graphics/shader/recompiler/ir/passes/SrtWalker.h"

#include <string>

namespace Libs::Graphics::ShaderRecompiler::IR {

// Canonical module-affecting resource state. Runtime addresses and descriptor payloads remain in
// ResourceSnapshot and therefore do not create shader permutations.
struct ResourceSpecialization {
	struct Buffer {
		uint32_t               packed_stride                   = 0;
		Prospero::BufferFormat descriptor_format               = Prospero::BufferFormat::kInvalid;
		uint32_t               descriptor_swizzle              = DstSel(4, 5, 6, 7);
		bool                   byte_base_offset                = false;
		bool                   operator==(const Buffer&) const = default;
	};

	struct Image {
		Prospero::TextureNumericClass numeric_class = Prospero::TextureNumericClass::Unsupported;
		Decoder::ImageDimension       dimension     = Decoder::ImageDimension::Unknown;
		uint32_t                      mip_count     = 1;
		Prospero::BufferFormat        conversion_format          = Prospero::BufferFormat::kInvalid;
		uint32_t                      shader_swizzle             = ShaderImageIdentitySwizzle;
		uint32_t                      indirect_root              = ImageResource::NoIndirectImage;
		uint32_t                      indirect_mapping_offset    = 0;
		uint32_t                      indirect_search_iterations = 0;
		bool                          cube                       = false;
		bool                          fmask                      = false;
		bool                          operator==(const Image&) const = default;
	};

	std::vector<Buffer> buffers;
	std::vector<Image>  images;

	bool operator==(const ResourceSpecialization&) const = default;
};

// Extracts the descriptor/SRT value graph before resource specialization. The returned plan owns
// its values and is independent of the translated shader CFG. Without `linear`, no linear SRT plan
// (BuildLinearSrtPlan, made from the plan alone: the caller makes it when the plan is used).
ResourcePlan ExtractResourcePlan(const Program& program, bool linear = true);

// Keeps only what the plan's values read of its memory infos: a plan is evaluated with the kind and offset of its runtime
// reads alone (ReadConstBuffer and the address reads: SrtWalker's raw reads, LinearSrt, EquivalentValue), where the
// program's memory_info holds a ~128-byte entry for each of its memory instructions (~16 KB a plan). Those reads' kind
// and offset go to plan_memory (8 bytes each), their indices moved there, and memory_info is emptied; nothing in a plan
// reads the others. ExtractResourcePlan and ResourcePlanSerial::Load call it (plans of earlier builds too).
void CompactPlanMemoryInfo(ResourcePlan& plan);

// Resolves and specializes the immutable resource plan in one transaction. On failure both
// destinations are unchanged.
struct MaterializeReport {
	std::string reason;
	uint32_t    dropped_candidates = 0;
	uint32_t    dropped_shapes     = 0;
	std::string dropped_summary;
	// KYTY_FMASK_INDIRECTO: an indirect table lost a candidate the rule before kept (FinishIndirectImage): a specialization
	// the rule before never made (it failed, or took a dimension the shader does not sample), compiled off the render
	// thread (KYTY_FMASK_FONDO, pipelineCache.cpp) while its dispatches are skipped as before.
	bool        fmask_changed      = false;
};

// Rendering-thread owned, tied to one immutable ResourcePlan. Only shader
// interpretation is reusable: addresses, sizes, SRT values, sampler payloads
// and uniform-fill values are always taken from the current transaction.
struct ResourceSpecializationGuard {
	struct BufferProbe {
		uint32_t low_address, stride, flags, flag_mask;
	};
	struct ImageProbe {
		uint32_t format, interpretation;
		bool null;
	};
	const ResourcePlan* owner = nullptr;
	std::vector<BufferProbe> buffers;
	std::vector<ImageProbe> images;
	std::vector<uint32_t> duplicate_samplers;
	ResourceSpecialization specialization;
	bool compact_images = false;
	uint64_t publication = 0;
};

// KYTY_FMASK_FONDO (default 1; 0 off): a compute specialization only KYTY_FMASK_INDIRECTO makes (MaterializeReport::
// fmask_changed) is translated and its pipeline compiled on one low-priority worker, its dispatches skipped meanwhile as
// they were before (pipelineCache.cpp). KYTY_FMASK_INDIRECTO left unset follows it.
[[nodiscard]] bool FmaskFondoOn();
// Set around a materialization: the rule before KYTY_FMASK_INDIRECTO (every candidate kept), and no stderr line for a
// specialization that fails (pipelineCache.cpp's FondoLegacy: what the dispatch ran before, while the new one compiles).
inline thread_local bool t_fmask_legacy = false;

bool MaterializeResources(const ResourcePlan& program, const SrtRuntime& runtime,
                          ResourceSnapshot& snapshot, ResourceSpecialization& specialization,
                          MaterializeReport* report = nullptr,
                          ResourceSpecializationGuard* shape_guard = nullptr,
                          const ResourceSpecialization** borrowed_specialization = nullptr);
// With borrowed_specialization supplied, a successful guard hit may leave the
// owned specialization unchanged and return the guard's specialization there.
// Other successful paths set it to null. A borrowed pointer is valid only until
// the next call using that guard; callers must consume it before reentering.

// Applies an already-derived specialization to native IR before layout and emission.
void ApplyResourceSpecialization(Program& program, const ResourceSpecialization& specialization);

// The canonical form of a specialization of portable modules (ShaderIR.h): the fields the
// code reads from its buffer words at run time (a stride below 4096 without swizzling) are cleared,
// so a warmup record from before canonicalizes to the permutation the game now selects (but for a
// null texture, which such a record holds as 2D; MaterializeResources now gives it the dimension
// the shader declares).
void CanonicalizeSpecialization(const ShaderInfo& info, ResourceSpecialization& specialization);

// The portable form of a (canonical) specialization: the formatted buffers the code only loads from
// decode the format of their buffer words (RuntimeBufferFormat) instead of the V#'s. Its module
// serves every format: the static precompile compiles it, and a program meets a format for the
// first time with it (PipelineCache). False when that leaves the specialization unchanged.
bool PortableFormats(const ShaderInfo& info, ResourceSpecialization& specialization);

// An address probe's candidates (DescriptorSource::IndirectImage with an item bound) as resource materialization
// enumerates them for its root image: the keys (key 0, then each record's as first seen), each key's candidate, and
// the candidates' descriptors (unreadable or invalid ones null, those of other classes than the dominant one null,
// each once). For table mode (TablePlan::IndirectImage), over the guest memory `runtime` reads.
struct AddressProbeCandidates {
	std::vector<uint32_t>        keys;
	std::vector<uint32_t>        candidates;
	std::vector<DescriptorValue> descriptors;
	uint32_t                     dropped_shapes = 0; // (EnumerateDense: the classes other than the dominant one nulled)
};
bool EnumerateAddressProbe(const DescriptorSource::IndirectImage& probe, const ImageResource& root,
                           uint64_t records_base, uint64_t heap_base, const SrtRuntime& runtime,
                           AddressProbeCandidates& result);
// A dense indirect image's candidates (DescriptorSource::IndirectImage with a key bound and no loop bound:
// KYTY_SPEC_PAIR_DENSE_INDIRECT's vertex and pixel programs) as resource materialization enumerates them
// (MaterializeDenseIndirectImage, the same function): the keys 0..key_bound-1 in order, each key's candidate, the
// candidates' descriptors (unreadable entries fail it; invalid ones null; those of other classes than the dominant one
// null), each once. For table mode, the heap's address evaluated by the renderer, over the guest memory `runtime` reads.
bool EnumerateDense(const DescriptorSource::IndirectImage& probe, const ImageResource& root, uint64_t heap_base,
                    const SrtRuntime& runtime, AddressProbeCandidates& result);

// The table form of a specialization's indirect image (TablePlan::IndirectImage): the root with
// TablePlan::IndirectCapacity elements whatever its candidates' count, so one table program takes any count (the
// draw's or dispatch's own null past them), and with the search a table program makes from its block. The snapshot's
// images (when given) are padded with null descriptors alike. False, unchanged, where table mode takes none: other
// than one table, fmask images, more candidates. `multiple_roots` (KYTY_SPEC_PAIR_DENSE_INDIRECT, the pipeline cache's
// switch): several tables, each root's group so (TableIndirectFormRoots); without it, refused as before.
bool TableIndirectForm(ResourceSpecialization& specialization, std::vector<DescriptorValue>* snapshot_images,
                       bool multiple_roots = false);

// The buffer word (BufferWord) of a materialized V#.
uint32_t BufferDescriptorWord(const DescriptorValue& descriptor);

// A buffer format's layout and component type as a buffer word holds them (bits 0-6 of the word
// shifted right by BufferWord::LayoutShift); 0 for a format without them.
uint32_t BufferFormatClass(Prospero::BufferFormat format);

// The numeric class each image of a program most likely has, from how the program uses it (the
// texture's format, which decides it, is the game's data): Uint when what it reads is used as
// integers (bit operations, integer compares and conversions) and never as floats, or what it
// stores is made by integer operations; Float otherwise. For the static precompile.
std::vector<Prospero::TextureNumericClass> PredictImageNumericClasses(const Program& program);

} // namespace Libs::Graphics::ShaderRecompiler::IR

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_SHADER_RECOMPILER_RESOURCEMATERIALIZATION_H_ */
