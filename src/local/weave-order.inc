// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Copyright de sus autores; se distribuye bajo GPL-2 (ver LICENSE).
// The weave on the GPU thread: CommandProcessor members at queue 0's top-level draw packets (weave.h). Included by
// graphicsRun.cpp under KYTY_LOCAL_VULKAN_RECORDING, after weave-reader.inc and before ProcessPm4.
//
// ProcessPm4's loop calls WeaveAt at each such packet while the weave runs on queue 0's processor
// (ProcessPm4Loop<true>, before the loop's own Scout::NoteDraw). With no parcel open, it passes the parcels it is past,
// posts its registers for the reader when the reader asked, and finds the parcel that starts at this packet. It opens a
// parcel whose worker is done (or, by its pace, done within Weave::WaitBudgetUs) when the parcel's start registers are
// its own and the executor's tests pass (RenderExecutor::WeaveOpen). Inside the open parcel each draw packet is the
// executor's turn (WeaveTurnAt): a part of a worker's strand spliced there, whose packets the GPU thread then skips,
// applying the register log's last write of each block (WeaveSkip); or the GPU thread's own draw, made today's way by
// the loop. The parcel closes at the first draw packet outside it, or when a handler's draw in it changed the
// registers.

namespace {

// The GPU thread's side of the order: the first published parcel it has not passed; after it sent the reader out of
// step, the reader's generation then, at or below which every parcel is passed unused; whether a parcel is open, and
// the open parcel (its serial, submission, buffer and packets); the packet a spliced part's draws are passed one by one
// up to (the register log off); a handler's draw in it that may have changed the registers, one being made (watched:
// WeaveYieldBegin), and the registers before that draw; a queue-0 DISPATCH_DIRECT's place and the write clock before
// it, the records' cursor, and the matched copies' write-clock windows an open passes over (the linear-copy records);
// the weave started, or stood down at its start; the submission queue 0's processor is in (the scout's numbering,
// WeaveSubmission), and that processor while the weave runs on it (null: none; ProcessPm4 tests it, one load). All of
// it the GPU thread's: there is one weave, on queue 0's one processor.
struct WeaveOrder {
	uint64_t                                   cursor = 0, distrust = 0, sequence = 0;
	bool                                       distrusting = false, open = false;
	uint64_t                                   open_serial = 0, open_sequence = 0;
	const uint32_t*                            open_base  = nullptr;
	const uint32_t*                            open_first = nullptr;
	const uint32_t*                            open_end   = nullptr;
	const uint32_t*                            skip_until = nullptr;
	bool                                       changed = false, yield = false;
	Weave::Registers                           before;
	const uint32_t*                            copy_base  = nullptr;
	uint32_t                                   copy_at    = 0;
	uint64_t                                   copy_clock = 0, copies_cursor = 0;
	std::vector<std::pair<uint64_t, uint64_t>> copies_passed;
	bool                                       started = false, failed = false;
	const CommandProcessor*                    turns = nullptr;
};
WeaveOrder g_weave_order;

// KYTY_WEAVE_DRAW_INDIRECT (live weave_draw_indirect; 1 with the weave): 1, in the weave's loop the GPU thread offers a
// DRAW_INDIRECT the normal path would draw from GPU-written arguments (TryGpuIndirectDraw's route) to the table path,
// which draws it by vkCmdDrawIndirect of its one 16-byte record (WeaveIndirectDraw, TableDraw); 2, the same with the
// record's buffer and offset checked against a fresh lookup at every such draw (a difference counted, that draw the
// normal way). The packet stays an ender for the reader: workers never make it.
static std::atomic<int64_t>& WeaveDrawIndirectSwitch() {
	static auto& value = LiveSwitch::FindBase("weave_draw_indirect");
	return value;
}

[[nodiscard]] int64_t WeaveNowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
	    .count();
}

// The reader's registers no longer trusted (a parcel's start registers not the GPU thread's, or a handler's draw in an
// open parcel changed them): the parcels it cut before its next sync, from the same registers, are passed unused, and
// it goes out of step.
void WeaveOutOfStep() {
	auto& order       = g_weave_order;
	order.distrust    = g_weave->generation.load(std::memory_order_acquire);
	order.distrusting = true;
	g_weave->force_out.fetch_add(1, std::memory_order_release);
	Weave::WakeReader();
}

// A parcel a worker is still on (Taken): waited for only when its pace so far (the time since it took the parcel over
// the dwords it has reached) says it is done within Weave::WaitBudgetUs, and at most that long. Its state then.
[[nodiscard]] uint32_t WeaveWait(const Weave::Parcel& parcel) {
	constexpr int64_t budget_ns = int64_t {Weave::WaitBudgetUs} * 1000;
	const auto        now       = WeaveNowNs();
	const auto        words     = std::max<uint64_t>(static_cast<uint64_t>(parcel.end - parcel.first), 1u);
	const auto        done      = std::min(parcel.progress.load(std::memory_order_relaxed), words);
	const auto        elapsed   = std::max<int64_t>(now - parcel.taken_ns.load(std::memory_order_relaxed), 0);
	if (done == 0 || static_cast<double>(elapsed) * static_cast<double>(words - done) / static_cast<double>(done) >
	                     static_cast<double>(budget_ns))
		return Weave::Parcel::Taken;
	uint32_t state = Weave::Parcel::Taken;
	for (const auto deadline = now + budget_ns;
	     (state = parcel.state.load(std::memory_order_acquire)) == Weave::Parcel::Taken && WeaveNowNs() < deadline;)
		_mm_pause();
	return state;
}

} // namespace

// The weave's register image of this processor, taken, applied and compared whole (the HW structs' defaulted
// operator==, never a byte compare: their padding is not theirs). Left out, as no packet of a parcel writes them: the
// CE/DE counters and the constant RAM (the constant engine's packets and a submission's slices), the flip and the
// submit id (set per submission), the synthetic occlusion counter (EVENT_WRITE's), the draw-run skip (the GPU thread's
// skip clears it).
void CommandProcessor::WeaveSnapshot(Weave::Registers& out) const {
	out.ctx            = m_ctx;
	out.saved_ctx      = m_saved_ctx;
	out.pushed         = m_context_state_pushed;
	out.ucfg           = m_ucfg;
	out.sh             = m_sh_ctx;
	out.marker         = m_user_data_marker;
	out.index_type     = m_index_type_and_size;
	out.index_size     = m_index_buffer_size;
	out.index_base     = m_index_base_addr;
	out.draw_args      = m_draw_indirect_args_base_addr;
	out.dispatch_args  = m_dispatch_indirect_args_base_addr;
	out.num_instances  = m_num_instances;
	out.predicate_skip = m_predicate_skip;
}

void CommandProcessor::WeaveRestore(const Weave::Registers& in) {
	m_ctx                              = in.ctx;
	m_saved_ctx                        = in.saved_ctx;
	m_context_state_pushed             = in.pushed;
	m_ucfg                             = in.ucfg;
	m_sh_ctx                           = in.sh;
	m_user_data_marker                 = in.marker;
	m_index_type_and_size              = in.index_type;
	m_index_buffer_size                = in.index_size;
	m_index_base_addr                  = in.index_base;
	m_draw_indirect_args_base_addr     = in.draw_args;
	m_dispatch_indirect_args_base_addr = in.dispatch_args;
	m_num_instances                    = in.num_instances;
	m_predicate_skip                   = in.predicate_skip;
}

// WeaveSame's compare of a large part: == answered by its bytes first, by its members only where the bytes differ (a
// member, a padding byte, +0 against -0). Equal bytes are equal members in HW::UserConfig and HW::Shader: every member
// there, through its nested structs, is an integer, a bool, an enum or an array of them, and every operator== in
// hardwareContext.h is defaulted. In HW::Context too, but for its floats, where a NaN is unequal to itself: a context of
// equal bytes is equal when none of them is a NaN (WeaveNoNan, which a float member added to the context joins).
template <typename Part>
[[nodiscard]] static bool WeaveSamePart(const Part& a, const Part& b) {
	return std::memcmp(&a, &b, sizeof(Part)) == 0 || a == b;
}

// None of the context's 145 floats is a NaN: the line width, the depth clear value and bounds, the blend colour, the
// polygon offset, the guard bands and the 16 viewports' scales, offsets and depth ranges.
[[nodiscard]] static bool WeaveNoNan(const HW::Context& ctx) {
	uint32_t nan = 0; // (a NaN's bits, the sign left out, are above infinity's)
	const auto note = [&nan](float value) {
		nan |= static_cast<uint32_t>((std::bit_cast<uint32_t>(value) & 0x7fffffffu) > 0x7f800000u);
	};
	note(ctx.GetLineWidth());
	note(ctx.GetDepthClearValue());
	note(ctx.GetDepthBoundsMin());
	note(ctx.GetDepthBoundsMax());
	const auto& blend = ctx.GetBlendColor();
	for (const float value: {blend.red, blend.green, blend.blue, blend.alpha}) note(value);
	const auto& poly = ctx.GetPolyOffset();
	for (const float value: {poly.clamp, poly.front_scale, poly.front_offset, poly.back_scale, poly.back_offset}) note(value);
	const auto& screen = ctx.GetScreenViewport();
	for (const float value: {screen.guard_band_horz_clip, screen.guard_band_vert_clip, screen.guard_band_horz_discard,
	                         screen.guard_band_vert_discard})
		note(value);
	for (const auto& v: screen.viewports)
		for (const float value: {v.zmin, v.zmax, v.xscale, v.xoffset, v.yscale, v.yoffset, v.zscale, v.zoffset}) note(value);
	return nan == 0;
}

[[nodiscard]] static bool WeaveSameContext(const HW::Context& a, const HW::Context& b) {
	return std::memcmp(&a, &b, sizeof(HW::Context)) == 0 ? WeaveNoNan(a) : a == b;
}

// ([weave-desconfia]) Que parte del registro difiere en un rechazo de registros. Solo en el camino del fallo.
template <typename Part>
[[nodiscard]] static int64_t WeavePrimerDw(const Part& a, const Part& b) {
	const auto* x = reinterpret_cast<const uint32_t*>(&a);
	const auto* y = reinterpret_cast<const uint32_t*>(&b);
	for (size_t i = 0; i < sizeof(Part) / 4; ++i)
		if (x[i] != y[i]) return static_cast<int64_t>(i);
	return -1;
}
// ([weave-desconfia] ampliada) Histograma por campo+escritor y unos ejemplos con valores, por ventana de 5 s
// (WeaveLiveLine los imprime y vacia). Solo en el camino del rechazo de registros: nada con todo bien ni con KYTY_WEAVE
// apagado. Lo llena el hilo de la GPU; el mutex por si la linea se imprime en otro.
namespace {
struct WeaveDesDetalle {
	std::mutex                                m;
	std::unordered_map<std::string, uint64_t> histo;
	std::vector<std::string>                  ejemplos;
};
WeaveDesDetalle& WeaveDes() {
	static WeaveDesDetalle d;
	return d;
}
constexpr size_t WeaveDesEjemplos = 8;
// El envio de la parcela rechazada (direcciones del juego), para situar al ultimo escritor (WeaveCuentaDistinto).
uint64_t t_des_guest = 0, t_des_end = 0;
// El escritor de un registro SH (o el mas reciente de un rango [desde, hasta)) en el hilo de la GPU, en texto.
std::string WeaveDesEscritor(const void* cp, uint32_t desde, uint32_t hasta, uint32_t* reg) {
	const Weave::EscritorSh* mejor = nullptr;
	for (uint32_t o = desde; o < hasta && o < Weave::EscritorShRegs && Weave::g_escritor_sh != nullptr; ++o) {
		const auto& e = Weave::g_escritor_sh[o];
		if (e.tipo != Weave::Escritor::Ninguno && (mejor == nullptr || e.orden > mejor->orden)) {
			mejor = &e;
			if (reg != nullptr) *reg = o;
		}
	}
	char t[200];
	if (mejor == nullptr) return "sin-escritor";
	const char* otro = mejor->cp != cp ? " (otro procesador)" : "";
	// (Donde esta su paquete: dentro del envio de la parcela, o fuera: otro envio, un IB o la copia de sh-rapido.)
	char donde[64];
	if (mejor->paquete >= t_des_guest && mejor->paquete < t_des_end)
		std::snprintf(donde, sizeof(donde), " [envio dw %llu]", static_cast<unsigned long long>((mejor->paquete - t_des_guest) / 4));
	else
		std::snprintf(donde, sizeof(donde), " [fuera del envio]");
	if (mejor->tipo == Weave::Escritor::Directo)
		std::snprintf(t, sizeof(t), "SET_SH_REG directo@0x%llx%s%s", static_cast<unsigned long long>(mejor->paquete), donde, otro);
	else
		std::snprintf(t, sizeof(t), "tabla-Sh 0x%llx@0x%llx%s%s", static_cast<unsigned long long>(mejor->tabla),
		              static_cast<unsigned long long>(mejor->paquete), donde, otro);
	return t;
}
const char* WeaveDesTipo(const void* cp, uint32_t desde, uint32_t hasta) {
	const Weave::EscritorSh* mejor = nullptr;
	for (uint32_t o = desde; o < hasta && o < Weave::EscritorShRegs && Weave::g_escritor_sh != nullptr; ++o) {
		const auto& e = Weave::g_escritor_sh[o];
		if (e.tipo != Weave::Escritor::Ninguno && (mejor == nullptr || e.orden > mejor->orden)) mejor = &e;
	}
	if (mejor == nullptr) return "sin-escritor";
	if (mejor->cp != cp) return mejor->tipo == Weave::Escritor::Directo ? "directo(otro-cp)" : "tabla-Sh(otro-cp)";
	return mejor->tipo == Weave::Escritor::Directo ? "directo" : "tabla-Sh";
}
void WeaveDesAnota(const std::string& clave, const char* ejemplo) {
	auto&                       d = WeaveDes();
	std::lock_guard<std::mutex> lock(d.m);
	++d.histo[clave];
	if (d.ejemplos.size() < WeaveDesEjemplos) d.ejemplos.emplace_back(ejemplo);
}
} // namespace

// Un campo SH distinto: su registro (dword dentro del campo -> registro, en los user data), el ultimo escritor en el
// hilo de la GPU y los valores del lector y del hilo de la GPU en el primer dword distinto.
static void WeaveDesCampoSh(const void* cp, const char* nombre, const void* gpu, const void* lector, size_t bytes) {
	const auto* g = static_cast<const uint32_t*>(gpu);
	const auto* l = static_cast<const uint32_t*>(lector);
	size_t      k = 0;
	while (k < bytes / 4 && g[k] == l[k]) ++k;
	const uint32_t vg = k < bytes / 4 ? g[k] : 0, vl = k < bytes / 4 ? l[k] : 0;
	const std::string_view n {nombre};
	// (Rango de registros SH de cada campo; en los user data, el dword k de value[] es el registro base + k.)
	uint32_t    desde = 0, hasta = 0, base_ud = UINT32_MAX;
	const char* reg   = "?";
	if (n == "m_ps.ps_user_sgpr") base_ud = Pm4::SPI_SHADER_USER_DATA_PS_0, reg = "SPI_SHADER_USER_DATA_PS_";
	else if (n == "m_cs.cs_user_sgpr") base_ud = Pm4::COMPUTE_USER_DATA_0, reg = "COMPUTE_USER_DATA_";
	else if (n == "m_vs.gs_user_sgpr") base_ud = Pm4::SPI_SHADER_USER_DATA_GS_0, reg = "SPI_SHADER_USER_DATA_GS_";
	else if (n == "m_vs.hs_user_sgpr") base_ud = Pm4::SPI_SHADER_USER_DATA_HS_0, reg = "SPI_SHADER_USER_DATA_HS_";
	else if (n == "m_cs.cs_regs") desde = 0x200, hasta = Pm4::COMPUTE_USER_DATA_0, reg = "COMPUTE_* (PGM/RSRC/NUM_THREAD)";
	else if (n == "m_ps.ps_regs") desde = 0x0, hasta = Pm4::SPI_SHADER_USER_DATA_PS_0, reg = "SPI_SHADER_*_PS";
	else if (n == "m_vs.gs_regs") desde = 0x80, hasta = Pm4::SPI_SHADER_USER_DATA_GS_0, reg = "SPI_SHADER_*_GS";
	else if (n == "m_vs.hs_regs") desde = 0x100, hasta = Pm4::SPI_SHADER_USER_DATA_HS_0, reg = "SPI_SHADER_*_HS";
	else if (n == "m_vs.start_instance_user_sgpr") reg = "start-instance (lo pone el draw)";
	char        ejemplo[512];
	std::string clave {nombre};
	constexpr size_t tipo_dw = offsetof(HW::UserSgprInfo, type) / 4, count_dw = offsetof(HW::UserSgprInfo, count) / 4;
	if (base_ud != UINT32_MAX) {
		const bool en_valor = k < HW::UserSgprInfo::SGPRS_MAX;
		const char* parte   = en_valor ? "valor" : k < count_dw ? "tipo" : "count";
		const uint32_t idx  = en_valor ? static_cast<uint32_t>(k) : k < count_dw ? static_cast<uint32_t>((k - tipo_dw) * 4u / sizeof(HW::UserSgprType)) : 0u;
		const uint32_t o    = base_ud + idx;
		const auto     esc  = WeaveDesEscritor(cp, o, o + 1, nullptr);
		clave += std::string(" ") + parte + " | " + WeaveDesTipo(cp, o, o + 1);
		std::snprintf(ejemplo, sizeof(ejemplo), "%s %s%u (%s, reg SH 0x%03x): lector 0x%08x gpu 0x%08x | ultimo escritor (GPU): %s",
		              nombre, reg, idx, parte, o, vl, vg, esc.c_str());
	} else if (hasta > desde) {
		uint32_t   r   = 0;
		const auto esc = WeaveDesEscritor(cp, desde, hasta, &r);
		clave += std::string(" | ") + WeaveDesTipo(cp, desde, hasta);
		std::snprintf(ejemplo, sizeof(ejemplo), "%s %s dword %zu: lector 0x%08x gpu 0x%08x | ultimo escritor del rango (GPU, reg SH 0x%03x): %s",
		              nombre, reg, k, vl, vg, r, esc.c_str());
	} else {
		clave += " | sin-rango";
		std::snprintf(ejemplo, sizeof(ejemplo), "%s %s dword %zu: lector 0x%08x gpu 0x%08x", nombre, reg, k, vl, vg);
	}
	WeaveDesAnota(clave, ejemplo);
}

void CommandProcessor::WeaveCuentaDistinto(const Weave::Registers& in, const Weave::Parcel& parcel) const {
	using D = Weave::DesWhy;
	Weave::Cuenta(Weave::g_des_why, D::Registros);
	if (m_index_type_and_size != in.index_type || m_index_buffer_size != in.index_size || m_index_base_addr != in.index_base)
		Weave::Cuenta(Weave::g_des_why, D::Indice);
	if (m_draw_indirect_args_base_addr != in.draw_args || m_dispatch_indirect_args_base_addr != in.dispatch_args) {
		Weave::Cuenta(Weave::g_des_why, D::Args);
		// ([weave-desconfia] args) Donde puso cada uno su ultimo SET_BASE: direccion del juego y dword dentro del envio de
		// la parcela (fuera: otro envio o un IB). El lector lee una copia; su paquete se nombra por la direccion del juego.
		const auto  guest = reinterpret_cast<uint64_t>(parcel.guest), end = reinterpret_cast<uint64_t>(parcel.end);
		const auto  dw    = [&](uint64_t a) { return a >= guest && a < end ? static_cast<long long>((a - guest) / 4) : -1LL; };
		const uint64_t lec = parcel.set_base_at, gpu = Weave::t_set_base_at;
		char ejemplo[512];
		std::snprintf(ejemplo, sizeof(ejemplo),
		              "args: draw lector 0x%llx gpu 0x%llx, dispatch lector 0x%llx gpu 0x%llx | ultimo SET_BASE: lector 0x%llx "
		              "(dw %lld del envio) gpu 0x%llx (dw %lld) | primer draw de la parcela: dw %lld (envio %llu)",
		              static_cast<unsigned long long>(in.draw_args), static_cast<unsigned long long>(m_draw_indirect_args_base_addr),
		              static_cast<unsigned long long>(in.dispatch_args),
		              static_cast<unsigned long long>(m_dispatch_indirect_args_base_addr), static_cast<unsigned long long>(lec),
		              dw(lec), static_cast<unsigned long long>(gpu), dw(gpu), dw(reinterpret_cast<uint64_t>(parcel.first)),
		              static_cast<unsigned long long>(parcel.sequence));
		const char* donde = lec == 0 ? "lector-sin-SET_BASE(sync)" : lec == gpu ? "mismo-SET_BASE" : dw(gpu) < 0 ? "gpu-fuera-del-envio" : "otro-SET_BASE";
		WeaveDesAnota(std::string("args | ") + donde, ejemplo);
	}
	if (m_num_instances != in.num_instances) Weave::Cuenta(Weave::g_des_why, D::Instancias);
	if (m_user_data_marker != in.marker) Weave::Cuenta(Weave::g_des_why, D::Marca);
	if (m_predicate_skip != in.predicate_skip) Weave::Cuenta(Weave::g_des_why, D::Predicado);
	if (m_context_state_pushed != in.pushed) Weave::Cuenta(Weave::g_des_why, D::Pila);
	if (!WeaveSamePart(m_sh_ctx, in.sh)) {
		Weave::Cuenta(Weave::g_des_why, D::Sh);
		t_des_guest = reinterpret_cast<uint64_t>(parcel.guest), t_des_end = reinterpret_cast<uint64_t>(parcel.end);
		Weave::g_des_sh_dw.store(WeavePrimerDw(m_sh_ctx, in.sh), std::memory_order_relaxed);
		m_sh_ctx.DiffCampos(in.sh, [this](const char* nombre, const void* gpu, const void* lector, size_t bytes) {
			WeaveDesCampoSh(this, nombre, gpu, lector, bytes);
		});
	}
	if (!WeaveSamePart(m_ucfg, in.ucfg)) Weave::Cuenta(Weave::g_des_why, D::Ucfg);
	if (!WeaveSameContext(m_ctx, in.ctx)) {
		Weave::Cuenta(Weave::g_des_why, D::Ctx);
		Weave::g_des_ctx_dw.store(WeavePrimerDw(m_ctx, in.ctx), std::memory_order_relaxed);
	}
	if (!WeaveSameContext(m_saved_ctx, in.saved_ctx)) Weave::Cuenta(Weave::g_des_why, D::CtxGuardado);
}

bool CommandProcessor::WeaveSame(const Weave::Registers& in) const {
	return m_index_type_and_size == in.index_type && m_index_buffer_size == in.index_size &&
	       m_index_base_addr == in.index_base && m_draw_indirect_args_base_addr == in.draw_args &&
	       m_dispatch_indirect_args_base_addr == in.dispatch_args && m_num_instances == in.num_instances &&
	       m_user_data_marker == in.marker && m_predicate_skip == in.predicate_skip &&
	       m_context_state_pushed == in.pushed && WeaveSamePart(m_sh_ctx, in.sh) && WeaveSamePart(m_ucfg, in.ucfg) &&
	       WeaveSameContext(m_ctx, in.ctx) && WeaveSameContext(m_saved_ctx, in.saved_ctx);
}

// The log's blocks [begin, end) written into a register image's parts, but a block written again before `end`
// (block_next). True: the scalars' block was among them (in `scalars`).
static bool WeaveLogPut(const Weave::RegisterLog& log, uint32_t begin, uint32_t end, HW::Context& ctx,
                        HW::UserConfig& ucfg, HW::Shader& sh, WeaveScalars& scalars) {
	constexpr uint32_t block = Weave::LogBlockBytes;
	// (A block into one object of the image, `size` bytes: what of it lies inside the object.)
	const auto put = [&](void* live, uint32_t offset, uint32_t size, const uint8_t* bytes) {
		std::memcpy(static_cast<uint8_t*>(live) + offset, bytes, std::min(block, size - offset));
	};
	bool scalars_set = false;
	for (auto k = begin; k < end; ++k) {
		if (log.block_next[k] < end) continue;
		const uint32_t at    = log.block_ids[k] * block;
		const auto*    bytes = log.block_bytes.data() + size_t {k} * block;
		if (at < WeaveLogUcfg) {
			put(&ctx, at, sizeof(ctx), bytes);
		} else if (at < WeaveLogSh) {
			put(&ucfg, at - WeaveLogUcfg, sizeof(ucfg), bytes);
		} else if (at < WeaveLogScalars) {
			put(&sh, at - WeaveLogSh, sizeof(sh), bytes);
		} else {
			std::memcpy(&scalars, bytes, sizeof(scalars));
			scalars_set = true;
		}
	}
	return scalars_set;
}

// The narrow walk test, which the executor's turn asks before it splices a strand that follows a hole, or a part of one
// reached past its first draw (RenderExecutor::WeaveTurnAt): the GPU thread's registers now against the worker's
// before made draw `index`, whole. A block a draw reads but no packet of the part writes may differ too, so the test is
// not the blocks the log writes. At the strand's first draw (`index` == `first`) the worker's are the strand's start
// image; past it, that image with the register log's blocks of the strand's draws up to `index`, which hold the
// registers at each one's end (its own draw packets set only the start-instance SGPR, which a draw packet sets anew:
// it is taken as the GPU thread's). With no log, a late part is not spliced.
bool CommandProcessor::WeaveSameOf(const void* processor, const Weave::Registers& start, const Weave::RegisterLog& log,
                                   uint32_t first, uint32_t index) {
	const auto& cp = *static_cast<const CommandProcessor*>(processor);
	if (index == first) return cp.WeaveSame(start);
	if (!log.on || index < first || index >= log.draws.size()) return false;
	thread_local Weave::Registers worker;
	worker = start;
	WeaveScalars scalars {.marker        = static_cast<uint32_t>(worker.marker),
	                      .index_type    = worker.index_type,
	                      .index_size    = worker.index_size,
	                      .num_instances = worker.num_instances,
	                      .index_base    = worker.index_base,
	                      .draw_args     = worker.draw_args,
	                      .dispatch_args = worker.dispatch_args};
	if (WeaveLogPut(log, first == 0 ? 0u : log.draws[first - 1].blocks_end, log.draws[index].blocks_end, worker.ctx,
	                worker.ucfg, worker.sh, scalars)) {
		worker.marker        = static_cast<HW::UserSgprType>(scalars.marker);
		worker.index_type    = scalars.index_type;
		worker.index_size    = scalars.index_size;
		worker.num_instances = scalars.num_instances;
		worker.index_base    = scalars.index_base;
		worker.draw_args     = scalars.draw_args;
		worker.dispatch_args = scalars.dispatch_args;
	}
	worker.sh.SetStartInstanceUserSgpr(cp.m_sh_ctx.GetVs().start_instance_user_sgpr);
	return cp.WeaveSame(worker);
}

namespace {

// The linear-copy records WeaveCopiesStart made, freed (weave-copies.inc).
void WeaveCopiesForget();

} // namespace

// A live switch's start line (WeaveStart), as the register log's: its value, and whether it is the default (its
// variable unset and no live `set` to another value before the start).
static void WeaveSwitchLine(const char* variable, const char* name, const char* what) {
	const char*   env = std::getenv(variable);
	const int64_t now = LiveSwitch::FindBase(name).load(std::memory_order_relaxed);
	std::printf("Weave: %s=%lld%s; %s\n", variable, static_cast<long long>(now),
	            (env == nullptr || *env == '\0') && now == LiveSwitch::BaseDefault(name) ? " (the default)" : "", what);
	std::fflush(stdout);
}

// The GPU thread, at queue 0's first top-level draw packet woven: the reader's and the workers' processors, the
// executor's state for them, the linear-copy records, and the threads. Once; false: the weave stood down (each reason
// says so in one line, Weave::Start), and the run goes on in mode 0 as if it had never been asked (`undo`).
bool CommandProcessor::WeaveStart() {
	auto& order = g_weave_order;
	if (order.started || order.failed) return order.started;
	order.failed        = true; // (until it has started: never tried again)
	const auto workers  = Weave::Workers();
	auto&      executor = m_renderer.GetRenderExecutor();
	// A start that failed frees what was made for it. No weave thread runs (none started, or Weave::Start joined them)
	// and no parcel was opened, so it goes in the reverse order: the linear-copy records, the reader's and the
	// workers' processors, the executor's views and rings (Weave::Start's runtime stays, as it was made to). Then the
	// switch is 0 and the GPU thread's core is given back if only the weave kept it (Weave::StartFailed).
	const auto undo = [&executor] {
		WeaveCopiesForget();
		delete std::exchange(g_weave, nullptr);
		executor.WeaveForget();
		Weave::StartFailed();
	};
	CheckBuffer();
	if (workers == 0 || !executor.WeaveStart(workers, this, &CommandProcessor::WeaveSameOf)) {
		undo(); // (stood down: Enabled() false from here on)
		return false;
	}
	auto* weave     = new WeaveCp;
	weave->executor = &executor;
	weave->reader   = std::make_unique<CommandProcessor>(m_renderer, m_interrupt_event_id);
	for (uint32_t i = 0; i < workers && i < Weave::MaxWorkers; ++i)
		weave->workers[i] = std::make_unique<CommandProcessor>(m_renderer, m_interrupt_event_id);
	weave->gpu_sequence.store(g_weave_order.sequence, std::memory_order_relaxed);
	g_weave = weave;
	WeaveCopiesStart(); // (before the reader and the workers start)
	if (!Weave::Start({.read    = &CommandProcessor::WeaveRead,
	                   .make    = &CommandProcessor::WeaveMake,
	                   .release = &CommandProcessor::WeaveRelease})) {
		undo();
		return false;
	}
	order.started = true;
	order.failed  = false;
#if !defined(_WIN32)
	WeaveReadsLine();
#endif
	WeaveLogBlocksLine();
	WeaveTurnNotesLine(RenderExecutor::WeaveTurnNotes());
	WeavePageChainsLine(RenderExecutor::WeavePageChains());
	std::printf("Weave: KYTY_WEAVE_TOUCH_ONCE=%lld; =1 marks each buffer of a parcel used once\n",
	            static_cast<long long>(LiveSwitch::FindBase("weave_touch_once").load(std::memory_order_relaxed)));
	std::printf("Weave: KYTY_WEAVE_REGION_EPOCHS=%lld; =1 reads each tracker region's CPU epoch once a strand test\n",
	            static_cast<long long>(LiveSwitch::FindBase("weave_region_epochs").load(std::memory_order_relaxed)));
	WeaveSwitchLine("KYTY_WEAVE_TURN_CUTS", "weave_turn_cuts",
	                "bits: 1 slabs reclaimed less often, 2 a worker's list of CPU-index draws, 4 firsts marked, "
	                "8 a part's counts tallied");
	WeaveSwitchLine("KYTY_WEAVE_TURN_LISTS", "weave_turn_lists",
	                "=2 a marked part's layouts walk the worker's events (with KYTY_WEAVE_TURN_CUTS bit 4), =4 the events "
	                "compared with the marks and today's loop run");
	WeaveSwitchLine("KYTY_WEAVE_CONTRACT", "weave_contract",
	                "=1 a strand's layouts placed at the turn only where its draws bring a new image range (no target or "
	                "transit needs), =2 those marks verified against today's placements, =3 the verify with planted moves");
	WeaveSwitchLine("KYTY_WEAVE_DRAW_INDIRECT", "weave_draw_indirect",
	                "=1 the GPU thread's DRAW_INDIRECT of GPU-written arguments a table draw, =2 its record's buffer "
	                "checked");
	WeaveSwitchLine("KYTY_WEAVE_LEAN_MAKE", "weave_lean_make",
	                "=bits a worker's make leaner: 1 the parcel end's lists deduplicated by hash before the sort, 4 "
	                "the draw-state key from the observer's changes, 8 with 4 both keys compared");
	return true;
}

uint32_t CommandProcessor::WeaveIndirectDraw(std::span<const uint32_t> packet) {
	// (Traslado: este emulador ya da el DRAW_INDIRECT a la tabla en su propio bucle, con o sin weave
	// (TryNativeIndirectDraw, KYTY_INDIRECT_TABLA, con sus guardas: decals, SkipShader, RnEscena, Render1 y su HUD sin
	// el escalado de salida del fork). El weave usa esa misma ruta: un solo camino, el mismo resultado.)
	const uint32_t taken = TryNativeIndirectDraw(packet);
	LiveCounters::Add(taken != 0 ? LiveCounters::WeaveIndirectTables : LiveCounters::WeaveIndirectRefused);
	return taken;
}

static void WeaveLiveLine(); // (abajo, antes de WeaveAt)

void CommandProcessor::WeaveSubmission(uint64_t sequence) {
	// (Queue 0's other submissions, a flip preparation's: not the reader's, their draws made today's way.)
	if (sequence == 0) {
		g_weave_order.turns = nullptr;
		return;
	}
	g_weave_order.sequence = sequence;
	WeaveLiveLine(); // (int-traslado-worker: la linea [weave] cada 5 s)
	// One parallel path at a time: while KYTY_SPECULATE is 4 the weave stays paused (the GPU thread paused it at the
	// live change, before any other packet or guest command: WeaveModeChanged; here a no-op then), and it resumes at
	// the first submission back in mode 0.
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) {
		if (g_weave_order.started && Weave::Active()) WeavePause();
		g_weave_order.turns = nullptr;
		return;
	}
	if (g_weave_order.failed) {
		g_weave_order.turns = nullptr;
		return;
	}
	if (g_weave_order.started) {
		g_weave->gpu_sequence.store(sequence, std::memory_order_release);
		if (!Weave::Active()) {
			// (Back from mode 4: the registers the reader went on with are the stream's no longer.)
			Weave::Resume();
			WeaveOutOfStep();
		}
		// (KYTY_WEAVE_TURN_CUTS bit 1: the draw packets reclaim only now and then; each submission reclaims.)
		if ((Weave::TurnCuts() & 1u) != 0) g_weave->executor->WeaveReclaim();
	}
	g_weave_order.turns = this;
}

// ThreadRun, at the top of its loop, right after a live change set KYTY_SPECULATE to 4 (no queue-0 submission is
// started then: the change waits until none is). Mode 4's threads, started by the change, only read until the GPU
// thread runs; the weave pauses here first, so the GPU thread runs no packet or guest command while a worker may be
// inside a draw.
void CommandProcessor::WeaveModeChanged() {
	if (g_weave_order.started && Weave::Active()) WeavePause();
}

// The open parcel closed with the tick of now, then every parcel dropped and released, the workers outside every draw
// and idle (Weave::Pause); the ones published are passed with it. Only between queue 0's submissions, before the
// next one's first packet (WeaveSubmission, WeaveModeChanged).
void CommandProcessor::WeavePause() {
	WeaveClose(false);
	Weave::Pause();
	g_weave_order.cursor = Weave::Published();
}

// (int-traslado-worker) La linea [weave] cada 5 s, del hilo de la GPU (WeaveSubmission): lo que el weave hizo en ese
// tramo, con los contadores del fork (live-counters.h: weave_*) y los huecos por motivo (Weave::g_holes_by_miss).
static void WeaveLiveLine() {
	using C = LiveCounters::Id;
	static auto     last = std::chrono::steady_clock::now();
	const auto      now  = std::chrono::steady_clock::now();
	const double    secs = std::chrono::duration<double>(now - last).count();
	if (secs < 5.0) return;
	last = now;
	static constexpr C ids[] = {C::WeaveParcels, C::WeaveParcelsOpened, C::WeaveParcelsRefusedRegisters,
	                            C::WeaveParcelsRefusedMapping, C::WeaveParcelsRefusedShaders, C::WeaveParcelsRefusedImageStart,
	                            C::WeaveParcelsRefusedBda, C::WeaveParcelsRefusedCopies, C::WeaveParcelsRefusedRing,
	                            C::WeaveParcelsRefusedFreed, C::WeaveParcelsRefusedLate, C::WeaveParcelsRefusedCapture,
	                            C::WeaveParcelsGateSkipped, C::WeaveStrandsSpliced, C::WeaveStrandsCut, C::WeaveDrawsSpliced,
	                            C::WeaveDrawsOwn, C::WeaveHoles, C::WeaveSkipTallies};
	constexpr size_t   n      = sizeof(ids) / sizeof(ids[0]);
	static uint64_t    prev[n] {};
	uint64_t           d[n] {};
	for (size_t i = 0; i < n; ++i) {
		const uint64_t v = LiveCounters::Value(ids[i]);
		d[i] = v - prev[i], prev[i] = v;
	}
	static uint64_t prev_miss[Weave::MissKinds] {}, prev_ns = 0, prev_calls = 0, prev_spoiled = 0;
	const uint64_t  spoiled_now = Weave::g_spoiled.load(std::memory_order_relaxed), spoiled = spoiled_now - prev_spoiled;
	prev_spoiled = spoiled_now;
	uint64_t        miss[Weave::MissKinds] {};
	for (uint32_t i = 0; i < Weave::MissKinds; ++i) {
		const uint64_t v = Weave::g_holes_by_miss[i].load(std::memory_order_relaxed);
		miss[i] = v - prev_miss[i], prev_miss[i] = v;
	}
	const uint64_t ns = Weave::g_turn_ns.load(std::memory_order_relaxed), calls = Weave::g_turn_calls.load(std::memory_order_relaxed);
	const uint64_t dns = ns - prev_ns, dcalls = calls - prev_calls;
	prev_ns = ns, prev_calls = calls;
	const uint64_t spliced = d[15], own = d[16];
	const double   pct     = spliced + own != 0 ? 100.0 * static_cast<double>(spliced) / static_cast<double>(spliced + own) : 0.0;
	std::printf("[weave] %.1f s: parcelas %llu cortadas, %llu abiertas; rechazadas: registros %llu mapeo %llu shaders %llu "
	            "imagen %llu bda %llu copias %llu anillo %llu liberado %llu tarde %llu captura %llu, compuerta %llu | draws "
	            "empalmadas %llu de %llu (%.1f %%) | partes empalmadas %llu, cortadas %llu, saltos %llu | huecos %llu: paquete "
	            "%llu par %llu shaders %llu variante %llu estado %llu destinos %llu tablas %llu set %llu bufferes %llu anillo "
	            "%llu memoria %llu otro %llu | estropeadas por el lector %llu | turno %.2f ms/s en %llu ganchos (KYTY_WEAVE=1)\n",
	            secs, (unsigned long long)d[0], (unsigned long long)d[1], (unsigned long long)d[2], (unsigned long long)d[3],
	            (unsigned long long)d[4], (unsigned long long)d[5], (unsigned long long)d[6], (unsigned long long)d[7],
	            (unsigned long long)d[8], (unsigned long long)d[9], (unsigned long long)d[10], (unsigned long long)d[11],
	            (unsigned long long)d[12], (unsigned long long)spliced, (unsigned long long)(spliced + own), pct,
	            (unsigned long long)d[13], (unsigned long long)d[14], (unsigned long long)d[18], (unsigned long long)d[17],
	            (unsigned long long)miss[0], (unsigned long long)miss[1], (unsigned long long)miss[2], (unsigned long long)miss[3],
	            (unsigned long long)miss[4], (unsigned long long)miss[5], (unsigned long long)miss[6], (unsigned long long)miss[7],
	            (unsigned long long)miss[8], (unsigned long long)miss[9], (unsigned long long)miss[10], (unsigned long long)miss[11],
	            (unsigned long long)spoiled, static_cast<double>(dns) / 1e6 / secs, (unsigned long long)dcalls);
	// (int-traslado-worker, bufferes) El desglose de "bufferes": cada `return false` de TableBlocksT<Weave::Worker> por
	// motivo; "despues" = huecos con el motivo por defecto (Miss::Buffers, puesto al entrar) que fallaron tras los bufferes.
	static uint64_t prev_why[Weave::BufWhyKinds] {}, prev_fmt = 0, prev_idx = 0, prev_e0 = 0;
	uint64_t        why[Weave::BufWhyKinds] {}, why_sum = 0;
	for (uint32_t i = 0; i < Weave::BufWhyKinds; ++i) {
		const uint64_t v = Weave::g_buf_why[i].load(std::memory_order_relaxed);
		why[i] = v - prev_why[i], prev_why[i] = v, why_sum += why[i];
	}
	const uint64_t fmt = Weave::g_buf_formateados.load(std::memory_order_relaxed),
	               idx = Weave::g_buf_indice_solo.load(std::memory_order_relaxed),
	               e0  = Weave::g_buf_sin_epoca.load(std::memory_order_relaxed);
	const uint64_t buf_holes = miss[static_cast<uint32_t>(Weave::Miss::Buffers)];
	std::printf("[weave-buf] huecos bufferes %llu: especializado %llu escrito %llu imagen %llu lectura-vuelta %llu alineado "
	            "%llu sucio %llu grande-cpu %llu sin-bufer %llu losa %llu indices/args %llu despues %llu | tomados: con formato %llu, por indice "
	            "sin sello %llu, epoca 0 al turno %llu\n",
	            (unsigned long long)buf_holes, (unsigned long long)why[0], (unsigned long long)why[1],
	            (unsigned long long)why[2], (unsigned long long)why[3], (unsigned long long)why[4], (unsigned long long)why[5],
	            (unsigned long long)why[6], (unsigned long long)why[7], (unsigned long long)why[8], (unsigned long long)why[9],
	            (unsigned long long)(buf_holes > why_sum ? buf_holes - why_sum : 0), (unsigned long long)(fmt - prev_fmt),
	            (unsigned long long)(idx - prev_idx), (unsigned long long)(e0 - prev_e0));
	prev_fmt = fmt, prev_idx = idx, prev_e0 = e0;
	// (int-traslado-worker, [weave-set]) El desglose de "set" y "variante", y de "indices/args" de [weave-buf].
	const auto delta = [](std::atomic<uint64_t>* tabla, uint64_t* prev, uint32_t n, uint64_t* out) {
		for (uint32_t i = 0; i < n; ++i) {
			const uint64_t v = tabla[i].load(std::memory_order_relaxed);
			out[i] = v - prev[i], prev[i] = v;
		}
	};
	constexpr uint32_t nset = static_cast<uint32_t>(Weave::SetWhy::Count), nvar = static_cast<uint32_t>(Weave::VarWhy::Count),
	                   nia = static_cast<uint32_t>(Weave::IaWhy::Count);
	static uint64_t prev_set[nset] {}, prev_var[nvar] {}, prev_ia[nia] {}, prev_val = 0, prev_cpu = 0;
	uint64_t        sw[nset] {}, vw[nvar] {}, iw[nia] {};
	delta(Weave::g_set_why, prev_set, nset, sw);
	delta(Weave::g_var_why, prev_var, nvar, vw);
	delta(Weave::g_ia_why, prev_ia, nia, iw);
	const uint64_t val = Weave::g_set_validar.load(std::memory_order_relaxed), cpu = Weave::g_ia_cpu_tomados.load(std::memory_order_relaxed);
	const uint64_t set_holes = miss[static_cast<uint32_t>(Weave::Miss::Set)];
	const uint64_t set_sum   = sw[0] + sw[1] + sw[2] + sw[3];
	std::printf("[weave-set] set %llu: no-existe %llu rechazado %llu bda %llu lee-escribe %llu otro %llu | validados por el turno %llu | "
	            "variante %llu: sin-programa %llu no-esta %llu rechazada %llu sin-pipeline %llu handle-nulo %llu | indices/args: "
	            "args-sucios %llu sucio-epoca0 %llu sin-bufer %llu, indices de la CPU tomados (sube el turno) %llu\n",
	            (unsigned long long)set_holes, (unsigned long long)sw[0], (unsigned long long)sw[1], (unsigned long long)sw[2],
	            (unsigned long long)sw[3], (unsigned long long)(set_holes > set_sum ? set_holes - set_sum : 0),
	            (unsigned long long)(val - prev_val), (unsigned long long)miss[static_cast<uint32_t>(Weave::Miss::Variant)],
	            (unsigned long long)vw[0], (unsigned long long)vw[1], (unsigned long long)vw[2], (unsigned long long)vw[3],
	            (unsigned long long)vw[4], (unsigned long long)iw[0], (unsigned long long)iw[1], (unsigned long long)iw[2],
	            (unsigned long long)(cpu - prev_cpu));
	prev_val = val, prev_cpu = cpu;
	// (int-traslado-worker, [weave-abre]) Cada parcela cortada no abierta, por su motivo: los rechazos de [weave], las
	// estropeadas por el lector y estos (antes callados).
	constexpr uint32_t nab = static_cast<uint32_t>(Weave::AbreWhy::Count);
	static uint64_t    prev_ab[nab] {};
	uint64_t           ab[nab] {};
	delta(Weave::g_abre_why, prev_ab, nab, ab);
	std::printf("[weave-abre] no abiertas sin rechazo: detras %llu desconfiada %llu sin-terminar %llu saltada %llu estropeada %llu "
	            "sin-draws %llu sin-losa %llu pipelines %llu sin-empezar %llu\n",
	            (unsigned long long)ab[0], (unsigned long long)ab[1], (unsigned long long)ab[2], (unsigned long long)ab[3],
	            (unsigned long long)ab[4], (unsigned long long)ab[5], (unsigned long long)ab[6], (unsigned long long)ab[7],
	            (unsigned long long)ab[8]);
	constexpr uint32_t nde = static_cast<uint32_t>(Weave::DesWhy::Count);
	static uint64_t    prev_de[nde] {};
	uint64_t           de[nde] {};
	delta(Weave::g_des_why, prev_de, nde, de);
	std::printf("[weave-desconfia] salidas de paso: registros %llu cambio-en-abierta %llu | en registros difiere: indice %llu "
	            "args %llu instancias %llu marca %llu predicado %llu pila %llu sh %llu ucfg %llu ctx %llu ctx-guardado %llu | "
	            "primer dword distinto: ctx %lld sh %lld | desconfiadas por salida %.1f\n",
	            (unsigned long long)de[0], (unsigned long long)de[1], (unsigned long long)de[2], (unsigned long long)de[3],
	            (unsigned long long)de[4], (unsigned long long)de[5], (unsigned long long)de[6], (unsigned long long)de[7],
	            (unsigned long long)de[8], (unsigned long long)de[9], (unsigned long long)de[10], (unsigned long long)de[11],
	            (long long)Weave::g_des_ctx_dw.load(std::memory_order_relaxed),
	            (long long)Weave::g_des_sh_dw.load(std::memory_order_relaxed),
	            de[0] + de[1] != 0 ? static_cast<double>(ab[1]) / static_cast<double>(de[0] + de[1]) : 0.0);
	{
		// ([weave-desconfia] ampliada) Histograma campo+escritor de la ventana (mayor primero) y sus primeros ejemplos.
		std::vector<std::pair<std::string, uint64_t>> histo;
		std::vector<std::string>                      ejemplos;
		{
			auto&                       d = WeaveDes();
			std::lock_guard<std::mutex> lock(d.m);
			histo.assign(d.histo.begin(), d.histo.end());
			ejemplos.swap(d.ejemplos);
			d.histo.clear();
		}
		std::sort(histo.begin(), histo.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
		std::string linea = "[weave-desconfia] campo+escritor (5 s):";
		if (histo.empty()) linea += " ninguno";
		for (size_t i = 0; i < histo.size() && i < 16; ++i)
			linea += " [" + histo[i].first + "] " + std::to_string(histo[i].second) + (i + 1 < histo.size() && i < 15 ? "," : "");
		if (histo.size() > 16) linea += " ... (" + std::to_string(histo.size() - 16) + " mas)";
		std::printf("%s\n", linea.c_str());
		for (const auto& e: ejemplos) std::printf("[weave-desconfia] ejemplo: %s\n", e.c_str());
	}
	std::fflush(stdout);
}

namespace {
struct WeaveTurnClock {
	std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
	~WeaveTurnClock() {
		Weave::g_turn_ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
		                                                      std::chrono::steady_clock::now() - begin)
		                                                      .count()),
		                           std::memory_order_relaxed);
		Weave::g_turn_calls.fetch_add(1, std::memory_order_relaxed);
	}
};
} // namespace

bool CommandProcessor::WeaveAt(Pm4Execution& execution) {
	const WeaveTurnClock turn_clock;
	auto& order = g_weave_order;
	if (!order.started && !WeaveStart()) {
		order.turns = nullptr;
		return false;
	}
	// (No longer active, stopping: the packet is made today's way.)
	if (!Weave::Active()) return false;
	const auto& cursor = execution.m_buffer_stack.back();
	const auto* base   = cursor.Position();
	const auto* packet = base + cursor.offset_dw;
	if (order.open) {
		if (order.changed) {
			WeaveClose(true); // (a handler's draw in it changed the registers: the reader's after it may not hold)
		} else if (base == order.open_base && g_weave_order.sequence == order.open_sequence &&
		           packet >= order.open_first && packet < order.open_end) {
			return WeaveInside(execution, packet);
		} else {
			WeaveClose(false);
		}
	}
	const auto serial = WeaveFind(cursor);
	if (serial < 0) return false;
	auto& parcel = Weave::ParcelAt(static_cast<uint64_t>(serial));
	++order.cursor;
	// (Not under a frame capture, a debug dump or the XPR capture, which see every draw on the normal path; not while
	// predicated packets are skipped one by one; not with the native path off. A capture can begin while the game
	// runs.)
	if (GraphicsRunDebugDumpEnabled() || FrameCapture::Active() || XprCapture::Enabled() ||
	    ShouldSkipPredicatedPackets() || kyty_local_native_xpr_mode.load(std::memory_order_relaxed) == 0) {
		LiveCounters::Add(LiveCounters::WeaveParcelsRefusedCapture);
		Weave::PassParcel(parcel);
		return false;
	}
	auto state = parcel.state.load(std::memory_order_acquire);
	if (state == Weave::Parcel::Taken) state = WeaveWait(parcel);
	if (state != Weave::Parcel::Done) {
		// (Not done, its worker on it or not yet at it: dropped, its worker stops at its next draw, and the GPU thread
		// makes it today's way.)
		if (state == Weave::Parcel::Taken || state == Weave::Parcel::Cut)
			LiveCounters::Add(LiveCounters::WeaveParcelsRefusedLate);
		else
			Weave::Cuenta(Weave::g_abre_why, state == Weave::Parcel::Free || state == Weave::Parcel::Filling
			                                     ? Weave::AbreWhy::SinTerminar : Weave::AbreWhy::Saltada); // ([weave-abre])
		Weave::PassParcel(parcel);
		return false;
	}
	// (Its worker started from the reader's registers at its first draw: they must be the GPU thread's here. A
	// difference sends the reader out of step, so the parcels after this one, cut from the same registers, are not each
	// found wrong in turn.)
	if (!WeaveSame(parcel.start)) {
		LiveCounters::Add(LiveCounters::WeaveParcelsRefusedRegisters);
		WeaveCuentaDistinto(parcel.start, parcel); // ([weave-desconfia])
		WeaveOutOfStep();
		Weave::PassParcel(parcel);
		return false;
	}
	// (What the linear-copy records say of it: every copy it read through ran as recorded; the windows of the matched
	// copies listed before it, which the write ring's test passes over.)
	const bool copies_matched = WeaveCopiesOf(parcel, order.copies_passed);
	CheckBuffer();
	if (!g_weave->executor->WeaveOpen(parcel, copies_matched, order.copies_passed)) {
		Weave::PassParcel(parcel);
		return false;
	}
	order.open          = true;
	order.open_serial   = static_cast<uint64_t>(serial);
	order.open_sequence = g_weave_order.sequence;
	order.open_base     = base;
	order.open_first    = parcel.first;
	order.open_end      = parcel.end;
	order.skip_until    = nullptr;
	order.changed       = false;
	return WeaveInside(execution, packet);
}

// At a draw packet of queue 0's top level outside an open parcel (the cursor on it): the slabs whose tick is done
// reclaimed, the linear-copy records and the parcels the GPU thread is past passed; the serial of the parcel that
// starts here (-1: none). With none here, the GPU thread's registers posted when the reader asked for them at or before
// this packet.
int64_t CommandProcessor::WeaveFind(const Pm4Execution::BufferCursor& cursor) {
	auto&       order  = g_weave_order;
	const auto* base   = cursor.Position();
	const auto* packet = base + cursor.offset_dw;
	g_weave->executor->WeaveReclaim((Weave::TurnCuts() & 1u) != 0); // (KYTY_WEAVE_TURN_CUTS bit 1: sparing)
	(void)WeaveCopiesPass(base, cursor.offset_dw, false);
	const auto published = Weave::Published();
	for (; order.cursor < published; ++order.cursor) {
		auto& parcel = Weave::ParcelAt(order.cursor);
		if (parcel.serial != order.cursor) break; // (never: parcels are published and passed in order)
		const bool distrusted = order.distrusting && parcel.generation <= order.distrust;
		const bool behind =
		    parcel.sequence < g_weave_order.sequence ||
		    (parcel.sequence == g_weave_order.sequence && (parcel.guest != base || parcel.first < packet));
		if (!behind && !distrusted) break;
		Weave::Cuenta(Weave::g_abre_why, distrusted ? Weave::AbreWhy::Desconfiada : Weave::AbreWhy::Detras); // ([weave-abre])
		Weave::PassParcel(parcel);
	}
	if (order.cursor < published) {
		const auto& parcel = Weave::ParcelAt(order.cursor);
		if (parcel.serial == order.cursor && parcel.sequence == g_weave_order.sequence && parcel.guest == base &&
		    parcel.first == packet)
			return static_cast<int64_t>(order.cursor);
	}
	auto& sync = g_weave->sync;
	if (sync.state.load(std::memory_order_acquire) == 1 &&
	    (g_weave_order.sequence > sync.wanted_sequence ||
	     (g_weave_order.sequence == sync.wanted_sequence && cursor.offset_dw >= sync.wanted_offset))) {
		sync.sequence = g_weave_order.sequence;
		sync.guest    = base;
		sync.dwords   = static_cast<uint32_t>(cursor.commands.size());
		sync.offset   = cursor.offset_dw;
		WeaveSnapshot(sync.registers);
		sync.state.store(2, std::memory_order_release);
		Weave::WakeReader();
	}
	return -1;
}

// A draw packet of the open parcel (`packet`, the guest's): passed when a spliced part's draws are passed one by one up
// to `skip_until`; else the executor's turn there: a part spliced (true; its packets skipped from the register log, or
// passed one by one without it) or the GPU thread's own draw (false; the loop makes it today's way).
bool CommandProcessor::WeaveInside(Pm4Execution& execution, const uint32_t* packet) {
	auto& order = g_weave_order;
	if (packet < order.skip_until) {
		WeavePassDraw(execution);
		return true;
	}
	CheckBuffer(); // (as before the GPU thread's own draw: the scheduler active)
	auto&           executor = *g_weave->executor;
	const uint32_t* until    = nullptr;
	if (!executor.WeaveTurnAt(packet, until)) return false;
	uint32_t    begin = 0, end = 0;
	const auto& parcel = Weave::ParcelAt(order.open_serial);
	if (executor.WeaveSkip(begin, end) && begin < end && end <= parcel.result->log.draws.size()) {
		WeaveSkip(execution, parcel, begin, end, until);
		return true;
	}
	// (No register log: the part's packets go through the loop, its draw packets passed here one by one.)
	order.skip_until = until;
	WeavePassDraw(execution);
	return true;
}

// A spliced part's made draws [begin, end) skipped to `until` (the packet after the last one's draw packets): the
// registers set from the log's blocks, only the last write of each block in the part, which give what the handlers
// would; the start-instance SGPR as the part's last draw packet sets it (a block it doesn't change keeps the GPU
// thread's value from before the part); and what the loop counts and calls for the packets advanced: the counts by
// opcode (each made draw one, as its entry is one turn of the loop), the scout's draw numbering (its last packet noted,
// as the loop notes a run's first and skips the rest), the observer's record of the registers forgotten (the next draw
// is not clean), the table draws and the batch's draws, once for the part (a batch end inside it submits at its end
// what the splice put in the command buffer already). Guest commands are served at the next packet, as after a faster
// walk.
void CommandProcessor::WeaveSkip(Pm4Execution& execution, const Weave::Parcel& parcel, uint32_t begin, uint32_t end,
                                 const uint32_t* until) {
	auto&       cursor = execution.m_buffer_stack.back();
	const auto& log    = parcel.result->log;
	WeaveLogApply(parcel, begin == 0 ? 0u : log.draws[begin - 1].blocks_end, log.draws[end - 1].blocks_end);
	uint32_t packets = 0, draws = 0;
	if ((Weave::TurnCuts() & 8u) != 0) {
		// (KYTY_WEAVE_TURN_CUTS bit 8: the counts by opcode tallied, the log's run-length counts between the part's
		// draws and each made draw's one, and added once an opcode; the packets and draws by the log's sums.)
		thread_local std::array<uint32_t, 256> tally {};
		thread_local std::vector<uint8_t>      used;
		const auto                             add = [&](uint32_t opcode, uint32_t n) {
			auto& count = tally[opcode & 0xffu];
			if (count == 0) used.push_back(static_cast<uint8_t>(opcode & 0xffu));
			count += n;
		};
		for (auto k = log.draws[begin].counts_end; k < log.draws[end - 1].counts_end; ++k)
			add(log.counts[k].opcode, log.counts[k].count);
		for (auto i = begin; i < end; ++i)
			add(log.draws[i].opcode, 1);
		for (const auto opcode: used) {
			LiveCounters::AddPm4(opcode, tally[opcode]);
			tally[opcode] = 0;
		}
		used.clear();
		const auto* before = begin == 0 ? nullptr : &log.draws[begin - 1];
		packets = log.draws[end - 1].packets_sum - (before != nullptr ? before->packets_sum : 0u);
		draws   = log.draws[end - 1].draws_sum - (before != nullptr ? before->draws_sum : 0u);
		LiveCounters::Add(LiveCounters::WeaveSkipTallies);
	} else {
		for (auto i = begin; i < end; ++i) {
			const auto& draw = log.draws[i];
			if (i > begin)
				for (auto k = log.draws[i - 1].counts_end; k < draw.counts_end; ++k)
					for (uint32_t n = 0; n < log.counts[k].count; ++n)
						LiveCounters::AddPm4(log.counts[k].opcode);
			LiveCounters::AddPm4(draw.opcode);
			packets += draw.packets;
			draws += draw.draws;
		}
	}
	const auto& last   = log.draws[end - 1];
	const auto* packet = cursor.commands.data() + (last.last - cursor.Position()); // (the view the loop reads)
	if (Scout::Running()) {
		if (packets > 1) Scout::SkipDraws(packets - 1);
		Scout::NoteDraw(packet);
	}
	m_sh_ctx.SetStartInstanceUserSgpr(WeaveStartInstanceSgpr(last.opcode, packet));
	DrawStateObserver::Invalidate();
	LiveCounters::Add(LiveCounters::TableDraws, draws);
	m_draw_run_skip           = 0;
	cursor.offset_dw          = static_cast<uint32_t>(until - cursor.Position());
	execution.m_made_progress = true;
	GetScheduler().CompleteDraws(draws);
}

// The log's blocks [begin, end) written into the registers, but a block the part writes again later (block_next).
void CommandProcessor::WeaveLogApply(const Weave::Parcel& parcel, uint32_t begin, uint32_t end) {
	WeaveScalars scalars;
	if (!WeaveLogPut(parcel.result->log, begin, end, m_ctx, m_ucfg, m_sh_ctx, scalars)) return;
	m_user_data_marker                 = static_cast<HW::UserSgprType>(scalars.marker);
	m_index_type_and_size              = scalars.index_type;
	m_index_buffer_size                = scalars.index_size;
	m_num_instances                    = scalars.num_instances;
	m_index_base_addr                  = scalars.index_base;
	m_draw_indirect_args_base_addr     = scalars.draw_args;
	m_dispatch_indirect_args_base_addr = scalars.dispatch_args;
}

// A draw packet of a spliced part passed as the loop passes a draw the table path took (no register log: the part's
// other packets go through the loop): the scout's numbering, the start-instance SGPR, the observer (its record then
// forgotten: the next draw is not clean), the counts, the table draws and the batch's draws.
void CommandProcessor::WeavePassDraw(Pm4Execution& execution) {
	auto&          cursor = execution.m_buffer_stack.back();
	const auto*    packet = cursor.commands.data() + cursor.offset_dw;
	const uint32_t header = packet[0];
	const uint32_t opcode = (header >> 8u) & 0xffu;
	const uint32_t length =
	    std::min(KYTY_PM4_LEN(header), static_cast<uint32_t>(cursor.commands.size()) - cursor.offset_dw);
	if (Scout::Running()) Scout::NoteDraw(packet);
	m_sh_ctx.SetStartInstanceUserSgpr(WeaveStartInstanceSgpr(opcode, packet));
	if (kyty_local_native_xpr_mode.load(std::memory_order_relaxed) != 0)
		DrawStateObserver::ObservePacket(opcode, packet, length, false);
	DrawStateObserver::Invalidate();
	LiveCounters::AddPm4(opcode);
	m_draw_run_skip      = 0;
	const uint32_t draws = header == 0xc0083800u ? packet[5] : 1u;
	LiveCounters::Add(LiveCounters::TableDraws, draws);
	cursor.offset_dw += length;
	execution.m_made_progress = true;
	GetScheduler().CompleteDraws(draws);
}

// The open parcel left: the turn's state closed (its counts added), its slab released with the tick of now (after its
// last splice), the parcel passed. `distrust`: a handler's draw in it changed the registers, and the reader goes out of
// step.
void CommandProcessor::WeaveClose(bool distrust) {
	auto& order = g_weave_order;
	if (!order.open) return;
	auto& parcel   = Weave::ParcelAt(order.open_serial);
	auto& executor = *g_weave->executor;
	executor.WeaveClose();
	executor.WeaveRelease(parcel, true);
	Weave::PassParcel(parcel);
	order.open       = false;
	order.yield      = false;
	order.skip_until = nullptr;
	order.changed    = false;
	if (distrust) Weave::Cuenta(Weave::g_des_why, Weave::DesWhy::Cambio); // ([weave-desconfia])
	if (distrust) WeaveOutOfStep();
}

// A draw of the open parcel a handler makes (the table path did not take it on the GPU thread: after the native
// attempts): the registers before it, compared once the packet is consumed (WeaveYieldEnd). A handler may change
// registers a worker's walk doesn't (an indirect draw's instance count, the interface's scopes); then the parcel
// closes at its next draw packet and the reader goes out of step. A packet that never comes back to the loop (a
// suspension) closes it too.
void CommandProcessor::WeaveYieldBegin(const Pm4Execution& execution) {
	auto&       order  = g_weave_order;
	const auto& cursor = execution.m_buffer_stack.back();
	const auto* packet = cursor.Position() + cursor.offset_dw;
	if (execution.m_buffer_stack.size() != 1 || cursor.Position() != order.open_base ||
	    g_weave_order.sequence != order.open_sequence || packet < order.open_first || packet >= order.open_end)
		return;
	WeaveSnapshot(order.before);
	order.changed = true;
	order.yield   = true;
}

void CommandProcessor::WeaveYieldEnd() {
	g_weave_order.yield = false;
	if (WeaveSame(g_weave_order.before)) g_weave_order.changed = false;
}
