// Modo PROHIBIDO GRABAR en la cache de texturas (docs/MH-TEXTURAS.md, "prohibido grabar"): simulacion con un doble de la
// cache y un doble de Vulkan (cada comando grabado queda anotado). Usa la API real (mt/prohibidoGrabar.h).
//
// El doble copia la ESTRUCTURA de textureCache.cpp: los mismos caminos que graban (Find*/refresco/alta/solape/limpiezas
// DCC y HTile/subidas pendientes del anillo nativo/restauracion del offload/rellenos de huecos/Nat*Transitar/ClearImage)
// con sus cambios de estado en el mismo orden, y las guardias [PG] en los mismos sitios con las MISMAS consultas puras
// (PgSucia, PgDccLimpia, PgTextura, PgFindImage, PgInicializa). No enlaza textureCache.cpp (12 000 lineas con Vulkan y el
// emulador entero): lo que demuestra es que esas consultas y esa colocacion cumplen el contrato sobre millones de estados
// y secuencias; la colocacion en el codigo real la comprueba tests/ProhibidoGrabarTexCheck.py.
//
// Comprueba, por llamada:
//  A) modo activo: 0 comandos grabados SIEMPRE; si avisa, instantanea completa de la cache igual a la de antes.
//  B) modo activo sin aviso: mismo resultado y mismo estado que la serie (la llamada no grababa nada).
//  C) modo apagado (guardias compiladas): comandos y estado identicos a la serie SIN guardias.
// Controles (deben fallar): 1 sin la guardia de FindTexture, 2 PgDccLimpia que no ve la limpieza pendiente, 3 Nat*Transitar
// sin guardia, 4 PgFindImage sin la lectura pendiente, 5 PgSucia sin las escrituras "quiza", 6 guardia de RefreshImage
// despues de TrackImage (cambia estado antes de avisar).
//
//   g++ -std=c++20 -O2 -I src tests/ProhibidoGrabarTexSim.cpp -o /tmp/pgsim && /tmp/pgsim 2000000 3
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace PG = ::Kyty::Libs::Graphics::Mt::Prohibido;
using PG::Punto;

static int  g_control      = 0;     // 0 = ninguno
static bool g_sin_guardias = false; // la serie de antes (para C)

// ---- doble de Vulkan ----
struct Vk {
	std::vector<std::string> cmds;
	void                     Graba(const char* c, uint64_t a = 0) { cmds.push_back(std::string(c) + "@" + std::to_string(a)); }
};

// ---- doble de la cache ----
enum class Tipo : uint8_t { Texture, Storage, RenderTarget, DepthTarget };
struct Imagen {
	uint64_t addr = 0, size = 0;
	uint32_t fmt = 0, layers = 1, levels = 1;
	bool     registered = true, empty = false, depth = false, sparse = false, shared = false, alias_bad = false;
	bool     buffer_mod = false, cpu_dirty = false, maybe_dirty = false, maybe_real = false, stencil_mod = false;
	bool     gpu_mod = false, rt = false, dt = false, tracked = false, guest_tex = true;
	uint64_t touched = 0, validity = 0, meta = 0, layout = 0;
	auto     key() const {
        return std::tuple {addr, size, fmt, layers, levels, registered, empty, depth, sparse, shared, alias_bad, buffer_mod,
		                   cpu_dirty, maybe_dirty, maybe_real, stencil_mod, gpu_mod, rt, dt, tracked, guest_tex, touched,
		                   validity, meta, layout};
	}
	bool operator==(const Imagen& o) const { return key() == o.key(); }
};
struct Meta {
	uint8_t  tipo       = 0; // 0 Dcc, 1 PendingDcc, 2 HTile
	uint32_t clear_mask = 0;
	bool     fill_ok    = true; // (fill_size >= range.size y DecodeDccClear)
	uint32_t sample_done = 0;
	bool     operator==(const Meta& o) const { return tipo == o.tipo && clear_mask == o.clear_mask && fill_ok == o.fill_ok && sample_done == o.sample_done; }
};
struct Pend {
	uint64_t dest, size;
	bool     operator==(const Pend& o) const { return dest == o.dest && size == o.size; }
};
struct Desc {
	uint64_t addr = 0, size = 0;
	uint32_t fmt = 0, layers = 1, levels = 1, base_layer = 0, layer_count = 1;
	Tipo     tipo = Tipo::Texture;
	uint64_t meta = 0; // DCC/HTile
	bool     exact = true;
};
struct Cache {
	std::map<uint32_t, Imagen> imgs;
	std::map<uint64_t, Meta>   metas;
	std::set<uint32_t>         nulas;
	std::set<uint64_t>         readback; // lecturas de la GPU pendientes (por direccion)
	std::set<uint64_t>         offload, restoring;
	std::vector<Pend>          anillo; // subidas pendientes del anillo nativo
	uint32_t                   next_id = 1, aliases = 0;
	uint64_t                   frame = 1;
	bool                       huecos_on = false, tex_nativa = true, htile_on = true;
	bool operator==(const Cache& o) const {
		return imgs == o.imgs && metas == o.metas && nulas == o.nulas && readback == o.readback && offload == o.offload &&
		       restoring == o.restoring && anillo == o.anillo && next_id == o.next_id && aliases == o.aliases &&
		       frame == o.frame && huecos_on == o.huecos_on && tex_nativa == o.tex_nativa && htile_on == o.htile_on;
	}
};

struct TC {
	Cache& c;
	Vk&    vk;

	// ---- consultas puras (las de textureCache.cpp) ----
	static bool PgSucia(const Imagen& i) { return i.buffer_mod || i.stencil_mod || (g_control != 5 && i.maybe_dirty) || i.cpu_dirty; }
	bool        PgDccLimpia(const Imagen& i, const Desc& d) const {
        if (d.meta == 0) return false;
        auto f = c.metas.find(d.meta);
        if (f == c.metas.end() || f->second.tipo == 2) return false;
        if (f->second.clear_mask == 0 || i.levels != 1 || !f->second.fill_ok) return false;
        if (d.base_layer >= 32 || d.layer_count > 32 - d.base_layer) return false;
        if (g_control == 2) return false; // control: nunca ve la limpieza pendiente
        for (uint32_t l = d.base_layer; l < d.base_layer + d.layer_count; l++)
            if (f->second.clear_mask & (1u << l)) return true;
        return false;
	}
	bool HtileLimpiaria(const Imagen& i, const Desc& d) const {
		if (!c.htile_on || d.tipo != Tipo::Texture || !i.depth || d.meta == 0) return false;
		auto f = c.metas.find(d.meta);
		return f != c.metas.end() && f->second.tipo == 2 && (f->second.clear_mask & 1u) && !(f->second.sample_done & 1u);
	}
	uint8_t PgTextura(const Imagen& i, const Desc& d) const {
		if (i.empty) return uint8_t(Punto::Count);
		if (c.huecos_on && d.tipo == Tipo::Texture && i.sparse) return uint8_t(Punto::Subida);
		if (PgDccLimpia(i, d)) return uint8_t(Punto::Limpieza);
		if (PgSucia(i)) return uint8_t(Punto::Subida);
		if (HtileLimpiaria(i, d)) return uint8_t(Punto::Limpieza);
		return uint8_t(Punto::Count);
	}
	bool SameBacking(const Imagen& i, const Desc& d, bool exact) const {
		return i.registered && i.addr == d.addr && i.size == d.size && (!exact || i.fmt == d.fmt);
	}
	uint32_t Busca(const Desc& d, bool exact) const {
		uint32_t r = 0;
		for (auto& [id, i]: c.imgs)
			if (SameBacking(i, d, exact)) r = id;
		return r;
	}
	uint8_t PgFindImage(const Desc& d) const {
		if (g_control != 4 && d.size != 0 && c.readback.count(d.addr)) return uint8_t(Punto::Flush);
		if (d.size == 0) return c.nulas.count(d.fmt) ? uint8_t(Punto::Count) : uint8_t(Punto::Subida);
		const uint32_t r = Busca(d, d.exact);
		if (!r) return uint8_t(Punto::Subida);
		const auto& i = c.imgs.at(r);
		if (i.layers < d.layers || i.levels < d.levels || i.alias_bad) return uint8_t(Punto::Subida);
		if (i.shared && (d.tipo != Tipo::Texture || i.cpu_dirty || i.buffer_mod || i.gpu_mod || i.stencil_mod || !i.guest_tex))
			return uint8_t(Punto::Subida);
		if (c.aliases != 0 && d.tipo != Tipo::Texture) return uint8_t(Punto::Subida);
		return uint8_t(Punto::Count);
	}
	bool AnilloEn(const Imagen& i) const {
		for (auto& p: c.anillo)
			if (p.dest < i.addr + i.size && p.dest + p.size > i.addr) return true;
		return false;
	}
	uint8_t PgInicializa(const Imagen& i) const {
		if (i.empty) return uint8_t(Punto::Count);
		if (c.offload.count(i.addr) || c.restoring.count(i.addr)) return uint8_t(Punto::Flush);
		if (i.buffer_mod || i.cpu_dirty) return uint8_t(Punto::Subida);
		if (c.tex_nativa && i.sparse && i.registered && AnilloEn(i)) return uint8_t(Punto::Subida);
		return uint8_t(Punto::Count);
	}
	static bool Nec(Punto p) { return !g_sin_guardias && PG::Necesita(p); }
	static bool Act() { return !g_sin_guardias && PG::Activo(); }
	static bool NecU(uint8_t p) { return p != uint8_t(Punto::Count) && Nec(static_cast<Punto>(p)); }

	// ---- hojas que graban (con guardia propia a la entrada, como en el codigo real) ----
	void UploadImage(Imagen& i) {
		if (Nec(Punto::Subida)) return;
		vk.Graba("upload", i.addr);
	}
	bool UploadPartial(Imagen& i) {
		if (Nec(Punto::Subida)) return false;
		vk.Graba("upload-partial", i.addr);
		return true;
	}
	void TrackImage(Imagen& i) { i.tracked = true; }
	void NativeApplyPending(Imagen& i) {
		if (!c.tex_nativa || !i.sparse || !i.registered) return;
		for (auto it = c.anillo.begin(); it != c.anillo.end();) {
			if (it->dest < i.addr + i.size && it->dest + it->size > i.addr) {
				if (Nec(Punto::Subida)) return; // (NativeUploadHostLocked: guardia propia)
				vk.Graba("ring-upload", it->dest);
				it = c.anillo.erase(it);
			} else ++it;
		}
	}
	void RestoreOffloaded(Imagen& i) {
		if (Nec(Punto::Copia)) return;
		vk.Graba("restore-copy", i.addr);
		c.offload.erase(i.addr);
	}
	void InitializeImage(uint32_t id) {
		auto& i = c.imgs.at(id);
		if (Act())
			if (const auto p = PgInicializa(i); NecU(p)) return;
		NativeApplyPending(i);
		if (i.empty) return;
		if (c.offload.count(i.addr)) RestoreOffloaded(i);
		if (c.restoring.count(i.addr)) {
			if (Nec(Punto::Flush)) return;
			vk.Graba("flush", i.addr);
			c.restoring.erase(i.addr);
		}
		TrackImage(i);
		if (i.buffer_mod || i.cpu_dirty) {
			if (!(i.cpu_dirty && !i.buffer_mod && UploadPartial(i))) UploadImage(i);
			i.buffer_mod = false;
		}
		i.cpu_dirty = false;
	}
	void RefreshImage(uint32_t id) {
		if (g_control == 6) TrackImage(c.imgs.at(id)); // control: cambia estado antes de avisar
		if (Act() && PgSucia(c.imgs.at(id)) && Nec(Punto::Subida)) return;
		auto& i = c.imgs.at(id);
		TrackImage(i);
		if (i.stencil_mod) {
			UploadImage(i);
			i.stencil_mod = false;
		}
		if (i.maybe_dirty) {
			i.maybe_dirty = false;
			if (!i.maybe_real) return; // (el hash dice limpia)
			i.cpu_dirty = true;
		}
		if (!(i.buffer_mod || i.cpu_dirty)) return;
		InitializeImage(id);
	}
	void ClearImage(uint32_t id, bool full, const char* que) {
		auto& i = c.imgs.at(id);
		if (Nec(!full && (i.buffer_mod || i.cpu_dirty) ? Punto::Subida : Punto::Limpieza)) return;
		TrackImage(i);
		if (!full && (i.buffer_mod || i.cpu_dirty)) InitializeImage(id);
		vk.Graba("end-rendering");
		vk.Graba(que, i.addr);
	}
	void PrepareDccClear(uint32_t id, const Desc& d) {
		if (d.meta == 0) return;
		auto& i = c.imgs.at(id);
		if (Act() && PgDccLimpia(i, d) && Nec(Punto::Limpieza)) return;
		if (i.meta != d.meta) i.validity++;
		i.meta    = d.meta;
		auto [f, ins] = c.metas.try_emplace(d.meta, Meta {});
		if (!ins && f->second.tipo == 1) f->second.tipo = 0;
		if (f->second.tipo == 2) return; // (EXIT en la serie)
		if (f->second.clear_mask == 0 || i.levels != 1 || !f->second.fill_ok) return;
		if (d.base_layer >= 32 || d.layer_count > 32 - d.base_layer) return;
		for (uint32_t l = d.base_layer; l < d.base_layer + d.layer_count; l++)
			if (f->second.clear_mask & (1u << l)) {
				ClearImage(id, false, "clear-dcc");
				f->second.clear_mask &= ~(1u << l);
			}
	}
	void ApplyHtile(uint32_t id, const Desc& d) {
		auto f = c.metas.find(d.meta);
		if (f == c.metas.end() || f->second.tipo != 2) return;
		if (Nec(Punto::Limpieza)) return;
		ClearImage(id, true, "clear-htile");
		f->second.sample_done |= 1u;
	}
	// ---- entradas ----
	int FindTexture(uint32_t id, const Desc& d) {
		auto& i = c.imgs.at(id);
		if (g_control != 1)
			if (Act())
				if (const auto p = PgTextura(i, d); NecU(p)) return 0;
		i.touched = c.frame;
		const bool htile = !i.empty && HtileLimpiaria(i, d);
		if (c.huecos_on && d.tipo == Tipo::Texture && i.sparse && !i.empty) {
			vk.Graba("sparse-bind", i.addr); // (relleno: liga mips y los marca sucios)
			i.cpu_dirty = true;
		}
		if (d.tipo == Tipo::Storage) i.gpu_mod = true;
		if (!i.empty) {
			PrepareDccClear(id, d);
			RefreshImage(id);
			if (htile) ApplyHtile(id, d);
		}
		return 1000 + static_cast<int>(id);
	}
	int FindRenderTarget(uint32_t id, const Desc& d) {
		auto& i = c.imgs.at(id);
		if (Act() && (PgDccLimpia(i, d) || PgSucia(i)) && Nec(PgDccLimpia(i, d) ? Punto::Limpieza : Punto::Subida)) return 0;
		i.touched = c.frame;
		i.gpu_mod = true;
		if (!i.rt) i.validity++;
		i.rt = true;
		PrepareDccClear(id, d);
		RefreshImage(id);
		i.buffer_mod = false;
		return 2000 + static_cast<int>(id);
	}
	int FindDepthTarget(uint32_t id, const Desc& d) {
		auto& i = c.imgs.at(id);
		if (Act() && PgSucia(i) && Nec(Punto::Subida)) return 0;
		i.touched = c.frame;
		i.gpu_mod = true;
		if (!i.dt) i.validity++;
		i.dt = true;
		RefreshImage(id);
		if (d.meta) {
			auto [f, ins] = c.metas.try_emplace(d.meta, Meta {2, 1, true, 0});
			if (!ins && f->second.tipo != 2) f->second = Meta {2, 1, true, 0};
		}
		return 3000 + static_cast<int>(id);
	}
	bool NatTransitar(uint32_t id) {
		auto it = c.imgs.find(id);
		if (it == c.imgs.end()) return false;
		auto& i = it->second;
		if (g_control != 3 && Nec(i.registered && (i.buffer_mod || i.cpu_dirty) ? Punto::Subida : Punto::Barrera)) return false;
		if (i.registered) {
			TrackImage(i);
			if (i.buffer_mod || i.cpu_dirty) InitializeImage(id);
		}
		vk.Graba("end-rendering");
		vk.Graba("transit", i.addr);
		i.layout++;
		return true;
	}
	uint32_t Inserta(const Desc& d) {
		const uint32_t id = c.next_id++;
		Imagen         n;
		n.addr = d.addr, n.size = d.size, n.fmt = d.fmt, n.layers = d.layers, n.levels = d.levels, n.cpu_dirty = d.size != 0;
		n.empty = d.size == 0;
		c.imgs[id] = n;
		return id;
	}
	uint32_t FindImage(const Desc& d) {
		if (Act())
			if (const auto p = PgFindImage(d); NecU(p)) return 0;
		if (d.size != 0 && c.readback.count(d.addr)) {
			vk.Graba("drain-readback", d.addr);
			c.readback.erase(d.addr);
		}
		if (d.size == 0) {
			if (c.nulas.count(d.fmt)) return 100000 + d.fmt;
			if (Nec(Punto::Subida)) return 0; // (GetNullImage)
			const uint32_t id = Inserta(d);
			c.nulas.insert(d.fmt);
			InitializeImage(id);
			return id;
		}
		uint32_t r = Busca(d, d.exact);
		if (r) {
			auto& i = c.imgs.at(r);
			if (i.layers < d.layers || i.levels < d.levels || i.alias_bad ||
			    (i.shared && (d.tipo != Tipo::Texture || i.cpu_dirty || i.buffer_mod || i.gpu_mod || i.stencil_mod || !i.guest_tex))) {
				i.registered = false; // FreeImage
				r            = 0;
			}
		}
		if (!r) {
			// solape / union: la vieja se copia a la nueva y se libera
			for (auto& [oid, o]: c.imgs)
				if (o.registered && o.addr == d.addr && o.size == d.size) {
					if (Nec(Punto::Copia)) return 0; // (CopyImage)
					vk.Graba("copy-image", o.addr);
					o.registered = false;
				}
			r = Inserta(d);
			InitializeImage(r);
		}
		if (c.aliases != 0 && d.tipo != Tipo::Texture) c.aliases = 0; // FreeGuestAliases
		c.imgs.at(r).touched = c.frame;
		return r;
	}
};

// ---- generador ----
struct Gen {
	std::mt19937_64 r;
	explicit Gen(uint64_t s): r(s) {}
	uint64_t u(uint64_t n) { return r() % n; }
	bool     b(int pct) { return static_cast<int>(u(100)) < pct; }
	Cache    cache() {
        Cache c;
        c.huecos_on  = b(30);
        c.tex_nativa = b(70);
        c.htile_on   = b(80);
        c.aliases    = b(20) ? 1 : 0;
        const int n  = 1 + static_cast<int>(u(6));
        for (int k = 0; k < n; k++) {
            Imagen i;
            i.addr = 0x1000 * (1 + u(5)), i.size = 0x1000, i.fmt = static_cast<uint32_t>(u(2)), i.layers = 1 + u(2) * 3;
            i.levels = 1 + u(2);
            i.registered = b(90), i.depth = b(25), i.sparse = b(25), i.shared = b(15), i.alias_bad = b(5);
            i.buffer_mod = b(20), i.cpu_dirty = b(20), i.maybe_dirty = b(15), i.maybe_real = b(50), i.stencil_mod = b(8);
            i.gpu_mod = b(20), i.guest_tex = b(85);
            c.imgs[c.next_id++] = i;
        }
        for (int k = 0; k < 3; k++)
            if (b(50)) c.metas[0x100 * (1 + u(4))] = Meta {static_cast<uint8_t>(u(3)), static_cast<uint32_t>(u(16)), b(80), static_cast<uint32_t>(u(2))};
        for (int k = 0; k < 2; k++) {
            if (b(15)) c.readback.insert(0x1000 * (1 + u(5)));
            if (b(10)) c.offload.insert(0x1000 * (1 + u(5)));
            if (b(8)) c.restoring.insert(0x1000 * (1 + u(5)));
            if (b(20)) c.anillo.push_back({0x1000 * (1 + u(5)) + u(0x800), 0x100});
        }
        if (b(20)) c.nulas.insert(static_cast<uint32_t>(u(2)));
        return c;
	}
	Desc desc() {
		Desc d;
		d.addr = 0x1000 * (1 + u(5)), d.size = b(8) ? 0 : 0x1000, d.fmt = static_cast<uint32_t>(u(2));
		d.layers = 1 + u(2) * 3, d.levels = 1 + u(2), d.base_layer = static_cast<uint32_t>(u(4)), d.layer_count = 1 + u(3);
		d.tipo = static_cast<Tipo>(u(4)), d.meta = b(50) ? 0x100 * (1 + u(4)) : 0, d.exact = b(70);
		return d;
	}
};

static int Llama(TC& tc, int op, uint32_t id, const Desc& d) {
	switch (op) {
		case 0: return static_cast<int>(tc.FindImage(d));
		case 1: return tc.c.imgs.count(id) ? tc.FindTexture(id, d) : -1;
		case 2: return tc.c.imgs.count(id) ? tc.FindRenderTarget(id, d) : -1;
		case 3: return tc.c.imgs.count(id) ? tc.FindDepthTarget(id, d) : -1;
		case 4: return tc.NatTransitar(id) ? 1 : 0;
		case 5:
			if (!tc.c.imgs.count(id)) return -1;
			tc.RefreshImage(id);
			return 0;
		case 6:
			if (!tc.c.imgs.count(id)) return -1;
			tc.ClearImage(id, tc.c.imgs.at(id).layers == 1, "clear");
			return 0;
		default: return -1;
	}
}

int main(int argc, char** argv) {
	const uint64_t llamadas = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const int      semillas = argc > 2 ? std::atoi(argv[2]) : 3;
	g_control               = argc > 3 ? std::atoi(argv[3]) : 0;
	uint64_t conservador = 0, fallos_a = 0, fallos_b = 0, fallos_c = 0, avisos = 0, sin_aviso = 0, serie_graba = 0, total = 0;
	uint64_t por_punto[8] {};
	for (int s = 0; s < semillas; s++) {
		Gen      g(0x9e3779b97f4a7c15ull * static_cast<uint64_t>(s + 1));
		uint64_t hechas = 0;
		while (hechas < llamadas) {
			Cache       c     = g.cache();
			const int   largo = 1 + static_cast<int>(g.u(12));
			for (int k = 0; k < largo && hechas < llamadas; k++, hechas++) {
				total++;
				const int      op = static_cast<int>(g.u(7));
				const uint32_t id = 1 + static_cast<uint32_t>(g.u(c.next_id));
				const Desc     d  = g.desc();
				// serie sin guardias (referencia)
				Cache ref = c;
				Vk    vref;
				g_sin_guardias = true;
				TC    tref {ref, vref};
				const int rr = Llama(tref, op, id, d);
				g_sin_guardias = false;
				if (!vref.cmds.empty()) serie_graba++;
				// C) modo apagado con guardias == serie
				Cache off = c;
				Vk    voff;
				TC    toff {off, voff};
				const int ro = Llama(toff, op, id, d);
				if (!(off == ref) || voff.cmds != vref.cmds || ro != rr) fallos_c++;
				// A/B) modo activo
				Cache act = c;
				Vk    vact;
				TC    tact {act, vact};
				int   ra = 0;
				bool  aviso = false;
				Punto prim  = Punto::Otro;
				{
					PG::Ambito amb;
					ra    = Llama(tact, op, id, d);
					aviso = amb.necesita();
					prim  = amb.primero();
				}
				if (!vact.cmds.empty()) fallos_a++;
				if (aviso) {
					avisos++;
					por_punto[static_cast<int>(prim)]++;
					if (!(act == c)) fallos_a++;
					if (vref.cmds.empty()) conservador++;
				} else {
					sin_aviso++;
					if (!(act == ref) || ra != rr) fallos_b++;
				}
				// la secuencia sigue desde la serie (el segmento iria a serie)
				c = ref;
				c.frame++;
				// a veces el juego ensucia algo entre llamadas
				if (g.b(10) && !c.imgs.empty()) {
					auto it = c.imgs.begin();
					std::advance(it, static_cast<long>(g.u(c.imgs.size())));
					(g.b(50) ? it->second.cpu_dirty : it->second.buffer_mod) = true;
				}
				if (g.b(5)) c.anillo.push_back({0x1000 * (1 + g.u(5)), 0x100});
			}
		}
	}
	std::printf("control=%d llamadas=%llu (serie graba en %llu) avisos=%llu sin_aviso=%llu | A (activo: comandos o estado "
	            "cambiado al avisar)=%llu B (activo sin aviso != serie)=%llu C (apagado != serie)=%llu\n",
	            g_control, static_cast<unsigned long long>(total), static_cast<unsigned long long>(serie_graba),
	            static_cast<unsigned long long>(avisos), static_cast<unsigned long long>(sin_aviso),
	            static_cast<unsigned long long>(fallos_a), static_cast<unsigned long long>(fallos_b),
	            static_cast<unsigned long long>(fallos_c));
	std::printf("avisos conservadores (la serie no grababa: el segmento va a serie sin necesidad)=%llu\n",
	            static_cast<unsigned long long>(conservador));
	std::printf("primer punto del aviso:");
	for (int p = 0; p < 7; p++) std::printf(" %s=%llu", PG::Nombre(static_cast<Punto>(p)), static_cast<unsigned long long>(por_punto[p]));
	std::printf("\n");
	const bool ok = fallos_a == 0 && fallos_b == 0 && fallos_c == 0;
	std::printf("%s\n", ok ? "OK" : "FALLOS");
	return ok ? 0 : 1;
}
