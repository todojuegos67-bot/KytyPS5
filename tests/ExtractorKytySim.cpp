// (kyty-base-multihilo, paso 5-1b punto 3) Composicion del extractor T de una draw (src/graphics/guest_gpu/mt/extractor.h,
// codigo real) frente a la composicion serial, con dobles de las piezas y de las caches que respetan sus contratos:
//  - imagenes: id por desc; T (ResolveImageMt) solo acierta sin cambios pendientes; M (FindImage) crea o re-registra
//    (id nuevo) y AJUSTA la desc en sitio a veces (formato de vista), como FindImage;
//  - buferes: sellos de pagina = epoca de CPU + 1 (LookupBufferMh); M (ObtainBuffer) sube y sella; ClampRangeSize es M
//    (T: FullyCommittedMt, rango entero o corte); la CPU escribe paginas a la vez (otro hilo);
//  - programas: PrepareProgramIntoMt falla sin codigo registrado; FindProgramMt da el publicado por Get, o motivo 2
//    (memoria escrita por la GPU) o 3 (plan descargado); el hilo de render recompila (id nuevo) a ratos;
//  - texturas (desc-mt): ResolveTextureDescT da la desc publicada por la M (ResolveTexture) o "sin publicar"; las de
//    almacenamiento, "no cubierta";
//  - formatos de profundidad: tabla sin cerrojo; uno solo se publica en la M (corte FormatoSinPublicar);
//  - pipelines: indice de solo insercion (FindGraphicsFast), M crea.
// Traductores (N=1 o N=1-8 hilos) extraen y sondean cada draw de un trozo mientras el hilo de render materializa en orden
// (una sola M por draw, la serial: sus ids validan los aciertos; si difieren, descarte) y la CPU escribe.
// Se compara la draw compuesta (destinos, programas, topologia/reinicio, texturas, V#, vertices, indices, pipeline,
// emision y datos de los ganchos) con la serial: 0 diferencias. Ademas: 0 caminos especiales sin cortar, 0 cortes de
// camino especial de mas, 0 M llamadas desde un traductor (contadas).
// Controles (error metido a proposito, todos deben detectarse): un camino especial que no corta (DepthStencilCopy), una M
// llamada en T (Get en vez de FindProgramMt), un dato de gancho perdido (alpha_to_mask).
//   g++ -std=c++20 -O2 -pthread -I src tests/ExtractorKytySim.cpp -o /tmp/extsim && /tmp/extsim 1000000 3
//   (TSan) g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/ExtractorKytySim.cpp -o /tmp/extsim_t && /tmp/extsim_t 40000 3
#include "graphics/guest_gpu/mt/extractor.h"
#include "graphics/guest_gpu/mt/flips.h"
#include "graphics/guest_gpu/mt/mtTrad.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;
using Trad::Motivo;
using Extractor::Rango;

namespace {

constexpr uint64_t PG = 4096;
constexpr uint32_t NP = 64;  // paginas (direcciones PG .. PG*(NP+1))
constexpr uint32_t KI = 32;  // huecos de imagen
constexpr uint32_t KV = 12;  // programas
constexpr uint32_t KT = 16;  // T#
constexpr uint32_t KPIPE = 1u << 20;

// ---------------- registros sinteticos de una draw ----------------
struct Rt {
	uint64_t addr = 0;
	uint8_t  fmt  = 0; // 0 invalido
};
struct Tex {
	uint8_t clave = 0, almacen = 0;
};
struct Regs {
	bool     salta = false, captura = false, pase_nativo = false, efecto = false;
	uint8_t  modo_color = 0; // 2,5,6 metadatos; 3 resolve
	bool     prof_a_color = false, copia_ds = false;
	bool     vs_valido = true;
	uint8_t  prim = 1;     // 0 nada, 1..5 validos (5 = rect list), 6 legacy (solo auto), 7 desconocido
	uint8_t  reinicio = 0; // 0 no, 1 nativo, 2 indice propio
	Rt       rt[8];
	uint8_t  mascara = 1;
	uint64_t prof_addr = 0;
	uint8_t  prof_fmt  = 0; // 0 invalido, 3: formato que pide la tabla
	bool     ps_valido = true, ps_salida = true, ps_lado = false;
	uint8_t  vs = 0, ps = 0;
	bool     malla = false, escribe = false, gds = false, dma = false, rect_sin_salidas = false;
	uint8_t  nt[2] {}, nb[2] {};
	Tex      tex[2][4];
	Rango    vsharp[2][4];
	uint8_t  nvb = 0;
	Rango    vb[4];
	int32_t  index_offset = 0;
	uint32_t inst_offset  = 0;
	bool     alpha = false;
	bool     blend0 = false, zt = false, zw = false; // (particulas RT: mezcla del destino 0, prueba/escritura de profundidad)
};

// ---------------- el mundo (caches) ----------------
struct Desc {
	uint64_t addr = 0;
	uint8_t  fmt = 0, vfmt = 0, tipo = 0; // tipo 0 color, 1 prof, 2 textura
	bool     operator==(const Desc&) const = default;
};
inline uint32_t HuecoImg(const Desc& d) { return static_cast<uint32_t>((d.addr / PG * 7 + d.fmt * 3 + d.tipo) % KI); }
inline Desc     DescDeTextura(uint8_t clave) { return {PG * (1 + (clave * 5u) % NP), static_cast<uint8_t>(1 + clave % 3), static_cast<uint8_t>(1 + clave % 3), 2}; }

thread_local bool t_trad = false;

struct Mundo {
	std::array<std::atomic<uint32_t>, NP> cpu_ep {}, sello {};
	std::array<bool, NP>                  sin_mapa {};
	std::array<std::atomic<uint32_t>, KI> img_id {};
	std::array<std::atomic<uint8_t>, KI>  img_sucio {};
	std::atomic<uint32_t>                 next_id {1};
	std::array<bool, KV>                  prog_reg {}, prog_gpu {};
	std::array<std::atomic<uint32_t>, KV> prog_pub {};
	std::array<std::atomic<uint8_t>, KV>  prog_desc {};
	std::array<std::atomic<uint32_t>, KT> tex_pub {};
	std::atomic<bool>                     fmt_pub {false};
	std::array<std::atomic<uint64_t>, KPIPE> pipe_key {};
	std::array<std::atomic<uint32_t>, KPIPE> pipe_id {};
	std::atomic<uint64_t>                 m_en_t {0};
	Flips::Tabla                          flips;      // (codigo real: lo publicado para el extractor)
	std::array<uint64_t, 4>               gflips {};  // (el doble de FrameGen::g_flips: solo el hilo de render)
	uint32_t                              gflip_sig = 0;
	bool                                  rt_particulas = false, particula_nativa = false;
	// FrameGen::PrepareInputs (hilo de render): registra el flip; con KYTY_MT=1, Flips::Publica.
	void RegistraFlip(uint64_t dir) {
		if (std::find(gflips.begin(), gflips.end(), dir) == gflips.end()) gflips[gflip_sig++ % gflips.size()] = dir;
		Flips::Publica(dir, PG, flips);
	}
	bool EsFlip(uint64_t dir) const { return std::find(gflips.begin(), gflips.end(), dir) != gflips.end(); }
	uint32_t                              pipes = 0; // (solo el hilo de render)

	void NotaM() {
		if (t_trad) m_en_t.fetch_add(1, std::memory_order_relaxed);
	}
	// ---- M (hilo de render) ----
	uint32_t FindImage(Desc& d) { // ajusta la desc en sitio (formato de vista) como FindImage
		NotaM();
		if (d.fmt == 2 && d.tipo == 0) d.vfmt = 7;
		const uint32_t h  = HuecoImg(d);
		uint32_t       id = img_id[h].load(std::memory_order_acquire);
		if (img_sucio[h].exchange(0, std::memory_order_acq_rel) != 0 || id == 0) {
			id = next_id.fetch_add(1, std::memory_order_relaxed);
			img_id[h].store(id, std::memory_order_release);
		}
		return id;
	}
	uint64_t Obtain(Rango r) {
		NotaM();
		uint64_t v = 1469598103934665603ull;
		for (uint64_t p = r.dir / PG; p <= (r.dir + r.tam - 1) / PG; ++p) {
			const uint32_t i  = static_cast<uint32_t>((p - 1) % NP);
			const uint32_t ep = cpu_ep[i].load(std::memory_order_acquire);
			sello[i].store(ep + 1, std::memory_order_release);
			v = (v ^ (ep + p * 977)) * 1099511628211ull;
		}
		return v;
	}
	uint64_t Clamp(Rango r) { // ClampRangeSize (M): hasta la primera pagina sin mapa
		NotaM();
		for (uint64_t p = r.dir / PG; p <= (r.dir + r.tam - 1) / PG; ++p)
			if (sin_mapa[(p - 1) % NP]) return p * PG > r.dir ? p * PG - r.dir : 0;
		return r.tam;
	}
	uint32_t Get(uint8_t k) {
		NotaM();
		prog_desc[k].store(0, std::memory_order_relaxed);
		uint32_t id = prog_pub[k].load(std::memory_order_acquire);
		if (id == 0) {
			id = next_id.fetch_add(1, std::memory_order_relaxed);
			prog_pub[k].store(id, std::memory_order_release);
		}
		return id;
	}
	std::pair<Desc, uint32_t> ResolveTexture(uint8_t clave) {
		NotaM();
		Desc d = DescDeTextura(clave);
		tex_pub[clave].store(1u + clave, std::memory_order_release);
		return {d, FindImage(d)};
	}
	void FmtDecodifica() {
		NotaM();
		fmt_pub.store(true, std::memory_order_release);
	}
	uint32_t CreatePipeline(uint64_t key) {
		NotaM();
		for (uint32_t i = static_cast<uint32_t>(key % KPIPE);; i = (i + 1) % KPIPE) {
			const uint64_t k = pipe_key[i].load(std::memory_order_acquire);
			if (k == key) return pipe_id[i].load(std::memory_order_acquire);
			if (k == 0) {
				if (++pipes > KPIPE / 2) std::abort(); // (indice de la prueba lleno)
				pipe_id[i].store(next_id.fetch_add(1, std::memory_order_relaxed), std::memory_order_relaxed);
				pipe_key[i].store(key, std::memory_order_release);
				return pipe_id[i].load(std::memory_order_relaxed);
			}
		}
	}
	// ---- T (cualquier hilo) ----
	uint32_t TImagen(const Desc& d) const {
		const uint32_t h = HuecoImg(d);
		if (img_sucio[h].load(std::memory_order_acquire) != 0) return 0;
		return img_id[h].load(std::memory_order_acquire);
	}
	bool TBufer(Rango r, uint64_t& v) const {
		v = 1469598103934665603ull;
		for (uint64_t p = r.dir / PG; p <= (r.dir + r.tam - 1) / PG; ++p) {
			const uint32_t i  = static_cast<uint32_t>((p - 1) % NP);
			const uint32_t ep = cpu_ep[i].load(std::memory_order_acquire);
			if (sello[i].load(std::memory_order_acquire) != ep + 1) return false;
			v = (v ^ (ep + p * 977)) * 1099511628211ull;
		}
		return true;
	}
	bool TComprometida(Rango r) const {
		for (uint64_t p = r.dir / PG; p <= (r.dir + r.tam - 1) / PG; ++p)
			if (sin_mapa[(p - 1) % NP]) return false;
		return true;
	}
	uint32_t TPipeline(uint64_t key) const {
		for (uint32_t i = static_cast<uint32_t>(key % KPIPE);; i = (i + 1) % KPIPE) {
			const uint64_t k = pipe_key[i].load(std::memory_order_acquire);
			if (k == key) return pipe_id[i].load(std::memory_order_acquire);
			if (k == 0) return 0;
		}
	}
};

inline uint64_t Mezcla(uint64_t h, uint64_t v) { return (h ^ (v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2))) * 0x100000001b3ull; }

struct ColorP {
	Desc     desc;
	uint32_t slot = 0;
};
struct Programas {
	uint32_t vs = 0, ps = 0; // ids
	uint8_t  kvs = 0, kps = 0;
};
// La clave de pipeline (formatos de vista tal cual estan: los ajustes de la M la cambian -> otro pipeline -> descarte).
uint64_t ClaveDe(const ColorP* c, uint32_t n, bool con_prof, uint8_t prof_fmt, uint32_t vs, uint32_t ps, uint8_t topo,
                 bool reinicio, bool ps_activo) {
	uint64_t h = 1;
	for (uint32_t i = 0; i < n; ++i) h = Mezcla(Mezcla(h, c[i].slot), c[i].desc.vfmt * 31u + c[i].desc.fmt);
	h = Mezcla(h, con_prof ? 100u + prof_fmt : 0u);
	h = Mezcla(Mezcla(Mezcla(h, vs), ps_activo ? ps : 0u), topo * 2u + (reinicio ? 1u : 0u));
	return h | 1u;
}

// ---------------- la cache que ve el sondeo ----------------
struct CacheSim {
	using PetImagen   = Desc;
	using PetBufer    = Rango;
	using PetPipeline = uint64_t;
	using HitB        = uint64_t;
	using Ticket      = uint32_t;
};
using Ctx = Trad::Ctx<CacheSim::HitB, CacheSim::Ticket>;

enum class Error { Ninguno, EspecialNoCorta, MEnT, GanchoPerdido, FlipNoCorta };
constexpr uint64_t FlipDir(uint32_t k) { return PG * (1 + 7 * (k % 3)); } // (las imagenes de flip del juego)

// ---------------- el doble de la Fuente (solo T) ----------------
struct FuenteSim {
	using Cache     = CacheSim;
	using Color     = ColorP;
	using Prof      = Desc;
	using Topo      = uint8_t;
	using DescTex   = Desc;
	using Clave     = uint64_t;
	using Programas = ::Programas;

	const Regs* r   = nullptr;
	Mundo*      w   = nullptr;
	Error       err = Error::Ninguno;

	Motivo EspecialRegistros(const Extractor::Entrada& e) const {
		if (r->salta) return Motivo::SaltoShader;
		if (e.cuenta == 0 || e.instancias == 0) return Motivo::DrawVacia;
		if (r->modo_color == 2 || r->modo_color == 5 || r->modo_color == 6 || r->prof_a_color ||
		    (r->copia_ds && err != Error::EspecialNoCorta))
			return Motivo::CopiaEspecial;
		if (!r->vs_valido) return Motivo::DrawVacia;
		if (e.indexada && e.tipo_indice != 0 && e.tipo_indice != 1) return Motivo::IndicesNoCubiertos;
		if (e.indirecta || e.gpu_args != 0) return Motivo::Indirecta;
		if (e.run_directo) return Motivo::EfectoDraw;
		if (r->captura) return Motivo::Captura;
		if (r->pase_nativo) return Motivo::PaseNativo;
		if (r->efecto) return Motivo::EfectoDraw;
		if (r->modo_color == 3 && r->rt[0].addr != 0 && r->rt[1].addr != 0 && r->rt[0].fmt != 0 && r->rt[1].fmt != 0)
			return Motivo::CopiaEspecial;
		return Motivo::Ninguno;
	}
	bool Topologia(const Extractor::Entrada& e, Topo& t, bool& reinicio, bool& lee) const {
		reinicio = lee = false;
		if (r->prim == 0 || r->prim == 7 || (r->prim == 6 && e.indexada)) return false;
		t = r->prim;
		if (!e.indexada || r->reinicio == 0 || (r->prim != 2 && r->prim != 3 && r->prim != 4)) return true;
		if (r->reinicio == 1) return reinicio = true;
		lee = true;
		return true;
	}
	bool SlotColor(uint32_t s) const { return s == 0 || (((r->mascara >> s) & 1u) != 0 && r->rt[s].addr != 0); }
	bool DecodificaColor(Color& c, uint32_t /*slice*/, uint32_t s) const {
		if (r->rt[s].addr == 0 || r->rt[s].fmt == 0) return false;
		c = {{r->rt[s].addr, r->rt[s].fmt, r->rt[s].fmt, 0}, s};
		return true;
	}
	bool DecodificaProf(Prof& p, bool& corte) const {
		corte = false;
		if (r->prof_addr == 0 || r->prof_fmt == 0) return false;
		if (r->prof_fmt == 3 && !w->fmt_pub.load(std::memory_order_acquire)) return corte = true, false;
		p = {r->prof_addr, r->prof_fmt, r->prof_fmt, 1};
		return true;
	}
	bool   PsActivo() const { return r->ps_valido && (r->ps_salida || r->ps_lado); }
	Motivo EspecialDestinos(const Extractor::Entrada& e, Extractor::Plan<FuenteSim>& p) const {
		for (bool estable = false; !estable;) { // (como extractorKyty.cpp: misma epoca para todos los destinos)
			p.epoca_flips = Flips::Epoca(w->flips);
			estable       = true;
			for (uint32_t i = 0; i < p.num_colores && estable; ++i) {
				uint64_t ep = 0;
				if (Flips::Solapa(p.colores[i].desc.addr, PG, ep, w->flips) && err != Error::FlipNoCorta)
					return Motivo::PaseNativo;
				estable = ep == p.epoca_flips;
			}
		}
		const bool full_screen = !e.indirecta && e.gpu_args == 0 && e.cuenta <= 6 && e.instancias <= 1;
		if (w->rt_particulas && p.num_colores > 0 && r->blend0 && !(p.con_prof && r->zw) && (p.con_prof && r->zt) &&
		    !full_screen)
			return Motivo::PaseNativo;
		return Motivo::Ninguno;
	}
	Motivo BuscaProgramas(const Color*, uint32_t, bool ps_activo, Programas& out) const {
		const auto busca = [&](uint8_t k, uint32_t& id) {
			if (err == Error::MEnT) return id = w->Get(k), Motivo::Ninguno; // (control: una M en T)
			if (!w->prog_reg[k]) return Motivo::FalloPrograma;              // PrepareProgramIntoMt
			if (w->prog_gpu[k]) return Motivo::MemoriaGpu;
			if (w->prog_desc[k].load(std::memory_order_acquire) != 0) return Motivo::PlanDescargado;
			id = w->prog_pub[k].load(std::memory_order_acquire);
			return id != 0 ? Motivo::Ninguno : Motivo::FalloPrograma;
		};
		out      = {};
		out.kvs  = r->vs;
		out.kps  = r->ps;
		if (r->malla) return Motivo::Malla; // (PrepareProgramIntoMt del VS da threads_num de mesh)
		if (ps_activo && !w->prog_reg[r->ps] && err != Error::MEnT) return Motivo::FalloPrograma;
		if (ps_activo)
			if (const Motivo m = busca(r->ps, out.ps); m != Motivo::Ninguno) return m;
		return busca(r->vs, out.vs);
	}
	Motivo EspecialProgramas(const Extractor::Entrada& e, const Programas& pr, bool ps_activo, Topo t) const {
		if (w->particula_nativa && pr.kvs < 2) return Motivo::PaseNativo; // (ParticleNativeVs: lista fija)
		if (!e.indexada && t == 5 && r->nvb == 0 && r->rect_sin_salidas && ps_activo) return Motivo::DrawVacia;
		if (r->escribe) return Motivo::EfectoDraw;
		if (r->gds) return Motivo::MemoriaGpu;
		if (r->dma) return Motivo::Bda;
		return Motivo::Ninguno;
	}
	uint32_t NumTexturas(const Programas&, uint32_t et) const { return r->nt[et]; }
	bool     DescTextura(const Programas&, uint32_t et, uint32_t i, DescTex& d, uint32_t& motivo) const {
		const Tex& t = r->tex[et][i];
		if (t.almacen) return motivo = 1, false;
		if (w->tex_pub[t.clave].load(std::memory_order_acquire) != 1u + t.clave) return motivo = 2, false;
		d = DescDeTextura(t.clave);
		return motivo = 0, true;
	}
	uint32_t NumBuferes(const Programas&, uint32_t et) const { return r->nb[et]; }
	Rango    VSharp(const Programas&, uint32_t et, uint32_t i) const { return r->vsharp[et][i]; }
	void     RangosVertices(const Programas&, std::vector<Rango>& out) const { // (PlanificaRangosVertices: orden y union)
		std::array<Rango, 4> v {};
		uint32_t             n = 0;
		for (uint32_t i = 0; i < r->nvb; ++i)
			if (r->vb[i].tam != 0) v[n++] = r->vb[i];
		for (uint32_t i = 1; i < n; ++i) // (orden por direccion: insercion)
			for (uint32_t j = i; j > 0 && v[j].dir < v[j - 1].dir; --j) std::swap(v[j], v[j - 1]);
		out.clear();
		for (uint32_t i = 0; i < n; ++i) {
			if (!out.empty() && out.back().dir + out.back().tam >= v[i].dir) {
				out.back().tam = std::max(out.back().dir + out.back().tam, v[i].dir + v[i].tam) - out.back().dir;
				continue;
			}
			out.push_back(v[i]);
		}
	}
	uint32_t TamIndice(const Extractor::Entrada& e) const { return e.tipo_indice == 1 ? 4u : 2u; }
	bool     Comprometida(uint64_t d, uint64_t t) const { return w->TComprometida({d, t}); }
	Desc     PetColor(const Color& c) const { return c.desc; }
	Desc     PetProf(const Prof& p) const { return p; }
	Desc     PetTextura(const DescTex& d) const { return d; }
	Rango    PetBufer(Rango x) const { return x; }
	void     ConstruyeClave(const Extractor::Plan<FuenteSim>& p, Clave& k) const {
		k = ClaveDe(p.colores.data(), p.num_colores, p.con_prof, p.prof.fmt, p.prog.vs, p.prog.ps, p.topologia, p.reinicio,
		            p.ps_activo);
	}
	uint64_t PetPipe(const Clave& k) const { return k; }
	void     Emision(const Extractor::Entrada& e, const Programas&, Extractor::Emision& out) const {
		out                = {};
		out.first_instance = r->inst_offset;
		if (e.indexada) {
			out.indexada      = true;
			out.state_offsets = e.base_vertex == 0;
			out.vertex_offset = r->index_offset + e.base_vertex;
		} else {
			out.first_vertex = static_cast<uint32_t>(r->index_offset + static_cast<int32_t>(e.primer_vertice));
		}
	}
	bool AlphaToMask(const Programas&, bool ps_activo) const { return err != Error::GanchoPerdido && ps_activo && r->alpha; }
};

// ---------------- la draw compuesta (normalizada) ----------------
struct BufV {
	Rango    r;
	uint64_t ver = 0;
	bool     operator==(const BufV&) const = default;
};
struct Ganchos { // ObservacionDraw + ShaderAlphaToMaskNoteDraw
	uint32_t              vs = 0, ps = 0;
	bool                  ps_activo = false, alpha = false;
	std::vector<uint64_t> colores; // (direccion, formato de vista, id)
	uint64_t              prof = 0;
	bool                  operator==(const Ganchos&) const = default;
};
struct Compuesta {
	bool                  especial = false;
	std::vector<uint64_t> colores; // slot, desc (tras la M), id
	uint64_t              prof = 0;
	bool                  ps_activo = false;
	uint32_t              vs = 0, ps = 0;
	uint8_t               topo = 0;
	bool                  reinicio = false;
	std::vector<uint64_t> tex[2];
	std::vector<BufV>     buf[2];
	std::vector<BufV>     vert;
	BufV                  idx;
	uint32_t              pipe = 0;
	Extractor::Emision    emision;
	Ganchos               g;
	bool                  operator==(const Compuesta&) const = default;
};
inline uint64_t CodDesc(const Desc& d, uint32_t id) { return Mezcla(Mezcla(Mezcla(d.addr, d.fmt), d.vfmt * 4u + d.tipo), id); }

// Lo que la M serial da y con lo que se validan los aciertos (en el orden de Necesidades).
struct ResultadoM {
	std::vector<uint32_t> imagenes;
	std::vector<uint64_t> buferes;
	uint32_t              vs = 0, ps = 0, pipe = 0;
};

// ---------------- el camino serial (DrawIndex / DrawAuto con sus M), copia independiente ----------------
Compuesta SerialCompone(Mundo& w, const Regs& r, const Extractor::Entrada& e, ResultadoM& m) {
	Compuesta c;
	m = {};
	const auto especial = [&] {
		c.especial = true;
		return c;
	};
	if (r.salta || e.cuenta == 0 || e.instancias == 0) return especial();
	if (r.modo_color == 2 || r.modo_color == 5 || r.modo_color == 6 || r.prof_a_color || r.copia_ds) return especial();
	if (!r.vs_valido) return especial();
	if (e.indexada && r.prim != 0 && r.prim != 7 && r.prim != 6 && (e.tipo_indice != 0 && e.tipo_indice != 1))
		return especial(); // (8 bits: expandidos en la CPU; otro: salida fatal)
	if (e.indirecta || e.gpu_args != 0 || e.run_directo || r.captura || r.pase_nativo || r.efecto) return especial();
	bool reinicio = false;
	if (e.indexada) {
		if (r.prim == 0 || r.prim == 7 || r.prim == 6) return especial();
		if (r.reinicio != 0 && (r.prim == 2 || r.prim == 3 || r.prim == 4)) reinicio = r.reinicio == 1; // (2: lee los indices; no estan)
	}
	// PrepareDrawRenderState
	if (r.modo_color == 3 && r.rt[0].addr != 0 && r.rt[1].addr != 0 && r.rt[0].fmt != 0 && r.rt[1].fmt != 0) {
		Desc a {r.rt[0].addr, r.rt[0].fmt, r.rt[0].fmt, 0}, b {r.rt[1].addr, r.rt[1].fmt, r.rt[1].fmt, 0};
		(void)w.FindImage(a), (void)w.FindImage(b); // (ResolveColorTargets)
		return especial();
	}
	std::array<ColorP, 8> col {};
	uint32_t              nc = 0;
	for (uint32_t s = 0; s < 8; ++s) {
		if (!(s == 0 || (((r.mascara >> s) & 1u) != 0 && r.rt[s].addr != 0))) continue;
		if (r.rt[s].addr == 0 || r.rt[s].fmt == 0) continue;
		col[nc] = {{r.rt[s].addr, r.rt[s].fmt, r.rt[s].fmt, 0}, s};
		const uint32_t id = w.FindImage(col[nc].desc);
		m.imagenes.push_back(id);
		c.colores.push_back(Mezcla(s, CodDesc(col[nc].desc, id)));
		++nc;
	}
	bool con_prof = false;
	Desc prof {};
	if (r.prof_addr != 0 && r.prof_fmt != 0) {
		if (r.prof_fmt == 3) w.FmtDecodifica();
		prof     = {r.prof_addr, r.prof_fmt, r.prof_fmt, 1};
		const uint32_t id = w.FindImage(prof);
		m.imagenes.push_back(id);
		c.prof   = CodDesc(prof, id);
		con_prof = true;
	}
	c.ps_activo = r.ps_valido && (r.ps_salida || r.ps_lado);
	if (nc == 0 && !con_prof && !c.ps_activo) return especial();
	uint8_t topo = 0;
	if (!e.indexada) {
		if (r.prim == 0 || r.prim == 7) return especial();
		topo = r.prim;
	} else {
		topo = r.prim;
	}
	// RefreshShaders
	if (r.malla) return especial();
	if (c.ps_activo) c.ps = m.ps = w.Get(r.ps);
	c.vs = m.vs = w.Get(r.vs);
	if (!e.indexada && topo == 5 && r.nvb == 0 && r.rect_sin_salidas && c.ps_activo) return especial();
	c.topo     = topo;
	c.reinicio = reinicio;
	// ExecutePreparedDraw: escrituras de shader (barrera tras la draw: otro camino). GDS y BDA: draw normal con sus M
	// (GetGdsBuffer, PrepareBda); el traductor los corta (MemoriaGpu, Bda), no son camino especial.
	if (r.escribe) return especial();
	// PrepareBindingsInto (texturas) y FindBuffers (V#), por etapa
	const uint32_t etapas = c.ps_activo ? 2u : 1u;
	for (uint32_t et = 0; et < etapas; ++et)
		for (uint32_t i = 0; i < r.nt[et]; ++i) {
			if (r.tex[et][i].almacen) { // (ResolveTextureUncached: almacenamiento; mismo FindImage)
				Desc           d  = DescDeTextura(r.tex[et][i].clave);
				const uint32_t id = w.FindImage(d);
				m.imagenes.push_back(id);
				c.tex[et].push_back(CodDesc(d, id) ^ 0x5u);
				continue;
			}
			const auto [d, id] = w.ResolveTexture(r.tex[et][i].clave);
			m.imagenes.push_back(id);
			c.tex[et].push_back(CodDesc(d, id));
		}
	for (uint32_t et = 0; et < etapas; ++et)
		for (uint32_t i = 0; i < r.nb[et]; ++i) {
			const Rango v = r.vsharp[et][i];
			if (v.dir == 0 || v.tam == 0) {
				c.buf[et].push_back({});
				continue;
			}
			const uint64_t tam = w.Clamp(v);
			if (tam == 0) {
				c.buf[et].push_back({});
				continue;
			}
			const uint64_t ver = w.Obtain({v.dir, tam});
			m.buferes.push_back(ver);
			c.buf[et].push_back({{v.dir, tam}, ver});
		}
	// AcquireVertexBuffers (copia propia del orden y la union) y PrepareIndexBuffer
	std::vector<Rango> vs;
	for (uint32_t i = 0; i < r.nvb; ++i)
		if (r.vb[i].tam != 0) vs.push_back(r.vb[i]);
	std::stable_sort(vs.begin(), vs.end(), [](const Rango& a, const Rango& b) { return a.dir < b.dir; });
	std::vector<Rango> unidos;
	for (const Rango& x: vs) {
		if (!unidos.empty() && unidos.back().dir + unidos.back().tam >= x.dir) {
			unidos.back().tam = std::max(unidos.back().dir + unidos.back().tam, x.dir + x.tam) - unidos.back().dir;
		} else {
			unidos.push_back(x);
		}
	}
	for (const Rango& x: unidos) {
		const uint64_t tam = w.Clamp(x);
		if (tam == 0) {
			c.vert.push_back({});
			continue;
		}
		const uint64_t ver = w.Obtain({x.dir, tam});
		m.buferes.push_back(ver);
		c.vert.push_back({{x.dir, tam}, ver});
	}
	if (e.indexada) {
		const Rango x {e.dir_indices, static_cast<uint64_t>(e.cuenta) * (e.tipo_indice == 1 ? 4u : 2u)};
		const uint64_t ver = w.Obtain(x);
		m.buferes.push_back(ver);
		c.idx = {x, ver};
	}
	// Grupo 2 (ExecutePreparedDraw): pase de flip (FlipSlot/BeforeFlipDraw/UpscaleComposite/AfterDraw), particulas RT
	// (BeforeSceneDraw), ParticleNativeCapture: otro camino.
	for (uint32_t i = 0; i < nc; ++i)
		if (w.EsFlip(r.rt[col[i].slot].addr)) return especial();
	if (w.rt_particulas && nc > 0 && r.blend0 && !(con_prof && r.zw) && (con_prof && r.zt) &&
	    !(!e.indirecta && e.gpu_args == 0 && e.cuenta <= 6 && e.instancias <= 1))
		return especial();
	if (w.particula_nativa && r.vs < 2) return especial();
	// CreateGraphicsPipeline: con las desc que dejo la M
	c.pipe = m.pipe = w.CreatePipeline(ClaveDe(col.data(), nc, con_prof, prof.fmt, c.vs, c.ps, topo, reinicio, c.ps_activo));
	// emision
	c.emision.first_instance = r.inst_offset;
	if (e.indexada) {
		c.emision.indexada      = true;
		c.emision.state_offsets = e.base_vertex == 0;
		c.emision.vertex_offset = r.index_offset + e.base_vertex;
	} else {
		c.emision.first_vertex = static_cast<uint32_t>(r.index_offset + static_cast<int32_t>(e.primer_vertice));
	}
	// ganchos (ObservaDraw tras PrepareBindings; ShaderAlphaToMaskNoteDraw en RefreshShaders)
	c.g.vs        = c.vs;
	c.g.ps        = c.ps;
	c.g.ps_activo = c.ps_activo;
	c.g.alpha     = c.ps_activo && r.alpha;
	for (uint32_t i = 0; i < nc; ++i) c.g.colores.push_back(CodDesc(col[i].desc, m.imagenes[i]));
	c.g.prof = con_prof ? CodDesc(prof, m.imagenes[nc]) : 0;
	return c;
}

// La draw desde el plan del extractor: lo T del plan + lo que da la M (ids validados, desc ajustada en sitio sobre el plan
// como hace FindImage, versiones de buferes).
Compuesta DesdePlan(Mundo& w, Extractor::Plan<FuenteSim>& p, const std::vector<uint32_t>& img,
                    const std::vector<uint64_t>& buf, uint32_t pipe) {
	Compuesta c;
	size_t    ii = 0, bi = 0;
	for (uint32_t i = 0; i < p.num_colores; ++i) {
		auto& d = p.colores[i].desc;
		if (d.fmt == 2 && d.tipo == 0) d.vfmt = 7; // (la M sobre el plan: FindImage ajusta como en el camino de siempre)
		c.colores.push_back(Mezcla(p.colores[i].slot, CodDesc(d, img[ii++])));
	}
	if (p.con_prof) c.prof = CodDesc(p.prof, img[ii++]);
	c.ps_activo = p.ps_activo;
	c.vs        = p.prog.vs;
	c.ps        = p.ps_activo ? p.prog.ps : 0;
	c.topo      = p.topologia;
	c.reinicio  = p.reinicio;
	for (uint32_t et = 0; et < 2; ++et)
		for (const Desc& d: p.texturas[et]) c.tex[et].push_back(CodDesc(d, img[ii++]));
	for (uint32_t et = 0; et < 2; ++et)
		for (const Rango& x: p.buferes[et]) c.buf[et].push_back(x.tam == 0 ? BufV {} : BufV {x, buf[bi++]});
	for (const Rango& x: p.vertices) c.vert.push_back({x, buf[bi++]});
	if (p.emision.indexada) c.idx = {p.indices, buf[bi++]};
	c.pipe      = pipe;
	c.emision   = p.emision;
	c.g.vs      = c.vs;
	c.g.ps      = c.ps;
	c.g.ps_activo = p.ps_activo;
	c.g.alpha   = p.alpha_to_mask;
	for (uint32_t i = 0; i < p.num_colores; ++i) c.g.colores.push_back(CodDesc(p.colores[i].desc, img[i]));
	c.g.prof = p.con_prof ? CodDesc(p.prof, img[p.num_colores]) : 0;
	(void)w;
	return c;
}

inline bool MotivoEspecial(Motivo m) {
	switch (m) {
		case Motivo::SaltoShader:
		case Motivo::DrawVacia:
		case Motivo::CopiaEspecial:
		case Motivo::IndicesNoCubiertos:
		case Motivo::Indirecta:
		case Motivo::Malla:
		case Motivo::Captura:
		case Motivo::PaseNativo:
		case Motivo::EfectoDraw: return true;
		default: return false;
	}
}

// ---------------- generacion ----------------
struct Gen {
	std::mt19937_64 g;
	explicit Gen(uint64_t s): g(s) {}
	uint32_t U(uint32_t n) { return static_cast<uint32_t>(g() % n); }
	bool     P(uint32_t por_mil) { return U(1000) < por_mil; }
	Rango    R(uint32_t max_pag) {
		const uint64_t p   = 1 + U(NP);
		const uint64_t off = U(static_cast<uint32_t>(PG));
		return {p * PG + off, 1 + U(static_cast<uint32_t>(PG * max_pag))};
	}
};

// Una plantilla (un "material": la misma draw que se repite en un juego) y, por draw, variaciones: caminos especiales,
// cuentas, desplazamientos.
void GeneraPlantilla(Gen& g, Regs& r, Extractor::Entrada& e) {
	r = {};
	e = {};
	r.prim     = static_cast<uint8_t>(1 + g.U(5));
	r.reinicio = static_cast<uint8_t>(g.P(300) ? 1 + g.U(2) : 0);
	r.mascara  = static_cast<uint8_t>(g.P(500) ? 1 : g.U(256));
	for (auto& t: r.rt)
		if (g.P(400)) t = {PG * (1 + g.U(NP)), static_cast<uint8_t>(g.P(60) ? 0 : 1 + g.U(3))};
	if (g.P(600)) {
		r.prof_addr = PG * (1 + g.U(NP));
		r.prof_fmt  = static_cast<uint8_t>(g.P(50) ? 0 : 1 + g.U(3));
	}
	r.ps_valido        = !g.P(50);
	r.ps_salida        = g.P(800);
	r.ps_lado          = g.P(100);
	r.vs               = static_cast<uint8_t>(g.U(KV));
	r.ps               = static_cast<uint8_t>(g.U(KV));
	r.gds              = g.P(30);
	r.dma              = g.P(50);
	r.rect_sin_salidas = g.P(200);
	for (int et = 0; et < 2; ++et) {
		r.nt[et] = static_cast<uint8_t>(g.U(5));
		for (auto& t: r.tex[et]) t = {static_cast<uint8_t>(g.U(KT)), static_cast<uint8_t>(g.P(30) ? 1 : 0)};
		r.nb[et] = static_cast<uint8_t>(g.U(4));
		for (auto& v: r.vsharp[et]) v = g.P(100) ? Rango {} : g.R(2);
	}
	r.nvb = static_cast<uint8_t>(g.U(4));
	for (auto& v: r.vb) v = g.P(50) ? Rango {g.R(1).dir, 0} : g.R(2);
	r.index_offset = static_cast<int32_t>(g.U(1000)) - 300;
	r.inst_offset  = g.U(50);
	r.alpha        = g.P(400);
	r.blend0       = g.P(300);
	r.zt           = g.P(600);
	r.zw           = g.P(500);
	if (g.P(150)) { // (destino que es una imagen de flip: la composicion y el HUD)
		r.rt[0]   = {FlipDir(g.U(3)), static_cast<uint8_t>(1 + g.U(3))};
		r.mascara = static_cast<uint8_t>(r.mascara | 1u);
	}
	e.indexada     = g.P(600);
	e.dir_indices  = g.R(1).dir;
	e.tipo_indice  = g.P(30) ? 2 + g.U(2) : g.U(2);
}

void Varia(Gen& g, Regs& r, Extractor::Entrada& e) {
	const uint32_t raro = 8; // por mil, cada camino especial
	r.salta        = g.P(raro);
	r.captura      = g.P(raro);
	r.pase_nativo  = g.P(raro);
	r.efecto       = g.P(raro);
	r.modo_color   = g.P(40) ? static_cast<uint8_t>(2 + g.U(5)) : 0; // 2..6
	r.prof_a_color = g.P(raro);
	r.copia_ds     = g.P(raro * 2);
	r.vs_valido    = !g.P(raro);
	if (g.P(raro)) r.prim = static_cast<uint8_t>(g.U(8));
	r.malla        = g.P(raro);
	r.escribe      = g.P(raro);
	e.cuenta       = g.P(5) ? 0 : 1 + g.U(3000);
	e.instancias   = g.P(5) ? 0 : 1 + g.U(4);
	e.base_vertex  = g.P(500) ? 0 : static_cast<int32_t>(g.U(100));
	e.primer_vertice = g.U(100);
	e.indirecta    = g.P(raro);
	e.gpu_args     = g.P(raro) ? 0x1000 : 0;
	e.run_directo  = g.P(raro);
}

// ---------------- un caso: muchos trozos con N traductores, la CPU escribiendo ----------------
struct Total {
	uint64_t draws = 0, compuestas = 0, descartes = 0, cortes = 0, cortes_especial = 0, diferencias = 0,
	         especial_sin_cortar = 0, especial_de_mas = 0, m_en_t = 0, ganchos_dif = 0, pipes = 0, flips = 0,
	         secuencia_dif = 0, descartes_flip = 0;
	std::array<uint64_t, static_cast<size_t>(Motivo::Num)> por_motivo {};
};

struct Resultado {
	Motivo                    corte = Motivo::Ninguno;
	Extractor::Plan<FuenteSim> plan;
	std::vector<uint32_t>     img;
	std::vector<uint64_t>     buf;
	uint32_t                  pipe = 0;
	std::atomic<uint32_t>     listo {0};
};

void Caso(uint64_t semilla, uint64_t draws, bool varios, Error err, Total& t, bool reescalador = true) {
	Gen  g(semilla);
	auto w = std::make_unique<Mundo>();
	w->rt_particulas    = reescalador && (semilla & 1u) != 0;
	w->particula_nativa = reescalador;
	uint64_t seq_ref = 1, seq_mt = 1; // (la secuencia de ganchos y composicion, en orden)
	for (uint32_t i = 0; i < NP; ++i) w->sin_mapa[i] = g.P(40);
	for (uint32_t k = 0; k < KV; ++k) w->prog_reg[k] = !g.P(40), w->prog_gpu[k] = g.P(20);
	std::vector<Regs>               plant_r(80);
	std::vector<Extractor::Entrada> plant_e(80);
	for (size_t i = 0; i < plant_r.size(); ++i) GeneraPlantilla(g, plant_r[i], plant_e[i]);
	constexpr uint32_t Trozo = 48;
	const uint32_t     hilos_max = varios ? 8u : 1u;
	std::vector<Regs>               regs(Trozo);
	std::vector<Extractor::Entrada> ent(Trozo);
	std::vector<Resultado>          res(Trozo);
	std::atomic<bool>               parar {false};
	std::atomic<uint64_t>           gen {0};
	std::atomic<uint32_t>           siguiente {0}, hechos {0}, hilos_activos {1};
	std::atomic<uint32_t>           tam_trozo {0};

	// La CPU del juego: escribe paginas y ensucia imagenes sin orden.
	std::thread cpu([&, s = semilla * 31 + 7] {
		Gen gc(s);
		while (!parar.load(std::memory_order_acquire)) {
			w->cpu_ep[gc.U(NP)].fetch_add(1, std::memory_order_acq_rel);
			if (gc.P(100)) w->img_sucio[gc.U(KI)].store(1, std::memory_order_release);
			std::this_thread::sleep_for(std::chrono::microseconds(20));
		}
	});
	// Traductores (persistentes; solo trabajan los `hilos_activos` primeros de cada trozo).
	std::vector<std::thread> trad;
	for (uint32_t h = 0; h < hilos_max; ++h)
		trad.emplace_back([&, h] {
			t_trad        = true;
			uint64_t visto = 0;
			Ctx      ctx;
			Sondeo::Necesidades<CacheSim> n;
			for (;;) {
				uint64_t gg;
				while ((gg = gen.load(std::memory_order_acquire)) == visto) {
					if (parar.load(std::memory_order_acquire)) return;
					std::this_thread::yield();
				}
				visto = gg;
				if (h < hilos_activos.load(std::memory_order_acquire)) {
					const uint32_t tam = tam_trozo.load(std::memory_order_acquire);
					for (uint32_t i; (i = siguiente.fetch_add(1, std::memory_order_acq_rel)) < tam;) {
						Resultado& out = res[i];
						FuenteSim  f {&regs[i], w.get(), err};
						ctx.Limpia();
						out.img.clear();
						out.buf.clear();
						out.pipe  = 0;
						out.corte = Extractor::Extraer(f, ent[i], ctx, i, n, out.plan);
						if (out.corte == Motivo::Ninguno) { // sondeo T de las Necesidades (como mt/sondeo.h)
							for (const Desc& d: n.imagenes) {
								const uint32_t id = w->TImagen(d);
								if (id == 0) {
									out.corte = Motivo::FalloImagen;
									break;
								}
								out.img.push_back(id);
							}
							for (size_t b = 0; out.corte == Motivo::Ninguno && b < n.buferes.size(); ++b) {
								uint64_t v = 0;
								if (!w->TBufer(n.buferes[b], v)) out.corte = Motivo::FalloBufer;
								out.buf.push_back(v);
							}
							if (out.corte == Motivo::Ninguno && (out.pipe = w->TPipeline(*n.pipeline)) == 0)
								out.corte = Motivo::FalloPipeline;
						}
						out.listo.store(1, std::memory_order_release);
					}
				}
				hechos.fetch_add(1, std::memory_order_acq_rel);
			}
		});

	Gen gm(semilla ^ 0xabcdefull);
	for (uint64_t hechas = 0; hechas < draws; hechas += Trozo) {
		for (uint32_t i = 0; i < Trozo; ++i) {
			const uint32_t k = g.U(static_cast<uint32_t>(plant_r.size()));
			regs[i]          = plant_r[k];
			ent[i]           = plant_e[k];
			Varia(g, regs[i], ent[i]);
			res[i].listo.store(0, std::memory_order_relaxed);
		}
		const uint32_t activos = varios ? 1 + gm.U(hilos_max) : 1u;
		hilos_activos.store(activos, std::memory_order_relaxed);
		tam_trozo.store(Trozo, std::memory_order_relaxed);
		siguiente.store(0, std::memory_order_relaxed);
		hechos.store(0, std::memory_order_relaxed);
		gen.fetch_add(1, std::memory_order_acq_rel);
		// Materializacion en orden, a la vez que traducen.
		for (uint32_t i = 0; i < Trozo; ++i) {
			while (res[i].listo.load(std::memory_order_acquire) == 0) std::this_thread::yield();
			Resultado& rr = res[i];
			// El hilo de render: alguna recompilacion, descarga de plan o publicacion entre draws.
			if (gm.P(3)) w->prog_pub[gm.U(KV)].store(w->next_id.fetch_add(1), std::memory_order_release);
			if (gm.P(3)) w->prog_desc[gm.U(KV)].store(1, std::memory_order_release);
			if (reescalador && gm.P(4)) { // (flip del juego: FrameGen::PrepareInputs registra la imagen)
				w->RegistraFlip(FlipDir(gm.U(3)));
				++t.flips;
			}
			ResultadoM     m;
			const Compuesta ref = SerialCompone(*w, regs[i], ent[i], m); // la M de la draw, una vez, en orden
			++t.draws;
			const auto hg = [](const Compuesta& c) { // ganchos (o la composicion/camino especial) de la draw
				uint64_t h = c.especial ? 0xC0u : 0x6Au;
				h = Mezcla(Mezcla(Mezcla(h, c.g.vs), c.g.ps), (c.g.ps_activo ? 2u : 0u) | (c.g.alpha ? 1u : 0u));
				for (const uint64_t x: c.g.colores) h = Mezcla(h, x);
				return Mezcla(h, c.g.prof);
			};
			seq_ref = Mezcla(seq_ref, hg(ref));
			const Compuesta* emitida = &ref; // lo que la materializacion emite en esta posicion
			Compuesta        desde_plan;
			if (rr.corte != Motivo::Ninguno) {
				++t.cortes;
				++t.por_motivo[static_cast<size_t>(rr.corte)];
				if (MotivoEspecial(rr.corte)) {
					++t.cortes_especial;
					if (!ref.especial) ++t.especial_de_mas;
				}
				seq_mt = Mezcla(seq_mt, hg(*emitida));
				continue;
			}
			if (rr.plan.epoca_flips != Flips::Epoca(w->flips)) { // (un flip registrado desde la traduccion: descarte)
				++t.descartes;
				++t.descartes_flip;
				seq_mt = Mezcla(seq_mt, hg(ref));
				continue;
			}
			if (ref.especial) {
				++t.especial_sin_cortar;
				++t.diferencias;
				Compuesta mal = ref; // (lo que se habria emitido: una draw normal donde iba la composicion)
				mal.especial = false;
				seq_mt = Mezcla(seq_mt, hg(mal));
				continue;
			}
			if (rr.img != m.imagenes || rr.buf != m.buferes || rr.plan.prog.vs != m.vs ||
			    (rr.plan.ps_activo && rr.plan.prog.ps != m.ps) || rr.pipe != m.pipe) {
				++t.descartes; // (MaterializarAciertos: id distinto -> descarte; la draw queda como la serial)
				seq_mt = Mezcla(seq_mt, hg(ref));
				continue;
			}
			const Compuesta c = DesdePlan(*w, rr.plan, rr.img, rr.buf, rr.pipe);
			++t.compuestas;
			seq_mt = Mezcla(seq_mt, hg(c)); // (ganchos diferidos: ObservaDraw/NoteDraw en la materializacion, en orden)
			if (!(c == ref)) {
				++t.diferencias;
				if (!(c.g == ref.g)) ++t.ganchos_dif;
			}
		}
		while (hechos.load(std::memory_order_acquire) < hilos_max) std::this_thread::yield();
	}
	t.pipes = std::max<uint64_t>(t.pipes, w->pipes);
	if (seq_ref != seq_mt) ++t.secuencia_dif;
	parar.store(true, std::memory_order_release);
	for (auto& th: trad) th.join();
	cpu.join();
	t.m_en_t += w->m_en_t.load();
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t draws    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint64_t semillas = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	bool           ok       = true;
	std::array<uint64_t, static_cast<size_t>(Motivo::Num)> suma {};
	for (uint64_t s = 1; s <= semillas; ++s)
		for (int varios = 0; varios < 2; ++varios) {
			Total t;
			Caso(s * 1000003, draws, varios != 0, Error::Ninguno, t);
			std::printf("semilla %" PRIu64 " N=%s: draws %" PRIu64 ", compuestas por el extractor %" PRIu64 ", descartes %" PRIu64
			            ", cortes %" PRIu64 " (de camino especial %" PRIu64 "); diferencias %" PRIu64
			            ", especiales sin cortar %" PRIu64 ", cortes especiales de mas %" PRIu64 ", M en T %" PRIu64
			            "; reescalador: flips %" PRIu64 ", descartes por flip %" PRIu64 ", secuencia de ganchos %s\n",
			            s, varios ? "1-8" : "1", t.draws, t.compuestas, t.descartes, t.cortes, t.cortes_especial,
			            t.diferencias, t.especial_sin_cortar, t.especial_de_mas, t.m_en_t, t.flips, t.descartes_flip,
			            t.secuencia_dif ? "DISTINTA" : "igual");
			for (size_t i = 0; i < t.por_motivo.size(); ++i) suma[i] += t.por_motivo[i];
			const auto exige = [&](bool c, const char* que) {
				if (!c) std::printf("  FALLA (semilla %" PRIu64 " N=%s): %s\n", s, varios ? "1-8" : "1", que);
				ok = ok && c;
			};
			exige(t.diferencias == 0, "diferencias != 0");
			exige(t.especial_de_mas == 0, "cortes especiales de mas != 0");
			exige(t.m_en_t == 0, "M en T != 0");
			exige(t.secuencia_dif == 0, "secuencia de ganchos distinta");
			exige(t.compuestas > draws / 20, "pocas compuestas (<5 %)");
		}
	std::printf("cortes por motivo (todas las pasadas):");
	for (size_t i = 1; i < suma.size(); ++i)
		if (suma[i] != 0) std::printf(" [%s]=%" PRIu64, Trad::Nombre(static_cast<Motivo>(i)), suma[i]);
	std::printf("\n");
	// Controles: cada error metido a proposito tiene que verse.
	const uint64_t dc = std::max<uint64_t>(draws / 10, 2000);
	{
		Total t;
		Caso(77, dc, true, Error::EspecialNoCorta, t);
		std::printf("control camino especial que no corta: especiales sin cortar %" PRIu64 " -> %s\n", t.especial_sin_cortar,
		            t.especial_sin_cortar ? "detectado" : "NO DETECTADO");
		ok = ok && t.especial_sin_cortar != 0;
	}
	{
		Total t;
		Caso(78, dc, true, Error::MEnT, t);
		std::printf("control M llamada en T: M en T %" PRIu64 " -> %s\n", t.m_en_t, t.m_en_t ? "detectado" : "NO DETECTADO");
		ok = ok && t.m_en_t != 0;
	}
	{
		Total t;
		Caso(79, dc, true, Error::GanchoPerdido, t);
		std::printf("control dato de gancho perdido: diferencias %" PRIu64 " (en ganchos %" PRIu64 ") -> %s\n", t.diferencias,
		            t.ganchos_dif, t.ganchos_dif ? "detectado" : "NO DETECTADO");
		ok = ok && t.ganchos_dif != 0;
	}
	{
		Total t;
		Caso(80, dc, true, Error::FlipNoCorta, t);
		std::printf("control draw de flip que no corta: especiales sin cortar %" PRIu64 ", secuencia %s -> %s\n",
		            t.especial_sin_cortar, t.secuencia_dif ? "DISTINTA" : "igual",
		            t.especial_sin_cortar && t.secuencia_dif ? "detectado" : "NO DETECTADO");
		ok = ok && t.especial_sin_cortar != 0 && t.secuencia_dif != 0;
	}
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
