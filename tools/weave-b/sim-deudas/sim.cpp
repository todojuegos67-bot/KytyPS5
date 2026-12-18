// wolv-weave-b (2f-b): simulacion de las deudas de imagen, el enlace del draw por worker y las losas, con el codigo
// REAL de weave-debts.h (Ledger, BindingOverlay, Slabs) y de weave.h/weave.cpp (DrawScope, Hold, Refuse/Refused,
// Distrust/TakeDistrust, KeepsOut, t_thread, g_active). El modelo de cada funcion del draw sigue el texto real, rama por
// rama (renderDraw.cpp AcquireRenderTargets / AcquireRenderTargetsWeave, descriptors.cpp BindImage, BindRenderTarget,
// ResetBindings y la transicion de las texturas, textureCache.cpp FindTexture/FindRenderTarget/FindDepthTarget/
// WeavePeekView, image.cpp Transit/GetBarriers sin KYTY_GENERAL_GUEST, weaveImageDebts.cpp WeavePayImageDebts,
// descriptorHeap.cpp CommitWeaveSlab, streamBuffer.cpp WeaveSlabMap, weave-draw.cpp Make/Release con las losas).
//
// Draws como los de Wolverine: pasadas con 1-2 objetivos de color y profundidad con HTile (a veces borrada al empezar),
// 1-3 texturas de un monton, a veces la textura es un objetivo de la parcela o se escribe (storage), vistas que a veces
// aun no existen, subidas (constantes, indices) y conjuntos de descriptores por draw.
// Hilos: el hilo GPU (en orden: antes de cada parcela cambia la cache bajo Weave::Hold con un calendario fijo: crea
// vistas, re-registra, recrea imagenes (generacion), limpia HTile, dispersa; luego empalma lo del worker si paga sus
// deudas o traduce el; envia ticks), 8 workers (traducen en DrawScope con su losa), y la "GPU" (completa ticks con
// retraso y comprueba los bytes de cada losa usada por un empalme: si alguien la piso antes, diferencia).
// Referencia: un solo hilo que lo traduce todo en orden con el mismo calendario.
// Exige: por draw, vistas y disposiciones grabadas == referencia y el estado de cada subrecurso usado al ejecutarse ==
// referencia; por subrecurso, la misma secuencia de barreras; al final, imagenes, vistas, HTile, contadores de uso y
// notas de bindless == referencia; 0 bytes de losa pisados.
// (18/12 c) Escrituras de shader de la MISMA imagen en varios draws de la parcela (las 4 R32Uint del log): la primera se
// paga al principio y las de los draws siguientes las graba el worker en su sitio (Image::Transit en un worker). Se exige
// la misma secuencia de barreras por subrecurso y cada barrera en su sitio en el draw de la referencia; las pagadas al
// principio no pueden adelantar un draw que use su subrecurso. SIM_RUN=n: una parcela de cada n escribe una imagen en
// varios draws (4 por defecto). BUGX 10 el worker no graba la barrera en su sitio; 11 el pago paga tambien las de su
// sitio (doble); 12 el worker graba las de su sitio al final de la parcela; 13 el worker cree que la escritura repetida
// no pone barrera (guest); 14 el pago no comprueba InPlaceReads (la prueba directa de abajo lo caza).
#include "local/weave.h"
#include "local/weave-debts.h"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>
#ifndef BUGX
#define BUGX 0
#endif
// (17/12) Lo que weave.cpp toma de la plataforma (como sim-camino: Linux, sin fijar CPUs).
namespace LocalPlatform {
void SetThreadName(const char*) {}
void CoreCounts(uint32_t& c, uint32_t& p, uint32_t& l) { c = p = l = 32; }
void AvoidCpuList(const char*) {}
bool ProcessCpusIdleTime(uint64_t* idle, uint64_t* total) {
	*idle = *total = 0;
	return false;
}
} // namespace LocalPlatform
using namespace Weave;
namespace D = Weave::Debts;

static constexpr uint32_t NI = 64, Levels = 2, NWorkers = 8, DrawsPerParcel = 16, Slabs = 32, SimSlabBytes = 4096,
                          SlabSets = 96;
enum Layout : uint32_t { Undef = 0, General = 1, ColorOpt = 2, DSOpt = 3, SRO = 5, DSRO = 4, Feedback = 9 };
static constexpr uint64_t ShaderRead = 1u << 5, ShaderWrite = 1u << 6, CARead = 1u << 7, CAWrite = 1u << 8,
                          DSRead = 1u << 9, DSWrite = 1u << 10, TransferWrite = 1u << 12, Writes = ShaderWrite | TransferWrite;

struct Binding { uint32_t attachment_layout = Undef; uint64_t attachment_access = 0; bool is_bound = false, is_target = false,
                 needs_rebind = false, force_general = false, shader_write = false; };
struct Sub { uint32_t layout = Undef; uint64_t access = 0; bool operator==(const Sub&) const = default; };
struct Img {
	// bajo lock (el hilo GPU los cambia bajo lock; los workers los leen bajo lock)
	uint32_t gen = 1; bool registered = true, depth = false, sparse = false, pinned = false; uint32_t bound_first = 0;
	std::vector<std::pair<uint32_t, uint64_t>> views; // (vista, handle)
	// solo hilo GPU
	Sub state[Levels]; Binding binding; uint32_t uses = 0, marked = 0;
};
struct BarrierEv { uint32_t img, sub, from, to; uint64_t afrom, ato; bool operator==(const BarrierEv&) const = default; };
struct DrawRec {
	uint64_t id = 0; std::vector<std::pair<uint64_t, uint32_t>> att, tex; std::vector<std::pair<uint32_t, Sub>> exec;
	uint32_t upload = 0; bool operator==(const DrawRec&) const = default;
};
struct Model {
	std::mutex lock; Img img[NI]; std::map<uint64_t, uint32_t> meta; uint64_t next_view = 1; uint64_t bindless_notes = 0;
	std::vector<BarrierEv> barriers; uint64_t heap_sets = 0, ring_bytes = 0;
	std::vector<uint32_t> bar_draw; uint32_t cur_draw = 0; // (17/12) el draw de la parcela ante el que va cada barrera
};
struct DrawSpec {
	uint64_t id; int ncolor; int color[2]; uint32_t cview[2]; int depth; uint32_t dview; bool dclear;
	int ntex; int tex[3]; uint32_t tview[3]; bool storage; uint32_t upload; uint32_t sets;
};
struct Mutation { int kind; int img; uint32_t a; };

// --- Estado del worker (lo que en el codigo real es thread_local) ---
struct WSlab { uint8_t data[SimSlabBytes]; uint32_t sets[SlabSets]; uint32_t used = 0, nsets = 0; };
struct Up { uint64_t draw; uint32_t off, bytes; };
struct Placed { BarrierEv ev; uint32_t draw; }; // (18/12 c) una barrera grabada por el worker en su sitio
struct WorkerCtx { D::Ledger ledger; std::vector<std::pair<int, uint32_t>> descs; D::BindingOverlay<Binding> overlay;
                   WSlab* slab = nullptr; std::vector<Up> ups; std::vector<bool> storage; std::vector<Placed> placed; };
static thread_local WorkerCtx* t_w = nullptr;

static uint64_t KeyOf(Model& m, int i) { return D::Key(static_cast<uint32_t>(i), m.img[i].gen); }
static Binding& BindingOf(Model& m, int i) { // Image::Binding()
	if (OffGpuThread() && BUGX != 3) return t_w->overlay.Get(KeyOf(m, i));
	return m.img[i].binding;
}
// image.cpp GetBarriers (sin GeneralGuest), por subrecurso
static void Transit(Model& m, int i, uint32_t layout, uint64_t access, int level /* -1 toda */) {
	if (OffGpuThread()) {
		D::Range r; if (level >= 0) r = D::Range {static_cast<uint32_t>(level), 1, 0, 1, false};
		bool in_place = false, barrier = false;
		const char* why = t_w->ledger.NoteTransit(i, m.img[i].gen, layout, access, r, BUGX == 6 ? false : (access & Writes) != 0,
		                                          false, BUGX == 13, 0x100u + m.img[i].gen, &in_place, &barrier);
		if (BUGX == 1 && why != nullptr && std::strcmp(why, "imagen-dos-estados") == 0) why = nullptr;
		if (why) { Distrust(why); return; }
		// (18/12 c) image.cpp Transit en un worker: la barrera de GetBarriers en su sitio, con el estado de la primera.
		if (in_place && barrier && BUGX != 10)
			for (uint32_t l = 0; l < Levels; l++) {
				if (level >= 0 && l != static_cast<uint32_t>(level)) continue;
				t_w->placed.push_back({{static_cast<uint32_t>(i), l, layout, layout, access, access}, t_w->ledger.Draw() - 1});
			}
		return;
	}
	for (uint32_t l = 0; l < Levels; l++) {
		if (level >= 0 && l != static_cast<uint32_t>(level)) continue;
		auto& s = m.img[i].state[l];
		const bool repeated_write = (s.access & Writes) != 0;
		if (s.layout != layout || s.access != access || repeated_write) {
			m.barriers.push_back({static_cast<uint32_t>(i), l, s.layout, layout, s.access, access});
			m.bar_draw.push_back(m.cur_draw);
			s.layout = layout; s.access = access;
		}
	}
}
static uint64_t FindViewNoCreate(Img& im, uint32_t v) {
	for (auto& [vi, h]: im.views) if (vi == v) return h;
	return 0;
}
static uint64_t FindView(Model& m, Img& im, uint32_t v) {
	if (auto h = FindViewNoCreate(im, v)) return h;
	im.views.emplace_back(v, m.next_view++); return im.views.back().second;
}
// textureCache WeavePeekView (bajo lock)
static uint64_t Peek(Model& m, int i, uint32_t view, int kind, const char*& miss) {
	std::unique_lock lk(m.lock, std::defer_lock); if (BUGX != 5) lk.lock();
	auto& im = m.img[i];
	if (kind == 0) { if (!im.registered || im.depth) return miss = "textura-cambiada", 0; if (im.sparse && view % Levels < im.bound_first) return miss = "textura-dispersa", 0; }
	if (kind == 1 && (!im.registered || im.depth)) return miss = "objetivo-cambiado", 0;
	if (kind == 2 && !im.registered) return miss = "objetivo-cambiado", 0;
	const uint64_t h = BUGX == 7 ? FindView(m, im, view) : FindViewNoCreate(im, view);
	if (!h) return miss = "vista-no-creada", 0;
	return h;
}
static void NoteBindless(Model& m, int i) {
	if (OffGpuThread()) { t_w->ledger.NoteAcquire(D::Kind::Bindless, i, m.img[i].gen, 0, 0); return; }
	if (m.img[i].pinned) m.bindless_notes++;
}
static uint64_t FindTexture(Model& m, int i, uint32_t view, bool storage = false) {
	if (OffGpuThread()) {
		const char* miss = nullptr; const uint64_t h = Peek(m, i, view, 0, miss);
		if (!h) Refuse(miss);
		t_w->descs.emplace_back(i, view); t_w->storage.push_back(storage);
		t_w->ledger.NoteAcquire(D::Kind::Texture, i, m.img[i].gen, h, static_cast<uint32_t>(t_w->descs.size() - 1));
		return h;
	}
	std::scoped_lock lk(m.lock); auto& im = m.img[i];
	if (im.depth) std::abort();
	im.registered = true; // (el camino del hilo GPU redescubre: FindImage la registra otra vez)
	if (im.sparse && view % Levels < im.bound_first) im.bound_first = view % Levels; // EnsureSparseLevels
	im.uses++; return FindView(m, im, view);
}
static uint64_t FindTarget(Model& m, int i, uint32_t view, bool depth, uint64_t meta_address) {
	if (OffGpuThread()) {
		const char* miss = nullptr; const uint64_t h = Peek(m, i, view, depth ? 2 : 1, miss);
		if (!h) Refuse(miss);
		t_w->descs.emplace_back(i, view); t_w->storage.push_back(false);
		t_w->ledger.NoteAcquire(depth ? D::Kind::Depth : D::Kind::Color, i, m.img[i].gen, h,
		                        static_cast<uint32_t>(t_w->descs.size() - 1), meta_address, 0);
		return h;
	}
	std::scoped_lock lk(m.lock); auto& im = m.img[i];
	im.registered = true; // (redescubierta, como arriba)
	im.uses++; im.marked++;
	if (depth && meta_address) m.meta.emplace(meta_address, 0u); // (FindDepthTarget: m_surface_metas.emplace)
	return FindView(m, im, view);
}
static bool MetaCleared(Model& m, uint64_t a, bool& exists) {
	std::scoped_lock lk(m.lock); auto it = m.meta.find(a); exists = it != m.meta.end(); return exists && (it->second & 1u);
}
// descriptorHeap Commit / streamBuffer Map+Commit
static uint32_t CommitSet(Model& m, uint64_t draw) {
	if (OffGpuThread()) {
		auto& s = *t_w->slab; if (s.nsets >= SlabSets) Refuse("conjuntos-llenos");
		s.sets[s.nsets] = static_cast<uint32_t>(draw); return s.nsets++;
	}
	return static_cast<uint32_t>(m.heap_sets++);
}
static uint32_t Upload(Model& m, uint64_t draw, uint32_t bytes) {
	if (OffGpuThread()) {
		auto& s = *t_w->slab; const uint32_t off = (s.used + 255u) & ~255u;
		if (off + bytes > SimSlabBytes) Refuse("anillo-lleno");
		for (uint32_t b = 0; b < bytes; b++) s.data[off + b] = static_cast<uint8_t>(draw * 31u + b);
		s.used = off + bytes; t_w->ups.push_back({draw, off, bytes}); return off;
	}
	m.ring_bytes += bytes; return 0;
}
// Un draw (DrawIndex): bindings, objetivos, texturas, conjuntos, subida, ResetBindings. Devuelve su registro.
static DrawRec TranslateDraw(Model& m, const DrawSpec& d) {
	DrawRec rec; rec.id = d.id;
	std::vector<int> bound;
	uint64_t tview[3] = {};
	for (int t = 0; t < d.ntex; t++) { // PrepareGraphicsBindings: FindTexture + BindImage
		tview[t] = FindTexture(m, d.tex[t], d.tview[t], d.storage);
		auto& b = BindingOf(m, d.tex[t]);
		if (b.is_bound) b.force_general |= b.shader_write != d.storage;
		b.is_bound = true; b.shader_write |= d.storage; bound.push_back(d.tex[t]);
	}
	for (int c = 0; c < d.ncolor; c++) { // BindRenderTarget
		auto& b = BindingOf(m, d.color[c]);
		if (!b.is_target) NoteBindless(m, d.color[c]);
		b.is_target = true; bound.push_back(d.color[c]);
	}
	for (int c = 0; c < d.ncolor; c++) { // AcquireRenderTargets(Weave)
		const auto h = FindTarget(m, d.color[c], d.cview[c], false, 0);
		auto& b = BindingOf(m, d.color[c]);
		const uint32_t layout = b.is_bound ? General : ColorOpt;
		b.attachment_layout = layout; b.attachment_access = CARead | CAWrite;
		Transit(m, d.color[c], layout, b.attachment_access, static_cast<int>(d.cview[c] % Levels));
		rec.att.emplace_back(h, layout);
	}
	if (d.depth >= 0) {
		const uint64_t addr = 0x1000u + static_cast<uint64_t>(d.depth);
		bool meta_clear = false;
		if (OffGpuThread()) {
			if (d.dclear) Refuse("htile-borrado");
			bool exists = false;
			if (MetaCleared(m, addr, exists)) Refuse("htile-limpio");
			if (!exists) Refuse("htile-nuevo");
		}
		const auto h = FindTarget(m, d.depth, d.dview, true, addr);
		if (!OffGpuThread()) {
			std::scoped_lock lk(m.lock);
			if (d.dclear) m.meta[addr] |= 1u; // ClearMeta
			meta_clear = (m.meta[addr] & 1u) != 0;
			if (meta_clear) m.meta[addr] &= ~1u; // TouchMeta
		}
		auto& b = BindingOf(m, d.depth);
		b.attachment_layout = DSOpt; b.attachment_access = DSRead | DSWrite;
		Transit(m, d.depth, DSOpt, DSRead | DSWrite, static_cast<int>(d.dview % Levels));
		rec.att.emplace_back(h, DSOpt + (meta_clear || d.dclear ? 100u : 0u));
	}
	for (int t = 0; t < d.ntex; t++) { // descriptors: la transicion de cada textura y binding.layout
		const int i = d.tex[t]; auto& b = BindingOf(m, i);
		const int level = static_cast<int>(d.tview[t] % Levels);
		uint32_t want;
		if (b.is_target) { want = b.attachment_layout; Transit(m, i, want, b.attachment_access | ShaderRead | (b.shader_write ? ShaderWrite : 0), -1); }
		else if (b.force_general) { want = General; Transit(m, i, General, ShaderRead | (b.shader_write ? ShaderWrite : 0), -1); }
		else if (d.storage) { want = General; Transit(m, i, General, ShaderRead | ShaderWrite, level); }
		else { want = m.img[i].depth ? DSRO : SRO; Transit(m, i, want, ShaderRead, level); }
		uint32_t layout = 0;
		if (OffGpuThread()) { if (!t_w->ledger.ReadLayout(i, m.img[i].gen, layout)) { Distrust("disposicion-sin-transicion"); layout = General; } }
		else layout = m.img[i].state[level].layout;
		rec.tex.emplace_back(tview[t], layout);
	}
	for (uint32_t s = 0; s < d.sets; s++) (void)CommitSet(m, d.id);
	if (d.upload) (void)Upload(m, d.id, d.upload);
	rec.upload = d.upload;
	// ResetBindings
	if (OffGpuThread()) {
		for (int i: bound) { auto* b = t_w->overlay.Find(KeyOf(m, i)); if (!b) continue; if (b->is_target && BUGX != 8) t_w->ledger.NoteAcquire(D::Kind::Bindless, i, m.img[i].gen, 0, 0); if (BUGX != 9) *b = {}; }
		t_w->overlay.Clear();
	} else {
		for (int i: bound) { if (m.img[i].binding.is_target) NoteBindless(m, i); m.img[i].binding = {}; }
	}
	return rec;
}
// El estado de los subrecursos que usa el draw (para comparar al ejecutarse)
static void ExecState(Model& m, const DrawSpec& d, DrawRec& rec) {
	// (los subrecursos que leen o escriben sus vistas: el nivel de cada una)
	auto add = [&](int i, uint32_t view) { const uint32_t l = view % Levels; rec.exec.emplace_back(i * Levels + l, m.img[i].state[l]); };
	for (int c = 0; c < d.ncolor; c++) add(d.color[c], d.cview[c]);
	if (d.depth >= 0) add(d.depth, d.dview);
	for (int t = 0; t < d.ntex; t++) add(d.tex[t], d.tview[t]);
}
// weaveImageDebts.cpp WeavePayImageDebts (hilo GPU)
static bool Pay(Model& m, const D::Ledger& ledger, const std::vector<std::pair<int, uint32_t>>& descs,
                const std::vector<bool>& storage, const char*& why) {
#if BUGX != 14
	if (const char* reads = ledger.InPlaceReads([&](uint32_t desc) { return desc < storage.size() && storage[desc]; }); reads)
		return why = reads, false;
#endif
	for (const auto& e: ledger.Entries()) {
		if (e.kind == D::Kind::Transit && e.handle != 0 && e.handle != 0x100u + m.img[e.index].gen) return why = "imagen-otra-memoria", false;
		auto& im = m.img[e.index];
		if (im.gen != e.generation) return why = "imagen-ya-no-esta", false;
		if (e.kind == D::Kind::Texture || e.kind == D::Kind::Color || e.kind == D::Kind::Depth) {
			if (!im.registered || (e.kind != D::Kind::Depth && im.depth) || im.binding.needs_rebind ||
			    (e.kind == D::Kind::Texture && im.sparse && descs[e.desc].second % Levels < im.bound_first))
				return why = "objetivo-cambiado", false;
			if (BUGX != 2 && FindViewNoCreate(im, descs[e.desc].second) != e.view) return why = "vista-cambiada", false;
		}
		if (e.kind == D::Kind::Depth && e.meta_address) { bool ex = false; if ((MetaCleared(m, e.meta_address, ex) || !ex) && BUGX != 2) return why = "htile-cambiado", false; }
	}
	for (const auto& e: ledger.Entries()) {
		switch (e.kind) {
			case D::Kind::Texture: if (FindTexture(m, e.index, descs[e.desc].second) != e.view && BUGX != 2) return why = "vista-cambiada", false; break;
			case D::Kind::Color: (void)FindTarget(m, e.index, descs[e.desc].second, false, 0); break;
			case D::Kind::Depth: (void)FindTarget(m, e.index, descs[e.desc].second, true, e.meta_address); break;
			case D::Kind::Transit:
				if (e.in_place && BUGX != 11) { // (18/12 c) ya grabada en su sitio por el worker
					if (e.layout_read) {
						const uint32_t lvl = e.range.whole ? 0 : e.range.base_level;
						if (m.img[e.index].state[lvl].layout != e.layout) return why = "disposicion-distinta", false;
					}
					break;
				}
				Transit(m, e.index, e.layout, e.access, e.range.whole ? -1 : static_cast<int>(e.range.base_level));
				if (e.layout_read) {
					const uint32_t lvl = e.range.whole ? 0 : e.range.base_level;
					if (m.img[e.index].state[lvl].layout != e.layout) return why = "disposicion-distinta", false;
				}
				break;
			case D::Kind::Bindless: NoteBindless(m, e.index); break;
		}
	}
	return true;
}
// El calendario fijo del hilo GPU antes de cada parcela (bajo Hold y lock)
static void Mutate(Model& m, const Mutation& mu) {
	std::scoped_lock lk(m.lock); auto& im = m.img[mu.img];
	switch (mu.kind) {
		case 0: (void)FindView(m, im, mu.a); break;
		case 1: im.registered = !im.registered; break;
		case 2: im.gen++; im.views.clear(); for (auto& s: im.state) s = {}; im.registered = true; break; // recreada
		case 3: for (auto& [a, mask]: m.meta) if (a == 0x1000u + static_cast<uint64_t>(mu.img)) mask |= 1u; break; // HTile limpio
		case 4: im.sparse = true; im.bound_first = mu.a % (Levels + 1); break; // (niveles sin memoria otra vez)
		default: break;
	}
}

// --- Generador (Wolverine: pasadas) ---
// (17/12) SIM_STORAGE=n: un draw de cada n escribe sus texturas (storage); 400 por defecto.
static const uint32_t g_run_odds = std::getenv("SIM_RUN") ? static_cast<uint32_t>(std::strtoul(std::getenv("SIM_RUN"), nullptr, 10)) : 4u;
static const uint32_t g_storage_odds = std::getenv("SIM_STORAGE") ? static_cast<uint32_t>(std::strtoul(std::getenv("SIM_STORAGE"), nullptr, 10)) : 400u;
struct Gen {
	std::mt19937_64 r; int color[2] = {40, 41}; int depth = 48; uint32_t pass_left = 0;
	explicit Gen(uint64_t seed): r(seed) {}
	uint32_t U(uint32_t n) { return static_cast<uint32_t>(r() % n); }
	void Parcel(uint64_t first, std::vector<DrawSpec>& out, std::vector<Mutation>& mut) {
		out.clear(); mut.clear();
		bool new_pass = pass_left == 0;
		if (new_pass) { pass_left = 2 + U(6); color[0] = 40 + static_cast<int>(U(8)); color[1] = 40 + static_cast<int>((U(8) + 1) % 8); depth = 48 + static_cast<int>(U(8)); }
		pass_left--;
		const int ncolor = static_cast<int>(1 + U(2));
		for (uint32_t k = 0; k < DrawsPerParcel; k++) {
			DrawSpec d {}; d.id = first + k; d.ncolor = ncolor;
			for (int c = 0; c < ncolor; c++) { d.color[c] = color[c]; d.cview[c] = 0; }
			d.depth = U(10) == 0 ? -1 : depth; d.dview = 0; d.dclear = new_pass && k == 0 && U(3) == 0;
			d.ntex = static_cast<int>(1 + U(3));
			for (int t = 0; t < d.ntex; t++) { d.tex[t] = static_cast<int>(U(40)); d.tview[t] = U(3); }
			if (U(200) == 0) d.tex[0] = color[0]; // muestrea un objetivo de la parcela
			d.storage = U(g_storage_odds) == 0;
			d.upload = U(4) == 0 ? 0 : 16 + U(128); d.sets = U(3);
			out.push_back(d);
		}
		// (18/12 c) Una imagen escrita en varios draws (las R32Uint: el mismo nivel; a veces otro nivel u otro uso).
		if (U(g_run_odds) == 0) {
			const int img = static_cast<int>(U(40)); const uint32_t view = U(3);
			const uint32_t first = U(DrawsPerParcel / 2);
			for (uint32_t k = first; k < DrawsPerParcel; k++) {
				if (k != first && U(3) != 0) continue;
				auto& d = out[k]; d.ntex = 1 + (U(4) == 0); d.tex[0] = img; d.tview[0] = U(16) == 0 ? U(3) : view; d.storage = true;
				if (d.ntex == 2) { d.tex[1] = static_cast<int>(U(40)); d.tview[1] = U(3); }
			}
			if (U(8) == 0) { auto& d = out[DrawsPerParcel - 1]; d.storage = false; d.ntex = 1; d.tex[0] = img; } // leida
		}
		const uint32_t n = U(20) == 0 ? 1 + U(3) : 0;
		for (uint32_t k = 0; k < n; k++) { Mutation mu {static_cast<int>(U(5)), static_cast<int>(U(56)), U(3)}; if (mu.kind == 2 && U(8)) mu.kind = 0; mut.push_back(mu); }
	}
};
static void Init(Model& m) {
	for (int i = 0; i < static_cast<int>(NI); i++) {
		auto& im = m.img[i]; im.depth = i >= 48 && i < 56; im.pinned = i % 7 == 0; im.sparse = i < 40 && i % 2 == 0;
		if (i % 5 != 4) for (uint32_t v = 0; v < 3; v++) (void)FindView(m, im, v);
		if (im.depth) m.meta.emplace(0x1000u + static_cast<uint64_t>(i), 0u);
	}
}

// --- Parcelas del weave ---
struct Result { bool done = false, spoiled = false; const char* reason = nullptr; D::Ledger ledger; std::vector<bool> storage;
                std::vector<Placed> placed;
                std::vector<std::pair<int, uint32_t>> descs; std::vector<DrawRec> recs; std::vector<Up> ups; int slab = -1; uint32_t worker = 0;
                uint64_t used_tick = 0; };
struct Job { std::vector<DrawSpec> draws; Result res; std::atomic<int> state {0}; }; // 0 libre/cortada, 1 tomada, 2 hecha
struct Worker { WSlab slab[Slabs]; D::Slabs<Slabs> state; };
static Worker g_workers[NWorkers];
static std::atomic<uint64_t> g_gpu_tick {0};
struct Pending { uint32_t worker; int slab; std::vector<Up> uploads; std::vector<uint64_t> sets; };

int main(int argc, char** argv) {
	const uint64_t parcels = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000;
	const bool off = argc > 2 && std::string(argv[2]) == "off";
	Model ref, live; Init(ref); Init(live); uint64_t diffs = 0;
	Gen gr(1234), gl(1234);
	std::vector<DrawSpec> spec; std::vector<Mutation> mut;
	// Referencia: un hilo, en orden, con su propio modelo (el hilo GPU la avanza parcela a parcela, al lado).
	std::vector<DrawRec> ref_recs, live_recs; std::vector<BarrierEv> ref_bars; std::vector<uint32_t> ref_bar_draw;
	uint64_t moved = 0, with_writes = 0, with_placed = 0, placed_diffs = 0; // (17/12) barreras pagadas al principio que en un solo hilo iban tras un draw que usa el subrecurso
	// Vivo: 8 workers + hilo GPU + "GPU".
	if (!off) g_active.store(true);
	constexpr uint32_t Window = 64;
	std::vector<std::unique_ptr<Job>> jobs(Window);
	for (auto& j: jobs) j = std::make_unique<Job>();
	std::atomic<uint64_t> published {0}; std::atomic<bool> stop {false};
	std::atomic<uint64_t> next_take {0};
	std::vector<std::thread> threads;
	for (uint32_t w = 0; w < NWorkers && !off; w++) {
		threads.emplace_back([&, w] {
			t_thread = Thread::Worker; WorkerCtx ctx; t_w = &ctx;
			for (;;) {
				uint64_t p = next_take.load();
				if (p >= published.load(std::memory_order_acquire)) { if (stop.load()) return; std::this_thread::yield(); continue; }
				if (!next_take.compare_exchange_weak(p, p + 1)) continue;
				auto& job = *jobs[p % Window]; auto& res = job.res;
				res = Result {}; res.worker = w;
				auto& wk = g_workers[w];
				const uint32_t s = wk.state.Take([](uint64_t tick) { return g_gpu_tick.load(std::memory_order_acquire) >= tick; });
				if (s == D::Slabs<Slabs>::None) { res.spoiled = true; res.reason = "losa-ocupada"; job.state.store(2, std::memory_order_release); continue; }
				res.slab = static_cast<int>(s); wk.slab[s].used = 0; wk.slab[s].nsets = 0;
				ctx.ledger.Clear(); ctx.descs.clear(); ctx.overlay.Clear(); ctx.ups.clear(); ctx.storage.clear(); ctx.placed.clear(); ctx.slab = &wk.slab[s];
				for (auto& d: job.draws) {
					ctx.ledger.NextDraw();
					const char* why = nullptr;
					{
						const DrawScope scope(w);
						try { res.recs.push_back(TranslateDraw(live, d)); } catch (const Refused& r) { why = r.what; }
					}
					const char* dis = TakeDistrust(); if (!why) why = dis;
					if (why) { res.spoiled = true; res.reason = why; break; }
				}
				if (!res.spoiled) { res.ledger = ctx.ledger; res.descs = ctx.descs; res.ups = ctx.ups; res.storage = ctx.storage; res.placed = ctx.placed;
#if BUGX == 12
					for (auto& pl: res.placed) pl.draw = DrawsPerParcel - 1;
#endif
				} else res.recs.clear();
				ctx.slab = nullptr;
				job.state.store(2, std::memory_order_release);
			}
		});
	}
	// La "GPU": completa ticks con retraso y comprueba los bytes de las losas que leen.
	std::mutex gm; std::deque<std::pair<uint64_t, Pending>> inflight; std::atomic<uint64_t> submitted {0}; uint64_t stomped = 0;
	auto publish_tick = [&](uint64_t t) { if (g_gpu_tick.load() < t) g_gpu_tick.store(t, std::memory_order_release); };
	std::thread gpu([&] {
		for (;;) {
			std::optional<std::pair<uint64_t, Pending>> item;
			{ std::scoped_lock lk(gm); if (!inflight.empty() && inflight.front().first < submitted.load()) { item = std::move(inflight.front()); inflight.pop_front(); } }
			if (item) {
				const auto& pd = item->second; auto& sl = g_workers[pd.worker].slab[pd.slab];
				for (const auto& u: pd.uploads)
					for (uint32_t b = 0; b < u.bytes; b++) if (sl.data[u.off + b] != static_cast<uint8_t>(u.draw * 31u + b)) { stomped++; break; }
				for (size_t k = 0; k < pd.sets.size(); k++) if (sl.sets[k] != static_cast<uint32_t>(pd.sets[k])) stomped++;
				std::scoped_lock lk(gm);
				if (inflight.empty() || inflight.front().first > item->first) publish_tick(item->first);
				continue;
			}
			{ std::scoped_lock lk(gm); const uint64_t sub = submitted.load(); if (inflight.empty() || inflight.front().first >= sub) publish_tick(sub - 1); }
			if (stop.load()) { std::scoped_lock lk(gm); if (inflight.empty()) return; }
			std::this_thread::yield();
		}
	});
	uint64_t accepted = 0, distrusted = 0, bar_diffs = 0; std::map<std::string, uint64_t> reasons;
	auto submit_tick = [&] { submitted.fetch_add(1); };
	submitted.store(1);
	uint64_t gp = 0;
	std::vector<std::vector<DrawSpec>> specs(Window); std::vector<std::vector<Mutation>> muts(Window);
	auto publish = [&](uint64_t p) { auto& j = *jobs[p % Window]; gl.Parcel(p * DrawsPerParcel, j.draws, muts[p % Window]); j.state.store(0); published.store(p + 1, std::memory_order_release); };
	uint64_t pub = 0;
	for (; pub < std::min<uint64_t>(parcels, Window / 2); pub++) publish(pub);
	for (; gp < parcels; gp++) {
		auto& job = *jobs[gp % Window];
		ref_recs.clear(); live_recs.clear();
		{
			gr.Parcel(gp * DrawsPerParcel, spec, mut);
			for (auto& mu: mut) Mutate(ref, mu);
			const size_t r0 = ref.barriers.size();
			for (size_t k = 0; k < spec.size(); k++) { ref.cur_draw = static_cast<uint32_t>(k); auto rec = TranslateDraw(ref, spec[k]); ExecState(ref, spec[k], rec); ref_recs.push_back(std::move(rec)); }
			ref_bars.assign(ref.barriers.begin() + r0, ref.barriers.end()); ref.barriers.clear();
			ref_bar_draw.assign(ref.bar_draw.begin() + r0, ref.bar_draw.end()); ref.bar_draw.clear();
		}
		{ const Hold h; for (auto& mu: muts[gp % Window]) Mutate(live, mu); }
		const size_t b0 = live.barriers.size();
		bool done = false;
		if (!off) { while (job.state.load(std::memory_order_acquire) != 2) std::this_thread::yield(); }
		auto& res = job.res;
		if (!off && !res.spoiled) {
			const char* why = nullptr;
			if (Pay(live, res.ledger, res.descs, res.storage, why)) {
				// Lo grabado, despues de las deudas: cada draw se ejecuta con el estado de ahora.
				Pending pd {res.worker, res.slab, res.ups, {}};
				for (size_t k = 0; k < res.recs.size(); k++) {
					auto rec = res.recs[k]; ExecState(live, job.draws[k], rec);
					for (uint32_t s = 0; s < job.draws[k].sets; s++) pd.sets.push_back(rec.id);
					live_recs.push_back(std::move(rec));
				}
				res.used_tick = submitted.load();
				{ std::scoped_lock lk(gm); inflight.emplace_back(res.used_tick, std::move(pd)); }
				accepted++; done = true;
				for (const auto& e: res.ledger.Entries()) if (e.kind == D::Kind::Transit && (e.access & ShaderWrite)) { with_writes++; break; }
				// Barreras: por subrecurso, la misma secuencia que la referencia en esta parcela: las pagadas (al principio)
				// y luego las grabadas en su sitio por el worker (18/12 c), en orden de draw.
				struct LiveBar { BarrierEv ev; int64_t draw; };
				struct RefBar { BarrierEv ev; uint32_t draw; };
				std::map<uint32_t, std::vector<LiveBar>> a; std::map<uint32_t, std::vector<RefBar>> b;
				for (size_t k = b0; k < live.barriers.size(); k++) a[live.barriers[k].img * Levels + live.barriers[k].sub].push_back({live.barriers[k], -1});
				for (const auto& pl: res.placed) { a[pl.ev.img * Levels + pl.ev.sub].push_back({pl.ev, pl.draw}); if (pl.draw > 0) with_placed++; }
				for (auto& [sub, list]: a) std::stable_sort(list.begin(), list.end(), [](const LiveBar& x, const LiveBar& y) { return x.draw < y.draw; });
				for (size_t e = 0; e < ref_bars.size(); e++) b[ref_bars[e].img * Levels + ref_bars[e].sub].push_back({ref_bars[e], ref_bar_draw[e]});
				bool same = a.size() == b.size();
				for (auto& [sub, list]: a) {
					auto it = b.find(sub);
					if (it == b.end() || it->second.size() != list.size()) { same = false; continue; }
					for (size_t k = 0; k < list.size(); k++) {
						const auto& rb = it->second[k];
						if (!(list[k].ev == rb.ev)) { same = false; continue; }
						if (list[k].draw >= 0) { if (static_cast<uint32_t>(list[k].draw) != rb.draw) placed_diffs++; continue; }
						// Pagada al principio: adelanta los draws 0..draw-1; ninguno puede usar su subrecurso.
						for (uint32_t j = 0; j < rb.draw && j < ref_recs.size(); j++)
							for (const auto& [u, st]: ref_recs[j].exec) if (u == sub) { moved++; goto next_bar; }
					next_bar:;
					}
				}
				if (!same) bar_diffs++;
			} else { reasons[why]++; distrusted++; }
		} else if (!off) { reasons[res.reason ? res.reason : "?"]++; distrusted++; }
		if (!done) { // el hilo GPU la traduce el, en orden
			for (auto& d: job.draws) { auto rec = TranslateDraw(live, d); ExecState(live, d, rec); live_recs.push_back(std::move(rec)); }
		}
		live.barriers.clear(); live.bar_draw.clear();
		for (size_t k = 0; k < std::min(ref_recs.size(), live_recs.size()); k++) if (!(ref_recs[k] == live_recs[k])) diffs++;
		diffs += ref_recs.size() != live_recs.size();
		if (!off && res.slab >= 0) { g_workers[res.worker].state.Give(static_cast<uint32_t>(res.slab), BUGX == 4 ? 0 : res.used_tick); res.slab = -1; }
		if (gp % 4 == 3) submit_tick();
		if (pub < parcels) { publish(pub); pub++; }
	}
	submit_tick(); stop.store(true);
	for (auto& t: threads) t.join();
	gpu.join();
	// Comparaciones
	uint64_t final_diffs = 0;
	for (uint32_t i = 0; i < NI; i++) {
		auto &x = ref.img[i], &y = live.img[i];
		for (uint32_t l = 0; l < Levels; l++) final_diffs += !(x.state[l] == y.state[l]);
		final_diffs += x.views != y.views; final_diffs += x.uses != y.uses; final_diffs += x.marked != y.marked; final_diffs += x.gen != y.gen;
	}
	final_diffs += ref.meta != live.meta; final_diffs += ref.bindless_notes != live.bindless_notes;
	if (std::getenv("SIM_DEBUG")) {
		for (uint32_t i = 0; i < NI; i++) { auto &x = ref.img[i], &y = live.img[i];
			if (x.views != y.views || x.uses != y.uses || x.marked != y.marked || x.gen != y.gen || !(x.state[0] == y.state[0]) || !(x.state[1] == y.state[1]))
				std::printf("img %u: uses %u/%u marked %u/%u views %zu/%zu gen %u/%u\n", i, x.uses, y.uses, x.marked, y.marked, x.views.size(), y.views.size(), x.gen, y.gen); }
		std::printf("meta %d notes %llu/%llu\n", ref.meta == live.meta, (unsigned long long)ref.bindless_notes, (unsigned long long)live.bindless_notes);
	}
	std::printf("%s: %llu parcelas, %llu draws: %llu aceptadas (%.1f %%), %llu desconfiadas; DIFERENCIAS draws %llu, barreras %llu, "
	            "final %llu, movidas %llu; losas pisadas %llu\n", off ? "apagado" : "weave", (unsigned long long)parcels,
	            (unsigned long long)(parcels * DrawsPerParcel), (unsigned long long)accepted,
	            100.0 * static_cast<double>(accepted) / static_cast<double>(parcels), (unsigned long long)distrusted,
	            (unsigned long long)diffs, (unsigned long long)bar_diffs, (unsigned long long)final_diffs, (unsigned long long)moved, (unsigned long long)stomped);
	if (!off) std::printf("  aceptadas con escritura de shader: %llu; barreras grabadas en su sitio: %llu, fuera de su sitio %llu\n",
	                      (unsigned long long)with_writes, (unsigned long long)with_placed, (unsigned long long)placed_diffs);
	if (!off) { std::printf("  motivos:"); for (auto& [k, v]: reasons) std::printf(" %s=%llu", k.c_str(), (unsigned long long)v); std::printf("\n"); }
	// (18/12 c) Prueba directa de InPlaceReads: una imagen escrita en dos draws y leida por otra via en la parcela.
	uint64_t reads_missed = 0;
	for (int kind = 0; kind < 4; kind++) {
		D::Ledger l; l.NextDraw();
		const D::Range rg {0, 1, 0, 1, false};
		(void)l.NoteTransit(7, 1, D::Ledger::LayoutGeneral, D::Ledger::AccessShaderRead | D::Ledger::AccessShaderWrite, rg, true, false, false, 9);
		l.NextDraw(); bool ip = false, bar = false;
		(void)l.NoteTransit(7, 1, D::Ledger::LayoutGeneral, D::Ledger::AccessShaderRead | D::Ledger::AccessShaderWrite, rg, true, false, false, 9, &ip, &bar);
		if (!ip || !bar) reads_missed++;
		const D::Kind k = kind == 0 ? D::Kind::Texture : kind == 1 ? D::Kind::Color : kind == 2 ? D::Kind::Depth : D::Kind::Bindless;
		l.NoteAcquire(k, 7, 1, 1, 0);
		const char* why = nullptr;
#if BUGX != 14
		why = l.InPlaceReads([](uint32_t) { return false; });
#endif
		if (why == nullptr) reads_missed++;
		// (otra imagen o una textura de almacenamiento: nada)
		D::Ledger ok = l; (void)ok;
	}
	{
		D::Ledger l; l.NextDraw();
		const D::Range rg {0, 1, 0, 1, false};
		(void)l.NoteTransit(7, 1, D::Ledger::LayoutGeneral, D::Ledger::AccessShaderRead | D::Ledger::AccessShaderWrite, rg, true);
		l.NextDraw();
		const D::Range other {1, 1, 0, 1, false};
		if (l.NoteTransit(7, 1, D::Ledger::LayoutGeneral, D::Ledger::AccessShaderRead | D::Ledger::AccessShaderWrite, other, true) == nullptr) reads_missed++;
	}
	if (!off) std::printf("  prueba de InPlaceReads y rango distinto: fallos %llu\n", (unsigned long long)reads_missed);
	return diffs + bar_diffs + final_diffs + moved + stomped + placed_diffs + reads_missed != 0 || (!off && with_placed == 0) ? 1 : 0;
}
