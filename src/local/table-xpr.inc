// --- Table draws (GPU-driven XPR, docs/GPU-DRIVEN-XPR.md) ------------------------------
//
// Included by renderDraw.cpp after native-xpr.inc (local Vulkan recording builds only).
//
// KYTY_TABLE_XPR=1: the XPR draws of a shader pair whose programs allow table mode
// (ShaderRecompiler::IR::EnterTableMode) need no record. For each draw the renderer evaluates the programs' table
// plans (IR::TablePlan): the slots their shaders read and the T#/S# words, from guest memory as it is when the draw
// is translated (as the normal path's SRT evaluation, which the game's command buffers patch between draws); the
// T#/S# words pick the pair's image set - a descriptor set with the images and the samplers, proven current once
// a frame - and each V# is resolved to its buffer's device address (cached while its buffer and region stay the
// same). The slots and buffer addresses go into a block in the table upload ring whose device address is pushed
// with the user data: the shaders read it, no flattened SRT binding, no buffer descriptors.
//
// The normal path, asked to store (TableStore), compiles the pair's table mode programs and the pipeline of each
// draw state, and captures the draw state (NativeXprCaptureState).
//
// KYTY_TABLE_XPR=2 also continues a run (TableContinue): a draw the observer calls clean (no register but user
// data and index state changed) right after a table draw whose emission is the last one in the command buffer
// has the same pair and draw state, with its pipeline and dynamic state still bound.

// Per role (RenderExecutor::Role): none proven yet.
static constexpr std::array<uint64_t, RenderExecutor::Roles> NoRoles() {
	std::array<uint64_t, RenderExecutor::Roles> all {};
	all.fill(UINT64_MAX);
	return all;
}

// A draw state's pipeline.
struct RenderExecutor::TableVariant {
	uint64_t                       state          = 0;
	const PipelineCache::Pipeline* pipeline       = nullptr; // null while a worker compiles it
	bool                           fetch_embedded = false;   // the vertex program fetches (a direct draw's offsets)
	bool                           refused        = false;   // another specialization than the pair's programs
	// The pixel program's export mapping under this state (GetGraphicsPrograms).
	std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX> mapping {};
	// KYTY_HWRT (local/hwrt-scene.h): a G-buffer state's capturing pipeline (null: none, or a worker still compiles it:
	// hwrt_make asks again, with the registers of a draw of this same state), and its pixel shader (the material hook).
	const PipelineCache::Pipeline*                                                 hwrt_pipeline = nullptr;
	std::shared_ptr<std::function<const PipelineCache::Pipeline*(CommandBuffer&)>> hwrt_make;
	uint64_t                                                                       hwrt_ps    = 0;
	bool                                                                           hwrt_scene = false;
	vk::ShaderModule                                                               hwrt_ps_module = nullptr; // (hwrt3: material)
	// (store-reintento, KYTY_STORE_REINTENTO) While `pipeline` is null (a worker compiles it): asks for it again with the
	// store's draw state and the registers of a draw of this same state (as hwrt_make), so the pair's next draw takes
	// it once compiled instead of a second whole store (its normal-path draw and body, ~44 us, and a store slot of the
	// frame's budget: 1035 of 1908 stores at the world entry, log 20261202-065711-495). Dropped once it gave one.
	std::shared_ptr<std::function<const PipelineCache::Pipeline*(CommandBuffer&)>> retry;
	uint32_t                                                                       retries = 0;
};

// (store-reintento) KYTY_STORE_REINTENTO=0 turns it off (on by default); a [store-reintento] line every 5 s while used.
namespace StoreReintento {
inline bool On() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_STORE_REINTENTO");
		const bool  is    = value == nullptr || *value == '\0' || std::string_view(value) != "0";
		std::printf("[store-reintento] %s (KYTY_STORE_REINTENTO=%s): un pipeline de tabla que compilaba un worker se %s\n",
		            is ? "ON" : "off", is ? "1" : "0",
		            is ? "pide otra vez al estar listo (sin repetir el store entero)" : "consigue repitiendo el store entero, como antes");
		std::fflush(stdout);
		return is;
	}();
	return on;
}
inline constexpr uint32_t MaxRetries = 8; // (a pipeline that never comes: the whole store as before)
inline std::atomic<uint64_t> g_ready {0}, g_compiling {0}, g_given_up {0};
inline void Line() {
	static int64_t  last_ns = 0;
	static uint64_t last[3] = {};
	const auto      now     = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                 std::chrono::steady_clock::now().time_since_epoch()).count();
	if (last_ns != 0 && now - last_ns < 5000000000LL) return;
	const uint64_t cur[3] = {g_ready.load(std::memory_order_relaxed), g_compiling.load(std::memory_order_relaxed),
	                         g_given_up.load(std::memory_order_relaxed)};
	if (last_ns != 0)
		std::printf("[store-reintento] 5 s: pipelines de tabla recogidos sin store %llu (stores enteros evitados), aun "
		            "compilando %llu, abandonados (store entero como antes) %llu\n",
		            static_cast<unsigned long long>(cur[0] - last[0]), static_cast<unsigned long long>(cur[1] - last[1]),
		            static_cast<unsigned long long>(cur[2] - last[2]));
	for (int i = 0; i < 3; ++i) last[i] = cur[i];
	last_ns = now;
}
} // namespace StoreReintento

// Words a draw writes whole after resizing (TableEvaluate's T#/S# words): resize leaves the new ones uninitialized. (With
// std::allocator it zeroed them first, a memset call per draw: TableEvaluate 7.1 -> 6.8% of the GPU thread at Latria.)
template <typename T>
struct TableUninitialized: std::allocator<T> {
	using std::allocator<T>::allocator;
	template <typename U>
	struct rebind {
		using other = TableUninitialized<U>;
	};
	template <typename U>
	void construct(U* at) noexcept {
		::new (static_cast<void*>(at)) U;
	}
	template <typename U, typename... Args>
	void construct(U* at, Args&&... args) {
		::new (static_cast<void*>(at)) U(std::forward<Args>(args)...);
	}
};
using TableWords = std::vector<uint32_t, TableUninitialized<uint32_t>>;

// The descriptor set of one choice of images and samplers (the T#/S# words of every stage).
struct RenderExecutor::TableImageSet {
	struct Image {
		ImageId                 id;
		uint64_t                serial = 0;
		vk::ImageLayout         layout = vk::ImageLayout::eUndefined;
		ImageSubresourceRange   range;
		TextureCache::ImageDesc desc;
		vk::AccessFlags2        access = vk::AccessFlagBits2::eShaderRead;
		bool                    target  = false; // a target of the draw state the set was made under (its access)
		bool                    storage = false; // the shader writes it: GPU-modified at every use (TableTransit)
		bool                    whole   = false; // bound both as a texture and as storage: the whole image's state
		vk::AccessFlags2        target_read {}; // (weave: el acceso de un adjunto que el shader muestrea; nuestro camino no lo hace: vacio) // [MT-WEAVE]
		// The main executor's proof of its use (a target, or a texture without DCC found current): the image's validity
		// then, which the proof holds with while no registration stamped the view's pages since (TableValidateSet).
		bool                    proven   = false;
		uint64_t                validity = 0;
	};
	TableWords            words; // without the LOD statistics fields (NativeXprLodStatsMask)
	vk::DescriptorSet     set  = nullptr;
	vk::DescriptorPool    pool = nullptr;
	std::vector<Image>    images;
	// (hwrt3, KYTY_HWRT_REFL_MATERIAL: HwScene::MaterialActive only) the pixel stage's sampled images, by SPIR-V binding and
	// element (the base-colour texture of a captured mesh is chosen among them)
	std::vector<HwScene::PsImage> hwrt_ps_images;
	// BufferCache::BdaTableGeneration when the set got the BDA page table: made again once the table grew.
	uint64_t              bda_generation = 0;
	// Proven current in that frame under those registrations, by role (RenderExecutor::Role: [0] also the frame it was
	// made or refused in); used in that frame (by any executor).
	std::array<uint64_t, Roles> validated_frame = NoRoles();
	std::array<uint64_t, Roles> resolution_epoch {};
	std::atomic<uint64_t>       used_frame {0};
	// The texture cache's flip count (TextureCache::GcTick) and frame (CurrentFrame) when the main executor last checked
	// every image in full, which touches their uses (the LRU, the last use): again within TouchTicks of either (an image
	// unused for 32 frames may go to an overlap, for 600 flips to the collector).
	uint64_t                  touched_tick  = 0;
	uint64_t                  touched_frame = 0;
	static constexpr uint64_t TouchTicks    = 8;
	// The memory its images' views span (from the lowest to the highest byte): registrations elsewhere reach none of
	// its proofs (TableValidateSet). 0, 0: not known yet.
	uint64_t                  span_begin = 0, span_end = 0;
	// TextureCache::ImagesEpoch after the main executor last transited its images (TableTransit) for a draw under
	// transit_state (null: a dispatch): they stay in place while it does not move (UINT64_MAX: not yet).
	uint64_t                  transit_epoch = UINT64_MAX;
	const NativeXprDrawState* transit_state = nullptr;
	// The words select another specialization, or an image no set can hold: the draws take the native path
	// (TableResolveSet tries again after TableImageSet::RetryFrames).
	bool                  read_after_write = false; // (weave: una imagen a la vez textura y storage entera; adaptado de DevList1454/KytyPS5, GPL-2) // [MT-WEAVE]
	bool                  refused = false;
	// (tej-sets) the hole's reason in the shadow by why the render refused it (a string literal: Spec::Refuse keeps it)
	const char*           refused_hole = "table: refused set";
	uint8_t               img_why      = 0; // (huecos IMG) which image test refused it: Huecos::ImgEmpty + this
	static constexpr uint64_t RetryFrames = 300;
	// A dispatch's words that select another specialization of the pair's program whose table form is the same
	// (TableInterchangeable: its images of other dimensions or formats): that program and its pipeline, which the set
	// is made for (null: the pair's).
	const ShaderRecompiler::IR::CompiledShaderInfo* program  = nullptr;
	const PipelineCache::Pipeline*                  pipeline = nullptr;
};

// Two specializations of a program the table way alike but for their images' and samplers' bindings: the same slots,
// buffers (and their decoded formats), descriptor words, page table reads and shader data. The words TableEvaluate
// reads and the blocks TableBlocks makes for one serve the other.
static bool TableInterchangeable(const ShaderRecompiler::IR::CompiledShaderInfo& a,
                                 const ShaderRecompiler::IR::CompiledShaderInfo& b) {
	const auto& x = a.bindings;
	const auto& y = b.bindings;
	return a.table_mode && b.table_mode && a.stage == b.stage && a.shader_hash == b.shader_hash &&
	       a.user_data_base == b.user_data_base && a.table_plan == b.table_plan && a.info.buffers == b.info.buffers &&
	       a.info.images.size() == b.info.images.size() && a.info.samplers.size() == b.info.samplers.size() &&
	       a.bda_read_plan == b.bda_read_plan && x.push_data_start_dword == y.push_data_start_dword &&
	       x.memory_offset_dword == y.memory_offset_dword && x.memory_offset_count == y.memory_offset_count &&
	       x.buffer_word_count == y.buffer_word_count && x.lod_stats_count == y.lod_stats_count &&
	       x.table_block_dwords == y.table_block_dwords && x.user_data_registers == y.user_data_registers;
}

// A stage's flat form as TableRuns makes it (TablePack packs it into the pair): every operand an index into one of
// three arrays (the stage's user data, its block's slots, the stage's constants).
struct RenderExecutor::TableFlatStage {
	struct Operand {
		uint32_t index = 0;
		uint32_t base  = 2; // 0: user data, 1: slots, 2: constants
	};
	struct Run {
		std::array<Operand, 3> address; // low, high, offset
		int32_t                immediate = 0;
		uint32_t               first = 0, count = 0;
		Operand                records; // a bounded run's (TablePlan::Slot::bounded)
		bool                   bounded = false;
	};
	std::vector<Run>      runs;         // the runs in level order
	std::vector<uint32_t> level_ends;   // the run after each level
	std::vector<Operand>  image_words;  // every image's words, then every sampler's
	std::vector<uint32_t> image_counts;
	std::vector<Operand>  buffer_words; // every buffer's four V# words (TableBlocks)
	std::vector<uint32_t> constants;
	uint32_t              user_words = 0; // the user data it reads: below this
};

struct RenderExecutor::TablePair {
	// Evaluated slots at consecutive addresses (the same base, immediates 4 apart): one read, at the address of the
	// first. Ordered by level: a run whose address is made of slots is read after the runs of those slots.
	struct Run {
		ShaderRecompiler::IR::TablePlan::Slot read;
		uint32_t                              first = 0, count = 0, level = 0;
	};
	uint64_t                                                    vs = 0, ps = 0; // (a dispatch's: its shader, 0)
	uint64_t                                                    gs = 0; // (tabla-gemela) the vertex stage's NGG back code
	// The GS user SGPR the CP writes an indirect draw's start instance into (START_INST_LOC, -1: none): the vertex
	// program is translated for it (ShaderVertexInputInfo::start_instance_sgpr).
	int32_t                                                     start_instance = -1;
	bool                                                        refused  = false;
	const char* special = nullptr; // a dispatch's: the normal path's special path that takes it (refused)
	std::array<const ShaderRecompiler::IR::CompiledShaderInfo*, 2> programs {}; // vertex, pixel (null: inactive)
	std::array<std::vector<Run>, 2>                             runs;
	// TableEvaluate's form of a stage's plan (TableRuns, TablePack): every operand an index into one of three arrays (the
	// stage's user data, its block's slots, the stage's constants), so a draw's evaluation branches on no operand kind.
	// Both stages' arrays in one block, each operand 16 bits (its array in the top two, its index in the low 14), each
	// run 16 bytes: a pair a draw switches to is cold, and its arrays were a dozen allocations of 8-byte operands, as
	// many cold lines on as many pages (TablePrefetchArrays). Same process, 10 rounds: Stonefang standing render 8.94 ->
	// 8.75 ms, Latria 13.47 -> 13.31.
	struct PackedRun {
		std::array<uint16_t, 3>   address {}; // low, high, offset
		uint16_t                  records = NotBounded;
		int32_t                   immediate = 0;
		uint16_t                  first = 0, count = 0;
		static constexpr uint16_t NotBounded = 0xffff;
	};
	struct PackedStage {
		std::span<const PackedRun> runs;
		std::span<const uint16_t>  level_ends, image_words, buffer_words;
		std::span<const uint8_t>   image_counts;
		std::span<const uint32_t>  constants;
		uint32_t                   user_words = 0;
		bool                       valid      = false; // (else an index or a count past its packed width)
	};
	std::array<PackedStage, 2>      packed;
	std::unique_ptr<std::byte[]>    packed_block;
	const std::byte*                packed_at    = nullptr; // (the block's first 64-byte line)
	uint32_t                        packed_bytes = 0;
	std::vector<TableVariant>                                   variants;
	uint32_t                                                    variant_hint = 0; // the one TableTry found last
	uint64_t                                                    store_frame = 0, store_state = 0; // the last request
	std::unordered_map<uint64_t, std::unique_ptr<TableImageSet>, HashedKey> sets; // by T#/S# words
	std::array<TableImageSet*, Roles>                           last_set {}; // by role
	// The set before the last, by role (TableSet asks it before the map: a pass's draws of one pair alternate between
	// two materials' sets). Cleared with last_set.
	std::array<TableImageSet*, Roles>                           previous_set {};
	// ShaderMapGeneration under which the shaders at vs and ps were proven those the programs were compiled
	// from (the game registers shaders often; code replaced at an address resets the pair), by role.
	std::array<uint64_t, Roles>                                 generation = NoRoles();
	// A dispatch's (TableDispatch): its program's input and pipeline, and the normal path's dispatches seen.
	std::unique_ptr<ShaderComputeInputInfo> compute;
	ShaderProgram                           compute_program;
	const PipelineCache::Pipeline*          pipeline  = nullptr;
	uint32_t                                sightings = 0;
	// Per stage, the buffers whose V#s were seen in another format than the programs decode (bits by buffer): the
	// programs are compiled again with those buffers' formats decoded at run time (`respecialize`, TableReset).
	std::array<uint32_t, 2> portable {};
	bool                    respecialize = false;
	// A translation or a pipeline compile the pair's next store needs (TableStore, TableDispatch): until it is done,
	// its draws keep the native path without asking for a store (a request a frame each kept the store budget).
	std::shared_ptr<const std::atomic<bool>> waiting;
	// A dispatch's: the pair of the table dispatch that came after this one's the last time (the main executor's):
	// TablePrefetchNext loads its lines while this one is made.
	TablePair* next = nullptr;
	// The frame the main executor last looked it up (TableSweepPairs lets one go that none used for a while).
	uint64_t used_frame = 0;
	// (tabla-gemela, KYTY_TABLA_GEMELA) Its shaders' hashes and start instance SGPR (0: not yet; another copy of the
	// same shaders at other addresses has the same), and the last state an adoption failed for, under twins_epoch.
	uint64_t twin_key = 0, twin_fail_state = 0, twin_fail_epoch = UINT64_MAX;
};

struct RenderExecutor::TableXpr {
	using Pair    = TablePair;
	using Variant = TableVariant;
	std::unordered_map<uint64_t, Pair, HashedKey> pairs;      // by shader addresses
	std::unordered_map<uint64_t, Pair, HashedKey> dispatches; // by the compute stage's registers (TableDispatchKey)
	// (tabla-gemela, KYTY_TABLA_GEMELA) Pairs that stored, by TablePair::twin_key: the last 4 pairs' keys in `pairs`
	// (looked up again at each use: a pair swept or reset is skipped). twins_epoch moves at each new entry.
	std::unordered_map<uint64_t, std::array<uint64_t, 4>, HashedKey> twins;
	uint64_t                                                         twins_epoch = 0;
	// (tabla-gemela compute, KYTY_TABLA_GEMELA_CS) Dispatch pairs that went the table way, by their code hash and dispatch
	// words (keys in `dispatches`), and the code hashes a special path of the normal path ever took (never adopted).
	std::unordered_map<uint64_t, std::array<uint64_t, 4>, HashedKey> twins_cs;
	std::unordered_set<uint64_t>                                     twins_cs_special;
	// Pairs no draw or dispatch used for PairKeepFrames leave (TableSweepPairs: every PairSweepFrames, past PairsKept):
	// they are keyed by the shaders' addresses, and a world change loaded its shaders elsewhere (~1000 new pairs, ~8 KB
	// each with their runs). Pairs do not move: a pointer stays valid until then, when every one held is dropped.
	static constexpr uint64_t PairSweepFrames = 600, PairKeepFrames = 3600;
	static constexpr size_t   PairsKept       = 2048;
	uint64_t                  pairs_swept     = 0;
	// The pairs found last, direct-mapped by key.
	static constexpr size_t PairCacheEntries = 4096; // (kyty_local_table_mru bit 1: else its first 256 only)
	std::array<std::pair<uint64_t, Pair*>, PairCacheEntries> pair_cache {};
	// The pair TableTry found last, by its key (consecutive draws mostly keep their shaders: no hash of the key, ~0.6% of
	// the render thread at 1-1 standing, nor lookup then).
	std::array<uint64_t, 3> found_key {};
	Pair*                   found_pair = nullptr;
	Pair*                   previous_dispatch = nullptr; // the pair of the last table dispatch (TablePrefetchNext)
	// The same for TableDispatch's dispatches (the main executor's own: its catalog), by TableDispatchWords.
	std::array<uint64_t, 4> found_dispatch_key {};
	Pair*                   found_dispatch = nullptr;
	uint64_t collected  = 0;                           // the frame unused image sets were last dropped
	// Moves when a pair is reset or a set leaves (sets are replaced): an executor reading this catalog drops its last
	// pair, state and set (RenderExecutor::m_catalog) when it moved since it saw it (seen_epoch, its own table's).
	uint64_t epoch = 0, seen_epoch = 0;
	// The next prepared draw of the pair under this state stores (TableStore); the frame's store requests so far.
	Pair*    store       = nullptr;
	uint64_t store_state = 0, store_frame = 0;
	uint32_t store_requests = 0;
	// (tiron1, KYTY_TIRON1=1) The render thread's time this frame from each granted store request to the end of its
	// TableStore (its normal-path draw and the store), and the time the last one was granted.
	int64_t tiron1_store_us = 0, tiron1_grant_ns = 0;
	// The draw's T#/S# words (the set's key) and pixel stage LOD statistics words; its runs' addresses.
	TableWords                           words;
	std::vector<uint32_t>                lod_stats;
	std::vector<uint64_t>                addresses;
	// 16 KiB guest pages seen mapped (direct-mapped by page), while the mapping epoch is the same.
	std::array<uint64_t, 256> mapped {};
	uint64_t                  mapping_epoch = UINT64_MAX;
	// The last table draw (TableContinue): its pair, the index of its variant and its draw state.
	Pair*                     last_pair    = nullptr;
	size_t                    last_variant = 0;
	const NativeXprDrawState* last_state   = nullptr;
	const TableImageSet*      last_set     = nullptr; // the set the last emission bound
	uint64_t                  images_epoch = 0;       // TextureCache::ImagesEpoch after it
	// The game buffer the last arguments came from, and the indices' by their address (each mesh has its own): used
	// again while no registration changed and the guest wrote none of its region (ObtainBuffer then returns the same
	// buffer; it streams CPU-dirty ranges).
	struct HeldBuffer {
		uint64_t begin = 0, end = 0, cpu_epoch = 0, registration = 0;
		Buffer*  buffer = nullptr;
	};
	HeldBuffer                   args;
	std::array<HeldBuffer, 8192> indices;
	// A V#'s buffer as the shaders read it (direct-mapped by the V#'s words, one cache line each): its device address
	// and size in dwords (0: none; clamped to the mappings), while no buffer covering its tracker regions was registered
	// or unregistered since `registration` (the registration epoch it was last proven at: a region stamped later moved
	// a buffer) and the guest wrote none of its range (the tracker regions' epoch, else the range's dirty pages). One
	// whose proof also needs the image starts and the mappings (formatted: an image may start at it; clamped: a mapping
	// may extend it) holds while `special` is the table's special generation (0: no such need). (Buffer registrations
	// anywhere used to drop them all: 3800 resolves a frame walking at 1-1, 1000 standing.)
	// One holding a copy in the table upload ring of a range the guest wrote (RingCopy, made or shared for the main
	// executor) has `registration` RingCopyMark | the observation epoch it is shared in and `cpu_epoch` the range's
	// tracker regions' epoch then: the use takes it as RingCopy's terms allow, without resolving the V# again.
	struct alignas(64) ResolvedBuffer {
		std::array<uint32_t, 4> words {};
		uint32_t                dwords = 0, special = 0;
		vk::DeviceAddress       device = 0;
		uint64_t                address = 0, size = 0, cpu_epoch = 0, registration = 0;
	};
	static constexpr uint64_t RingCopyMark = uint64_t {1} << 63u;
	// (held-gpu) Rangos de copias del anillo ya vistos sin pagina GPU-escrita, con BloquesChk::g_gpu_set_epoch de entonces
	// (sube cada vez que CUALQUIER pagina pasa a GPU-escrita, RegionManager::ChangeState): mientras no se mueva, el rango
	// sigue sin paginas GPU-escritas y IsRegionGpuModified (recorrido del tracker con candado) daria lo mismo.
	struct HeldGpuClean {
		uint64_t address = 0, size = 0, epoch = 0;
	};
	static constexpr size_t HeldGpuCleanEntries = 4096;
	std::array<HeldGpuClean, HeldGpuCleanEntries> held_gpu_clean {};
	static constexpr size_t           ResolvedEntries = 65536;
	std::unique_ptr<ResolvedBuffer[]> resolved = std::make_unique<ResolvedBuffer[]>(ResolvedEntries);
	// A copy in the table upload ring of a small range the guest wrote (TableBlocks reads such a range from a copy,
	// none held: the guest writes its pages unseen), direct-mapped by the range: the main executor's uses share it
	// while no point the guest could learn that GPU work ran at passed (PageManager::ObservationEpoch: until then the
	// guest writes nothing that work reads), in the same submission (`tick`: the ring keeps the copy for it), with
	// the range's tracker regions' epoch unchanged (`cpu_epoch`: it moves when pages become CPU-dirty, when the
	// emulator writes dirty pages, MemoryTracker::NoteHostWrite, and when GPU-written pages are given back) and no
	// page of it GPU-written at the use. A frame's constants are read by many draws: in the Latria spin ~2950 copies,
	// 11.8 MB a frame, before; ~1140 and 4.6 MB with the shared ones.
	struct RingCopy {
		uint64_t          address = 0, size = 0, observation = 0, tick = 0, cpu_epoch = 0;
		vk::DeviceAddress device = 0;
	};
	static constexpr size_t           RingCopies = 4096;
	std::unique_ptr<RingCopy[]>       ring_copies = std::make_unique<RingCopy[]>(RingCopies);
	// (bloques juntos, KYTY_BLOQUES_JUNTOS) Windows of whole 4 KiB pages copied once into the ring: a later range of
	// the same submission and observation epoch inside one, with the window's tracker epoch unchanged, takes the
	// window's copy at its offset (same capture point as RingCopy: translation). Also the census's recent copies.
	struct RingWindow {
		uint64_t          base = 0, size = 0, observation = 0, tick = 0, cpu_epoch = 0;
		vk::DeviceAddress device = 0;
		const uint8_t*    host   = nullptr;
	};
	static constexpr size_t RingWindows = 8;
	std::array<RingWindow, RingWindows> ring_windows {};
	uint32_t                            ring_window_next = 0;
	std::array<RingWindow, RingWindows> censo_windows {};
	uint32_t                            censo_next = 0;
	uint32_t                          special_generation = 1; // moves with the image starts and the mappings
	uint32_t                          special_mapping_generation = 1; // (bloques-esp) the generation of the last mapping move
	// Addresses no image starts at, each with the TextureCache::StartEpoch it was proven at (only an address gaining
	// its first image moves that epoch): TableBlocks asks the texture cache (a lock and a map lookup) again only then.
	static constexpr size_t                           NoImageStartEntries = 1024;
	std::array<std::pair<uint64_t, uint64_t>, NoImageStartEntries> no_image_start {};
	uint64_t                          resolved_start = UINT64_MAX, resolved_mapping = UINT64_MAX;
	// Each stage's V#s and their entries (TableGather), gathered for `gathered` (the pair of the draw or dispatch being
	// made, null once TableBlocks took them).
	std::array<std::vector<std::pair<std::array<uint32_t, 4>, ResolvedBuffer*>>, 2> entries;
	const TablePair*                                                                gathered = nullptr;
	// A written V#'s range clamped to the mappings, and (`image_checked`) that no image starts at it, while `special`
	// is the special generation (mappings and image starts as then): obtained as written at every use, its proofs
	// (a memory lock and a texture cache lock and lookup) once (direct-mapped by the words).
	// `memo`: the buffer the range was last obtained as written into (ObtainBuffer; the main executor, no speculation,
	// unformatted), good while the tick, the registration epoch, BufferCache::WrittenObtainEpoch and the range's CPU
	// modification epoch are those of that call: everything ObtainBuffer would do over it then is done (its pages
	// GPU-owned and the range in the GPU-modified set, its feedback invalidated, its write noted for this tick, the
	// readbacks over it drained) or would find the same (the buffer). A run of dispatches of one shader writes the same
	// ~7 V#s each; at the dragon's path those ~10 000 second lookups a frame were 5 % of the render thread.
	struct WrittenRange {
		std::array<uint32_t, 4> words {};
		uint32_t                special = 0;
		bool                    image_checked = false;
		bool                    memo = false;
		uint64_t                address = 0, size = 0;
		vk::DeviceAddress       device = 0;
		BufferId                owner {};
		const Buffer*           owner_buffer = nullptr;
		uint64_t                tick = 0, registration = 0, obtain_epoch = 0, cpu_epoch = 0;
	};
	// (memo-escritos) Se queda en 1024: 4096 ya se probo y se retiro (bloques-sub.h: expulsadas vivas 18-20/fot, log
	// 20261128-205626-998); la linea [memo-escritos] dice si las pruebas rehechas son colisiones o palabras nuevas.
	static constexpr size_t                WrittenEntries = 1024;
	std::array<WrittenRange, WrittenEntries> written;
	// (trad1b, KYTY_TRAD1; local/trad1.h) A written range's last full ObtainBuffer (the main executor, no speculation,
	// unformatted), keyed by the range itself (its clamped address and size: what ObtainBuffer is asked), not by the
	// V#'s words or their entry: kept across the special generation's moves (mappings, image starts) and across V#s
	// whose other words differ. While its registration epoch stands, its buffer is live and no GPU-written byte of its
	// tracker regions was given back since `coverage`, a use in another tick only renotes the write. 2-way by the range,
	// the older way replaced; allocated at the first use with KYTY_TRAD1 on.
	struct Trad1Range {
		uint64_t          address = 0, size = 0;
		vk::DeviceAddress device = 0;
		BufferId          owner {};
		const Buffer*     owner_buffer = nullptr;
		uint64_t          registration = 0, coverage = 0, used = 0;
	};
	static constexpr size_t       Trad1Sets = 4096;
	std::unique_ptr<Trad1Range[]> trad1_ranges;
	uint64_t                      trad1_clock = 0;
	// The entry of [address, address + size): the way that holds it, else the one to replace (address 0 there).
	Trad1Range& Trad1Find(uint64_t address, uint64_t size) {
		// (trad1-prueba, KYTY_TRAD1_PRUEBA) 4 vias x 16384 conjuntos; apagado: las 2 vias x 4096 de antes.
		if (trad1_ranges == nullptr) trad1_ranges = std::make_unique<Trad1Range[]>(4 * Trad1Sets * 4);
		if (weave_trad1.load(std::memory_order_relaxed) == nullptr) weave_trad1.store(trad1_ranges.get(), std::memory_order_release); // [MT-WEAVE]
		const auto mix = ((address >> 2u) ^ (size * 0x9e3779b97f4a7c15ull)) * 0xbf58476d1ce4e5b9ull;
		if (Trad1Prueba::Active()) {
			auto* way = &trad1_ranges[4 * (mix >> 50u)];
			Trad1Range* old = &way[0];
			for (int i = 0; i < 4; ++i) {
				if (way[i].address == address && way[i].size == size) return way[i];
				if (way[i].used < old->used) old = &way[i];
			}
			return *old;
		}
		const auto set = mix >> 52u;
		auto*      way = &trad1_ranges[2 * set];
		if (way[0].address == address && way[0].size == size) return way[0];
		if (way[1].address == address && way[1].size == size) return way[1];
		return way[0].used <= way[1].used ? way[0] : way[1];
	}
	// (int-weave2-b2) Las entradas trad1 publicadas para los workers del weave (solo lectura; Trad1Peek). // [MT-WEAVE]
	std::atomic<Trad1Range*> weave_trad1 {nullptr}; // [MT-WEAVE]
	// (int-weave2-b2) Escrituras de la serie a las entradas trad1: relajadas atomicas (los workers las leen igual; en x86 // [MT-WEAVE]
	// es el mismo mov). Campo a campo; la direccion la ultima. // [MT-WEAVE]
	template <class T> static void T1St(T& campo, T v) noexcept { std::atomic_ref<T>(campo).store(v, std::memory_order_relaxed); } // [MT-WEAVE]
	static void Trad1Store(Trad1Range& r, const Trad1Range& v) noexcept { // [MT-WEAVE]
		T1St(r.size, v.size), T1St(r.device, v.device), T1St(r.owner.index, v.owner.index), T1St(r.owner.generation, v.owner.generation); // [MT-WEAVE]
		T1St(r.owner_buffer, v.owner_buffer), T1St(r.registration, v.registration), T1St(r.coverage, v.coverage), T1St(r.used, v.used); // [MT-WEAVE]
		T1St(r.address, v.address); // [MT-WEAVE]
	} // [MT-WEAVE]
	[[nodiscard]] const Trad1Range* Trad1Peek(uint64_t address, uint64_t size) const { // [MT-WEAVE] (como Trad1Find, sin escribir)
		const Trad1Range* r = weave_trad1.load(std::memory_order_acquire); // [MT-WEAVE]
		if (r == nullptr) return nullptr; // [MT-WEAVE]
		const auto mix = ((address >> 2u) ^ (size * 0x9e3779b97f4a7c15ull)) * 0xbf58476d1ce4e5b9ull; // [MT-WEAVE]
		const bool cuatro = Trad1Prueba::Active(); // [MT-WEAVE]
		const auto* way = cuatro ? &r[4 * (mix >> 50u)] : &r[2 * (mix >> 52u)]; // [MT-WEAVE]
		for (int i = 0; i < (cuatro ? 4 : 2); ++i) // [MT-WEAVE]
			if (std::atomic_ref<uint64_t>(const_cast<uint64_t&>(way[i].address)).load(std::memory_order_relaxed) == address) return &way[i]; // [MT-WEAVE]
		return nullptr; // [MT-WEAVE]
	} // [MT-WEAVE]
	// The draw's blocks (per stage): its slots (IR::TablePlan::BlockDwords), then its buffers.
	std::array<std::vector<uint32_t>, 2> blocks;
	// An indirect image's candidates for the draw or dispatch being made (per stage), in the order its set binds them
	// (TableEvaluate: the set's key; TableResolveSet), and the enumeration's scratch.
	std::array<std::vector<ShaderRecompiler::IR::DescriptorValue>, 2> indirect;
	ShaderRecompiler::IR::AddressProbeCandidates                      probe;
};

// The pair's programs and what was made for them leave (its shaders changed, or a V#'s format did:
// TablePair::portable); the next draw or dispatch compiles them again.
void RenderExecutor::TableReset(TablePair& pair) {
	auto& table = *m_table_xpr;
	EXIT_IF(Role() != 0);
	TrustedDepth::Forget(); // (trust1: its entries name the pair's programs and variants)
	if (Weave::Active()) Weave::NoteFreed(&pair); // [MT-WEAVE] (DSW: rehecho en su sitio; lo que un worker guardo de el se va)
	if (Weave::Active()) for (auto& [words, set]: pair.sets) Weave::NoteFreed(set.get()); // [MT-WEAVE]
	for (auto& [words, set]: pair.sets) NativeXprRetireSet(set->pool, set->set);
	if (table.store == &pair) table.store = nullptr;
	if (table.last_pair == &pair) table.last_pair = nullptr;
	table.last_set = nullptr;
	++table.epoch;
	// (The key's start instance SGPR too: without it every later draw of the pair failed TableTry's key check.)
	pair = {.vs = pair.vs, .ps = pair.ps, .gs = pair.gs, .start_instance = pair.start_instance, .generation = pair.generation,
	        .sightings = pair.sightings, .portable = pair.portable};
}

// Draw states left (NativeXprSweepStates): the last table draw's and the image sets' transits under one are forgotten,
// and the executors reading this catalog drop what they hold of it (epoch).
void RenderExecutor::TableForgetStates() {
	auto* table = m_table_xpr.get();
	if (table == nullptr) return;
	TrustedDepth::Forget(); // (trust1: its entries name draw states)
	table->last_pair  = nullptr;
	table->last_state = nullptr;
	table->last_set   = nullptr;
	++table->epoch;
	for (auto* pairs: {&table->pairs, &table->dispatches})
		for (auto& [key, pair]: *pairs)
			for (auto& [words, set]: pair.sets)
				if (set->transit_state != nullptr) {
					set->transit_state = nullptr;
					set->transit_epoch = UINT64_MAX;
				}
}

// The pairs and dispatches no draw or dispatch looked up for PairKeepFrames leave, their image sets retired. Every
// pointer to a pair goes too: the lookups' (pair_cache, found_*), the last draw's and dispatch's, the store request,
// the gather and the prefetch chain (next). Only the catalog's owner, with no executor reading its catalog, and only at
// the start of a table draw or dispatch (no pair is held then).
void RenderExecutor::TableSweepPairs() {
	auto* table = m_table_xpr.get();
	if (table == nullptr || Role() != 0) return;
	const auto frame = m_context.FrameNumber();
	if (frame - table->pairs_swept < TableXpr::PairSweepFrames) return;
	table->pairs_swept = frame;
	if (m_catalog_readers.load(std::memory_order_relaxed) != 0 ||
	    table->pairs.size() + table->dispatches.size() <= TableXpr::PairsKept)
		return;
	const auto   write  = CatalogWrite();
	const size_t before = table->pairs.size() + table->dispatches.size();
	for (auto* pairs: {&table->pairs, &table->dispatches})
		std::erase_if(*pairs, [&](auto& item) {
			auto& pair = item.second;
			// (A translation or compile it waits for keeps it.)
			if (pair.used_frame + TableXpr::PairKeepFrames >= frame || pair.waiting) return false;
			if (Weave::Active()) for (auto& [words, set]: pair.sets) Weave::NoteFreed(set.get()); // [MT-WEAVE] (DSW)
			if (Weave::Active()) Weave::NoteFreed(&pair); // [MT-WEAVE]
			for (auto& [words, set]: pair.sets) NativeXprRetireSet(set->pool, set->set);
			return true;
		});
	const size_t after = table->pairs.size() + table->dispatches.size();
	if (after == before) return;
	TrustedDepth::Forget(); // (trust1: its entries name pairs)
	table->pair_cache         = {};
	table->found_key          = {};
	table->found_pair         = nullptr;
	table->found_dispatch_key = {};
	table->found_dispatch     = nullptr;
	table->previous_dispatch  = nullptr;
	table->store              = nullptr;
	table->gathered           = nullptr;
	table->last_pair          = nullptr;
	table->last_state         = nullptr;
	table->last_set           = nullptr;
	++table->epoch;
	for (auto* pairs: {&table->pairs, &table->dispatches})
		for (auto& [key, pair]: *pairs) pair.next = nullptr;
	if (SlowLog::HitchThreshold() > 0.0)
		std::printf("[tsc %llu] table pairs %zu -> %zu\n", static_cast<unsigned long long>(__rdtsc()), before, after);
}

RenderExecutor::TableXpr& RenderExecutor::OwnTable() {
	if (!m_table_xpr) m_table_xpr = std::make_shared<TableXpr>();
	return *m_table_xpr;
}

// What this executor held of another's catalog (its last pair, state and set), dropped when the owner reset a pair or
// let a set go since.
void RenderExecutor::DropStaleCatalog() {
	auto* catalog = CatalogTable();
	auto& table   = OwnTable();
	if (Role() == 0 || catalog == nullptr || catalog->epoch == table.seen_epoch) return;
	table.seen_epoch = catalog->epoch;
	table.last_pair  = nullptr;
	table.last_state = nullptr;
	table.last_set   = nullptr;
	// (mh-pipelines) The reader's memos of the owner's pairs (TableTry, TableDispatch).
	table.found_key          = {};
	table.found_pair         = nullptr;
	table.found_dispatch_key = {};
	table.found_dispatch     = nullptr;
}

// A table draw's or dispatch's pair: each draw's pair is another, cold, object and its evaluation
// walks a dozen arrays one after the other (runs, operands, V# words, constants, the last image set's words). Their
// lines are asked for once the pair is known (its own lines first: the vectors' headers), so the misses overlap the
// checks before the evaluation instead of following each other (1-1 spin, per call: table draw path 1.78 -> 1.68 us,
// table dispatch path 2.96 -> 2.86 us).
template <typename Pair>
static void TablePrefetchPair(const Pair& pair) {
	for (size_t line = 0; line < sizeof(Pair); line += 64) __builtin_prefetch(reinterpret_cast<const char*>(&pair) + line);
}
template <typename Pair, typename Set>
static void TablePrefetchArrays(const Pair& pair, const Set* set) {
	const auto lines = [](const auto& items) {
		const auto* at    = reinterpret_cast<const char*>(items.data());
		const auto  bytes = std::min<size_t>(items.size() * sizeof(*items.data()), 256);
		for (size_t offset = 0; offset < bytes; offset += 64) __builtin_prefetch(at + offset);
	};
	for (uint32_t offset = 0; offset < std::min<uint32_t>(pair.packed_bytes, 2048); offset += 64)
		__builtin_prefetch(pair.packed_at + offset);
	for (uint32_t st = 0; st < 2 && pair.programs[st] != nullptr; ++st) {
		lines(pair.programs[st]->table_plan.buffers); // (TableBlocks' plan and resource flags of each V#)
		lines(pair.programs[st]->info.buffers);
	}
	if (set != nullptr) {
		__builtin_prefetch(set);
		lines(set->words);
	}
}

// A frame's dispatches come in much the same order frame after frame (the culling chain's ~1000 of a few hundred
// programs): the pair that followed this one's last dispatch is noted, and the pairs of the next two dispatches expected
// load while this one is made, in two steps (each line a load reads is in by then: the next pair's arrays from its own
// lines, which the dispatch before asked for, and the pair after it, whose lines the next one's arrays need). Their
// lines were cold at each use: TablePrefetchPair asks for them only once the pair is found, ~0.1 us before the first
// read. Census per call, 1-1 standing and Latria (2 boots x 2 rounds each): async-queue table dispatches 1.76 -> 1.70
// and 2.06 -> 2.00 us (their evaluation -9%), graphics-queue ones -4%. (For draws, whose successors vary more, the
// same cost +3% a draw.)
template <typename Pair>
static void TablePrefetchNext(Pair*& previous, Pair& pair) {
	if (previous != nullptr && previous != &pair && previous->next != &pair) previous->next = &pair; // (tej-lagmedida)
	previous = &pair;
	auto* const next = pair.next;
	if (next == nullptr || next == &pair) return;
	using Set = std::remove_pointer_t<std::remove_cvref_t<decltype(next->last_set[0])>>;
	TablePrefetchArrays(*next, static_cast<const Set*>(nullptr));
	__builtin_prefetch(next->last_set[0]);
	if (auto* const after = next->next; after != nullptr && after != &pair && after != next) TablePrefetchPair(*after);
}

// (tabla-gemela, KYTY_TABLA_GEMELA) A pair with its programs, noted under their hashes and its start instance SGPR (the
// same as another copy of those shaders at other addresses has): its variants are the twin a new copy adopts (TableTry).
template <typename Table, typename Pair>
static void TableTwinNote(Table& table, Pair& pair) {
	if (!TablaGemela::On() || pair.programs[0] == nullptr) return;
	const auto key = TablaGemela::TwinKey(pair.programs[0]->shader_hash, 0,
	                                      pair.programs[1] != nullptr ? pair.programs[1]->shader_hash : 0, pair.start_instance);
	if (pair.twin_key == key) return;
	pair.twin_key = key;
	const std::array<uint64_t, 3> words {pair.vs, pair.ps, static_cast<uint32_t>(pair.start_instance)};
	const auto                    hash = XXH3_64bits(words.data(), sizeof(words));
	if (table.twins.size() >= 65536) table.twins.clear();
	auto& slots = table.twins[key];
	if (std::ranges::find(slots, hash) != slots.end()) return;
	for (size_t i = slots.size() - 1; i > 0; --i) slots[i] = slots[i - 1];
	slots[0] = hash;
	++table.twins_epoch;
}

// (traslado weave parte 1) Las piezas de politica del weave. Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): // [MT-WEAVE]
// weave-draw.inc (la instanciacion Worker del camino de tabla). Su include necesita lo de render.h (WeaveScratch...), // [MT-WEAVE]
// que trae la parte 2 (tr-render). // [MT-WEAVE]
#include "weave-draw.inc" // [MT-WEAVE]
#include "weave-tabla-worker.h" // [MT-WEAVE] (int-traslado-worker: la busqueda del worker, compartida con la simulacion)
// (int-traslado-worker) La instanciacion del worker del weave (Weave::Worker), apartada de la de nuestro MT (Mt::TablaPol::Politica::Worker). // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
inline constexpr bool kWeaveWorker = std::is_same_v<Pol, Weave::Worker>; // [MT-WEAVE]
 // [MT-WEAVE]
RenderExecutor::TableResult RenderExecutor::TableTry(CommandBuffer& buffer, std::span<const uint64_t> commands, // [MT-WEAVE]
                                                     uint64_t index_base, uint64_t index_bytes, // [MT-WEAVE]
                                                     vk::IndexType index_type, const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	return TableTryT<Mt::TablaPol::Politica::Serie>(buffer, commands, index_base, index_bytes, index_type, direct); // [MT-WEAVE]
} // [MT-WEAVE]
// (traslado weave parte 1) Pol::worker: un worker del weave no barre pares, no cuenta censo, no pide stores ni adopta gemelas; adjuntos y draw por su grabacion aparte. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), table-xpr.inc TableTry<Weave::Worker>: con Serie el cuerpo es el de antes. // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
RenderExecutor::TableResult RenderExecutor::TableTryT(CommandBuffer& buffer, std::span<const uint64_t> commands, // [MT-WEAVE]
                                                      uint64_t index_base, uint64_t index_bytes, // [MT-WEAVE]
                                                      vk::IndexType index_type, const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DevList1454/KytyPS5-DSW (GPL-2) table-xpr.inc TableTry<Weave::Worker>, ganchos // [MT-WEAVE]
	// H1-H14, en nuestras estructuras. Corre en el executor del hilo de GPU (Role() 0): la tabla, el ultimo estado y las // [MT-WEAVE]
	// claves son los de WeaveHere(); los pares y los estados del executor solo se leen, bajo CatalogRead (la serie los // [MT-WEAVE]
	// cambia bajo CatalogWrite; lo que libera lo anota, Weave::NoteFreed, y el worker olvida lo que guardaba de ello). // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		auto&      scratch      = WeaveHere(); // [MT-WEAVE]
		auto&      table        = scratch.table; // H1 (TableOf<P>) // [MT-WEAVE]
		auto&      common       = OwnTable();    // H1 (los pares del executor: solo leidos) // [MT-WEAVE]
		const auto catalog_read = CatalogRead(); // [MT-WEAVE]
		if (const auto freed = Weave::FreedClock(); freed != scratch.freed_seen) { // [MT-WEAVE]
			scratch.ForgetObjects(); // [MT-WEAVE]
			scratch.freed_seen = freed; // [MT-WEAVE]
		} // [MT-WEAVE]
		// H2: sin TableSweepPairs. H3: las claves y el estado hallado, los del worker (scratch). // [MT-WEAVE]
		WeaveMiss(Weave::Miss::Pair); // H4 // [MT-WEAVE]
		const auto& sh = buffer.GetShaders(); // [MT-WEAVE]
		const auto& vs = sh.GetVs(); // [MT-WEAVE]
		if (vs.es_regs.data_addr == 0 || vs.ls_regs.data_addr != 0 || vs.hs_regs.data_addr != 0) return TableResult::Native; // [MT-WEAVE]
		const auto vs_address = vs.es_regs.data_addr, ps_address = sh.GetPs().ps_regs.data_addr; // [MT-WEAVE]
		const std::array<uint64_t, 3> pair_key {vs_address, ps_address, static_cast<uint32_t>(vs.start_instance_user_sgpr)}; // [MT-WEAVE]
		// H5-H14, la busqueda compartida con la simulacion (weave-tabla-worker.h): pares y estados del executor const. // [MT-WEAVE]
		const auto prove = [&](const TablePair& pair) { // [MT-WEAVE]
			uint64_t vs_hash = 0, ps_hash = 0; // [MT-WEAVE]
			return ShaderHashAtNoFault(vs_address, vs_hash) && vs_hash == pair.programs[0]->shader_hash && // [MT-WEAVE]
			       (pair.programs[1] == nullptr || // [MT-WEAVE]
			        (ShaderHashAtNoFault(ps_address, ps_hash) && ps_hash == pair.programs[1]->shader_hash)); // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto& pairs  = std::as_const(common.pairs); // [MT-WEAVE]
		const auto& states = std::as_const(m_native_xpr->states); // [MT-WEAVE]
		WeaveTabla::Hallado<TablePair, NativeXprDrawState> found; // [MT-WEAVE]
		const auto paso = WeaveTabla::Busca(table, pairs, states, scratch, pair_key, XXH3_64bits(pair_key.data(), sizeof(pair_key)), // [MT-WEAVE]
		                                    (kyty_local_table_mru.load(std::memory_order_relaxed) & 1u) != 0 ? TableXpr::PairCacheEntries : 256, // [MT-WEAVE]
		                                    ShaderMapGeneration(), prove, found); // [MT-WEAVE]
		if (paso != WeaveTabla::Paso::Ok) { // [MT-WEAVE]
			if (paso == WeaveTabla::Paso::Variante) Weave::Cuenta(Weave::g_var_why, static_cast<Weave::VarWhy>(found.var_why)); // [MT-WEAVE] ([weave-set])
			WeaveMiss(paso == WeaveTabla::Paso::Variante ? Weave::Miss::Variant // [MT-WEAVE]
			          : paso == WeaveTabla::Paso::Estado ? Weave::Miss::State // [MT-WEAVE]
			          : paso == WeaveTabla::Paso::Shaders ? Weave::Miss::Shaders // [MT-WEAVE]
			                                               : Weave::Miss::Pair); // [MT-WEAVE]
			return TableResult::Native; // [MT-WEAVE]
		} // [MT-WEAVE]
		if (found.proved != 0) WeaveParcel().result->made.back().pair_proved = found.proved; // [MT-WEAVE]
		// (TableDrawT toma TablePair&/TableVariant&: no escribe en ellos bajo Weave::Worker, ganchos H37-H57.) // [MT-WEAVE]
		auto&       pair       = const_cast<TablePair&>(*found.pair); // [MT-WEAVE]
		auto&       variant    = pair.variants[found.variant]; // [MT-WEAVE]
		const auto& draw_state = *found.state; // [MT-WEAVE]
		if (!scratch.TargetsCurrent(*this, draw_state)) return TableResult::Native; // (TableTargetsCurrent<P>) // [MT-WEAVE]
		return TableDrawT<Pol>(buffer, pair, variant, draw_state, commands, index_base, index_bytes, index_type, direct); // [MT-WEAVE]
	} // [MT-WEAVE]
	const MedirFases::Scope medir_fases(MedirFases::KDraw, LiveCensus::g_render); // (medir-fases, KYTY_MEDIR_FASES)
	auto& table = OwnTable();
	Tiron1::t_no_native_store = false; // (tiron1: set below only for a pair waiting for its store)
	if (TablaGemela::OnCs() && Role() == 0) TablaGemela::CsNormalEnd(); // (tabla-gemela compute: a learning dispatch ended)
	// (cine1) A store request whose granted draw never reached TableStore (the draw left ExecutePreparedDraw early,
	// or drew the flip composite) is dropped here, at the next draw: it no longer waits for a later, unrelated draw's
	// TableStore, which consumed it (the pair and state did not match: the body returned at once) and charged the whole
	// time in between to the store (opening cinematic, logs 20261124-074027-854 / -082011-604: "draw normal del store"
	// 8.7 ms a store, 286 bodies of which 257 returned at once).
	if (Role() == 0 && table.store != nullptr) {
		table.store           = nullptr;
		table.tiron1_grant_ns = 0;
	}
	if (LiveCensus::Mdraw::Active() && Role() == 0) LiveCensus::Mdraw::t_entry = __rdtsc(); // (mdraw C0: the call's clock)
	// (Another executor's catalog is read under its lock.)
	std::shared_lock<CatalogMutex> catalog_read;
	if (Role() != 0) catalog_read = CatalogRead();
	DropStaleCatalog();
	if constexpr (!Pol::worker) // [MT-WEAVE]
	TableSweepPairs();
	TableCensus<Pol> census(LiveCensus::DrawPhase, 0x7ab1e, 0); // census: the table path's phases (b) // [MT-WEAVE]
	// (thread1, KYTY_RENDER_STATS: the pair, variant and draw state lookups, up to TableDraw.)
	std::optional<LiveCensus::StatScope> stat_lookup;
	stat_lookup.emplace(0, 15);
	auto*       catalog = CatalogTable();
	auto&       cache   = *m_native_xpr;
	const auto& sh      = buffer.GetShaders();
	const auto& vs      = sh.GetVs();
	// The vertex program is the ES stage's (ShaderGetInputInfoVS), without tessellation.
	if (vs.es_regs.data_addr == 0 || vs.ls_regs.data_addr != 0 || vs.hs_regs.data_addr != 0)
		return Spec::Refuse("table: stages"), TableResult::Native;
	const auto frame      = m_context.FrameNumber();
	const auto vs_address = vs.es_regs.data_addr, ps_address = sh.GetPs().ps_regs.data_addr;
	const std::array<uint64_t, 3> pair_key {vs_address, ps_address, static_cast<uint32_t>(vs.start_instance_user_sgpr)};
	auto* own   = Role() != 0 ? nullptr : &table.pairs;
	// (mh-pipelines) A reader of another executor's catalog (a translation thread, Role() != 0) keeps its own memo of the
	// pair found last, in its own table: the pair is a node of the owner's map (it never moves; the owner's sweep waits
	// for no reader and its resets keep the node), and DropStaleCatalog clears the memo when the owner's epoch moved.
	auto* known = table.found_key == pair_key ? table.found_pair : nullptr;
	if (known == nullptr) {
		const auto pair_hash = XXH3_64bits(pair_key.data(), sizeof(pair_key));
		// (Another executor's catalog: what it learned, none of it made here.)
		const auto found = catalog == nullptr || Role() == 0 ? decltype(catalog->pairs.end()) {} : catalog->pairs.find(pair_hash);
		if (Role() != 0 && (catalog == nullptr || found == catalog->pairs.end())) return Spec::Refuse("table store"), TableResult::Native;
		// (A frame's draws use ~600 pairs at 1-1: 256 entries missed often, each a cold map bucket and node.)
		const auto entries = (kyty_local_table_mru.load(std::memory_order_relaxed) & 1u) != 0 ? TableXpr::PairCacheEntries : 256;
		auto&      cached  = table.pair_cache[pair_hash & (entries - 1)];
		known        = own != nullptr && cached.first == pair_hash ? cached.second : nullptr;
		if (known == nullptr) {
			auto it = own != nullptr ? own->find(pair_hash) : found;
			if (own != nullptr && it == own->end()) {
				const auto write    = CatalogWrite();
				it                  = own->try_emplace(pair_hash).first;
				auto& fresh         = it->second;
				fresh.vs            = vs_address;
				fresh.ps            = ps_address;
				fresh.start_instance = vs.start_instance_user_sgpr;
				fresh.gs             = vs.gs_regs.data_addr; // (tabla-gemela)
			}
			known = &it->second;
			if (own != nullptr) cached = {pair_hash, known};
		}
		table.found_key  = pair_key; // (mh-pipelines: the reader's own memo too)
		table.found_pair = known;
	}
	auto& pair = *known;
	TablePrefetchPair(pair);
	if constexpr (!Pol::worker) // [MT-WEAVE]
	if (Role() == 0) pair.used_frame = frame;
	if (pair.vs != vs_address || pair.ps != ps_address || pair.start_instance != vs.start_instance_user_sgpr)
		return Spec::Refuse("table: pair key"), TableResult::Native;
	if (const auto generation = ShaderMapGeneration(); generation != pair.generation[Role()]) {
		if (pair.programs[0] != nullptr &&
		    (ShaderHashAt(vs_address) != pair.programs[0]->shader_hash ||
		     (pair.programs[1] != nullptr && ShaderHashAt(ps_address) != pair.programs[1]->shader_hash))) {
			if (Role() != 0) return Spec::Refuse("table: shaders changed"), TableResult::Native;
			const auto write = CatalogWrite();
			pair.portable    = {};
			TableReset(pair);
		}
		std::atomic_ref<uint64_t>(pair.generation[Role()]).store(generation, std::memory_order_relaxed); // [MT-WEAVE] (el worker del weave la lee con atomic_ref; en x86 el mismo mov)
	}
	if (pair.respecialize) {
		if (Role() != 0) return Spec::Refuse("table: shaders changed"), TableResult::Native;
		const auto write = CatalogWrite();
		TableReset(pair);
	}
	if (pair.refused) {
		if (Huecos::Pair() && Spec::Current() != nullptr) Huecos::g_top_pair.Note(pair.vs, pair.ps); // (huecos PAIR, medida)
		return Spec::Refuse("table: pair refused"), TableResult::Native;
	}
	// KYTY_FRAMEGEN: the frame's first G-buffer draw goes the normal way (or a native record's), whose hook reads the
	// camera from its constants (a speculation's thread leaves them all to the GPU thread's).
	if (FrameGen::Enabled() && pair.programs[0] != nullptr &&
	    FrameGen::IsGbufferVertexShader(pair.programs[0]->shader_hash) && (Role() != 0 || FrameGen::WantsCamera()))
		return Spec::Refuse("table: frame generation camera"), TableResult::Native;
	// A store at most once a frame per pair and draw state, within the frame's budget (kyty_local_table_store_budget):
	// while its programs and pipeline compile, the pair's draws take the normal path (Deferred). (Once a frame per pair
	// kept its other states' draws on the native path, storing native records, until a later frame.) Those draws
	// stored native records too, which the table variant replaced a frame or two later: 100-230 a slow frame walking
	// into new parts of Boletarian Palace 1-3 (each traced and sorted, ~3 ms of the frame).
	// (tiron1, KYTY_TIRON1=1) A pair waiting for its store: its draw takes the native record it has (a miss draws the
	// normal way, as Deferred), and stores none (native-xpr.inc NativeXprTry): the table variant replaces it soon.
	const bool tiron1        = Tiron1::On();
	const auto tiron1_wait   = [&] {
		LiveCounters::Add(LiveCounters::TableStoreDeferred);
		Tiron1::t_no_native_store = true;
		Tiron1::g_native_kept.fetch_add(1, std::memory_order_relaxed);
		return TableResult::Native;
	};
	// (KYTY_STORE_SIN_DRAW) The store made here from the seed a normal draw left (StoreSinDraw, native-xpr.inc):
	// true when done (or waiting for its programs/pipeline, or refused), the draw then takes its native record.
	// (0: no seed, the normal way; 1: done; 2: the frame's time cap reached, the draw waits.)
	const auto seed_store = [&]() -> int {
		static uint64_t cap_frame = 0;
		static int64_t  cap_used  = 0;
		if (cap_frame != frame) cap_frame = frame, cap_used = 0;
		const auto pair_key = StoreSinDraw::PairKey(pair.vs, pair.ps, static_cast<uint64_t>(pair.start_instance));
		auto       seed     = StoreSinDraw::Copy(
            StoreSinDraw::Key(pair.vs, pair.ps, static_cast<uint64_t>(pair.start_instance), cache.state_key));
		if (!seed) {
			StoreSinDraw::g_no_seed.fetch_add(1, std::memory_order_relaxed);
			StoreSinDraw::Classify(pair_key, cache.state_key);
			return 0;
		}
		{
			const auto& states = Catalog().NativeXprState().states;
			if (states.find(cache.state_key) == states.end())
				return StoreSinDraw::g_no_state.fetch_add(1, std::memory_order_relaxed), 0;
		}
		if (cap_used >= StoreSinDraw::CapUs()) return StoreSinDraw::g_capped.fetch_add(1, std::memory_order_relaxed), 2;
		struct Done {
			int64_t  begin;
			int64_t& used;
			~Done() {
				const auto us = (Tiron1::NowNs() - begin) / 1000;
				StoreSinDraw::g_done.fetch_add(1, std::memory_order_relaxed);
				if (us > 0 && us <= 1000000) {
					used += us;
					StoreSinDraw::g_done_us.fetch_add(static_cast<uint64_t>(us), std::memory_order_relaxed);
				}
			}
		} done {Tiron1::NowNs(), cap_used};
		auto&       pipelines = m_context.GetPipelineCache();
		const auto& sh        = buffer.GetShaders();
		const auto& ctx       = buffer.GetRegisters();
		auto&       st        = seed->state;
		std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX> mapping {};
		for (uint32_t i = 0; i < st.color_count; i++) mapping[st.color_info[i].target_slot] = st.color_info[i].export_mapping;
		st.programs = pipelines.GetGraphicsPrograms(sh.GetVs(), sh.GetPs(), ctx.GetShaderRegisters(), ctx, buffer.GetUserConfig(),
		                                            mapping, st.ps_active, st.vs_input_info, st.ps_input_info, true, pair.portable);
		if (pipelines.TablePending()) {
			pair.waiting = pipelines.TableWaiting(); // (the pair stores again once it is done)
			return 1;
		}
		const auto* vertex = st.vs_input_info.stage.program;
		const auto* pixel  = st.ps_active ? st.ps_input_info.stage.program : nullptr;
		const auto  refuse = [&](const char* reason) {
			static std::atomic<uint32_t> reports {0};
			if (reports.fetch_add(1, std::memory_order_relaxed) < 64)
				std::printf("Table: VS 0x%llx PS 0x%llx refused: %s (store-sin-draw)\n", static_cast<unsigned long long>(pair.vs),
				            static_cast<unsigned long long>(pair.ps), reason);
			const auto write = CatalogWrite();
			pair.refused     = true;
			return 1;
		};
		if (!st.programs.vertex || vertex == nullptr || !vertex->table_mode) return refuse("no table mode vertex program");
		if (vertex->stage != ShaderType::Vertex) return refuse("not a vertex program");
		if (st.ps_active && (!st.programs.pixel || pixel == nullptr || !pixel->table_mode))
			return refuse("no table mode pixel program");
		const std::array<const ShaderRecompiler::IR::CompiledShaderInfo*, 2> programs {vertex, pixel};
		if (pair.programs[0] == nullptr) {
			const auto write = CatalogWrite();
			pair.programs    = programs;
			TableRuns(pair);
		} else if (pair.programs != programs) {
			const auto write = CatalogWrite();
			const auto found = std::ranges::find(pair.variants, cache.state_key, &TableXpr::Variant::state);
			if (found == pair.variants.end()) pair.variants.push_back({.state = cache.state_key, .refused = true});
			return 1;
		}
		const auto* pipeline = pipelines.TryCreateGraphicsPipeline(
		    std::span {st.color_info, st.color_count}, st.depth_info, st.vs_input_info, buffer,
		    st.ps_active ? &st.ps_input_info : nullptr, seed->topology, seed->restart, st.programs.vertex, st.programs.pixel, true);
		if (pipeline == nullptr) pair.waiting = pipelines.PipelineWaiting();
		{
			const auto write   = CatalogWrite();
			auto       variant = std::ranges::find(pair.variants, cache.state_key, &TableXpr::Variant::state);
			if (variant == pair.variants.end()) variant = pair.variants.insert(variant, {.state = cache.state_key});
			variant->pipeline       = pipeline;
			variant->mapping        = mapping;
			variant->fetch_embedded = st.vs_input_info.fetch_embedded;
			// (store-reintento) Asked for again once compiled (TableTry), not by a second store.
			variant->retries = 0;
			if (pipeline == nullptr && StoreReintento::On())
				variant->retry = std::make_shared<std::function<const PipelineCache::Pipeline*(CommandBuffer&)>>(
				    [this, s = st, topology = seed->topology, restart = seed->restart](CommandBuffer& command) {
					    return static_cast<const PipelineCache::Pipeline*>(m_context.GetPipelineCache().TryCreateGraphicsPipeline(
					        std::span<const RenderColorInfo> {s.color_info, s.color_count}, s.depth_info, s.vs_input_info, command,
					        s.ps_active ? &s.ps_input_info : nullptr, topology, restart, s.programs.vertex, s.programs.pixel, true));
				    });
			else
				variant->retry.reset();
			TableTwinNote(table, pair); // (tabla-gemela)
		}
		if (pixel != nullptr && FrameGen::RtWaterIsWaterPs(pixel->shader_hash) && st.color_count >= 1)
			FrameGen::RtWaterNoteState(vertex->shader_hash, pixel->shader_hash, st.color_count,
			                           st.depth_info.image_id ? st.depth_info.desc.info.extent.width : 0,
			                           st.depth_info.depth_write_enable, static_cast<int>(seed->topology));
		return 1;
	};
	// (KYTY_STORE_SIN_DRAW) The 5 s line: stores without a draw against the normal ones (tiron1's counters: their cost
	// less the store body is the normal-path draw), in us a frame of the render thread before and after.
	const auto seed_line = [&] {
		static int64_t  last_ns    = 0;
		static uint64_t last_frame = 0;
		static uint64_t last[11]   = {};
		const auto      now        = Tiron1::NowNs();
		if (last_ns == 0) {
			last_ns    = now;
			last_frame = frame;
			return;
		}
		if (now - last_ns < 5000000000LL) return;
		const uint64_t cur[11] = {StoreSinDraw::g_done.load(),    StoreSinDraw::g_done_us.load(),
		                          StoreSinDraw::g_no_seed.load(), StoreSinDraw::g_no_state.load(),
		                          Tiron1::g_stores.load(),        Tiron1::g_store_us.load(),
		                          Tiron1::g_store_body_us.load(), StoreSinDraw::g_miss_new.load(),
		                          StoreSinDraw::g_miss_pair_other_state.load(), StoreSinDraw::g_miss_state_other_pair.load(),
		                          StoreSinDraw::g_capped.load()};
		uint64_t d[11];
		for (int i = 0; i < 11; ++i) d[i] = cur[i] - last[i], last[i] = cur[i];
		const double frames  = static_cast<double>(std::max<uint64_t>(frame - last_frame, 1));
		const double normal  = static_cast<double>(d[4]);
		const double each_us = normal > 0 && d[5] > d[6] ? static_cast<double>(d[5] - d[6]) / normal : 0.0;
		const double now_us  = (static_cast<double>(d[5]) + static_cast<double>(d[1])) / frames;
		const double was_us  = (static_cast<double>(d[5]) + static_cast<double>(d[0]) * each_us) / frames;
		std::printf("[store-sin-draw] 5 s: %.0f fotogramas | stores sin draw %llu (%.2f/fotograma, %.1f us/fotograma) | "
		            "stores por la ruta normal %llu (%.2f/fotograma, draw normal %.0f us cada uno) | caidos a la ruta normal: "
		            "sin semilla %llu (par nunca dibujado %llu, par solo en otros estados %llu, estado solo con otros pares %llu), "
		            "sin estado %llu | esperan por tope de tiempo %llu | hilo de render en stores: antes %.1f us/fotograma, ahora %.1f "
		            "(ahorro %.1f us/fotograma)%s\n",
		            frames, static_cast<unsigned long long>(d[0]), static_cast<double>(d[0]) / frames,
		            static_cast<double>(d[1]) / frames, static_cast<unsigned long long>(d[4]), normal / frames, each_us,
		            static_cast<unsigned long long>(d[2]), static_cast<unsigned long long>(d[7]), static_cast<unsigned long long>(d[8]),
		            static_cast<unsigned long long>(d[9]), static_cast<unsigned long long>(d[3]), static_cast<unsigned long long>(d[10]),
		            was_us, now_us, was_us - now_us,
		            Tiron1::On() ? "" : " (sin KYTY_TIRON1=1 no hay coste de la ruta normal)");
		std::fflush(stdout);
		last_ns    = now;
		last_frame = frame;
	};
	const auto request_store = [&] {
		if constexpr (Pol::worker) return Mt::Aparte::Nota(Mt::Aparte::HStore), TableResult::Native; // [MT-WEAVE]
		if (m_weave_grab != nullptr) return Mt::Aparte::Nota(Mt::Aparte::HStore), TableResult::Native; // [MT-WEAVE] (un worker no pide stores)
		if (Spec::Current() != nullptr) return Spec::Refuse("table store"), TableResult::Native;
		if (pair.waiting) {
			if (!pair.waiting->load(std::memory_order_acquire)) {
				if (tiron1) return tiron1_wait();
				return LiveCounters::Add(LiveCounters::TableStoreDeferred), TableResult::Deferred; // (programs compiling)
			}
			pair.waiting.reset();
		}
		if (table.store_frame != frame) {
			table.store_frame     = frame;
			table.store_requests  = 0;
			table.tiron1_store_us = 0;
		}
		if (pair.store_frame == frame && pair.store_state == cache.state_key) {
			if (tiron1) return tiron1_wait();
			return LiveCounters::Add(LiveCounters::TableStoreDeferred), TableResult::Deferred;
		}
		// (KYTY_STORE_SIN_DRAW) Made here from the seed: the draw takes its native record (no normal-path draw).
		if (StoreSinDraw::On() && Role() == 0 && !HwScene::Active()) {
			seed_line();
			const int seeded = seed_store();
			if (seeded == 1) {
				pair.store_frame          = frame;
				pair.store_state          = cache.state_key;
				Tiron1::t_no_native_store = true;
				return TableResult::Native;
			}
			if (seeded == 2) {
				if (tiron1) return tiron1_wait();
				return LiveCounters::Add(LiveCounters::TableStoreDeferred), TableResult::Native;
			}
		}
		// (Past the budget, the others draw from native records meanwhile.) (tiron1: past it, more while the stores
		// granted this frame took less than KYTY_TIRON1_STORE_MS of the render thread.)
		bool by_time = false;
		if (const auto budget = kyty_local_table_store_budget.load(std::memory_order_relaxed);
		    budget != 0 && table.store_requests >= budget) {
			if (!tiron1 || table.tiron1_store_us >= Tiron1::StoreBudgetUs()) {
				if (tiron1) return tiron1_wait();
				return LiveCounters::Add(LiveCounters::TableStoreDeferred), TableResult::Native;
			}
			by_time = true;
		}
		if (tiron1) {
			table.tiron1_grant_ns = Tiron1::NowNs();
			Tiron1::g_stores.fetch_add(1, std::memory_order_relaxed);
			if (by_time) Tiron1::g_stores_by_time.fetch_add(1, std::memory_order_relaxed);
		}
		++table.store_requests;
		pair.store_frame  = frame;
		pair.store_state  = cache.state_key;
		table.store       = &pair;
		table.store_state = cache.state_key;
		return TableResult::Store;
	};
	// (The variant found last first: a pair's variants are a cold line each, its draws mostly keep their state.)
	// (mh-pipelines) The hint is the owner's (Role 0): a reader neither reads nor writes it (several readers at once would
	// race on it, and the owner writes it without the catalog's exclusive lock).
	const bool hint    = Role() == 0 && (kyty_local_table_mru.load(std::memory_order_relaxed) & 2u) != 0 &&
	                  pair.variant_hint < pair.variants.size() && pair.variants[pair.variant_hint].state == cache.state_key;
	auto       variant = hint ? pair.variants.begin() + pair.variant_hint
	                          : std::ranges::find(pair.variants, cache.state_key, &TableXpr::Variant::state);
	if (Role() == 0 && variant != pair.variants.end() && pair.variant_hint != static_cast<uint32_t>(variant - pair.variants.begin()))
		pair.variant_hint = static_cast<uint32_t>(variant - pair.variants.begin()); // (tej-lagmedida: solo si cambia)
	if (variant != pair.variants.end() && variant->refused) return Spec::Refuse("table: variant refused"), TableResult::Native;
	// (store-reintento) The variant's pipeline a worker compiled after the store: asked for again (no second store).
	if (variant != pair.variants.end() && variant->pipeline == nullptr && variant->retry && pair.programs[0] != nullptr &&
	    Role() == 0 && Spec::Current() == nullptr) {
		if (pair.waiting && !pair.waiting->load(std::memory_order_acquire))
			return LiveCounters::Add(LiveCounters::TableStoreVariant), request_store(); // (still compiling: waits)
		StoreReintento::Line();
		auto&       pipelines = m_context.GetPipelineCache();
		const auto* pipeline  = (*variant->retry)(buffer);
		const auto  write     = CatalogWrite();
		if (pipeline != nullptr) {
			variant->pipeline = pipeline;
			variant->retry.reset();
			pair.waiting.reset();
			StoreReintento::g_ready.fetch_add(1, std::memory_order_relaxed);
		} else if (++variant->retries >= StoreReintento::MaxRetries) {
			variant->retry.reset(); // (the whole store, as before)
			StoreReintento::g_given_up.fetch_add(1, std::memory_order_relaxed);
		} else {
			pair.waiting = pipelines.PipelineWaiting();
			StoreReintento::g_compiling.fetch_add(1, std::memory_order_relaxed);
		}
	}
	// (tabla-gemela, KYTY_TABLA_GEMELA) The twin's variant for this state, taken: true when the pair now has it.
	const auto twin_adopt = [&]() -> bool {
		using G               = TablaGemela::Reason;
		const auto begin_ns   = TablaGemela::NowNs();
		auto&      tally      = TablaGemela::t_frame;
		TablaGemela::FrameLine(frame, Tiron1::g_stores.load(std::memory_order_relaxed),
		                       Tiron1::g_store_us.load(std::memory_order_relaxed));
		TablaGemela::Line(Tiron1::g_stores.load(std::memory_order_relaxed), Tiron1::g_store_us.load(std::memory_order_relaxed));
		const auto fail = [&](G reason) {
			TablaGemela::g_count[reason].fetch_add(1, std::memory_order_relaxed);
			++tally.refused;
			return false;
		};
		const auto& shaders   = buffer.GetShaders();
		const auto& vs_regs   = shaders.GetVs();
		const auto& ps_regs   = shaders.GetPs();
		const bool  ps_active = DrawHasActivePixelShader(buffer);
		// (Only addresses the draw runs: the vertex stage's, the pixel stage's when it is active.)
		const auto key = TablaGemela::TwinKey(ShaderHashAt(vs_address), 0, ps_active ? ShaderHashAt(ps_address) : 0,
		                                      pair.start_instance);
		const auto slots = table.twins.find(key);
		if (slots == table.twins.end()) return fail(G::NoTwin);
		const uint64_t from[3] = {vs_address, vs_regs.gs_regs.data_addr, ps_address};
		// (NativeXprStateKey's context hash on this thread, proven to give this draw's key before it is trusted.)
		const auto cfg = TablaGemela::t_cfg_hash;
		if (TablaGemela::StateKeyAs(cfg, vs_regs, ps_regs, from, from) != cache.state_key) return fail(G::KeyCheck);
		G why = G::NoTwin;
		for (const auto twin_hash: slots->second) {
			if (twin_hash == 0) break;
			const auto found = table.pairs.find(twin_hash);
			if (found == table.pairs.end()) continue;
			auto& twin = found->second;
			if (&twin == &pair || twin.refused || twin.respecialize || twin.programs[0] == nullptr || twin.twin_key != key ||
			    twin.start_instance != pair.start_instance || (pair.programs[0] != nullptr && pair.programs != twin.programs))
				continue;
			const uint64_t to[3]      = {twin.vs, twin.gs, twin.ps};
			const auto     twin_state = TablaGemela::StateKeyAs(cfg, vs_regs, ps_regs, from, to);
			const auto     tv         = std::ranges::find(twin.variants, twin_state, &TableXpr::Variant::state);
			if (tv == twin.variants.end() || tv->refused || tv->pipeline == nullptr) {
				why = G::NoVariant;
				continue;
			}
			auto&      states = Catalog().NativeXprState().states;
			const auto ts     = states.find(twin_state);
			if (ts == states.end() || !ts->second) {
				why = G::NoState;
				continue;
			}
			// The programs as TableStore asks for them (its export mapping under this state, the twin's portable
			// formats): they must be the twin's very programs.
			auto&                 pipelines = m_context.GetPipelineCache();
			const auto&           ctx       = buffer.GetRegisters();
			ShaderVertexInputInfo vs_info;
			ShaderPixelInputInfo  ps_info;
			const auto            got = pipelines.GetGraphicsPrograms(shaders.GetVs(), shaders.GetPs(), ctx.GetShaderRegisters(), ctx,
			                                                          buffer.GetUserConfig(), tv->mapping, ps_active, vs_info, ps_info,
			                                                          true, twin.portable);
			if (pipelines.TablePending()) return fail(G::Pending);
			const std::array<const ShaderRecompiler::IR::CompiledShaderInfo*, 2> programs {
			    got.vertex ? vs_info.stage.program : nullptr, ps_active && got.pixel ? ps_info.stage.program : nullptr};
			if (programs != twin.programs || vs_info.fetch_embedded != tv->fetch_embedded) {
				why = G::Programs;
				continue;
			}
			{
				const auto write = CatalogWrite();
				if (pair.programs[0] == nullptr) {
					pair.programs = twin.programs;
					pair.portable = twin.portable;
					TableRuns(pair);
				}
				pair.variants.push_back({.state = cache.state_key, .pipeline = tv->pipeline, .fetch_embedded = tv->fetch_embedded,
				                         .mapping = tv->mapping});
				auto& slot = states[cache.state_key];
				if (!slot) {
					// The twin's captured state: the same registers but the shaders' addresses, so the same targets and
					// dynamic state; its proofs start over (TableDraw proves the targets current before any use).
					slot                     = std::make_unique<NativeXprDrawState>(*ts->second);
					slot->meta_epoch         = 0;
					slot->targets_epoch      = 0;
					slot->targets_checked    = 0;
					slot->targets_erased     = 0;
					slot->targets_span_begin = 0;
					slot->targets_span_end   = 0;
					slot->emitted_epoch      = UINT64_MAX;
					slot->used_frame         = 0;
					slot->capture_id         = g_xpr_captures.fetch_add(1, std::memory_order_relaxed) + 1; // [MT-WEAVE]
				}
				slot->Use(frame);
			}
			TableTwinNote(table, pair);
			TablaGemela::g_count[G::Adopted].fetch_add(1, std::memory_order_relaxed);
			const auto ns = TablaGemela::NowNs() - begin_ns;
			if (ns > 0 && ns < 1000000000) {
				TablaGemela::g_adopt_us.fetch_add(static_cast<uint64_t>(ns / 1000), std::memory_order_relaxed);
				tally.adopt_ns += static_cast<uint64_t>(ns);
			}
			++tally.adoptions;
			return true;
		}
		return fail(why);
	};
	// (tabla-gemela, KYTY_TABLA_GEMELA) No variant for this state: another copy of the same shaders (a twin) may have it.
	if constexpr (!Pol::worker) // [MT-WEAVE]
	if (variant == pair.variants.end() && TablaGemela::On() && Role() == 0 && Spec::Current() == nullptr &&
	    !HwScene::Active() && !(pair.twin_fail_state == cache.state_key && pair.twin_fail_epoch == table.twins_epoch)) {
		const auto adopted = twin_adopt();
		if (adopted) {
			variant           = std::ranges::find(pair.variants, cache.state_key, &TableXpr::Variant::state);
			pair.variant_hint = static_cast<uint32_t>(variant - pair.variants.begin());
		} else {
			pair.twin_fail_state = cache.state_key;
			pair.twin_fail_epoch = table.twins_epoch;
		}
	}
	if (pair.programs[0] == nullptr || variant == pair.variants.end() || variant->pipeline == nullptr)
		return LiveCounters::Add(LiveCounters::TableStoreVariant), request_store();
	// The draw state (TableStore captures it).
	if (cache.last_state == nullptr || cache.last_state_key != cache.state_key) {
		const auto& states   = Catalog().NativeXprState().states;
		const auto  state_it = states.find(cache.state_key);
		if (state_it == states.end()) return request_store();
		cache.last_state_key = cache.state_key;
		cache.last_state     = state_it->second.get();
	}
	const auto& draw_state = *cache.last_state;
	TablePrefetchArrays(pair, pair.last_set[Role()]);
	if (Pol::worker || m_weave_grab != nullptr) { // [MT-WEAVE] (worker: solo los adjuntos ya probados con la epoca de ahora; NativeXprTargetsCurrent escribe) // [MT-WEAVE]
		if (draw_state.targets_checked != m_context.GetTextureCache().ResolutionEpoch()) return Mt::Aparte::Nota(Mt::Aparte::HAdjuntos), TableResult::Native; // [MT-WEAVE]
	} else // [MT-WEAVE]
	if (!NativeXprTargetsCurrent(draw_state)) return LiveCounters::Add(LiveCounters::TableStoreTargets), request_store();
	stat_lookup.reset();
	if (m_weave_grab != nullptr) return TableDrawWeave(buffer, pair, *variant, draw_state, commands, index_base, index_bytes, index_type, direct); // [MT-WEAVE]
	if constexpr (Pol::worker) return TableDrawWeave(buffer, pair, *variant, draw_state, commands, index_base, index_bytes, index_type, direct); else // [MT-WEAVE] (worker: su draw grabada aparte)
	return TableDraw(buffer, pair, *variant, draw_state, commands, index_base, index_bytes, index_type, direct);
}

bool RenderExecutor::TableContinue(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base, // [MT-WEAVE]
                                   uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	return TableContinueT<Mt::TablaPol::Politica::Serie>(buffer, commands, index_base, index_bytes, index_type, direct); // [MT-WEAVE]
} // [MT-WEAVE]
// (traslado weave parte 1) Pol::worker: lo ultimo dibujado es del worker (su tabla y su cache de emision); sin cerrojo del contexto; adjuntos solo ya probados; su draw grabada aparte. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), table-xpr.inc TableContinue<Weave::Worker>: con Serie el cuerpo es el de antes. // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
bool RenderExecutor::TableContinueT(CommandBuffer& buffer, std::span<const uint64_t> commands, uint64_t index_base, // [MT-WEAVE]
                                    uint64_t index_bytes, vk::IndexType index_type, const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DSW (GPL-2) TableContinue<Weave::Worker>, gancho H15: lo ultimo dibujado es del // [MT-WEAVE]
	// worker (su tabla y su emision, en WeaveHere()); sin el cerrojo del contexto; los pares bajo CatalogRead. // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		if (kyty_local_table_xpr_mode.load(std::memory_order_relaxed) < 2 || !m_table_xpr || !m_native_xpr) return false; // [MT-WEAVE]
		auto&      scratch      = WeaveHere(); // [MT-WEAVE]
		auto&      table        = scratch.table; // [MT-WEAVE]
		const auto catalog_read = CatalogRead(); // [MT-WEAVE]
		if (const auto freed = Weave::FreedClock(); freed != scratch.freed_seen) { // [MT-WEAVE]
			scratch.ForgetObjects(); // [MT-WEAVE]
			scratch.freed_seen = freed; // [MT-WEAVE]
		} // [MT-WEAVE]
		if (table.last_pair == nullptr || table.last_state == nullptr || buffer.IsInvalid() || index_base == 0 || // [MT-WEAVE]
		    index_bytes == 0 || commands.size() > 64 || // [MT-WEAVE]
		    std::atomic_ref<uint64_t>(table.last_pair->generation[0]).load(std::memory_order_relaxed) != ShaderMapGeneration() || // [MT-WEAVE]
		    table.last_pair->start_instance != buffer.GetShaders().GetVs().start_instance_user_sgpr || // [MT-WEAVE]
		    table.last_variant >= table.last_pair->variants.size()) // [MT-WEAVE]
			return false; // [MT-WEAVE]
		auto&       variant = table.last_pair->variants[table.last_variant]; // [MT-WEAVE]
		const auto& emit    = scratch.emit; // [MT-WEAVE]
		if (emit.command != buffer.Handle() || emit.generation != buffer.GraphicsGeneration() || // [MT-WEAVE]
		    emit.state != table.last_state || emit.pipeline != variant.pipeline) // [MT-WEAVE]
			return false; // [MT-WEAVE]
		if (!scratch.TargetsCurrent(*this, *table.last_state)) return false; // H15 (sin RenderLockGuard) // [MT-WEAVE]
		return TableDrawT<Pol>(buffer, *table.last_pair, variant, *table.last_state, commands, index_base, index_bytes, // [MT-WEAVE]
		                       index_type, direct) == TableResult::Drawn; // [MT-WEAVE]
	} // [MT-WEAVE]
	const MedirFases::Scope medir_fases(MedirFases::KDraw, LiveCensus::g_render); // (medir-fases, KYTY_MEDIR_FASES)
	if (kyty_local_table_xpr_mode.load(std::memory_order_relaxed) < 2 || !m_table_xpr || !m_native_xpr) return false;
	if (LiveCensus::Mdraw::Active() && Role() == 0) LiveCensus::Mdraw::t_entry = __rdtsc(); // (mdraw C0: the call's clock)
	std::shared_lock<CatalogMutex> catalog_read;
	if (Role() != 0) catalog_read = CatalogRead();
	DropStaleCatalog();
	auto& table = OwnTable();
	if (table.last_pair == nullptr || buffer.IsInvalid() || index_base == 0 || index_bytes == 0 ||
	    commands.size() > 64 || table.last_pair->generation[Role()] != ShaderMapGeneration() ||
	    table.last_pair->start_instance != buffer.GetShaders().GetVs().start_instance_user_sgpr)
		return false;
	auto&       variant = table.last_pair->variants[table.last_variant];
	const auto& emit    = m_native_xpr->emit;
	if (emit.command != buffer.Handle() || emit.generation != buffer.GraphicsGeneration() ||
	    emit.state != table.last_state ||
	    (emit.pipeline != variant.pipeline && (variant.hwrt_pipeline == nullptr || emit.pipeline != variant.hwrt_pipeline)))
		return false;
	// (The GPU thread's: a speculation's thread does not take it.)
	std::optional<RenderLockGuard> lock;
	if constexpr (!Pol::worker) // [MT-WEAVE]
	if (Role() == 0) lock.emplace(m_context.GetMutex());
	if constexpr (Pol::worker) { if (table.last_state->targets_checked != m_context.GetTextureCache().ResolutionEpoch()) return false; } else // [MT-WEAVE]
	if (!NativeXprTargetsCurrent(*table.last_state)) return false;
	if constexpr (Pol::worker) { if (TableDrawWeave(buffer, *table.last_pair, variant, *table.last_state, commands, index_base, index_bytes, index_type, direct) != TableResult::Drawn) return false; } else // [MT-WEAVE]
	if (TableDraw(buffer, *table.last_pair, variant, *table.last_state, commands, index_base, index_bytes, index_type,
	              direct) != TableResult::Drawn)
		return false;
	if constexpr (!Pol::worker) // [MT-WEAVE]
	LiveCounters::Add(LiveCounters::TableContinued, std::max<size_t>(commands.size(), 1));
	// (thread1, KYTY_RENDER_STATS: the calls continued, runs and direct draws apart.)
	if (LiveCensus::g_render && LiveCensus::RenderStatsOn()) LiveCensus::g_continued_calls[direct != nullptr ? 1 : 0] += 1;
	return true;
}

// The image set of the T#/S# words (`words`) of a draw (under `variant`) or a dispatch (`variant` null): its
// resources as the normal path evaluates them, which must select the pair's table mode programs (the same
// specializations), and its images and samplers as the normal path resolves and acquires them (PrepareBindingsInto,
// RebindImages), in a descriptor set with the page table and the fault buffer. Refused for another specialization,
// or when an image cannot be held in a set (a target the shader cannot read, or writes as storage).
RenderExecutor::TableImageSet* RenderExecutor::TableResolveSet(CommandBuffer& buffer, TablePair& pair,
                                                               const TableVariant*       variant,
                                                               const NativeXprDrawState* draw_state,
                                                               std::span<const uint32_t> words) {
	if (Spec::Current() != nullptr) return Spec::Refuse("table image set"), nullptr;
	auto       set      = std::make_unique<TableImageSet>();
	auto&      textures = m_context.GetTextureCache();
	// (Before the lookups: a registration they make over a depth image's pages is one IsSampledDepthCurrent sees.)
	const auto epoch    = textures.ResolutionEpoch();
	auto&      buffers  = m_context.GetBufferCache();
	const auto stages   = pair.programs[1] != nullptr ? 2u : 1u;
	const auto& sh      = buffer.GetShaders();
	const auto& ctx     = buffer.GetRegisters();
	set->words.assign(words.begin(), words.end());
	set->validated_frame[0] = m_context.FrameNumber();
	const auto publish = [&] {
		const auto write = CatalogWrite();
		auto&      slot  = pair.sets[XXH3_64bits(words.data(), words.size() * sizeof(uint32_t))];
		if (slot) {
			if (Weave::Active()) Weave::NoteFreed(slot.get()); // [MT-WEAVE] (DSW)
			NativeXprRetireSet(slot->pool, slot->set);
			pair.last_set.fill(nullptr);
			pair.previous_set.fill(nullptr);
			++m_table_xpr->epoch;
		}
		slot = std::move(set);
		return slot.get();
	};
	const auto refuse = [&](const char* reason) {
		static std::atomic<uint32_t> reports[2] {}; // (dispatches, draws)
		if (reports[pair.ps != 0 ? 1 : 0].fetch_add(1, std::memory_order_relaxed) < 32)
			std::printf("Table: VS 0x%llx PS 0x%llx image set refused: %s\n", static_cast<unsigned long long>(pair.vs),
			            static_cast<unsigned long long>(pair.ps), reason);
		set->refused = true;
		const std::string_view why(reason);
		set->refused_hole = why == "an image no set can hold"       ? "table: refused set (image)"
		                    : why == "another specialization (VS)" ? "table: refused set (VS spec)"
		                    : why == "another specialization (PS)" ? "table: refused set (PS spec)"
		                    : why == "another specialization"      ? "table: refused set (CS spec)"
		                                                           : "table: refused set (other)";
		return publish();
	};
	ShaderVertexInputInfo  vertex_info;
	ShaderPixelInputInfo   pixel_info;
	ShaderComputeInputInfo compute_info;
	std::array<const ShaderStageRuntime*, 2> runtimes {&vertex_info.stage, &pixel_info.stage};
	if (variant != nullptr) {
		ResetNativeVertexInput(vertex_info);
		ResetNativeStageInput(pixel_info);
		(void)m_context.GetPipelineCache().GetGraphicsPrograms(sh.GetVs(), sh.GetPs(), ctx.GetShaderRegisters(), ctx,
		                                                       buffer.GetUserConfig(), variant->mapping, stages == 2,
		                                                       vertex_info, pixel_info, true, pair.portable);
		if (m_context.GetPipelineCache().TablePending()) return nullptr;
		if (vertex_info.stage.program != pair.programs[0] || (stages == 2 && pixel_info.stage.program != pair.programs[1]))
			return refuse(vertex_info.stage.program != pair.programs[0] ? "another specialization (VS)"
			                                                            : "another specialization (PS)");
	} else {
		ResetNativeStageInput(compute_info);
		compute_info.dispatch_thread_dimensions = pair.compute->dispatch_thread_dimensions;
		auto&      pipelines = m_context.GetPipelineCache();
		const auto handle    = pipelines.GetComputeProgram(sh.GetCs(), ctx.GetShaderRegisters(), compute_info, nullptr, true,
		                                                   pair.portable[0]);
		if (pipelines.TablePending()) return nullptr;
		if (compute_info.stage.program != pair.programs[0]) {
			// Another specialization the table way alike (a particle simulation's texture 2D in one emitter and 3D in
			// another, at Latria 90 programs): the set is made for it, with its pipeline.
			const auto* other = compute_info.stage.program;
			if (!handle || other == nullptr || !TableInterchangeable(*pair.programs[0], *other))
				return refuse("another specialization");
			set->pipeline = pipelines.TryCreateComputePipeline(compute_info, handle);
			if (set->pipeline == nullptr) {
				pair.waiting = pipelines.PipelineWaiting(); // (asked again once it is done)
				return nullptr;
			}
			set->program = other;
		}
		runtimes[0] = &compute_info.stage;
	}
	std::array<PreparedBindings, 2>                prepared;
	for (uint32_t st = 0; st < stages; ++st) PrepareBindingsInto(*runtimes[st], prepared[st]);
	for (uint32_t st = 0; st < stages; ++st) RebindImages(prepared[st]);
	// An address probe's indirect image (a dispatch's): its root's elements in the order of the candidates the set's
	// key holds (TableEvaluate's), each found among the dispatch's own (the normal path's materialization: the same
	// enumeration, in the order the records name them); past them the null images it was padded with.
	if (variant == nullptr) {
		const auto& program = set->program != nullptr ? *set->program : *pair.programs[0];
		for (const auto& entry: program.table_plan.indirect) {
			const auto& elements = program.info.images.at(entry.root).indirect_resources;
			const auto& own      = compute_info.stage.resources.images;
			const auto& wanted   = OwnTable().indirect[0];
			auto&       images   = prepared[0].images;
			if (wanted.size() > elements.size()) return refuse("indirect candidates differ");
			const auto original = images;
			for (size_t j = 0; j < wanted.size(); ++j) {
				const auto found = std::ranges::find_if(elements, [&](uint32_t resource) {
					return resource < own.size() && own[resource] == wanted[j];
				});
				if (found == elements.end() || elements[j] >= images.size() || *found >= original.size())
					return refuse("indirect candidates differ");
				images[elements[j]] = original[*found];
			}
		}
	}
	// Each image's layout and access as the normal path's CommitBindings gives them: a null image (a texture not
	// streamed in yet) as it is bound (not held); a target of the draw state in its attachment layout and access
	// (NativeXprEmitTargets moves it there); one bound both as a texture and as storage (force_general: the deferred
	// decals' G-buffer) wholly in General; storage in General; else read-only.
	std::array<std::vector<TableImageSet::Image>, 2> deps;
	bool                                             ok = true;
	for (uint32_t st = 0; st < stages; ++st) deps[st].reserve(prepared[st].images.size()); // (no regrowth: new sets come in bursts)
	for (uint32_t st = 0; st < stages && ok; ++st)
		for (auto& binding: prepared[st].images) {
			auto&       image   = textures.GetImage(binding.image_id);
			const bool  storage = binding.desc.type == TextureCache::BindingType::Storage;
			const auto  found   = draw_state == nullptr ? decltype(draw_state->targets.end()) {}
			                                                : std::ranges::find(draw_state->targets, binding.image_id,
			                                                                    &NativeXprDrawState::Target::id);
			const auto* target  = draw_state == nullptr || found == draw_state->targets.end() ? nullptr : &*found;
			const auto& view    = binding.desc.view_info;
			auto&       dep     = deps[st].emplace_back();
			dep                 = {binding.image_id, textures.m_slot_images[binding.image_id].serial,
			                       vk::ImageLayout::eUndefined, {view.base_level, view.level_count, view.base_layer,
			                                                     view.layer_count}, binding.desc};
			if (image.info.data.Empty() && !storage && image.backing.state.layout == vk::ImageLayout::eGeneral) {
				binding.layout = vk::ImageLayout::eGeneral;
				continue; // (dep.layout undefined: not held)
			}
			// (A sampled aspect the attachment writes is not shader-readable: the target's access then lacks it. A
			// linear image the shader writes is enrolled for readback at every acquisition: TrackImageDownload.)
			if (image.info.data.Empty() ||
			    (target != nullptr && (storage || !(target->access & vk::AccessFlagBits2::eShaderRead))) ||
			    ((storage || (image.binding.force_general && image.binding.shader_write)) && !image.info.IsTiled())) {
				set->img_why = image.info.data.Empty() ? 0 : target != nullptr ? (storage ? 2 : 1) : 3; // (huecos IMG)
				ok = false;
				break;
			}
			if (target != nullptr) {
				binding.layout = target->layout;
				dep.access     = target->access;
				dep.target     = true;
			} else if (image.binding.force_general && !image.info.IsDepth()) {
				binding.layout = vk::ImageLayout::eGeneral;
				dep.access     = vk::AccessFlagBits2::eShaderRead |
				                 (image.binding.shader_write ? vk::AccessFlagBits2::eShaderWrite : vk::AccessFlags2 {});
				dep.storage    = image.binding.shader_write;
				dep.whole      = true;
			} else if (storage) {
				binding.layout = vk::ImageLayout::eGeneral;
				dep.access     = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;
				dep.storage    = true;
			} else {
				binding.layout = image.info.IsDepth() ? vk::ImageLayout::eDepthStencilReadOnlyOptimal
				                                      : vk::ImageLayout::eShaderReadOnlyOptimal;
			}
			dep.layout = binding.layout;
		}
	ResetBindings();
	if (!ok) return refuse("an image no set can hold");
	// The set: per stage its bindings (images, samplers, LOD statistics, page table, fault buffer).
	struct Pending {
		vk::WriteDescriptorSet write;
		size_t                 start = 0;
		bool                   image = false;
	};
	std::vector<Pending>                  pending;
	std::vector<vk::DescriptorBufferInfo> buffer_infos;
	std::vector<vk::DescriptorImageInfo>  image_infos;
	using Kind = ShaderRecompiler::IR::DescriptorBindingKind;
	const auto fixed = [](const Buffer* value) -> vk::DescriptorBufferInfo { return {value->Handle(), 0, value->Size()}; };
	set->bda_generation = BufferCache::BdaTableGeneration(); // (read before the table: BufferCache::GrowBdaTable)
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program = set->program != nullptr ? *set->program : *pair.programs[st];
		std::vector<uint32_t> occurrences(prepared[st].images.size(), 0);
		for (const auto& binding: program.bindings.descriptors) {
			Pending item;
			item.write.dstBinding      = ShaderRecompiler::IR::NativeBinding(program.stage, binding.kind);
			item.write.descriptorType  = NativeDescriptorType(binding.kind);
			item.write.descriptorCount = NativeDescriptorCount(binding);
			item.image = ShaderRecompiler::IR::ImageBindingResourceClass(binding.kind) !=
			                 ShaderRecompiler::IR::ImageResourceClass::None ||
			             binding.kind == Kind::Samplers;
			item.start = item.image ? image_infos.size() : buffer_infos.size();
			if (binding.kind == Kind::Samplers) {
				for (const auto resource: binding.resources)
					image_infos.emplace_back(prepared[st].samplers.at(resource), nullptr, vk::ImageLayout::eUndefined);
			} else if (item.image) {
				for (const auto resource: binding.resources)
					image_infos.push_back(MakeImageInfo(prepared[st].images.at(resource), occurrences.at(resource)++));
			} else if (binding.kind == Kind::LodStats) {
				buffer_infos.push_back(fixed(buffers.GetLodStatsBuffer()));
			} else if (binding.kind == Kind::BdaPagetable) {
				buffer_infos.push_back(fixed(buffers.GetBdaPageTableBuffer()));
			} else if (binding.kind == Kind::FaultBuffer) {
				buffer_infos.push_back(fixed(buffers.GetFaultBuffer()));
			} else {
				return refuse("a binding table mode does not have");
			}
			pending.push_back(item);
		}
		if (program.stage == ShaderType::Pixel && HwScene::MaterialActive()) {
			set->hwrt_ps_images.clear();
			for (const auto& binding: program.bindings.descriptors) {
				if (ShaderRecompiler::IR::ImageBindingResourceClass(binding.kind) != ShaderRecompiler::IR::ImageResourceClass::Sampled) continue;
				for (uint32_t j = 0; j < binding.resources.size(); ++j) {
					const auto& texture = prepared[st].images.at(binding.resources[j]);
					auto*       image   = textures.TryGetImage(texture.image_id);
					if (image == nullptr || texture.image_view == nullptr) continue;
					HwScene::PsImage ps;
					ps.binding          = ShaderRecompiler::IR::NativeBinding(program.stage, binding.kind);
					ps.element          = j;
					ps.image_index      = texture.image_id.index;
					ps.image_generation = texture.image_id.generation;
					ps.serial           = image->serial;
					ps.view             = texture.image_view;
					ps.format           = texture.desc.view_info.format;
					ps.type             = texture.desc.view_info.type;
					set->hwrt_ps_images.push_back(ps);
				}
			}
		}
		if (st == 0) set->images.reserve(deps[0].size() + deps[1].size());
		for (const auto& dep: deps[st]) set->read_after_write |= dep.whole && dep.storage && dep.layout != vk::ImageLayout::eUndefined; // [MT-WEAVE] (weave, adaptado de DevList1454/KytyPS5, GPL-2)
		for (const auto& dep: deps[st])
			if (dep.layout != vk::ImageLayout::eUndefined) set->images.push_back(dep);
	}
	set->set = NativeXprAllocateSet((variant != nullptr      ? variant->pipeline
	                                 : set->pipeline != nullptr ? set->pipeline
	                                                            : pair.pipeline)
	                                    ->descriptor_set_layout,
	                                set->pool);
	std::vector<vk::WriteDescriptorSet> writes;
	for (auto& item: pending) {
		item.write.dstSet = set->set;
		if (item.image) item.write.pImageInfo = image_infos.data() + item.start;
		else item.write.pBufferInfo = buffer_infos.data() + item.start;
		writes.push_back(item.write);
	}
	// Written now, not queued in order with the recorded commands (the recording stream's descriptor writes): a
	// speculation's thread binds the set once it is published, which was before the stream wrote it. No recorded
	// command names the set: a new one, or one retired at a tick completed since.
	if (!writes.empty())
		m_context.GetGraphics().device.updateDescriptorSets(static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		                                                    , LocalVulkanRecording::DirectDispatch()
#endif
		);
	set->resolution_epoch[0] = epoch;
	LiveCounters::Add(LiveCounters::TableEvaluations);
	return publish();
}

// What FindTexture uploads before an image is used with `desc`: guest bytes the CPU wrote, a GPU buffer write over them,
// or one over its stencil plane (of a sampled view, only into its levels: TextureCache::RefreshPending).
static bool TableRefreshPending(const Image& image, const TextureCache::ImageDesc& desc) {
	return TextureCache::RefreshPending(image, desc);
}

// A set's images are the same objects, registered and current (as NativeXprValidateResources proves a record's):
// once a frame, and again when registrations moved. The main executor checks a use it proved again only when its
// image's validity moved or a registration stamped the view's pages since (1-1: ~1500 sets a frame, ~0.5 ms, nearly
// none changed; the registrations, every frame, one depth surface's memory taken as a color target and back), and
// every use in full once in TouchTicks flips or frames, which touches it (KYTY_TABLE_SET_PROOFS: 0 checks all of
// them in full, 2 does and counts the uses a proof held for that did not pass).
bool RenderExecutor::TableValidateSet(TableImageSet& set) {
	auto&      textures   = m_context.GetTextureCache();
	const auto frame      = m_context.FrameNumber();
	const auto resolution = textures.ResolutionEpoch();
	if (set.bda_generation != BufferCache::BdaTableGeneration()) return Huecos::t_set_fail = Huecos::SetFailBda, false; // (the page table grew since)
	if (set.validated_frame[Role()] == frame && set.resolution_epoch[Role()] == resolution) return true;
	// (huecos SET, KYTY_HUECO_SET) A worker's: the main executor's proof of the set in this frame, when nothing was
	// registered over its images' memory since (the lock-free registration ring) and each image is still the object, of
	// the validity, it proved, with no upload pending: what the main executor itself takes as held. Its own full check
	// below otherwise (its per-role epoch moved with every registration of the frame: a hole at each use).
	if (Huecos::Set() && Role() != 0 && Spec::Current() != nullptr) {
		const auto proved_frame = std::atomic_ref<uint64_t>(set.validated_frame[0]).load(std::memory_order_acquire);
		const auto proved_epoch = std::atomic_ref<uint64_t>(set.resolution_epoch[0]).load(std::memory_order_acquire);
		bool       ok           = proved_frame == frame && proved_epoch != 0 && !set.images.empty();
		if (ok && proved_epoch != resolution) {
			uint64_t begin = UINT64_MAX, end = 0;
			for (const auto& dep: set.images) {
				begin = std::min(begin, dep.desc.info.data.address);
				end   = std::max(end, dep.desc.info.data.End());
			}
			bool known = false;
			const std::pair<uint64_t, uint64_t> span {begin, end};
			ok = end > begin && !textures.RegisteredOverlapSince(&span, 1, proved_epoch, known) && known;
		}
		for (size_t i = 0; ok && i < set.images.size(); ++i) {
			const auto& dep   = set.images[i];
			const auto* image = textures.m_slot_images.try_get(dep.id);
			ok = image != nullptr && image->serial == dep.serial && image->registered && !image->binding.needs_rebind &&
			     !TableRefreshPending(*image, dep.desc) &&
			     (dep.target ||
			      // (A depth view: the main executor's proof is that nothing was registered over it since: the span check.)
			      (dep.desc.type == TextureCache::BindingType::Texture && (dep.desc.info.IsDepth() || image->info.IsDepth())) ||
			      (std::atomic_ref<bool>(const_cast<bool&>(dep.proven)).load(std::memory_order_relaxed) &&
			       image->validity ==
			           std::atomic_ref<uint64_t>(const_cast<uint64_t&>(dep.validity)).load(std::memory_order_relaxed)));
		}
		if (ok) {
			// (Re-checked at the main executor's next use of it; the commit stops if images were registered since: Changed.)
			for (const auto& dep: set.images) (void)textures.GetImage(dep.id); // LRU, as the main executor's check
			set.validated_frame[Role()]  = frame; // (as its own check that passed: again at once while nothing registers)
			set.resolution_epoch[Role()] = resolution;
			return Huecos::Add(Huecos::SetBorrowed), true;
		}
		Huecos::Add(Huecos::SetBorrowMiss);
	}
	LiveCensus::Scope census(LiveCensus::DrawPhase, 0x7ab1e, 7);
	const auto mode  = kyty_local_table_set_proofs.load(std::memory_order_relaxed);
	const bool own   = Role() == 0 && Spec::Current() == nullptr && mode != 0;
	const bool full  = !own || textures.GcTick() >= set.touched_tick + TableImageSet::TouchTicks ||
	                  textures.CurrentFrame() >= set.touched_frame + TableImageSet::TouchTicks ||
	                  m_context.GetCommandScheduler().Current().IsInvalid();
	G1::NoteSetCheck(full); // (g1 NP1, KYTY_G1_PROBE: one relaxed load when off)
	// Registrations since: their pages say which proofs they reach (none, when the log of the latest has none over the
	// views' span: the game moves registrations every frame somewhere).
	bool moved = set.resolution_epoch[Role()] != resolution;
	if (moved && own) {
		if (set.span_end == 0) {
			set.span_begin = UINT64_MAX;
			for (const auto& dep: set.images) {
				set.span_begin = std::min(set.span_begin, dep.desc.info.data.address);
				set.span_end   = std::max(set.span_end, dep.desc.info.data.End());
			}
		}
		bool known = false;
		moved      = set.span_end <= set.span_begin ||
		        textures.RegistrationsOverlapSince(set.span_begin, set.span_end - set.span_begin, set.resolution_epoch[0], known) ||
		        !known;
	}
	if (!full)
		for (const auto& dep: set.images) textures.m_slot_images.prefetch(dep.id);
	for (auto& dep: set.images) {
		auto* image = textures.m_slot_images.try_get(dep.id);
		if (image == nullptr || image->serial != dep.serial) return Huecos::t_set_fail = Huecos::SetFailSerial, false;
		const bool held = !full && dep.proven && image->validity == dep.validity &&
		                  (!moved || !textures.RegistrationsSince(dep.desc.info.data.address, dep.desc.info.data.size,
		                                                          set.resolution_epoch[0]));
		G1::NoteSetUse(held); // (g1 NP1)
		if (held && mode != 2) continue;
		const auto refuse = [&] {
			if (held) {
				LiveCounters::Add(LiveCounters::TableProofMismatches);
				static std::atomic<uint32_t> reports {0};
				if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
					std::printf("Table: proven image use failed: addr=0x%llx size=0x%llx serial=%llu validity=%llu\n",
					            static_cast<unsigned long long>(dep.desc.info.data.address),
					            static_cast<unsigned long long>(dep.desc.info.data.size),
					            static_cast<unsigned long long>(dep.serial), static_cast<unsigned long long>(dep.validity));
			}
			return false;
		};
		// The guest rewrote it (a texture streaming in), or a GPU buffer write its bytes or its stencil plane: upload it
		// as the normal path's FindTexture does.
		if (TableRefreshPending(*image, dep.desc)) {
			G1::NoteSetRefresh(); // (g1 NP1)
			if (held) (void)refuse();
			if (Spec::Current() != nullptr) return Huecos::t_set_fail = Huecos::SetFailUpload, Spec::Refuse("texture upload"), false;
			if (!image->registered || image->depth_id || image->binding.needs_rebind) return false;
			(void)textures.FindTexture(dep.id, dep.desc);
			image = textures.m_slot_images.try_get(dep.id);
			if (image == nullptr || image->serial != dep.serial || TableRefreshPending(*image, dep.desc)) return false;
		}
		if (dep.target) {
			if (!image->registered || image->binding.needs_rebind) return Huecos::t_set_fail = Huecos::SetFailTarget, refuse();
			(void)textures.GetImage(dep.id); // LRU
			if (own) {
				dep.proven   = true;
				dep.validity = image->validity;
			}
			continue;
		}
		// (And its LRU, as FindTexture's. A DCC image written as storage, a downsampling chain's levels: TableTransit
		// checks its pending clears at every use, as a sampled one's.) A depth image sampled as a texture (the scene's
		// depth and stencil read by lighting and post passes: at 1-1 their sets were made again every other frame) is
		// found by other rules than a texture's: the proof is that nothing was registered over its view since the set
		// was last proven (or made).
		bool sampled = textures.IsSampledImageCurrent(dep.id, dep.desc, true);
		bool current = sampled || textures.IsSampledDepthCurrent(dep.id, dep.desc, set.resolution_epoch[Role()]);
		const bool texture = dep.desc.type == TextureCache::BindingType::Texture;
		if (!current && own && (texture || dep.desc.type == TextureCache::BindingType::Storage) &&
		    !m_context.GetCommandScheduler().Current().IsInvalid()) {
			// A surface the game uses as depth and as colour in turn (0x28a010000 at 1-1 and Latria, twice a frame): the
			// form a use leaves is parked (TextureCache::ParkImage), registrations over it move every frame, and the sets
			// using it failed here at every use (made again, 30-70 us each, the dispatch on the normal path meanwhile). The
			// normal path's lookup takes the set's image back (TakeParkedImage: the same id and serial, its views kept, the
			// other form's bytes copied in): the set then binds what that lookup and its acquisition bind. (The lookup is
			// the proof for a depth-tiled view too, which IsSampledImageCurrent declines: the surface's storage use.)
			// (A view the set's lookup moved into a larger image, its first layer in that image (on AMD GPUs a texture in the
			// layers a texture pool's views hold), is no request of its own: looked up again it ended the emulator (issue
			// #102, an RX 9070 XT). Its image is the one the set holds, and the checks below are its proof.)
			auto       desc  = dep.desc;
			const bool taken = !TextureCache::ViewFitsImage(desc) ||
			                   (textures.FindImage(desc) == dep.id && desc.view_info == dep.desc.view_info);
			image            = textures.m_slot_images.try_get(dep.id); // (the lookup may have moved the slots)
			if (taken && image != nullptr && image->serial == dep.serial && image->registered && !image->depth_id &&
			    !image->binding.needs_rebind) {
				if (texture && (dep.desc.info.IsDepth() || image->info.IsDepth())) {
					current = textures.IsSampledDepthCurrent(dep.id, dep.desc, textures.ResolutionEpoch());
				} else {
					(void)textures.FindTexture(dep.id, dep.desc);
					sampled = textures.IsSampledImageCurrent(dep.id, dep.desc, true);
					current = sampled || (!dep.desc.info.HasMetadata() && !dep.desc.info.HasStencil());
				}
			}
		}
		if (!current) return Huecos::t_set_fail = Huecos::SetFailCurrent, refuse();
		// (A DCC image's surface and a depth image's view are proven otherwise: checked at every validation.)
		if (own) {
			dep.proven   = sampled && dep.desc.info.metadata.kind != ImageMetadataKind::Dcc;
			dep.validity = image->validity;
		}
	}
	// (The epoch before the checks: a registration they made, FindTexture's, stamps pages a later check looks at.)
	set.validated_frame[Role()]  = frame;
	set.resolution_epoch[Role()] = resolution;
	if (own && full) {
		set.touched_tick  = textures.GcTick();
		set.touched_frame = textures.CurrentFrame();
	}
	G1::NoteSetOk(); // (g1 NP1)
	return true;
}

// (int-traslado-worker) De DevList1454/KytyPS5-DSW (GPL-2-only), table-xpr.inc TableSetProven, en nuestras estructuras // [MT-WEAVE]
// (sellos por rol). La primera respuesta de TableValidateSet del ejecutor principal, o la que alcanzaria sin cambiar nada
// mas que los sellos que escribe tras las comprobaciones: cada uso sostenido por su prueba (KYTY_TABLE_SET_PROOFS=1, sin
// tocar la comprobacion entera). Solo lectura: los sellos del rol 0 se leen como pistas (atomic_ref); un worker no sube
// ninguna imagen ni pregunta a una que la necesite (eso es TableValidateSet, en la serie).
bool RenderExecutor::TableSetProven(const TableImageSet& set) const { // [MT-WEAVE]
	auto&      textures   = m_context.GetTextureCache(); // [MT-WEAVE]
	const auto frame      = m_context.FrameNumber(); // [MT-WEAVE]
	const auto resolution = textures.ResolutionEpoch(); // [MT-WEAVE]
	if (set.bda_generation != BufferCache::BdaTableGeneration()) return false; // [MT-WEAVE]
	auto&      stamps    = const_cast<TableImageSet&>(set); // [MT-WEAVE]
	const auto validated = std::atomic_ref<uint64_t>(stamps.validated_frame[0]).load(std::memory_order_acquire); // [MT-WEAVE]
	const auto proven    = std::atomic_ref<uint64_t>(stamps.resolution_epoch[0]).load(std::memory_order_acquire); // [MT-WEAVE]
	const bool same      = validated == frame && proven == resolution; // [MT-WEAVE]
	if (!same && (kyty_local_table_set_proofs.load(std::memory_order_relaxed) != 1 || // [MT-WEAVE]
	              textures.GcTick() >= set.touched_tick + TableImageSet::TouchTicks || // [MT-WEAVE]
	              textures.CurrentFrame() >= set.touched_frame + TableImageSet::TouchTicks)) // [MT-WEAVE]
		return false; // [MT-WEAVE]
	const bool moved = proven != resolution; // [MT-WEAVE]
	for (const auto& dep: set.images) { // [MT-WEAVE]
		const auto* image = textures.m_slot_images.try_get(dep.id); // [MT-WEAVE]
		if (image == nullptr || image->serial != dep.serial || TableRefreshPending(*image, dep.desc)) return false; // [MT-WEAVE]
		if (dep.target) { // [MT-WEAVE]
			if (!image->registered || image->binding.needs_rebind) return false; // [MT-WEAVE]
			continue; // [MT-WEAVE]
		} // [MT-WEAVE]
		if (same) continue; // [MT-WEAVE]
		const bool dep_proven = std::atomic_ref<bool>(stamps.images[&dep - set.images.data()].proven).load(std::memory_order_relaxed); // [MT-WEAVE]
		const auto validity   = std::atomic_ref<uint64_t>(stamps.images[&dep - set.images.data()].validity).load(std::memory_order_relaxed); // [MT-WEAVE]
		if (!dep_proven || image->validity != validity || // [MT-WEAVE]
		    (moved && textures.RegistrationsSince(dep.desc.info.data.address, dep.desc.info.data.size, proven))) // [MT-WEAVE]
			return false; // [MT-WEAVE]
	} // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

// An operand of the stage's code address (a V# of constants the code embeds), and its word: the low or high dword of
// the pair's code address (the stage's registers named it) plus the operand's offset.
static bool TableCodeOperand(const ShaderRecompiler::IR::TablePlan::Operand& operand) {
	using Kind = ShaderRecompiler::IR::TablePlan::Operand::Kind;
	return operand.kind == Kind::ShaderBaseLow || operand.kind == Kind::ShaderBaseHigh;
}
static uint32_t TableCodeWord(const ShaderRecompiler::IR::TablePlan::Operand& operand, uint64_t code) {
	const auto address = code + operand.value;
	return operand.kind == ShaderRecompiler::IR::TablePlan::Operand::Kind::ShaderBaseLow ? static_cast<uint32_t>(address)
	                                                                                    : static_cast<uint32_t>(address >> 32u);
}

// The slots of the pair's stages, read into their blocks where the plans address them from the user data and lower
// slots (a pointer read from memory may hold anything: what is read through it must be mapped), and the T#/S# words
// they make (TableXpr::words, the set's key) and the pixel stage's LOD statistics words. False: something unmapped.
namespace {
// KYTY_GPUREAD_PROBE: the table reads that waited (> 20 us: a synchronous download of GPU-written memory), per shader and
// run: how often, the time, whether the words changed since the run's previous read (served from the previous frame
// they would be right when they did not), the words before and now, and whether the CPU needs them (to resolve
// resources) or only the shader reads them. Every 10 s.
struct GpuReadProbe {
	uint64_t shader = 0;
	uint32_t stage = 0, run = 0, first = 0, count = 0, level = 0, cpu = 0, gpu = 0;
	uint64_t address = 0, hash = 0, reads = 0, waits = 0, wait_ns = 0, same = 0, changed = 0;
	std::array<uint32_t, 4> before {}, now {};
	bool     used = false;
};
std::array<GpuReadProbe, 1024>        g_gpu_read_probes {};
std::chrono::steady_clock::time_point g_gpu_read_start {};
void GpuReadProbePrint() {
	std::vector<const GpuReadProbe*> list;
	for (const auto& probe: g_gpu_read_probes)
		if (probe.used && probe.waits != 0) list.push_back(&probe);
	std::sort(list.begin(), list.end(), [](auto* a, auto* b) { return a->wait_ns > b->wait_ns; });
	std::printf("[gpuread] 10 s: %zu table runs waited\n", list.size());
	for (size_t i = 0; i < std::min<size_t>(list.size(), 10); ++i) {
		const auto& p = *list[i];
		std::printf("[gpuread]  0x%llx st %u run %u (slots %u+%u lvl %u cpu %u gpu %u) at 0x%llx: %llu reads, %llu waits "
		            "%.1f ms, %llu same %llu changed; before %08x %08x %08x %08x now %08x %08x %08x %08x\n",
		            static_cast<unsigned long long>(p.shader), p.stage, p.run, p.first, p.count, p.level, p.cpu, p.gpu,
		            static_cast<unsigned long long>(p.address), static_cast<unsigned long long>(p.reads),
		            static_cast<unsigned long long>(p.waits), p.wait_ns / 1e6, static_cast<unsigned long long>(p.same),
		            static_cast<unsigned long long>(p.changed), p.before[0], p.before[1], p.before[2], p.before[3], p.now[0],
		            p.now[1], p.now[2], p.now[3]);
	}
	std::fflush(stdout);
	g_gpu_read_probes = {};
}
// (sin-pila, 12-02) KYTY_SIN_PILA=1 (apagado; KYTY_SIN_PILA_AB=1 en una ventana de KYTY_CONVAR_AB): las lecturas de tabla
// de TableEvaluate (read_run) por una lambda ligera, sin el codigo de KYTY_GPUREAD_PROBE. Perfil 20261202-092422-814 con
// el mapa cbdb24261: _alloca_probe (__chkstk) 617 muestras propias + 142 en la instruccion que sigue a su llamada, todas
// desde el prologo de read_run (<lambda_79>, 0x14103bce0+0x16, inclusivo 732): ~0,6 % del hilo = ~0,1 ms/fot. Causa:
// `g_gpu_read_probes = {}` (GpuReadProbePrint, en linea dentro de read_run) construye en la pila un temporal de
// 1024 x 136 B = 139.264 B; el marco de read_run es de 139.368 B (clang -O2 de renderDraw.cpp) y cada llamada (decenas
// de miles por fotograma, una por tramo de la tabla) recorre con __chkstk 34 paginas de pila: 34 entradas de TLB y 34
// lineas en el mismo conjunto de L1 (todas al mismo desplazamiento de pagina) perdidas en cada tramo. La lambda ligera hace
// exactamente lo mismo que read_run cuando la sonda esta apagada (NoteRun, Read, PortR) con un marco pequeno; con la
// sonda encendida (KYTY_GPUREAD_PROBE) se sigue usando read_run. Las palabras leidas son las mismas: cambia solo la pila.
inline std::atomic<int>  g_sin_pila_modo {-1};
inline std::atomic<int>* g_sin_pila_slot = nullptr;
[[gnu::noinline]] int SinPilaLeer() {
	const char* v    = std::getenv("KYTY_SIN_PILA");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	// (12-02) encendido por defecto: A/B 20261202-100439, 7 ciclos validos, render -0,42 ms/fot (negativo en los 7);
	// =0 lo apaga.
	int         modo = 1;
	if (v != nullptr && v[0] == '0') modo = 0;
	else if (ab != nullptr && std::strstr(ab, "KYTY_SIN_PILA_AB") != nullptr) modo = 2;
	int esperado = -1;
	if (g_sin_pila_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[sin-pila] KYTY_SIN_PILA: %s\n",
		            modo == 1   ? "encendido (lecturas de tabla sin el marco de 136 KiB de read_run)"
		            : modo == 2 ? "lo deciden las ventanas de KYTY_CONVAR_AB"
		                        : "apagado (como antes)");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard]] inline bool SinPila() {
	int modo = g_sin_pila_modo.load(std::memory_order_relaxed);
	if (modo < 0) modo = SinPilaLeer();
	if (modo != 2) return modo == 1;
	return AbInterruptores::Cached(g_sin_pila_slot, "KYTY_SIN_PILA_AB") != 0;
}
// (tabla-prefetch, 12-12) KYTY_TABLA_SIN_PREFETCH: 0 (por defecto) = como antes, un __builtin_prefetch por linea de cada
// tramo en locate_ligero; 1 = sin ningun prefetch; 2 = solo la primera linea del tramo. Solo rendimiento: las direcciones
// y palabras leidas son las mismas. Vale tambien dentro de las ventanas de KYTY_CONVAR_AB ("KYTY_TABLA_SIN_PREFETCH=1"):
// si alguna ventana lo nombra, lo decide la ventana (0 en las que no lo ponen).
namespace TablaPrefetch {
inline std::atomic<int>  g_modo {-1}; // 0/1/2 fijo por entorno, 3 = lo deciden las ventanas
inline std::atomic<int>* g_slot = nullptr;
[[gnu::noinline]] inline int Leer() {
	const char* v    = std::getenv("KYTY_TABLA_SIN_PREFETCH");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	int         modo = 2; // (12-12) por defecto 2: A/B log 101910, 3 ciclos -0.30/-0.15/-0.07 ms cpu, p99 mejor; =0 como antes
	if (ab != nullptr && std::strstr(ab, "KYTY_TABLA_SIN_PREFETCH") != nullptr) modo = 3;
	else if (v != nullptr && (v[0] == '0' || v[0] == '1' || v[0] == '2')) modo = v[0] - '0';
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, modo, std::memory_order_relaxed)) {
		std::printf("[tabla-prefetch] KYTY_TABLA_SIN_PREFETCH: %s\n",
		            modo == 0   ? "0 (prefetch de cada linea, el de antes)"
		            : modo == 1 ? "1 (sin prefetch)"
		            : modo == 2 ? "2 (solo la primera linea, por defecto)"
		                        : "lo deciden las ventanas de KYTY_CONVAR_AB");
		std::fflush(stdout);
		return modo;
	}
	return esperado;
}
[[nodiscard, gnu::always_inline]] inline int Modo() {
	int modo = g_modo.load(std::memory_order_relaxed);
	if (modo < 0) modo = Leer();
	if (modo != 3) return modo;
	return AbInterruptores::Cached(g_slot, "KYTY_TABLA_SIN_PREFETCH");
}
} // namespace TablaPrefetch
// (tabla-censo, 12-12) KYTY_TABLA_CENSO=1 (apagado; solo mide; con tabla-ligera, sin TECHO): 1 de cada 64 evaluaciones
// de la forma plana, el coste real de TableEvaluate por subpartes (localizar = limites + prueba de paginas + prefetch;
// leer = reader.Read de los tramos; resto = palabras de T#/S#, indirectas) y por tramo: camino de lectura (directa /
// pagina vigilada / dos paginas -> NativeXprReadWords) con su coste, fallos de la memoria de paginas de localizar
// (IsFullyMapped), y si el tramo (par, etapa, indice) tiene la misma direccion y las mismas palabras que la ultima vez
// que se midio (constante por objeto) o no. Antes de construir KYTY_TABLA_SELLO: decide si hay >= 0,3 ms/fot que sellar.
// [tabla-censo] cada 10 s.
namespace TablaCenso {
inline std::atomic<int> g_on {-1};
[[gnu::noinline]] inline bool Leer() {
	const char* v  = std::getenv("KYTY_TABLA_CENSO");
	const int   on = v != nullptr && v[0] == '1' ? 1 : 0;
	int         e  = -1;
	if (g_on.compare_exchange_strong(e, on, std::memory_order_relaxed) && on) {
		std::printf("[tabla-censo] KYTY_TABLA_CENSO=1: coste de TableEvaluate por subpartes y tramos (1 de cada 64, solo mide)\n");
		std::fflush(stdout);
	}
	return g_on.load(std::memory_order_relaxed) == 1;
}
[[nodiscard, gnu::always_inline]] inline bool On() {
	const int v = g_on.load(std::memory_order_relaxed);
	return v < 0 ? Leer() : v == 1;
}
struct Totales {
	uint64_t evals = 0, total = 0, locate = 0, read = 0, excl = 0; // (ticks, por nivel)
	uint64_t runs = 0, words = 0, misses = 0;
	uint64_t path[3] {};
	uint64_t same_addr_same_words = 0, same_addr_new_words = 0, new_addr = 0, first_seen = 0;
};
struct Visto {
	uint64_t address = 0, hash = 0;
};
inline thread_local uint32_t                               t_count = 0;
inline thread_local Totales                                t_tot;
inline thread_local std::unordered_map<uint64_t, Visto>* t_visto = nullptr;
inline thread_local std::chrono::steady_clock::time_point t_start {};
inline thread_local uint64_t                               t_frame0 = 0, t_tsc0 = 0;
[[nodiscard]] inline bool Muestra() { return On() && (++t_count % 64u) == 0; }
inline void Nota(uint64_t key, uint64_t address, const uint32_t* words, uint32_t count) {
	if (t_visto == nullptr) t_visto = new std::unordered_map<uint64_t, Visto>();
	if (t_visto->size() > (1u << 20)) t_visto->clear();
	const uint64_t hash = XXH3_64bits(words, uint64_t {count} * 4u);
	auto [it, nuevo]    = t_visto->try_emplace(key, Visto {address, hash});
	if (nuevo) ++t_tot.first_seen;
	else if (it->second.address != address) ++t_tot.new_addr;
	else if (it->second.hash != hash) ++t_tot.same_addr_new_words;
	else ++t_tot.same_addr_same_words;
	it->second = {address, hash};
}
inline void Imprimir(uint64_t frame) {
	const auto now = std::chrono::steady_clock::now();
	const auto tsc = __rdtsc();
	if (t_start == std::chrono::steady_clock::time_point {}) {
		t_start = now, t_frame0 = frame, t_tsc0 = tsc, t_tot = {};
		return;
	}
	if (now - t_start < std::chrono::seconds(10)) return;
	const double secs   = std::chrono::duration<double>(now - t_start).count();
	const double ns_tck = secs * 1e9 / static_cast<double>(tsc - t_tsc0);
	const double frames = static_cast<double>(frame > t_frame0 ? frame - t_frame0 : 1);
	const auto   ms     = [&](uint64_t ticks) { return static_cast<double>(ticks) * 64.0 * ns_tck / 1e6 / frames; };
	const auto   per    = [&](uint64_t n) { return static_cast<double>(n) * 64.0 / frames; };
	const auto&  t      = t_tot;
	const uint64_t tot  = t.total > t.excl ? t.total - t.excl : 0;
	std::printf("[tabla-censo] %.0f fot, %.0f eval/fot, %.0f tramos/fot, %.0f palabras/fot | evaluar %.3f ms/fot: localizar %.3f "
	            "(fallos de memo %.0f/fot) leer %.3f resto %.3f | lectura directa %.0f/fot, pagina vigilada %.0f/fot, dos "
	            "paginas %.0f/fot | tramos: misma dir y palabras %.0f/fot, misma dir palabras nuevas %.0f/fot, dir nueva "
	            "%.0f/fot, primera vez %.0f/fot | prefetch modo %d\n",
	            frames, per(t.evals), per(t.runs), per(t.words), ms(tot), ms(t.locate), per(t.misses), ms(t.read),
	            ms(tot > t.locate + t.read ? tot - t.locate - t.read : 0), per(t.path[0]), per(t.path[1]), per(t.path[2]),
	            per(t.same_addr_same_words), per(t.same_addr_new_words), per(t.new_addr), per(t.first_seen),
	            TablaPrefetch::Modo());
	std::fflush(stdout);
	t_start = now, t_frame0 = frame, t_tsc0 = tsc, t_tot = {};
}
} // namespace TablaCenso
} // namespace

// (medir-lotes, KYTY_MEDIR_LOTES; solo mide) Tras la evaluacion muestreada (frio, desde `t0`): la misma evaluacion otra vez
// al momento (templado: sus lecturas ya en cache; mismas palabras y bloques, sin capturas ni sondas encendidas), fuera del
// reloj de medir-fases. frio - templado = lo que la evaluacion espero a la memoria.
void RenderExecutor::LotesTemplado(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data, uint32_t stages,
                                   uint32_t kind, uint64_t t0) {
	const uint64_t t1 = __rdtsc();
	(void)TableEvaluate(pair, user_data);
	const uint64_t t2 = __rdtsc();
	MedirFases::Excluir(t2 - t1);
	uint32_t levels = 0, runs = 0;
	MedirLotes::Shape(pair, stages, levels, runs);
	MedirLotes::NoteSample(kind, t1 - t0, t2 - t1, levels, runs);
}

bool RenderExecutor::TableEvaluate(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) { // [MT-WEAVE]
	return TableEvaluateT<Mt::TablaPol::Politica::Serie>(pair, user_data); // [MT-WEAVE]
} // [MT-WEAVE]
// (traslado weave parte 1) Pol::worker: evalua con su propia tabla (OwnTable del executor worker); nada compartido que escribir. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), table-xpr.inc TableEvaluate<Weave::Worker>: con Serie el cuerpo es el de antes. // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
bool RenderExecutor::TableEvaluateT(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DSW (GPL-2) TableEvaluate<Weave::Worker>, ganchos H16-H20: en la tabla del worker, // [MT-WEAVE]
	// leido por su lector (WeaveScratch::Reader: su copia del anillo de copias, la losa, sin fallo de pagina); una pagina que // [MT-WEAVE]
	// no puede leer es un hueco. Una imagen indirecta (lectores de la materializacion: del hilo de GPU) tambien. // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		auto&      table  = WeaveHere().table; // H16 (TableOf<P>) // [MT-WEAVE]
		const auto stages = pair.programs[1] != nullptr ? 2u : 1u; // [MT-WEAVE]
		WeaveMiss(Weave::Miss::Tables); // H17 // [MT-WEAVE]
		auto& resources = m_context.GetGpuResources(); // [MT-WEAVE]
		if (const auto epoch = resources.MappingEpoch(); epoch != table.mapping_epoch) { // [MT-WEAVE]
			table.mapped.fill(UINT64_MAX); // [MT-WEAVE]
			table.mapping_epoch = epoch; // [MT-WEAVE]
		} // [MT-WEAVE]
		using Kind  = ShaderRecompiler::IR::TablePlan::Operand::Kind; // [MT-WEAVE]
		auto& words = table.words; // [MT-WEAVE]
		words.clear(); // [MT-WEAVE]
		table.lod_stats.clear(); // [MT-WEAVE]
		WeaveScratch::Reader reader(resources); // H18 // [MT-WEAVE]
		const auto locate = [&](uint64_t low, uint64_t high, uint32_t offset, int32_t immediate, uint32_t count, // [MT-WEAVE]
		                        uint64_t& out, bool bounded, uint32_t records) { // [MT-WEAVE]
			if (bounded) { // [MT-WEAVE]
				const auto stride = (static_cast<uint32_t>(high) >> 16u) & 0x3fffu; // [MT-WEAVE]
				const auto size   = stride == 0 ? uint64_t {records} : uint64_t {stride} * records; // [MT-WEAVE]
				if (immediate < 0 || static_cast<uint64_t>(immediate) + count * 4ull > size) return false; // [MT-WEAVE]
			} // [MT-WEAVE]
			const auto address = ((low | high << 32u) & 0x0000fffffffffffcull) + (offset & ~3u) + // [MT-WEAVE]
			                     static_cast<uint64_t>(int64_t {immediate}); // [MT-WEAVE]
			for (auto page = address >> 14u; page <= (address + count * 4ull - 1) >> 14u; ++page) { // [MT-WEAVE]
				auto& seen = table.mapped[page & 255u]; // [MT-WEAVE]
				if (seen == page) continue; // [MT-WEAVE]
				if (!Libs::LibKernel::Memory::IsFullyMapped(page << 14u, 16384)) return false; // [MT-WEAVE]
				seen = page; // [MT-WEAVE]
			} // [MT-WEAVE]
			out = address; // [MT-WEAVE]
			return true; // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto lod_stats = [&](const std::array<uint32_t, 8>& image) { // [MT-WEAVE]
			ShaderTextureResource desc; // [MT-WEAVE]
			std::memcpy(&desc, image.data(), sizeof(desc)); // [MT-WEAVE]
			table.lod_stats.push_back(desc.MipStatsCntEn() ? (0x80000000u | desc.MipStatsCntId() | // [MT-WEAVE]
			                                                  (uint32_t(desc.BaseLevel()) << 8u) | // [MT-WEAVE]
			                                                  (uint32_t(desc.MinLodWarn5()) << 12u)) // [MT-WEAVE]
			                                               : 0u); // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto by_operands = [&](uint32_t st) { // [MT-WEAVE]
			const auto& program = *pair.programs[st]; // [MT-WEAVE]
			const auto& plan    = program.table_plan; // [MT-WEAVE]
			auto&       slots   = table.blocks[st]; // [MT-WEAVE]
			const auto  value   = [&](const ShaderRecompiler::IR::TablePlan::Operand& operand) -> uint32_t { // [MT-WEAVE]
				if (operand.kind == Kind::Immediate) return operand.value; // [MT-WEAVE]
				if (operand.kind == Kind::Slot) return slots[operand.value]; // [MT-WEAVE]
				if (TableCodeOperand(operand)) return TableCodeWord(operand, st == 0 ? pair.vs : pair.ps); // [MT-WEAVE]
				const auto index = operand.value - program.user_data_base; // [MT-WEAVE]
				return index < user_data[st].size() ? user_data[st][index] : 0; // [MT-WEAVE]
			}; // [MT-WEAVE]
			const auto& runs = pair.runs[st]; // [MT-WEAVE]
			for (size_t begin = 0, end = 0; begin < runs.size(); begin = end) { // [MT-WEAVE]
				for (end = begin; end < runs.size() && runs[end].level == runs[begin].level; ++end) { // [MT-WEAVE]
					const auto& run = runs[end]; // [MT-WEAVE]
					if (!locate(value(run.read.low), value(run.read.high), value(run.read.offset), run.read.immediate, // [MT-WEAVE]
					            run.count, table.addresses[end], run.read.bounded, run.read.bounded ? value(run.read.records) : 0)) // [MT-WEAVE]
						return false; // [MT-WEAVE]
				} // [MT-WEAVE]
				for (size_t i = begin; i < end; ++i) reader.Read(table.addresses[i], runs[i].count, slots.data() + runs[i].first); // [MT-WEAVE]
				if (reader.Failed()) return WeaveMiss(Weave::Miss::Memory), false; // H19 // [MT-WEAVE]
			} // [MT-WEAVE]
			for (size_t i = 0; i < plan.images.size(); ++i) { // [MT-WEAVE]
				const auto&             descriptor = plan.images[i]; // [MT-WEAVE]
				std::array<uint32_t, 8> image {}; // [MT-WEAVE]
				for (uint32_t w = 0; w < descriptor.count; ++w) { // [MT-WEAVE]
					image[w] = value(descriptor.words[w]); // [MT-WEAVE]
					words.push_back(image[w] & ~NativeXprLodStatsMask[w]); // [MT-WEAVE]
				} // [MT-WEAVE]
				if (i < program.bindings.lod_stats_count) lod_stats(image); // [MT-WEAVE]
			} // [MT-WEAVE]
			for (const auto& descriptor: plan.samplers) // [MT-WEAVE]
				for (uint32_t w = 0; w < descriptor.count; ++w) words.push_back(value(descriptor.words[w])); // [MT-WEAVE]
			return true; // [MT-WEAVE]
		}; // [MT-WEAVE]
		for (uint32_t st = 0; st < stages; ++st) { // [MT-WEAVE]
			const auto& program = *pair.programs[st]; // [MT-WEAVE]
			const auto& form    = pair.packed[st]; // [MT-WEAVE]
			if (!program.table_plan.indirect.empty()) return false; // H20 // [MT-WEAVE]
			table.indirect[st].clear(); // [MT-WEAVE]
			auto& slots = table.blocks[st]; // [MT-WEAVE]
			slots.resize(program.table_plan.BlockDwords()); // [MT-WEAVE]
			if (table.addresses.size() < pair.runs[st].size()) table.addresses.resize(pair.runs[st].size()); // [MT-WEAVE]
			if (!form.valid || form.runs.size() != pair.runs[st].size() || user_data[st].size() < form.user_words || // [MT-WEAVE]
			    user_data[st].size() > 64) { // [MT-WEAVE]
				if (!by_operands(st)) return false; // [MT-WEAVE]
				continue; // [MT-WEAVE]
			} // [MT-WEAVE]
			const std::array<const uint32_t*, 3> bases {user_data[st].data(), slots.data(), form.constants.data()}; // [MT-WEAVE]
			const auto get   = [&](uint16_t operand) { return bases[operand >> 14u][operand & 0x3fffu]; }; // [MT-WEAVE]
			uint32_t   begin = 0; // [MT-WEAVE]
			for (const auto end: form.level_ends) { // [MT-WEAVE]
				for (auto i = begin; i < end; ++i) { // [MT-WEAVE]
					const auto& run     = form.runs[i]; // [MT-WEAVE]
					const bool  bounded = run.records != TablePair::PackedRun::NotBounded; // [MT-WEAVE]
					if (!locate(get(run.address[0]), get(run.address[1]), get(run.address[2]), run.immediate, run.count, // [MT-WEAVE]
					            table.addresses[i], bounded, bounded ? get(run.records) : 0)) // [MT-WEAVE]
						return false; // [MT-WEAVE]
				} // [MT-WEAVE]
				for (auto i = begin; i < end; ++i) // [MT-WEAVE]
					reader.Read(table.addresses[i], form.runs[i].count, slots.data() + form.runs[i].first); // [MT-WEAVE]
				if (reader.Failed()) return WeaveMiss(Weave::Miss::Memory), false; // H19 // [MT-WEAVE]
				begin = end; // [MT-WEAVE]
			} // [MT-WEAVE]
			const auto first = words.size(); // [MT-WEAVE]
			words.resize(first + form.image_words.size()); // [MT-WEAVE]
			auto*  out = words.data() + first; // [MT-WEAVE]
			size_t at  = 0; // [MT-WEAVE]
			for (size_t i = 0; i < form.image_counts.size(); ++i) { // [MT-WEAVE]
				std::array<uint32_t, 8> image {}; // [MT-WEAVE]
				const uint32_t          count = form.image_counts[i]; // [MT-WEAVE]
				for (uint32_t w = 0; w < count; ++w) { // [MT-WEAVE]
					image[w]    = get(form.image_words[at + w]); // [MT-WEAVE]
					out[at + w] = image[w] & ~NativeXprLodStatsMask[w]; // [MT-WEAVE]
				} // [MT-WEAVE]
				at += count; // [MT-WEAVE]
				if (i < program.bindings.lod_stats_count) lod_stats(image); // [MT-WEAVE]
			} // [MT-WEAVE]
			for (; at < form.image_words.size(); ++at) out[at] = get(form.image_words[at]); // [MT-WEAVE]
		} // [MT-WEAVE]
		return true; // [MT-WEAVE]
	} // [MT-WEAVE]
	RenderDesglose::SampledCall rd_eval(RenderDesglose::YEval, RenderDesglose::NEval); // (render-desglose, solo TECHO)
	auto&      table     = OwnTable();
	const auto stages    = pair.programs[1] != nullptr ? 2u : 1u;
	auto&      resources = m_context.GetGpuResources();
	if (const auto epoch = resources.MappingEpoch(); epoch != table.mapping_epoch) {
		table.mapped.fill(UINT64_MAX);
		table.mapping_epoch = epoch;
	}
	using Kind  = ShaderRecompiler::IR::TablePlan::Operand::Kind;
	auto& words = table.words;
	words.clear();
	table.lod_stats.clear();
	NativeXprReader reader(resources);
	const bool probing = SyncStats::ReadProbe();
	// (KYTY_GPUREAD_PROBE) A run read through `reader`, noted when its memory is GPU-written.
	const auto read_run = [&](uint32_t st, uint32_t index, uint64_t address, uint32_t count, uint32_t first,
	                          uint32_t* out) {
		RenderDesglose::SampledCall rd_read(RenderDesglose::YRead, RenderDesglose::NRead); // (render-desglose)
		TrustedDepth::NoteRun(st, first, count, address); // (trust1: while an XPR depth draw captures its reads)
		if (!probing) {
			reader.Read(address, count, out);
			if (PortR::Verifying() && PortR::t_capture) PortR::NoteRun(st, address, count, out); // (port-r=2: the run, for TableDraw's comparison)
			return;
		}
		// (TSC cycles, not steady_clock: two clock reads per run were 20% of the render thread at the dragon's path.)
		const auto begin = __rdtsc();
		reader.Read(address, count, out);
		if (PortR::Verifying() && PortR::t_capture) PortR::NoteRun(st, address, count, out); // (port-r=2)
		const auto cycles = __rdtsc() - begin;
		const auto ns     = cycles / 4u; // (~4 GHz TSC: a threshold and a total, not a measurement)
		const uint64_t key   = pair.vs * 31u + st * 7919u + index;
		auto&          probe = g_gpu_read_probes[(key * 0x9e3779b97f4a7c15ull) >> 54u];
		const bool     mine  = probe.used && probe.shader == pair.vs && probe.stage == st && probe.run == index;
		if (!mine && ns < 20000) return; // (only runs that waited once are followed)
		const uint64_t hash = XXH3_64bits(out, uint64_t {count} * 4u);
		std::array<uint32_t, 4> words {};
		std::copy_n(out, std::min<uint32_t>(count, 4u), words.begin());
		if (!mine) {
			const auto& plan = pair.programs[st]->table_plan;
			const auto& run  = pair.runs[st][index];
			probe = {.shader = pair.vs, .stage = st, .run = index, .first = first, .count = count, .level = run.level,
			         .address = address, .hash = hash, .now = words, .used = true};
			for (uint32_t slot = first; slot < first + count && slot < plan.cpu.size(); ++slot) {
				probe.cpu += plan.cpu[slot] != 0;
				probe.gpu += slot < plan.gpu.size() && plan.gpu[slot] != 0;
			}
		} else if (probe.hash == hash) {
			++probe.same;
		} else {
			++probe.changed;
			probe.hash   = hash;
			probe.before = probe.now;
			probe.now    = words;
		}
		++probe.reads;
		if (ns >= 20000) {
			++probe.waits;
			probe.wait_ns += ns;
		}
		if (ns >= 20000) {
			// (The clock only after a wait: rare.)
			const auto end = std::chrono::steady_clock::now();
			if (g_gpu_read_start == std::chrono::steady_clock::time_point {}) g_gpu_read_start = end;
			if (end - g_gpu_read_start >= std::chrono::seconds(10)) {
				GpuReadProbePrint();
				g_gpu_read_start = end;
			}
		}
	};
	// (sin-pila, KYTY_SIN_PILA) read_run with the probe off, in a frame of its own size (read_run's is 136 KiB: __chkstk
	// over 34 stack pages a run). The same reads and notes; the probe keeps read_run.
	const bool sin_pila   = !probing && SinPila();
	const auto read_light = [&](uint32_t st, uint64_t address, uint32_t count, uint32_t first, uint32_t* out) {
		RenderDesglose::SampledCall rd_read(RenderDesglose::YRead, RenderDesglose::NRead); // (render-desglose)
		TrustedDepth::NoteRun(st, first, count, address);
		reader.Read(address, count, out);
		if (PortR::Verifying() && PortR::t_capture) PortR::NoteRun(st, address, count, out); // (port-r=2)
	};
	// A run's address, its pages proven mapped and its lines loading.
	// (A bounded run, read through a V#: within its range, NUM_RECORDS bytes or NUM_RECORDS strides, as the normal
	// path's evaluation, which fails past it: so does this one.)
	const auto locate = [&](uint64_t low, uint64_t high, uint32_t offset, int32_t immediate, uint32_t count,
	                        uint64_t& out, bool bounded = false, uint32_t records = 0) {
		RenderDesglose::SampledCall rd_locate(RenderDesglose::YLocate, RenderDesglose::NLocate); // (render-desglose)
		if (bounded) {
			const auto stride = (static_cast<uint32_t>(high) >> 16u) & 0x3fffu;
			const auto size   = stride == 0 ? uint64_t {records} : uint64_t {stride} * records;
			if (immediate < 0 || static_cast<uint64_t>(immediate) + count * 4ull > size) return false;
		}
		const auto address = ((low | high << 32u) & 0x0000fffffffffffcull) + (offset & ~3u) +
		                     static_cast<uint64_t>(int64_t {immediate});
		for (auto page = address >> 14u; page <= (address + count * 4ull - 1) >> 14u; ++page) {
			auto& seen = table.mapped[page & 255u];
			if (seen == page) continue;
			if (!Libs::LibKernel::Memory::IsFullyMapped(page << 14u, 16384)) return false;
			seen = page;
		}
		for (auto line = address & ~63ull; line < address + count * 4ull; line += 64)
			__builtin_prefetch(reinterpret_cast<const void*>(line));
		if (MedirLotes::Track() && LiveCensus::g_render) MedirLotes::NoteRange(address, count * 4ull); // (medir-lotes: paginas)
		out = address;
		return true;
	};
	// (tabla-ligera, KYTY_TABLA_LIGERA; local/tabla-ligera.h) With no per-run hook on in this evaluation (render-desglose,
	// medir-lotes, the trust1/draw1 capture, port-r, the read probe, a speculation's journal): the flat form's runs are
	// located as `locate` does (same bounds, same mapped-page proof, same prefetch) and read with `reader` directly.
	const bool ligera = !probing && TablaLigera::On() && !Techo::On() && !MedirLotes::Track() && !TrustedDepth::t_capture.on &&
	                    !PortR::Verifying() && Spec::Current() == nullptr;
	// (tabla-censo, KYTY_TABLA_CENSO) This evaluation timed by part (1 in 64 of the ligera ones).
	const bool     censo    = ligera && TablaCenso::Muestra();
	const uint64_t censo_t0 = censo ? __rdtsc() : 0;
	struct CensoFin {
		bool     on;
		uint64_t t0;
		uint64_t frame;
		~CensoFin() {
			if (!on) return;
			TablaCenso::t_tot.total += __rdtsc() - t0;
			++TablaCenso::t_tot.evals;
			TablaCenso::Imprimir(frame);
		}
	} censo_fin {censo, censo_t0, censo ? m_context.FrameNumber() : 0};
	const int  prefetch_modo = ligera ? TablaPrefetch::Modo() : 0; // (tabla-prefetch, KYTY_TABLA_SIN_PREFETCH)
	const auto locate_ligero = [&](uint64_t low, uint64_t high, uint32_t offset, int32_t immediate, uint32_t count,
	                               uint64_t& out, bool bounded, uint32_t records) __attribute__((always_inline)) {
		if (bounded) {
			const auto stride = (static_cast<uint32_t>(high) >> 16u) & 0x3fffu;
			const auto size   = stride == 0 ? uint64_t {records} : uint64_t {stride} * records;
			if (immediate < 0 || static_cast<uint64_t>(immediate) + count * 4ull > size) return false;
		}
		const auto address = ((low | high << 32u) & 0x0000fffffffffffcull) + (offset & ~3u) +
		                     static_cast<uint64_t>(int64_t {immediate});
		for (auto page = address >> 14u; page <= (address + count * 4ull - 1) >> 14u; ++page) {
			auto& seen = table.mapped[page & 255u];
			if (seen == page) continue;
			if (!Libs::LibKernel::Memory::IsFullyMapped(page << 14u, 16384)) return false;
			seen = page;
			if (censo) ++TablaCenso::t_tot.misses;
		}
		if (prefetch_modo == 0) {
			for (auto line = address & ~63ull; line < address + count * 4ull; line += 64)
				__builtin_prefetch(reinterpret_cast<const void*>(line));
		} else if (prefetch_modo == 2) {
			__builtin_prefetch(reinterpret_cast<const void*>(address));
		}
		out = address;
		return true;
	};
	// The LOD statistics fields of the T#s (the game reassigns the counters every frame) reach only the shader data
	// (as RebindBuffers computes it), not the set.
	const auto lod_stats = [&](const std::array<uint32_t, 8>& image) {
		ShaderTextureResource desc;
		std::memcpy(&desc, image.data(), sizeof(desc));
		table.lod_stats.push_back(desc.MipStatsCntEn() ? (0x80000000u | desc.MipStatsCntId() |
		                                                  (uint32_t(desc.BaseLevel()) << 8u) |
		                                                  (uint32_t(desc.MinLodWarn5()) << 12u))
		                                               : 0u);
	};
	// A stage from its plan's operands: for user data the flat form cannot index (fewer words than it reads, or more
	// than 64: one beyond them reads 0 here, the flat form's constant 0 stands for those of 64 and up).
	const auto by_operands = [&](uint32_t st) {
		const auto& program = *pair.programs[st];
		const auto& plan    = program.table_plan;
		auto&       slots   = table.blocks[st];
		const auto  value   = [&](const ShaderRecompiler::IR::TablePlan::Operand& operand) -> uint32_t {
			if (operand.kind == Kind::Immediate) return operand.value;
			if (operand.kind == Kind::Slot) return slots[operand.value];
			if (TableCodeOperand(operand)) return TableCodeWord(operand, st == 0 ? pair.vs : pair.ps);
			const auto index = operand.value - program.user_data_base;
			return index < user_data[st].size() ? user_data[st][index] : 0;
		};
		const auto& runs = pair.runs[st];
		for (size_t begin = 0, end = 0; begin < runs.size(); begin = end) {
			for (end = begin; end < runs.size() && runs[end].level == runs[begin].level; ++end) {
				const auto& run = runs[end];
				if (!locate(value(run.read.low), value(run.read.high), value(run.read.offset), run.read.immediate, run.count,
				            table.addresses[end], run.read.bounded, run.read.bounded ? value(run.read.records) : 0))
					return false;
			}
			for (size_t i = begin; i < end; ++i)
				if (sin_pila) read_light(st, table.addresses[i], runs[i].count, runs[i].first, slots.data() + runs[i].first);
				else read_run(st, static_cast<uint32_t>(i), table.addresses[i], runs[i].count, runs[i].first, slots.data() + runs[i].first);
		}
		for (size_t i = 0; i < plan.images.size(); ++i) {
			const auto& descriptor = plan.images[i];
			std::array<uint32_t, 8> image {};
			for (uint32_t w = 0; w < descriptor.count; ++w) {
				image[w] = value(descriptor.words[w]);
				words.push_back(image[w] & ~NativeXprLodStatsMask[w]);
			}
			if (i < program.bindings.lod_stats_count) lod_stats(image);
		}
		for (const auto& descriptor: plan.samplers)
			for (uint32_t w = 0; w < descriptor.count; ++w) words.push_back(value(descriptor.words[w]));
		return true;
	};
	// An address probe's indirect image (IR::TablePlan::IndirectImage): its candidates as resource materialization
	// enumerates them (the same code and readers), in an order of their own (key 0's first, the rest by their words:
	// one set whatever order the records name them in), their count and words in the set's key, the key mapping (by
	// key) in the block. False: the normal path takes it (a table not readable, more candidates or keys than room).
	const auto indirect = [&](uint32_t st) {
		const auto& program = *pair.programs[st];
		auto&       out     = table.indirect[st];
		out.clear();
		if (program.table_plan.indirect.empty()) return true;
		thread_local const auto runtime = [] {
			ShaderRecompiler::IR::SrtRuntime value;
			MaterializationReaders(value);
			return value;
		}();
		const auto& slots   = table.blocks[st];
		const auto  operand = [&](const ShaderRecompiler::IR::TablePlan::Operand& value) -> uint32_t {
			if (value.kind == Kind::Immediate) return value.value;
			if (value.kind == Kind::Slot) return slots[value.value];
			if (TableCodeOperand(value)) return TableCodeWord(value, st == 0 ? pair.vs : pair.ps);
			const auto index = value.value - program.user_data_base;
			return index < user_data[st].size() ? user_data[st][index] : 0;
		};
		const auto address = [&](const ShaderRecompiler::IR::TablePlan::Operand& low,
		                         const ShaderRecompiler::IR::TablePlan::Operand& high) {
			return (uint64_t {operand(low)} | uint64_t {operand(high)} << 32u) & 0x0000ffffffffffffull;
		};
		using Plan = ShaderRecompiler::IR::TablePlan;
		for (const auto& entry: program.table_plan.indirect) {
			auto& found = table.probe;
			if (!ShaderRecompiler::IR::EnumerateAddressProbe(entry.probe, program.info.images[entry.root],
			                                                 address(entry.records_low, entry.records_high),
			                                                 address(entry.heap_low, entry.heap_high), runtime, found))
				return false;
			const auto count = static_cast<uint32_t>(found.descriptors.size());
			if (count == 0 || count > Plan::IndirectCapacity || found.keys.size() > Plan::IndirectMaxKeys ||
			    found.candidates.size() != found.keys.size())
				return false;
			std::array<uint32_t, Plan::IndirectCapacity> order {}, position {};
			for (uint32_t j = 0; j < count; ++j) order[j] = j;
			std::sort(order.begin() + 1, order.begin() + count,
			          [&](uint32_t a, uint32_t b) { return found.descriptors[a].dwords < found.descriptors[b].dwords; });
			for (uint32_t j = 0; j < count; ++j) position[order[j]] = j;
			for (uint32_t j = 0; j < count; ++j) out.push_back(found.descriptors[order[j]]);
			std::array<uint32_t, Plan::IndirectMaxKeys> by_key {};
			const auto keys = static_cast<uint32_t>(found.keys.size());
			for (uint32_t k = 0; k < keys; ++k) by_key[k] = k;
			std::sort(by_key.begin(), by_key.begin() + keys,
			          [&](uint32_t a, uint32_t b) { return found.keys[a] < found.keys[b]; });
			auto* mapping = table.blocks[st].data() + entry.mapping;
			mapping[0]    = keys;
			for (uint32_t k = 0; k < keys; ++k) {
				mapping[1 + 2 * k] = found.keys[by_key[k]];
				mapping[2 + 2 * k] = position[found.candidates[by_key[k]]];
			}
			words.push_back(count);
			for (const auto& candidate: out) words.insert(words.end(), candidate.dwords.begin(), candidate.dwords.end());
		}
		return true;
	};
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program = *pair.programs[st];
		const auto& form    = pair.packed[st];
		// (Slots no stage reads keep what an earlier draw left: the block carries them unread.)
		auto& slots = table.blocks[st];
		slots.resize(program.table_plan.BlockDwords());
		if (table.addresses.size() < pair.runs[st].size()) table.addresses.resize(pair.runs[st].size());
		if (!form.valid || form.runs.size() != pair.runs[st].size() || user_data[st].size() < form.user_words ||
		    user_data[st].size() > 64) {
			if (!by_operands(st) || !indirect(st)) return false;
			continue;
		}
		// The flat form (TablePair::packed): every operand one load from one of three arrays. A level's addresses are
		// known together: their lines load at once (the guest's tables are cold).
		const std::array<const uint32_t*, 3> bases {user_data[st].data(), slots.data(), form.constants.data()};
		const auto get = [&](uint16_t operand) { return bases[operand >> 14u][operand & 0x3fffu]; };
		uint32_t   begin = 0;
		if (ligera && censo) {
			// (tabla-censo) The same runs, addresses and words as the ligera loop below, timed by part.
			for (const auto end: form.level_ends) {
				const uint64_t l0 = __rdtsc();
				for (auto i = begin; i < end; ++i) {
					const auto& run     = form.runs[i];
					const bool  bounded = run.records != TablePair::PackedRun::NotBounded;
					if (!locate_ligero(get(run.address[0]), get(run.address[1]), get(run.address[2]), run.immediate, run.count,
					                   table.addresses[i], bounded, bounded ? get(run.records) : 0))
						return false;
				}
				const uint64_t l1 = __rdtsc();
				TablaCenso::t_tot.locate += l1 - l0;
				// (12-12: rdtsc por nivel, no por tramo; el camino de cada tramo se cuenta fuera del reloj)
				for (auto i = begin; i < end; ++i)
					reader.Read(table.addresses[i], form.runs[i].count, slots.data() + form.runs[i].first);
				const uint64_t r1 = __rdtsc();
				TablaCenso::t_tot.read += r1 - l1;
				for (auto i = begin; i < end; ++i) {
					++TablaCenso::t_tot.path[reader.Path(table.addresses[i], form.runs[i].count)];
					++TablaCenso::t_tot.runs;
					TablaCenso::t_tot.words += form.runs[i].count;
				}
				TablaCenso::t_tot.excl += __rdtsc() - r1;
				const uint64_t n0 = __rdtsc();
				for (auto i = begin; i < end; ++i)
					TablaCenso::Nota(reinterpret_cast<uintptr_t>(&pair) * 0x9e3779b97f4a7c15ull + st * 0x10001u + i,
					                 table.addresses[i], slots.data() + form.runs[i].first, form.runs[i].count);
				TablaCenso::t_tot.excl += __rdtsc() - n0; // (the census's own cost, out of the total)
				begin = end;
			}
		} else if (ligera) {
			// (tabla-ligera) The same runs, addresses and words as below, without the per-run diagnostic hooks (none is on).
			for (const auto end: form.level_ends) {
				for (auto i = begin; i < end; ++i) {
					const auto& run     = form.runs[i];
					const bool  bounded = run.records != TablePair::PackedRun::NotBounded;
					if (!locate_ligero(get(run.address[0]), get(run.address[1]), get(run.address[2]), run.immediate, run.count,
					                   table.addresses[i], bounded, bounded ? get(run.records) : 0))
						return false;
				}
				for (auto i = begin; i < end; ++i)
					reader.Read(table.addresses[i], form.runs[i].count, slots.data() + form.runs[i].first);
				begin = end;
			}
		}
		for (const auto end: ligera ? std::span<const uint16_t> {} : form.level_ends) {
			for (auto i = begin; i < end; ++i) {
				const auto& run     = form.runs[i];
				const bool  bounded = run.records != TablePair::PackedRun::NotBounded;
				if (!locate(get(run.address[0]), get(run.address[1]), get(run.address[2]), run.immediate, run.count,
				            table.addresses[i], bounded, bounded ? get(run.records) : 0))
					return false;
			}
			for (auto i = begin; i < end; ++i)
				if (sin_pila) read_light(st, table.addresses[i], form.runs[i].count, form.runs[i].first, slots.data() + form.runs[i].first);
				else read_run(st, i, table.addresses[i], form.runs[i].count, form.runs[i].first, slots.data() + form.runs[i].first);
			begin = end;
		}
		const auto first = words.size();
		words.resize(first + form.image_words.size());
		auto*  out = words.data() + first;
		size_t at  = 0;
		for (size_t i = 0; i < form.image_counts.size(); ++i) {
			std::array<uint32_t, 8> image {};
			const uint32_t          count = form.image_counts[i];
			for (uint32_t w = 0; w < count; ++w) {
				image[w]    = get(form.image_words[at + w]);
				out[at + w] = image[w] & ~NativeXprLodStatsMask[w];
			}
			at += count;
			if (i < program.bindings.lod_stats_count) lod_stats(image);
		}
		for (; at < form.image_words.size(); ++at) out[at] = get(form.image_words[at]);
		if (!indirect(st)) return false;
	}
	if ((Techo::On() && RenderDesglose::RepiteOn()) || RenderDesglose::t_memo_dispatch) { // (render-desglose: repite, KYTY_TECHO=1 + KYTY_REPITE=1; reuso-memo: KYTY_MEMO_DISPATCH, dispatches)
		uint64_t content = XXH3_64bits_withSeed(words.data(), words.size() * sizeof(uint32_t), reinterpret_cast<uintptr_t>(&pair));
		for (uint32_t st = 0; st < stages; ++st)
			content = XXH3_64bits_withSeed(table.blocks[st].data(), table.blocks[st].size() * sizeof(uint32_t), content);
		// (table.addresses holds the last stage's runs: the stages share it.)
		const auto runs  = std::min<size_t>(pair.runs[stages - 1].size(), table.addresses.size());
		const auto where = XXH3_64bits_withSeed(table.addresses.data(), runs * sizeof(uint64_t), reinterpret_cast<uintptr_t>(&pair));
		RenderDesglose::NoteEval(content, where, m_context.FrameNumber());
	}
	return true;
}

// The image set of the words TableEvaluate made: the last one when they are the same, else the pair's set for them
// (`variant` null: a dispatch's), proven current. Null: the normal path takes the draw or dispatch.
RenderExecutor::TableImageSet* RenderExecutor::TableSet(CommandBuffer& buffer, TablePair& pair, // [MT-WEAVE]
                                                        const TableVariant*       variant, // [MT-WEAVE]
                                                        const NativeXprDrawState* draw_state) { // [MT-WEAVE]
	return TableSetT<Mt::TablaPol::Politica::Serie>(buffer, pair, variant, draw_state); // [MT-WEAVE]
} // [MT-WEAVE]
// (traslado weave parte 1) Pol::worker: un worker no crea ni valida sets: solo el ya probado por el hilo GPU (TableSetWeave) o hueco. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), table-xpr.inc TableSet<Weave::Worker>: con Serie el cuerpo es el de antes. // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
RenderExecutor::TableImageSet* RenderExecutor::TableSetT(CommandBuffer& buffer, TablePair& pair, // [MT-WEAVE]
                                                         const TableVariant*       variant, // [MT-WEAVE]
                                                         const NativeXprDrawState* draw_state) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DSW (GPL-2) TableSet<Weave::Worker>, gancho H21. Un set lo hacen, reintentan, // [MT-WEAVE]
	// retiran y barren el hilo de GPU: el worker toma el que el par ya tiene para las palabras (pair.sets, solo leido bajo // [MT-WEAVE]
	// el CatalogRead de TableTryT/TableContinueT) o la draw es un hueco. Su validacion, si no esta probada, es una necesidad // [MT-WEAVE]
	// del turno; su ultima uso y los ultimos sets del par, sellos del turno (nada escrito aqui). // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		WeaveMiss(Weave::Miss::Set); // [MT-WEAVE]
		auto&       scratch = WeaveHere(); // [MT-WEAVE]
		const auto& words   = scratch.table.words; // [MT-WEAVE]
		auto&       hint    = scratch.set_hints[(reinterpret_cast<uintptr_t>(&pair) * 0x9e3779b97f4a7c15ull) >> 56u]; // [MT-WEAVE]
		auto*       set     = hint.first == &pair ? hint.second : nullptr; // [MT-WEAVE]
		if (set == nullptr || set->words != words) { // [MT-WEAVE]
			const auto found = pair.sets.find(XXH3_64bits(words.data(), words.size() * sizeof(uint32_t))); // [MT-WEAVE]
			set = found != pair.sets.end() && found->second->words == words ? found->second.get() : nullptr; // [MT-WEAVE]
			if (set == nullptr) return Weave::Cuenta(Weave::g_set_why, Weave::SetWhy::NoExiste), nullptr; // [MT-WEAVE]
			hint = {&pair, set}; // [MT-WEAVE]
		} // [MT-WEAVE]
		if (set->refused) return Weave::Cuenta(Weave::g_set_why, Weave::SetWhy::Rechazado), nullptr; // [MT-WEAVE]
		if (set->bda_generation != BufferCache::BdaTableGeneration()) return Weave::Cuenta(Weave::g_set_why, Weave::SetWhy::Bda), nullptr; // [MT-WEAVE]
		// (fork) Sin probar para el worker: el turno lo valida en su sitio (NeedKind::Validate), no es hueco. // [MT-WEAVE]
		if (!scratch.SetProven(*this, *set)) { // [MT-WEAVE]
			scratch.NoteNeed(Weave::NeedKind::Validate, nullptr, set, 0); // [MT-WEAVE]
			Weave::g_set_validar.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
		} // [MT-WEAVE]
		return set; // [MT-WEAVE]
	} // [MT-WEAVE]
	if constexpr (Pol::worker) return TableSetWeave(pair); // [MT-WEAVE]
	if (m_weave_grab != nullptr) return TableSetWeave(pair); // [MT-WEAVE] (int-weave2-b3: un worker no crea ni valida sets)
	auto&       table = OwnTable();
	const auto& words = table.words;
	const auto  frame = m_context.FrameNumber();
	auto*       set   = pair.last_set[Role()];
	if (set == nullptr || set->words != words) {
		auto* const last     = set;
		auto* const previous = pair.previous_set[Role()];
		// (The set before the last next, without the words' hash or the map's cold bucket and node.)
		if ((kyty_local_table_mru.load(std::memory_order_relaxed) & 4u) != 0 && previous != nullptr && previous != last &&
		    !previous->refused && previous->words == words) {
			set = previous;
		} else {
			const auto found = pair.sets.find(XXH3_64bits(words.data(), words.size() * sizeof(uint32_t)));
			set              = found != pair.sets.end() && found->second->words == words ? found->second.get() : nullptr;
			if (set == nullptr || (set->refused && frame >= set->validated_frame[0] + TableImageSet::RetryFrames))
				set = TableResolveSet(buffer, pair, variant, draw_state, words);
		}
		// (TableResolveSet may have cleared both: a set it replaced.)
		if (last != nullptr && pair.last_set[Role()] == last) pair.previous_set[Role()] = last;
		pair.last_set[Role()] = set;
		if (set == nullptr) return nullptr; // (a program still translating)
	}
	// (tej-lagmedida) solo si cambia: la sombra y el render usan los mismos sets; una escritura por draw del trabajador
	// quitaba la linea al render en cada draw (coherencia entre nucleos/CCD). Una vez por fotograma basta.
	if (set->used_frame.load(std::memory_order_relaxed) != frame) set->used_frame.store(frame, std::memory_order_relaxed);
	if (set->refused) {
		if (Huecos::Img() && Spec::Current() != nullptr && std::string_view(set->refused_hole) == "table: refused set (image)") {
			Huecos::Add(static_cast<Huecos::Counter>(Huecos::ImgEmpty + std::min<uint8_t>(set->img_why, 3)));
			Huecos::g_top_img.Note(pair.vs, pair.ps);
		}
		return LiveCounters::Add(LiveCounters::TableRefusedSets), Spec::Refuse(set->refused_hole), nullptr;
	}
	if (!TableValidateSet(*set)) {
		if (Spec::Current() != nullptr) {
			if (Huecos::Set()) {
				Huecos::Add(Huecos::t_set_fail);
				Huecos::t_set_fail = Huecos::SetFailCurrent;
			}
			return Spec::Refuse("table: set validation"), nullptr;
		}
		// Resolved again at the next draw that uses it.
		const auto write = CatalogWrite();
		if (table.last_set == set) table.last_set = nullptr;
		pair.last_set.fill(nullptr);
		pair.previous_set.fill(nullptr);
		++table.epoch;
		const auto found = pair.sets.find(XXH3_64bits(set->words.data(), set->words.size() * sizeof(uint32_t)));
		if (Weave::Active()) Weave::NoteFreed(set); // [MT-WEAVE] (DSW)
		NativeXprRetireSet(set->pool, set->set);
		if (found != pair.sets.end() && found->second.get() == set) pair.sets.erase(found);
		return nullptr;
	}
	// Unused image sets leave once a second (the catalog's owner drops them).
	if (Role() == 0 && frame >= table.collected + 60) {
		const auto write = CatalogWrite();
		table.collected  = frame;
		for (auto* pairs: {&table.pairs, &table.dispatches})
			for (auto& [key, held]: *pairs)
				std::erase_if(held.sets, [&](auto& item) {
					if (item.second->used_frame.load(std::memory_order_relaxed) + 60 >= frame) return false;
					held.last_set.fill(nullptr);
					held.previous_set.fill(nullptr);
					if (table.last_set == item.second.get()) table.last_set = nullptr;
					++table.epoch;
					if (Weave::Active()) Weave::NoteFreed(item.second.get()); // [MT-WEAVE] (DSW)
					NativeXprRetireSet(item.second->pool, item.second->set);
					return true;
				});
	}
	return set;
}

// The pair's blocks (TableEvaluate read their slots): each stage's buffers' device addresses and sizes in dwords
// after its slots, in the table upload ring. A read-only V# is resolved once (TableXpr::resolved); a written one
// is obtained as written at every use, as the normal path's NativeStorageBuffer (the buffer cache tracks the GPU's
// writes). False: a buffer the shaders cannot take.
// The V#s' words and their resolved entries (TableXpr::entries), as soon as TableEvaluate made the slots they are read
// from: the entries' lines (a 4 MiB direct-mapped table: TLB misses too) load while the image set is found (TableSet).
void RenderExecutor::TableGather(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) { // [MT-WEAVE]
	TableGatherT<Mt::TablaPol::Politica::Serie>(pair, user_data); // [MT-WEAVE]
} // [MT-WEAVE]
// (traslado weave parte 1) Pol::worker: las entradas a su propia tabla; nada compartido que escribir. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), table-xpr.inc TableGather<Weave::Worker>: con Serie el cuerpo es el de antes. // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
void RenderExecutor::TableGatherT(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DSW (GPL-2) TableGather<Weave::Worker>: las entradas, las del worker. // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		using Kind        = ShaderRecompiler::IR::TablePlan::Operand::Kind; // [MT-WEAVE]
		auto&      table  = WeaveHere().table; // [MT-WEAVE]
		const auto stages = pair.programs[1] != nullptr ? 2u : 1u; // [MT-WEAVE]
		for (uint32_t st = 0; st < stages; ++st) { // [MT-WEAVE]
			const auto& program = *pair.programs[st]; // [MT-WEAVE]
			const auto& plan    = program.table_plan; // [MT-WEAVE]
			const auto& block   = table.blocks[st]; // [MT-WEAVE]
			auto&       entries = table.entries[st]; // [MT-WEAVE]
			entries.resize(plan.buffers.size()); // [MT-WEAVE]
			const auto& form = pair.packed[st]; // [MT-WEAVE]
			const bool  flat = form.valid && form.buffer_words.size() == 4 * plan.buffers.size() && // [MT-WEAVE]
			                  user_data[st].size() >= form.user_words && user_data[st].size() <= 64; // [MT-WEAVE]
			const std::array<const uint32_t*, 3> bases {user_data[st].data(), block.data(), form.constants.data()}; // [MT-WEAVE]
			const bool memo = kyty_local_table_gather_memo.load(std::memory_order_relaxed) != 0; // [MT-WEAVE]
			for (size_t i = 0; i < plan.buffers.size(); ++i) { // [MT-WEAVE]
				auto& [words4, entry] = entries[i]; // [MT-WEAVE]
				std::array<uint32_t, 4> fresh; // [MT-WEAVE]
				if (flat) { // [MT-WEAVE]
					for (uint32_t w = 0; w < 4; ++w) { // [MT-WEAVE]
						const auto operand = form.buffer_words[4 * i + w]; // [MT-WEAVE]
						fresh[w]           = bases[operand >> 14u][operand & 0x3fffu]; // [MT-WEAVE]
					} // [MT-WEAVE]
				} else { // [MT-WEAVE]
					for (uint32_t w = 0; w < 4; ++w) { // [MT-WEAVE]
						const auto& operand = plan.buffers[i][w]; // [MT-WEAVE]
						fresh[w] = operand.kind == Kind::Immediate ? operand.value // [MT-WEAVE]
						           : operand.kind == Kind::Slot    ? block[operand.value] // [MT-WEAVE]
						           : TableCodeOperand(operand)     ? TableCodeWord(operand, st == 0 ? pair.vs : pair.ps) // [MT-WEAVE]
						           : operand.value - program.user_data_base < user_data[st].size() // [MT-WEAVE]
						               ? user_data[st][operand.value - program.user_data_base] // [MT-WEAVE]
						               : 0; // [MT-WEAVE]
					} // [MT-WEAVE]
				} // [MT-WEAVE]
				if (!(memo && entry != nullptr && words4 == fresh)) { // [MT-WEAVE]
					words4 = fresh; // [MT-WEAVE]
					entry  = &table.resolved[XXH3_64bits(words4.data(), sizeof(words4)) & (TableXpr::ResolvedEntries - 1)]; // [MT-WEAVE]
				} // [MT-WEAVE]
			} // [MT-WEAVE]
		} // [MT-WEAVE]
		table.gathered = &pair; // [MT-WEAVE]
		return; // [MT-WEAVE]
	} // [MT-WEAVE]
	RenderDesglose::SampledCall rd_gather(RenderDesglose::YGather, RenderDesglose::NGather); // (render-desglose, solo TECHO)
	using Kind        = ShaderRecompiler::IR::TablePlan::Operand::Kind;
	auto&      table  = OwnTable();
	const auto stages = pair.programs[1] != nullptr ? 2u : 1u;
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program = *pair.programs[st];
		const auto& plan    = program.table_plan;
		const auto& block   = table.blocks[st];
		auto&       entries = table.entries[st];
		entries.resize(plan.buffers.size());
		const auto& form = pair.packed[st];
		const bool  flat = form.valid && form.buffer_words.size() == 4 * plan.buffers.size() &&
		                  user_data[st].size() >= form.user_words && user_data[st].size() <= 64;
		const std::array<const uint32_t*, 3> bases {user_data[st].data(), block.data(), form.constants.data()};
		const bool memo = kyty_local_table_gather_memo.load(std::memory_order_relaxed) != 0; // (KYTY_TABLE_GATHER_MEMO)
		uint32_t   memo_hits = 0;
		for (size_t i = 0; i < plan.buffers.size(); ++i) {
			auto& [words4, entry] = entries[i];
			std::array<uint32_t, 4> fresh;
			if (flat) {
				for (uint32_t w = 0; w < 4; ++w) {
					const auto operand = form.buffer_words[4 * i + w];
					fresh[w]           = bases[operand >> 14u][operand & 0x3fffu];
				}
			} else {
				for (uint32_t w = 0; w < 4; ++w) {
					const auto& operand = plan.buffers[i][w];
					fresh[w] = operand.kind == Kind::Immediate ? operand.value
					           : operand.kind == Kind::Slot    ? block[operand.value]
					           : TableCodeOperand(operand)     ? TableCodeWord(operand, st == 0 ? pair.vs : pair.ps)
					           : operand.value - program.user_data_base < user_data[st].size()
					               ? user_data[st][operand.value - program.user_data_base]
					               : 0;
				}
			}
			// (The same words as gathered last at this index hash to the same entry: kept, no hash; the prefetch stays, the
			// line is what TableBlocks reads.)
			if (memo && entry != nullptr && words4 == fresh) {
				++memo_hits;
			} else {
				words4 = fresh;
				entry  = &table.resolved[XXH3_64bits(words4.data(), sizeof(words4)) & (TableXpr::ResolvedEntries - 1)];
			}
			__builtin_prefetch(entry);
		}
		if (memo_hits != 0) LiveCounters::Add(LiveCounters::TableGatherMemoHits, memo_hits);
	}
	table.gathered = &pair;
}

// KYTY_TABLE_WATCH=<hash>:<sgpr>:<offset>[:<limit>],... (or ;): a diagnostic of those programs' table dispatches. The
// V# at the user data pointer s<sgpr>, s<sgpr+1> plus <offset>: its buffer's first dwords as guest memory holds them
// before the blocks are made, printed ("ODD") when dword 2 exceeds <limit> (default 32), and every 4096th use. When the
// block gives the program a copy in the table upload ring, the copy is compared with them ("RING MISMATCH") and again
// once the GPU ran the dispatch ("RING CHANGED": the ring was reused under it); when it gives a cached buffer, a copy of
// its bytes made on the GPU just before the dispatch is compared with them once it ran ("DEVICE MISMATCH": the buffer
// held other bytes than the guest's). (The culling programs' plane loops run dword 2 times: a garbage count hung the
// GPU, 10-13.)
// (bloques juntos / censo bloques) Counters of KYTY_BLOQUES_JUNTOS (ring windows) and KYTY_CENSO_BLOQUES (ring copies
// inside an earlier copy's window; the checks' and the copy's cycles), one '[censo-bloques]' line every 5 s.
namespace BloquesJuntos {
struct State {
	std::atomic<uint64_t> copies {0}, inside {0}, bytes {0}, inside_bytes {0}, total_cycles {0}, copy_cycles {0};
	std::atomic<uint64_t> taken {0}, windows {0}, window_bytes {0}, checked {0}, mismatches {0};
	std::atomic<uint64_t> c_dirty {0}, c_epochs {0}, c_juntos {0}, c_censo {0}; // (desglose de las comprobaciones, ciclos)
	std::atomic<int64_t>  since_ns {0};
	std::atomic<uint64_t> since_tsc {0};
};
inline State g;
// (render-nativo F6g) El modo: KYTY_BLOQUES_JUNTOS=0/1/2 fijo como antes; sin el, el valor de KYTY_BLOQUES_JUNTOS_AB en la
// ventana de KYTY_CONVAR_AB (0 fuera de ella): =1 ventanas de paginas en el anillo, =2 ventanas comprobadas contra la
// copia de siempre (la que se usa). Cambiar en caliente es seguro: una ventana solo vale en su tick, observacion y epoca
// de CPU, y con 0 no se mira ninguna.
inline int Modo() {
	static const int fijo = [] {
		const char* v = std::getenv("KYTY_BLOQUES_JUNTOS");
		return v == nullptr || *v == '\0' ? -1 : std::atoi(v);
	}();
	if (fijo >= 0) return fijo;
	static std::atomic<int>* slot = nullptr;
	const int                v    = AbInterruptores::Cached(slot, "KYTY_BLOQUES_JUNTOS_AB");
	return v == 1 || v == 2 ? v : 0;
}
inline void NoteMismatch(uint64_t address, uint64_t size) {
	if (g.mismatches.fetch_add(1, std::memory_order_relaxed) < 16)
		std::printf("[censo-bloques] DIFERENCIA ventana vs copia en 0x%llx (%llu bytes)\n",
		            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size));
}
inline void MaybeReport() {
	const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch()).count();
	int64_t since = g.since_ns.load(std::memory_order_relaxed);
	if (since == 0) {
		g.since_ns.store(now, std::memory_order_relaxed);
		g.since_tsc.store(__rdtsc(), std::memory_order_relaxed);
		return;
	}
	if (now - since < 5000000000ll || !g.since_ns.compare_exchange_strong(since, now)) return;
	const uint64_t tsc  = __rdtsc();
	const double   nspc = static_cast<double>(now - since) /
	                    static_cast<double>(std::max<uint64_t>(1, tsc - g.since_tsc.exchange(tsc)));
	const auto  take   = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const auto  copies = take(g.copies), inside = take(g.inside), bytes = take(g.bytes), ib = take(g.inside_bytes);
	const auto  total = take(g.total_cycles), copy = take(g.copy_cycles);
	const auto  taken = take(g.taken), windows = take(g.windows), wbytes = take(g.window_bytes), checked = take(g.checked);
	const double n     = static_cast<double>(std::max<uint64_t>(1, copies));
	const auto  cd = take(g.c_dirty), ce = take(g.c_epochs), cj = take(g.c_juntos), cc = take(g.c_censo);
	std::printf("[censo-bloques] desglose por copia (ns): CPU-sucio/GPU-escrito %.0f | tick+observacion+epoca CPU %.0f | "
	            "ventanas juntos (sin copiar) %.0f | censo propio %.0f | resto (contadores, especulacion, f0, entrada) %.0f\n",
	            cd * nspc / n, ce * nspc / n, cj * nspc / n, cc * nspc / n,
	            (static_cast<double>(total - std::min(total, copy)) - cd - ce - cj - cc) * nspc / n);
	std::printf("[censo-bloques] 5 s: copias %llu (%.1f MB) | dentro de ventana previa %.1f%% (%.1f%% bytes) | por copia: "
	            "total %.0f ns = comprobaciones %.0f + Map/lectura/Commit %.0f | juntos: ventanas %llu (%.1f MB) tomadas %llu "
	            "comprobadas %llu diferencias %llu\n",
	            static_cast<unsigned long long>(copies), bytes / 1e6, 100.0 * inside / n,
	            bytes == 0 ? 0.0 : 100.0 * ib / bytes, total * nspc / n, (total - std::min(total, copy)) * nspc / n,
	            copy * nspc / n, static_cast<unsigned long long>(windows), wbytes / 1e6,
	            static_cast<unsigned long long>(taken), static_cast<unsigned long long>(checked),
	            static_cast<unsigned long long>(g.mismatches.load(std::memory_order_relaxed)));
}
inline void NoteCenso(bool inside, uint64_t size, uint64_t total, uint64_t copy) {
	g.copies.fetch_add(1, std::memory_order_relaxed);
	g.bytes.fetch_add(size, std::memory_order_relaxed);
	if (inside) {
		g.inside.fetch_add(1, std::memory_order_relaxed);
		g.inside_bytes.fetch_add(size, std::memory_order_relaxed);
	}
	g.total_cycles.fetch_add(total, std::memory_order_relaxed);
	g.copy_cycles.fetch_add(copy, std::memory_order_relaxed);
	MaybeReport();
}
} // namespace BloquesJuntos

namespace TableWatchState {
struct Watch {
	uint64_t hash;
	uint32_t sgpr, offset, limit;
	uint64_t uses;
	std::atomic<uint64_t> checked {0}, mismatches {0}; // (GPU-side comparisons done, failed)
};
struct Current {
	Watch*                  watch = nullptr;
	uint64_t                table = 0;
	std::array<uint32_t, 4> words {};
	std::array<uint32_t, 8> dwords {};
	bool                    read   = false;
	vk::DeviceAddress       device = 0;
};
// The last watched dispatches as they were recorded: a stall (DeviceFault::ReportStall) compares the stalled ones' block
// and V# bytes in the ring with what the ring holds then ("STALL-WATCH": the hanging dispatch itself, whose own check
// after it ran never comes).
struct Recorded {
	uint64_t                tick = 0, hash = 0;
	vk::DeviceAddress       block_address = 0, device = 0;
	const uint8_t*          block_host = nullptr; // (in the mapped ring)
	std::vector<uint32_t>   block;
	const uint8_t*          ring_host = nullptr; // the V#'s copy in the ring, if it is one
	std::array<uint32_t, 8> ring {}, guest {};
	uint64_t                indirect = 0;     // the arguments' guest address of an indirect dispatch
	bool                    chained  = false; // no barrier before it (CommandBuffer::ComputeChainPending)
};
static std::mutex                g_recorded_mutex;
static std::array<Recorded, 256> g_recorded;
static size_t                    g_recorded_next = 0;
thread_local size_t              g_recorded_last = SIZE_MAX; // (this thread's last, for TableWatchDispatch)
static void StallDump(uint64_t reached) {
	std::lock_guard lock(g_recorded_mutex);
	for (size_t i = g_recorded_next > g_recorded.size() ? g_recorded_next - g_recorded.size() : 0; i < g_recorded_next; ++i) {
		const auto& r = g_recorded[i % g_recorded.size()];
		if (r.tick <= reached || r.tick > reached + 64) continue;
		size_t first = r.block.size();
		for (size_t n = 0; n < r.block.size() && first == r.block.size(); ++n)
			if (std::memcmp(r.block_host + n * 4, &r.block[n], 4) != 0) first = n;
		uint32_t block_now = 0;
		if (first < r.block.size()) std::memcpy(&block_now, r.block_host + first * 4, 4);
		std::array<uint32_t, 8> ring_now {};
		if (r.ring_host != nullptr) std::memcpy(ring_now.data(), r.ring_host, sizeof(ring_now));
		std::printf("STALL-WATCH tick %llu %016llx%s%s: block 0x%llx (%zu dwords) %s dword %zu %08x -> %08x; V# at 0x%llx "
		            "(%s): guest %08x %08x %08x %08x, ring then %08x %08x %08x %08x, now %08x %08x %08x %08x\n",
		            static_cast<unsigned long long>(r.tick), static_cast<unsigned long long>(r.hash),
		            r.indirect != 0 ? " indirect" : "", r.chained ? " chained" : "",
		            static_cast<unsigned long long>(r.block_address), r.block.size(),
		            first < r.block.size() ? "CHANGED at" : "same, last", first < r.block.size() ? first : r.block.size(),
		            first < r.block.size() ? r.block[first] : 0u, block_now, static_cast<unsigned long long>(r.device),
		            r.ring_host != nullptr ? "ring" : "cached buffer", r.guest[0], r.guest[1], r.guest[2], r.guest[3],
		            r.ring[0], r.ring[1], r.ring[2], r.ring[3], ring_now[0], ring_now[1], ring_now[2], ring_now[3]);
	}
	std::fflush(stdout);
}
static std::deque<Watch>& Watches() {
	static std::deque<Watch> watches;
	static const bool        parsed = [] {
		const char* value = std::getenv("KYTY_TABLE_WATCH");
		for (const char* at = value; at != nullptr && *at != '\0';) {
			char*          end  = nullptr;
			const uint64_t hash = std::strtoull(at, &end, 16);
			if (end == nullptr || *end != ':') break;
			const auto sgpr = static_cast<uint32_t>(std::strtoul(end + 1, &end, 10));
			if (*end != ':') break;
			const auto offset = static_cast<uint32_t>(std::strtoul(end + 1, &end, 10));
			uint32_t   limit  = 32;
			if (*end == ':') limit = static_cast<uint32_t>(std::strtoul(end + 1, &end, 10));
			auto& watch  = watches.emplace_back();
			watch.hash   = hash;
			watch.sgpr   = sgpr;
			watch.offset = offset;
			watch.limit  = limit;
			watch.uses   = 0;
			if (*end != ',' && *end != ';') break;
			at = end + 1;
		}
		if (!watches.empty()) DeviceFault::g_stall_dump.store(&StallDump, std::memory_order_release);
		return true;
	}();
	(void)parsed;
	return watches;
}
thread_local Current g_current;
} // namespace TableWatchState

// Before the blocks: the watched V# and its buffer's bytes.
static void TableWatchBegin(const ShaderRecompiler::IR::CompiledShaderInfo& program, std::span<const uint32_t> user_data) {
	auto& current = TableWatchState::g_current;
	current.watch = nullptr;
	auto& watches = TableWatchState::Watches();
	if (watches.empty()) return;
	for (auto& watch : watches) {
		if (watch.hash != program.shader_hash || watch.sgpr + 1 >= user_data.size()) continue;
		current       = {.watch = &watch};
		current.table = user_data[watch.sgpr] | uint64_t {user_data[watch.sgpr + 1] & 0xffffu} << 32u;
		current.read  = Libs::LibKernel::Memory::TryReadBackingToHost(current.table + watch.offset, current.words.data(), 16);
		if (current.read) {
			ShaderBufferResource descriptor;
			std::copy_n(current.words.begin(), 4, descriptor.fields);
			current.read = descriptor.Base48() != 0 &&
			               Libs::LibKernel::Memory::TryReadBackingToHost(descriptor.Base48(), current.dwords.data(),
			                                                             sizeof(current.dwords));
		}
		return;
	}
}

// TableBlocks: the device address a block gives the buffer of these V# words.
static void TableWatchNote(const std::array<uint32_t, 4>& words, vk::DeviceAddress device) {
	auto& current = TableWatchState::g_current;
	if (current.watch != nullptr && current.device == 0 && words == current.words) current.device = device;
}

// After the blocks, before the dispatch is recorded into `vk_buffer`: printed, and what the GPU reads checked once it ran
// the dispatch (`scheduler`: the main executor's own translation, else no check). The program's block (`block`, copied
// to `block_address` in the ring) is checked the same way ("BLOCK CHANGED": the device addresses it reads were
// overwritten before it ran; a ring reuse between the GPU finishing and the check running would show too), and kept
// for a stall (TableWatchState::StallDump). The GPU copy of a cached buffer's bytes needs KYTY_TABLE_WATCH_GPU=1: its
// barrier orders the dispatch after all earlier work, which would hide a missing dependency.
static void TableWatchEnd(const StreamBuffer& upload, BufferCache& cache, GraphicContext& graphics,
                          CommandScheduler* scheduler, vk::CommandBuffer vk_buffer, vk::DeviceAddress block_address,
                          std::span<const uint32_t> block) {
	auto& current = TableWatchState::g_current;
	if (current.watch == nullptr) return;
	if (const auto ring_base = upload.BufferDeviceAddress(), bytes = block.size_bytes();
	    scheduler != nullptr && block_address >= ring_base && bytes != 0 &&
	    block_address - ring_base + bytes <= upload.Mapped().size()) {
		const auto* at = upload.Mapped().data() + (block_address - ring_base);
		if (std::memcmp(at, block.data(), bytes) != 0)
			std::printf("TABLE_WATCH %016llx BLOCK MISMATCH at record: 0x%llx\n",
			            static_cast<unsigned long long>(current.watch->hash),
			            static_cast<unsigned long long>(block_address));
		scheduler->DeferOperation([at, copy = std::vector<uint32_t>(block.begin(), block.end()), hash = current.watch->hash,
		                           block_address] {
			if (std::memcmp(at, copy.data(), copy.size() * sizeof(uint32_t)) == 0) return;
			size_t first = 0;
			while (first < copy.size() && std::memcmp(at + first * 4, &copy[first], 4) == 0) ++first;
			uint32_t now = 0;
			std::memcpy(&now, at + first * 4, 4);
			std::printf("TABLE_WATCH %016llx BLOCK CHANGED before the GPU finished: 0x%llx dword %zu of %zu was %08x now "
			            "%08x\n",
			            static_cast<unsigned long long>(hash), static_cast<unsigned long long>(block_address), first,
			            copy.size(), first < copy.size() ? copy[first] : 0u, now);
		});
	}
	auto& watch   = *current.watch;
	current.watch = nullptr;
	const auto              ring_base = upload.BufferDeviceAddress();
	const auto              mapped    = upload.Mapped();
	const bool              in_ring   = current.device >= ring_base && !mapped.empty() &&
	                                    current.device - ring_base + sizeof(current.dwords) <= mapped.size();
	std::array<uint32_t, 8> ring {};
	if (in_ring) std::memcpy(ring.data(), mapped.data() + (current.device - ring_base), sizeof(ring));
	ShaderBufferResource descriptor;
	std::copy_n(current.words.begin(), 4, descriptor.fields);
	const uint64_t bytes   = descriptor.Stride() != 0 ? uint64_t {descriptor.Stride()} * descriptor.NumRecords()
	                                                  : uint64_t {descriptor.NumRecords()};
	bool           differs = false;
	for (uint64_t n = 0; in_ring && current.read && n < std::min<uint64_t>(bytes / 4, ring.size()); ++n)
		differs |= ring[n] != current.dwords[n];
	if (const auto block_bytes = block.size_bytes(); scheduler != nullptr && block_address >= ring_base && block_bytes != 0 &&
	                                                 block_address - ring_base + block_bytes <= mapped.size()) {
		std::lock_guard lock(TableWatchState::g_recorded_mutex);
		auto& recorded = TableWatchState::g_recorded[TableWatchState::g_recorded_next++ % TableWatchState::g_recorded.size()];
		recorded.tick          = scheduler->CurrentTick();
		recorded.hash          = watch.hash;
		recorded.block_address = block_address;
		recorded.device        = current.device;
		recorded.block_host    = mapped.data() + (block_address - ring_base);
		recorded.block.assign(block.begin(), block.end());
		recorded.ring_host = in_ring ? mapped.data() + (current.device - ring_base) : nullptr;
		recorded.ring      = ring;
		recorded.guest     = current.dwords;
		recorded.indirect  = 0;
		recorded.chained   = false;
		TableWatchState::g_recorded_last = TableWatchState::g_recorded_next - 1;
	}
	const bool odd = !current.read || current.dwords[2] > watch.limit || (in_ring && ring[2] > watch.limit);
	if (odd || differs || (watch.uses & 4095u) == 0)
		std::printf("TABLE_WATCH %016llx use %llu (checked %llu, mismatches %llu): table 0x%llx V# %08x %08x %08x %08x "
		            "bytes %llu %s 0x%llx: %s%s guest %08x %08x %08x %08x %08x %08x %08x %08x ring %08x %08x %08x %08x\n",
		            static_cast<unsigned long long>(watch.hash), static_cast<unsigned long long>(watch.uses),
		            static_cast<unsigned long long>(watch.checked.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(watch.mismatches.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(current.table), current.words[0], current.words[1], current.words[2],
		            current.words[3], static_cast<unsigned long long>(bytes),
		            in_ring ? "ring" : current.device != 0 ? "device" : "unnoted",
		            static_cast<unsigned long long>(current.device), odd ? "ODD" : "ok", differs ? " RING MISMATCH" : "",
		            current.dwords[0], current.dwords[1], current.dwords[2], current.dwords[3], current.dwords[4],
		            current.dwords[5], current.dwords[6], current.dwords[7], ring[0], ring[1], ring[2], ring[3]);
	++watch.uses;
	if (in_ring && scheduler != nullptr) {
		const auto* at = mapped.data() + (current.device - ring_base);
		scheduler->DeferOperation([at, ring, hash = watch.hash, device = current.device] {
			std::array<uint32_t, 8> now {};
			std::memcpy(now.data(), at, sizeof(now));
			if (now != ring)
				std::printf("TABLE_WATCH %016llx RING CHANGED before the GPU finished: 0x%llx was %08x %08x %08x %08x, "
				            "now %08x %08x %08x %08x\n",
				            static_cast<unsigned long long>(hash), static_cast<unsigned long long>(device), ring[0],
				            ring[1], ring[2], ring[3], now[0], now[1], now[2], now[3]);
		});
	}
	static const bool gpu_copy = [] {
		const char* value = std::getenv("KYTY_TABLE_WATCH_GPU");
		return value != nullptr && value[0] == '1';
	}();
	const auto base = descriptor.Base48();
	auto*      owner =
	    gpu_copy && !in_ring && current.device != 0 && current.read && scheduler != nullptr && bytes >= sizeof(current.dwords)
	              ? cache.GetBufferIfLive(cache.RegisteredBuffer(base, sizeof(current.dwords)))
	              : nullptr;
	if (owner == nullptr || owner->BufferDeviceAddress() + owner->Offset(base) != current.device) return;
	static std::unique_ptr<StreamBuffer> readback;
	if (!readback)
		readback = std::make_unique<StreamBuffer>(graphics, *scheduler, MemoryUsage::Download, uint64_t {1} << 20u,
		                                          vk::BufferUsageFlagBits::eTransferDst);
	const auto [host, offset] = readback->Map(sizeof(current.dwords), 16, false);
	if (host == nullptr) return;
	readback->Commit();
	vk::MemoryBarrier before {};
	before.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
	before.dstAccessMask = vk::AccessFlagBits::eTransferRead;
	vk_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eTransfer,
	                          vk::DependencyFlags {}, 1, &before, 0, nullptr, 0, nullptr);
	vk::BufferCopy copy {};
	copy.srcOffset = owner->Offset(base);
	copy.dstOffset = offset;
	copy.size      = sizeof(current.dwords);
	vk_buffer.copyBuffer(owner->Handle(), readback->Handle(), 1, &copy);
	vk::MemoryBarrier after {};
	after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	after.dstAccessMask = vk::AccessFlagBits::eHostRead;
	vk_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eHost,
	                          vk::DependencyFlags {}, 1, &after, 0, nullptr, 0, nullptr);
	scheduler->DeferOperation([buffer = readback.get(), host, offset, guest = current.dwords, hash = watch.hash, &watch,
	                           device = current.device, base] {
		buffer->Invalidate(offset, sizeof(guest));
		std::array<uint32_t, 8> gpu {};
		std::memcpy(gpu.data(), host, sizeof(gpu));
		watch.checked.fetch_add(1, std::memory_order_relaxed);
		if (gpu != guest) watch.mismatches.fetch_add(1, std::memory_order_relaxed);
		if (gpu != guest)
			std::printf("TABLE_WATCH %016llx DEVICE MISMATCH 0x%llx (guest 0x%llx): guest %08x %08x %08x %08x %08x %08x "
			            "%08x %08x gpu %08x %08x %08x %08x %08x %08x %08x %08x\n",
			            static_cast<unsigned long long>(hash), static_cast<unsigned long long>(device),
			            static_cast<unsigned long long>(base), guest[0], guest[1], guest[2], guest[3], guest[4], guest[5],
			            guest[6], guest[7], gpu[0], gpu[1], gpu[2], gpu[3], gpu[4], gpu[5], gpu[6], gpu[7]);
	});
}

// The dispatch TableWatchEnd recorded last on this thread: indirect (its arguments' address) and chained.
static void TableWatchDispatch(uint64_t indirect, bool chained) {
	auto& last = TableWatchState::g_recorded_last;
	if (last == SIZE_MAX) return;
	std::lock_guard lock(TableWatchState::g_recorded_mutex);
	if (TableWatchState::g_recorded_next - last <= TableWatchState::g_recorded.size()) {
		auto& recorded    = TableWatchState::g_recorded[last % TableWatchState::g_recorded.size()];
		recorded.indirect = indirect;
		recorded.chained  = chained;
	}
	last = SIZE_MAX;
}

// (int-traslado-worker) De DevList1454/KytyPS5-DSW (GPL-2-only), table-xpr.inc TableRingCopy (la forma sin politica: // [MT-WEAVE]
// la del hilo de GPU, compartible). Como ObtainBuffer: un rango pequeno que el guest escribio, leido de una copia en el
// anillo de la tabla; la copia compartida con los mismos terminos (TableXpr::RingCopy) si la hay, si no una nueva,
// guardada para ellos. 0: sin sitio o bytes ilegibles. Lo usa la recopia del turno del weave (WeaveRecopy).
vk::DeviceAddress RenderExecutor::TableRingCopy(uint64_t address, uint64_t size) { // [MT-WEAVE]
	auto&       table        = OwnTable(); // [MT-WEAVE]
	auto&       buffer_cache = m_context.GetBufferCache(); // [MT-WEAVE]
	auto&       upload       = buffer_cache.GetTableUploadBuffer(); // [MT-WEAVE]
	auto* const shared       = &table.ring_copies[((address ^ (size << 40u)) * 0x9e3779b97f4a7c15ull) >> 52u]; // [MT-WEAVE]
	const auto  observation  = PageManager::ObservationEpoch(); // [MT-WEAVE]
	const auto  tick         = m_context.GetCommandScheduler().CurrentTick(); // [MT-WEAVE]
	const auto  cpu          = buffer_cache.CpuModificationEpoch(address, size); // (antes de la copia) // [MT-WEAVE]
	if (cpu != 0 && shared->address == address && shared->size == size && shared->observation == observation && // [MT-WEAVE]
	    shared->tick == tick && shared->cpu_epoch == cpu) { // [MT-WEAVE]
		LiveCounters::Add(LiveCounters::TableRingShared); // [MT-WEAVE]
		LiveCounters::Add(LiveCounters::TableRingSharedBytes, size); // [MT-WEAVE]
		return shared->device; // [MT-WEAVE]
	} // [MT-WEAVE]
	auto [mapped, offset] = upload.Map(size, 16, false); // [MT-WEAVE]
	if (mapped == nullptr || !Libs::LibKernel::Memory::TryReadBackingToHost(address, mapped, size)) return 0; // [MT-WEAVE]
	upload.Commit(); // [MT-WEAVE]
	const vk::DeviceAddress device = upload.BufferDeviceAddress() + offset; // [MT-WEAVE]
	LiveCounters::Add(LiveCounters::TableRingCopies); // [MT-WEAVE]
	LiveCounters::Add(LiveCounters::TableRingBytes, size); // [MT-WEAVE]
	if (cpu != 0) // [MT-WEAVE]
		*shared = {.address = address, .size = size, .observation = observation, .tick = tick, .cpu_epoch = cpu, .device = device}; // [MT-WEAVE]
	return device; // [MT-WEAVE]
} // [MT-WEAVE]

bool RenderExecutor::TableBlocks(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data, // [MT-WEAVE]
                                 std::array<vk::DeviceAddress, 2>& blocks, bool* writes) { // [MT-WEAVE]
	return TableBlocksT<Mt::TablaPol::Politica::Serie>(pair, user_data, blocks, writes); // [MT-WEAVE]
} // [MT-WEAVE]
// (int-weave2-b, docs §44) La misma ruta para un worker del weave: Pol::worker deja como hueco (false, Huecos por // [MT-WEAVE]
// motivo en Mt::TablaPol::g_huecos) lo estructural de la cache compartida y copia al anillo propio m_weave_ring. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2), table-xpr.inc TableBlocks<Weave::Worker>. // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
bool RenderExecutor::TableBlocksT(TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data, // [MT-WEAVE]
                                  std::array<vk::DeviceAddress, 2>& blocks, bool* writes) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DSW (GPL-2) TableBlocks<Weave::Worker> (ganchos H26-H36) y TableRingCopy<Weave::Worker> // [MT-WEAVE]
	// (H22-H25), en nuestras estructuras: las entradas, las copias del anillo y la generacion especial, las del worker // [MT-WEAVE]
	// (WeaveHere().table); sus bloques y copias en la losa de la parcela, compartidas solo dentro de ella. Un V# que el hilo // [MT-WEAVE]
	// de GPU resolveria por la cache de buferes (ObtainBuffer: busqueda, subida, registro) se toma de un bufer vivo que tiene // [MT-WEAVE]
	// su rango limpio (LookupBufferMh: el indice sin cerrojo y sus sellos), anotado (held_uses, touched) para el turno; un // [MT-WEAVE]
	// bufer que los shaders escriben, un formato para el que el par no esta compilado, o (nuestro) un V# con formato // [MT-WEAVE]
	// (HasImageStartingAt es de la serie) son huecos. // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		using Kind = ShaderRecompiler::IR::TablePlan::Operand::Kind; // [MT-WEAVE]
		auto&      scratch      = WeaveHere(); // [MT-WEAVE]
		auto&      table        = scratch.table; // H26 // [MT-WEAVE]
		auto&      buffer_cache = m_context.GetBufferCache(); // [MT-WEAVE]
		auto&      textures     = m_context.GetTextureCache(); // [MT-WEAVE]
		auto&      ring         = scratch.slab; // H26 (la losa de la parcela) // [MT-WEAVE]
		const auto observation_now = WeaveParcelSerial() | uint64_t {1} << 62u; // H27 // [MT-WEAVE]
		const auto stages          = pair.programs[1] != nullptr ? 2u : 1u; // [MT-WEAVE]
		WeaveMiss(Weave::Miss::Buffers); // H28 // [MT-WEAVE]
		const auto start_epoch = textures.StartEpoch(); // [MT-WEAVE]
		if (table.resolved_start != start_epoch || table.resolved_mapping != table.mapping_epoch) { // [MT-WEAVE]
			table.resolved_start   = start_epoch; // [MT-WEAVE]
			table.resolved_mapping = table.mapping_epoch; // [MT-WEAVE]
			++table.special_generation; // [MT-WEAVE]
		} // [MT-WEAVE]
		std::array<std::pair<uint64_t, uint64_t>, 4> region_epochs; // [MT-WEAVE]
		region_epochs.fill({UINT64_MAX, 0}); // [MT-WEAVE]
		const auto cpu_epoch = [&](uint64_t address, uint64_t size) { // [MT-WEAVE]
			const auto region = address / TRACKER_REGION_SIZE; // [MT-WEAVE]
			if (region != (address + size - 1) / TRACKER_REGION_SIZE) return buffer_cache.CpuModificationEpoch(address, size); // [MT-WEAVE]
			auto& known = region_epochs[region & 3u]; // [MT-WEAVE]
			if (known.first != region) known = {region, buffer_cache.CpuModificationEpoch(address, size)}; // [MT-WEAVE]
			return known.second; // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto range_clean = [&](uint64_t address, uint64_t size) { // [MT-WEAVE]
			return TableRangeCleanFor<Weave::Worker>(buffer_cache, address, size); // [MT-WEAVE]
		}; // [MT-WEAVE]
		const vk::DeviceAddress null_device = buffer_cache.GetTableUploadBuffer().BufferDeviceAddress(); // (solo leida) // [MT-WEAVE]
		static const auto format_classes = [] { // [MT-WEAVE]
			std::array<uint32_t, 128> classes {}; // [MT-WEAVE]
			for (uint32_t format = 0; format < classes.size(); ++format) // [MT-WEAVE]
				classes[format] = ShaderRecompiler::IR::BufferFormatClass(static_cast<Prospero::BufferFormat>(format)); // [MT-WEAVE]
			return classes; // [MT-WEAVE]
		}(); // [MT-WEAVE]
		const auto word_of = [](const std::array<uint32_t, 4>& words4) -> std::pair<uint32_t, uint32_t> { // [MT-WEAVE]
			ShaderBufferResource descriptor; // [MT-WEAVE]
			std::copy_n(words4.begin(), 4, descriptor.fields); // [MT-WEAVE]
			if (descriptor.Type() != 0) return {0, 0}; // [MT-WEAVE]
			using Word = ShaderRecompiler::IR::BufferWord; // [MT-WEAVE]
			return {(descriptor.Stride() <= Word::MaxStride ? descriptor.Stride() : 0u) | // [MT-WEAVE]
			            format_classes[descriptor.RawFormat()] << Word::LayoutShift | // [MT-WEAVE]
			            descriptor.DstSelXYZW() << Word::DstSelShift, // [MT-WEAVE]
			        descriptor.Stride()}; // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto requested_of = [](const std::array<uint32_t, 4>& words4) -> uint64_t { // [MT-WEAVE]
			ShaderBufferResource descriptor; // [MT-WEAVE]
			std::copy_n(words4.begin(), 4, descriptor.fields); // [MT-WEAVE]
			if (descriptor.Type() != 0 || descriptor.Base48() == 0) return 0; // [MT-WEAVE]
			return descriptor.Stride() != 0 ? uint64_t {descriptor.Stride()} * descriptor.NumRecords() // [MT-WEAVE]
			                                : uint64_t {descriptor.NumRecords()}; // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto range_of = [](const std::array<uint32_t, 4>& words4) -> std::pair<uint64_t, uint64_t> { // [MT-WEAVE]
			ShaderBufferResource descriptor; // [MT-WEAVE]
			std::copy_n(words4.begin(), 4, descriptor.fields); // [MT-WEAVE]
			const auto requested = descriptor.Stride() != 0 ? uint64_t {descriptor.Stride()} * descriptor.NumRecords() // [MT-WEAVE]
			                                                : uint64_t {descriptor.NumRecords()}; // [MT-WEAVE]
			const auto address   = descriptor.Base48(); // [MT-WEAVE]
			return {address, descriptor.Type() != 0 || address == 0 || requested == 0 // [MT-WEAVE]
			                     ? 0 // [MT-WEAVE]
			                     : Libs::LibKernel::Memory::ClampRangeSize(address, requested)}; // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto specialized = [](const ShaderRecompiler::IR::BufferResource& resource, // [MT-WEAVE]
		                            const std::array<uint32_t, 4>&             words4) { // [MT-WEAVE]
			ShaderBufferResource descriptor; // [MT-WEAVE]
			std::copy_n(words4.begin(), 4, descriptor.fields); // [MT-WEAVE]
			if (descriptor.Type() != 0) return true; // [MT-WEAVE]
			return !descriptor.SwizzleEnabled() && !descriptor.AddTid() && // [MT-WEAVE]
			       (!resource.formatted || resource.descriptor_format == Prospero::BufferFormat::kInvalid || // [MT-WEAVE]
			        (descriptor.Format() == resource.descriptor_format && descriptor.DstSelXYZW() == resource.descriptor_swizzle)); // [MT-WEAVE]
		}; // [MT-WEAVE]
		if (table.gathered != &pair) TableGatherT<Pol>(pair, user_data); // [MT-WEAVE]
		table.gathered = nullptr; // [MT-WEAVE]
		auto&      result    = *WeaveParcel().result; // [MT-WEAVE]
		const auto note_held = [&](uint32_t st, size_t i, uint64_t address, uint64_t size, uint64_t epoch) { // H29 // [MT-WEAVE]
			result.held_uses.push_back({.stage     = static_cast<uint8_t>(st), // [MT-WEAVE]
			                            .buffer    = static_cast<uint32_t>(i), // [MT-WEAVE]
			                            .word      = UINT32_MAX, // [MT-WEAVE]
			                            .address   = address, // [MT-WEAVE]
			                            .size      = size, // [MT-WEAVE]
			                            .cpu_epoch = epoch}); // [MT-WEAVE]
		}; // [MT-WEAVE]
		const auto note_ring = [&](uint64_t address, uint64_t size) { // H30 // [MT-WEAVE]
			result.ring_uses.push_back({.address = address, .size = size}); // [MT-WEAVE]
		}; // [MT-WEAVE]
		// (bufferes) El motivo de cada `return false`, en la linea [weave] (Weave::g_buf_why). // [MT-WEAVE]
		const auto why = [](Weave::BufWhy k) { // [MT-WEAVE]
			Weave::g_buf_why[static_cast<uint32_t>(k)].fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
			return false; // [MT-WEAVE]
		}; // [MT-WEAVE]
		// Como el fork (image_starts): una imagen que empieza en la direccion de un V# con formato la hace el hilo de GPU // [MT-WEAVE]
		// (SynchronizeBufferFromImage). HasImageStartingAt ya es del worker (traslado weave P4: sin cerrojo, "si" si no // [MT-WEAVE]
		// puede preguntar); lo probado "no" se guarda con la epoca de inicios en la tabla del worker. // [MT-WEAVE]
		const auto image_starts = [&](uint64_t address) { // [MT-WEAVE]
			auto& known = table.no_image_start[(address * 0x9e3779b97f4a7c15ull) >> 54u]; // [MT-WEAVE]
			if (known.first == address && known.second == start_epoch) return false; // [MT-WEAVE]
			if (textures.HasImageStartingAt(address)) return true; // [MT-WEAVE]
			known = {address, start_epoch}; // [MT-WEAVE]
			return false; // [MT-WEAVE]
		}; // [MT-WEAVE]
		// TableRingCopy<Weave::Worker> (H22-H25): la copia en la losa, leida por la copia del worker (ReadBacking: las // [MT-WEAVE]
		// copias de la parcela, copies_used), compartida dentro de la parcela (su serie en vez de la epoca de observacion // [MT-WEAVE]
		// y el tick del hilo de GPU). // [MT-WEAVE]
		const auto ring_copy = [&](uint64_t address, uint64_t size, uint64_t& observation, uint64_t& cpu) -> vk::DeviceAddress { // [MT-WEAVE]
			auto* const shared = &table.ring_copies[((address ^ (size << 40u)) * 0x9e3779b97f4a7c15ull) >> 52u]; // [MT-WEAVE]
			observation        = observation_now;     // H22 // [MT-WEAVE]
			const auto tick    = WeaveParcelSerial(); // H23 // [MT-WEAVE]
			cpu                = buffer_cache.CpuModificationEpoch(address, size); // [MT-WEAVE]
			if (cpu != 0 && shared->address == address && shared->size == size && shared->observation == observation && // [MT-WEAVE]
			    shared->tick == tick && shared->cpu_epoch == cpu) // [MT-WEAVE]
				return shared->device; // [MT-WEAVE]
			auto [mapped, offset] = ring.Map(size, 16, false);                                 // H24 // [MT-WEAVE]
			if (mapped == nullptr || !scratch.ReadBacking(address, mapped, size)) return 0; // H25 // [MT-WEAVE]
			ring.Commit(); // [MT-WEAVE]
			const vk::DeviceAddress device = ring.BufferDeviceAddress() + offset; // [MT-WEAVE]
			if (cpu != 0) // [MT-WEAVE]
				*shared = {.address = address, .size = size, .observation = observation, .tick = tick, .cpu_epoch = cpu, .device = device}; // [MT-WEAVE]
			return device; // [MT-WEAVE]
		}; // [MT-WEAVE]
		for (uint32_t st = 0; st < stages; ++st) { // [MT-WEAVE]
			const auto& program = *pair.programs[st]; // [MT-WEAVE]
			const auto& plan    = program.table_plan; // [MT-WEAVE]
			auto&       block   = table.blocks[st]; // [MT-WEAVE]
			auto&       entries = table.entries[st]; // [MT-WEAVE]
			const auto  put     = [&](size_t i, const std::array<uint32_t, 4>& words4, vk::DeviceAddress device, uint32_t dwords) { // [MT-WEAVE]
				const auto [word, stride]      = word_of(words4); // [MT-WEAVE]
				block[plan.BufferDword(i)]     = static_cast<uint32_t>(device); // [MT-WEAVE]
				block[plan.BufferDword(i) + 1] = static_cast<uint32_t>(device >> 32u); // [MT-WEAVE]
				block[plan.BufferDword(i) + 2] = dwords; // [MT-WEAVE]
				block[plan.BufferDword(i) + 3] = word; // [MT-WEAVE]
				block[plan.BufferDword(i) + 4] = stride; // [MT-WEAVE]
			}; // [MT-WEAVE]
			for (size_t n = 0; n < 2 * plan.buffers.size(); ++n) { // [MT-WEAVE]
				const auto  i         = n < plan.buffers.size() ? n : n - plan.buffers.size(); // [MT-WEAVE]
				const auto& words4    = entries[i].first; // [MT-WEAVE]
				const auto& resource  = program.info.buffers[i]; // [MT-WEAVE]
				const bool  formatted = resource.formatted; // [MT-WEAVE]
				if ((resource.written || resource.atomic) != (n < plan.buffers.size())) continue; // [MT-WEAVE]
				if (!specialized(resource, words4)) return why(Weave::BufWhy::Especializado); // H31 (el par se recompila: del hilo de GPU) // [MT-WEAVE]
				if (resource.written || resource.atomic) return why(Weave::BufWhy::Escrito); // H32 (sus marcas de escritura: del hilo de GPU) // [MT-WEAVE]
				// (bufferes) Un V# con formato ya no es hueco por serlo: como en el fork, solo si una imagen empieza en su // [MT-WEAVE]
				// direccion o hay una lectura de vuelta pendiente sobre el (abajo, al resolverlo). // [MT-WEAVE]
				auto& held    = *entries[i].second; // [MT-WEAVE]
				bool  current = held.words == words4 && (held.special == 0 || held.special == table.special_generation); // [MT-WEAVE]
				if (current && (held.registration & TableXpr::RingCopyMark) != 0) { // [MT-WEAVE]
					if (held.registration == (TableXpr::RingCopyMark | observation_now) && // [MT-WEAVE]
					    cpu_epoch(held.address, held.size) == held.cpu_epoch && // [MT-WEAVE]
					    !buffer_cache.IsRegionGpuModified(held.address, held.size)) { // [MT-WEAVE]
						note_ring(held.address, held.size); // [MT-WEAVE]
						put(i, words4, held.device, held.dwords); // [MT-WEAVE]
						continue; // [MT-WEAVE]
					} // [MT-WEAVE]
					current = false; // [MT-WEAVE]
				} // [MT-WEAVE]
				if (const auto registration = buffer_cache.RegistrationEpoch(); // [MT-WEAVE]
				    current && held.size != 0 && held.registration != registration) { // [MT-WEAVE]
					for (auto region = held.address / TRACKER_REGION_SIZE, last = (held.address + held.size - 1) / TRACKER_REGION_SIZE; // [MT-WEAVE]
					     current && region <= last; ++region) // [MT-WEAVE]
						current = buffer_cache.RegionRegistrationEpoch(region * TRACKER_REGION_SIZE) <= held.registration; // [MT-WEAVE]
					if (current) held.registration = registration; // [MT-WEAVE]
				} // [MT-WEAVE]
				if (current && held.size != 0) // [MT-WEAVE]
					if (const auto epoch = cpu_epoch(held.address, held.size); epoch == 0 || epoch != held.cpu_epoch) { // [MT-WEAVE]
						current = range_clean(held.address, held.size); // [MT-WEAVE]
						if (current) held.cpu_epoch = epoch == 0 ? Weave::UnprovenEpoch : TableHeldEpoch<Weave::Worker>(epoch); // (bufferes: 0 nunca sin probar) // [MT-WEAVE]
					} // [MT-WEAVE]
				if (!current) { // [MT-WEAVE]
					held = {}; // [MT-WEAVE]
					TableXpr::ResolvedBuffer fresh {.words = words4, .device = null_device}; // [MT-WEAVE]
					const auto [address, size] = range_of(words4); // [MT-WEAVE]
					if (formatted || size < requested_of(words4)) fresh.special = table.special_generation; // [MT-WEAVE]
					if (size != 0) { // [MT-WEAVE]
						if (address % 4 != 0) return why(Weave::BufWhy::Alineado); // [MT-WEAVE]
						if (formatted && image_starts(address)) return why(Weave::BufWhy::Imagen); // (fork) // [MT-WEAVE]
						const bool cpu_written = buffer_cache.IsRegionCpuDirty(address, size) && // [MT-WEAVE]
						                         !buffer_cache.IsRegionGpuModified(address, size); // [MT-WEAVE]
						if (cpu_written && size <= BufferCache::CACHING_PAGESIZE) { // H33 // [MT-WEAVE]
							uint64_t   observation = 0, cpu = 0; // [MT-WEAVE]
							const auto device      = ring_copy(address, size, observation, cpu); // [MT-WEAVE]
							if (device == 0) return WeaveMiss(Weave::Miss::Ring), false; // H34 (sin sitio o ilegible: hueco) // [MT-WEAVE]
							if (cpu != 0) // [MT-WEAVE]
								held = {.words        = words4, // [MT-WEAVE]
								        .dwords       = static_cast<uint32_t>(size / 4), // [MT-WEAVE]
								        .special      = fresh.special, // [MT-WEAVE]
								        .device       = device, // [MT-WEAVE]
								        .address      = address, // [MT-WEAVE]
								        .size         = size, // [MT-WEAVE]
								        .cpu_epoch    = cpu, // [MT-WEAVE]
								        .registration = TableXpr::RingCopyMark | observation}; // [MT-WEAVE]
							note_ring(address, size); // [MT-WEAVE]
							put(i, words4, device, static_cast<uint32_t>(size / 4)); // [MT-WEAVE]
							continue; // [MT-WEAVE]
						} // [MT-WEAVE]
						// H34: un bufer vivo que tiene el rango, nada de el modificado por la CPU: lo que ObtainBuffer // [MT-WEAVE]
						// devolveria sin nada que subir. Su ultima uso, el sello del turno (touched). // [MT-WEAVE]
						if (formatted && buffer_cache.GuestReadbackOver(address, size)) return why(Weave::BufWhy::LecturaVuelta); // (fork) // [MT-WEAVE]
						const auto registration_before = buffer_cache.RegistrationEpoch(); // [MT-WEAVE]
						const auto epoch               = buffer_cache.CpuModificationEpoch(address, size); // [MT-WEAVE]
						if (!range_clean(address, size)) // [MT-WEAVE]
							return why(cpu_written && size > BufferCache::CACHING_PAGESIZE ? Weave::BufWhy::GrandeCpu : Weave::BufWhy::Sucio); // [MT-WEAVE]
						// (bufferes) Primero el indice con sus sellos por pagina (mh-gen-pagina, encendido con KYTY_WEAVE); si // [MT-WEAVE]
						// el sello no esta (pagina nunca sellada por el render), el indice solo: el rango ya esta probado // [MT-WEAVE]
						// limpio por el tracker (range_clean), que es lo que hace el FindLiveBuffer del fork. // [MT-WEAVE]
						BufferCache::MhHit hit; // [MT-WEAVE]
						if (!buffer_cache.LookupBufferMh(address, size, hit) || hit.buffer == nullptr) { // [MT-WEAVE]
							if (!buffer_cache.LookupBufferMhIndice(address, size, hit) || hit.buffer == nullptr) // [MT-WEAVE]
								return why(Weave::BufWhy::SinBufer); // [MT-WEAVE]
							Weave::g_buf_indice_solo.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
						} // [MT-WEAVE]
						if (formatted) Weave::g_buf_formateados.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
						// (bufferes) Epoca 0 (protecciones en cola o varias regiones): antes hueco; ahora, como el fork con // [MT-WEAVE]
						// KYTY_WEAVE_KEEP_DIRTY, se anota Weave::UnprovenEpoch: el turno prueba sus paginas (range_dirty) y // [MT-WEAVE]
						// recopia, sube o corta en esa draw; anotada 0 el turno la daria por buena sin mirar. // [MT-WEAVE]
						if (epoch == 0) Weave::g_buf_sin_epoca.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
						const auto noted   = epoch == 0 ? Weave::UnprovenEpoch : TableHeldEpoch<Weave::Worker>(epoch); // [MT-WEAVE]
						fresh.device       = hit.buffer->BufferDeviceAddress() + hit.offset; // [MT-WEAVE]
						fresh.dwords       = static_cast<uint32_t>(std::min<uint64_t>(size / 4, UINT32_MAX)); // [MT-WEAVE]
						fresh.address      = address; // [MT-WEAVE]
						fresh.size         = size; // [MT-WEAVE]
						fresh.cpu_epoch    = noted; // [MT-WEAVE]
						fresh.registration = registration_before; // [MT-WEAVE]
						held               = fresh; // [MT-WEAVE]
						result.touched.push_back({.buffer  = std::bit_cast<uint64_t>(hit.id), // [MT-WEAVE]
						                          .handle  = WeaveHandleBits(static_cast<VkBuffer>(hit.buffer->Handle())), // [MT-WEAVE]
						                          .address = address, // [MT-WEAVE]
						                          .size    = size}); // [MT-WEAVE]
						note_held(st, i, address, size, noted); // [MT-WEAVE]
						put(i, words4, fresh.device, fresh.dwords); // [MT-WEAVE]
						continue; // [MT-WEAVE]
					} // [MT-WEAVE]
					held = fresh; // [MT-WEAVE]
				} // [MT-WEAVE]
				if (held.size != 0) note_held(st, i, held.address, held.size, held.cpu_epoch); // H35 // [MT-WEAVE]
				put(i, words4, held.device, held.dwords); // [MT-WEAVE]
			} // [MT-WEAVE]
			if (plan.BlockDwords() != 0) { // [MT-WEAVE]
				const auto copied = ring.Copy(block.data(), block.size() * sizeof(uint32_t), 16); // [MT-WEAVE]
				if (!copied) return why(Weave::BufWhy::Losa); // [MT-WEAVE]
				blocks[st] = ring.BufferDeviceAddress() + *copied; // [MT-WEAVE]
				// H36: las cinco palabras de cada uso retenido, como las tiene el bloque, para la recopia del turno. // [MT-WEAVE]
				for (auto use = result.held_uses.rbegin(); // [MT-WEAVE]
				     use != result.held_uses.rend() && use->word == UINT32_MAX && use->stage == st; ++use) { // [MT-WEAVE]
					use->word         = static_cast<uint32_t>(result.held_words.size()); // [MT-WEAVE]
					const auto* words = block.data() + plan.BufferDword(use->buffer); // [MT-WEAVE]
					result.held_words.insert(result.held_words.end(), words, words + 5); // [MT-WEAVE]
				} // [MT-WEAVE]
				result.made.back().blocks[st] = blocks[st]; // [MT-WEAVE]
			} // [MT-WEAVE]
		} // [MT-WEAVE]
		if (writes != nullptr) *writes = false; // [MT-WEAVE]
		return true; // [MT-WEAVE]
	} // [MT-WEAVE]
	if constexpr (Pol::worker) if (m_weave_ring == nullptr) return Mt::TablaPol::Nota(Mt::TablaPol::AnilloLleno), false; // [MT-WEAVE]
	using Kind         = ShaderRecompiler::IR::TablePlan::Operand::Kind;
	auto&      table        = OwnTable();
	auto&      buffer_cache = m_context.GetBufferCache();
	auto&      textures     = m_context.GetTextureCache();
	auto&      upload       = Pol::worker ? *m_weave_ring : buffer_cache.GetTableUploadBuffer(); // [MT-WEAVE]
	const auto stages       = pair.programs[1] != nullptr ? 2u : 1u;
	const auto start_epoch  = textures.StartEpoch(); // (before any question below: a later image start moves it)
	const auto image_starts = [&](uint64_t address) {
		auto& known = table.no_image_start[(address * 0x9e3779b97f4a7c15ull) >> 54u];
		if (known.first == address && known.second == start_epoch) return false;
		if (textures.HasImageStartingAt(address)) return true;
		known = {address, start_epoch};
		return false;
	};
	if (table.resolved_start != start_epoch || table.resolved_mapping != table.mapping_epoch) {
		table.resolved_start   = start_epoch;
		const bool mapping_moved = table.resolved_mapping != table.mapping_epoch;
		table.resolved_mapping = table.mapping_epoch;
		++table.special_generation;
		if (mapping_moved) table.special_mapping_generation = table.special_generation; // (bloques-esp)
	}
	// A tracker region's epoch, read once here (the buffers mostly share one: the line is another core's).
	std::array<std::pair<uint64_t, uint64_t>, 4> region_epochs;
	region_epochs.fill({UINT64_MAX, 0});
	const auto cpu_epoch = [&](uint64_t address, uint64_t size) {
		const auto region = address / TRACKER_REGION_SIZE;
		if (region != (address + size - 1) / TRACKER_REGION_SIZE) return buffer_cache.CpuModificationEpoch(address, size);
		auto& known = region_epochs[region & 3u];
		if (known.first != region) known = {region, buffer_cache.CpuModificationEpoch(address, size)};
		return known.second;
	};
	// A range none of whose pages the guest wrote since they were uploaded (with no write protection still queued:
	// a page marked clean can change unseen until it lands).
	const auto range_clean = [&](uint64_t address, uint64_t size) {
		for (auto region = address / TRACKER_REGION_SIZE; region <= (address + size - 1) / TRACKER_REGION_SIZE; ++region)
			if (buffer_cache.DeferredProtectionPending(region * TRACKER_REGION_SIZE)) return false;
		return !buffer_cache.IsRegionCpuModified(address, size);
	};
	// A null buffer's device address: valid memory (the shaders' loads of a buffer are not branched around its bounds:
	// out of bounds they load its first dword).
	const vk::DeviceAddress null_device = upload.BufferDeviceAddress();
	// A V#'s buffer word (IR::BufferWord, as IR::BufferDescriptorWord makes it) and stride. (Each format's class
	// once: the V#s of every draw's buffers asked for it.)
	static const auto format_classes = [] {
		std::array<uint32_t, 128> classes {};
		for (uint32_t format = 0; format < classes.size(); ++format)
			classes[format] = ShaderRecompiler::IR::BufferFormatClass(static_cast<Prospero::BufferFormat>(format));
		return classes;
	}();
	const auto word_of = [](const std::array<uint32_t, 4>& words4) -> std::pair<uint32_t, uint32_t> {
		ShaderBufferResource descriptor;
		std::copy_n(words4.begin(), 4, descriptor.fields);
		if (descriptor.Type() != 0) return {0, 0};
		using Word = ShaderRecompiler::IR::BufferWord;
		return {(descriptor.Stride() <= Word::MaxStride ? descriptor.Stride() : 0u) |
		            format_classes[descriptor.RawFormat()] << Word::LayoutShift |
		            descriptor.DstSelXYZW() << Word::DstSelShift,
		        descriptor.Stride()};
	};
	// The bytes a V# names (0: none).
	const auto requested_of = [](const std::array<uint32_t, 4>& words4) -> uint64_t {
		ShaderBufferResource descriptor;
		std::copy_n(words4.begin(), 4, descriptor.fields);
		if (descriptor.Type() != 0 || descriptor.Base48() == 0) return 0;
		return descriptor.Stride() != 0 ? uint64_t {descriptor.Stride()} * descriptor.NumRecords()
		                                : uint64_t {descriptor.NumRecords()};
	};
	// As RenderExecutor::FindBuffers: a V# that is no buffer, or of nothing mapped, is a null buffer (size 0).
	const auto range_of = [](const std::array<uint32_t, 4>& words4) -> std::pair<uint64_t, uint64_t> {
		ShaderBufferResource descriptor;
		std::copy_n(words4.begin(), 4, descriptor.fields);
		const auto requested = descriptor.Stride() != 0 ? uint64_t {descriptor.Stride()} * descriptor.NumRecords()
		                                                : uint64_t {descriptor.NumRecords()};
		const auto address   = descriptor.Base48();
		return {address, descriptor.Type() != 0 || address == 0 || requested == 0
		                     ? 0
		                     : Libs::LibKernel::Memory::ClampRangeSize(address, requested)};
	};
	// A V# the program was specialized for (a format and dst_sel it decodes, no swizzle or ADD_TID; strides are the
	// block's): another one takes the normal path, which chooses the program for it.
	const auto specialized = [](const ShaderRecompiler::IR::BufferResource& resource,
	                            const std::array<uint32_t, 4>&             words4) {
		ShaderBufferResource descriptor;
		std::copy_n(words4.begin(), 4, descriptor.fields);
		if (descriptor.Type() != 0) return true; // no buffer: read as a null one
		return !descriptor.SwizzleEnabled() && !descriptor.AddTid() &&
		       (!resource.formatted || resource.descriptor_format == Prospero::BufferFormat::kInvalid ||
		        (descriptor.Format() == resource.descriptor_format && descriptor.DstSelXYZW() == resource.descriptor_swizzle));
	};
	if (table.gathered != &pair) TableGatherT<Pol>(pair, user_data); // [MT-WEAVE]
	table.gathered = nullptr; // (taken: a later draw or dispatch gathers its own)
	// (bloques-nativo, fase 1: solo mide) los V# de solo lectura de esta llamada que caen en los arenas del juego.
	const bool bn_on = Role() == 0 && Spec::Current() == nullptr && BloquesNativo::On();
	struct BnEnd {
		bool on;
		~BnEnd() {
			if (on) BloquesNativo::End(LiveControl::g_flips.load(std::memory_order_relaxed));
		}
	} bn_end {bn_on};
	if (bn_on) BloquesNativo::Begin();
	// (render4, KYTY_RENDER_STATS: what the blocks do with the V#s, LiveCensus::g_table_blocks; the render thread's only.)
	const bool block_stats = LiveCensus::g_render && LiveCensus::RenderStatsOn();
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program = *pair.programs[st];
		const auto& plan    = program.table_plan;
		auto&       block   = table.blocks[st];
		auto&       entries = table.entries[st];
		// The buffers it writes first: a range it also reads through another V# is GPU-written by then, as the
		// normal path's second lookup (RebindBuffers) sees it (not a copy of the guest's bytes in the ring).
		for (size_t n = 0; n < 2 * plan.buffers.size(); ++n) {
			const auto  i         = n < plan.buffers.size() ? n : n - plan.buffers.size();
			const auto& words4    = entries[i].first;
			const auto& resource  = program.info.buffers[i];
			const bool  formatted = resource.formatted;
			if ((resource.written || resource.atomic) != (n < plan.buffers.size())) continue;
			if constexpr (Pol::worker) if (formatted) return Mt::TablaPol::Nota(Mt::TablaPol::Imagen), false; // [MT-WEAVE] (int-weave2-b2: HasImageStartingAt/InvalidateMemoryFromGPU son de la serie)
			if constexpr (Pol::worker) if (m_weave_usos != nullptr) { const auto [wa, ws] = range_of(words4); if (ws != 0) m_weave_usos->push_back({wa, ws, resource.written || resource.atomic}); } // [MT-WEAVE] (int-weave2-b2: lo que la draw lee/escribe, para Hecho)
			if (bn_on && !(resource.written || resource.atomic)) {
				const auto [bn_address, bn_size] = range_of(words4);
				BloquesNativo::Read(bn_address, bn_size);
			}
			if (!specialized(resource, words4)) {
				if (Role() != 0) return Spec::Refuse("table: another format"), false;
				if (ShaderRecompiler::IR::RuntimeBufferFormat(resource) && i < 32 && ((pair.portable[st] >> i) & 1u) == 0) {
					if constexpr (Pol::worker) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
					const auto write = CatalogWrite();
					pair.portable[st] |= 1u << i;
					pair.respecialize = true;
				}
				return false;
			}
			if (resource.written || resource.atomic) {
				// The shader writes it: marked GPU-written now, whatever an earlier use proved. (A write hazard as
				// HasShaderBufferWrites sees one: a V# of a nonempty range.)
				if (writes != nullptr && resource.written && (uint64_t {words4[0]} | (words4[1] & 0xffffu)) != 0 &&
				    words4[2] != 0)
					*writes = true;
				RnFases::Vsharp(RnFases::BloqEscrito); // (render-nativo F6f)
				if (CensoNativo::t_v >= 0) { const auto [cn_a, cn_s] = range_of(words4); CensoNativo::VVsharp(CensoNativo::VEscrito, cn_a, cn_s); } // (censo-nativo)
				if (block_stats) ++LiveCensus::g_table_blocks[0];
				BloquesSub::Timer sub_timer(BloquesSub::YWritten); // (bloques-sub)
				if (Techo::On()) BloquesSub::Count(BloquesSub::NWritten);
				auto& proof = table.written[XXH3_64bits(words4.data(), sizeof(words4)) & (TableXpr::WrittenEntries - 1)];
				if (Role() == 0 && Spec::Current() == nullptr) {
					++DispatchCamino::g_escritos;
					if (proof.words != words4) ++(proof.special != 0 ? DispatchCamino::g_escritos_colision : DispatchCamino::g_escritos_nuevo);
				}
				if (proof.special != table.special_generation || proof.words != words4) {
					if (Techo::On()) {
						BloquesSub::Count(BloquesSub::NResets);
						if (proof.words != words4 && proof.memo &&
						    proof.tick == m_context.GetCommandScheduler().CurrentTick())
							BloquesSub::Count(BloquesSub::NEvictedLive);
					}
					if (Trad1::Mode() != 0) ++(proof.words != words4 ? Trad1::g.reset_words : Trad1::g.reset_special); // (trad1b)
					const auto [clamped_address, clamped_size] = range_of(words4);
					proof = {.words = words4, .special = table.special_generation, .address = clamped_address, .size = clamped_size};
				}
				const auto address = proof.address, size = proof.size;
				vk::DeviceAddress device = null_device;
				if (size != 0) {
					if (address % 4 != 0) return false;
					if (formatted && !proof.image_checked) {
						if (image_starts(address)) return false;
						proof.image_checked = true;
					}
					const bool own_plain = Role() == 0 && Spec::Current() == nullptr && !formatted &&
					                       kyty_local_table_written_memo.load(std::memory_order_relaxed) != 0 &&
					                       !LaneSync::g_on; // (KYTY_ASYNC_COMPUTE: every write through ObtainBuffer)
					// (bloques-fmt, KYTY_BLOQUES_FMT) la memo tambien para los formateados (trad1 sigue solo sin formato).
					const bool memo_ok   = Role() == 0 && Spec::Current() == nullptr &&
					                       (!formatted || BloquesFmt::Active()) &&
					                       kyty_local_table_written_memo.load(std::memory_order_relaxed) != 0 &&
					                       !LaneSync::g_on;
					const auto tick      = m_context.GetCommandScheduler().CurrentTick();
					if (proof.memo && memo_ok && proof.tick == tick &&
					    proof.registration == buffer_cache.RegistrationEpoch() &&
					    proof.obtain_epoch == buffer_cache.WrittenObtainEpoch() &&
					    cpu_epoch(address, size) == proof.cpu_epoch &&
					    buffer_cache.GetBufferIfLive(proof.owner) == proof.owner_buffer) {
						device = proof.device;
						if constexpr (Pol::worker) if (formatted) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
						if (formatted) textures.InvalidateMemoryFromGPU(address, size, "storage-buffer"); // (bloques-fmt)
						LiveCounters::Add(LiveCounters::TableWrittenMemo);
						if (Trad1::Mode() != 0) ++Trad1::g.old_memo; // (trad1)
						// KYTY_TABLE_WRITTEN_VERIFY=1: the lookup as well, its result against the memo's.
						static const bool verify = std::getenv("KYTY_TABLE_WRITTEN_VERIFY") != nullptr;
						if (verify) {
							if constexpr (Pol::worker) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
							const auto [owner, offset] = buffer_cache.ObtainBuffer(address, size, true, formatted);
							region_epochs.fill({UINT64_MAX, 0});
							const auto found = owner != nullptr ? owner->BufferDeviceAddress() + offset : vk::DeviceAddress {0};
							static std::atomic<uint32_t> mismatches {0};
							if (found != device && mismatches.fetch_add(1, std::memory_order_relaxed) < 16)
								std::printf("Table: written memo mismatch at 0x%llx+0x%llx: memo 0x%llx, lookup 0x%llx\n",
								            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size),
								            static_cast<unsigned long long>(device), static_cast<unsigned long long>(found));
						}
					} else {
						// (trad1b, KYTY_TRAD1; local/trad1.h) Another tick, or an epoch the old memo needs moved: with this
						// range's last full obtain still standing on ObtainBuffer's write memo terms (registration, the
						// same live buffer, no GPU-written byte of its regions given back), the write is only noted again
						// (=1), or the old path checked against it (=2). Looked up by the range, not the V#'s entry.
						// (trad1-fmt, KYTY_TRAD1_FMT) the formatted ones too (their stats apart: [trad1-fmt]).
						if constexpr (Pol::worker) { // [MT-WEAVE] (int-weave2-b2: trad1 como efecto diferido, no hueco)
							if (!WeaveTrad1Worker(address, size, formatted, device)) return false; // [MT-WEAVE]
							const auto [w_word, w_stride] = word_of(words4); // [MT-WEAVE]
							block[plan.BufferDword(i)]     = static_cast<uint32_t>(device); // [MT-WEAVE]
							block[plan.BufferDword(i) + 1] = static_cast<uint32_t>(device >> 32u); // [MT-WEAVE]
							block[plan.BufferDword(i) + 2] = static_cast<uint32_t>(std::min<uint64_t>(size / 4, UINT32_MAX)); // [MT-WEAVE]
							block[plan.BufferDword(i) + 3] = w_word; // [MT-WEAVE]
							block[plan.BufferDword(i) + 4] = w_stride; // [MT-WEAVE]
							continue; // [MT-WEAVE]
						} // [MT-WEAVE]
						const bool     own_fmt  = Role() == 0 && Spec::Current() == nullptr && formatted &&
						                          kyty_local_table_written_memo.load(std::memory_order_relaxed) != 0 &&
						                          !LaneSync::g_on;
						const uint32_t trad1    = own_plain ? Trad1::Mode() : own_fmt ? Trad1Fmt::Mode() : 0u;
						auto&          tg       = formatted ? Trad1Fmt::g : Trad1::g;
						bool           taken    = false;
						bool           eligible = false;
						auto           why      = Trad1::NoProof;
						TableXpr::Trad1Range* range = nullptr;
						if (trad1 != 0) {
							if constexpr (Pol::worker) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
							buffer_cache.Trad1EnableCoverage();
							range = &table.Trad1Find(address, size);
							if (range->address != address || range->size != size) {
								why = Trad1::NoProof;
								Trad1Prueba::NoteNoProof(address, size); // (trad1-prueba, solo TECHO)
							}
							// (bloques-rapido, KYTY_BLOQUES_RAPIDO) the registration per 4 MiB region of the range, as the
							// read-only V#s prove theirs; then restamped (no region of it changed since).
							else if (!BloquesRapido::RegistrationHolds(buffer_cache, address, size, range->registration,
							                                           TRACKER_REGION_SIZE,
							                                           TRACKER_ADDRESS_SIZE / TRACKER_REGION_SIZE))
								why = Trad1::Registration;
							else if (buffer_cache.GetBufferIfLive(range->owner) != range->owner_buffer) why = Trad1::BufferGone;
							else if (buffer_cache.Trad1CoverageMoved(address, size, range->coverage)) {
								why = Trad1::Coverage;
								// (trad1-prueba) la region de 4 MiB se movio: la prueba exacta del rango decide.
								const bool active = Trad1Prueba::Active();
								if (active || Techo::On()) {
									const bool exact = buffer_cache.Trad1CoverageExact(address, size);
									if (Techo::On()) Trad1Prueba::Count(exact ? Trad1Prueba::CCovExactOk : Trad1Prueba::CCovReal);
									if (active && exact) {
										TableXpr::T1St(range->coverage, buffer_cache.GpuCoverageEpoch()); // [MT-WEAVE]
										eligible        = true;
										if (Techo::On()) Trad1Prueba::Count(Trad1Prueba::CCovWon);
									}
								}
							} else eligible = true;
							if (eligible) TableXpr::T1St(range->registration, buffer_cache.RegistrationEpoch()); // (bloques-rapido) [MT-WEAVE]
							if (eligible && trad1 == 1) {
								const bool     sample = Trad1::SampleFast(tg);
								const uint64_t start  = sample ? __rdtsc() : 0;
								if constexpr (Pol::worker) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
								if (buffer_cache.Trad1RenoteWritten(range->owner, range->owner_buffer, address, size,
								                                    range->registration, range->coverage)) {
									taken       = true;
									device      = range->device;
									TableXpr::T1St(range->used, ++table.trad1_clock); // [MT-WEAVE]
									++tg.hits;
									region_epochs.fill({UINT64_MAX, 0}); // (the drain may have moved them)
									// (trad1-fmt) as the full path's after ObtainBuffer: the images over it are stale.
									if (formatted) textures.InvalidateMemoryFromGPU(address, size, "storage-buffer");
									// As after a full obtain: the old memo holds for the rest of the tick.
									const auto epoch   = buffer_cache.CpuModificationEpoch(address, size);
									proof.memo         = epoch != 0;
									proof.device       = range->device;
									proof.owner        = range->owner;
									proof.owner_buffer = range->owner_buffer;
									proof.tick         = tick;
									proof.registration = range->registration;
									proof.obtain_epoch = buffer_cache.WrittenObtainEpoch();
									proof.cpu_epoch    = epoch;
									if (sample) {
										tg.fast_cycles += __rdtsc() - start;
										++tg.fast_samples;
									}
								} else {
									eligible = false;
									why      = Trad1::Refused;
								}
							}
							if (!eligible) ++tg.miss[why];
						}
						if (!taken) {
							const bool verify      = trad1 == 2 && eligible;
							bool       would_write = false;
							vk::DeviceAddress expect_device = 0;
							const Buffer*     expect_buffer = nullptr;
							uint64_t          expect_coverage = 0, expect_registration = 0;
							if (verify) {
								++tg.hits; // (what =1 would take)
								would_write         = buffer_cache.Trad1SyncWouldUpload(address, size);
								expect_device       = range->device;
								expect_buffer       = range->owner_buffer;
								expect_coverage     = range->coverage;
								expect_registration = range->registration;
							}
							const bool     sample = trad1 != 0 && (trad1 == 1 || verify) && Trad1::SampleFull(tg);
							const uint64_t start  = sample ? __rdtsc() : 0;
							if (block_stats) ++LiveCensus::g_table_blocks[1];
							if (Techo::On()) {
								BloquesSub::Count(BloquesSub::NWrittenObtain);
								BloquesSub::Count(formatted                      ? BloquesSub::NObFormatted
								                  : Role() != 0                  ? BloquesSub::NObRole
								                  : Spec::Current() != nullptr   ? BloquesSub::NObSpec
								                  : LaneSync::g_on               ? BloquesSub::NObLane
								                  : !own_plain                   ? BloquesSub::NObMemoOff
								                                                 : BloquesSub::NObTrad1Miss);
							}
							BloquesSub::Timer sub_ob(formatted ? BloquesSub::YObFormatted : BloquesSub::YObPlain);
							if constexpr (Pol::worker) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
							proof.memo                 = false;
							const auto [owner, offset] = buffer_cache.ObtainBuffer(address, size, true, formatted);
							region_epochs.fill({UINT64_MAX, 0}); // (its uploads may have moved them)
							const auto id = buffer_cache.FindBuffer(address, size);
							if (owner == nullptr || buffer_cache.GetBufferIfLive(id) != owner) return false;
							if (formatted) textures.InvalidateMemoryFromGPU(address, size, "storage-buffer");
							device = owner->BufferDeviceAddress() + offset;
							if (sample) {
								tg.full_cycles += __rdtsc() - start;
								++tg.full_samples;
							}
							// (trad1, =2) Only where the shortcut would still have been taken after the drain (the
							// epochs unchanged by the old path's own drain and lookups).
							if (verify && !buffer_cache.Trad1CoverageMoved(address, size, expect_coverage) &&
							    buffer_cache.RegistrationEpoch() == expect_registration) {
								++tg.checked;
								if (owner != expect_buffer)
									Trad1::NoteDifference("buffer", address, size, reinterpret_cast<uint64_t>(expect_buffer),
									                      reinterpret_cast<uint64_t>(owner), tg, formatted ? "[trad1-fmt]" : "[trad1]");
								else if (device != expect_device)
									Trad1::NoteDifference("device", address, size, expect_device, device, tg,
									                      formatted ? "[trad1-fmt]" : "[trad1]");
								if (would_write) {
									++tg.dirty;
									Trad1::NoteDifference("upload (pages not GPU-owned)", address, size, 0, 1, tg,
									                      formatted ? "[trad1-fmt]" : "[trad1]");
								}
							}
							// (The epochs after ObtainBuffer: its uploads and GPU marks are what the next use must find.)
							if (const auto epoch = buffer_cache.CpuModificationEpoch(address, size); memo_ok && epoch != 0) {
								proof.memo         = true;
								proof.device       = device;
								proof.owner        = id;
								proof.owner_buffer = owner;
								proof.tick         = tick;
								proof.registration = buffer_cache.RegistrationEpoch();
								proof.obtain_epoch = buffer_cache.WrittenObtainEpoch();
								proof.cpu_epoch    = epoch;
							}
							if (trad1 != 0) Trad1Prueba::NoteKept(address, size); // (trad1-prueba, solo TECHO)
							if (trad1 != 0)
								TableXpr::Trad1Store(*range, {.address      = address, // [MT-WEAVE]
								          .size         = size, // [MT-WEAVE]
								          .device       = device, // [MT-WEAVE]
								          .owner        = id, // [MT-WEAVE]
								          .owner_buffer = owner, // [MT-WEAVE]
								          .registration = buffer_cache.RegistrationEpoch(), // [MT-WEAVE]
								          .coverage     = buffer_cache.GpuCoverageEpoch(), // [MT-WEAVE]
								          .used         = ++table.trad1_clock}); // [MT-WEAVE]
						}
						if (trad1 != 0 && !formatted) Trad1::MaybeReport(LiveControl::g_flips.load(std::memory_order_relaxed));
						if (trad1 != 0 && formatted) Trad1Fmt::MaybeReport(LiveControl::g_flips.load(std::memory_order_relaxed));
					}
				}
				const auto [word, stride]      = word_of(words4);
				block[plan.BufferDword(i)]     = static_cast<uint32_t>(device);
				block[plan.BufferDword(i) + 1] = static_cast<uint32_t>(device >> 32u);
				block[plan.BufferDword(i) + 2] = static_cast<uint32_t>(std::min<uint64_t>(size / 4, UINT32_MAX));
				block[plan.BufferDword(i) + 3] = word;
				block[plan.BufferDword(i) + 4] = stride;
				continue;
			}
			if (block_stats) ++LiveCensus::g_table_blocks[2];
			RnFases::Vsharp(RnFases::BloqLeido); // (render-nativo F6f)
			if (CensoNativo::t_v >= 0) { const auto [cn_a, cn_s] = range_of(words4); CensoNativo::VVsharp(CensoNativo::VLeido, cn_a, cn_s); } // (censo-nativo)
			auto& held    = *entries[i].second;
			bool  current = held.words == words4 && (held.special == 0 || held.special == table.special_generation);
			// (bloques-esp) only image starts moved since it was resolved (no mapping move): it holds unless an image
			// starts at its address now.
			if (!current && held.words == words4 && held.special != 0 &&
			    held.special >= table.special_mapping_generation && BloquesEsp::Active() &&
			    (!formatted || !image_starts(held.address))) {
				held.special = table.special_generation;
				current      = true;
			}
			// (bloques-sub, solo TECHO) por que se resuelve; y el tiempo de este V# de solo lectura.
			const bool sub_on   = Techo::On();
			auto       sub_why  = held.words != words4 ? BloquesSub::NWhyWords : BloquesSub::NWhySpecial;
			BloquesSub::Timer sub_timer(BloquesSub::YRead);
			if (sub_on) BloquesSub::Count(BloquesSub::NRead);
			if (current && (held.registration & TableXpr::RingCopyMark) != 0) {
				// Its ring copy (RingCopy's terms: the same observation epoch, the regions' epoch unchanged, no page
				// GPU-written).
				if (Role() == 0 && Spec::Current() == nullptr &&
				    held.registration == (TableXpr::RingCopyMark | PageManager::ObservationEpoch()) &&
				    cpu_epoch(held.address, held.size) == held.cpu_epoch &&
				    [&] { // (held-gpu) KYTY_HELD_GPU=0: la consulta del tracker siempre
					    static const bool held_gpu = [] {
						    const char* v = std::getenv("KYTY_HELD_GPU");
						    return v == nullptr || std::atoi(v) != 0;
					    }();
					    auto& hg = table.held_gpu_clean[((held.address >> 6u) * 0x9e3779b97f4a7c15ull) >> 52u];
					    const uint64_t gpu_epoch = BloquesChk::g_gpu_set_epoch.load(std::memory_order_acquire);
					    if (held_gpu && hg.address == held.address && hg.size == held.size && hg.epoch == gpu_epoch) {
						    ++DispatchCamino::g_held_gpu_hit;
						    return true;
					    }
					    ++DispatchCamino::g_held_gpu_miss;
					    if (buffer_cache.IsRegionGpuModified(held.address, held.size)) return false;
					    hg = {held.address, held.size, gpu_epoch}; // (la epoca leida ANTES de la consulta)
					    return true;
				    }()) {
					LiveCounters::Add(LiveCounters::TableRingShared);
					LiveCounters::Add(LiveCounters::TableRingSharedBytes, held.size);
					const auto [word, stride]      = word_of(words4);
					block[plan.BufferDword(i)]     = static_cast<uint32_t>(held.device);
					block[plan.BufferDword(i) + 1] = static_cast<uint32_t>(held.device >> 32u);
					block[plan.BufferDword(i) + 2] = held.dwords;
					block[plan.BufferDword(i) + 3] = word;
					block[plan.BufferDword(i) + 4] = stride;
					continue;
				}
				current = false;
				sub_why = BloquesSub::NWhyRingCopy;
				if (sub_on)
					BloquesSub::Count(!(Role() == 0 && Spec::Current() == nullptr) ? BloquesSub::NRcOwn
					                  : held.registration != (TableXpr::RingCopyMark | PageManager::ObservationEpoch())
					                      ? BloquesSub::NRcObservation
					                  : cpu_epoch(held.address, held.size) != held.cpu_epoch ? BloquesSub::NRcCpu
					                                                                         : BloquesSub::NRcGpu);
			}
			// (A speculation's guest memory writes wait for its commit: such a range is resolved, ObtainBuffer decides.)
			if (const auto* spec = Spec::Current();
			    current && held.size != 0 && spec != nullptr && spec->JournalIntersects(held.address, held.size))
				current = false;
			if (current && held.size != 0 && held.registration != buffer_cache.RegistrationEpoch()) {
				// Buffers were registered or unregistered since: it holds while none covered its tracker regions.
				for (auto region = held.address / TRACKER_REGION_SIZE, last = (held.address + held.size - 1) / TRACKER_REGION_SIZE;
				     current && region <= last; ++region)
					current = buffer_cache.RegionRegistrationEpoch(region * TRACKER_REGION_SIZE) <= held.registration;
				if (current) held.registration = buffer_cache.RegistrationEpoch();
				else sub_why = BloquesSub::NWhyRegistration;
			}
			if (current && held.size != 0) {
				// Another page of its tracker regions was written: the range itself may still be clean.
				if (const auto epoch = cpu_epoch(held.address, held.size); epoch == 0 || epoch != held.cpu_epoch) {
					LiveCensus::Scope reprove(LiveCensus::DrawPhase, 0x7ab1e, 6);
					if (block_stats) ++LiveCensus::g_table_blocks[4];
					BloquesSub::Timer sub_reprove(BloquesSub::YReprove);
					if (sub_on) BloquesSub::Count(BloquesSub::NReprove);
					current = range_clean(held.address, held.size);
					if (!current) sub_why = BloquesSub::NWhyReproveFail;
					G1::NoteReprove(current); // (g1 NP1)
					if (current) held.cpu_epoch = epoch;
				}
			}
			if (!current) {
				RnFases::Vsharp(RnFases::BloqResolver); // (render-nativo F6f)
				CensoNativo::VVsharp(CensoNativo::VResolver, 0, 0); // (censo-nativo)
				LiveCensus::Scope resolve(LiveCensus::DrawPhase, 0x7ab1e, 5);
				if (block_stats) ++LiveCensus::g_table_blocks[3];
				if (sub_on) BloquesSub::Count(BloquesSub::NResolve), BloquesSub::Count(sub_why);
				BloquesSub::Timer sub_resolve(BloquesSub::YResolveRing); // (todo el resolver)
				// (Kept only once resolved: a refusal leaves nothing a later use could take.)
				held = {};
				TableXpr::ResolvedBuffer fresh {.words = words4, .device = null_device};
				const auto [address, size] = range_of(words4);
				if (formatted || size < requested_of(words4)) fresh.special = table.special_generation;
				if (size != 0) {
					// The shader reads whole dwords from the device address; a buffer an image starts at is made from
					// the image by ObtainBuffer only (SynchronizeBufferFromImage).
					if (address % 4 != 0 || (formatted && image_starts(address))) return false;
					// (A speculation's: the guest's writes, not those its commit makes current; with none of its own
					// guest memory writes pending over the range, read as no GPU work wrote it.)
					auto* const spec        = Spec::Current();
					// (censo bloques, KYTY_CENSO_BLOQUES=1) The checks' and the copy's time per ring copy.
					static const bool censo = [] {
						const char* v = std::getenv("KYTY_CENSO_BLOQUES");
						return v != nullptr && std::atoi(v) != 0;
					}();
					const uint64_t censo_start = censo ? __rdtsc() : 0;
					// (bloques-chk, KYTY_BLOQUES_CHK) la respuesta por pagina memorizada mientras sus epocas no se muevan.
					const bool chk_own = spec == nullptr && Role() == 0 && BloquesChk::Active();
					const bool  cpu_written = BloquesChk::CpuWritten(
					    buffer_cache, address, size, chk_own, chk_own ? PageManager::ObservationEpoch() : 0,
					    chk_own ? m_context.GetCommandScheduler().CurrentTick() : 0);
					const uint64_t censo_t1 = censo ? __rdtsc() : 0;
					if (cpu_written && size <= BufferCache::CACHING_PAGESIZE &&
					    (spec == nullptr || !spec->JournalIntersects(address, size))) {
						// As ObtainBuffer: a small range the guest wrote is read from a copy in the ring (nothing held: the
						// main executor's later uses share it while it holds, TableXpr::RingCopy), not uploaded into its
						// buffer.
						auto* const shared = spec == nullptr && Role() == 0
						                         ? &table.ring_copies[((address ^ (size << 40u)) * 0x9e3779b97f4a7c15ull) >> 52u]
						                         : nullptr;
						const auto observation = PageManager::ObservationEpoch();
						const auto tick        = m_context.GetCommandScheduler().CurrentTick();
						const auto cpu         = buffer_cache.CpuModificationEpoch(address, size); // (before the copy)
						const uint64_t censo_t2 = censo ? __rdtsc() : 0;
						vk::DeviceAddress device = 0;
						// (bloques juntos) =1 windows, =2 windows checked against a plain copy; (censo bloques) =1.
						const int juntos = BloquesJuntos::Modo(); // (F6g: tambien por ventana A/B)
						uint64_t censo_copy = 0;
						bool     censo_copied = false;
						vk::DeviceAddress window_device = 0;
						const uint64_t    censo_t3      = censo ? __rdtsc() : 0;
						if (juntos != 0 && shared != nullptr && cpu != 0) {
							for (const auto& w: table.ring_windows)
								if (w.device != 0 && w.tick == tick && w.observation == observation && address >= w.base &&
								    address + size <= w.base + w.size &&
								    buffer_cache.CpuModificationEpoch(w.base, w.size) == w.cpu_epoch) {
									window_device = w.device + (address - w.base);
									break;
								}
						}
						const uint64_t censo_t3b = censo ? __rdtsc() : 0;
						if (shared != nullptr && cpu != 0 && shared->address == address && shared->size == size &&
						    shared->observation == observation && shared->tick == tick && shared->cpu_epoch == cpu) {
							device = shared->device;
							LiveCounters::Add(LiveCounters::TableRingShared);
							LiveCounters::Add(LiveCounters::TableRingSharedBytes, size);
						} else if (window_device != 0 && juntos != 2) {
							device = window_device;
							BloquesJuntos::g.taken.fetch_add(1, std::memory_order_relaxed);
							BloquesJuntos::MaybeReport();
							LiveCounters::Add(LiveCounters::TableRingShared);
							LiveCounters::Add(LiveCounters::TableRingSharedBytes, size);
						} else if (const bool windowed = juntos != 0 && shared != nullptr && cpu != 0 && window_device == 0;
						           windowed && [&] {
							           // A window of the whole pages around the range plus the next page.
							           const uint64_t base = address & ~uint64_t {4095};
							           const uint64_t end  = ((address + size + 4095) & ~uint64_t {4095}) + 4096;
							           if (end - base > 16384) return false;
							           const uint64_t wepoch = buffer_cache.CpuModificationEpoch(base, end - base);
							           if (wepoch == 0) return false;
							           const uint64_t t0 = censo ? __rdtsc() : 0;
							           auto [wmapped, woffset] = upload.Map(end - base, 16, false);
							           if (wmapped == nullptr ||
							               !Libs::LibKernel::Memory::TryReadBackingToHost(base, wmapped, end - base))
								           return false;
							           upload.Commit();
							           if (censo) censo_copy = __rdtsc() - t0;
							           censo_copied = true;
							           const auto wdev = upload.BufferDeviceAddress() + woffset;
							           table.ring_windows[table.ring_window_next++ % TableXpr::RingWindows] = {
							               .base = base, .size = end - base, .observation = observation, .tick = tick,
							               .cpu_epoch = wepoch, .device = wdev,
							               .host = reinterpret_cast<const uint8_t*>(wmapped)};
							           device = wdev + (address - base);
							           BloquesJuntos::g.windows.fetch_add(1, std::memory_order_relaxed);
							           BloquesJuntos::g.window_bytes.fetch_add(end - base, std::memory_order_relaxed);
							           return true;
						           }()) {
							LiveCounters::Add(LiveCounters::TableRingCopies);
							LiveCounters::Add(LiveCounters::TableRingBytes, size);
							if (shared != nullptr)
								*shared = {.address = address, .size = size, .observation = observation, .tick = tick,
								           .cpu_epoch = cpu, .device = device};
						} else if (const uint64_t t0 = censo ? __rdtsc() : 0; true)
						if (auto [mapped, offset] = upload.Map(size, 16, false);
						           mapped != nullptr && (spec != nullptr ? CorteAnillo::Copy(spec, address, mapped, size, upload, offset)
						                                                 : Libs::LibKernel::Memory::TryReadBackingToHost(address, mapped, size))) {
							upload.Commit();
							if (censo) censo_copy = __rdtsc() - t0;
							censo_copied = true;
							if (juntos == 2 && window_device != 0) {
								// (=2) The window's bytes at the range against the copy just made: reads the ring's mapping.
								BloquesJuntos::g.checked.fetch_add(1, std::memory_order_relaxed);
								BloquesJuntos::MaybeReport(); // (F6g: la linea tambien en =2 sin censo)
								for (const auto& w: table.ring_windows)
									if (w.device != 0 && window_device >= w.device && window_device < w.device + w.size) {
										if (w.host != nullptr &&
										    std::memcmp(w.host + (window_device - w.device), mapped, size) != 0)
											BloquesJuntos::NoteMismatch(address, size);
										break;
									}
							}
							if (spec != nullptr) spec->NoteCleanReadRing(address, size);
							device = upload.BufferDeviceAddress() + offset;
							if constexpr (Pol::worker) m_weave_copias.push_back({address, size, cpu}); // [MT-WEAVE] (int-weave2-b3: su epoca ANTES de la copia, para TableDrawWeave)
							LiveCounters::Add(LiveCounters::TableRingCopies);
							LiveCounters::Add(LiveCounters::TableRingBytes, size);
							F0Measure::NoteRingCopy(address, size); // (f0)
							if (shared != nullptr && cpu != 0)
								*shared = {.address     = address,
								           .size        = size,
								           .observation = observation,
								           .tick        = tick,
								           .cpu_epoch   = cpu,
								           .device      = device};
						}
						if (censo && censo_copied) {
							// (censo bloques) Inside the 4 KiB page, or the next, of an earlier copy of this submission and
							// observation epoch whose tracker epoch held?
							const uint64_t censo_t4 = __rdtsc();
							bool inside = false;
							for (const auto& w: table.censo_windows)
								if (w.size != 0 && w.tick == tick && w.observation == observation && address >= w.base &&
								    address + size <= w.base + w.size &&
								    buffer_cache.CpuModificationEpoch(w.base, w.size) == w.cpu_epoch) {
									inside = true;
									break;
								}
							const uint64_t base = address & ~uint64_t {4095};
							const uint64_t end  = ((address + size + 4095) & ~uint64_t {4095}) + 4096;
							table.censo_windows[table.censo_next++ % TableXpr::RingWindows] = {
							    .base = base, .size = end - base, .observation = observation, .tick = tick,
							    .cpu_epoch = buffer_cache.CpuModificationEpoch(base, end - base)};
							BloquesJuntos::g.c_censo.fetch_add(__rdtsc() - censo_t4, std::memory_order_relaxed);
							BloquesJuntos::g.c_dirty.fetch_add(censo_t1 - censo_start, std::memory_order_relaxed);
							BloquesJuntos::g.c_epochs.fetch_add(censo_t2 - censo_t1, std::memory_order_relaxed);
							BloquesJuntos::g.c_juntos.fetch_add(censo_t3b - censo_t3, std::memory_order_relaxed);
							BloquesJuntos::NoteCenso(inside, size, __rdtsc() - censo_start, censo_copy);
						}
						// (The V#'s later uses take it from its held entry.)
						if (device != 0 && shared != nullptr && cpu != 0)
							held = {.words        = words4,
							        .dwords       = static_cast<uint32_t>(size / 4),
							        .special      = fresh.special,
							        .device       = device,
							        .address      = address,
							        .size         = size,
							        .cpu_epoch    = cpu,
							        .registration = TableXpr::RingCopyMark | observation};
						if (device != 0) {
							if (sub_on) BloquesSub::Count(BloquesSub::NResolveRing);
							const auto [word, stride]      = word_of(words4);
							block[plan.BufferDword(i)]     = static_cast<uint32_t>(device);
							block[plan.BufferDword(i) + 1] = static_cast<uint32_t>(device >> 32u);
							block[plan.BufferDword(i) + 2] = static_cast<uint32_t>(size / 4);
							block[plan.BufferDword(i) + 3] = word;
							block[plan.BufferDword(i) + 4] = stride;
							continue;
						}
					}
					if (sub_on) BloquesSub::Count(BloquesSub::NResolveObtain);
					BloquesSub::Timer sub_obtain(BloquesSub::YResolveObtain);
					if constexpr (Pol::worker) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
					if (cpu_written) buffer_cache.EnsureBufferContents(address, size);
					const auto [owner, offset] = buffer_cache.ObtainBuffer(address, size, false, formatted);
					region_epochs.fill({UINT64_MAX, 0});
					// (The epoch before the dirty check: a write after it moves the epoch.)
					fresh.cpu_epoch = buffer_cache.CpuModificationEpoch(address, size);
					if (owner == nullptr || buffer_cache.GetBufferIfLive(buffer_cache.FindBuffer(address, size)) != owner ||
					    buffer_cache.IsRegionCpuModified(address, size))
						return false;
					if (Spec::Current() != nullptr && buffer_cache.IsRegionCpuDirty(address, size)) fresh.cpu_epoch = 0;
					fresh.device       = owner->BufferDeviceAddress() + offset;
					fresh.dwords       = static_cast<uint32_t>(std::min<uint64_t>(size / 4, UINT32_MAX));
					fresh.address      = address;
					fresh.size         = size;
					fresh.registration = buffer_cache.RegistrationEpoch(); // (after ObtainBuffer's own registrations)
				}
				held = fresh;
			}
			// (A speculation's: the buffer of the range its device address is in.)
			if (auto* spec = Spec::Current(); spec != nullptr && held.size != 0) spec->NoteBufferRange(held.address, held.size);
			const auto [word, stride]      = word_of(words4);
			block[plan.BufferDword(i)]     = static_cast<uint32_t>(held.device);
			block[plan.BufferDword(i) + 1] = static_cast<uint32_t>(held.device >> 32u);
			block[plan.BufferDword(i) + 2] = held.dwords;
			block[plan.BufferDword(i) + 3] = word;
			block[plan.BufferDword(i) + 4] = stride;
		}
		// (dw14, solo KYTY_PAR_VERIFICA / tej) Cada bufer de solo lectura del bloque, por los bytes del juego que la GPU
		// leera (no escritos por la GPU): el bloque del trabajador (copia del anillo de un rango sucio al traducir) y el de la
		// verificacion (el bufer de la cache, ya subido por la entrega anterior / H1) comparan por contenido.
		if (TejRepro::t_rec || TejRepro::t_note)
			for (size_t i = 0; i < plan.buffers.size(); ++i) {
				const auto& resource = program.info.buffers[i];
				if (resource.written || resource.atomic) continue;
				const auto [address, size] = range_of(entries[i].first);
				const uint64_t dev = block[plan.BufferDword(i)] | uint64_t {block[plan.BufferDword(i) + 1]} << 32u;
				if (size == 0 || size > TejRepro::kContentMax || dev == 0 || dev == null_device ||
				    buffer_cache.IsRegionGpuModified(address, size))
					continue;
				// (modo4-verifica 2) Por RANGO del juego (direccion, tamano), no por sus bytes de ahora: el bloque del trabajador
				// se hasheaba con los bytes de SU momento y el de la verificacion con los de la entrega, y el mismo bufer de la
				// cache (que la entrega sube antes del segmento: current / H1) salia 'push distinto' sin que la GPU leyera nada
				// distinto. Que los bytes sean los de ahora lo miden H1 (tras subir), H2 y H3 aparte.
				const uint64_t key[2] = {address, size};
				TejRepro::ContentNoteGuest(0, dev, 0, reinterpret_cast<const uint8_t*>(key), sizeof(key));
			}
		if (TableWatchState::g_current.watch != nullptr)
			for (size_t i = 0; i < plan.buffers.size(); ++i)
				TableWatchNote(entries[i].first,
				               block[plan.BufferDword(i)] | uint64_t {block[plan.BufferDword(i) + 1]} << 32u);
		if (plan.BlockDwords() != 0) { // (a stage with neither slots nor buffers reads no block)
			BloquesSub::Timer sub_copy(BloquesSub::YBlockCopy); // (bloques-sub)
			if (Techo::On()) BloquesSub::Count(BloquesSub::NBlocks);
			blocks[st] = upload.BufferDeviceAddress() + upload.Copy(block.data(), block.size() * sizeof(uint32_t), 16);
		}
	}
	return true;
}
template bool RenderExecutor::TableBlocksT<Mt::TablaPol::Politica::Worker>( // [MT-WEAVE]
    TablePair&, std::array<std::span<const uint32_t>, 2>, std::array<vk::DeviceAddress, 2>&, bool*); // [MT-WEAVE]
// (int-weave2-b2, docs §44) trad1 en el worker: lee la entrada de la SERIE (Trad1Peek, sin escribir) y anota el efecto // [MT-WEAVE]
// (mt/trad1Diferido.h); la serie lo aplica en orden con WeaveAplicaTrad1. false = hueco con motivo. // [MT-WEAVE]
bool RenderExecutor::WeaveTrad1Worker(uint64_t address, uint64_t size, bool formatted, vk::DeviceAddress& device) { // [MT-WEAVE]
	const uint32_t modo = formatted ? Trad1Fmt::Mode() : Trad1::Mode(); // [MT-WEAVE]
	if (modo != 1 || m_weave_trad1 == nullptr || formatted || LaneSync::g_on || // [MT-WEAVE] (formateados: invalidan texturas, de la serie)
	    kyty_local_table_written_memo.load(std::memory_order_relaxed) == 0) // [MT-WEAVE]
		return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
	const auto* serie = CatalogTable(); // [MT-WEAVE] (la tabla de la serie: el executor cuyo catalogo lee)
	const auto* range = serie != nullptr ? serie->Trad1Peek(address, size) : nullptr; // [MT-WEAVE]
	Mt::Trad1Dif::Nota nota; // [MT-WEAVE]
	const auto id_bits = [](const BufferId& id) { // [MT-WEAVE]
		auto& x = const_cast<BufferId&>(id); // [MT-WEAVE]
		return uint64_t {std::atomic_ref<uint32_t>(x.index).load(std::memory_order_relaxed)} | // [MT-WEAVE]
		       uint64_t {std::atomic_ref<uint32_t>(x.generation).load(std::memory_order_relaxed)} << 32u; // [MT-WEAVE]
	}; // [MT-WEAVE]
	if (range == nullptr || !Mt::Trad1Dif::LeeEntrada(*range, address, size, nota, id_bits)) { // [MT-WEAVE]
		Mt::Trad1Dif::g_sin_prueba.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
		return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
	} // [MT-WEAVE]
	nota.llamada = m_weave_llamada; // [MT-WEAVE]
	m_weave_trad1->v.push_back(nota); // [MT-WEAVE]
	Mt::Trad1Dif::g_anotadas.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
	device = nota.device; // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]
// (int-weave2-b2) La draw de tabla del worker: el par del catalogo de la serie (leido compartido, como PrepEvaluate) y // [MT-WEAVE]
// TableBlocksT<Worker> con los user data de ESTE estado. Lo que TableBlocksT no deja hacer es hueco con motivo. // [MT-WEAVE]
bool RenderExecutor::WeaveTablaDraw(const HW::Shader& sh, std::array<vk::DeviceAddress, 2>& blocks, bool* writes) { // [MT-WEAVE]
	const auto& vs = sh.GetVs(); // [MT-WEAVE]
	if (LaneSync::g_on || ::Loader::DemonsSoulsWriteAudit::SplitOn()) return Mt::TablaPol::Nota(Mt::TablaPol::Concurrente), false; // [MT-WEAVE] (escriben en la cache al leer)
	if (m_catalog == nullptr || vs.es_regs.data_addr == 0 || vs.ls_regs.data_addr != 0 || vs.hs_regs.data_addr != 0) // [MT-WEAVE]
		return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
	const std::array<uint64_t, 3> pair_key {vs.es_regs.data_addr, sh.GetPs().ps_regs.data_addr, // [MT-WEAVE]
	                                        static_cast<uint32_t>(vs.start_instance_user_sgpr)}; // [MT-WEAVE]
	const auto pair_hash = XXH3_64bits(pair_key.data(), sizeof(pair_key)); // [MT-WEAVE]
	std::shared_lock<CatalogMutex> read(m_catalog->m_catalog_mutex); // [MT-WEAVE]
	auto* table = m_catalog->m_table_xpr.get(); // [MT-WEAVE]
	if (table == nullptr) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
	const auto found = table->pairs.find(pair_hash); // [MT-WEAVE]
	if (found == table->pairs.end()) return Mt::TablaPol::Nota(Mt::TablaPol::Obtener), false; // [MT-WEAVE]
	auto& pair = const_cast<TablePair&>(found->second); // [MT-WEAVE] (el Worker no lo cambia: vuelve antes de portable/respecialize)
	if (pair.vs != pair_key[0] || pair.ps != pair_key[1] || pair.start_instance != vs.start_instance_user_sgpr || pair.refused || // [MT-WEAVE]
	    pair.respecialize || pair.programs[0] == nullptr || pair.generation[0] != ShaderMapGeneration()) // [MT-WEAVE]
		return Mt::TablaPol::Nota(Mt::TablaPol::Invalida), false; // [MT-WEAVE]
	const std::array<std::span<const uint32_t>, 2> user_data {std::span<const uint32_t> {vs.gs_user_sgpr.value}, // [MT-WEAVE]
	                                                          std::span<const uint32_t> {sh.GetPs().ps_user_sgpr.value}}; // [MT-WEAVE]
	return TableBlocksT<Mt::TablaPol::Politica::Worker>(pair, user_data, blocks, writes); // [MT-WEAVE]
} // [MT-WEAVE]
// La serie, al reproducir EN ORDEN la draw del worker: lo que el camino trad1=1 de TableBlocks haria con esa entrada. // [MT-WEAVE]
// false: la entrada o sus terminos cambiaron (la draw la hace la serie). Solo el executor de la serie (Role 0). // [MT-WEAVE]
bool RenderExecutor::WeaveAplicaTrad1(const Mt::Trad1Dif::Nota& n) { // [MT-WEAVE]
	if (Role() != 0) return false; // [MT-WEAVE]
	auto& buffer_cache = m_context.GetBufferCache(); // [MT-WEAVE]
	auto& table        = OwnTable(); // [MT-WEAVE]
	buffer_cache.Trad1EnableCoverage(); // [MT-WEAVE]
	auto& range = table.Trad1Find(n.address, n.size); // [MT-WEAVE]
	const uint64_t owner = uint64_t {range.owner.index} | uint64_t {range.owner.generation} << 32u; // [MT-WEAVE]
	if (range.address != n.address || range.size != n.size || range.device != n.device || owner != n.owner || // [MT-WEAVE]
	    range.owner_buffer != n.owner_buffer || range.registration != n.registration || range.coverage != n.coverage) // [MT-WEAVE]
		return false; // [MT-WEAVE]
	if (!BloquesRapido::RegistrationHolds(buffer_cache, n.address, n.size, range.registration, TRACKER_REGION_SIZE, // [MT-WEAVE]
	                                      TRACKER_ADDRESS_SIZE / TRACKER_REGION_SIZE) || // [MT-WEAVE]
	    buffer_cache.GetBufferIfLive(range.owner) != range.owner_buffer || // [MT-WEAVE]
	    buffer_cache.Trad1CoverageMoved(n.address, n.size, range.coverage)) // [MT-WEAVE]
		return false; // [MT-WEAVE]
	TableXpr::T1St(range.registration, buffer_cache.RegistrationEpoch()); // [MT-WEAVE]
	if (!buffer_cache.Trad1RenoteWritten(range.owner, range.owner_buffer, n.address, n.size, range.registration, range.coverage)) // [MT-WEAVE]
		return false; // [MT-WEAVE]
	TableXpr::T1St(range.used, ++table.trad1_clock); // [MT-WEAVE]
	++Trad1::g.hits; // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

// The page table ranges the pair's flat and global loads read made current, as the normal path's PrepareBdaBindings
// does at every use (the read plans' words from the user data and the blocks' slots); an unbounded plan, all of them.
// (Without it, particle simulations at Stonefang read stale pages: readbacks the game crashed on, and indirect
// arguments that lost the device.)
// (dispatch-barato, KYTY_DISPATCH_BARATO) La entrada del memo de evaluacion del dispatch en curso (TableDispatch): sus
// rangos BDA. EvaluateBdaReadPlan es funcion pura del plan del programa, la user data y los slots del bloque; con acierto
// del memo los tres son los de la entrada (mismo programa, misma user data, bloque copiado de la entrada), asi que sus
// rangos tambien: se reusan (=1) o se evaluan y comparan (=2). PrepareBdaReadRanges se hace siempre (depende del estado).
struct BaratoBda {
	std::vector<GuestRange>* ranges  = nullptr; // (la entrada; null: dispatch sin memo)
	bool*                    valid   = nullptr;
	bool*                    bounded = nullptr;
	bool                     hit     = false;   // (acierto del memo en este dispatch)
};
inline thread_local BaratoBda t_barato_bda;
// (dispatch-barato) TableDispatch entero, 1 de cada 8 del hilo de render, con acierto del memo o sin.
struct BaratoClock {
	uint64_t t0 = 0;
	~BaratoClock() {
		if (t0 == 0) return;
		const uint64_t c = __rdtsc() - t0;
		if (t_hit) ReusoMemo::Add(ReusoMemo::BCicHit, c), ReusoMemo::Add(ReusoMemo::BHit);
		else ReusoMemo::Add(ReusoMemo::BCicMiss, c), ReusoMemo::Add(ReusoMemo::BMiss);
	}
	static inline thread_local bool     t_hit = false;
	static inline thread_local uint32_t t_n   = 0;
};

void RenderExecutor::TablePrepareBda(const TablePair& pair, std::array<std::span<const uint32_t>, 2> user_data) {
	const auto global = [&](uint32_t st) { return pair.programs[st] != nullptr && pair.programs[st]->table_plan.global_memory; };
	const BaratoBda barato = t_barato_bda;
	t_barato_bda           = {};
	if (!global(0) && !global(1)) return;
	auto&                                               table = OwnTable();
	thread_local ShaderRecompiler::IR::ResourceSnapshot snapshot;
	thread_local std::vector<GuestRange>                ranges, stage_ranges;
	if (barato.ranges != nullptr && barato.hit && *barato.valid && ReusoMemo::MemoMode() == 1 && !Techo::On()) {
		ReusoMemo::Add(ReusoMemo::BBdaReuso);
		auto& resources = m_context.GetGpuResources();
		if (!*barato.bounded || !resources.PrepareBdaReadRanges(*barato.ranges)) resources.PrepareBda();
		return;
	}
	ranges.clear();
	BdaRepite::Scope repite; // (bda-repite, KYTY_TECHO: solo mide)
	bool bounded = true;
	for (uint32_t st = 0; st < 2 && bounded; ++st) {
		if (!global(st)) continue;
		const auto& program = *pair.programs[st];
		snapshot.user_data.assign(user_data[st].begin(), user_data[st].end());
		snapshot.flattened_srt.assign(table.blocks[st].begin(), table.blocks[st].begin() + program.table_plan.slots.size());
		if (repite.on) BdaRepite::AddStage(repite.key, st, program.bda_read_plan, snapshot.user_data, snapshot.flattened_srt);
		bounded = ShaderRecompiler::IR::EvaluateBdaReadPlan(program.bda_read_plan, snapshot, stage_ranges);
		ranges.insert(ranges.end(), stage_ranges.begin(), stage_ranges.end());
	}
	repite.Eval(bounded, ranges);
	if (barato.ranges != nullptr) { // (dispatch-barato)
		ReusoMemo::Add(ReusoMemo::BBdaEval);
		if (barato.hit && *barato.valid) { // (=2: lo evaluado contra la entrada)
			ReusoMemo::Add(ReusoMemo::BBdaComp);
			if (*barato.bounded != bounded || *barato.ranges != ranges) {
				ReusoMemo::Add(ReusoMemo::BBdaDifs);
				static std::atomic<uint32_t> shown {0};
				if (shown.fetch_add(1, std::memory_order_relaxed) < 16)
					std::printf("[dispatch-barato] DIFERENCIA BDA en CS 0x%llx: %zu rangos guardados, %zu evaluados\n",
					            static_cast<unsigned long long>(pair.vs), barato.ranges->size(), ranges.size());
			}
		} else {
			barato.ranges->assign(ranges.begin(), ranges.end());
			*barato.bounded = bounded;
			*barato.valid   = true;
		}
	}
	auto& resources = m_context.GetGpuResources();
	if (!bounded || !resources.PrepareBdaReadRanges(ranges)) resources.PrepareBda();
}

// A set's images in their layouts (other work may have moved them since the set was last bound), a DCC image's
// pending fast clear applied first, as the normal path's FindTexture does (a speculation's refuses: its packet is a
// hole), unless the draw's targets are not those the set was made for (an image held as a texture became a target,
// or the reverse).
bool RenderExecutor::TableTransit(const TableImageSet& set, vk::CommandBuffer vk_buffer,
                                  const NativeXprDrawState* draw_state) {
	auto& textures = m_context.GetTextureCache();
	for (const auto& dep: set.images) {
		auto* image = textures.m_slot_images.try_get(dep.id);
		if (image == nullptr) return false;
		// A target of the draw: NativeXprEmitTargets put it in its attachment layout, which the set must have been
		// made for; an image the set holds as a texture must not be one.
		const auto target = draw_state == nullptr
		                        ? decltype(draw_state->targets.end()) {}
		                        : std::ranges::find(draw_state->targets, dep.id, &NativeXprDrawState::Target::id);
		const bool is_target = draw_state != nullptr && target != draw_state->targets.end();
		if (is_target != dep.target || (is_target && (target->layout != dep.layout || target->access != dep.access)))
			return false;
		if (is_target) continue;
		// An image the shader writes is GPU-modified, CPU-clean and current with buffer writes (as the normal path's
		// FindTexture leaves a storage image: it acquires it again otherwise). One written since the set was proven this
		// frame (by the CPU, a GPU buffer write, or into its stencil plane) is uploaded by the normal path's FindTexture.
		if ((dep.storage && !image->SafeToDownload()) || TableRefreshPending(*image, dep.desc)) return false;
		if (dep.desc.info.metadata.kind == ImageMetadataKind::Dcc) {
			if (image->info.IsVolume()) return false;
			const auto address = dep.desc.info.metadata.range.address;
			for (uint32_t layer = dep.range.base_layer; layer < dep.range.base_layer + dep.range.layer_count; ++layer) {
				if (layer >= 32) return false;
				if (!textures.IsMetaCleared(address, layer)) continue;
				// The normal path's FindTexture clears its layers first. A speculation's packet is a hole that does:
				// the work after it finds them cleared (speculation-state.h).
				if (auto* spec = Spec::Current()) {
					for (uint32_t at = layer; at < std::min(dep.range.base_layer + dep.range.layer_count, 32u); ++at)
						if (textures.IsMetaCleared(address, at)) spec->ConsumeMeta(address, at);
					return Spec::Refuse("table: cleared texture"), false;
				}
				// The main executor's: FindTexture, as the normal path's use (it clears what it can, into this command
				// buffer, before the transitions below; what it leaves pending, the normal path binds as well).
				if (Role() != 0 || !image->registered || image->depth_id || image->binding.needs_rebind) return false;
				(void)textures.FindTexture(dep.id, dep.desc);
				image = textures.m_slot_images.try_get(dep.id);
				if (image == nullptr || image->serial != dep.serial ||
				    m_context.GetCommandScheduler().Current().RawHandle() != vk_buffer)
					return false;
				break;
			}
		}
		// A depth image with an HTile clear pending: the normal path's FindTexture clears it first
		// (KYTY_SAMPLE_PENDING_HTILE_CLEAR, upstream 5a65bfb); the draw or dispatch is left to it.
		if (image->info.IsDepth() && TextureCache::SampleHtileClearOn()) {
			uint64_t meta    = 0;
			bool     consume = false;
			if (textures.SampleHtileClearPending(*image, dep.desc, &meta, &consume)) {
				if (auto* spec = Spec::Current()) {
					if (consume) spec->ConsumeMeta(meta, 0);
					return Spec::Refuse("table: depth texture with an HTile clear pending"), false;
				}
				return false;
			}
		}
	}
	// As CommitBindings': the transitions all precede the one draw or dispatch.
	const TransitGroup transit_group;
	for (const auto& dep: set.images)
		if (!dep.target)
			textures.m_slot_images[dep.id].Transit(dep.layout, dep.access, dep.whole ? std::nullopt : std::optional {dep.range},
			                                       vk_buffer);
	return true;
}

// (int-traslado-worker) De DevList1454/KytyPS5-DSW (GPL-2-only), table-xpr.inc. El acceso de shader que un set anade al // [MT-WEAVE]
// adjunto `id` (KYTY_TABLE_TARGET_READ; nuestro camino no lo usa: target_read vacio, devuelve nada).
vk::AccessFlags2 RenderExecutor::TableTargetRead(const TableImageSet& set, ImageId id) { // [MT-WEAVE]
	vk::AccessFlags2 read {}; // [MT-WEAVE]
	for (const auto& dep: set.images) // [MT-WEAVE]
		if (dep.target && dep.id == id) read |= dep.target_read; // [MT-WEAVE]
	return read; // [MT-WEAVE]
} // [MT-WEAVE]
// KYTY_TABLE_MEMO del fork (memo_epoch): nuestro TableXpr no tiene memo; nada que invalidar. // [MT-WEAVE]
void RenderExecutor::TableMemoRetired() {} // [MT-WEAVE]

// (int-traslado-worker) De DevList1454/KytyPS5-DSW (GPL-2-only), table-xpr.inc TableTransitPlaced. TableTransit no // [MT-WEAVE]
// grabaria nada: las imagenes del set son las que permiten los adjuntos de la draw, ninguna espera subida ni clear, los
// shaders no escriben ninguna y cada una esta en su disposicion y acceso. Solo lectura, fuera del hilo de GPU: el estado
// de barrera bajo el cerrojo de estado de la imagen. Un DCC (clears pendientes), una profundidad con HTile, una imagen
// de storage y una con estados por subrecurso se dejan a TableTransit.
bool RenderExecutor::TableTransitPlaced(const TableImageSet& set, const NativeXprDrawState* draw_state) const { // [MT-WEAVE]
	auto&          textures = m_context.GetTextureCache(); // [MT-WEAVE]
	constexpr auto writes   = vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eShaderWrite | // [MT-WEAVE]
	                        vk::AccessFlagBits2::eMemoryWrite; // [MT-WEAVE]
	for (const auto& dep: set.images) { // [MT-WEAVE]
		const auto* image = textures.m_slot_images.try_get(dep.id); // [MT-WEAVE]
		if (image == nullptr || image->serial != dep.serial) return false; // [MT-WEAVE]
		const auto target = draw_state == nullptr // [MT-WEAVE]
		                        ? decltype(draw_state->targets.end()) {} // [MT-WEAVE]
		                        : std::ranges::find(draw_state->targets, dep.id, &NativeXprDrawState::Target::id); // [MT-WEAVE]
		const bool is_target = draw_state != nullptr && target != draw_state->targets.end(); // [MT-WEAVE]
		if (is_target != dep.target || (is_target && (target->layout != dep.layout || target->access != dep.access))) // [MT-WEAVE]
			return false; // [MT-WEAVE]
		if (is_target) continue; // [MT-WEAVE]
		if (dep.storage || dep.desc.info.metadata.kind == ImageMetadataKind::Dcc || TableRefreshPending(*image, dep.desc)) // [MT-WEAVE]
			return false; // [MT-WEAVE]
		if (image->info.IsDepth() && (dep.desc.info.metadata.kind == ImageMetadataKind::Htile || // [MT-WEAVE]
		                              image->info.metadata.kind == ImageMetadataKind::Htile)) // [MT-WEAVE]
			return false; // [MT-WEAVE]
		const Image::StateLock lock(*image); // [MT-WEAVE]
		const auto&            state = image->backing.state; // [MT-WEAVE]
		if (!image->backing.subresource_states.empty() || state.layout != dep.layout || state.access_mask != dep.access || // [MT-WEAVE]
		    static_cast<bool>(dep.access & writes)) // [MT-WEAVE]
			return false; // [MT-WEAVE]
	} // [MT-WEAVE]
	return true; // [MT-WEAVE]
} // [MT-WEAVE]

RenderExecutor::TableResult RenderExecutor::TableDraw(CommandBuffer& buffer, TablePair& pair, TableVariant& variant, // [MT-WEAVE]
                                                      const NativeXprDrawState& draw_state, std::span<const uint64_t> commands, // [MT-WEAVE]
                                                      uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type, // [MT-WEAVE]
                                                      const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	return TableDrawT<Mt::TablaPol::Politica::Serie>(buffer, pair, variant, draw_state, commands, index_base, index_bytes, index_type, direct); // [MT-WEAVE]
} // [MT-WEAVE]
// (int-weave2-b3, docs §44) La misma draw de tabla para un worker del weave (Pol::worker): resuelve sin escribir en lo // [MT-WEAVE]
// compartido (si falta algo, hueco con motivo en Mt::Aparte::g_huecos) y graba sus ordenes en m_weave_grab, una lista // [MT-WEAVE]
// nuestra (no un secundario); lo que la serie hace en su primario (adjuntos y transito del set, BeginRendering, estado // [MT-WEAVE]
// dinamico, barrera de escritura) va como ACCION en su sitio del orden, y la aplica la serie al reproducir (WeaveAplica). // [MT-WEAVE]
// Con Serie todas las ramas `if constexpr (Pol::worker)` desaparecen: el cuerpo es el de antes. // [MT-WEAVE]
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): weave-draw.inc (TableDraw<Weave::Worker>, grabacion aparte). // [MT-WEAVE]
template <class Pol> // [MT-WEAVE]
RenderExecutor::TableResult RenderExecutor::TableDrawT(CommandBuffer& buffer, TablePair& pair, TableVariant& variant, // [MT-WEAVE]
                                                       const NativeXprDrawState& draw_state, std::span<const uint64_t> commands, // [MT-WEAVE]
                                                       uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type, // [MT-WEAVE]
                                                       const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	// (int-traslado-worker) Weave::Worker: DSW (GPL-2) TableDraw<Weave::Worker>, ganchos H37-H57, en nuestras estructuras. La // [MT-WEAVE]
	// draw se graba en el hilo del worker (su vista del buffer del hilo de GPU: la grabacion aparte, vulkan-recording // [MT-WEAVE]
	// BeginApart/EndApart, que el turno empalma, SpliceApartPart) con lo que su hebra tiene ligado. El worker no abre pase // [MT-WEAVE]
	// (WeavePass, primero en su draw), toma indices y argumentos de buferes vivos que los tienen limpios, liga el handle // [MT-WEAVE]
	// del pipeline tal cual (anotado en made.back()), y deja al turno la emision de los adjuntos y el transito del set // [MT-WEAVE]
	// (hallados en su sitio, o una necesidad cada uno), la tabla BDA (un hueco) y todos los sellos. // [MT-WEAVE]
	if constexpr (kWeaveWorker<Pol>) { // [MT-WEAVE]
		// (Nuestros modos que miden, verifican, capturan o especulan, y nuestras draws de argumentos de la GPU: la serie.) // [MT-WEAVE]
		if (Spec::Current() != nullptr || LiveCensus::Mdraw::Active() || PortR::Verifying() || TrustedDepth::Mode() != 0 || // [MT-WEAVE]
		    TrustedDepth::StatsOn() || Render1::Mode() == 2 || HwScene::Active() || PathTrace::Requested() || Techo::On() || // [MT-WEAVE]
		    Repite::On() || MedirLotes::On() || PrepMt::g_mode || TejRepro::t_rec || TejRepro::t_note || // [MT-WEAVE]
		    Render5Flags::Capturing() || Render5Flags::Wanted(Render5Flags::Ssr) || Render5Flags::Wanted(Render5Flags::Contact) || // [MT-WEAVE]
		    Render5Flags::Wanted(Render5Flags::RtSun) || Render5Flags::Wanted(Render5Flags::ParticlesDebug) || FrameGen::Capturing() || // [MT-WEAVE]
		    (direct != nullptr && (direct->indirect || direct->indirect_args != 0 || direct->gpu_args != 0))) // [MT-WEAVE]
			return WeaveMiss(Weave::Miss::Other), TableResult::Native; // [MT-WEAVE]
		WeavePass(buffer, draw_state.rendering); // H37 // [MT-WEAVE]
		auto&       scratch = WeaveHere(); // [MT-WEAVE]
		auto&       table   = scratch.table; // [MT-WEAVE]
		const auto& sh      = buffer.GetShaders(); // [MT-WEAVE]
		const auto  stages  = pair.programs[1] != nullptr ? 2u : 1u; // [MT-WEAVE]
		const std::array<std::span<const uint32_t>, 2> user_data {std::span<const uint32_t> {sh.GetVs().gs_user_sgpr.value}, // [MT-WEAVE]
		                                                          std::span<const uint32_t> {sh.GetPs().ps_user_sgpr.value}}; // [MT-WEAVE]
		// H38: sin el explorador (scout). H39: la evaluacion y la recogida, las del worker. // [MT-WEAVE]
		if (!TableEvaluateT<Pol>(pair, user_data)) return TableResult::Native; // [MT-WEAVE]
		TableGatherT<Pol>(pair, user_data); // [MT-WEAVE]
		auto* set = TableSetT<Pol>(buffer, pair, &variant, &draw_state); // H40 (sin TableDrawStateSet) // [MT-WEAVE]
		if (set == nullptr) return TableResult::Native; // [MT-WEAVE]
		auto&      buffer_cache = m_context.GetBufferCache(); // [MT-WEAVE]
		const uint64_t stride   = sizeof(vk::DrawIndexedIndirectCommand); // [MT-WEAVE]
		std::array<std::pair<uint64_t, uint64_t>, 4> region_epochs; // [MT-WEAVE]
		region_epochs.fill({UINT64_MAX, 0}); // [MT-WEAVE]
		const auto cpu_epoch = [&](uint64_t address, uint64_t size) { // [MT-WEAVE]
			const auto region = address / TRACKER_REGION_SIZE; // [MT-WEAVE]
			if (region != (address + size - 1) / TRACKER_REGION_SIZE) return buffer_cache.CpuModificationEpoch(address, size); // [MT-WEAVE]
			auto& known = region_epochs[region & 3u]; // [MT-WEAVE]
			if (known.first != region) known = {region, buffer_cache.CpuModificationEpoch(address, size)}; // [MT-WEAVE]
			return known.second; // [MT-WEAVE]
		}; // [MT-WEAVE]
		auto& result = *WeaveParcel().result; // [MT-WEAVE]
		const auto note_buffer = [&](bool args, uint64_t begin, uint64_t end, uint64_t epoch) { // H41 // [MT-WEAVE]
			result.held_buffers.push_back({.args = args, .begin = begin, .end = end, .cpu_epoch = epoch}); // [MT-WEAVE]
		}; // [MT-WEAVE]
		// H42: el indice o los argumentos, de la entrada retenida del worker o de un bufer vivo que tiene el rango limpio // [MT-WEAVE]
		// (LookupBufferMh); una busqueda, una subida o indices escritos por la CPU (nuestro: sin la subida del turno) son // [MT-WEAVE]
		// huecos. // [MT-WEAVE]
		const auto obtain = [&](TableXpr::HeldBuffer& held, uint64_t address, uint64_t size) -> std::pair<Buffer*, uint64_t> { // [MT-WEAVE]
			const bool args = &held == &table.args; // [MT-WEAVE]
			if (held.buffer != nullptr && address >= held.begin && address + size <= held.end && // [MT-WEAVE]
			    held.registration == buffer_cache.RegistrationEpoch() && held.cpu_epoch != 0 && // [MT-WEAVE]
			    cpu_epoch(held.begin, held.end - held.begin) == held.cpu_epoch) { // [MT-WEAVE]
				note_buffer(args, held.begin, held.end, held.cpu_epoch); // [MT-WEAVE]
				return {held.buffer, held.buffer->Offset(address)}; // [MT-WEAVE]
			} // [MT-WEAVE]
			held                           = {}; // [MT-WEAVE]
			const auto registration_before = buffer_cache.RegistrationEpoch(); // [MT-WEAVE]
			const auto epoch               = buffer_cache.CpuModificationEpoch(address, size); // [MT-WEAVE]
			const auto fail = [](Weave::IaWhy k) { // (bufferes: el motivo, en [weave-buf] y [weave-set]) // [MT-WEAVE]
				Weave::g_buf_why[static_cast<uint32_t>(Weave::BufWhy::IndicesArgs)].fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
				Weave::Cuenta(Weave::g_ia_why, k); // [MT-WEAVE]
				WeaveMiss(Weave::Miss::Buffers); // [MT-WEAVE]
				return std::pair<Buffer*, uint64_t> {}; // [MT-WEAVE]
			}; // [MT-WEAVE]
			// (int-traslado-worker, indices) Como el fork (table-xpr.inc obtain<Weave::Worker>): unos indices escritos por la // [MT-WEAVE]
			// CPU se toman del bufer vivo tal cual, anotados con ~epoca (ningun rango la tiene) y Made::cpu_indices: el turno // [MT-WEAVE]
			// los sube (upload_indices -> BufferCache::SynchronizeAtTurn) antes del empalme, o corta si siguen sucios. Unos // [MT-WEAVE]
			// argumentos escritos por la CPU, o un rango con epoca 0 sucio, siguen siendo hueco. // [MT-WEAVE]
			const bool clean = TableRangeClean(buffer_cache, address, size); // [MT-WEAVE]
			if (!clean && args) return fail(Weave::IaWhy::ArgsSucios); // [MT-WEAVE]
			if (!clean && epoch == 0) return fail(Weave::IaWhy::SucioEpoca0); // [MT-WEAVE]
			// (bufferes) Como los V#: sello por pagina y, sin el, el indice solo; epoca 0 limpia anotada // [MT-WEAVE]
			// Weave::UnprovenEpoch para que el turno pruebe sus paginas (sube el rango de indices o corta). // [MT-WEAVE]
			BufferCache::MhHit hit; // [MT-WEAVE]
			if (!buffer_cache.LookupBufferMh(address, size, hit) || hit.buffer == nullptr) { // [MT-WEAVE]
				if (!buffer_cache.LookupBufferMhIndice(address, size, hit) || hit.buffer == nullptr) return fail(Weave::IaWhy::SinBufer); // [MT-WEAVE]
				Weave::g_buf_indice_solo.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
			} // [MT-WEAVE]
			if (clean && epoch == 0) Weave::g_buf_sin_epoca.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
			const uint64_t noted = !clean ? ~epoch : epoch == 0 ? Weave::UnprovenEpoch : epoch; // [MT-WEAVE]
			if (clean) held = {address, address + size, noted, registration_before, hit.buffer}; // [MT-WEAVE] (una entrada sucia no se guarda)
			result.touched.push_back({.buffer  = std::bit_cast<uint64_t>(hit.id), // [MT-WEAVE]
			                          .handle  = WeaveHandleBits(static_cast<VkBuffer>(hit.buffer->Handle())), // [MT-WEAVE]
			                          .address = address, // [MT-WEAVE]
			                          .size    = size}); // [MT-WEAVE]
			note_buffer(args, address, address + size, noted); // [MT-WEAVE]
			if (!clean) { // [MT-WEAVE]
				result.made.back().cpu_indices = true; // [MT-WEAVE]
				Weave::g_ia_cpu_tomados.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
				if (const auto at = static_cast<uint32_t>(result.made.size() - 1); // [MT-WEAVE]
				    result.cpu_index_listed && (result.cpu_index_draws.empty() || result.cpu_index_draws.back() != at)) // [MT-WEAVE]
					result.cpu_index_draws.push_back(at); // [MT-WEAVE]
			} // [MT-WEAVE]
			return {hit.buffer, hit.offset}; // [MT-WEAVE]
		}; // [MT-WEAVE]
		std::array<vk::DeviceAddress, 2> blocks {}; // [MT-WEAVE]
		bool                             writes = false; // [MT-WEAVE]
		// H43: la tabla de paginas BDA de cargas globales es del hilo de GPU: hueco. // [MT-WEAVE]
		for (uint32_t st = 0; st < stages; ++st) // [MT-WEAVE]
			if (pair.programs[st]->table_plan.global_memory) return WeaveMiss(Weave::Miss::Memory), TableResult::Native; // [MT-WEAVE]
		const auto registration = buffer_cache.RegistrationEpoch(); // [MT-WEAVE]
		if (!TableBlocksT<Pol>(pair, user_data, blocks, &writes)) return TableResult::Native; // [MT-WEAVE]
		std::array<std::pair<Buffer*, uint64_t>, 64> arguments; // [MT-WEAVE]
		std::array<uint32_t, 64>                     group_sizes; // [MT-WEAVE]
		uint32_t                                     groups = 0; // [MT-WEAVE]
		for (size_t first = 0; first < commands.size();) { // [MT-WEAVE]
			size_t count = 1; // [MT-WEAVE]
			while (first + count < commands.size() && commands[first + count] == commands[first] + count * stride) ++count; // [MT-WEAVE]
			const auto found = obtain(table.args, commands[first], count * stride); // [MT-WEAVE]
			if (found.first == nullptr) return TableResult::Native; // [MT-WEAVE]
			arguments[groups]   = found; // [MT-WEAVE]
			group_sizes[groups] = static_cast<uint32_t>(count); // [MT-WEAVE]
			++groups; // [MT-WEAVE]
			first += count; // [MT-WEAVE]
		} // [MT-WEAVE]
		auto&      emit       = scratch.emit; // [MT-WEAVE]
		const bool indexed    = direct == nullptr || direct->indexed; // [MT-WEAVE]
		const bool same_index = !indexed || (emit.command == buffer.Handle() && emit.generation == buffer.GraphicsGeneration() && // [MT-WEAVE]
		                                     emit.index_base == index_base && emit.index_bytes == index_bytes && // [MT-WEAVE]
		                                     emit.index_type == index_type); // [MT-WEAVE]
		std::pair<Buffer*, uint64_t> indices {}; // [MT-WEAVE]
		if (!same_index) { // [MT-WEAVE]
			indices = obtain(table.indices[(index_base * 0x9e3779b97f4a7c15ull) >> 51u], index_base, index_bytes); // [MT-WEAVE]
			if (indices.first == nullptr) return TableResult::Native; // [MT-WEAVE]
		} // [MT-WEAVE]
		// H44: sin el registro de la draw indirecta de la GPU (gpu_args: rechazada arriba). // [MT-WEAVE]
		if (buffer_cache.RegistrationEpoch() != registration) return TableResult::Native; // [MT-WEAVE]
		if (buffer.IsInvalid()) return TableResult::Native; // [MT-WEAVE]
		const auto vk_buffer    = buffer.Handle(); // [MT-WEAVE]
		const bool same_command = emit.command == vk_buffer && emit.generation == buffer.GraphicsGeneration(); // [MT-WEAVE]
		auto&      texture_cache = m_context.GetTextureCache(); // [MT-WEAVE]
		const auto images_epoch  = texture_cache.ImagesEpoch(); // [MT-WEAVE]
		// H45-H47: nunca `own` (sus sellos son del hilo de GPU); un set que lee y escribe una imagen (una barrera en cada // [MT-WEAVE]
		// draw) es un hueco; en su sitio si su ultima draw en la hebra dejo el mismo estado y set. // [MT-WEAVE]
		// (fork) Solo con KYTY_DRAW_READ_AFTER_WRITE (una barrera en cada draw): sin el, la serie tampoco la transita en // [MT-WEAVE]
		// cada draw (TableDraw no mira read_after_write), y el worker hace lo mismo que ella. // [MT-WEAVE]
		// (68063df35 los dejaba pasar sin KYTY_DRAW_READ_AFTER_WRITE: ~190 000 draws/5 s mas para los workers, destinos // [MT-WEAVE]
		// 341 -> 14 000 y parcelas abiertas 320 -> 8-18. Vuelven a ser hueco, como en 0138278b3; KYTY_WEAVE_RAW_WORKER=1 // [MT-WEAVE]
		// los deja pasar como el fork.) // [MT-WEAVE]
		static const bool raw_worker = [] { const char* e = std::getenv("KYTY_WEAVE_RAW_WORKER"); return e != nullptr && e[0] == '1'; }(); // [MT-WEAVE]
		if (set->read_after_write && (!raw_worker || kyty_local_draw_read_after_write.load(std::memory_order_relaxed) != 0)) // [MT-WEAVE]
			return Weave::Cuenta(Weave::g_set_why, Weave::SetWhy::LeeEscribe), WeaveMiss(Weave::Miss::Set), TableResult::Native; // [MT-WEAVE]
		const bool in_place = same_command && emit.state == &draw_state && table.last_set == set && table.images_epoch == images_epoch; // [MT-WEAVE]
		if (!in_place) { // [MT-WEAVE]
			// H48-H53: adjuntos y set hallados en su sitio (solo leidos) o necesidades del turno; nada emitido ni // [MT-WEAVE]
			// transitado aqui (due_targets/due_transit falsos), ningun sello escrito. // [MT-WEAVE]
			bool contract = false; // [MT-WEAVE]
			if (scratch.contract_on) { // [MT-WEAVE]
				if (!scratch.ContractDraw(draw_state, *set)) return WeaveMiss(Weave::Miss::Targets), TableResult::Native; // [MT-WEAVE]
				contract = scratch.contract_on; // [MT-WEAVE]
			} // [MT-WEAVE]
			if (!contract) scratch.TargetsPlaced(*this, draw_state, *set, images_epoch); // [MT-WEAVE]
			if (!contract) scratch.TransitPlaced(*this, *set, draw_state, images_epoch); // [MT-WEAVE]
		} // [MT-WEAVE]
		// H54: sin BeginRendering (WeavePass). El estado dinamico, en la emision del worker. // [MT-WEAVE]
		if (same_command && emit.state != &draw_state && emit.state != nullptr && // [MT-WEAVE]
		    emit.state->dynamic_hash == draw_state.dynamic_hash && // [MT-WEAVE]
		    std::memcmp(&emit.state->dynamic, &draw_state.dynamic, sizeof(draw_state.dynamic)) == 0) // [MT-WEAVE]
			emit.state = &draw_state; // [MT-WEAVE]
		if (!same_command || emit.state != &draw_state) { // [MT-WEAVE]
			const bool diff = same_command && emit.dynamic_held; // [MT-WEAVE]
			if (!diff) emit.dynamic = draw_state.resolved; // [MT-WEAVE]
			EmitGraphicsDynamicParams(vk_buffer, draw_state.resolved, diff ? &emit.dynamic : nullptr, VULKAN_HPP_DEFAULT_DISPATCHER); // [MT-WEAVE]
			emit.dynamic_held = true; // [MT-WEAVE]
			const auto& state = draw_state.dynamic; // [MT-WEAVE]
			if (state.feedback_enabled) { // [MT-WEAVE]
				if (!diff || !emit.feedback_held || emit.feedback != state.feedback_aspects) // [MT-WEAVE]
					vk_buffer.setAttachmentFeedbackLoopEnableEXT(state.feedback_aspects); // [MT-WEAVE]
				emit.feedback      = state.feedback_aspects; // [MT-WEAVE]
				emit.feedback_held = true; // [MT-WEAVE]
			} else if (!diff) { // [MT-WEAVE]
				emit.feedback_held = false; // [MT-WEAVE]
			} // [MT-WEAVE]
		} // [MT-WEAVE]
		const auto& pipeline = *variant.pipeline; // [MT-WEAVE]
		{ // [MT-WEAVE]
			// H55: el handle leido una vez (LeePipelineMt: coherente con su generacion) y ligado tal cual, anotado; uno // [MT-WEAVE]
			// que se fue (nulo) lo rehace el hilo de GPU: hueco, nunca se graba un bind nulo. // [MT-WEAVE]
			PipelineMt::Lectura<VkPipeline> read {}; // [MT-WEAVE]
			if (!LeePipelineMt(pipeline, read) || read.handle == VK_NULL_HANDLE) // [MT-WEAVE]
				return Weave::Cuenta(Weave::g_var_why, Weave::VarWhy::HandleNulo), WeaveMiss(Weave::Miss::Variant), TableResult::Native; // [MT-WEAVE]
			if (!same_command || emit.pipeline != &pipeline) { // [MT-WEAVE]
				result.made.back().pipeline_handle = WeaveHandleBits(read.handle); // [MT-WEAVE]
				vk_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, vk::Pipeline(read.handle)); // [MT-WEAVE]
			} // [MT-WEAVE]
		} // [MT-WEAVE]
		if (!same_command || emit.pipeline != &pipeline || table.last_set != set) // [MT-WEAVE]
			vk_buffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline.pipeline_layout, 0, 1, &set->set, 0, nullptr); // [MT-WEAVE]
		ShaderRecompiler::IR::PushData push_data; // [MT-WEAVE]
		uint32_t                       push_dwords = 0; // [MT-WEAVE]
		for (uint32_t st = 0; st < stages; ++st) { // [MT-WEAVE]
			const auto& program  = *pair.programs[st]; // [MT-WEAVE]
			const auto& bindings = program.bindings; // [MT-WEAVE]
			if (!bindings.UsesPushData()) continue; // [MT-WEAVE]
			push_dwords = std::max(push_dwords, bindings.push_data_start_dword + bindings.ShaderDataDwords()); // [MT-WEAVE]
			for (size_t i = 0; i < bindings.user_data_registers.size(); ++i) { // [MT-WEAVE]
				const auto index = bindings.user_data_registers[i] - program.user_data_base; // [MT-WEAVE]
				push_data.dwords[bindings.push_data_start_dword + i] = index < user_data[st].size() ? user_data[st][index] : 0; // [MT-WEAVE]
			} // [MT-WEAVE]
			if (program.stage == ShaderType::Pixel) // [MT-WEAVE]
				for (size_t i = 0; i < table.lod_stats.size(); ++i) // [MT-WEAVE]
					push_data.dwords[bindings.push_data_start_dword + bindings.LodStatsDword() + i] = table.lod_stats[i]; // [MT-WEAVE]
			push_data.dwords[bindings.push_data_start_dword + bindings.TableBlockDword()]     = static_cast<uint32_t>(blocks[st]); // [MT-WEAVE]
			push_data.dwords[bindings.push_data_start_dword + bindings.TableBlockDword() + 1] = static_cast<uint32_t>(blocks[st] >> 32u); // [MT-WEAVE]
		} // [MT-WEAVE]
		if (push_dwords != 0) // [MT-WEAVE]
			vk_buffer.pushConstants(pipeline.pipeline_layout, vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, // [MT-WEAVE]
			                        0, push_dwords * sizeof(uint32_t), push_data.dwords.data()); // [MT-WEAVE]
		if (!same_index) vk_buffer.bindIndexBuffer(indices.first->Handle(), indices.second, index_type); // [MT-WEAVE]
		if (direct != nullptr) { // [MT-WEAVE]
			const auto& vertex = *pair.programs[0]; // [MT-WEAVE]
			const auto  word   = [&](int32_t sgpr) { // [MT-WEAVE]
				const auto index = int64_t {sgpr} - vertex.user_data_base; // [MT-WEAVE]
				return index >= 0 && index < static_cast<int64_t>(user_data[0].size()) ? user_data[0][index] : 0u; // [MT-WEAVE]
			}; // [MT-WEAVE]
			const uint32_t index_offset   = buffer.GetUserConfig().GetIndexOffset(); // [MT-WEAVE]
			const uint32_t vertex_offset  = variant.fetch_embedded && index_offset == 0 ? word(vertex.info.vertex_offset_sgpr) // [MT-WEAVE]
			                                                                            : index_offset; // [MT-WEAVE]
			const uint32_t first_instance = variant.fetch_embedded ? word(vertex.info.instance_offset_sgpr) : 0u; // [MT-WEAVE]
			if (indexed) // [MT-WEAVE]
				vk_buffer.drawIndexed(direct->index_count, direct->instance_count, 0, static_cast<int32_t>(vertex_offset), first_instance); // [MT-WEAVE]
			else // [MT-WEAVE]
				vk_buffer.draw(direct->index_count, direct->instance_count, vertex_offset, first_instance); // [MT-WEAVE]
		} // [MT-WEAVE]
		for (uint32_t group = 0; group < groups; ++group) // [MT-WEAVE]
			vk_buffer.drawIndexedIndirect(arguments[group].first->Handle(), arguments[group].second, group_sizes[group], // [MT-WEAVE]
			                              static_cast<uint32_t>(stride)); // [MT-WEAVE]
		// H56: sin draw_state.Use (sello del turno); la emision y lo ultimo dibujado, los del worker. // [MT-WEAVE]
		if (emit.command != vk_buffer || emit.generation != buffer.GraphicsGeneration()) emit.index_base = emit.index_bytes = 0; // [MT-WEAVE]
		emit.command    = vk_buffer; // [MT-WEAVE]
		emit.generation = buffer.GraphicsGeneration(); // [MT-WEAVE]
		emit.state      = &draw_state; // [MT-WEAVE]
		emit.pipeline   = &pipeline; // [MT-WEAVE]
		if (indexed) { // [MT-WEAVE]
			emit.index_base  = index_base; // [MT-WEAVE]
			emit.index_bytes = index_bytes; // [MT-WEAVE]
			emit.index_type  = index_type; // [MT-WEAVE]
		} // [MT-WEAVE]
		table.last_pair    = &pair; // [MT-WEAVE]
		table.last_variant = static_cast<size_t>(&variant - pair.variants.data()); // [MT-WEAVE]
		table.last_state   = &draw_state; // [MT-WEAVE]
		table.last_set     = set; // [MT-WEAVE]
		table.images_epoch = texture_cache.ImagesEpoch(); // [MT-WEAVE]
		// H57: lo que el turno sella, prueba y lista de la draw. // [MT-WEAVE]
		auto& made         = result.made.back(); // [MT-WEAVE]
		made.pair          = &pair; // [MT-WEAVE]
		made.set           = set; // [MT-WEAVE]
		made.state         = &draw_state; // [MT-WEAVE]
		made.vs            = pair.vs; // [MT-WEAVE]
		made.ps            = pair.ps; // [MT-WEAVE]
		made.variant_index = static_cast<uint32_t>(&variant - pair.variants.data()); // [MT-WEAVE]
		made.pipeline      = &pipeline; // [MT-WEAVE]
		made.indexed       = indexed; // [MT-WEAVE]
		made.index_base    = indexed ? index_base : 0; // [MT-WEAVE]
		made.index_bytes   = indexed ? index_bytes : 0; // [MT-WEAVE]
		made.gbuffer       = FrameGen::Enabled() && pair.programs[0] != nullptr && // [MT-WEAVE]
		               FrameGen::IsGbufferVertexShader(pair.programs[0]->shader_hash); // [MT-WEAVE]
		return TableResult::Drawn; // [MT-WEAVE]
	} // [MT-WEAVE]
	// (traslado weave parte 1) El lector del weave pone gpu_args (un VkDrawIndirectCommand que lee la GPU); nuestro camino lee // [MT-WEAVE]
	// indirect_args: el worker toma gpu_args ? gpu_args : indirect_args, o las indirectas saldrian como directas. // [MT-WEAVE]
	[[maybe_unused]] std::conditional_t<Pol::worker, NativeXprDirectDraw, char> weave_direct {}; // [MT-WEAVE]
	if constexpr (Pol::worker) // [MT-WEAVE]
		if (direct != nullptr && direct->gpu_args != 0) weave_direct = *direct, weave_direct.indirect_args = direct->gpu_args, weave_direct.indexed = false, direct = &weave_direct; // [MT-WEAVE]
	if constexpr (Pol::worker) { // [MT-WEAVE] (modos que miden, verifican, capturan o especulan: la draw la hace la serie)
		if (m_weave_grab == nullptr || Role() == 0) return Mt::Aparte::Nota(Mt::Aparte::HGrabacion), TableResult::Native; // [MT-WEAVE]
		if (Spec::Current() != nullptr || LiveCensus::Mdraw::Active() || PortR::Verifying() || TrustedDepth::Mode() != 0 || // [MT-WEAVE]
		    TrustedDepth::StatsOn() || Render1::Mode() == 2 || HwScene::Active() || PathTrace::Requested() || Techo::On() || // [MT-WEAVE]
		    Repite::On() || MedirLotes::On() || PrepMt::g_mode || TejRepro::t_rec || TejRepro::t_note || // [MT-WEAVE]
		    Render5Flags::Capturing() || Render5Flags::Wanted(Render5Flags::Ssr) || Render5Flags::Wanted(Render5Flags::Contact) || // [MT-WEAVE]
		    Render5Flags::Wanted(Render5Flags::RtSun) || Render5Flags::Wanted(Render5Flags::ParticlesDebug) || FrameGen::Capturing()) // [MT-WEAVE]
			return Mt::Aparte::Nota(Mt::Aparte::HModo), TableResult::Native; // [MT-WEAVE]
	} // [MT-WEAVE]
	// (indirect-tabla, KYTY_INDIRECT_TABLA) Un draw de argumentos en la GPU: no con lo que el camino normal hace aparte para ellos
	// (malla: su rejilla sale de las cuentas; las particulas de la generacion de frames, la verificacion de port-r).
	// ti1 (b0f72a96) rechazaba aqui el 100 %: miraba FrameGen::ParticleNativeWanted(), que es global (encendido con
	// KYTY_FG_PARTICLE_MV=1 en el log del usuario). Ahora solo el VS de particulas que captura el normal (ParticleNativeVs,
	// renderDraw.cpp) se queda fuera.
	if (direct != nullptr && direct->indirect_args != 0) {
		const auto* vs = pair.programs[0];
		if (vs == nullptr) return IndirectTabla::t_why = IndirectTabla::RSinPrograma, TableResult::Native;
		if (vs->stage == ShaderType::Mesh) return IndirectTabla::t_why = IndirectTabla::RMalla, TableResult::Native;
		if (PortR::Verifying()) return IndirectTabla::t_why = IndirectTabla::RPortR, TableResult::Native;
		if (FrameGen::ParticleNativeWanted() && FrameGen::ParticleNativeVs(vs->shader_hash))
			return IndirectTabla::t_why = IndirectTabla::RParticula, TableResult::Native;
	}
	auto&       table  = OwnTable();
	auto&       cache  = *m_native_xpr;
	const auto& sh     = buffer.GetShaders();
	const auto  stages = pair.programs[1] != nullptr ? 2u : 1u;
	const std::array<std::span<const uint32_t>, 2> user_data {std::span<const uint32_t> {sh.GetVs().gs_user_sgpr.value},
	                                                          std::span<const uint32_t> {sh.GetPs().ps_user_sgpr.value}};
	// (mdraw C0/C1, KYTY_MDRAW_STATS / KYTY_MDRAW_SKIP; local/live-census.h LiveCensus::Mdraw; off: one relaxed load)
	// Is this call a member of a multi-draw group with the table call before it: the tests known before any
	// preparation (the image set is compared at the end, C0 only). C1: a member is neither prepared nor emitted.
	const bool     mdraw       = LiveCensus::Mdraw::Active() && Role() == 0 && Spec::Current() == nullptr;
	const uint64_t mdraw_start = mdraw ? (LiveCensus::Mdraw::t_entry != 0 ? LiveCensus::Mdraw::t_entry : __rdtsc()) : 0;
	uint64_t       mdraw_emit  = 0;
	uint32_t       mdraw_break = LiveCensus::Mdraw::Breaks; // (Breaks: a member)
	uint32_t       mdraw_ud    = 0;                         // a member's per-draw words of the vertex stage that differ
	uint32_t       mdraw_wide  = UINT32_MAX; // (rachas) a wide member's other user data words that differ (UINT32_MAX: none)
	if (mdraw) {
		LiveCensus::Mdraw::t_entry = 0;
		auto&       last   = LiveCensus::Mdraw::g_last;
		const auto& vertex = *pair.programs[0];
		uint32_t    per_draw = 0; // (the vertex stage's user data words a multi-draw would pass per draw)
		const auto  allow    = [&](int64_t index) {
            if (index >= 0 && index < 32) per_draw |= 1u << static_cast<uint32_t>(index);
		};
		allow(pair.start_instance);
		if (vertex.info.vertex_offset_sgpr >= 0) allow(int64_t {vertex.info.vertex_offset_sgpr} - int64_t {vertex.user_data_base});
		if (vertex.info.instance_offset_sgpr >= 0)
			allow(int64_t {vertex.info.instance_offset_sgpr} - int64_t {vertex.user_data_base});
		const uint64_t command = buffer.IsInvalid() ? uint64_t {0}
		                                            : reinterpret_cast<uint64_t>(static_cast<VkCommandBuffer>(buffer.RawHandle()));
		if (direct != nullptr || commands.empty() || index_base == 0) {
			mdraw_break = LiveCensus::Mdraw::BDirect;
		} else if (!last.valid) {
			mdraw_break = LiveCensus::Mdraw::BFirst;
		} else if (command == 0 || command != last.command || buffer.GraphicsGeneration() != last.generation) {
			mdraw_break = LiveCensus::Mdraw::BCommand;
		} else if (LiveCounters::Value(LiveCounters::RenderPasses) != last.passes || !buffer.RenderingWith(draw_state.rendering) ||
		           buffer.InCopyRun() || buffer.ComputeChainPending()) {
			mdraw_break = LiveCensus::Mdraw::BPass;
		} else if (reinterpret_cast<uint64_t>(&pair) != last.pair) {
			mdraw_break = LiveCensus::Mdraw::BPair;
		} else if (reinterpret_cast<uint64_t>(&variant) != last.variant || reinterpret_cast<uint64_t>(&draw_state) != last.state) {
			mdraw_break = LiveCensus::Mdraw::BState;
		} else if (last.writes) {
			mdraw_break = LiveCensus::Mdraw::BWrites;
		} else if (index_base != last.index_base || index_bytes != last.index_bytes ||
		           static_cast<uint32_t>(index_type) != last.index_type) {
			mdraw_break = LiveCensus::Mdraw::BIndex;
		} else if (HwScene::Active() || Render1::Mode() == 2 || PortR::Verifying()) {
			mdraw_break = LiveCensus::Mdraw::BExcluded; // (paths that capture or batch each draw: never skipped)
		} else {
			std::array<uint32_t, 2> other {};
			for (uint32_t st = 0; st < 2; ++st)
				for (uint32_t i = 0; i < 32; ++i) {
					const uint32_t now = st < stages && i < user_data[st].size() ? user_data[st][i] : 0u;
					if (now == last.ud[st][i]) continue;
					if (st == 0 && ((per_draw >> i) & 1u) != 0) mdraw_ud |= 1u << i;
					else other[st] |= 1u << i;
				}
			if (other[0] != 0 || other[1] != 0) {
				mdraw_break = other[0] != 0 ? LiveCensus::Mdraw::BUdVs : LiveCensus::Mdraw::BUdPs;
				mdraw_wide  = static_cast<uint32_t>(__builtin_popcount(other[0]) + __builtin_popcount(other[1])); // (rachas)
				for (uint32_t st = 0; st < 2; ++st)
					for (uint32_t i = 0; i < 32; ++i)
						if (((other[st] >> i) & 1u) != 0) ++LiveCensus::Mdraw::g_c.ud_break[st][i];
			}
		}
		if (mdraw_break == LiveCensus::Mdraw::Breaks && LiveCensus::Mdraw::SkipNow()) {
			// (C1) Neither prepared nor emitted. What a later table draw reads of this one stays the group's first
			// call's (cache.emit, table.last_*: the same pair, variant, state, pipeline, index buffer and command
			// buffer, which the tests above proved); the comparison base takes this call's user data and arguments.
			auto& c = LiveCensus::Mdraw::g_c;
			++c.skipped;
			c.skipped_draws += commands.size();
			++c.members;
			c.member_draws += commands.size();
			++LiveCensus::Mdraw::g_group_calls;
			++LiveCensus::Mdraw::g_wide_calls; // (rachas)
			for (uint32_t st = 0; st < 2; ++st)
				for (uint32_t i = 0; i < 32; ++i)
					last.ud[st][i] = st < stages && i < user_data[st].size() ? user_data[st][i] : 0u;
			last.last_arg   = commands.back();
			last.args_known = false;
			return TableResult::Drawn;
		}
		last.valid = false; // (valid again only once this call is drawn: a refusal below leaves no group behind)
	}
	// (port-r, KYTY_PORT_R=2; local/port-r.h) A draw of the game's geometry list run by the host (eboot+0xab57d0): its
	// native description (found by the table address its user data carries) is compared with what this draw translates
	// to, after the evaluation (PortR::End below); the clock takes the whole step, every return. Off: one load.
	PortR::DrawClock port_r_clock(PortR::Verifying() && Role() == 0 && Spec::Current() == nullptr &&
	                              PortR::Begin(user_data[0], stages > 1 ? user_data[1] : std::span<const uint32_t> {}));
	// (The index buffer's held entry, a cold line of a 320 KiB table, loads while the tables are evaluated.)
	if (index_base != 0) {
		const auto* held = &table.indices[(index_base * 0x9e3779b97f4a7c15ull) >> 51u];
		__builtin_prefetch(held);
		__builtin_prefetch(reinterpret_cast<const char*>(held + 1) - 1);
	}
	// (trust1) KYTY_DS_TRUSTED_DEPTH / KYTY_RENDER_STATS (local/trusted-depth.h): an XPR depth draw's key (the pair and
	// its programs, the draw state, both stages' user data), its entry in the trusted registry (=1 drawn from it, =2
	// compared with the normal path's result) and its reads, captured while TableEvaluate makes them.
	// (draw1) KYTY_DRAW1: the same registry proven by the runs' words read again (trusted-depth.h), for XPR runs into
	// any target; the measurement (KYTY_RENDER_STATS) stays the depth draws'.
	const int  trust_mode  = TrustedDepth::Mode();
	const bool trust_stats = TrustedDepth::StatsOn();
	const bool trust_bytes = TrustedDepth::ByteProof();
	const bool depth_only  = draw_state.targets.size() == 1 && draw_state.targets[0].requested.IsDepth();
	const bool trust_depth = (trust_mode != 0 || trust_stats) && direct == nullptr && !commands.empty() && Role() == 0 &&
	                         Spec::Current() == nullptr && (depth_only || (trust_mode != 0 && trust_bytes));
	bool                 trust_pair = false, trust_hit = false, trust_sample = false;
	uint64_t             trust_key = 0, trust_mapping = 0, trust_start = 0;
	TrustedDepth::Entry* trust_entry = nullptr;
	// (draw1, KYTY_DRAW1 with KYTY_RENDER_STATS) A render list's direct draw's key, for its repetition (measurement only).
	if (direct != nullptr && trust_bytes && trust_stats && Role() == 0 && Spec::Current() == nullptr) {
		const std::array<uint64_t, 3> head {reinterpret_cast<uint64_t>(&pair), variant.state, reinterpret_cast<uint64_t>(&draw_state)};
		uint64_t key = XXH3_64bits_withSeed(user_data[0].data(), user_data[0].size_bytes(), XXH3_64bits(head.data(), sizeof(head)));
		if (stages > 1) key = XXH3_64bits_withSeed(user_data[1].data(), user_data[1].size_bytes(), key);
		TrustedDepth::NoteKindKey(TrustedDepth::KindList, key);
	}
	if (trust_depth) {
		trust_pair = true;
		for (uint32_t st = 0; st < stages && trust_pair; ++st) {
			const auto& program = *pair.programs[st];
			if (!program.table_plan.indirect.empty()) trust_pair = false;
			for (const auto& resource: program.info.buffers)
				if (resource.written || resource.atomic) trust_pair = false;
		}
		const std::array<uint64_t, 6> head {reinterpret_cast<uint64_t>(&pair), reinterpret_cast<uint64_t>(pair.programs[0]),
		                                    reinterpret_cast<uint64_t>(pair.programs[1]), variant.state,
		                                    reinterpret_cast<uint64_t>(&draw_state),
		                                    user_data[0].size() | uint64_t {stages > 1 ? user_data[1].size() : 0} << 32u};
		trust_key = XXH3_64bits_withSeed(user_data[0].data(), user_data[0].size_bytes(), XXH3_64bits(head.data(), sizeof(head)));
		if (stages > 1) trust_key = XXH3_64bits_withSeed(user_data[1].data(), user_data[1].size_bytes(), trust_key);
		if (trust_stats && depth_only) TrustedDepth::NoteKey(trust_key);
		if (trust_stats && !depth_only) TrustedDepth::NoteKindKey(TrustedDepth::KindXprColor, trust_key); // (draw1)
		trust_sample = trust_stats && depth_only && TrustedDepth::Sample();
		if (trust_mode != 0 && !trust_pair) ++TrustedDepth::g_counts[TrustedDepth::CPairIneligible];
		if (trust_mode != 0 && trust_pair) {
			++TrustedDepth::g_counts[TrustedDepth::CEligible];
			if (!DsTrustFeed::Live() && !trust_bytes) {
				++TrustedDepth::g_counts[TrustedDepth::CNoFeed];
			} else if (auto& unstable = TrustedDepth::Entries()[TrustedDepth::EntryIndex(trust_key)];
			           trust_bytes && unstable.changed >= 2 && unstable.key == trust_key && unstable.forget == TrustedDepth::g_forget) {
				// (draw1) A key whose words keep changing (memory rewritten between its draws): neither proven nor stored
				// again, nothing captured; its draws go the normal way.
				++TrustedDepth::g_counts[TrustedDepth::CUnstable];
			} else {
				// (Before any read: what a later proof compares with.)
				trust_mapping = m_context.GetGpuResources().MappingEpoch();
				trust_start   = m_context.GetTextureCache().StartEpoch();
				trust_entry   = &unstable;
				auto& entry   = *trust_entry;
				bool  valid   = entry.valid && entry.key == trust_key && entry.forget == TrustedDepth::g_forget && entry.pair == &pair &&
				             entry.programs[0] == pair.programs[0] && entry.programs[1] == pair.programs[1] &&
				             entry.state_key == variant.state && entry.draw_state == &draw_state;
				for (uint32_t st = 0; st < stages && valid; ++st)
					valid = entry.user[st].size() == user_data[st].size() &&
					        std::equal(user_data[st].begin(), user_data[st].end(), entry.user[st].begin());
				if (!valid) {
					if (entry.valid) ++TrustedDepth::g_counts[TrustedDepth::CInvalidKey];
					entry.valid = false;
				} else {
					if (trust_bytes) {
						// (draw1) The mappings and image starts first (the runs' pages as mapped as when they were read),
						// then the runs' words, read as TableEvaluate reads them (its reader: a page GPU work wrote is read
						// as it would read it), against the entry's: the slots they filled.
						if (entry.mapping != trust_mapping || entry.start_epoch != trust_start) {
							valid = false;
							++TrustedDepth::g_counts[TrustedDepth::CInvalidReg];
						} else {
							// Each run's pages mapped, as TableEvaluate's locate proves them (the same per-page memo, reset
							// with the mapping epoch as there), before anything is read.
							if (const auto epoch = m_context.GetGpuResources().MappingEpoch(); epoch != table.mapping_epoch) {
								table.mapped.fill(UINT64_MAX);
								table.mapping_epoch = epoch;
							}
							for (const auto& run: entry.runs) {
								if (run.count == 0 || !valid) continue;
								for (auto page = run.address >> 14u; page <= (run.address + uint64_t {run.count} * 4u - 1) >> 14u; ++page) {
									auto& seen = table.mapped[page & 255u];
									if (seen == page) continue;
									if (!Libs::LibKernel::Memory::IsFullyMapped(page << 14u, 16384)) {
										valid = false;
										break;
									}
									seen = page;
								}
								for (auto line = run.address & ~63ull; valid && line < run.address + uint64_t {run.count} * 4u; line += 64)
									__builtin_prefetch(reinterpret_cast<const void*>(line));
							}
							NativeXprReader                    reader(m_context.GetGpuResources());
							thread_local std::vector<uint32_t> now;
							for (const auto& run: entry.runs) {
								if (run.count == 0 || !valid) continue;
								const auto& block = entry.block[run.st & 1u];
								if (run.st > 1 || uint64_t {run.first} + run.count > block.size()) {
									valid = false;
									break;
								}
								now.resize(run.count);
								reader.Read(run.address, run.count, now.data());
								if (std::memcmp(now.data(), block.data() + run.first, uint64_t {run.count} * 4u) != 0) {
									valid = false;
									break;
								}
							}
							if (!valid) {
								++TrustedDepth::g_counts[TrustedDepth::CInvalidBytes];
								++entry.changed;
							}
						}
					} else {
						for (const auto& range: entry.ranges)
							if (DsTrustFeed::Generation(range.address, range.size) != range.generation) {
								valid = false;
								break;
							}
						if (!valid) ++TrustedDepth::g_counts[TrustedDepth::CInvalidGen];
					}
					if (valid) {
						const auto& buffers = m_context.GetBufferCache();
						valid = entry.mapping == trust_mapping && entry.start_epoch == trust_start;
						for (const auto& [address, size]: entry.buffers)
							if (valid && buffers.RegisteredSince(address, size, entry.registration)) valid = false;
						if (!valid) {
							++TrustedDepth::g_counts[TrustedDepth::CInvalidReg];
						} else {
							// (The buffers' own tracking too: a write it saw, announced or not, is uploaded by the normal path.)
							for (size_t b = 0; b < entry.buffers.size() && valid; ++b)
								valid = buffers.CpuModificationEpoch(entry.buffers[b].first, entry.buffers[b].second) ==
								        entry.cpu_epochs[b];
							if (!valid) ++TrustedDepth::g_counts[TrustedDepth::CInvalidCpu];
						}
					}
					if (!valid) entry.valid = false;
				}
				// An entry is used (=1) or compared (=2) once a second sighting found the normal path's result the same
				// with no announcement in between (confirmed): a write announced between the read and the generations'
				// snapshot is caught there.
				if (valid && entry.confirmed) {
					if (trust_mode == 1) {
						trust_hit = true;
						for (uint32_t st = 0; st < stages; ++st) {
							table.blocks[st].assign(entry.block[st].begin(), entry.block[st].end());
							table.indirect[st].clear();
						}
						table.words.assign(entry.words.begin(), entry.words.end());
						table.lod_stats.assign(entry.lod.begin(), entry.lod.end());
						table.gathered = nullptr;
						++TrustedDepth::g_counts[TrustedDepth::CHit];
					} else {
						++TrustedDepth::g_counts[TrustedDepth::CWouldHit];
					}
					if (!depth_only) ++TrustedDepth::g_counts[TrustedDepth::CHitColor];
				}
			}
		}
		if (!trust_hit && (trust_entry != nullptr || trust_sample)) {
			TrustedDepth::t_capture.runs.clear();
			TrustedDepth::t_capture.on = true;
		}
	}
	if constexpr (Pol::worker) TrustedDepth::t_capture.runs.clear(), TrustedDepth::t_capture.on = true; // [MT-WEAVE] (int-weave2-b3: los rangos que la evaluacion lee, para su prueba)
	std::optional<LiveCensus::Scope> phase;
	if (!trust_hit) {
		phase.emplace(LiveCensus::DrawPhase, 0x7ab1e, 1);
		MedirFases::Mark(MedirFases::PEval); // (medir-fases)
		// (medir-lotes, KYTY_MEDIR_LOTES; solo mide) lotes posibles, y en la muestra de medir-fases frio/templado.
		const bool     lotes    = MedirLotes::On() && Role() == 0 && Spec::Current() == nullptr && LiveCensus::g_render;
		const bool     lotes_fr = lotes && MedirFases::Sampled() && !PortR::Verifying() && !SyncStats::ReadProbe() &&
		                      !Techo::On();
		if (lotes) MedirLotes::NoteEval(MedirLotes::KDraw);
		const uint64_t lotes_t0 = lotes_fr ? __rdtsc() : 0;
		// (prep-mt, KYTY_PREP_MT: src/local/prep-mt.h) the worker's evaluation of this draw when still valid.
		const int  prepared           = PrepMt::g_mode && !lotes_fr ? PrepTry(pair, user_data) : -1;
		const bool evaluated          = prepared >= 0 ? prepared != 0 : TableEvaluateT<Pol>(pair, user_data); // [MT-WEAVE]
		TrustedDepth::t_capture.on = false;
		if (lotes_fr && evaluated) LotesTemplado(pair, user_data, stages, MedirLotes::KDraw, lotes_t0);
		if (!evaluated)
			return LiveCounters::Add(LiveCounters::TableDrawNative), Spec::Refuse("table: evaluation"), TableResult::Native;
		TableGatherT<Pol>(pair, user_data); // [MT-WEAVE]
		phase.reset();
	}
	if (port_r_clock.on) {
		PortR::Translated port_r;
		port_r.vs            = pair.vs;
		port_r.ps            = pair.ps;
		port_r.state         = variant.state;
		port_r.draw_state    = &draw_state;
		port_r.words         = std::span<const uint32_t> {table.words.data(), table.words.size()};
		port_r.ud_vs         = user_data[0];
		port_r.ud_ps         = stages > 1 ? user_data[1] : std::span<const uint32_t> {};
		port_r.evaluated     = !trust_hit;
		port_r.direct        = direct != nullptr && direct->indexed && direct->instance_count == 1;
		port_r.index_base    = index_base;
		port_r.index_address = direct != nullptr ? direct->index_address : 0;
		port_r.index_count   = direct != nullptr ? direct->index_count : 0;
		port_r.index_size    = index_type == vk::IndexType::eUint16 ? 2u : 4u;
		PortR::End(port_r);
	}
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1e, 2);
	MedirFases::Mark(MedirFases::PSet); // (medir-fases)
	auto* set = TableSetT<Pol>(buffer, pair, &variant, &draw_state); // [MT-WEAVE]
	if (auto* spec = Spec::Current(); spec != nullptr && set != nullptr)
		spec->NoteSet(reinterpret_cast<uint64_t>(static_cast<VkDescriptorSet>(set->set)));
	if (set == nullptr) return LiveCounters::Add(LiveCounters::TableNoSet), Spec::Refuse("table: no set"), TableResult::Native;

	phase.reset();
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1e, 3);
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	// Emission, as NativeXprEmit's: indices and arguments are read by the GPU; lookups may restart the
	// scheduler, so the command buffer handle is taken after them.
	auto&              buffer_cache = m_context.GetBufferCache();
	constexpr uint64_t stride       = sizeof(vk::DrawIndexedIndirectCommand);
	// A tracker region's epoch, read once in the draw (its buffers mostly share one: the line is another core's).
	std::array<std::pair<uint64_t, uint64_t>, 4> region_epochs;
	region_epochs.fill({UINT64_MAX, 0});
	const auto cpu_epoch = [&](uint64_t address, uint64_t size) {
		const auto region = address / TRACKER_REGION_SIZE;
		if (region != (address + size - 1) / TRACKER_REGION_SIZE) return buffer_cache.CpuModificationEpoch(address, size);
		auto& known = region_epochs[region & 3u];
		if (known.first != region) known = {region, buffer_cache.CpuModificationEpoch(address, size)};
		return known.second;
	};
	// (dw14, solo KYTY_PAR_VERIFICA / tej) VB / IB por los bytes del juego que la GPU leera (TejRepro::Vb / MIb buscan
	// (handle, offset)): copia del anillo en un lado y bufer de la cache en el otro comparan por contenido.
	const auto note_guest = [&](Buffer* b, uint64_t offset, uint64_t address, uint64_t size) {
		if (!(TejRepro::t_rec || TejRepro::t_note) || b == nullptr || size == 0 || size > TejRepro::kContentMax ||
		    buffer_cache.IsRegionGpuModified(address, size))
			return;
		const uint64_t key[2] = {address, size}; // (modo4-verifica 2: por rango del juego, como los bloques)
		TejRepro::ContentNoteGuest(reinterpret_cast<uint64_t>(static_cast<VkBuffer>(b->Handle())),
		                           b->HasDeviceAddress() ? b->BufferDeviceAddress() + offset : 0, offset,
		                           reinterpret_cast<const uint8_t*>(key), sizeof(key));
	};
	const auto obtain = [&](TableXpr::HeldBuffer& held, uint64_t address, uint64_t size,
	                        auto&& prepare) -> std::pair<Buffer*, uint64_t> {
		const auto* spec = Spec::Current(); // (its guest memory writes wait for its commit: ObtainBuffer decides)
		if (held.buffer != nullptr && address >= held.begin && address + size <= held.end &&
		    held.registration == buffer_cache.RegistrationEpoch() && held.cpu_epoch != 0 &&
		    cpu_epoch(held.begin, held.end - held.begin) == held.cpu_epoch &&
		    (spec == nullptr || !spec->JournalIntersects(address, size))) {
			if (auto* noting = Spec::Current()) noting->NoteBufferRange(address, size);
			note_guest(held.buffer, held.buffer->Offset(address), address, size);
			return {held.buffer, held.buffer->Offset(address)};
		}
		if constexpr (Pol::worker) return WeaveObtiene(address, size); // [MT-WEAVE] (sin ObtainBuffer: bufer limpio del indice MH o copia al anillo del worker)
		held = {};
		LiveCensus::Scope miss(LiveCensus::DrawPhase, 0x7ab1e, &held == &table.args ? 10 : 11);
		prepare();
		const auto result = buffer_cache.ObtainBuffer(address, size, false);
		region_epochs.fill({UINT64_MAX, 0}); // (its uploads may have moved them)
		const auto owner  = Spec::Current() != nullptr ? buffer_cache.RegisteredBuffer(address, size)
		                                               : buffer_cache.FindBuffer(address, size);
		if (result.first != nullptr && buffer_cache.GetBufferIfLive(owner) == result.first) {
			// The buffer within the tracker region of the address (one region's epoch proves it) when none of it is
			// CPU-dirty, else the range. (The epoch before the dirty check: a write after it moves the epoch.)
			const auto region = address & ~(TRACKER_REGION_SIZE - 1);
			auto       begin  = std::max(result.first->CpuAddress(), region);
			auto       end    = std::min(result.first->CpuAddress() + result.first->Size(), region + TRACKER_REGION_SIZE);
			if (address + size <= end) {
				const auto epoch = buffer_cache.CpuModificationEpoch(begin, end - begin);
				if (buffer_cache.IsRegionCpuModified(begin, end - begin)) {
					begin = address;
					end   = address + size;
				}
				if (epoch != 0 && !buffer_cache.IsRegionCpuDirty(begin, end - begin))
					held = {begin, end, epoch, buffer_cache.RegistrationEpoch(), result.first};
			}
		}
		if (result.first != nullptr) note_guest(result.first, result.second, address, size);
		return result;
	};
	std::array<vk::DeviceAddress, 2> blocks {};
	bool                             writes = false;
	// (Before the blocks, which it does not depend on (the slots TableEvaluate read): the entries TableGather asked
	// for meanwhile arrive.)
	if constexpr (Pol::worker) // [MT-WEAVE] (PrepareBda sube la tabla de paginas: de la serie)
		if ((pair.programs[0] != nullptr && pair.programs[0]->table_plan.global_memory) || (pair.programs[1] != nullptr && pair.programs[1]->table_plan.global_memory)) // [MT-WEAVE]
			return Mt::Aparte::Nota(Mt::Aparte::HBda), TableResult::Native; // [MT-WEAVE]
	{
		LiveCensus::StatScope stat_bda(0, 12); // (render3, KYTY_RENDER_STATS: the BDA preparation and its uploads)
		MedirFases::Mark(MedirFases::PBda); // (medir-fases)
		TablePrepareBda(pair, user_data);
	}
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	// The blocks take each buffer's device address as it resolves: a later lookup that registers a buffer (a merge
	// replaces an earlier one) leaves an earlier address stale, where the normal path binds after all its lookups
	// (RebindBuffers). Such a draw takes the normal path; the next use finds the buffers registered.
	const auto registration = buffer_cache.RegistrationEpoch();
	bool       blocks_made  = false;
	{
		LiveCensus::StatScope stat_blocks(0, 13); // (render3, KYTY_RENDER_STATS: the blocks)
		MedirFases::Mark(MedirFases::PBlocks); // (medir-fases)
		if (trust_hit) {
			// (trust1, KYTY_DS_TRUSTED_DEPTH=1) The entry's blocks into the ring, as TableBlocks copies its own.
			auto& upload = buffer_cache.GetTableUploadBuffer();
			for (uint32_t st = 0; st < stages; ++st)
				if (pair.programs[st]->table_plan.BlockDwords() != 0)
					blocks[st] = upload.BufferDeviceAddress() +
					             upload.Copy(table.blocks[st].data(), table.blocks[st].size() * sizeof(uint32_t), 16);
			blocks_made = true;
		} else {
			if constexpr (Pol::worker) { if (!(blocks_made = TableBlocksT<Pol>(pair, user_data, blocks, &writes))) Mt::Aparte::Nota(Mt::Aparte::HBloques); } else // [MT-WEAVE]
			blocks_made = TableBlocks(pair, user_data, blocks, &writes);
		}
	}
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	if (!blocks_made)
		return LiveCounters::Add(LiveCounters::TableDrawNative), Spec::Refuse("table: blocks"), TableResult::Native;
	if (Repite::On()) { // (repite-medida, KYTY_REPITE_MEDIDA=1) programas, descriptores y bloques de este draw en la huella
		const bool b0 = pair.programs[0]->table_plan.BlockDwords() != 0;
		const bool b1 = stages > 1 && pair.programs[1]->table_plan.BlockDwords() != 0;
		Repite::TableUse(pair.vs, pair.ps, pair.programs[0]->shader_hash, stages > 1 ? pair.programs[1]->shader_hash : 0,
		                 variant.state, table.words.data(), table.words.size(), table.blocks[0].data(),
		                 b0 ? table.blocks[0].size() : 0, table.blocks[1].data(), b1 ? table.blocks[1].size() : 0);
	}
	// (trust1) The normal path's result of an XPR depth draw the registry follows (or a sampled one): its reads
	// classified (KYTY_RENDER_STATS), compared with a confirmed entry (=2) or one to confirm, and stored.
	if (trust_depth && !trust_hit && (trust_entry != nullptr || trust_sample)) {
		const auto&                                    captured = TrustedDepth::t_capture.runs;
		thread_local std::vector<TrustedDepth::Range>                ranges;
		thread_local std::vector<std::array<uint32_t, 2>> buffer_dwords;
		ranges.clear();
		buffer_dwords.clear();
		bool ring = false; // (a V# read from a copy in the ring, or not held: its device address is this draw's only)
		for (const auto& run: captured) ranges.push_back({run.address, uint64_t {run.count} * 4u, 0});
		const size_t slot_ranges = ranges.size();
		for (uint32_t st = 0; st < stages; ++st) {
			const auto& program = *pair.programs[st];
			const auto& plan    = program.table_plan;
			for (size_t i = 0; i < plan.buffers.size() && i < table.entries[st].size(); ++i) {
				const auto& resource = program.info.buffers[i];
				if (resource.written || resource.atomic) continue;
				const auto& [words4, held] = table.entries[st][i];
				const auto dword           = plan.BufferDword(i);
				buffer_dwords.push_back({st, dword});
				const vk::DeviceAddress device = table.blocks[st][dword] | uint64_t {table.blocks[st][dword + 1]} << 32u;
				if (held == nullptr || held->words != words4 || (held->registration & TableXpr::RingCopyMark) != 0 ||
				    held->device != device) {
					ring = true;
					continue;
				}
				if (held->size != 0) ranges.push_back({held->address, held->size, 0});
			}
		}
		uint32_t     bad        = TrustedDepth::ReadStatic;
		bool         all_static = true;
		TrustedDepth::ShaderReads* reads      = trust_sample ? TrustedDepth::ReadsOf(pair.programs[0]->shader_hash) : nullptr;
		const auto   classify   = [&] {
			for (size_t r = 0; r < ranges.size(); ++r) {
				const uint32_t read = TrustedDepth::Classify(ranges[r].address, ranges[r].size);
				if (reads != nullptr) reads->bytes[r < slot_ranges ? 0 : 1][read] += ranges[r].size;
				if (read != TrustedDepth::ReadStatic && all_static) {
					all_static = false;
					bad        = read;
				}
			}
		};
		bool classified = false;
		if (reads != nullptr) {
			classify();
			classified = true;
			reads->calls += 1;
			if (all_static && !ring) reads->all_static += 1;
		}
		if (trust_entry != nullptr) {
			auto&          entry  = *trust_entry;
			const uint64_t shader = pair.programs[0]->shader_hash;
			const bool     same_key = entry.valid && entry.key == trust_key && entry.forget == TrustedDepth::g_forget;
			// The normal path's result against the entry's: =2 counts and lists what differs in a confirmed entry; an
			// unconfirmed one is confirmed when nothing does.
			bool differs = false;
			if (same_key) {
				const bool report = entry.confirmed && trust_mode == 2;
				const auto note   = [&](uint32_t st, char what, uint32_t index, uint32_t trusted, uint32_t fresh) {
					differs = true;
					if (report) TrustedDepth::NoteMismatch(shader, st, what, index, trusted, fresh);
				};
				if (entry.runs.size() != captured.size()) {
					note(0, 'n', 0, static_cast<uint32_t>(entry.runs.size()), static_cast<uint32_t>(captured.size()));
				} else {
					for (size_t k = 0; k < captured.size(); ++k) {
						const auto& a = entry.runs[k];
						const auto& b = captured[k];
						if (a.st != b.st || a.first != b.first || a.count != b.count || a.address != b.address)
							note(b.st, 'a', static_cast<uint32_t>(k), static_cast<uint32_t>(a.address), static_cast<uint32_t>(b.address));
						for (uint32_t w = b.first; w < b.first + b.count; ++w)
							if (w < entry.block[b.st].size() && w < table.blocks[b.st].size() &&
							    entry.block[b.st][w] != table.blocks[b.st][w])
								note(b.st, 's', w, entry.block[b.st][w], table.blocks[b.st][w]);
					}
				}
				if (entry.buffer_dwords != buffer_dwords) {
					note(0, 'n', 1, static_cast<uint32_t>(entry.buffer_dwords.size()), static_cast<uint32_t>(buffer_dwords.size()));
				} else {
					for (const auto& [st, dword]: buffer_dwords)
						for (uint32_t w = dword; w < dword + 5; ++w)
							if (w < entry.block[st].size() && w < table.blocks[st].size() && entry.block[st][w] != table.blocks[st][w])
								note(st, 'b', w, entry.block[st][w], table.blocks[st][w]);
				}
				if (entry.words.size() != table.words.size()) {
					note(0, 'n', 2, static_cast<uint32_t>(entry.words.size()), static_cast<uint32_t>(table.words.size()));
				} else {
					for (size_t w = 0; w < table.words.size(); ++w)
						if (entry.words[w] != table.words[w]) note(0, 'w', static_cast<uint32_t>(w), entry.words[w], table.words[w]);
				}
				if (entry.lod.size() != table.lod_stats.size()) {
					note(1, 'n', 3, static_cast<uint32_t>(entry.lod.size()), static_cast<uint32_t>(table.lod_stats.size()));
				} else {
					for (size_t w = 0; w < table.lod_stats.size(); ++w)
						if (entry.lod[w] != table.lod_stats[w]) note(1, 'l', static_cast<uint32_t>(w), entry.lod[w], table.lod_stats[w]);
				}
				if (differs && report) ++TrustedDepth::g_counts[TrustedDepth::CMismatchCalls];
				if (!differs && !entry.confirmed) entry.confirmed = true;
			}
			if (same_key && !differs) {
				// (Confirmed, or compared clean: kept as it is, with its own proofs.)
			} else if (!same_key && (entry.key != trust_key || entry.forget != TrustedDepth::g_forget || entry.sightings == 0)) {
				// First sighting of the key here: only noted (most keys are never seen again: nothing to store).
				entry           = {};
				entry.key       = trust_key;
				entry.forget    = TrustedDepth::g_forget;
				entry.sightings = 1;
				++TrustedDepth::g_counts[TrustedDepth::CFirstSight];
			} else {
				if (!classified && !trust_bytes) classify(); // (draw1: the words are the proof, not the memory's class)
				entry.valid     = false;
				entry.confirmed = false;
				entry.key       = trust_key;
				entry.forget    = TrustedDepth::g_forget;
				++entry.sightings;
				if (ring) {
					++TrustedDepth::g_counts[TrustedDepth::CRefuseRing];
				} else if (ranges.size() > TrustedDepth::MaxRanges) {
					++TrustedDepth::g_counts[TrustedDepth::CRefuseRanges];
				} else if (!all_static && !trust_bytes) {
					++TrustedDepth::g_counts[TrustedDepth::CRefuseClass];
					++TrustedDepth::g_refused_class[bad];
				} else if (std::any_of(ranges.begin() + static_cast<std::ptrdiff_t>(slot_ranges), ranges.end(), [&](const auto& range) {
					           return buffer_cache.CpuModificationEpoch(range.address, range.size) == 0 ||
					                  buffer_cache.IsRegionCpuModified(range.address, range.size);
				           })) {
					++TrustedDepth::g_counts[TrustedDepth::CRefuseDirty];
				} else {
					// (Generations now, after the reads: a write announced in between is caught by the confirmation.)
					if (!trust_bytes)
						for (auto& range: ranges) range.generation = DsTrustFeed::Generation(range.address, range.size);
					entry.pair       = &pair;
					entry.programs   = {pair.programs[0], pair.programs[1]};
					entry.state_key  = variant.state;
					entry.draw_state = &draw_state;
					for (uint32_t st = 0; st < 2; ++st) {
						if (st < stages) {
							entry.user[st].assign(user_data[st].begin(), user_data[st].end());
							entry.block[st].assign(table.blocks[st].begin(), table.blocks[st].end());
						} else {
							entry.user[st].clear();
							entry.block[st].clear();
						}
					}
					entry.words.assign(table.words.begin(), table.words.end());
					entry.lod.assign(table.lod_stats.begin(), table.lod_stats.end());
					entry.runs.assign(captured.begin(), captured.end());
					entry.buffer_dwords.assign(buffer_dwords.begin(), buffer_dwords.end());
					entry.ranges.assign(ranges.begin(), ranges.end());
					entry.buffers.clear();
					entry.cpu_epochs.clear();
					for (size_t r = slot_ranges; r < ranges.size(); ++r) {
						entry.buffers.emplace_back(ranges[r].address, ranges[r].size);
						entry.cpu_epochs.push_back(buffer_cache.CpuModificationEpoch(ranges[r].address, ranges[r].size));
					}
					entry.registration = registration; // (before TableBlocks' lookups)
					entry.mapping      = trust_mapping;
					entry.start_epoch  = trust_start;
					entry.valid        = true;
					++TrustedDepth::g_counts[TrustedDepth::CStored];
				}
			}
		}
	}
	// Frame generation's camera (FrameGen::OnDraw: the G-buffer vertex shaders' view-projection, previous one and
	// jitter), from the block's slots: dword s of the vertex stage's block is flattened SRT slot s, as the normal path's
	// flattened_srt. Without it every frame of a session reported "camera default" (the G-buffer draws take this path).
	// (KYTY_HWRT: the camera from any G-buffer draw of the frame, captured or not)
	if (HwScene::Active() && Spec::Current() == nullptr)
		HwScene::NoteCamera(pair.programs[0]->shader_hash,
		                    std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()));
	// (render5: KYTY_DRAW_FLAGS, Render5Flags in native-xpr.inc, for the five questions below and the two after the draw)
	if (Render5Flags::Capturing() && Spec::Current() == nullptr)
		FrameGen::OnDraw(pair.programs[0]->shader_hash,
		                 std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()), 't');
	// (pt1) BB_PATHTRACING: the sun's light matrix from the draws inside a RenderShadowCascade scope
	if (PathTrace::Requested() && Spec::Current() == nullptr)
		PathTrace::OnDraw(pair.programs[0]->shader_hash,
		                  std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()));
	if (Render5Flags::Wanted(Render5Flags::Ssr) && Spec::Current() == nullptr)
		FrameGen::OnSsrDraw(pair.programs[0]->shader_hash,
		                    std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()));
	if (Render5Flags::Wanted(Render5Flags::Contact) && Spec::Current() == nullptr)
		FrameGen::OnShadowDraw(pair.programs[0]->shader_hash,
		                       std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()), false);
	// (KYTY_RT_SUN: a sun cascade's draw, a depth-only draw into a layer of a square layered depth image: its layer and
	// light matrix)
	if (Render5Flags::Wanted(Render5Flags::RtSun) && Spec::Current() == nullptr && draw_state.targets.size() == 1) {
		const auto& t = draw_state.targets[0];
		const auto& r = t.requested;
		if (r.IsDepth() && r.resources.layers >= 4 && r.extent.width == r.extent.height && r.extent.width >= 512)
			FrameGen::OnSunCascadeDraw(pair.programs[0]->shader_hash,
			                           std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()),
			                           t.range.base_layer, r.data.address);
	}
	phase.reset();
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1e, 9);
	MedirFases::Mark(MedirFases::PArgs); // (medir-fases)
	std::array<std::pair<Buffer*, uint64_t>, 64> arguments;
	std::array<uint32_t, 64>                     group_sizes;
	uint32_t                                     groups = 0;
	std::pair<Buffer*, uint64_t> indirect_args {}; // (indirect-tabla)
	if (direct != nullptr && direct->indirect_args != 0) {
		indirect_args = obtain(table.args, direct->indirect_args, sizeof(vk::DrawIndirectCommand), [] {});
		if (indirect_args.first == nullptr) return IndirectTabla::t_why = IndirectTabla::RObtener, TableResult::Native;
	}
	for (size_t first = 0; first < commands.size();) {
		size_t count = 1;
		while (first + count < commands.size() && commands[first + count] == commands[first] + count * stride) ++count;
		const auto [owner, offset] = obtain(table.args, commands[first], count * stride, [] {});
		if (owner == nullptr) return TableResult::Native;
		arguments[groups]   = {owner, offset};
		group_sizes[groups] = static_cast<uint32_t>(count);
		++groups;
		first += count;
	}
	// (render1 F2c) What the draw's shaders read of its own depth target (its set's images: the program's bindings).
	if (Render1::Mode() == 2 && Render1::t_current.native) {
		auto& read = Render1::t_read;
		read       = {};
		read.known = true;
		for (const auto& target: draw_state.targets) {
			if (!target.requested.IsDepth()) continue;
			for (const auto& image: set->images) {
				++read.images;
				if (!(image.id == target.id)) continue;
				read.reads_depth = true;
				read.base_layer  = image.range.base_layer;
				read.layers      = image.range.layer_count;
				read.base_level  = image.range.base_level;
				read.levels      = image.range.level_count;
			}
			break;
		}
	}
	// (render1 F2, KYTY_RENDER1=2: a p0/p1 depth draw into the native batch; before anything is bound or compared with
	// what is bound: a new batch starts by copying the depth and invalidates the graphics state)
	const bool render1 = Render1::Mode() == 2 && Render1::t_current.native &&
	                     Render1Begin(buffer, draw_state,
	                                  direct != nullptr || commands.empty() ? Render1::RDirect
	                                  : writes                              ? Render1::RWrites
	                                  : variant.hwrt_scene && HwScene::Active() ? Render1::RHwrt
	                                                                            : Render1::Reasons);
	auto&      emit       = cache.emit;
	const bool indexed    = direct == nullptr || direct->indexed; // (a draw of vertices binds no indices)
	const bool same_index = !indexed || (emit.command == buffer.Handle() && emit.generation == buffer.GraphicsGeneration() &&
	                                     emit.index_base == index_base && emit.index_bytes == index_bytes &&
	                                     emit.index_type == index_type);
	// (tej-huecos) only the shadow's InvalidateGraphicsState since (tej-gen.h): the same index buffer, not looked up
	// (the lookup refused it in the speculation: "buffer lookup" holes)
	const bool rebind_index = !same_index && Spec::Current() != nullptr && emit.command == buffer.Handle() && emit.index_handle &&
	                          TejGen::OnlyShadowBump(emit.generation, buffer.GraphicsGeneration()) &&
	                          emit.index_base == index_base && emit.index_bytes == index_bytes && emit.index_type == index_type;
	std::pair<Buffer*, uint64_t> indices {};
	if (!same_index && !rebind_index) {
		indices = obtain(table.indices[(index_base * 0x9e3779b97f4a7c15ull) >> 51u], index_base, index_bytes, [&] {
			if (index_bytes <= BufferCache::CACHING_PAGESIZE && buffer_cache.IsRegionCpuModified(index_base, index_bytes) &&
			    !buffer_cache.IsRegionGpuModified(index_base, index_bytes))
				buffer_cache.EnsureBufferContents(index_base, index_bytes);
		});
		if (indices.first == nullptr) return TableResult::Native;
	}
	if (buffer_cache.RegistrationEpoch() != registration)
		return LiveCounters::Add(LiveCounters::TableRegistered), TableResult::Native;
	// (A speculation's lookups and preparation refuse without failing: nothing is recorded for a refused draw.)
	if (const auto* spec = Spec::Current(); spec != nullptr && spec->refused != nullptr) return TableResult::Native;
	phase.reset();
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1e, 4);
	MedirFases::Mark(MedirFases::PEmit); // (medir-fases)
	if (mdraw) mdraw_emit = __rdtsc(); // (mdraw C0: the emission from here)
	if (buffer.IsInvalid()) return Spec::Refuse("table: buffer"), TableResult::Native;
	const auto vk_buffer    = buffer.Handle();
	const bool same_command = emit.command == vk_buffer && emit.generation == buffer.GraphicsGeneration();
	// The targets and the set's images as the last table draw in this command buffer left them (the same state and
	// set), no image's state, registration, metadata or bytes changed since: in place, nothing to check or transit.
	auto&      texture_cache = m_context.GetTextureCache();
	const auto images_epoch  = texture_cache.ImagesEpoch();
	const bool own           = Spec::Current() == nullptr;
	// (f5b) A verified pass's targets (KYTY_NATIVE_PASSES ..:2; one load otherwise).
	if (own && NativeRender::NoteTargetsWanted()) // (pt1: BB_PATHTRACING's GBuffer / ResolveLighting targets too)
		for (const auto& target: draw_state.targets)
			NativeRender::NoteTarget(target.id.index, target.id.generation, target.range.base_level, target.range.base_layer,
			                         target.requested.IsDepth());
	bool in_place            = same_command && emit.state == &draw_state && table.last_set == set &&
	                      table.images_epoch == images_epoch && own;
	if (!in_place && Techo::On()) { // (render-desglose: en-sitio, solo TECHO)
		RenderDesglose::Add(RenderDesglose::NSitioNo);
		RenderDesglose::Add(!same_command                ? RenderDesglose::NSitioCmd
		                    : emit.state != &draw_state  ? RenderDesglose::NSitioState
		                    : table.last_set != set      ? RenderDesglose::NSitioSet
		                    : table.images_epoch != images_epoch ? RenderDesglose::NSitioEpoch
		                                                         : RenderDesglose::NSitioOwn);
		if (!own || draw_state.emitted_epoch != images_epoch) RenderDesglose::Add(RenderDesglose::NSitioTargets);
		if (!own || set->transit_epoch != images_epoch || set->transit_state != &draw_state)
			RenderDesglose::Add(RenderDesglose::NSitioTransit);
	}
	if constexpr (Pol::worker) { // [MT-WEAVE] (adjuntos y transito del set: la serie, en su sitio del orden)
		if (!in_place) m_weave_grab->Acciona(Mt::Aparte::Accion::Transita, 0, reinterpret_cast<uint64_t>(set), &draw_state); // [MT-WEAVE]
		in_place = true; // [MT-WEAVE]
	} // [MT-WEAVE]
	if (!in_place) {
		// The same for the targets apart, as this draw state's last emission left them, and the set's images, as its
		// last transit under this state did (the passes alternate materials: another set or state in between).
		if (!own || draw_state.emitted_epoch != images_epoch) {
			MedirFases::Mark(MedirFases::PXprTargets); // (xpr-medida, KYTY_MEDIR_FASES=1)
			const bool ok = NativeXprEmitTargets(draw_state, vk_buffer);
			MedirFases::Mark(MedirFases::PEmit);
			if (!ok) return LiveCounters::Add(LiveCounters::TableDrawNative), Spec::Refuse("table: targets"), TableResult::Native;
		}
		// The set's images in their layouts (a DCC image's pending fast clear applied first).
		if (!own || set->transit_epoch != images_epoch || set->transit_state != &draw_state) {
			MedirFases::Mark(MedirFases::PXprTransit); // (xpr-medida, KYTY_MEDIR_FASES=1)
			const bool ok = TableTransit(*set, vk_buffer, &draw_state);
			MedirFases::Mark(MedirFases::PEmit);
			if (!ok) return LiveCounters::Add(LiveCounters::TableDrawNative), Spec::Refuse("table: transit"), TableResult::Native;
		}
		// (Neither moves what the other placed: a target is no image the set holds as a texture.)
		if (own) {
			draw_state.emitted_epoch = set->transit_epoch = texture_cache.ImagesEpoch();
			set->transit_state       = &draw_state;
		}
	}
	const bool rd_on = Techo::On(); // (render-desglose, solo TECHO)
	MedirFases::Mark(MedirFases::PBegin); // (medir-fases)
	if (rd_on) RenderDesglose::Add(RenderDesglose::NDraws), RenderDesglose::Add(RenderDesglose::NBegin);
	if constexpr (Pol::worker) m_weave_grab->Acciona(Mt::Aparte::Accion::Comienza, 0, 0, &draw_state); else // [MT-WEAVE]
	{
		RenderDesglose::Clock rd_clock(RenderDesglose::YBegin, rd_on);
		m_context.GetCommandScheduler().BeginRendering(draw_state.rendering);
	}
	if (same_command && emit.state != &draw_state && emit.state != nullptr &&
	    emit.state->dynamic_hash == draw_state.dynamic_hash &&
	    std::memcmp(&emit.state->dynamic, &draw_state.dynamic, sizeof(draw_state.dynamic)) == 0)
		emit.state = &draw_state;
	if constexpr (Pol::worker) { // [MT-WEAVE] (con el same_command del worker: la serie graba lo mismo que el habria grabado)
		if (!same_command || emit.state != &draw_state) { // [MT-WEAVE]
			m_weave_grab->Acciona(Mt::Aparte::Accion::Dinamico, same_command ? 1 : 0, 0, &draw_state); // [MT-WEAVE]
			// (lo que NativeXprEmitDynamic deja en SU cache, sin grabar: lo grabado lo hara la serie con este mismo same_command) // [MT-WEAVE]
			const bool diff = same_command && emit.dynamic_held; // [MT-WEAVE]
			emit.dynamic = draw_state.resolved, emit.dynamic_held = true; // [MT-WEAVE]
			if (draw_state.dynamic.feedback_enabled) emit.feedback = draw_state.dynamic.feedback_aspects, emit.feedback_held = true; // [MT-WEAVE]
			else if (!diff) emit.feedback_held = false; // [MT-WEAVE]
		} // [MT-WEAVE]
	} else // [MT-WEAVE]
	if (!same_command || emit.state != &draw_state) {
		if (rd_on) RenderDesglose::Add(RenderDesglose::NDynamic);
		RenderDesglose::Clock rd_clock(RenderDesglose::YDynamic, rd_on);
		NativeXprEmitDynamic(cache, vk_buffer, draw_state, same_command);
	}
	// KYTY_HWRT (local/hwrt-scene.h): a G-buffer state's draws take its capturing pipeline (same layout), on this
	// render thread only; the first record of each draw call goes in push constant dword HwScene::CursorDword.
	bool hwrt_capture = false;
	// (pt1) BB_PATHTRACING: only inside the game's capture scopes (GBuffer, VirtualGeo: the frame map); CaptureHere is
	// true when it is off.
	if (variant.hwrt_scene && HwScene::Active() && PathTrace::CaptureHere()) {
		const uint32_t draws = direct != nullptr ? 1u : static_cast<uint32_t>(commands.size());
		if (Role() != 0 || Spec::Current() != nullptr) {
			HwScene::NoteSkip(HwScene::Skip::Speculation, draws);
		} else {
			if (variant.hwrt_pipeline == nullptr && variant.hwrt_make) variant.hwrt_pipeline = (*variant.hwrt_make)(buffer);
			if (variant.hwrt_pipeline == nullptr || variant.hwrt_pipeline->pipeline_layout != variant.pipeline->pipeline_layout)
				HwScene::NoteSkip(HwScene::Skip::NoVariant, draws);
			else
				hwrt_capture = true;
		}
	}
	if (hwrt_capture) HwScene::NoteCamera(pair.programs[0]->shader_hash,
	                                      std::span<const uint32_t>(table.blocks[0].data(), pair.programs[0]->table_plan.slots.size()));
	if (hwrt_capture) {
		// (A program's push data reaching the cursor's dword: drawn uncaptured.)
		uint32_t reach = 0;
		for (uint32_t st = 0; st < stages; ++st) {
			const auto& bindings = pair.programs[st]->bindings;
			if (bindings.UsesPushData()) reach = std::max(reach, bindings.push_data_start_dword + bindings.ShaderDataDwords());
		}
		if (reach > HwScene::CursorDword) {
			HwScene::NoteSkip(HwScene::Skip::PushData, direct != nullptr ? 1u : static_cast<uint32_t>(commands.size()));
			hwrt_capture = false;
		}
	}
	// The call's meshes noted before the pipeline is chosen: a call none of whose draws is captured this frame (a cached
	// mesh: most of them) takes the game's own pipeline (10-26: the capture variant on every G-buffer draw, reading its
	// record per vertex, was most of a 6 fps frame).
	uint32_t                 hwrt_direct_cursor = 0;
	std::array<uint32_t, 64> hwrt_cursors {};
	if (hwrt_capture) {
		const uint64_t hwrt_index_size = index_type == vk::IndexType::eUint32 ? 4u : 2u;
		const auto     hwrt_note       = [&](uint32_t record, uint32_t index_count, uint32_t instance_count, uint32_t first_index,
                                    int32_t vertex_offset) -> bool {
			HwScene::Draw d;
			d.vs             = pair.programs[0]->shader_hash;
			d.ps             = variant.hwrt_ps;
			if (HwScene::MaterialActive()) {
				d.ps_module = variant.hwrt_ps_module;
				d.ps_images = &set->hwrt_ps_images;
				d.cache     = &texture_cache;
			} else if (PathTrace::Requested()) {
				d.ps_module = variant.hwrt_ps_module; // (pt1: whether it discards - alpha-tested meshes stay out of the rays)
			}
			d.index_size     = static_cast<uint32_t>(hwrt_index_size);
			d.index_count    = index_count;
			d.instance_count = instance_count;
			d.vertex_offset  = vertex_offset;
			const uint64_t begin = index_base + uint64_t {first_index} * hwrt_index_size;
			if (indexed && buffer_cache.IsRegionGpuModified(begin, uint64_t {index_count} * hwrt_index_size)) {
				HwScene::NoteSkip(HwScene::Skip::GpuWritten);
				HwScene::NoteGpuWrittenKind(false); // (pt1e: the indices)
				return false;
			}
			d.index_address = indexed && index_base != 0 && begin + uint64_t {index_count} * hwrt_index_size <= index_base + index_bytes
			                      ? begin
			                      : 0;
			return HwScene::Note(record, d);
		};
		bool any = false;
		if (direct != nullptr) {
			hwrt_direct_cursor = HwScene::Reserve(1);
			const auto& vertex = *pair.programs[0];
			const auto  word   = [&](int32_t sgpr) {
                const auto index = int64_t {sgpr} - vertex.user_data_base;
                return index >= 0 && index < static_cast<int64_t>(user_data[0].size()) ? user_data[0][index] : 0u;
			};
			const uint32_t index_offset  = buffer.GetUserConfig().GetIndexOffset();
			const uint32_t vertex_offset = variant.fetch_embedded && index_offset == 0 ? word(vertex.info.vertex_offset_sgpr) : index_offset;
			if (indexed) any |= hwrt_note(hwrt_direct_cursor, direct->index_count, direct->instance_count, 0, static_cast<int32_t>(vertex_offset));
			else HwScene::NoteSkip(HwScene::Skip::Topology);
		}
		for (uint32_t group = 0, first_command = 0; group < groups; first_command += group_sizes[group], ++group) {
			// Each indirect draw's arguments as the game's CPU wrote them (guest memory): the mesh's counts and offsets.
			hwrt_cursors[group] = HwScene::Reserve(group_sizes[group]);
			for (uint32_t i = 0; i < group_sizes[group]; ++i) {
				if (buffer_cache.IsRegionGpuModified(commands[first_command + i], stride)) {
					HwScene::NoteSkip(HwScene::Skip::GpuWritten);
					HwScene::NoteGpuWrittenKind(true); // (pt1e: the indirect arguments)
					continue;
				}
				const auto* args = reinterpret_cast<const vk::DrawIndexedIndirectCommand*>(commands[first_command + i]);
				any |= hwrt_note(hwrt_cursors[group] + i, args->indexCount, args->instanceCount, args->firstIndex, args->vertexOffset);
			}
		}
		hwrt_capture = any;
	}
	const auto& pipeline = hwrt_capture ? *variant.hwrt_pipeline : *variant.pipeline;
	const PipelineCache::Pipeline* bound_pipeline = &pipeline;
	std::optional<RenderDesglose::Clock> rd_binds;
	rd_binds.emplace(RenderDesglose::YBinds, rd_on);
	MedirFases::Mark(MedirFases::PBinds); // (medir-fases)
	if (rd_on && (!same_command || emit.pipeline != &pipeline)) RenderDesglose::Add(RenderDesglose::NPipe);
	if (rd_on && (!same_command || emit.pipeline != &pipeline || table.last_set != set)) RenderDesglose::Add(RenderDesglose::NSet);
	if (!same_command || emit.pipeline != &pipeline)
		if constexpr (Pol::worker) m_weave_grab->bindPipeline(vk::PipelineBindPoint::eGraphics, BindPipelineHandle(pipeline)); else // [MT-WEAVE]
		vk_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, BindPipelineHandle(pipeline));
	if (!same_command || emit.pipeline != &pipeline || table.last_set != set)
		if constexpr (Pol::worker) m_weave_grab->bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline.pipeline_layout, 0, 1, &set->set, 0, nullptr); else // [MT-WEAVE]
		vk_buffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline.pipeline_layout, 0, 1, &set->set, 0,
		                             nullptr);
	// Each stage's user data and the pixel stage's LOD statistics words, where its push data starts.
	ShaderRecompiler::IR::PushData push_data;
	uint32_t                       push_dwords = 0; // the stages' shader data end there: nothing after it is pushed
	for (uint32_t st = 0; st < stages; ++st) {
		const auto& program  = *pair.programs[st];
		const auto& bindings = program.bindings;
		if (!bindings.UsesPushData()) continue;
		push_dwords = std::max(push_dwords, bindings.push_data_start_dword + bindings.ShaderDataDwords());
		for (size_t i = 0; i < bindings.user_data_registers.size(); ++i) {
			const auto index = bindings.user_data_registers[i] - program.user_data_base;
			push_data.dwords[bindings.push_data_start_dword + i] = index < user_data[st].size() ? user_data[st][index] : 0;
		}
		if (program.stage == ShaderType::Pixel)
			for (size_t i = 0; i < table.lod_stats.size(); ++i)
				push_data.dwords[bindings.push_data_start_dword + bindings.LodStatsDword() + i] = table.lod_stats[i];
		push_data.dwords[bindings.push_data_start_dword + bindings.TableBlockDword()]     = static_cast<uint32_t>(blocks[st]);
		push_data.dwords[bindings.push_data_start_dword + bindings.TableBlockDword() + 1] = static_cast<uint32_t>(blocks[st] >> 32u);
	}
	if (push_dwords != 0) {
		if (rd_on)
			RenderDesglose::NotePush(reinterpret_cast<uint64_t>(static_cast<VkCommandBuffer>(vk_buffer)),
			                         reinterpret_cast<uint64_t>(static_cast<VkPipelineLayout>(pipeline.pipeline_layout)),
			                         push_data.dwords.data(), push_dwords * sizeof(uint32_t));
		if constexpr (Pol::worker) m_weave_grab->pushConstants(pipeline.pipeline_layout, vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0, push_dwords * sizeof(uint32_t), push_data.dwords.data()); else // [MT-WEAVE]
		vk_buffer.pushConstants(pipeline.pipeline_layout,
		                        vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0,
		                        push_dwords * sizeof(uint32_t), push_data.dwords.data());
	}
	if (rd_on && (rebind_index || !same_index)) RenderDesglose::Add(RenderDesglose::NIndex);
	if (rebind_index) {
		if constexpr (Pol::worker) m_weave_grab->bindIndexBuffer(emit.index_handle, emit.index_offset, index_type); else // [MT-WEAVE]
		vk_buffer.bindIndexBuffer(emit.index_handle, emit.index_offset, index_type);
	} else if (!same_index) {
		if constexpr (Pol::worker) m_weave_grab->bindIndexBuffer(indices.first->Handle(), indices.second, index_type); else // [MT-WEAVE]
		vk_buffer.bindIndexBuffer(indices.first->Handle(), indices.second, index_type);
		emit.index_handle = indices.first->Handle(), emit.index_offset = indices.second;
	}
	const auto push_cursor = [&](uint32_t cursor) {
		vk_buffer.pushConstants(pipeline.pipeline_layout, vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
		                        HwScene::CursorDword * sizeof(uint32_t), sizeof(uint32_t), &cursor);
	};
	rd_binds.reset();
	RenderDesglose::Clock rd_draw(RenderDesglose::YDraw, rd_on);
	MedirFases::Mark(MedirFases::PDraw); // (medir-fases)
	if (rd_on) RenderDesglose::Add(RenderDesglose::NDrawCalls, (direct != nullptr ? 1u : 0u) + groups);
	if (hwrt_capture && direct != nullptr) push_cursor(hwrt_direct_cursor);
	if (direct != nullptr) {
		// This draw's offsets, as the normal path's ResolveVertexOffset/ResolveInstanceOffset give them: the index
		// offset register, else (a vertex program that fetches) the user data its fetch adds.
		const auto& vertex = *pair.programs[0];
		const auto  word   = [&](int32_t sgpr) {
			const auto index = int64_t {sgpr} - vertex.user_data_base;
			return index >= 0 && index < static_cast<int64_t>(user_data[0].size()) ? user_data[0][index] : 0u;
		};
		const uint32_t index_offset   = buffer.GetUserConfig().GetIndexOffset();
		const uint32_t vertex_offset  = variant.fetch_embedded && index_offset == 0 ? word(vertex.info.vertex_offset_sgpr)
		                                                                            : index_offset;
		const uint32_t first_instance = variant.fetch_embedded ? word(vertex.info.instance_offset_sgpr) : 0u;
		if (indexed)
			if constexpr (Pol::worker) m_weave_grab->drawIndexed(direct->index_count, direct->instance_count, 0, static_cast<int32_t>(vertex_offset), first_instance); else // [MT-WEAVE]
			vk_buffer.drawIndexed(direct->index_count, direct->instance_count, 0, static_cast<int32_t>(vertex_offset),
			                      first_instance);
		else if (direct->indirect_args != 0) // (indirect-tabla: cuentas, primer vertice y primera instancia de la GPU)
			if constexpr (Pol::worker) m_weave_grab->drawIndirect(indirect_args.first->Handle(), indirect_args.second, 1, static_cast<uint32_t>(sizeof(vk::DrawIndirectCommand))); else // [MT-WEAVE]
			vk_buffer.drawIndirect(indirect_args.first->Handle(), indirect_args.second, 1,
			                       static_cast<uint32_t>(sizeof(vk::DrawIndirectCommand)));
		else
			if constexpr (Pol::worker) m_weave_grab->draw(direct->index_count, direct->instance_count, vertex_offset, first_instance); else // [MT-WEAVE]
			vk_buffer.draw(direct->index_count, direct->instance_count, vertex_offset, first_instance);
	}
	for (uint32_t group = 0, first_command = 0; group < groups; first_command += group_sizes[group], ++group) {
		if (hwrt_capture) push_cursor(hwrt_cursors[group]);
		if constexpr (Pol::worker) m_weave_grab->drawIndexedIndirect(arguments[group].first->Handle(), arguments[group].second, group_sizes[group], static_cast<uint32_t>(stride)); else // [MT-WEAVE]
		vk_buffer.drawIndexedIndirect(arguments[group].first->Handle(), arguments[group].second, group_sizes[group],
		                              static_cast<uint32_t>(stride));
	}
	MedirFases::Mark(MedirFases::PAfter); // (medir-fases)
	if (render1 && !hwrt_capture)
		Render1Add(buffer, draw_state, pipeline, set->set, {}, vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
		           {push_data.dwords.data(), push_dwords}, !same_index, !same_index ? indices.first->Handle() : vk::Buffer {},
		           !same_index ? indices.second : 0, index_base, index_bytes, index_type, {arguments.data(), groups},
		           {group_sizes.data(), groups}, commands);
	if (Render5Flags::Wanted(Render5Flags::ParticlesDebug) && !draw_state.targets.empty()) // (rtparticles census: this path's draws by target)
		FrameGen::NoteOtherPathDraw(draw_state.targets[0].requested.data.address, 0, false, 1);
	if (Render5Flags::Capturing()) FrameGen::AfterDraw(buffer); // (frame generation's HUD-less image)
	// As the normal path's: shaders that write buffers end the rendering, and a barrier orders their writes.
	if constexpr (Pol::worker) { if (writes) return Mt::Aparte::Nota(Mt::Aparte::HEscribe), TableResult::Native; } else // [MT-WEAVE] (sus marcas de escritura de la GPU son de la serie)
	if (writes) {
		const CensoNativo::SBarrera censo_barrera; // (censo-nativo: barreras en las cascadas de sombra)
		m_context.GetCommandScheduler().EndRendering();
		ShaderWriteBarrier(vk_buffer, vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader);
	}
	emit.command     = vk_buffer;
	emit.generation  = buffer.GraphicsGeneration();
	emit.state       = &draw_state;
	emit.pipeline    = bound_pipeline;
	draw_state.Use(m_context.FrameNumber());
	if (indexed) {
		emit.index_base  = index_base;
		emit.index_bytes = index_bytes;
		emit.index_type  = index_type;
	}
	table.last_pair    = &pair;
	table.last_variant = static_cast<size_t>(&variant - pair.variants.data());
	table.last_state   = &draw_state;
	table.last_set     = set;
	table.images_epoch = texture_cache.ImagesEpoch();
	LiveCounters::Add(LiveCounters::TableDraws, std::max<size_t>(commands.size(), 1));
	// (thread1, KYTY_RENDER_STATS: the draws by what they draw into, LiveCensus::g_draw_targets; nothing otherwise.)
	if (LiveCensus::g_render && LiveCensus::RenderStatsOn()) {
		uint32_t drawn_into = LiveCensus::DrawColor;
		if (draw_state.targets.size() == 1 && draw_state.targets[0].requested.IsDepth())
			drawn_into = draw_state.targets[0].requested.resources.layers >= 4 ? LiveCensus::DrawDepthLayered
			                                                                  : LiveCensus::DrawDepthOnly;
		LiveCensus::g_draw_targets[drawn_into][0] += 1;
		LiveCensus::g_draw_targets[drawn_into][1] += std::max<size_t>(commands.size(), 1);
		// (trust1: the call's class, TrustedDepth::ClassClock, and the calls by depth image.)
		TrustedDepth::t_target = drawn_into == LiveCensus::DrawColor ? 2u : 1u;
		if (drawn_into != LiveCensus::DrawColor)
			TrustedDepth::NoteDepthImage(draw_state.targets[0].requested.data.address,
			                             draw_state.targets[0].requested.resources.layers,
			                             std::max<size_t>(commands.size(), 1), direct == nullptr);
	}
	// (mdraw C0) This call measured and compared with the last (its image set, its arguments, its blocks), the group
	// it opens or joins, and the comparison base for the next one. (The end's clock first: the bookkeeping is not
	// counted.)
	if (mdraw) {
		const uint64_t mdraw_end = __rdtsc();
		auto&          c         = LiveCensus::Mdraw::g_c;
		auto&          last      = LiveCensus::Mdraw::g_last;
		const uint64_t draws     = std::max<size_t>(commands.size(), 1);
		const uint64_t emit_at   = mdraw_emit != 0 ? mdraw_emit : mdraw_end;
		// (C1 on: no arguments read nor blocks copied, so that the OFF window's members cost what the ON window's do.)
		const bool     detail    = LiveCensus::Mdraw::SkipMode() == 0;
		if (mdraw_break == LiveCensus::Mdraw::Breaks && reinterpret_cast<uint64_t>(set) != last.set)
			mdraw_break = LiveCensus::Mdraw::BSet, mdraw_wide = 0; // (rachas: the same user data, another image set)
		++c.calls;
		c.draws += draws;
		c.all_cycles += mdraw_end - mdraw_start;
		c.all_emit += mdraw_end - emit_at;
		const auto read_args = [&](uint64_t address, std::array<uint32_t, 5>& out) {
			if (buffer_cache.IsRegionGpuModified(address, stride)) return false;
			std::memcpy(out.data(), reinterpret_cast<const void*>(address), sizeof(out));
			return true;
		};
		if (mdraw_break == LiveCensus::Mdraw::Breaks) {
			++LiveCensus::Mdraw::g_group_calls;
			++c.members;
			c.member_draws += draws;
			c.member_cycles += mdraw_end - mdraw_start;
			c.member_emit += mdraw_end - emit_at;
			c.member_prep += emit_at - mdraw_start;
			for (uint32_t i = 0; i < 32; ++i)
				if (((mdraw_ud >> i) & 1u) != 0) ++c.ud_member[0][i];
			++c.fields[commands[0] == last.last_arg + stride ? LiveCensus::Mdraw::FArgsContig : LiveCensus::Mdraw::FArgsJump];
			std::array<uint32_t, 5> now {};
			if (!detail) {
				// (not compared)
			} else if (!last.args_known || !read_args(commands[0], now)) {
				++c.fields[LiveCensus::Mdraw::FArgsGpu];
			} else {
				for (uint32_t i = 0; i < 5; ++i)
					if (now[i] != last.args[i]) ++c.fields[LiveCensus::Mdraw::FIndexCount + i];
			}
			bool blocks_differ = false;
			for (uint32_t st = 0; st < stages && detail; ++st)
				if (table.blocks[st] != last.blocks[st]) blocks_differ = true;
			if (blocks_differ) ++c.fields[LiveCensus::Mdraw::FBlocks];
			++LiveCensus::Mdraw::g_wide_calls; // (rachas: a strict member is in the wide run too)
		} else {
			++c.breaks[mdraw_break];
			LiveCensus::Mdraw::Close();
			LiveCensus::Mdraw::g_group_calls = 1;
			if (mdraw_wide != UINT32_MAX) {
				// (rachas) A wide member: what one translation of the program and state with the per-draw data in a
				// buffer would take; its cost, its words, whether its blocks came out as the call before's anyway.
				++LiveCensus::Mdraw::g_wide_calls;
				++c.wide;
				c.wide_draws += draws;
				c.wide_cycles += mdraw_end - mdraw_start;
				c.wide_emit += mdraw_end - emit_at;
				++c.wide_words[mdraw_wide == 0 ? 0 : mdraw_wide == 1 ? 1 : mdraw_wide == 2 ? 2 : mdraw_wide <= 4 ? 3 : 4];
				bool same = detail;
				for (uint32_t st = 0; st < stages && same; ++st)
					if (table.blocks[st] != last.blocks[st]) same = false;
				if (same) ++c.wide_blocks_same;
			} else {
				LiveCensus::Mdraw::CloseWide();
				LiveCensus::Mdraw::g_wide_calls = 1;
			}
		}
		last.valid      = direct == nullptr && !commands.empty() && index_base != 0;
		last.writes     = writes;
		last.pair       = reinterpret_cast<uint64_t>(&pair);
		last.variant    = reinterpret_cast<uint64_t>(&variant);
		last.state      = reinterpret_cast<uint64_t>(&draw_state);
		last.set        = reinterpret_cast<uint64_t>(set);
		last.command    = reinterpret_cast<uint64_t>(static_cast<VkCommandBuffer>(vk_buffer));
		last.generation = buffer.GraphicsGeneration();
		last.passes     = LiveCounters::Value(LiveCounters::RenderPasses);
		last.index_base = index_base;
		last.index_bytes = index_bytes;
		last.index_type = static_cast<uint32_t>(index_type);
		for (uint32_t st = 0; st < 2; ++st)
			for (uint32_t i = 0; i < 32; ++i) last.ud[st][i] = st < stages && i < user_data[st].size() ? user_data[st][i] : 0u;
		last.last_arg   = commands.empty() ? 0 : commands.back();
		last.args_known = detail && !commands.empty() && read_args(commands.back(), last.args);
		for (uint32_t st = 0; st < 2 && detail; ++st) {
			if (st < stages) last.blocks[st].assign(table.blocks[st].begin(), table.blocks[st].end());
			else last.blocks[st].clear();
		}
	}
	return TableResult::Drawn;
}

// The pair's runs (TablePair::Run): the slots its stages evaluate, in reads of consecutive slots, by level.
void RenderExecutor::TableRuns(TablePair& pair) {
	using Kind  = ShaderRecompiler::IR::TablePlan::Operand::Kind;
	auto& table = *m_table_xpr;
	std::array<TableFlatStage, 2> flat_forms; // (packed into the pair: TablePack)
	for (uint32_t st = 0; st < 2; ++st) {
		if (pair.programs[st] == nullptr) continue;
		const auto&           plan = pair.programs[st]->table_plan;
		std::vector<uint32_t> levels(plan.slots.size(), 0);
		const auto            same = [](const ShaderRecompiler::IR::TablePlan::Operand& a,
		                     const ShaderRecompiler::IR::TablePlan::Operand& b) {
			return a.kind == b.kind && a.value == b.value;
		};
		pair.runs[st].clear();
		for (uint32_t first = 0; first < plan.slots.size();) {
			if (plan.cpu[first] == 0) {
				++first;
				continue;
			}
			const auto& slot  = plan.slots[first];
			uint32_t    count = 1;
			while (first + count < plan.slots.size() && plan.cpu[first + count] != 0 &&
			       same(plan.slots[first + count].low, slot.low) && same(plan.slots[first + count].high, slot.high) &&
			       same(plan.slots[first + count].offset, slot.offset) &&
			       plan.slots[first + count].bounded == slot.bounded && same(plan.slots[first + count].records, slot.records) &&
			       plan.slots[first + count].immediate == slot.immediate + static_cast<int32_t>(4 * count))
				++count;
			uint32_t level = 0;
			for (const auto* operand: {&slot.low, &slot.high, &slot.offset, &slot.records})
				if (operand->kind == Kind::Slot) level = std::max(level, levels[operand->value] + 1);
			std::fill_n(levels.begin() + first, count, level);
			pair.runs[st].push_back({slot, first, count, level});
			first += count;
		}
		std::ranges::stable_sort(pair.runs[st], {}, &TablePair::Run::level);
		table.addresses.resize(std::max(table.addresses.size(), pair.runs[st].size()));
		// The flat form: a user data register by its index (TableEvaluate takes it where the stage's user data hold it,
		// value() reads one beyond them as 0: one of 64 and up is the constant 0), a slot by its index, an immediate
		// from the constants (the first is 0).
		const auto& program = *pair.programs[st];
		auto&       flat    = flat_forms[st];
		flat.constants.push_back(0);
		const auto flat_of = [&](const ShaderRecompiler::IR::TablePlan::Operand& operand) -> TableFlatStage::Operand {
			if (operand.kind == Kind::Slot) return {operand.value, 1};
			if (TableCodeOperand(operand)) {
				flat.constants.push_back(TableCodeWord(operand, st == 0 ? pair.vs : pair.ps));
				return {static_cast<uint32_t>(flat.constants.size() - 1), 2};
			}
			if (operand.kind == Kind::UserData) {
				const auto index = operand.value - program.user_data_base;
				if (index >= 64) return {0, 2};
				flat.user_words = std::max(flat.user_words, index + 1);
				return {index, 0};
			}
			flat.constants.push_back(operand.value);
			return {static_cast<uint32_t>(flat.constants.size() - 1), 2};
		};
		const auto& runs = pair.runs[st];
		for (size_t i = 0; i < runs.size(); ++i) {
			const auto& run = runs[i];
			flat.runs.push_back({{flat_of(run.read.low), flat_of(run.read.high), flat_of(run.read.offset)},
			                     run.read.immediate, run.first, run.count, flat_of(run.read.records), run.read.bounded});
			if (i + 1 == runs.size() || runs[i + 1].level != run.level) flat.level_ends.push_back(static_cast<uint32_t>(i + 1));
		}
		for (const auto& descriptor: plan.images) {
			flat.image_counts.push_back(descriptor.count);
			for (uint32_t w = 0; w < descriptor.count; ++w) flat.image_words.push_back(flat_of(descriptor.words[w]));
		}
		for (const auto& descriptor: plan.samplers)
			for (uint32_t w = 0; w < descriptor.count; ++w) flat.image_words.push_back(flat_of(descriptor.words[w]));
		for (const auto& words: plan.buffers)
			for (const auto& word: words) flat.buffer_words.push_back(flat_of(word));
	}
	TablePack(pair, flat_forms);
}

// The pair's flat forms packed into one block (TablePair::packed): a stage whose operand indices, counts or levels do not
// fit their packed widths is left invalid (evaluated by its plan's operands).
void RenderExecutor::TablePack(TablePair& pair, const std::array<TableFlatStage, 2>& flat_forms) {
	using Pair = TablePair;
	pair.packed       = {};
	pair.packed_block = nullptr;
	pair.packed_at    = nullptr;
	pair.packed_bytes = 0;
	const auto operand = [](const TableFlatStage::Operand& from, bool& fits) -> uint16_t {
		if (from.base > 2 || from.index >= 0x4000u) fits = false;
		return static_cast<uint16_t>(from.base << 14u | (from.index & 0x3fffu));
	};
	const auto align = [](size_t at, size_t to) { return (at + to - 1) / to * to; };
	// (Layout per stage: runs, constants, level ends, image words, buffer words, image counts.)
	std::array<std::array<size_t, 6>, 2> offsets {};
	size_t                               bytes = 0;
	std::array<bool, 2>                  fits {};
	for (uint32_t st = 0; st < 2; ++st) {
		if (pair.programs[st] == nullptr) continue;
		const auto& flat = flat_forms[st];
		fits[st]         = flat.runs.size() < 0x10000 && flat.image_words.size() < 0x10000;
		for (const auto end: flat.level_ends) fits[st] = fits[st] && end < 0x10000;
		for (const auto count: flat.image_counts) fits[st] = fits[st] && count < 0x100;
		for (const auto& run: flat.runs) fits[st] = fits[st] && run.first < 0x10000 && run.count < 0x10000;
		if (!fits[st]) continue;
		bytes          = align(bytes, 64);
		offsets[st][0] = bytes;
		bytes += flat.runs.size() * sizeof(Pair::PackedRun);
		offsets[st][1] = bytes;
		bytes += flat.constants.size() * sizeof(uint32_t);
		offsets[st][2] = bytes;
		bytes += flat.level_ends.size() * sizeof(uint16_t);
		offsets[st][3] = bytes;
		bytes += flat.image_words.size() * sizeof(uint16_t);
		offsets[st][4] = bytes;
		bytes += flat.buffer_words.size() * sizeof(uint16_t);
		offsets[st][5] = bytes;
		bytes += flat.image_counts.size();
	}
	if (bytes == 0) return;
	pair.packed_block = std::make_unique<std::byte[]>(bytes + 64);
	auto* base        = reinterpret_cast<std::byte*>(align(reinterpret_cast<uintptr_t>(pair.packed_block.get()), 64));
	pair.packed_at    = base;
	pair.packed_bytes = static_cast<uint32_t>(bytes);
	for (uint32_t st = 0; st < 2; ++st) {
		if (!fits[st]) continue;
		const auto& flat    = flat_forms[st];
		auto&       packed  = pair.packed[st];
		bool        operand_fits = true;
		auto*       runs    = reinterpret_cast<Pair::PackedRun*>(base + offsets[st][0]);
		for (size_t i = 0; i < flat.runs.size(); ++i) {
			const auto& run = flat.runs[i];
			runs[i]         = {.address   = {operand(run.address[0], operand_fits), operand(run.address[1], operand_fits),
			                                 operand(run.address[2], operand_fits)},
			                   .records   = run.bounded ? operand(run.records, operand_fits) : Pair::PackedRun::NotBounded,
			                   .immediate = run.immediate,
			                   .first     = static_cast<uint16_t>(run.first),
			                   .count     = static_cast<uint16_t>(run.count)};
			if (run.bounded && runs[i].records == Pair::PackedRun::NotBounded) operand_fits = false;
		}
		auto* constants = reinterpret_cast<uint32_t*>(base + offsets[st][1]);
		std::copy(flat.constants.begin(), flat.constants.end(), constants);
		auto* level_ends = reinterpret_cast<uint16_t*>(base + offsets[st][2]);
		for (size_t i = 0; i < flat.level_ends.size(); ++i) level_ends[i] = static_cast<uint16_t>(flat.level_ends[i]);
		auto* image_words = reinterpret_cast<uint16_t*>(base + offsets[st][3]);
		for (size_t i = 0; i < flat.image_words.size(); ++i) image_words[i] = operand(flat.image_words[i], operand_fits);
		auto* buffer_words = reinterpret_cast<uint16_t*>(base + offsets[st][4]);
		for (size_t i = 0; i < flat.buffer_words.size(); ++i) buffer_words[i] = operand(flat.buffer_words[i], operand_fits);
		auto* image_counts = reinterpret_cast<uint8_t*>(base + offsets[st][5]);
		for (size_t i = 0; i < flat.image_counts.size(); ++i) image_counts[i] = static_cast<uint8_t>(flat.image_counts[i]);
		packed = {.runs         = {runs, flat.runs.size()},
		          .level_ends   = {level_ends, flat.level_ends.size()},
		          .image_words  = {image_words, flat.image_words.size()},
		          .buffer_words = {buffer_words, flat.buffer_words.size()},
		          .image_counts = {image_counts, flat.image_counts.size()},
		          .constants    = {constants, flat.constants.size()},
		          .user_words   = flat.user_words,
		          .valid        = operand_fits};
	}
}

// After a prepared draw (`storable`: a draw without vertex buffers) of a pair the table path asked to
// store: the pair's table mode programs (with this draw's specializations), the pipeline for this draw state,
// compiled by a worker, and the draw state.
void RenderExecutor::TableStore(CommandBuffer& buffer, const DrawRenderState& state, vk::PrimitiveTopology topology,
                                bool primitive_restart_enable, const RenderState& rendering, bool storable) {
	LiveCounters::ScopedUs giro_table_us(LiveCounters::TableStoreUs); // (giro) medida barata
	auto&       table = *m_table_xpr;
	auto* const pair  = std::exchange(table.store, nullptr);
	// (KYTY_STORE_SIN_DRAW) Every normal-path draw leaves its seed (once a pair state): a later store of the same
	// pair and state - one deferred by the budget, or waiting - is then made without a normal-path draw.
	if (StoreSinDraw::On() && storable && Role() == 0) {
		const auto& sinsh = buffer.GetShaders();
		const auto  sinvs = sinsh.GetVs().es_regs.data_addr, sinps = sinsh.GetPs().ps_regs.data_addr;
		const auto  sinsi = static_cast<uint64_t>(sinsh.GetVs().start_instance_user_sgpr);
		const auto  sinst = NativeXprStateKey(buffer);
		StoreSinDraw::Note(StoreSinDraw::PairKey(sinvs, sinps, sinsi), sinst, StoreSinDraw::Key(sinvs, sinps, sinsi, sinst), state,
		                   topology, primitive_restart_enable, true);
		// (05/12, draws-estado) The seed without its catalog draw state was useless: log 20261205-212808-085, 261 stores
		// without draw against 20600 "sin estado" (the state is captured only for a store that reaches the end below).
		// Captured here once per state key, as that path does, so a later store of this pair state finds it.
		{
			const auto& states_now = Catalog().NativeXprState().states;
			const auto  have       = states_now.find(sinst);
			if (have == states_now.end() || !have->second) NativeXprCaptureState(buffer, state, rendering, sinst);
		}
	}
	if (!storable || pair == nullptr) return;
	// (tiron1) The request's time, from its grant (TableTry) to here, whatever the store's way out.
	struct Tiron1StoreTime {
		TableXpr& table;
		~Tiron1StoreTime() {
			if (table.tiron1_grant_ns == 0) return;
			const auto us = (Tiron1::NowNs() - std::exchange(table.tiron1_grant_ns, 0)) / 1000;
			if (us <= 0 || us > 1000000) return;
			table.tiron1_store_us += us;
			Tiron1::g_store_us.fetch_add(static_cast<uint64_t>(us), std::memory_order_relaxed);
		}
	};
	std::optional<Tiron1StoreTime> tiron1_time;
	if (Tiron1::On()) tiron1_time.emplace(table);
	// (tablas1) The body's own time (the rest of g_store_us is the granted draw's normal-path draw).
	struct Tiron1BodyTime {
		int64_t begin = Tiron1::NowNs();
		~Tiron1BodyTime() {
			const auto us = (Tiron1::NowNs() - begin) / 1000;
			Tiron1::g_store_bodies.fetch_add(1, std::memory_order_relaxed);
			if (us > 0 && us <= 1000000) Tiron1::g_store_body_us.fetch_add(static_cast<uint64_t>(us), std::memory_order_relaxed);
		}
	};
	std::optional<Tiron1BodyTime> tiron1_body;
	if (tiron1_time) tiron1_body.emplace();
	const auto& sh = buffer.GetShaders();
	// (A request whose packet never reached a prepared draw must not store for another state.)
	if (sh.GetVs().es_regs.data_addr != pair->vs || sh.GetPs().ps_regs.data_addr != pair->ps ||
	    NativeXprStateKey(buffer) != table.store_state)
		return;
	auto&           pipelines   = m_context.GetPipelineCache();
	const auto&     ctx         = buffer.GetRegisters();
	DrawRenderState table_state = state;
	std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX> mapping {};
	for (uint32_t i = 0; i < state.color_count; i++)
		mapping[state.color_info[i].target_slot] = state.color_info[i].export_mapping;
	const int64_t programs_begin = tiron1_body ? Tiron1::NowNs() : 0;
	table_state.programs = pipelines.GetGraphicsPrograms(sh.GetVs(), sh.GetPs(), ctx.GetShaderRegisters(), ctx,
	                                                     buffer.GetUserConfig(), mapping, state.ps_active,
	                                                     table_state.vs_input_info, table_state.ps_input_info, true,
	                                                     pair->portable);
	if (tiron1_body) {
		const auto us = (Tiron1::NowNs() - programs_begin) / 1000;
		if (us > 0 && us <= 1000000) Tiron1::g_store_programs_us.fetch_add(static_cast<uint64_t>(us), std::memory_order_relaxed);
	}
	if (pipelines.TablePending()) {
		pair->waiting = pipelines.TableWaiting(); // (the pair stores again once it is done)
		return;
	}
	const auto* vertex = table_state.vs_input_info.stage.program;
	const auto* pixel  = state.ps_active ? table_state.ps_input_info.stage.program : nullptr;
	const auto  refuse = [&](const char* reason) {
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 64)
			std::printf("Table: VS 0x%llx PS 0x%llx refused: %s\n", static_cast<unsigned long long>(pair->vs),
			            static_cast<unsigned long long>(pair->ps), reason);
		const auto write = CatalogWrite();
		pair->refused    = true;
	};
	if (!table_state.programs.vertex || vertex == nullptr || !vertex->table_mode)
		return refuse("no table mode vertex program");
	if (vertex->stage != ShaderType::Vertex) return refuse("not a vertex program");
	if (state.ps_active && (!table_state.programs.pixel || pixel == nullptr || !pixel->table_mode))
		return refuse("no table mode pixel program");
	const std::array<const ShaderRecompiler::IR::CompiledShaderInfo*, 2> programs {vertex, pixel};
	if (pair->programs[0] == nullptr) {
		{
			const auto write = CatalogWrite();
			pair->programs   = programs;
			TableRuns(*pair);
		}
		const auto count = [](const ShaderRecompiler::IR::CompiledShaderInfo* program, bool cpu) -> size_t {
			if (program == nullptr) return 0;
			const auto& plan = program->table_plan;
			return static_cast<size_t>(std::ranges::count(cpu ? plan.cpu : plan.gpu, uint8_t {1}));
		};
		std::printf("Table: VS 0x%llx (0x%016llx) PS 0x%llx (0x%016llx): reads %zu+%zu slots (evaluates %zu+%zu), "
		            "buffers %zu+%zu, images %zu, samplers %zu\n",
		            static_cast<unsigned long long>(pair->vs), static_cast<unsigned long long>(vertex->shader_hash),
		            static_cast<unsigned long long>(pair->ps),
		            static_cast<unsigned long long>(pixel != nullptr ? pixel->shader_hash : 0), count(vertex, false),
		            count(pixel, false), count(vertex, true), count(pixel, true), vertex->table_plan.buffers.size(),
		            pixel != nullptr ? pixel->table_plan.buffers.size() : 0,
		            vertex->table_plan.images.size() + (pixel != nullptr ? pixel->table_plan.images.size() : 0),
		            vertex->table_plan.samplers.size() + (pixel != nullptr ? pixel->table_plan.samplers.size() : 0));
	} else if (pair->programs != programs) {
		// Another specialization (the pixel program's export of another draw state's targets): this state's draws
		// keep the native path.
		const auto write = CatalogWrite();
		const auto found = std::ranges::find(pair->variants, table.store_state, &TableXpr::Variant::state);
		if (found == pair->variants.end()) pair->variants.push_back({.state = table.store_state, .refused = true});
		return;
	}
	const auto* pipeline = pipelines.TryCreateGraphicsPipeline(
	    std::span {state.color_info, state.color_count}, state.depth_info, table_state.vs_input_info, buffer,
	    state.ps_active ? &table_state.ps_input_info : nullptr, topology, primitive_restart_enable,
	    table_state.programs.vertex, table_state.programs.pixel, true);
	if (pipeline == nullptr) pair->waiting = pipelines.PipelineWaiting();
	{
		const auto write   = CatalogWrite();
		auto       variant = std::ranges::find(pair->variants, table.store_state, &TableXpr::Variant::state);
		if (variant == pair->variants.end()) variant = pair->variants.insert(variant, {.state = table.store_state});
		variant->pipeline       = pipeline;
		variant->mapping        = mapping;
		variant->fetch_embedded = table_state.vs_input_info.fetch_embedded;
		// (store-reintento) Asked for again once compiled (TableTry), not by a second store.
		variant->retries = 0;
		if (pipeline == nullptr && StoreReintento::On())
			variant->retry = std::make_shared<std::function<const PipelineCache::Pipeline*(CommandBuffer&)>>(
			    [this, s = table_state, topology, primitive_restart_enable](CommandBuffer& command) {
				    return static_cast<const PipelineCache::Pipeline*>(m_context.GetPipelineCache().TryCreateGraphicsPipeline(
				        std::span<const RenderColorInfo> {s.color_info, s.color_count}, s.depth_info, s.vs_input_info, command,
				        s.ps_active ? &s.ps_input_info : nullptr, topology, primitive_restart_enable, s.programs.vertex,
				        s.programs.pixel, true));
			    });
		else
			variant->retry.reset();
		if (Role() == 0) TableTwinNote(table, *pair); // (tabla-gemela)
	}
	// KYTY_HWRT (local/hwrt-scene.h): a G-buffer draw state (>= 3 colour targets, a single-layer depth target >= 1280 px
	// wide it writes, a triangle list) gets the capturing variant of its pipeline too, compiled by a worker.
	// (10-25 combo25: the G-buffer pass draws after the depth prepass with depth writes off - a depth-equal test - so
	// depth writes alone found 5 states: a state that writes depth, tests it for equality, or is a known G-buffer
	// vertex shader's qualifies; decals test without writing and are not equal tests.)
	const bool hwrt_gbuffer_vs = vertex != nullptr && FrameGen::IsGbufferVertexShader(vertex->shader_hash);
	const bool hwrt_depth      = state.depth_info.depth_write_enable ||
	                        (state.depth_info.depth_test_enable && state.depth_info.depth_compare_op == vk::CompareOp::eEqual) ||
	                        hwrt_gbuffer_vs;
	if (HwScene::Active() && Role() == 0 && state.color_count >= 3 && state.depth_info.image_id &&
	    state.depth_info.desc.info.resources.layers == 1 && state.depth_info.desc.info.extent.width >= 1280) {
		static std::atomic<uint32_t> hwrt_reports {0};
		if (hwrt_reports.fetch_add(1, std::memory_order_relaxed) < 48) {
			std::printf("HWRT: G-buffer-like state VS %016llx PS %016llx: %u colours, depth %ux%u test %d write %d op %d, topology %d "
			            "restart %d, known G-buffer VS %d -> %s\n",
			            static_cast<unsigned long long>(vertex != nullptr ? vertex->shader_hash : 0),
			            static_cast<unsigned long long>(pixel != nullptr ? pixel->shader_hash : 0), state.color_count,
			            state.depth_info.desc.info.extent.width, state.depth_info.desc.info.extent.height,
			            state.depth_info.depth_test_enable ? 1 : 0, state.depth_info.depth_write_enable ? 1 : 0,
			            static_cast<int>(state.depth_info.depth_compare_op), static_cast<int>(topology), primitive_restart_enable ? 1 : 0,
			            hwrt_gbuffer_vs ? 1 : 0,
			            hwrt_depth && topology == vk::PrimitiveTopology::eTriangleList && !primitive_restart_enable ? "captured" : "not");
			std::fflush(stdout);
		}
	}
	// (KYTY_HWRT_WATER, rt-water.cpp: off by default) the water surface's draws (its pixel shader, drawn after the
	// lighting, forward, maybe without depth writes) are captured too, into their own TLAS (hwrt-scene.cpp).
	const bool hwrt_water = pixel != nullptr && FrameGen::RtWaterIsWaterPs(pixel->shader_hash) && state.color_count >= 1;
	if (hwrt_water) FrameGen::RtWaterNoteState(vertex != nullptr ? vertex->shader_hash : 0, pixel->shader_hash, state.color_count,
	                                           state.depth_info.image_id ? state.depth_info.desc.info.extent.width : 0,
	                                           state.depth_info.depth_write_enable, static_cast<int>(topology));
	if (HwScene::Active() && Role() == 0 && (state.color_count >= 3 || hwrt_water) && state.depth_info.image_id &&
	    (hwrt_depth || hwrt_water) && state.depth_info.desc.info.resources.layers == 1 &&
	    state.depth_info.desc.info.extent.width >= 1280 && topology == vk::PrimitiveTopology::eTriangleList &&
	    !primitive_restart_enable) {
		const auto module = HwScene::CaptureModule(m_context.GetGraphics(), table_state.programs.vertex.module);
		HwScene::NoteSceneState(module != nullptr);
		if (module) {
			const ShaderProgram capture_program {HwScene::VariantId(table_state.programs.vertex.id), module};
			auto make = std::make_shared<std::function<const PipelineCache::Pipeline*(CommandBuffer&)>>(
			    [this, s = table_state, topology, primitive_restart_enable, capture_program](CommandBuffer& command) {
				    return static_cast<const PipelineCache::Pipeline*>(m_context.GetPipelineCache().TryCreateGraphicsPipeline(
				        std::span<const RenderColorInfo> {s.color_info, s.color_count}, s.depth_info, s.vs_input_info, command,
				        s.ps_active ? &s.ps_input_info : nullptr, topology, primitive_restart_enable, capture_program,
				        s.programs.pixel, true));
			    });
			const auto* made  = (*make)(buffer);
			const auto  write = CatalogWrite();
			auto variant = std::ranges::find(pair->variants, table.store_state, &TableXpr::Variant::state);
			if (variant != pair->variants.end()) {
				variant->hwrt_scene    = true;
				variant->hwrt_ps       = pixel != nullptr ? pixel->shader_hash : 0;
				variant->hwrt_ps_module = table_state.programs.pixel.module;
				variant->hwrt_make     = std::move(make);
				variant->hwrt_pipeline = made;
			}
		}
	}
	if (tiron1_body && pipeline != nullptr) Tiron1::g_store_captured.fetch_add(1, std::memory_order_relaxed);
	NativeXprCaptureState(buffer, state, rendering, table.store_state);
}

// --- Table dispatches ---------------------------------------------------------------------------------------------
//
// KYTY_TABLE_DISPATCH=1: a compute shader the normal path dispatched twice (its resource tables evaluated in full),
// whose program allows table mode, is dispatched as table draws are drawn: its slots in a block, its read-only V#s
// resolved once, its written ones obtained as written at every dispatch (the buffer cache tracks the GPU's writes),
// its images and samplers in a set; the barriers and the compute chain as the normal path's DispatchDirect. Shaders
// a special path of the normal path took (linear copies, clears), indirect thread-dimension dispatches, frame
// capture and frame generation stay on the normal path.

// The compute stage's registers that select the program (ShaderGetStaticInputInfoCS reads them), and whether the
// dispatch counts threads (another program: ShaderComputeInputInfo::dispatch_thread_dimensions).
static std::array<uint64_t, 4> TableDispatchWords(const HW::ComputeShaderInfo& cs, bool thread_dimensions) {
	const auto& r = cs.cs_regs;
	return {r.data_addr, uint64_t {r.num_thread_x} | uint64_t {r.num_thread_y} << 32u,
	        uint64_t {r.num_thread_z} | uint64_t {r.lds_size} << 32u,
	        uint64_t {r.wave_size} | uint64_t {r.user_sgpr} << 8u | uint64_t {r.tidig_comp_cnt} << 16u |
	            uint64_t {r.tgid_x_en} << 24u | uint64_t {r.tgid_y_en} << 25u | uint64_t {r.tgid_z_en} << 26u |
	            uint64_t {r.tg_size_en} << 27u | uint64_t {r.scratch_en} << 28u | uint64_t {thread_dimensions} << 29u};
}
static uint64_t TableDispatchKey(const std::array<uint64_t, 4>& words) {
	return XXH3_64bits(words.data(), sizeof(words));
}
static uint64_t TableDispatchKey(const HW::ComputeShaderInfo& cs, bool thread_dimensions) {
	return TableDispatchKey(TableDispatchWords(cs, thread_dimensions));
}

// The normal path dispatched (`special`: one of its special paths took the dispatch).
void RenderExecutor::TableDispatchSeen(const HW::ComputeShaderInfo& cs, const char* special, bool thread_dimensions) {
	if (kyty_local_table_dispatch_mode.load(std::memory_order_relaxed) == 0 || Role() != 0) return;
	auto&      dispatches = OwnTable().dispatches;
	const auto key        = TableDispatchKey(cs, thread_dimensions);
	auto       it         = dispatches.find(key);
	if (it == dispatches.end() || (special != nullptr && !it->second.refused)) {
		const auto write = CatalogWrite();
		it               = dispatches.try_emplace(key).first;
		it->second.vs    = cs.cs_regs.data_addr;
		if (special != nullptr) {
			it->second.refused = true;
			it->second.special = special;
			if (TablaGemela::OnCs()) OwnTable().twins_cs_special.insert(ShaderHashAt(cs.cs_regs.data_addr)); // (tabla-gemela)
		}
	}
	++it->second.sightings;
	it->second.used_frame = m_context.FrameNumber();
}

bool RenderExecutor::TableDispatch(CommandBuffer& buffer, uint32_t groups_x, uint32_t groups_y, uint32_t groups_z,
                                   uint64_t indirect_args, bool thread_dimensions) {
	const MedirFases::Scope medir_fases(MedirFases::KDispatch, LiveCensus::g_render); // (medir-fases, KYTY_MEDIR_FASES)
	BaratoClock barato_clock; // (dispatch-barato)
	if (ReusoMemo::Barato() && Role() == 0) {
		BaratoClock::t_hit = false;
		if ((++BaratoClock::t_n & 7u) == 0) barato_clock.t0 = __rdtsc();
	}
	auto* catalog = CatalogTable();
	m_dispatch_declined = "dispatch: nothing learned";
	// (Frame generation, DLSS-G or FSR 3, needs the normal path for one dispatch a frame, the TAA pass's, refused
	// below; with every dispatch refused under DLSS-G, as before, the game ran at ~30 real fps where FSR 3 ran at 57.)
	if (catalog == nullptr || (FrameCapture::Active() || SkipShader::g_any.load(std::memory_order_relaxed) || RnEscena::t_pase != nullptr) || XprCapture::Enabled()) return false;
	std::shared_lock<CatalogMutex> catalog_read;
	if (Role() != 0) catalog_read = CatalogRead();
	DropStaleCatalog();
	TableSweepPairs();
	const auto& sh    = buffer.GetShaders();
	const auto& cs    = sh.GetCs();
	const auto  words = TableDispatchWords(cs, thread_dimensions);
	// (tabla-gemela compute) The normal-path dispatch made to learn a copy ends here; the lines.
	const bool gemela_cs = TablaGemela::OnCs() && Role() == 0;
	if (gemela_cs) {
		TablaGemela::CsNormalEnd();
		TablaGemela::CsFrame(m_context.FrameNumber());
		TablaGemela::LineCs();
	}
	// (The pair found last again without its hash or lookup: runs of dispatches keep their program. A pointer stays
	// valid until TableSweepPairs, which drops this one; the main executor's own catalog only.)
	const bool own   = Role() == 0 && catalog == m_table_xpr.get();
	// (mh-pipelines) A reader keeps the same memo in its own table (DropStaleCatalog clears it when the owner's epoch moved).
	auto*      memo_cat  = own ? catalog : (Role() != 0 ? &OwnTable() : nullptr);
	auto*      known = memo_cat != nullptr && memo_cat->found_dispatch_key == words ? memo_cat->found_dispatch : nullptr;
	if (known == nullptr) {
		const auto found = catalog->dispatches.find(TableDispatchKey(words));
		// (Another executor's: a pair with its programs and pipeline had its sightings.)
		if (found == catalog->dispatches.end()) {
			if (gemela_cs) TablaGemela::CsNormalBegin(); // (tabla-gemela: a copy's first, learning, dispatch)
			return m_dispatch_declined = "dispatch: not seen", false;
		}
		known = &found->second;
		if (memo_cat != nullptr) {
			memo_cat->found_dispatch_key = words;
			memo_cat->found_dispatch     = known;
		}
	}
	if (known->refused)
		return m_dispatch_declined = known->special != nullptr ? known->special : "dispatch: refused", false;
	if (known->vs != cs.cs_regs.data_addr) return false;
	// (tabla-gemela compute, KYTY_TABLA_GEMELA_CS) A copy's second dispatch: the table way when a twin (the same code and
	// dispatch words at another address) already goes it, its code never taken by a special path.
	const TablePair* cs_twin = nullptr;
	if (Role() == 0 && known->sightings < 2) {
		if (gemela_cs && Spec::Current() == nullptr && known->programs[0] == nullptr && !known->respecialize) {
			using C          = TablaGemela::CsReason;
			auto&      own_t = OwnTable();
			const auto hash  = ShaderHashAt(cs.cs_regs.data_addr);
			if (own_t.twins_cs_special.contains(hash)) {
				TablaGemela::g_cs_count[C::CsSpecial].fetch_add(1, std::memory_order_relaxed);
			} else {
				const auto key = TablaGemela::TwinKeyCs(hash, words[1], words[2], words[3]);
				if (const auto slots = own_t.twins_cs.find(key); slots != own_t.twins_cs.end())
					for (const auto twin_key: slots->second) {
						if (twin_key == 0) break;
						const auto twin = own_t.dispatches.find(twin_key);
						if (twin == own_t.dispatches.end() || &twin->second == known) continue;
						const auto& t = twin->second;
						if (t.refused || t.respecialize || t.programs[0] == nullptr || t.pipeline == nullptr || t.twin_key != key ||
						    t.programs[0]->shader_hash != hash)
							continue;
						cs_twin = &t;
						break;
					}
				if (cs_twin == nullptr) TablaGemela::g_cs_count[C::CsNoTwin].fetch_add(1, std::memory_order_relaxed);
			}
		}
		if (cs_twin == nullptr) {
			if (gemela_cs) TablaGemela::CsNormalBegin();
			return false;
		}
	}
	auto& pair = *known;
	// (render4, KYTY_RENDER_STATS: the dispatch's shader for the [render] line's "cs" part; the dispatch's scope reads it.)
	if (pair.programs[0] != nullptr) LiveCensus::SetDispatchShader(pair.programs[0]->shader_hash);
	// (The game's 3D view; a dispatch declined below goes the normal way, which notes it too.)
	if (Role() == 0 && pair.programs[0] != nullptr && FrameGen::IsTaaShader(pair.programs[0]->shader_hash))
		FrameGen::NoteScene();
	// Frame generation reads the TAA pass's depth and motion vectors from the normal path's bindings
	// (RenderExecutor::DispatchDirect, FrameGen::OnDispatch): one dispatch a frame.
	if (Render5Flags::Capturing() && pair.programs[0] != nullptr && FrameGen::IsTaaShader(pair.programs[0]->shader_hash))
		return m_dispatch_declined = "table: frame generation (TAA)", false;
	// (KYTY_HWRT: the TAA's dispatch is where the scene's acceleration structures are built, on the normal path.)
	if (HwScene::Active() && pair.programs[0] != nullptr && FrameGen::IsTaaShader(pair.programs[0]->shader_hash))
		return m_dispatch_declined = "table: hardware ray tracing (TAA)", false;
	// (pt1) BB_PATHTRACING reads the images of the dispatches in a few scopes (ResolveSunShadows, RenderLights,
	// ResolveLighting, RenderSSR: ~45 a frame): the normal path, whose bindings reach PathTrace::AfterDispatch.
	if (PathTrace::Requested() && Role() == 0 && PathTrace::WantDispatchHook())
		return m_dispatch_declined = "table: path tracing (scope images)", false;
	TablePrefetchPair(pair);
	if (Role() == 0) pair.used_frame = m_context.FrameNumber();
	if (Role() == 0) TablePrefetchNext(OwnTable().previous_dispatch, pair);
	LiveCensus::Scope census(LiveCensus::DrawPhase, 0x7ab1f, 0); // census: the dispatches' phases (b)
	// The dispatch executor's sets retire here too (NativeXprTry collects only the draw executor's): without it they
	// were never reused or freed, a new pool every 1024.
	NativeXprCollect();
	// (Another executor's pair: its programs and pipeline as its owner made them, or the normal path's dispatch.)
	if (Role() != 0 && (pair.programs[0] == nullptr || pair.pipeline == nullptr || pair.respecialize))
		return Spec::Refuse("table program"), false;
	if (const auto generation = ShaderMapGeneration(); generation != pair.generation[Role()]) {
		if (pair.programs[0] != nullptr && ShaderHashAt(pair.vs) != pair.programs[0]->shader_hash) {
			if (Role() != 0) return Spec::Refuse("table: shaders changed"), false;
			const auto write = CatalogWrite();
			pair.portable    = {};
			TableReset(pair);
		}
		pair.generation[Role()] = generation;
	}
	if (pair.respecialize) {
		const auto write = CatalogWrite();
		TableReset(pair);
	}
	if (pair.waiting && Role() == 0) {
		if (!pair.waiting->load(std::memory_order_acquire)) return false;
		pair.waiting.reset();
	}
	TablePrefetchArrays(pair, pair.last_set[Role()]);
	auto& pipelines = m_context.GetPipelineCache();
	if (Spec::Current() != nullptr && (pair.programs[0] == nullptr || pair.pipeline == nullptr))
		return Spec::Refuse("table program"), false;
	if (pair.programs[0] == nullptr) {
		// The table mode program of the shader the normal path prepared.
		pair.compute = std::make_unique<ShaderComputeInputInfo>();
		ResetNativeStageInput(*pair.compute);
		pair.compute->dispatch_thread_dimensions = thread_dimensions;
		pair.compute_program = pipelines.GetComputeProgram(cs, buffer.GetRegisters().GetShaderRegisters(), *pair.compute,
		                                                   nullptr, true, pair.portable[0]);
		const auto* program = pair.compute->stage.program;
		if (pipelines.TablePending()) {
			pair.waiting = pipelines.TableWaiting(); // (asked again once it is done)
			if (cs_twin != nullptr)
				TablaGemela::g_cs_count[TablaGemela::CsPending].fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		// (tabla-gemela compute) Not the twin's very program: undone, the dispatch goes the normal way as before.
		if (cs_twin != nullptr && (!pair.compute_program || program == nullptr || program != cs_twin->programs[0])) {
			TablaGemela::g_cs_count[TablaGemela::CsProgram].fetch_add(1, std::memory_order_relaxed);
			pair.compute.reset();
			pair.compute_program = {};
			TablaGemela::CsNormalBegin();
			return false;
		}
		if (!pair.compute_program || program == nullptr || !program->table_mode) {
			static std::atomic<uint32_t> reports {0};
			if (reports.fetch_add(1, std::memory_order_relaxed) < 64)
				std::printf("Table: CS 0x%llx refused: no table mode program\n", static_cast<unsigned long long>(pair.vs));
			const auto write = CatalogWrite();
			pair.refused     = true;
			return false;
		}
		{
			const auto write = CatalogWrite();
			pair.programs[0] = program;
			TableRuns(pair);
			// (tabla-gemela compute) Adopted: learned as at its second normal sighting (later dispatches go on as then).
			if (cs_twin != nullptr && pair.sightings < 2) pair.sightings = 2;
		}
		std::printf("Table: CS 0x%llx (0x%016llx): reads %zu slots (evaluates %zu), buffers %zu (written %zu), "
		            "images %zu, samplers %zu\n",
		            static_cast<unsigned long long>(pair.vs), static_cast<unsigned long long>(program->shader_hash),
		            static_cast<size_t>(std::ranges::count(program->table_plan.gpu, uint8_t {1})),
		            static_cast<size_t>(std::ranges::count(program->table_plan.cpu, uint8_t {1})),
		            program->table_plan.buffers.size(),
		            static_cast<size_t>(std::ranges::count_if(program->info.buffers, [](const auto& item) {
			            return item.written || item.atomic;
		            })),
		            program->table_plan.images.size(), program->table_plan.samplers.size());
	}
	// KYTY_TABLE_DENY=<hash>,... (or ;): those programs' dispatches take the normal path (a bisection of the table
	// dispatches: the culling chain's GPU hangs at 2-2, 10-13).
	static const std::vector<uint64_t> denied = [] {
		std::vector<uint64_t> list;
		for (const char* at = std::getenv("KYTY_TABLE_DENY"); at != nullptr && *at != '\0';) {
			char* end = nullptr;
			list.push_back(std::strtoull(at, &end, 16));
			if (end == nullptr || (*end != ',' && *end != ';')) break;
			at = end + 1;
		}
		return list;
	}();
	if (!denied.empty() && std::ranges::find(denied, pair.programs[0]->shader_hash) != denied.end())
		return m_dispatch_declined = "table: denied", false;
	// KYTY_TABLE_DENY_RANGE=<lo>-<hi> (hex): the programs whose hash is in [lo, hi] too (a bisection by hash).
	static const std::pair<uint64_t, uint64_t> denied_range = [] {
		const char* value = std::getenv("KYTY_TABLE_DENY_RANGE");
		if (value == nullptr || *value == '\0') return std::pair<uint64_t, uint64_t> {1, 0};
		char*          end = nullptr;
		const uint64_t lo  = std::strtoull(value, &end, 16);
		return std::pair<uint64_t, uint64_t> {lo, end != nullptr && *end == '-' ? std::strtoull(end + 1, nullptr, 16) : lo};
	}();
	if (const auto hash = pair.programs[0]->shader_hash; hash >= denied_range.first && hash <= denied_range.second)
		return m_dispatch_declined = "table: denied", false;
	if (pair.pipeline == nullptr) {
		const auto* pipeline = pipelines.TryCreateComputePipeline(*pair.compute, pair.compute_program);
		{
			const auto write = CatalogWrite();
			pair.pipeline    = pipeline;
		}
		if (pair.pipeline == nullptr) {
			pair.waiting = pipelines.PipelineWaiting();
			return false;
		}
	}
	// (tabla-gemela compute) A pair going the table way is a twin for other copies; a copy adopted is counted.
	if (gemela_cs) {
		if (pair.twin_key == 0 && pair.programs[0] != nullptr) {
			auto&      own_t = OwnTable();
			const auto key   = TablaGemela::TwinKeyCs(pair.programs[0]->shader_hash, words[1], words[2], words[3]);
			const auto self  = TableDispatchKey(words);
			pair.twin_key    = key;
			if (own_t.twins_cs.size() >= 65536) own_t.twins_cs.clear();
			auto& slots = own_t.twins_cs[key];
			if (std::ranges::find(slots, self) == slots.end()) {
				for (size_t i = slots.size() - 1; i > 0; --i) slots[i] = slots[i - 1];
				slots[0] = self;
			}
		}
		if (cs_twin != nullptr) {
			TablaGemela::g_cs_count[TablaGemela::CsAdopted].fetch_add(1, std::memory_order_relaxed);
			++TablaGemela::t_cs_frame_adopted;
		}
	}
	const std::array<std::span<const uint32_t>, 2> user_data {std::span<const uint32_t> {cs.cs_user_sgpr.value},
	                                                          std::span<const uint32_t> {}};
	std::optional<LiveCensus::Scope> phase;
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1f, 1);
	MedirFases::Mark(MedirFases::PEval); // (medir-fases)
	if (kyty_local_table_indirect_mode.load(std::memory_order_relaxed) == 0 &&
	    (!pair.programs[0]->table_plan.indirect.empty() || pair.programs[0]->table_plan.dynamic_reads))
		return m_dispatch_declined = "table: indirect off", false;
	// (draw1, KYTY_DRAW1 with KYTY_RENDER_STATS) The dispatch's key (its pair and user data), for its repetition
	// (measurement only).
	if (TrustedDepth::ByteProof() && TrustedDepth::StatsOn() && Role() == 0 && Spec::Current() == nullptr) {
		const uint64_t head = reinterpret_cast<uint64_t>(&pair);
		TrustedDepth::NoteKindKey(TrustedDepth::KindDispatch,
		                          XXH3_64bits_withSeed(user_data[0].data(), user_data[0].size_bytes(), XXH3_64bits(&head, sizeof(head))));
	}
	// (medir-lotes, KYTY_MEDIR_LOTES; solo mide)
	const bool     lotes    = MedirLotes::On() && Role() == 0 && Spec::Current() == nullptr && LiveCensus::g_render;
	const bool     lotes_fr = lotes && MedirFases::Sampled() && !PortR::Verifying() && !SyncStats::ReadProbe() && !Techo::On();
	if (lotes) MedirLotes::NoteEval(MedirLotes::KDispatch);
	const uint64_t lotes_t0 = lotes_fr ? __rdtsc() : 0;
	RnFases::Marca(RnFases::TablaCab); // (render-nativo F6e: fases por dispatch, solo medida)
	// (reuso-memo, KYTY_MEMO_DISPATCH; local/reuso-memo.h) The last evaluation of this pair under this user data, its
	// runs' words read again (TableEvaluate's reader) and compared: the same words, the same addresses, blocks and image
	// words (each level's addresses come from the user data and earlier runs' words). (Only TableEvaluate's outputs:
	// blocks, words, LOD words, no indirect candidates.)
	struct MemoRun {
		uint64_t address;
		uint32_t first, count;
	};
	struct MemoEntry {
		const TablePair*                                 pair    = nullptr;
		const ShaderRecompiler::IR::CompiledShaderInfo* program = nullptr;
		uint64_t                                         epoch   = 0;
		std::vector<uint32_t>                            user, block, words, lod;
		std::vector<MemoRun>                             runs;
		bool                                             valid   = false;
		std::vector<GuestRange>                          bda;              // (dispatch-barato: TablePrepareBda)
		bool                                             bda_valid = false, bda_bounded = false;
	};
	thread_local std::vector<MemoEntry> memo_entries;
	const int  memo_mode = ReusoMemo::MemoMode();
	auto&      memo_tab  = OwnTable();
	MemoEntry* memo      = nullptr;
	bool       memo_hit  = false;
	uint64_t   memo_t0   = 0;
	thread_local uint32_t memo_sample = 0;
	const bool memo_timed = memo_mode != 0 && (++memo_sample & 7u) == 0;
	if (memo_mode != 0) {
		ReusoMemo::Add(ReusoMemo::MLlamadas);
		ReusoMemo::Tick();
		const auto& plan = pair.programs[0]->table_plan;
		if (Role() != 0 || Spec::Current() != nullptr || !plan.indirect.empty() || plan.dynamic_reads ||
		    SyncStats::ReadProbe() || PortR::Verifying() || TrustedDepth::t_capture.on || MedirLotes::Track() || MedirLotes::On() ||
		    user_data[0].size() > 64) {
			ReusoMemo::Add(ReusoMemo::MNoApto);
		} else {
			if (memo_entries.empty()) memo_entries.resize(4096);
			const uint64_t head = reinterpret_cast<uint64_t>(&pair);
			memo = &memo_entries[XXH3_64bits_withSeed(user_data[0].data(), user_data[0].size_bytes(), head) >> 52u];
			auto& e = *memo;
			if (memo_timed) memo_t0 = __rdtsc();
			if (!e.valid || e.pair != &pair || e.program != pair.programs[0] || e.epoch != memo_tab.epoch) {
				ReusoMemo::Add(ReusoMemo::MSinEntrada);
			} else if (e.user.size() != user_data[0].size() ||
			           !std::equal(user_data[0].begin(), user_data[0].end(), e.user.begin())) {
				ReusoMemo::Add(ReusoMemo::MUserData);
			} else {
				// The runs' pages mapped, as TableEvaluate's locate proves them (its per-page memo, reset with the mapping
				// epoch as there), then their words.
				bool same = true;
				if (const auto epoch = m_context.GetGpuResources().MappingEpoch(); epoch != memo_tab.mapping_epoch) {
					memo_tab.mapped.fill(UINT64_MAX);
					memo_tab.mapping_epoch = epoch;
				}
				for (const auto& run: e.runs) {
					if (run.count == 0) continue;
					for (auto page = run.address >> 14u; same && page <= (run.address + uint64_t {run.count} * 4u - 1) >> 14u; ++page) {
						auto& seen = memo_tab.mapped[page & 255u];
						if (seen == page) continue;
						if (!Libs::LibKernel::Memory::IsFullyMapped(page << 14u, 16384)) same = false;
						else seen = page;
					}
					if (!same) break;
				}
				if (!same) {
					ReusoMemo::Add(ReusoMemo::MMapa);
				} else {
					NativeXprReader             reader(m_context.GetGpuResources());
					std::array<uint32_t, 256>   now {};
					for (const auto& run: e.runs) {
						if (run.count == 0) continue;
						if (run.count > now.size() || uint64_t {run.first} + run.count > e.block.size()) {
							same = false;
							break;
						}
						reader.Read(run.address, run.count, now.data());
						if (std::memcmp(now.data(), e.block.data() + run.first, uint64_t {run.count} * 4u) != 0) {
							same = false;
							break;
						}
					}
					if (!same) ReusoMemo::Add(ReusoMemo::MContenido);
					memo_hit = same;
				}
			}
			if (memo_hit) {
				if (memo_timed) {
					ReusoMemo::Add(ReusoMemo::MCiclosValidar, __rdtsc() - memo_t0);
					ReusoMemo::Add(ReusoMemo::MValidaciones);
				}
				ReusoMemo::Add(ReusoMemo::MAciertos);
				BaratoClock::t_hit = true; // (dispatch-barato)
				if (memo_mode == 1) {
					memo_tab.blocks[0].assign(e.block.begin(), e.block.end());
					memo_tab.indirect[0].clear();
					memo_tab.words.assign(e.words.begin(), e.words.end());
					memo_tab.lod_stats.assign(e.lod.begin(), e.lod.end());
					memo_tab.gathered = nullptr;
				}
			}
		}
	}
	if (!memo_hit || memo_mode == 2) {
		if (memo_timed) memo_t0 = __rdtsc();
		if (memo_mode != 0 && ReusoMemo::RepiteMeasure()) RenderDesglose::t_memo_dispatch = true; // (repite: this evaluation's repetition, measured; not with KYTY_DISPATCH_BARATO alone)
		const bool evaluated = TableEvaluate(pair, user_data);
		RenderDesglose::t_memo_dispatch = false;
		if (memo_timed) {
			ReusoMemo::Add(ReusoMemo::MCiclosEval, __rdtsc() - memo_t0);
			ReusoMemo::Add(ReusoMemo::MEvals);
		}
		if (!evaluated) {
			if (memo != nullptr) memo->valid = false;
			return m_dispatch_declined = "table: tables unmapped", false;
		}
		if (memo != nullptr) {
			auto&       e    = *memo;
			const auto& runs = pair.runs[0];
			if (memo_hit) { // (=2: the evaluation against the entry)
				bool diff = memo_tab.words.size() != e.words.size() ||
				            !std::equal(memo_tab.words.begin(), memo_tab.words.end(), e.words.begin()) ||
				            memo_tab.lod_stats.size() != e.lod.size() ||
				            !std::equal(memo_tab.lod_stats.begin(), memo_tab.lod_stats.end(), e.lod.begin()) ||
				            runs.size() != e.runs.size() || memo_tab.addresses.size() < runs.size();
				for (size_t i = 0; !diff && i < runs.size(); ++i)
					diff = memo_tab.addresses[i] != e.runs[i].address || runs[i].first != e.runs[i].first ||
					       runs[i].count != e.runs[i].count;
				if (diff) ReusoMemo::Add(ReusoMemo::MDifs);
			}
			if (!memo_hit) e.bda_valid = false; // (dispatch-barato: TablePrepareBda fills it again)
			e.valid   = memo_tab.addresses.size() >= runs.size() && memo_tab.blocks[0].size() <= 65536;
			e.pair    = &pair;
			e.program = pair.programs[0];
			e.epoch   = memo_tab.epoch;
			e.user.assign(user_data[0].begin(), user_data[0].end());
			e.block.assign(memo_tab.blocks[0].begin(), memo_tab.blocks[0].end());
			e.words.assign(memo_tab.words.begin(), memo_tab.words.end());
			e.lod.assign(memo_tab.lod_stats.begin(), memo_tab.lod_stats.end());
			e.runs.clear();
			for (size_t i = 0; e.valid && i < runs.size(); ++i) {
				if (runs[i].count > 256) {
					e.valid = false;
					break;
				}
				e.runs.push_back({memo_tab.addresses[i], runs[i].first, runs[i].count});
			}
		}
	}
	if (lotes_fr) LotesTemplado(pair, user_data, 1u, MedirLotes::KDispatch, lotes_t0);
	TableGather(pair, user_data);
	phase.reset();
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1f, 2);
	MedirFases::Mark(MedirFases::PSet); // (medir-fases)
	RnFases::Marca(RnFases::Evaluar); // (render-nativo F6e)
	auto* set = TableSet(buffer, pair, nullptr, nullptr);
	if (set == nullptr) return false;
	if (auto* spec = Spec::Current()) spec->NoteSet(reinterpret_cast<uint64_t>(static_cast<VkDescriptorSet>(set->set)));
	phase.reset();
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1f, 3);
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	RnFases::Marca(RnFases::Set); // (render-nativo F6e)
	const CensoNativo::VScope censo_vgeo; // (censo-nativo: cierra la medida del dispatch al salir)
	if (CensoNativo::On()) CensoNativo::VEmpieza(cs.cs_regs.data_addr, pair.programs[0] != nullptr ? pair.programs[0]->shader_hash : 0);
	std::array<vk::DeviceAddress, 2> blocks {};
	bool                             storage_writes = false;
	auto&                            cache          = m_context.GetBufferCache();
	{
		LiveCensus::StatScope stat_bda(1, 5); // (render3, KYTY_RENDER_STATS: the BDA preparation and its uploads)
		MedirFases::Mark(MedirFases::PBda); // (medir-fases)
		if (memo != nullptr && memo->valid && ReusoMemo::Barato()) // (dispatch-barato)
			t_barato_bda = {.ranges = &memo->bda, .valid = &memo->bda_valid, .bounded = &memo->bda_bounded, .hit = memo_hit};
		TablePrepareBda(pair, user_data); // (as TableDraw's: before the blocks)
	}
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	const auto                       registration   = cache.RegistrationEpoch(); // (as TableDraw's)
	TableWatchBegin(*pair.programs[0], user_data[0]);
	bool blocks_made = false;
	{
		LiveCensus::StatScope stat_blocks(1, 6); // (render3, KYTY_RENDER_STATS: the blocks)
		MedirFases::Mark(MedirFases::PBlocks); // (medir-fases)
		RnFases::BloquesEmpieza(); // (render-nativo F6f: bda hasta aqui)
		blocks_made = TableBlocks(pair, user_data, blocks, &storage_writes);
		RnFases::BloquesTermina(); // (render-nativo F6f)
		CensoNativo::VBloquesFin(); // (censo-nativo)
	}
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	if (!blocks_made) {
		TableWatchState::g_current.watch = nullptr;
		return m_dispatch_declined = "table: blocks", false;
	}
	if (Repite::On()) { // (repite-medida, KYTY_REPITE_MEDIDA=1) programa, descriptores y bloque de este dispatch
		const auto& own = OwnTable();
		const bool  b0  = pair.programs[0]->table_plan.BlockDwords() != 0;
		Repite::TableUse(pair.vs, 0, pair.programs[0]->shader_hash, 0, 0, own.words.data(), own.words.size(),
		                 own.blocks[0].data(), b0 ? own.blocks[0].size() : 0, nullptr, 0);
	}
	vk::Buffer indirect_buffer = nullptr;
	uint64_t   indirect_offset = 0;
	if (indirect_args != 0) {
		LiveCensus::StatScope stat_args(1, 7); // (render3, KYTY_RENDER_STATS: the indirect arguments)
		MedirFases::Mark(MedirFases::PArgs); // (medir-fases)
		// As DispatchDirect's: the arguments' owner, made current.
		cache.EnsureBufferContents(indirect_args, 3u * sizeof(uint32_t));
		const auto id = cache.FindBuffer(indirect_args, 3u * sizeof(uint32_t));
		if (Spec::Current() != nullptr && Spec::Current()->refused != nullptr) return false;
		auto& owner     = cache.GetBuffer(id);
		indirect_buffer = owner.Handle();
		indirect_offset = owner.Offset(indirect_args);
	}
	MedirFases::Mark(MedirFases::PBufs); // (medir-fases)
	if (cache.RegistrationEpoch() != registration)
		return LiveCounters::Add(LiveCounters::TableRegistered), m_dispatch_declined = "table: buffers registered meanwhile", false;
	// (A speculation's lookups and preparation refuse without failing: nothing is recorded for a refused dispatch.)
	if (const auto* spec = Spec::Current(); spec != nullptr && spec->refused != nullptr) return false;
	phase.reset();
	phase.emplace(LiveCensus::DrawPhase, 0x7ab1f, 4);
	MedirFases::Mark(MedirFases::PEmit); // (medir-fases)
	RnFases::Marca(RnFases::Args); // (render-nativo F6e/F6f: argumentos indirectos y registro)
	// Emission, as DispatchDirect's.
	buffer.EndRendering();
	const bool chain     = DemonsSouls::ComputeChains(pair.programs[0]->shader_hash);
	const auto vk_buffer = chain ? buffer.ChainHandle() : buffer.Handle();
	TableWatchEnd(cache.GetTableUploadBuffer(), cache, m_context.GetGraphics(),
	              Role() == 0 && Spec::Current() == nullptr ? &m_context.GetCommandScheduler() : nullptr, vk_buffer,
	              blocks[0], pair.programs[0]->table_plan.BlockDwords() != 0 ? std::span<const uint32_t> {OwnTable().blocks[0]}
	                                                                         : std::span<const uint32_t> {});
	// (As a draw's: the set's images as its last dispatch's transit left them, while no image changed since.)
	auto&      dispatch_textures = m_context.GetTextureCache();
	const bool own_transit       = Role() == 0 && Spec::Current() == nullptr;
	if ((!own_transit || set->transit_epoch != dispatch_textures.ImagesEpoch() || set->transit_state != nullptr) &&
	    !TableTransit(*set, vk_buffer, nullptr))
		return m_dispatch_declined = "table: transit", false;
	if (own_transit) {
		set->transit_epoch = dispatch_textures.ImagesEpoch();
		set->transit_state = nullptr;
	}
	// (A set made for another specialization: its program's pipeline and shader data.)
	const auto& pipeline = set->pipeline != nullptr ? *set->pipeline : *pair.pipeline;
	const auto& program  = set->program != nullptr ? *set->program : *pair.programs[0];
	const auto& bindings = program.bindings;
	const Envio1::Scope envio1_record(Envio1::Record); // (envio1, KYTY_ENVIO1=1: to the end of the dispatch)
	vk_buffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, pipeline.pipeline_layout, 0, 1, &set->set, 0, nullptr);
	if (bindings.UsesPushData()) {
		ShaderRecompiler::IR::PushData push_data;
		for (size_t i = 0; i < bindings.user_data_registers.size(); ++i) {
			const auto index = bindings.user_data_registers[i] - program.user_data_base;
			push_data.dwords[bindings.push_data_start_dword + i] = index < user_data[0].size() ? user_data[0][index] : 0;
		}
		push_data.dwords[bindings.push_data_start_dword + bindings.TableBlockDword()]     = static_cast<uint32_t>(blocks[0]);
		push_data.dwords[bindings.push_data_start_dword + bindings.TableBlockDword() + 1] = static_cast<uint32_t>(blocks[0] >> 32u);
		vk_buffer.pushConstants(pipeline.pipeline_layout, vk::ShaderStageFlagBits::eCompute, 0,
		                        (bindings.push_data_start_dword + bindings.ShaderDataDwords()) * sizeof(uint32_t),
		                        push_data.dwords.data());
	}
	const bool continues_chain = chain && buffer.ComputeChainPending();
	TableWatchDispatch(indirect_args, continues_chain);
	if (storage_writes && !continues_chain) ShaderWriteHazardBarrier(vk_buffer, vk::PipelineStageFlagBits::eComputeShader);
	// (p7b, C1 precise: local/p7-compat.h) As DispatchDirect's: the hazards against the chain's earlier dispatches,
	// from the guest ranges of its V#s (the words TableBlocks resolved); one barrier only where there is one.
	if (chain && P7::Tracking()) {
		const auto&                     shader  = *pair.programs[0];
		const auto&                     entries = OwnTable().entries[0];
		std::array<P7::ChainAccess, 16> accesses {};
		size_t                          count   = 0;
		bool                            unknown = shader.info.uses_dma || shader.table_plan.global_memory ||
		                                          shader.table_plan.dynamic_reads;
		for (size_t i = 0; i < entries.size() && i < shader.info.buffers.size(); ++i) {
			ShaderBufferResource descriptor;
			std::copy_n(entries[i].first.begin(), 4, descriptor.fields);
			const auto address = descriptor.Base48();
			const auto bytes   = descriptor.Stride() != 0 ? uint64_t {descriptor.Stride()} * descriptor.NumRecords()
			                                              : uint64_t {descriptor.NumRecords()};
			if (descriptor.Type() != 0 || address == 0 || bytes == 0) continue;
			if (count == accesses.size()) {
				unknown = true;
				break;
			}
			const auto& resource = shader.info.buffers[i];
			accesses[count++]    = {.begin  = address,
			                        .end    = address + bytes,
			                        .read   = resource.read,
			                        .write  = resource.written,
			                        .atomic = resource.atomic};
		}
		const auto hazard = P7::ChainStep(&buffer, continues_chain, indirect_args, accesses.data(), count, unknown);
		if (hazard != 0 && P7::ChainPrecise()) {
			VulkanMemoryBarrier hazard_barrier {}; // (the alias: <windows.h> defines MemoryBarrier)
			hazard_barrier.srcAccessMask = vk::AccessFlagBits::eShaderWrite;
			hazard_barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite |
			                               vk::AccessFlagBits::eIndirectCommandRead;
			vk_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eComputeShader,
			                          vk::PipelineStageFlagBits::eComputeShader | vk::PipelineStageFlagBits::eDrawIndirect,
			                          vk::DependencyFlags {}, 1, &hazard_barrier, 0, nullptr, 0, nullptr);
			P7::Add(P7::ChainBarriers);
		}
	}
	vk_buffer.bindPipeline(vk::PipelineBindPoint::eCompute, BindPipelineHandle(pipeline));
	if (indirect_args != 0) {
		vk::BufferMemoryBarrier args_barrier {};
		args_barrier.srcAccessMask       = vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eTransferWrite |
		                                   vk::AccessFlagBits::eMemoryWrite;
		args_barrier.dstAccessMask       = vk::AccessFlagBits::eIndirectCommandRead;
		args_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		args_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		args_barrier.buffer              = indirect_buffer;
		args_barrier.offset              = indirect_offset;
		args_barrier.size                = 3u * sizeof(uint32_t);
		// (KYTY_INDIRECT_ARGS_BARRIER=1: also within a chain of dispatches - a test of whether the arguments a dispatch
		// before wrote were read before they landed: the culling chain's GPU hangs, 10-13.)
		static const bool args_barrier_always = [] {
			const char* value = std::getenv("KYTY_INDIRECT_ARGS_BARRIER");
			return value != nullptr && value[0] == '1';
		}();
		// (p7, C1: also inside a chain, local/p7-compat.h; live.)
		const bool args_barrier_p7 = continues_chain && !args_barrier_always && P7::ArgsBarrierInChain();
		if (args_barrier_p7) P7::Add(P7::ArgsBarriers);
		if (!continues_chain || args_barrier_always || args_barrier_p7)
			vk_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eDrawIndirect,
			                          vk::DependencyFlags {}, 0, nullptr, 1, &args_barrier, 0, nullptr);
		vk_buffer.dispatchIndirect(indirect_buffer, indirect_offset);
		DeviceFault::NoteDispatch(m_context.GetCommandScheduler().CurrentTick(), program.shader_hash, 0, 0, 0, indirect_args);
	} else if (thread_dimensions) {
		// Thread counts: the groups that cover them, as the normal path's.
		const auto& r      = cs.cs_regs;
		const auto  groups = [](uint32_t threads, uint32_t size) { return (threads + std::max(size, 1u) - 1u) / std::max(size, 1u); };
		vk_buffer.dispatch(groups(groups_x, r.num_thread_x), groups(groups_y, r.num_thread_y), groups(groups_z, r.num_thread_z));
		DeviceFault::NoteDispatch(m_context.GetCommandScheduler().CurrentTick(), program.shader_hash,
		                          groups(groups_x, r.num_thread_x), groups(groups_y, r.num_thread_y),
		                          groups(groups_z, r.num_thread_z), 0);
	} else {
		vk_buffer.dispatch(groups_x, groups_y, groups_z);
		DeviceFault::NoteDispatch(m_context.GetCommandScheduler().CurrentTick(), program.shader_hash, groups_x, groups_y,
		                          groups_z, 0);
	}
	if (chain) buffer.ContinueComputeChain();
	else ShaderAccessBarrier(vk_buffer, vk::PipelineStageFlagBits::eComputeShader);
	m_context.GetCommandScheduler().CompleteDispatch();
	// (A later table draw binds its pipeline and set again: the graphics state is untouched.)
	LiveCounters::Add(LiveCounters::TableDispatches);
	RnFases::Marca(RnFases::Emitir); // (render-nativo F6e)
	RnFases::Tabla();
	return true;
}
// ---- (int-weave2-b3, docs §44) [MT-WEAVE] ----
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): weave-draw.inc (el set del worker: lo que ya probo el hilo GPU), // [MT-WEAVE]
// weave-recording.inc / weave-recording-api.inc (la reproduccion de una parte en el flujo del hilo GPU y // [MT-WEAVE]
// ResyncAfterSecondary, aqui mt/purgaDinamico.h). // [MT-WEAVE]
template RenderExecutor::TableResult RenderExecutor::TableDrawT<Mt::TablaPol::Politica::Worker>( // [MT-WEAVE]
    CommandBuffer&, TablePair&, TableVariant&, const NativeXprDrawState&, std::span<const uint64_t>, uint64_t, uint64_t, // [MT-WEAVE]
    vk::IndexType, const NativeXprDirectDraw*); // [MT-WEAVE]
// El set de un worker: solo uno que ya existe (pair.sets, bajo el CatalogRead del llamador, como TableTry con Role != 0), no // [MT-WEAVE]
// rechazado, con la tabla BDA de ahora y probado por la serie en ESTE fotograma sin registros desde entonces (la prueba del // [MT-WEAVE]
// executor principal, como la ruta Huecos::Set de TableValidateSet). Si no: hueco (la serie lo crea o lo valida en su sitio). // [MT-WEAVE]
RenderExecutor::TableImageSet* RenderExecutor::TableSetWeave(TablePair& pair) { // [MT-WEAVE]
	const auto& words = OwnTable().words; // [MT-WEAVE]
	auto*       set   = pair.last_set[Role()]; // [MT-WEAVE]
	if (set == nullptr || set->words != words) { // [MT-WEAVE]
		const auto found = pair.sets.find(XXH3_64bits(words.data(), words.size() * sizeof(uint32_t))); // [MT-WEAVE]
		set              = found != pair.sets.end() && found->second->words == words ? found->second.get() : nullptr; // [MT-WEAVE]
		if (set == nullptr) return Mt::Aparte::Nota(Mt::Aparte::HSet), nullptr; // [MT-WEAVE]
		pair.last_set[Role()] = set; // [MT-WEAVE] (la ranura de su rol)
	} // [MT-WEAVE]
	const auto frame = m_context.FrameNumber(); // [MT-WEAVE]
	if (set->refused || set->bda_generation != BufferCache::BdaTableGeneration() || // [MT-WEAVE]
	    std::atomic_ref<uint64_t>(set->validated_frame[0]).load(std::memory_order_acquire) != frame || // [MT-WEAVE]
	    std::atomic_ref<uint64_t>(set->resolution_epoch[0]).load(std::memory_order_acquire) != m_context.GetTextureCache().ResolutionEpoch()) // [MT-WEAVE]
		return Mt::Aparte::Nota(Mt::Aparte::HSet), nullptr; // [MT-WEAVE]
	if (set->used_frame.load(std::memory_order_relaxed) != frame) set->used_frame.store(frame, std::memory_order_relaxed); // [MT-WEAVE]
	return set; // [MT-WEAVE]
} // [MT-WEAVE]
RenderExecutor::TableResult RenderExecutor::TableDrawWeave(CommandBuffer& buffer, TablePair& pair, TableVariant& variant, // [MT-WEAVE]
                                                           const NativeXprDrawState& draw_state, std::span<const uint64_t> commands, // [MT-WEAVE]
                                                           uint64_t index_base, uint64_t index_bytes, vk::IndexType index_type, // [MT-WEAVE]
                                                           const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	if (m_weave_grab == nullptr) return Mt::Aparte::Nota(Mt::Aparte::HGrabacion), TableResult::Native; // [MT-WEAVE]
	auto&        bc     = m_context.GetBufferCache(); // [MT-WEAVE]
	const size_t notas0 = m_weave_trad1 != nullptr ? m_weave_trad1->v.size() : 0; // [MT-WEAVE]
	// La prueba de la llamada, ANTES de leer nada: registros de buferes y epoca de observacion del juego (la serie, en // [MT-WEAVE]
	// orden, exige las dos iguales: mismos buferes vivos y ninguna reescritura de paginas sucias -copias al anillo-). // [MT-WEAVE]
	// (y el tick del envio: el anillo del worker reutiliza su memoria al acabar ESE tick; reproducida en otro, ya no vale) // [MT-WEAVE]
	m_weave_grab->Acciona(Mt::Aparte::Accion::Prueba, bc.RegistrationEpoch(), PageManager::ObservationEpoch(), nullptr, m_context.GetCommandScheduler().CurrentTick()); // [MT-WEAVE]
	m_weave_copias.clear(); // [MT-WEAVE]
	TrustedDepth::t_capture.runs.clear(); // [MT-WEAVE]
	auto r = TableDrawT<Mt::TablaPol::Politica::Worker>(buffer, pair, variant, draw_state, commands, index_base, index_bytes, // [MT-WEAVE]
	                                                    index_type, direct); // [MT-WEAVE]
	// Cada rango que la draw lee (V# de sus bloques, indices, argumentos): su epoca de CPU AHORA (e1) y, en la serie, la // [MT-WEAVE]
	// misma y sin escritura de la GPU. Un rango sucio solo si el worker lo copio al anillo con esa misma epoca ANTES de la // [MT-WEAVE]
	// copia (si no, una escritura entre la copia y e1 no se veria). // [MT-WEAVE]
	const auto rango = [&](uint64_t dir, uint64_t tam, bool verificado = false) { // [MT-WEAVE]
		if (dir == 0 || tam == 0) return true; // [MT-WEAVE]
		const uint64_t e1 = bc.CpuModificationEpoch(dir, tam); // [MT-WEAVE]
		if (e1 == 0) return Mt::Aparte::Nota(Mt::Aparte::HEpoca), false; // [MT-WEAVE]
		if (bc.IsRegionGpuModified(dir, tam)) return Mt::Aparte::Nota(Mt::Aparte::HGpu), false; // [MT-WEAVE]
		if (!verificado && bc.IsRegionCpuModified(dir, tam)) { // [MT-WEAVE]
			bool copiado = false; // [MT-WEAVE]
			for (const auto& c: m_weave_copias) copiado |= dir >= c[0] && dir + tam <= c[0] + c[1] && c[2] == e1; // [MT-WEAVE]
			if (!copiado) return Mt::Aparte::Nota(Mt::Aparte::HSucio), false; // [MT-WEAVE]
		} // [MT-WEAVE]
		m_weave_grab->Acciona(Mt::Aparte::Accion::Rango, dir, tam, nullptr, e1); // [MT-WEAVE]
		return true; // [MT-WEAVE]
	}; // [MT-WEAVE]
	if (r == TableResult::Drawn && !m_weave_grab->Fallo()) { // [MT-WEAVE]
		bool ok = true; // [MT-WEAVE]
		if (m_weave_usos != nullptr) // [MT-WEAVE]
			for (const auto& u: *m_weave_usos) { // [MT-WEAVE]
				if (u.escrito) { ok = (Mt::Aparte::Nota(Mt::Aparte::HEscribe), false); break; } // [MT-WEAVE]
				if (!(ok = rango(u.address, u.size))) break; // [MT-WEAVE]
			} // [MT-WEAVE]
		// Las palabras que leyo la evaluacion de la tabla (sus runs): e1 primero y DESPUES se vuelven a leer y se comparan con // [MT-WEAVE]
		// los slots del bloque (como la prueba de bytes de trusted-depth): iguales -> lo usado es lo que hay a partir de e1. // [MT-WEAVE]
		if (ok) { // [MT-WEAVE]
			const auto&            tabla = OwnTable(); // [MT-WEAVE]
			NativeXprReader        lector(m_context.GetGpuResources()); // [MT-WEAVE]
			std::vector<uint32_t>& ahora = m_weave_palabras; // [MT-WEAVE]
			for (const auto& run: TrustedDepth::t_capture.runs) { // [MT-WEAVE]
				if (run.count == 0) continue; // [MT-WEAVE]
				const uint64_t tam = uint64_t {run.count} * 4u; // [MT-WEAVE]
				const uint64_t e1  = bc.CpuModificationEpoch(run.address, tam); // [MT-WEAVE]
				if (run.st > 1 || uint64_t {run.first} + run.count > tabla.blocks[run.st].size()) { ok = (Mt::Aparte::Nota(Mt::Aparte::HEvalua), false); break; } // [MT-WEAVE]
				ahora.resize(run.count); // [MT-WEAVE]
				lector.Read(run.address, run.count, ahora.data()); // [MT-WEAVE]
				if (std::memcmp(ahora.data(), tabla.blocks[run.st].data() + run.first, tam) != 0) { ok = (Mt::Aparte::Nota(Mt::Aparte::HEvalua), false); break; } // [MT-WEAVE]
				if (e1 == 0 || bc.IsRegionGpuModified(run.address, tam)) { ok = (Mt::Aparte::Nota(Mt::Aparte::HGpu), false); break; } // [MT-WEAVE]
				m_weave_grab->Acciona(Mt::Aparte::Accion::Rango, run.address, tam, nullptr, e1); // [MT-WEAVE]
			} // [MT-WEAVE]
		} // [MT-WEAVE]
		const bool indexed = direct == nullptr || direct->indexed; // [MT-WEAVE]
		if (ok && indexed) ok = rango(index_base != 0 ? index_base : direct != nullptr ? direct->index_address : 0, index_bytes); // [MT-WEAVE]
		for (size_t i = 0; ok && i < commands.size(); ++i) ok = rango(commands[i], sizeof(vk::DrawIndexedIndirectCommand)); // [MT-WEAVE]
		if (ok && direct != nullptr && (direct->gpu_args | direct->indirect_args) != 0) ok = rango(direct->gpu_args != 0 ? direct->gpu_args : direct->indirect_args, sizeof(vk::DrawIndirectCommand)); // [MT-WEAVE] (gpu_args: el del lector del weave)
		if (!ok) r = TableResult::Native; // [MT-WEAVE]
	} // [MT-WEAVE]
	TrustedDepth::t_capture.on = false; // [MT-WEAVE] (una salida antes de la evaluacion la dejaria puesta)
	if (r == TableResult::Drawn && !m_weave_grab->Fallo()) { // [MT-WEAVE]
		m_weave_grab->Parte(); // [MT-WEAVE]
		Mt::Aparte::Nota(Mt::Aparte::HResueltas); // [MT-WEAVE]
		return r; // [MT-WEAVE]
	} // [MT-WEAVE]
	if (m_weave_grab->Fallo()) Mt::Aparte::Nota(Mt::Aparte::HGrabacion); // [MT-WEAVE]
	m_weave_grab->Deshaz(); // [MT-WEAVE] (hueco: nada de esta llamada queda grabado; su cache de emision ya no es la del flujo)
	if (m_weave_trad1 != nullptr) m_weave_trad1->v.resize(notas0); // [MT-WEAVE] (sus notas trad1 tampoco)
	WeaveEmpiezaTramo(buffer); // [MT-WEAVE]
	TrustedDepth::t_capture.on = false; // [MT-WEAVE]
	return TableResult::Native; // [MT-WEAVE]
} // [MT-WEAVE]
// El IB o los argumentos de un worker, sin ObtainBuffer: escritos por la GPU -> hueco; limpios -> el bufer registrado del // [MT-WEAVE]
// indice sin cerrojo (LookupBufferMh: sellos por pagina del render); escritos por la CPU y pequenos -> copia a SU anillo con // [MT-WEAVE]
// la prueba de mt/copiaT.h (epoca de CPU y de observacion antes y despues de la copia, iguales). // [MT-WEAVE]
std::pair<Buffer*, uint64_t> RenderExecutor::WeaveObtiene(uint64_t address, uint64_t size) { // [MT-WEAVE]
	auto& bc = m_context.GetBufferCache(); // [MT-WEAVE]
	if (address == 0 || size == 0) return {nullptr, 0}; // [MT-WEAVE]
	if (bc.IsRegionGpuModified(address, size)) return Mt::Aparte::Nota(Mt::Aparte::HGpu), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	if (!bc.IsRegionCpuModified(address, size)) { // [MT-WEAVE]
		BufferCache::MhHit hit; // [MT-WEAVE]
		if (bc.LookupBufferMh(address, size, hit)) return {hit.buffer, hit.offset}; // [MT-WEAVE]
		return Mt::Aparte::Nota(Mt::Aparte::HIndices), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	} // [MT-WEAVE]
	if (m_weave_ring == nullptr || size > Mt::TablaPol::TopeAnillo) return Mt::Aparte::Nota(Mt::Aparte::HSucio), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	const uint64_t obs0 = PageManager::ObservationEpoch(), cpu0 = bc.CpuModificationEpoch(address, size); // [MT-WEAVE] (antes de la copia)
	if (cpu0 == 0) return Mt::Aparte::Nota(Mt::Aparte::HEpoca), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	auto [mapped, offset] = m_weave_ring->Map(size, 16, false); // [MT-WEAVE]
	if (mapped == nullptr) return Mt::TablaPol::Nota(Mt::TablaPol::AnilloLleno), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	if (!Libs::LibKernel::Memory::TryReadBackingToHost(address, mapped, size)) return Mt::Aparte::Nota(Mt::Aparte::HSucio), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	if (PageManager::ObservationEpoch() != obs0 || bc.CpuModificationEpoch(address, size) != cpu0) // [MT-WEAVE] (copia a medias)
		return Mt::Aparte::Nota(Mt::Aparte::HEpoca), std::pair<Buffer*, uint64_t> {nullptr, 0}; // [MT-WEAVE]
	m_weave_ring->Commit(); // [MT-WEAVE]
	m_weave_copias.push_back({address, size, cpu0}); // [MT-WEAVE]
	return {m_weave_ring, offset}; // [MT-WEAVE]
} // [MT-WEAVE]
// El worker, una draw del lector: la clave del estado de dibujo (como NativeXprStateKey, entera: la vista cambia de estado en // [MT-WEAVE]
// cada draw) y TableTry con la vista (Role != 0: lee el catalogo de la serie compartido; TableDraw -> TableDrawWeave). // [MT-WEAVE]
bool RenderExecutor::WeaveDrawTry(CommandBuffer& vista, std::span<const uint64_t> commands, uint64_t index_base, // [MT-WEAVE]
                                                         uint64_t index_bytes, vk::IndexType index_type, // [MT-WEAVE]
                                                         const NativeXprDirectDraw* direct) { // [MT-WEAVE]
	if (m_weave_grab == nullptr || m_native_xpr == nullptr || Role() == 0 || kyty_local_table_xpr_mode.load(std::memory_order_relaxed) == 0) // [MT-WEAVE] (int-compila1-fix: sin su cache de emision, hueco)
		return Mt::Aparte::Nota(Mt::Aparte::HGrabacion), false; // [MT-WEAVE]
	auto&       cache = *m_native_xpr; // [MT-WEAVE]
	const auto& ctx   = vista.GetRegisters(); // [MT-WEAVE]
	const auto& cfg   = vista.GetUserConfig(); // [MT-WEAVE]
	const auto& vs    = vista.GetShaders().GetVs(); // [MT-WEAVE]
	const auto& ps    = vista.GetShaders().GetPs(); // [MT-WEAVE]
	auto hash = XXH3_64bits_withSeed(&cfg, sizeof(cfg), XXH3_64bits(&ctx, sizeof(ctx))); // [MT-WEAVE] (NativeXprStateKey: cfg con la semilla del contexto)
	hash      = XXH3_64bits_withSeed(&vs.es_regs, sizeof(vs.es_regs), hash); // [MT-WEAVE]
	hash      = XXH3_64bits_withSeed(&vs.ls_regs, sizeof(vs.ls_regs), hash); // [MT-WEAVE]
	hash      = XXH3_64bits_withSeed(&vs.hs_regs, sizeof(vs.hs_regs), hash); // [MT-WEAVE]
	hash      = XXH3_64bits_withSeed(&vs.gs_regs, sizeof(vs.gs_regs), hash); // [MT-WEAVE]
	hash      = XXH3_64bits_withSeed(&ps.ps_regs, sizeof(ps.ps_regs), hash); // [MT-WEAVE]
	for (const auto* sgprs: {&vs.hs_user_sgpr, &vs.gs_user_sgpr, &ps.ps_user_sgpr}) { // [MT-WEAVE]
		hash = XXH3_64bits_withSeed(sgprs->type, sizeof(sgprs->type), hash); // [MT-WEAVE]
		hash = XXH3_64bits_withSeed(&sgprs->count, sizeof(sgprs->count), hash); // [MT-WEAVE]
	} // [MT-WEAVE]
	cache.state_key = hash, cache.state_key_valid = true; // [MT-WEAVE]
	return TableTryT<Mt::TablaPol::Politica::Worker>(vista, commands, index_base, index_bytes, index_type, direct) == TableResult::Drawn; // [MT-WEAVE]
} // [MT-WEAVE]
void RenderExecutor::WeaveEmpiezaTramo(CommandBuffer& buffer) { // [MT-WEAVE]
	buffer.InvalidateGraphicsState(); // [MT-WEAVE] (GraphicsGeneration: same_command false en su draw siguiente)
	if (m_native_xpr != nullptr) m_native_xpr->emit = {}; // [MT-WEAVE] (int-compila1-fix: nulo antes de WeaveHazWorker)
	auto& table = OwnTable(); // [MT-WEAVE]
	table.last_pair = nullptr, table.last_state = nullptr, table.last_set = nullptr; // [MT-WEAVE]
} // [MT-WEAVE]
// La accion del worker en su sitio del orden, como la serie la hace en TableDraw (misma rama, con SUS epocas de ahora). // [MT-WEAVE]
bool RenderExecutor::WeaveAplica(const Mt::Aparte::Orden<WeaveVk>& o, vk::CommandBuffer vk_buffer) { // [MT-WEAVE]
	using A         = Mt::Aparte::Accion; // [MT-WEAVE]
	const auto* ds  = static_cast<const NativeXprDrawState*>(o.dato); // [MT-WEAVE]
	switch (o.acc) { // [MT-WEAVE]
	case A::Transita: { // [MT-WEAVE]
		auto&      texture_cache = m_context.GetTextureCache(); // [MT-WEAVE]
		auto*      set           = reinterpret_cast<TableImageSet*>(o.y); // [MT-WEAVE]
		const auto images_epoch  = texture_cache.ImagesEpoch(); // [MT-WEAVE]
		if (ds->emitted_epoch != images_epoch && !NativeXprEmitTargets(*ds, vk_buffer)) return false; // [MT-WEAVE]
		if ((set->transit_epoch != images_epoch || set->transit_state != ds) && !TableTransit(*set, vk_buffer, ds)) return false; // [MT-WEAVE]
		ds->emitted_epoch = set->transit_epoch = texture_cache.ImagesEpoch(); // [MT-WEAVE]
		set->transit_state = ds; // [MT-WEAVE]
		return true; // [MT-WEAVE]
	} // [MT-WEAVE]
	case A::Comienza: m_context.GetCommandScheduler().BeginRendering(ds->rendering); return true; // [MT-WEAVE]
	case A::Prueba: // [MT-WEAVE] (al empezar la llamada: mismos buferes registrados, ninguna reescritura del juego)
		return m_context.GetBufferCache().RegistrationEpoch() == o.x && PageManager::ObservationEpoch() == o.y && m_context.GetCommandScheduler().CurrentTick() == o.z; // [MT-WEAVE]
	case A::Rango: { // [MT-WEAVE] (lo que la draw lee: misma epoca de CPU y sin escritura de la GPU desde el worker)
		auto& bc = m_context.GetBufferCache(); // [MT-WEAVE]
		return bc.CpuModificationEpoch(o.x, o.y) == o.z && !bc.IsRegionGpuModified(o.x, o.y); // [MT-WEAVE]
	} // [MT-WEAVE]
	case A::Dinamico: NativeXprEmitDynamic(*m_native_xpr, vk_buffer, *ds, o.x != 0); return true; // [MT-WEAVE]
	case A::Barrera: { // [MT-WEAVE]
		const CensoNativo::SBarrera censo_barrera; // [MT-WEAVE]
		m_context.GetCommandScheduler().EndRendering(); // [MT-WEAVE]
		ShaderWriteBarrier(vk_buffer, vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader); // [MT-WEAVE]
		return true; // [MT-WEAVE]
	} // [MT-WEAVE]
	default: return false; // [MT-WEAVE] (una accion que esta serie no sabe aplicar: se para ahi)
	} // [MT-WEAVE]
} // [MT-WEAVE]
namespace { // [MT-WEAVE]
struct WeavePurgaVk { // [MT-WEAVE] (mt/purgaDinamico.h sobre el primario: cada estado dinamico dos veces, A y B)
	vk::CommandBuffer c; // [MT-WEAVE]
	void Viewport(float f) const { const vk::Viewport v {0.0f, 0.0f, 1.0f + f, 1.0f + f, 0.0f, 1.0f}; c.setViewportWithCount(1, &v); } // [MT-WEAVE]
	void Scissor(int32_t k) const { const vk::Rect2D r {{0, 0}, {1u + static_cast<uint32_t>(k), 1u + static_cast<uint32_t>(k)}}; c.setScissorWithCount(1, &r); } // [MT-WEAVE]
	void LineWidth(float w) const { c.setLineWidth(w); } // [MT-WEAVE]
	void BlendConstants(float f) const { const float b[4] {f, f, f, f}; c.setBlendConstants(b); } // [MT-WEAVE]
	void DepthTest(bool b) const { c.setDepthTestEnable(b); } // [MT-WEAVE]
	void DepthWrite(bool b) const { c.setDepthWriteEnable(b); } // [MT-WEAVE]
	void DepthCompare(uint32_t o) const { c.setDepthCompareOp(static_cast<vk::CompareOp>(o)); } // [MT-WEAVE]
	void DepthBiasEnable(bool b) const { c.setDepthBiasEnable(b); } // [MT-WEAVE]
	void DepthBias(float f) const { c.setDepthBias(f, 0.0f, f); } // [MT-WEAVE]
	void StencilCompareMask(uint32_t m) const { c.setStencilCompareMask(vk::StencilFaceFlagBits::eFrontAndBack, m); } // [MT-WEAVE]
	void StencilWriteMask(uint32_t m) const { c.setStencilWriteMask(vk::StencilFaceFlagBits::eFrontAndBack, m); } // [MT-WEAVE]
	void StencilReference(uint32_t m) const { c.setStencilReference(vk::StencilFaceFlagBits::eFrontAndBack, m); } // [MT-WEAVE]
	void ColorWrite(uint32_t n, bool b) const { // [MT-WEAVE]
#if !defined(__APPLE__) // [MT-WEAVE]
		const vk::Bool32 v[8] {b, b, b, b, b, b, b, b}; // [MT-WEAVE]
		c.setColorWriteEnableEXT(n, v); // [MT-WEAVE]
#else // [MT-WEAVE]
		(void)n, (void)b; // [MT-WEAVE]
#endif // [MT-WEAVE]
	} // [MT-WEAVE]
}; // [MT-WEAVE]
} // namespace [MT-WEAVE]
uint32_t RenderExecutor::WeaveReproduce(const WeaveGrabacion& g, uint32_t ini, uint32_t fin, CommandBuffer& buffer, // [MT-WEAVE]
                                        const Mt::Trad1Dif::Notas* notas, bool (*antes_fn)(const void*, uint32_t), // [MT-WEAVE]
                                        const void* ctx) { // [MT-WEAVE]
	if (buffer.IsInvalid() || ini >= fin) return 0; // [MT-WEAVE]
	vk::CommandBuffer vk_buffer = buffer.Handle(); // [MT-WEAVE]
	const auto purga = [&](vk::CommandBuffer& c) { // [MT-WEAVE]
		const WeavePurgaVk p {c}; // [MT-WEAVE]
		Mt::PurgaDinamico::Purga(p, 8u); // [MT-WEAVE]
		buffer.InvalidateGraphicsState(); // [MT-WEAVE] (caches de emision de la serie: la draw siguiente liga todo otra vez)
		m_native_xpr->emit = {}; // [MT-WEAVE]
		auto& table = OwnTable(); // [MT-WEAVE]
		table.last_pair = nullptr, table.last_state = nullptr, table.last_set = nullptr; // [MT-WEAVE]
	}; // [MT-WEAVE]
	size_t nota = 0; // [MT-WEAVE]
	const auto antes = [&](uint32_t llamada) { // [MT-WEAVE] (sus notas trad1, en orden; las de llamadas anteriores ya se aplicaron)
		if (antes_fn != nullptr && !antes_fn(ctx, llamada)) return false; // [MT-WEAVE]
		if (notas == nullptr) return true; // [MT-WEAVE]
		while (nota < notas->v.size() && notas->v[nota].llamada < llamada) ++nota; // [MT-WEAVE]
		for (; nota < notas->v.size() && notas->v[nota].llamada == llamada; ++nota) // [MT-WEAVE]
			if (!WeaveAplicaTrad1(notas->v[nota])) return Mt::Trad1Dif::g_rechazadas.fetch_add(1, std::memory_order_relaxed), false; // [MT-WEAVE]
			else Mt::Trad1Dif::g_aplicadas.fetch_add(1, std::memory_order_relaxed); // [MT-WEAVE]
		return true; // [MT-WEAVE]
	}; // [MT-WEAVE]
	return g.Reproduce(ini, fin, vk_buffer, [&](const Mt::Aparte::Orden<WeaveVk>& o) { return WeaveAplica(o, vk_buffer); }, purga, antes); // [MT-WEAVE]
} // [MT-WEAVE]
