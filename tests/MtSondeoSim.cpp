// (kyty-base-multihilo, paso 5a) Simulacion del sondeo T por draw (src/graphics/guest_gpu/mt/sondeo.h) dentro del
// orquestador real (orquestador.h), con el contexto real (mtTrad.h) y las piezas reales de mh-texturas
// (TexMt::TablaVistas, Seccion/EBR, PlanLayouts). Dobles de cache con los contratos de las ramas kyty-mh-*:
//  - imagenes: id por clave (atomico), vistas publicadas en la TablaVistas real con su layout esperado, borrados con
//    marca EBR, limpiezas pendientes (FindRenderTarget) y cambio de modo de imagen (layout GENERAL) como M;
//  - buferes: id por clave, sellos de pagina limpia = epoca de CPU + 1 (LookupBufferMh), subida y sellado (ObtainBuffer)
//    y uniones que re-registran con otro id; MaterializeBufferMh revisa bajo el cerrojo de la region;
//  - pipelines: indice de solo insercion (FindGraphicsFast); lecturas directas (CanReadGuestDirect) o copia al anillo.
// Dos fases por draw: el traductor SONDEA todo y solo graba si todo acierta; la materializacion valida los aciertos y
// ejecuta cada segmento (transiciones previas del PlanLayouts + secundario) ANTES de cualquier M posterior.
// Se compara, a 0 diferencias, la lista normalizada de draws ejecutadas (vista, layout real al ejecutar, contenido leido,
// bufer y version, pipeline, lecturas) con el camino serial (un hilo, cada draw con sus M y su Transit).
//   g++ -std=c++20 -O2 -pthread -I src tests/MtSondeoSim.cpp -o /tmp/sondeosim && /tmp/sondeosim 3000 3
//   (TSan) g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/MtSondeoSim.cpp -o /tmp/sondeosim_tsan
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/guest_gpu/mt/orquestador.h"
#include "graphics/guest_gpu/mt/segmentos.h"
#include "graphics/guest_gpu/mt/sondeo.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace Libs::Graphics::Mt;

namespace {

constexpr uint32_t KI = 12, KB = 12, KP = 6; // claves de imagen, bufer y pipeline (pocas: muchos choques)
constexpr uint32_t MaxHandles = 1u << 16;

enum Uso : uint8_t { Color = 0, Prof = 1, Tex = 2, Alm = 3, NumUsos = 4 };
constexpr uint32_t LayoutDe(uint8_t uso, bool general) { // (VkImageLayout aproximados)
	if (general) return 1;                               // GENERAL
	return uso == Color ? 2 : uso == Prof ? 3 : uso == Tex ? 5 : 1;
}
constexpr bool Escribe(uint8_t uso) { return uso == Color || uso == Prof || uso == Alm; }

enum class Error {
	Ninguno,
	NoCortaLayout,   // (nuevo, traductor) graba sin cortar ante una transicion de layout en el segmento
	EjecutaEnUnir,   // (nuevo) las M de un corte van antes que los segmentos ya grabados (todo se ejecuta al unir)
	NoComparaVista,  // la materializacion no compara id/vista/layout del ticket
	NoMiraSello,     // la materializacion no revisa los sellos (con la CPU escribiendo)
	NoCortaFallo,    // el sondeo da por bueno un fallo de pipeline (graba sin pipeline)
	MAnticipada,     // (nuevo) la M de un acierto que escribe la imagen (limpieza) se hace antes de draws ya grabadas
	OrdenGanchos,    // (5-1b) los ganchos de observacion del segmento, en otro orden
	DatoGanchoMal    // (5-1b) el traductor captura para el gancho el dato de otra draw
};

struct Elem {
	enum Tipo : uint8_t { Draw, EscribeCpu, Marca, Modo, Especial, Flip } tipo = Draw;
	uint64_t vs_hash = 0; // (5-1b: lo que leen los ganchos de observacion)
	uint32_t                            k = 0; // EscribeCpu: bufer; Marca/Modo: imagen
	std::vector<std::pair<uint8_t, uint8_t>> imgs; // (clave, uso)
	std::vector<uint8_t>                bufs, lect;
	int                                 pipe = -1;
};

// ------------------------------------------------------------------------------------------------------ Mundo
struct Mundo {
	// imagenes. T lee: id_img, la tabla. El resto, solo el hilo de render (M).
	std::array<std::atomic<uint64_t>, KI> id_img {};
	std::unique_ptr<TexMt::TablaVistas<12>> tabla = std::make_unique<TexMt::TablaVistas<12>>();
	std::array<uint64_t, KI>              serial_de {};
	std::array<bool, KI>                  general {}, pendiente {};
	std::unordered_map<uint64_t, uint32_t> layout_real, contenido; // por serial
	std::unordered_map<uint64_t, std::vector<uint64_t>> handles_de; // id -> handles de vista
	std::unordered_map<uint64_t, uint64_t> handle_de;               // (id << 3 | uso) -> handle
	std::vector<std::pair<uint64_t, uint64_t>> retiradas;            // (id, serial)
	std::unique_ptr<std::atomic<uint8_t>[]> destruida = std::make_unique<std::atomic<uint8_t>[]>(MaxHandles);
	uint64_t sig_id = 1, sig_serial = 1, sig_handle = 1, creaciones = 0;
	bool     sin_ebr = false;
	uint32_t en_uso  = 0; // (mascara de claves de la draw en curso: la cache no recicla lo que la draw liga)
	// buferes
	std::mutex                            region;
	std::array<std::atomic<uint64_t>, KB> id_buf {}, sello {}, cpu_epoca {};
	std::array<bool, KB>                  sucia {};
	std::array<uint64_t, KB>              escrituras {}, ver_gpu {};
	uint64_t                              sig_bid = 1, viejos = 0;
	// pipelines
	std::array<std::atomic<uint64_t>, KP> pipe {};
	uint64_t                              sig_pipe = 1;
	// salida
	std::vector<uint64_t> registro; // hash normalizado de cada draw ejecutada, en orden
	std::vector<size_t>   registro_elem;
	uint64_t              vista_liberada_exec = 0;
	std::atomic<uint64_t> vista_liberada_t {0};
	bool                  con_versiones = true;
	// (5-1b) Ganchos de observacion (FrameGen/SSR/camara...): leen la draw y su propio estado global (la camara del
	// fotograma: la primera draw de G-buffer; el contador de flips). La secuencia de llamadas debe ser la del serial.
	std::vector<uint64_t> ganchos;
	uint64_t              flip = 0, cam = 0;
	bool                  cam_valida = false;
	void Gancho(size_t elem, const Elem& x, const std::vector<TexMt::VistaMt>& vs, uint64_t srt) {
		uint64_t h = 0x9E3779B97F4A7C15ull ^ elem;
		auto     mz = [&](uint64_t v) { h = (h ^ v) * 0x100000001b3ull; };
		mz(x.vs_hash), mz(srt), mz(flip), mz(cam_valida ? cam : 0);
		for (const auto& v: vs) mz(v.serial);
		ganchos.push_back(h);
		if (x.vs_hash % 3 == 0 && !cam_valida) cam = srt, cam_valida = true; // (OnDraw: la camara, una vez por fotograma)
	}
	static uint64_t Srt(size_t elem, const Elem& x) { return x.vs_hash * 31 + elem; }

	Mundo() {
		for (auto& e: cpu_epoca) e.store(1);
		sucia.fill(true);
	}
	// ---- M imagenes
	void Evicta(uint32_t j) {
		const uint64_t id = id_img[j].load(std::memory_order_relaxed);
		if (id == 0 || (en_uso & (1u << j)) != 0) return;
		id_img[j].store(0, std::memory_order_release);
		(void)tabla->Quitar(id);
		retiradas.push_back({id, serial_de[j]});
		if (sin_ebr) Recoge();
	}
	void Recoge() {
		const uint64_t minimo = sin_ebr ? UINT64_MAX : TexMt::MinimoAbierto();
		std::erase_if(retiradas, [&](const auto& r) {
			if (!sin_ebr && !tabla->Destruible(r.first, minimo)) return false;
			for (uint64_t h: handles_de[r.first]) destruida[h].store(1, std::memory_order_release);
			handles_de.erase(r.first);
			return true;
		});
	}
	uint64_t FindImage(uint32_t k) {
		if (uint64_t id = id_img[k].load(std::memory_order_relaxed); id != 0) return id;
		++creaciones;
		if (creaciones % 5 == 0) Evicta(static_cast<uint32_t>((k + creaciones) % KI)); // (cache llena: se recicla otra)
		const uint64_t id = sig_id++;
		serial_de[k]      = sig_serial++;
		layout_real[serial_de[k]] = 0; // UNDEFINED
		contenido[serial_de[k]]   = static_cast<uint32_t>(serial_de[k] * 1000);
		pendiente[k]              = false;
		id_img[k].store(id, std::memory_order_release);
		return id;
	}
	// FindTexture/FindRenderTarget...: la vista (creada y publicada si falta) y las limpiezas pendientes. Sin Transit.
	uint64_t FindView(uint32_t k, uint8_t uso) {
		const uint64_t id  = FindImage(k);
		const uint64_t key = (id << 3u) | uso;
		uint64_t&      h   = handle_de[key];
		if (h == 0) {
			h = sig_handle++;
			if (h >= MaxHandles) {
				std::printf("FATAL: handles agotados\n");
				std::abort();
			}
			handles_de[id].push_back(h);
		}
		Publica(k, uso, h);
		if (uso == Color && pendiente[k]) { // (limpieza rapida pendiente: la hace FindRenderTarget)
			pendiente[k] = false;
			contenido[serial_de[k]] += 7;
		}
		return h;
	}
	void Publica(uint32_t k, uint8_t uso, uint64_t h) { // (MtPublicarLayout tras el Transit)
		const uint64_t id = id_img[k].load(std::memory_order_relaxed);
		TexMt::VistaMt v;
		v.vista  = h;
		v.imagen = serial_de[k];
		v.serial = serial_de[k];
		v.layout = LayoutDe(uso, general[k]);
		(void)tabla->Publicar(id, uso, v);
	}
	void CambiaModo(uint32_t k) { // (p. ej. is_bound: los targets pasan a GENERAL)
		general[k] = !general[k];
		const uint64_t id = id_img[k].load(std::memory_order_relaxed);
		if (id == 0) return;
		for (uint8_t u = 0; u < NumUsos; ++u)
			if (auto it = handle_de.find((id << 3u) | u); it != handle_de.end()) Publica(k, u, it->second);
	}
	// ---- M buferes
	void EscribeCpu(uint32_t k) {
		const std::lock_guard l(region);
		cpu_epoca[k].fetch_add(1, std::memory_order_release);
		sucia[k] = true;
		++escrituras[k];
	}
	uint64_t Obtain(uint32_t k) { // ObtainBuffer: crea (y quiza une con la vecina), sube, protege y sella
		if (id_buf[k].load(std::memory_order_relaxed) == 0) {
			id_buf[k].store(sig_bid++, std::memory_order_release);
			const uint32_t v = k ^ 1u;
			if (sig_bid % 3 == 0 && id_buf[v].load(std::memory_order_relaxed) != 0)
				id_buf[v].store(sig_bid++, std::memory_order_release); // (union: la vecina con otro id)
		}
		const std::lock_guard l(region);
		if (sucia[k]) {
			ver_gpu[k] = escrituras[k];
			sucia[k]   = false;
		}
		sello[k].store(cpu_epoca[k].load(std::memory_order_acquire) + 1, std::memory_order_release);
		return ver_gpu[k];
	}
	uint64_t Pipe(uint32_t p) {
		if (uint64_t v = pipe[p].load(std::memory_order_relaxed); v != 0) return v;
		pipe[p].store(sig_pipe, std::memory_order_release);
		return sig_pipe++;
	}
	// ---- ejecucion de una draw ya grabada (lo que hace la GPU al llegar a ella)
	void Ejecuta(size_t elem, const Elem& x, const std::vector<TexMt::VistaMt>& vs, const std::vector<std::pair<uint64_t, uint64_t>>& bufs,
	             uint64_t pipe_id, const std::vector<int>& lect) {
		uint64_t h = 0xcbf29ce484222325ull ^ elem;
		auto     mz = [&](uint64_t v) { h = (h ^ v) * 0x100000001b3ull; };
		for (size_t i = 0; i < vs.size(); ++i) {
			const auto& v = vs[i];
			if (destruida[v.vista].load(std::memory_order_acquire) != 0) ++vista_liberada_exec;
			mz(v.serial);
			mz(v.vista);
			mz(layout_real[v.serial]); // (el layout REAL de la imagen al ejecutar)
			mz(contenido[v.serial]);
		}
		for (size_t i = 0; i < vs.size(); ++i)
			if (Escribe(x.imgs[i].second)) contenido[vs[i].serial] += 1;
		for (const auto& b: bufs) {
			mz(b.first);
			if (con_versiones) mz(b.second);
		}
		mz(pipe_id);
		for (int l: lect) mz(static_cast<uint64_t>(l));
		registro.push_back(h);
		registro_elem.push_back(elem);
	}
	// ---- camino serial de una draw (el de hoy: M, Transit y grabar en el mismo sitio)
	static uint32_t Mascara(const Elem& x) {
		uint32_t m = 0;
		for (const auto& p: x.imgs) m |= 1u << p.first;
		return m;
	}
	void DrawSerial(size_t elem, const Elem& x) {
		en_uso = Mascara(x);
		std::vector<TexMt::VistaMt> vs;
		for (const auto& [k, uso]: x.imgs) {
			const uint64_t hv = FindView(k, uso);
			TexMt::VistaMt v;
			v.vista  = hv;
			v.serial = serial_de[k];
			v.layout = LayoutDe(uso, general[k]);
			layout_real[v.serial] = v.layout; // Transit
			vs.push_back(v);
		}
		std::vector<std::pair<uint64_t, uint64_t>> bs;
		for (uint8_t k: x.bufs) (void)Obtain(k);
		// (Como el bucle "a buffer was unregistered ... resolved again" de ExecutePreparedDraw: una union posterior
		// re-registra una vecina ya resuelta; la draw usa los ids y datos finales.)
		for (uint8_t k: x.bufs) bs.push_back({k * 1000000ull + id_buf[k].load(std::memory_order_relaxed), ver_gpu[k]});
		en_uso = 0;
		const uint64_t pid = x.pipe >= 0 ? Pipe(static_cast<uint32_t>(x.pipe)) : 0;
		std::vector<int> lect;
		for (uint8_t k: x.lect) lect.push_back(k % 3 == 0 ? 1000 + k : 2000 + k);
		Gancho(elem, x, vs, Srt(elem, x)); // (el camino de siempre: en la draw)
		Ejecuta(elem, x, vs, bs, pid, lect);
	}
	void EnOrden(size_t elem, const Elem& x) {
		switch (x.tipo) {
			case Elem::EscribeCpu: EscribeCpu(x.k); break;
			case Elem::Marca:
				if (id_img[x.k].load(std::memory_order_relaxed) != 0) pendiente[x.k] = true;
				break;
			case Elem::Modo: CambiaModo(x.k); break;
			case Elem::Flip: ++flip, cam_valida = false; break;
			default: DrawSerial(elem, x); break;
		}
	}
};

// ------------------------------------------------------------------------------------------- Cache T (doble)
struct HitB {
	uint32_t k = 0;
	uint64_t id = 0, sello = 0;
};
struct Ticket {
	uint32_t       k = 0;
	uint8_t        uso = 0;
	uint64_t       id = 0;
	bool           hit = false, tiene = false;
	TexMt::VistaMt v;
	[[nodiscard]] const TexMt::VistaMt* Vista() const { return tiene ? &v : nullptr; }
	[[nodiscard]] bool                  HadHit() const { return hit; }
};
struct CacheT {
	using PetImagen   = std::pair<uint8_t, uint8_t>;
	using PetBufer    = uint8_t;
	using PetPipeline = uint32_t;
	using HitB        = ::HitB;
	using Ticket      = ::Ticket;
	using Pipe        = uint64_t;
	using Directa     = int;
	Mundo* w      = nullptr;
	bool   mentir = false; // (control NoCortaFallo)
	bool Bufer(const PetBufer& k, HitB& h) const {
		h.k     = k;
		h.id    = w->id_buf[k].load(std::memory_order_acquire);
		h.sello = w->sello[k].load(std::memory_order_acquire);
		const uint64_t e = w->cpu_epoca[k].load(std::memory_order_acquire);
		return h.id != 0 && h.sello == e + 1;
	}
	Ticket Imagen(const PetImagen& p, const TexMt::Seccion&) const {
		Ticket t;
		t.k   = p.first;
		t.uso = p.second;
		t.id  = w->id_img[p.first].load(std::memory_order_acquire);
		t.hit = t.id != 0;
		if (t.hit) t.tiene = w->tabla->Buscar(t.id, p.second, t.v);
		if (t.tiene && w->destruida[t.v.vista].load(std::memory_order_acquire) != 0)
			w->vista_liberada_t.fetch_add(1, std::memory_order_relaxed);
		return t;
	}
	bool Pipeline(const PetPipeline& p, Pipe& out) const {
		out = w->pipe[p].load(std::memory_order_acquire);
		return out != 0 || mentir;
	}
	Directa Lectura(const PetBufer& k) const { return k % 3 == 0 ? 1000 + k : 2000 + k; } // (directa o copia al anillo)
};

// ------------------------------------------------------------------------------------------------ Backend
struct Contadores {
	std::array<std::atomic<uint64_t>, static_cast<size_t>(Trad::Motivo::Num)> cortes {};
	std::atomic<uint64_t> grabadas {0};
	uint64_t              descartes_trabajo = 0, descartes_img = 0, descartes_buf = 0, descartes_pipe = 0;
};

struct Backend {
	using Elemento = Elem;
	using CtxT     = Trad::Ctx<HitB, Ticket>;
	struct Grab {
		size_t                       elem = 0;
		Sondeo::PlanDraw<CacheT>     plan;
		uint64_t                     srt = 0; // (5-1b: lo que el gancho leera, capturado en T)
	};
	struct Segmento {
		TexMt::Seccion     sec;
		TexMt::PlanLayouts layouts;
		CtxT               ctx;
		std::vector<Grab>  draws;
		size_t             mat = 0;     // draws con aciertos ya materializados
		bool               hecho = false; // ya ejecutado (transiciones + secundario)
	};
	struct Salida {
		std::vector<Segmento> segs;
	};
	struct Peticion {
		size_t       elem = 0;
		Trad::Motivo motivo = Trad::Motivo::Ninguno;
	};

	Mundo*                 w = nullptr;
	CacheT                 cache;
	Error                  err = Error::Ninguno;
	Contadores*            c   = nullptr;
	const std::vector<uint64_t>* ref = nullptr; // (verificador: registro serial por elemento)
	const std::vector<size_t>*   ref_elem = nullptr;
	std::span<const Elem>  todos;

	bool EnOrden(const Elem& x) const { return x.tipo != Elem::Draw; }

	// T: un segmento nuevo (secundario) desde `desde`; cada draw: sondeo, y solo si todo acierta, se graba.
	size_t Traducir(std::span<const Elem> e, size_t desde, size_t hasta, Salida& out, Peticion& pet) const {
		const TexMt::ScopedTranslator trad;
		out.segs.emplace_back();
		Segmento& s = out.segs.back();
		s.sec       = TexMt::Seccion::Abrir();
		thread_local Sondeo::Necesidades<CacheT> n;
		for (size_t i = desde; i < hasta; ++i) {
			const Elem& x = e[i];
			n.Limpia();
			for (const auto& p: x.imgs) n.imagenes.push_back(p);
			for (uint8_t b: x.bufs) n.buferes.push_back(b);
			for (uint8_t b: x.lect) n.lecturas.push_back(b);
			if (x.pipe >= 0) n.pipeline = static_cast<uint32_t>(x.pipe);
			Grab g;
			g.elem = i;
			const Trad::Motivo m =
			    Sondeo::Sondear(cache, n, s.sec, s.layouts, s.ctx, i, g.plan, err == Error::NoCortaLayout);
			if (m != Trad::Motivo::Ninguno) {
				c->cortes[static_cast<size_t>(m)].fetch_add(1, std::memory_order_relaxed);
				pet = {i, m};
				return i;
			}
			g.srt = Mundo::Srt(err == Error::DatoGanchoMal && (i % 7) == 3 ? i + 1 : i, x);
			c->grabadas.fetch_add(1, std::memory_order_relaxed);
			s.draws.push_back(std::move(g)); // (fase 2, "grabar": solo con el plan)
		}
		return hasta;
	}
	// M: la peticion del corte, en orden (los segmentos anteriores ya se ejecutaron en MaterializarAciertos).
	void Materializar(const Peticion& p) {
		const Elem& x = todos[p.elem];
		w->en_uso     = Mundo::Mascara(x);
		for (const auto& [k, uso]: x.imgs) (void)w->FindView(k, uso);
		w->en_uso = 0;
		for (uint8_t b: x.bufs) (void)w->Obtain(b);
		if (x.pipe >= 0) (void)w->Pipe(static_cast<uint32_t>(x.pipe));
		w->Recoge();
	}
	void TraducirEnOrden(const Elem& x, Salida&) {
		const size_t i = static_cast<size_t>(&x - todos.data());
		w->EnOrden(i, x);
		w->Recoge();
	}
	void TraducirUnoEnSerie(const Elem& x, Salida&) {
		const size_t i = static_cast<size_t>(&x - todos.data());
		w->DrawSerial(i, x);
		w->Recoge();
	}
	// Ejecuta un segmento: transiciones previas (desde el estado real), luego sus draws con las vistas grabadas.
	void EjecutaSeg(Segmento& s) {
		if (s.hecho) return;
		for (const auto& ef: s.layouts.Efectos()) w->layout_real[ef.serial] = ef.layout;
		// (5-1b) Los ganchos de observacion de sus draws, en orden, antes de ejecutar el segmento.
		if (err == Error::OrdenGanchos)
			for (auto it = s.draws.rbegin(); it != s.draws.rend(); ++it) w->Gancho(it->elem, todos[it->elem], it->plan.vistas, it->srt);
		else
			for (const auto& g: s.draws) w->Gancho(g.elem, todos[g.elem], g.plan.vistas, g.srt);
		for (const auto& g: s.draws) {
			const Elem& x = todos[g.elem];
			std::vector<std::pair<uint64_t, uint64_t>> bs;
			for (size_t i = 0; i < g.plan.buferes.size(); ++i) {
				const auto& h = g.plan.buferes[i];
				bs.push_back({h.k * 1000000ull + h.id, w->ver_gpu[h.k]});
			}
			std::vector<int> lect(g.plan.lecturas.begin(), g.plan.lecturas.end());
			w->Ejecuta(g.elem, x, g.plan.vistas, bs, g.plan.pipe, lect);
		}
		s.hecho = true;
		s.sec.Cerrar();
		w->Recoge();
	}
	// M: valida los aciertos de una draw grabada (MaterializeImage + Find* / MaterializeBufferMh / pipeline). La M de un
	// acierto (vista, limpieza pendiente) va justo antes de su segmento.
	// `primera`: la draw es la primera de su segmento. Si la M de un acierto ESCRIBE la imagen (limpieza pendiente de
	// FindRenderTarget, subida de FindTexture), hacerla aqui la pondria antes de las draws anteriores del mismo
	// secundario: solo se permite en la primera; si no, descarte desde esta draw (empieza segmento nuevo y ahi si vale).
	bool ValidaDraw(const Grab& g, bool primera) {
		const Elem& x = todos[g.elem];
		if (err != Error::MAnticipada && !primera)
			for (const auto& [k, uso]: x.imgs)
				if (uso == Color && w->pendiente[k] && w->id_img[k].load(std::memory_order_relaxed) != 0)
					return ++c->descartes_trabajo, false;
		for (size_t i = 0; i < x.imgs.size(); ++i) {
			const auto [k, uso] = x.imgs[i];
			const TexMt::VistaMt& v = g.plan.vistas[i];
			const uint64_t id = w->id_img[k].load(std::memory_order_relaxed);
			if (err == Error::NoComparaVista) {
				if (id != 0) (void)w->FindView(k, uso);
				continue;
			}
			if (id == 0 || w->serial_de[k] != v.serial) return ++c->descartes_img, false;
			const uint64_t h = w->FindView(k, uso);
			if (h != v.vista || LayoutDe(uso, w->general[k]) != v.layout) return ++c->descartes_img, false;
		}
		for (const auto& hb: g.plan.buferes) {
			const std::lock_guard l(w->region);
			if (err == Error::NoMiraSello) {
				if (w->id_buf[hb.k].load(std::memory_order_relaxed) != hb.id) return ++c->descartes_buf, false;
			} else if (w->id_buf[hb.k].load(std::memory_order_relaxed) != hb.id || w->sucia[hb.k] ||
			           w->sello[hb.k].load(std::memory_order_relaxed) != hb.sello ||
			           hb.sello != w->cpu_epoca[hb.k].load(std::memory_order_relaxed) + 1)
				return ++c->descartes_buf, false;
			if (w->sucia[hb.k] || w->ver_gpu[hb.k] != w->escrituras[hb.k]) ++w->viejos;
		}
		if (x.pipe >= 0 && w->pipe[x.pipe].load(std::memory_order_relaxed) != g.plan.pipe) return ++c->descartes_pipe, false;
		return true;
	}
	size_t MaterializarAciertos(Salida& out) { // (las dos reglas: codigo real de mt/segmentos.h)
		return Segmentos::Materializar(
		    out, [&](Segmento&, const Grab& g, bool primera) { return ValidaDraw(g, primera); },
		    [&](Segmento& s) { EjecutaSeg(s); }, err != Error::EjecutaEnUnir);
	}
	ResultadoVerifica Verificar(std::span<const Elem>, size_t desde, size_t hasta, const Salida&) {
		if (ref == nullptr || err == Error::EjecutaEnUnir) return {0, true};
		// Lo ejecutado de [desde, hasta) contra el registro serial de esos mismos elementos.
		ResultadoVerifica r;
		std::vector<uint64_t> a, b;
		for (size_t i = 0; i < w->registro_elem.size(); ++i)
			if (w->registro_elem[i] >= desde && w->registro_elem[i] < hasta) a.push_back(w->registro[i]);
		for (size_t i = 0; i < ref_elem->size(); ++i)
			if ((*ref_elem)[i] >= desde && (*ref_elem)[i] < hasta) b.push_back((*ref)[i]);
		if (a != b) r.diferencias = 1;
		return r;
	}
	void Unir(Salida&& out) {
		for (auto& s: out.segs) EjecutaSeg(s);
	}
};

// ----------------------------------------------------------------------------------------------- casos
std::vector<Elem> Genera(std::mt19937_64& r) {
	std::vector<Elem> e(20 + r() % 300);
	for (auto& x: e) {
		const uint32_t t = r() % 100;
		if (t < 6) x.tipo = Elem::EscribeCpu, x.k = r() % KB;
		else if (t < 9) x.tipo = Elem::Marca, x.k = r() % KI;
		else if (t < 11) x.tipo = Elem::Modo, x.k = r() % KI;
		else if (t < 12) x.tipo = Elem::Especial;
		else if (t < 14) x.tipo = Elem::Flip;
		x.vs_hash = r() % 64;
		if (x.tipo == Elem::Draw || x.tipo == Elem::Especial) {
			const uint32_t ni = r() % 4;
			for (uint32_t i = 0; i < ni; ++i)
				x.imgs.push_back({static_cast<uint8_t>(r() % KI), static_cast<uint8_t>(r() % NumUsos)});
			const uint32_t nb = r() % 4;
			for (uint32_t i = 0; i < nb; ++i) x.bufs.push_back(static_cast<uint8_t>(r() % KB));
			const uint32_t nl = r() % 3;
			for (uint32_t i = 0; i < nl; ++i) x.lect.push_back(static_cast<uint8_t>(r() % KB));
			x.pipe = static_cast<int>(r() % (KP + 1)) - 1;
		}
	}
	return e;
}

struct Total {
	uint64_t dif_ganchos = 0;
	uint64_t casos = 0, dif = 0, draws = 0, grabadas = 0, viejos = 0, liberada = 0, ver_dif = 0, verificados = 0;
	uint64_t en_serie = 0, descartes = 0, cortes_orq = 0;
	std::array<uint64_t, static_cast<size_t>(Trad::Motivo::Num)> cortes {};
};

void Caso(uint64_t semilla, bool multi, Error err, bool cpu_conc, Total& t) {
	std::mt19937_64         r(semilla);
	const std::vector<Elem> e     = Genera(r);
	const uint32_t          hilos = multi ? 1 + r() % 8 : 1;
	const uint32_t          trozo = 8 + r() % 57;
	// Referencia: el camino serial en un mundo nuevo.
	Mundo ref;
	ref.con_versiones = !cpu_conc;
	for (size_t i = 0; i < e.size(); ++i) ref.EnOrden(i, e[i]);
	// Multihilo: orquestador real con N traductores (dos pasadas: en frio y en caliente).
	Mundo w;
	w.con_versiones = !cpu_conc;
	w.sin_ebr       = false;
	Contadores c;
	Backend    be;
	be.w            = &w;
	be.cache.w      = &w;
	be.cache.mentir = err == Error::NoCortaFallo;
	be.err          = err;
	be.c            = &c;
	be.todos        = e;
	if (!cpu_conc) {
		be.ref      = &ref.registro;
		be.ref_elem = &ref.registro_elem;
	}
	Config cfg;
	cfg.hilos     = hilos;
	cfg.tam_trozo = trozo;
	cfg.verifica  = true;
	std::atomic<bool> parar {false};
	std::thread       cpu;
	if (cpu_conc)
		cpu = std::thread([&] {
			std::mt19937_64 rr(semilla ^ 0x55);
			while (!parar.load(std::memory_order_relaxed)) {
				w.EscribeCpu(static_cast<uint32_t>(rr() % KB));
				std::this_thread::yield();
			}
		});
	Orquestador<Backend>::Medida m;
	{
		Orquestador<Backend> o(be, cfg);
		m = o.Procesar(e);
	}
	parar = true;
	if (cpu.joinable()) cpu.join();
	if (w.registro != ref.registro || w.registro_elem != ref.registro_elem) ++t.dif;
	if (w.ganchos != ref.ganchos) ++t.dif, ++t.dif_ganchos;
	++t.casos;
	t.draws += ref.registro.size();
	t.grabadas += c.grabadas.load();
	t.viejos += w.viejos;
	t.liberada += w.vista_liberada_exec + w.vista_liberada_t.load();
	t.ver_dif += m.verifica_diferencias;
	t.verificados += m.verificados;
	t.en_serie += m.en_serie;
	t.descartes += m.descartes;
	t.cortes_orq += m.cortes;
	for (size_t i = 0; i < t.cortes.size(); ++i) t.cortes[i] += c.cortes[i].load();
}

const char* NombreErr(Error e) {
	switch (e) {
		case Error::NoCortaLayout: return "graba sin cortar ante una transicion (nuevo)";
		case Error::EjecutaEnUnir: return "M del corte antes que lo ya grabado (nuevo)";
		case Error::NoComparaVista: return "no compara id/vista/layout";
		case Error::NoMiraSello: return "no revisa sellos (CPU concurrente)";
		case Error::NoCortaFallo: return "sondeo no corta ante fallo de pipeline";
		case Error::MAnticipada: return "M de un acierto que escribe, antes de draws del mismo secundario (nuevo)";
		case Error::OrdenGanchos: return "ganchos de observacion en otro orden (5-1b)";
		case Error::DatoGanchoMal: return "gancho con un dato capturado mal (5-1b)";
		default: return "ninguno";
	}
}

void Imprime(const char* que, const Total& t) {
	std::printf("%s: casos %llu, DIFERENCIAS %llu, draws %llu (grabadas por traductores %llu), verificados %llu con %llu "
	            "diferencias, datos viejos %llu, vistas liberadas usadas %llu, en serie %llu, descartes %llu, cortes %llu\n  "
	            "cortes del sondeo:",
	            que, (unsigned long long)t.casos, (unsigned long long)t.dif, (unsigned long long)t.draws,
	            (unsigned long long)t.grabadas, (unsigned long long)t.verificados, (unsigned long long)t.ver_dif,
	            (unsigned long long)t.viejos, (unsigned long long)t.liberada, (unsigned long long)t.en_serie,
	            (unsigned long long)t.descartes, (unsigned long long)t.cortes_orq);
	for (size_t i = 1; i < t.cortes.size(); ++i)
		if (t.cortes[i] != 0)
			std::printf(" %s=%llu", Trad::Nombre(static_cast<Trad::Motivo>(i)), (unsigned long long)t.cortes[i]);
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t casos    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2000;
	const uint64_t semillas = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	const bool     solo_controles = argc > 3 && std::strcmp(argv[3], "controles") == 0;
	bool           ok = true;
	if (!solo_controles)
		for (uint64_t s = 0; s < semillas; ++s) {
			for (int multi = 0; multi < 2; ++multi) {
				Total t;
				for (uint64_t i = 0; i < casos; ++i) Caso((s + 1) * 1000003ull + i, multi != 0, Error::Ninguno, false, t);
				char que[96];
				std::snprintf(que, sizeof que, "semilla %llu, %s", (unsigned long long)s, multi ? "N=1-8" : "N=1");
				Imprime(que, t);
				ok = ok && t.dif == 0 && t.ver_dif == 0 && t.viejos == 0 && t.liberada == 0;
			}
			Total t;
			for (uint64_t i = 0; i < casos / 4; ++i) Caso((s + 7) * 7000003ull + i, true, Error::Ninguno, true, t);
			char que[96];
			std::snprintf(que, sizeof que, "semilla %llu, N=1-8, CPU concurrente", (unsigned long long)s);
			Imprime(que, t);
			ok = ok && t.dif == 0 && t.viejos == 0 && t.liberada == 0;
		}
	// Controles: cada error metido a proposito tiene que dar diferencias (o datos viejos).
	const Error errs[] = {Error::NoCortaLayout, Error::EjecutaEnUnir, Error::NoComparaVista, Error::NoMiraSello,
	                      Error::NoCortaFallo, Error::MAnticipada, Error::OrdenGanchos, Error::DatoGanchoMal};
	for (Error er: errs) {
		Total      t;
		const bool conc = er == Error::NoMiraSello;
		const uint64_t n = conc ? 600 : er == Error::NoComparaVista ? 4000 : 400;
		for (uint64_t i = 0; i < n; ++i) Caso(99991ull + i, true, er, conc, t);
		const bool detectado = t.dif != 0 || t.viejos != 0 || t.ver_dif != 0;
		std::printf("CONTROL %s: %s (diferencias %llu de %llu casos, en ganchos %llu, datos viejos %llu, verificador %llu)\n",
		            NombreErr(er), detectado ? "DETECTADO" : "NO DETECTADO", (unsigned long long)t.dif,
		            (unsigned long long)t.casos, (unsigned long long)t.dif_ganchos, (unsigned long long)t.viejos,
		            (unsigned long long)t.ver_dif);
		ok = ok && detectado;
	}
	std::printf(ok ? "RESULTADO: OK\n" : "RESULTADO: FALLO\n");
	return ok ? 0 : 1;
}
