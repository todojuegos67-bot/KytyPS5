// (kyty-base-multihilo, paso 4) Simulacion en Linux de la vista de solo lectura del ticket de imagen
// (docs/MH-TEXTURAS.md "Vista de solo lectura para grabar", docs/DISENO-MULTIHILO.md §14).
//
// Codigo REAL ejercido: TexMt::TablaVistas, TexMt::Seccion / Retirar / MinimoAbierto / Liberable y TexMt::PlanLayouts
// (src/graphics/host_gpu/renderer/cache/textureCacheMt.h), el Orquestador (mt/orquestador.h) y el contexto del
// traductor (mt/mtTrad.h). La cache de imagenes es un doble que sigue el contrato de TextureCache:
//  - T (traductores, sin cerrojo): FindImageMt (id + epoca) y, dentro de una Seccion, la VistaMt de la tabla. Nada mas.
//  - M (hilo orquestador, en orden): FindImage (crea; al crear a veces hace alias con la vecina: la quita y la retira),
//    Find* (crea la vista si falta, la publica con el layout de ese uso; un render target cambia el layout de sus usos
//    como textura), UnregisterImage (Quitar de la tabla), EraseRetired (destruye solo si Destruible).
//  - Eventos en orden: destruir la imagen de una clave, "remapeo" (quita 8 claves), cambiar el modo de una imagen.
// Cada vista destruida queda envenenada (marca atomica) y su memoria no se libera hasta el final: leer una vista
// destruida se CUENTA (no es UB). Debe ser 0.
// Compara contra el camino serial (un hilo, FindImage/Find* en el momento), a 0 diferencias.
//   g++ -std=c++20 -O2 -pthread -I src -I src/graphics/host_gpu/renderer/cache tests/TexMtSim.cpp -o /tmp/texmtsim
//   /tmp/texmtsim 5000 3          (casos por semilla, semillas)
//   (TSan) g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/TexMtSim.cpp -o /tmp/texmtsim_tsan
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/guest_gpu/mt/orquestador.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

using namespace Libs::Graphics::Mt;

namespace {

constexpr uint32_t Claves = 64, Vistas = 3;
constexpr uint64_t Vivo = 0x5649564F56495641ull, Veneno = 0xDEADDEADDEADDEADull;
// Layouts (valores de VkImageLayout que usa la cache).
constexpr uint32_t LShaderRO = 5, LColor = 2, LGeneral = 1, LAttach = 1000164003u;

enum class Error {
	Ninguno,
	SinEbr,          // EraseRetired destruye sin mirar las secciones
	CierraAntes,     // la seccion se cierra al acabar la traduccion (antes de materializar y unir)
	NoComparaVista,  // MaterializarAciertos solo compara el id (no la vista ni el layout)
	SinPlanLayouts,  // el traductor acepta otro layout de la misma imagen en el trozo (barrera dentro del secundario)
};

struct Elem {
	enum Tipo : uint8_t { Draw, Evento } tipo = Draw;
	uint32_t k = 0, v = 0;
	uint8_t  uso = 0; // Draw: 0 textura, 1 render target. Evento: 0 destruir, 1 remapeo, 2 modo
};

struct VistaObj {
	std::atomic<uint64_t> magia {0};
};
struct Img {
	uint64_t                   id = 0, serial = 0;
	uint32_t                   k = 0;
	bool                       registrada = false, destruida = false, target = false, general = false;
	std::array<VistaObj, Vistas * 2> vistas; // (vista, uso)
	std::array<bool, Vistas * 2>     creada {};
};

uint64_t ClaveVista(uint32_t v, uint8_t uso) { return (uint64_t {v} << 1u | uso) * 0x9E3779B97F4A7C15ull + 1; }

// ---------------------------------------------------------------------------------------------------- Mundo
struct Mundo {
	std::array<std::atomic<uint64_t>, Claves> img {}; // clave -> id empaquetado (0 = ninguna)
	std::atomic<uint64_t>                     epoca {1}; // ImageMtEpoch
	std::unique_ptr<TexMt::TablaVistas<12>>   tabla = std::make_unique<TexMt::TablaVistas<12>>();
	std::vector<std::unique_ptr<Img>>         todas; // (nunca se libera antes del final: veneno, no UB)
	std::unordered_map<uint64_t, Img*>        por_id;
	std::vector<Img*>                         retiradas;
	std::vector<uint32_t>                     libres; // ranuras reutilizables (generacion +1)
	std::vector<uint32_t>                     gen;
	uint64_t                                  serial = 0, alias = 0, aplazados = 0, destruidas = 0;
	bool                                      mt  = false;
	Error                                     err = Error::Ninguno;

	Img* Crear(uint32_t k) {
		uint32_t ranura;
		if (!libres.empty()) {
			ranura = libres.back();
			libres.pop_back();
		} else {
			ranura = static_cast<uint32_t>(gen.size());
			gen.push_back(0);
		}
		const uint64_t id = (uint64_t {++gen[ranura]} << 32u) | (ranura + 1u);
		auto           p  = std::make_unique<Img>();
		p->id = id, p->serial = ++serial, p->k = k, p->registrada = true;
		Img* r = p.get();
		todas.push_back(std::move(p));
		por_id[id] = r;
		epoca.fetch_add(1, std::memory_order_acq_rel);
		img[k].store(id, std::memory_order_release);
		return r;
	}
	void Quitar(Img* m) { // UnregisterImage + RetireImage
		if (!m->registrada) return;
		m->registrada = false;
		img[m->k].store(0, std::memory_order_release);
		epoca.fetch_add(1, std::memory_order_acq_rel); // (sube antes de Quitar de la tabla, como UnregisterImage)
		if (mt) (void)tabla->Quitar(m->id);
		retiradas.push_back(m);
	}
	void EraseRetired() {
		const uint64_t minimo = TexMt::MinimoAbierto();
		std::erase_if(retiradas, [&](Img* m) {
			if (mt && err != Error::SinEbr && !tabla->Destruible(m->id, minimo)) return ++aplazados, false;
			for (auto& v: m->vistas) v.magia.store(Veneno, std::memory_order_release);
			m->destruida = true;
			++destruidas;
			por_id.erase(m->id);
			libres.push_back(static_cast<uint32_t>((m->id & 0xFFFFFFFFu) - 1u));
			return true;
		});
	}
	// M: FindImage.
	Img* FindImage(uint32_t k) {
		if (const uint64_t id = img[k].load(std::memory_order_acquire); id != 0) return por_id.at(id);
		Img* m = Crear(k);
		if (k % 5 == 2 && k + 1 < Claves) { // alias: la vecina se rehace (otro id)
			if (const uint64_t vid = img[k + 1].load(std::memory_order_acquire); vid != 0) {
				++alias;
				Quitar(por_id.at(vid));
				(void)Crear(k + 1);
			}
		}
		EraseRetired();
		return m;
	}
	static uint32_t Layout(const Img& m, uint8_t uso) {
		if (uso == 1) return m.general ? LGeneral : LColor;
		return m.target ? LAttach : LShaderRO;
	}
	// M: Find* (FindTexture / FindRenderTarget): la vista (la crea si falta) y el layout de este uso; la publica.
	std::pair<uint64_t, uint32_t> FindStar(Img& m, uint32_t v, uint8_t uso) {
		if (uso == 1) m.target = true;
		const uint32_t i = v * 2 + uso;
		if (!m.creada[i]) {
			m.creada[i] = true;
			m.vistas[i].magia.store(Vivo, std::memory_order_release);
		}
		const uint32_t lay = Layout(m, uso);
		const uint64_t h   = reinterpret_cast<uint64_t>(&m.vistas[i]);
		if (mt) {
			TexMt::VistaMt vm;
			vm.vista = h, vm.serial = m.serial, vm.layout = lay, vm.formato = v, vm.ancho = 64, vm.alto = 64, vm.capas = 1,
			vm.muestras = 1;
			(void)tabla->Publicar(m.id, ClaveVista(v, uso), vm);
		}
		return {h, lay};
	}
	void Evento(const Elem& x) {
		if (x.uso == 0) {
			if (const uint64_t id = img[x.k].load(std::memory_order_acquire); id != 0) Quitar(por_id.at(id));
		} else if (x.uso == 1) {
			for (uint32_t k = x.k; k < std::min(Claves, x.k + 8); ++k)
				if (const uint64_t id = img[k].load(std::memory_order_acquire); id != 0) Quitar(por_id.at(id));
		} else if (const uint64_t id = img[x.k].load(std::memory_order_acquire); id != 0) {
			Img& m   = *por_id.at(id);
			m.general = !m.general;
			m.target  = !m.target;
		}
		EraseRetired();
	}
};

uint64_t Cmd(size_t elem, uint64_t serial, uint32_t v, uint8_t uso, uint32_t layout) {
	return (uint64_t {elem} << 44u) ^ (serial << 12u) ^ (uint64_t {v} << 8u) ^ (uint64_t {uso} << 7u) ^
	       (uint64_t {layout} * 0x9E3779B97F4A7C15ull);
}

// Camino serial (un hilo): FindImage + Find* en el momento.
std::vector<uint64_t> Serial(const std::vector<Elem>& e) {
	Mundo                 w;
	std::vector<uint64_t> out;
	for (size_t i = 0; i < e.size(); ++i) {
		const Elem& x = e[i];
		if (x.tipo == Elem::Evento) {
			w.Evento(x);
			continue;
		}
		Img&       m  = *w.FindImage(x.k);
		const auto vl = w.FindStar(m, x.v, x.uso);
		out.push_back(Cmd(i, m.serial, x.v, x.uso, vl.second));
	}
	return out;
}

// ---------------------------------------------------------------------------------------------------- Backend MT
struct Contadores {
	std::atomic<uint64_t> veneno {0}, con_vista {0}, viol_layout {0};
	std::array<std::atomic<uint64_t>, static_cast<size_t>(Trad::Motivo::Num)> cortes {};
};

struct Grabada {
	size_t         elem = 0;
	uint32_t       k = 0, v = 0;
	uint8_t        uso = 0;
	uint64_t       id  = 0;
	TexMt::VistaMt vm;
};

struct Backend {
	using Elemento = Elem;
	struct Segmento { // un secundario: su plan de layouts (efectos "transicion previa")
		size_t             desde = 0;
		TexMt::PlanLayouts plan;
	};
	struct Salida {
		TexMt::Seccion        sec;
		std::vector<Grabada>  draws;
		std::vector<Segmento> segs;
		size_t                mat         = 0; // draws ya materializadas
		size_t                corte_capa  = SIZE_MAX; // retraducir desde aqui abre otro segmento
	};
	struct Peticion {
		uint32_t     k = 0, v = 0;
		uint8_t      uso = 0;
		Trad::Motivo motivo = Trad::Motivo::Ninguno;
	};

	Mundo*                 w = nullptr;
	Error                  err = Error::Ninguno;
	Contadores*            c   = nullptr;
	std::vector<uint64_t>* salida = nullptr;
	const Elem*            base   = nullptr; // (primer elemento del envio: indice de TraducirUnoEnSerie)

	bool EnOrden(const Elem& x) const { return x.tipo == Elem::Evento; }

	static void Mira(Contadores& c, uint64_t vista) { // usar la vista (lo que haria vkCmd* con ella)
		if (reinterpret_cast<const VistaObj*>(vista)->magia.load(std::memory_order_acquire) != Vivo)
			c.veneno.fetch_add(1, std::memory_order_relaxed);
	}

	// T. Solo atomicos del mundo y la tabla (dentro de la seccion del trozo).
	using CtxS = Trad::Ctx<uint64_t, uint64_t>;
	size_t Traducir(std::span<const Elem> e, size_t desde, size_t hasta, Salida& out, Peticion& pet) const {
		static thread_local CtxS ctx;
		ctx.Limpia();
		const Trad::Ambito<uint64_t, uint64_t> ambito(ctx);
		if (!out.sec.ok()) out.sec = TexMt::Seccion::Abrir();
		if (out.segs.empty() || out.corte_capa == desde) {
			out.segs.push_back({desde, {}});
			out.corte_capa = SIZE_MAX;
		}
		size_t fin = hasta;
		for (size_t i = desde; i < hasta; ++i) {
			const Elem& x = e[i];
			ctx.elem      = i;
			const uint64_t ep = w->epoca.load(std::memory_order_acquire);
			uint64_t       id = w->img[x.k].load(std::memory_order_acquire);
			if (w->epoca.load(std::memory_order_acquire) != ep) id = 0;
			TexMt::VistaMt vm;
			if (id == 0) (void)Trad::Cortar<uint64_t, uint64_t>(Trad::Motivo::FalloImagen);
			else if (!out.sec.ok() || !w->tabla->Buscar(id, ClaveVista(x.v, x.uso), vm) ||
			         w->epoca.load(std::memory_order_acquire) != ep)
				(void)Trad::Cortar<uint64_t, uint64_t>(Trad::Motivo::VistaNueva);
			else {
				Mira(*c, vm.vista);
				if (err != Error::SinPlanLayouts && !out.segs.back().plan.Requerir(vm.serial, vm.layout, i)) {
					(void)Trad::Cortar<uint64_t, uint64_t>(Trad::Motivo::TransicionLayout);
					out.corte_capa = i;
				}
			}
			if (ctx.corte != Trad::Motivo::Ninguno) {
				pet = {x.k, x.v, x.uso, ctx.corte};
				c->cortes[static_cast<size_t>(ctx.corte)].fetch_add(1, std::memory_order_relaxed);
				fin = i;
				break;
			}
			c->con_vista.fetch_add(1, std::memory_order_relaxed);
			out.draws.push_back({i, x.k, x.v, x.uso, id, vm});
		}
		if (err == Error::CierraAntes) out.sec.Cerrar();
		return fin;
	}
	// M: la peticion del corte (crear imagen / vista). La transicion de layout no crea nada: abre otro segmento.
	void Materializar(const Peticion& p) {
		if (p.motivo == Trad::Motivo::TransicionLayout) return;
		Img& m = *w->FindImage(p.k);
		(void)w->FindStar(m, p.v, p.uso);
		w->EraseRetired();
	}
	void TraducirEnOrden(const Elem& x, Salida&) { w->Evento(x); }
	// (paso 4b del orquestador) M: un elemento por el camino serial dentro del trozo (FindImage + Find* en el momento),
	// en su propio segmento (lleva su barrera real); lo que sigue abre otro.
	void TraducirUnoEnSerie(const Elem& x, Salida& out) {
		const size_t i  = static_cast<size_t>(&x - base);
		Img&         m  = *w->FindImage(x.k);
		const auto   vl = w->FindStar(m, x.v, x.uso);
		TexMt::VistaMt vm;
		vm.vista  = vl.first;
		vm.serial = m.serial;
		vm.layout = vl.second;
		out.segs.push_back({i, {}});
		out.draws.push_back({i, x.k, x.v, x.uso, m.id, vm});
		out.mat        = out.draws.size();
		out.corte_capa = i + 1;
		w->EraseRetired();
	}
	// M: cada draw grabada, en orden: MaterializeImage + Find*; si la epoca, el id, la vista o el layout cambiaron,
	// se descarta desde esa draw.
	size_t MaterializarAciertos(Salida& out) {
		for (; out.mat < out.draws.size(); ++out.mat) {
			const Grabada& d = out.draws[out.mat];
			Mira(*c, d.vm.vista); // (la seccion sigue abierta: nunca veneno)
			Img&       m  = *w->FindImage(d.k);
			const auto vl = w->FindStar(m, d.v, d.uso);
			const bool ok = err == Error::NoComparaVista ? m.id == d.id
			                                             : (m.id == d.id && vl.first == d.vm.vista && vl.second == d.vm.layout);
			if (!ok) {
				const size_t elem = d.elem;
				out.draws.resize(out.mat);
				std::erase_if(out.segs, [&](const Segmento& s) { return s.desde > elem; });
				if (!out.segs.empty()) out.segs.back().plan.DescartarDesde(elem);
				out.corte_capa = SIZE_MAX;
				return elem;
			}
		}
		return SIZE_MAX;
	}
	ResultadoVerifica Verificar(std::span<const Elem>, size_t, size_t, const Salida&) { return {0, true}; }
	// M: union. Cada segmento: sus transiciones previas (efectos, en el primario) y su secundario. Dentro de un secundario
	// no hay barreras: cada imagen esta, para TODAS sus draws, en el layout que dejo la transicion previa (el del primer uso
	// en el segmento). La salida apunta ese layout EFECTIVO (lo que la GPU ve), no el pedido (revision M3): si el plan no
	// corta un segundo layout de la misma imagen en el segmento, la salida difiere de la serie. (Y se cuenta aparte.)
	void Unir(Salida&& out) {
		size_t s = 0;
		std::unordered_map<uint64_t, uint32_t> lay;
		for (const auto& d: out.draws) {
			while (s + 1 < out.segs.size() && d.elem >= out.segs[s + 1].desde) {
				++s;
				lay.clear();
			}
			auto [it, nuevo] = lay.try_emplace(d.vm.serial, d.vm.layout);
			if (!nuevo && it->second != d.vm.layout) c->viol_layout.fetch_add(1, std::memory_order_relaxed);
			Mira(*c, d.vm.vista);
			salida->push_back(Cmd(d.elem, d.vm.serial, d.v, d.uso, it->second));
		}
		out.sec.Cerrar(); // (el trozo ya esta unido: su seccion se cierra)
		w->EraseRetired();
	}
};

struct Resultado {
	uint64_t casos = 0, dif = 0, veneno = 0, viol = 0, descartes = 0, con_vista = 0, aplazados = 0, destruidas = 0,
	         alias = 0, abiertas = 0, pendientes = 0;
	std::array<uint64_t, static_cast<size_t>(Trad::Motivo::Num)> cortes {};
};

std::vector<Elem> Genera(std::mt19937_64& r, size_t n) {
	std::vector<Elem> e(n);
	for (auto& x: e) {
		const uint32_t t = static_cast<uint32_t>(r() % 1000);
		x.k              = static_cast<uint32_t>(r() % Claves);
		if (t < 30) {
			x.tipo = Elem::Evento;
			x.uso  = static_cast<uint8_t>(r() % 3);
		} else {
			x.tipo = Elem::Draw;
			x.v    = static_cast<uint32_t>(r() % Vistas);
			x.uso  = (r() % 10) == 0 ? 1 : 0;
		}
	}
	return e;
}

Resultado Corre(uint64_t semilla, uint32_t casos, uint32_t hilos_min, uint32_t hilos_max, Error err) {
	Resultado      res;
	std::mt19937_64 r(semilla);
	for (uint32_t caso = 0; caso < casos; ++caso) {
		const auto e = Genera(r, 100 + r() % 400);
		Config     cfg;
		cfg.hilos     = hilos_min + static_cast<uint32_t>(r() % (hilos_max - hilos_min + 1));
		cfg.tam_trozo = 4 + static_cast<uint32_t>(r() % 60);
		cfg.activo    = true;
		const auto ref = Serial(e);
		Mundo      w;
		w.mt  = true;
		w.err = err;
		Contadores            c;
		std::vector<uint64_t> got;
		Backend               be;
		be.w = &w, be.err = err, be.c = &c, be.salida = &got, be.base = e.data();
		Orquestador<Backend>::Medida m;
		{ // 1a pasada: mundo frio
			Orquestador<Backend> o(be, cfg);
			m = o.Procesar(std::span<const Elem>(e));
		}
		if (got != ref) ++res.dif;
		{ // 2a pasada por el mismo mundo (caliente: aciertos con vista), contra el serial de e+e
			got.clear();
			Orquestador<Backend> o(be, cfg);
			const auto           m2 = o.Procesar(std::span<const Elem>(e));
			m.descartes += m2.descartes;
			std::vector<uint64_t> ref_n;
			Mundo                 ws;
			for (size_t i = 0; i < 2 * e.size(); ++i) {
				const Elem& x = e[i % e.size()];
				if (x.tipo == Elem::Evento) {
					ws.Evento(x);
					continue;
				}
				Img&       mm = *ws.FindImage(x.k);
				const auto vl = ws.FindStar(mm, x.v, x.uso);
				if (i >= e.size()) ref_n.push_back(Cmd(i - e.size(), mm.serial, x.v, x.uso, vl.second));
			}
			if (ref_n != got) ++res.dif;
		}
		w.EraseRetired();
		res.pendientes += w.retiradas.size();
		res.abiertas += TexMt::g_abiertas.load();
		++res.casos;
		res.veneno += c.veneno.load();
		res.viol += c.viol_layout.load();
		res.descartes += m.descartes;
		res.con_vista += c.con_vista.load();
		res.aplazados += w.aplazados;
		res.destruidas += w.destruidas;
		res.alias += w.alias;
		for (size_t i = 0; i < res.cortes.size(); ++i) res.cortes[i] += c.cortes[i].load();
	}
	return res;
}

const char* NombreError(Error e) {
	switch (e) {
		case Error::SinEbr: return "sin EBR (destruye sin mirar secciones)";
		case Error::CierraAntes: return "seccion cerrada antes de materializar";
		case Error::NoComparaVista: return "no compara vista ni layout";
		case Error::SinPlanLayouts: return "sin plan de layouts";
		default: return "ninguno";
	}
}

void Imprime(const char* t, const Resultado& r) {
	std::printf("%s: casos %llu, diferencias %llu, usos de vista liberada %llu, layouts mezclados %llu | draws con vista %llu,"
	            " descartes %llu, destruidas %llu, pasadas con destruccion aplazada por EBR %llu, alias %llu, secciones abiertas al"
	            " final %llu, retiradas sin destruir %llu | cortes:",
	            t, (unsigned long long)r.casos, (unsigned long long)r.dif, (unsigned long long)r.veneno,
	            (unsigned long long)r.viol, (unsigned long long)r.con_vista, (unsigned long long)r.descartes,
	            (unsigned long long)r.destruidas, (unsigned long long)r.aplazados, (unsigned long long)r.alias,
	            (unsigned long long)r.abiertas, (unsigned long long)r.pendientes);
	for (size_t i = 1; i < r.cortes.size(); ++i)
		if (r.cortes[i] != 0) std::printf(" %s=%llu", Trad::Nombre(static_cast<Trad::Motivo>(i)), (unsigned long long)r.cortes[i]);
	std::printf("\n");
}

} // namespace

int main(int argc, char** argv) {
	const uint32_t casos    = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 2000;
	const uint32_t semillas = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3;
	const bool     controles = argc > 3 ? std::atoi(argv[3]) != 0 : true;
	bool           ok        = true;
	for (uint32_t s = 0; s < semillas; ++s) {
		for (const auto& [lo, hi]: {std::pair<uint32_t, uint32_t> {1, 1}, std::pair<uint32_t, uint32_t> {1, 8}}) {
			const Resultado r = Corre(0x7E57A000ull + s, casos, lo, hi, Error::Ninguno);
			char            t[64];
			std::snprintf(t, sizeof t, "semilla %u N=%u-%u", s, lo, hi);
			Imprime(t, r);
			ok &= r.dif == 0 && r.veneno == 0 && r.viol == 0 && r.abiertas == 0 && r.pendientes == 0 && r.con_vista > 0;
		}
	}
	if (controles) {
		for (const Error e: {Error::SinEbr, Error::CierraAntes, Error::NoComparaVista, Error::SinPlanLayouts}) {
			const Resultado r = Corre(0xC0117201ull, std::max<uint32_t>(casos / 4, 200), 4, 8, e);
			std::string     t = std::string("control ") + NombreError(e);
			Imprime(t.c_str(), r);
			// (M3) "sin plan de layouts" se detecta por una DIFERENCIA DE SALIDA (layout efectivo en el secundario), no por
			// el contador de layouts mezclados.
			const bool detectado = (e == Error::SinEbr || e == Error::CierraAntes) ? r.veneno > 0 : r.dif > 0;
			std::printf("  -> %s\n", detectado ? "DETECTADO" : "NO DETECTADO");
			ok &= detectado;
		}
	}
	std::printf("%s\n", ok ? "TODO OK" : "FALLO");
	return ok ? 0 : 1;
}
