// (kyty-base-multihilo, paso 2) Simulacion en Linux del orquestador (src/graphics/guest_gpu/mt/orquestador.h) con
// dobles de las caches que siguen el contrato T/M de las ramas kyty-mh-*:
//  - buferes: el indice sin cerrojo REAL de mh-buffers (local/buffercache-mh.h: BcMh::Index, ReadSection, Pack) +
//    epocas de registro por pagina (LookupBufferMh / MaterializeBufferMh / FindBuffer con uniones que re-registran);
//  - imagenes: tickets con epoca de mapeo e id visto (ResolveImageMt / MaterializeImage / FindImage con alias);
//  - registrador: lista normalizada de llamadas (draw con sus ids, etiquetas, esperas) y protocolo del primario
//    (EndRendering antes de Execute, InvalidateGraphicsState despues).
// Compara, a 0 diferencias, contra el camino serial (un hilo, elemento a elemento, FindBuffer/FindImage en el momento),
// y ejerce el verificador KYTY_MT_VERIFICA del orquestador. Controles con errores metidos a proposito.
//   g++ -std=c++20 -O2 -pthread -I src tests/MtOrquestadorSim.cpp -o /tmp/mtsim && /tmp/mtsim 5000 3
//   (TSan) g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I src tests/MtOrquestadorSim.cpp -o /tmp/mtsim_tsan
#include "graphics/guest_gpu/mt/enganche.h" // (paso 3: Clasifica y log [mt] reales)
#include "graphics/guest_gpu/mt/mtTrad.h"   // (paso 3: contexto real del traductor)
#include "graphics/guest_gpu/mt/orquestador.h"
#include "local/buffercache-mh.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <map>
#include <mutex>
#include <thread>
#include <memory>
#include <random>
#include <string>
#include <utility>

using namespace Libs::Graphics::Mt;

namespace {

constexpr uint32_t MaxClaves = 512;

struct Elem {
	enum Tipo { Draw, Etiqueta, Espera, LeeMem, EscribeCpu } tipo = Draw; // EscribeCpu: el juego escribe el bufer kb
	uint32_t kb = 0, ki = 0;     // Draw/LeeMem: bufer e imagen
	uint32_t dir = 0, valor = 0; // Etiqueta: escribe dir=valor; Espera/LeeMem: lee dir
};

// Errores metidos a proposito (controles).
// (§13) NoMiraSucio: LookupBufferMh y la materializacion ignoran los sellos de pagina limpia; NoMiraSucioM: solo la
// materializacion no vuelve a comprobarlos (el acierto de T se da por bueno aunque la CPU escribiera despues).
enum class Error { Ninguno, NoCorta, NoComparaId, EfectosFueraDeOrden, CtxSinLimpiar, NoMiraSucio, NoMiraSucioM };

// Estado del emulador simulado. Las caches solo se escriben en M (hilo orquestador); T lee sin cerrojo.
struct Mundo {
	// --- buferes (indice real de mh-buffers)
	std::unique_ptr<BcMh::Index<14, 40, 16>>         idx = std::make_unique<BcMh::Index<14, 40, 16>>();
	std::atomic<uint64_t>                            reg_epoch {1};
	std::array<std::atomic<uint64_t>, MaxClaves + 1> cambio {}; // epoca del ultimo cambio de registro de la pagina
	uint32_t                                         gen = 1;
	// --- imagenes
	std::array<std::atomic<uint64_t>, MaxClaves + 1> img {};
	std::atomic<uint64_t>                            map_epoch {1};
	uint64_t                                         img_sig     = 1;
	uint64_t                                         reregistros = 0; // uniones de buferes y alias de imagenes
	// --- (§13) escrituras de la CPU sobre los buferes. `region` = cerrojo de la region del MemoryTracker: lo toman la
	// CPU al ensuciar, el render al subir/certificar y a la materializacion. cpu_epoch sube ANTES de ensuciar (como
	// RegionManager::ChangeState); sellos = el Index real de sellos (BcMh::StampsClean), escrito solo por el render.
	std::mutex                                       region;
	std::array<std::atomic<uint64_t>, MaxClaves + 1> cpu_epoch {};
	std::unique_ptr<BcMh::Index<14, 40, 16>>         sellos = std::make_unique<BcMh::Index<14, 40, 16>>();
	std::array<bool, MaxClaves + 1>                  sucia {};      // (region) escrituras de la CPU sin subir
	std::array<uint64_t, MaxClaves + 1>              escrituras {}; // (region) version de los datos en la RAM del juego
	std::array<uint64_t, MaxClaves + 1>              ver_gpu {};    // (region) version subida al bufer
	std::array<uint64_t, MaxClaves + 1>              subidas {};    // (region) subidas hechas
	std::vector<uint64_t>                            datos;         // (kb, version que lee la GPU) de cada draw, en orden
	uint64_t                                         viejos = 0;    // draws grabados con datos viejos (debe ser 0)
	std::atomic<uint64_t>                            aciertos_sucios {0}; // T: acierto con la pagina sucia todo el rato
	Mundo() {
		for (auto& e: cpu_epoch) e.store(1, std::memory_order_relaxed);
		for (auto& e: sucia) e = true; // (como RegionManager: todo empieza sucio)
	}
	// CPU (hilo del juego o efecto en orden): escribe en el bufer k (fallo de escritura -> sucia, epoca antes).
	void EscribeCpu(uint32_t k) {
		const std::lock_guard l(region);
		cpu_epoch[k].fetch_add(1, std::memory_order_release);
		sucia[k] = true;
		++escrituras[k];
	}
	// M (render): ObtainBuffer -> sube lo sucio, protege y certifica (MhPublishClean).
	void Obtain(uint32_t k) {
		const std::lock_guard l(region);
		if (sucia[k]) {
			ver_gpu[k] = escrituras[k];
			sucia[k]   = false;
			++subidas[k];
		}
		sellos->Store(k, cpu_epoch[k].load(std::memory_order_acquire) + 1);
	}
	// Oraculo (render, en orden; region tomada): la version que leera la GPU en este draw; cuenta datos viejos. Se mira
	// en el mismo cerrojo que la comprobacion de M / la subida: una escritura posterior es posterior en el tiempo del juego.
	void DatoBajo(uint32_t k) {
		if (sucia[k] || ver_gpu[k] != escrituras[k]) ++viejos;
		datos.push_back((uint64_t {k} << 40) ^ ver_gpu[k]);
	}
	// Camino serial: ObtainBuffer y el draw, sin escrituras de la CPU entre medias (la subida protege).
	void ObtainYDato(uint32_t k) {
		const std::lock_guard l(region);
		if (sucia[k]) {
			ver_gpu[k] = escrituras[k];
			sucia[k]   = false;
			++subidas[k];
		}
		sellos->Store(k, cpu_epoch[k].load(std::memory_order_acquire) + 1);
		DatoBajo(k);
	}
	// --- salida
	std::map<uint32_t, uint32_t> mem;
	std::vector<uint64_t>        comandos; // lista normalizada de llamadas, en orden
	std::vector<uint64_t>        efectos;
	uint64_t                     protocolo_mal = 0;
	bool                         pase_abierto  = false;
	bool                         estado_ligado = false;

	// M: FindBuffer. Crea si falta; a veces une con la vecina (la re-registra con otro id: invalida aciertos).
	uint64_t FindBuffer(uint32_t k) {
		if (uint64_t v = idx->Load(k); v != 0) return v;
		auto registrar = [&](uint32_t p) {
			const uint64_t e = reg_epoch.fetch_add(1, std::memory_order_acq_rel) + 1; // (sube antes de escribir)
			cambio[p].store(e, std::memory_order_release);
			const uint64_t v = BcMh::Pack(p + 1, ++gen);
			idx->Store(p, v);
			return v;
		};
		const uint64_t v = registrar(k);
		if (k + 1 < MaxClaves && idx->Load(k + 1) != 0 && (k * 7u) % 5u == 0) {
			++reregistros;
			(void)registrar(k + 1);
		}
		return v;
	}
	// M: FindImage. Crea si falta; a veces sube la epoca de mapeo o hace alias con la vecina.
	uint64_t FindImage(uint32_t k) {
		if (uint64_t v = img[k].load(std::memory_order_acquire); v != 0) return v;
		const uint64_t v = ++img_sig;
		img[k].store(v, std::memory_order_release);
		if (k % 3 == 0) map_epoch.fetch_add(1, std::memory_order_acq_rel);
		if (k % 4 == 0 && img[k ^ 1u].load(std::memory_order_relaxed) != 0) {
			++reregistros;
			img[k ^ 1u].store(++img_sig, std::memory_order_release);
		}
		return v;
	}
};

struct HitB {
	uint64_t id = 0, epoch = 0, sello = 0;
};
struct Ticket {
	uint64_t id = 0, map = 0;
};

// T: LookupBufferMh (solo lectura del indice y de atomicos, dentro de una seccion EBR).
bool LookupBufferMh(const Mundo& w, uint32_t k, HitB& h, Error err) {
	const BcMh::ReadSection s;
	if (!s.ok()) return false;
	h.epoch = w.reg_epoch.load(std::memory_order_acquire) - 1;
	h.id    = w.idx->Load(k);
	if (h.id == 0) return false;
	if (err == Error::NoMiraSucio) return true;
	// (§13) Sellos de pagina limpia: el mismo codigo que BufferCache::MhRangeClean (T: solo cargas atomicas).
	return BcMh::StampsClean(*w.sellos, k, k, [&](uint64_t p, uint64_t& e) {
		e = w.cpu_epoch[p].load(std::memory_order_acquire);
		return true;
	}, h.sello);
}
// Oraculo de T (solo test): estado bajo el cerrojo de la region antes y despues de la busqueda.
struct Foto {
	bool     sucia = false;
	uint64_t escr = 0, sub = 0;
};
Foto Mira(Mundo& w, uint32_t k) {
	const std::lock_guard l(w.region);
	return {w.sucia[k], w.escrituras[k], w.subidas[k]};
}
// M: MaterializeBufferMh: el acierto si no hubo cambio de registro desde su epoca; si no, FindBuffer.
// `dato`: (oraculo) si se acepta el acierto, apunta en el mismo cerrojo la version que leera la GPU.
uint64_t MaterializeBufferMh(Mundo& w, uint32_t k, const HitB* h, Error err, bool dato = false) {
	if (h == nullptr) return w.FindBuffer(k);
	const uint64_t id = err == Error::NoComparaId || w.cambio[k].load(std::memory_order_acquire) <= h->epoch ? h->id : w.FindBuffer(k);
	if (id != h->id) return id;
	const std::lock_guard l(w.region);
	if (err == Error::NoComparaId || err == Error::NoMiraSucio || err == Error::NoMiraSucioM) {
		if (dato) w.DatoBajo(k);
		return id;
	}
	// (§13) Mismo id: estado real bajo el cerrojo de la region: limpia, sello == epoca + 1 y el mismo sello que vio T.
	uint64_t              sello = 0;
	const bool ok = BcMh::StampsClean(*w.sellos, k, k, [&](uint64_t p, uint64_t& e) {
		e = w.cpu_epoch[p].load(std::memory_order_acquire);
		return !w.sucia[p];
	}, sello);
	if (!ok || sello != h->sello) return 0; // (0: id distinto -> descartar y re-traducir)
	if (dato) w.DatoBajo(k);
	return id;
}
// T: ResolveImageMt (lee la epoca de mapeo antes).
Ticket ResolveImageMt(const Mundo& w, uint32_t k) {
	Ticket t;
	t.map = w.map_epoch.load(std::memory_order_acquire);
	t.id  = w.img[k].load(std::memory_order_acquire);
	return t;
}
// M: MaterializeImage.
uint64_t MaterializeImage(Mundo& w, uint32_t k, const Ticket& t, Error err) {
	if (t.id != 0 && (err == Error::NoComparaId ||
	                  (w.map_epoch.load(std::memory_order_acquire) == t.map && w.img[k].load(std::memory_order_acquire) == t.id)))
		return t.id;
	return w.FindImage(k);
}

uint64_t Cmd(uint64_t tipo, uint64_t a, uint64_t b) { return (tipo << 60) ^ (a << 32) ^ b; }
uint64_t CmdDraw(uint32_t kb, uint64_t idb, uint32_t ki, uint64_t idi) {
	return Cmd(1, kb, idb * 1000003u) ^ (uint64_t {ki} << 20) ^ (idi * 0x9E3779B97F4A7C15ull);
}

struct Backend {
	using Elemento = Elem;
	struct Acierto {
		size_t   elem = 0, pos_cmd = 0, pos_ef = 0;
		uint32_t kb = 0, ki = 0;
		HitB     hb;
		Ticket   ti;
	};
	struct Salida {
		std::vector<uint64_t> cmds, efectos;
		std::vector<Acierto>  aciertos;
		bool                  secundario = false;
	};
	struct Peticion {
		uint32_t kb = 0, ki = 0;
	};

	Mundo* w   = nullptr;
	Error  err = Error::Ninguno;
	// verificador
	uint64_t reregistros_tras_unir = 0, dif_atajo = 0;
	bool     verifica = false;

	bool EnOrden(const Elem& e) const { return e.tipo == Elem::Espera || e.tipo == Elem::LeeMem || e.tipo == Elem::EscribeCpu; }

	// T: graba en el secundario de su Lane; solo llamadas T. Los aciertos y el corte van por el contexto REAL del
	// traductor (mt/mtTrad.h: Ctx, Ambito, Cortar, ApuntaBufer/ApuntaImagen), uno por hilo; de ahi salen los aciertos.
	using CtxS = Trad::Ctx<HitB, Ticket>;
	size_t Traducir(std::span<const Elem> e, size_t desde, size_t hasta, Salida& out, Peticion& pet) const {
		static thread_local CtxS ctx;
		static thread_local CtxS anterior; // (control: los aciertos que apunto la llamada anterior de este hilo)
		ctx.Limpia();
		if (err == Error::CtxSinLimpiar) { // (control: no limpia lo del trozo anterior; acotado a una llamada)
			ctx.buferes  = anterior.buferes;
			ctx.imagenes = anterior.imagenes;
		}
		const size_t viejos = ctx.buferes.size();
		const Trad::Ambito<HitB, Ticket> ambito(ctx);
		struct Pos {
			size_t elem, cmd, ef;
		};
		std::vector<Pos> pos;
		out.secundario = true;
		size_t fin     = hasta;
		for (size_t i = desde; i < hasta; ++i) {
			const Elem& x = e[i];
			ctx.elem      = i;
			if (x.tipo == Elem::Draw) {
				HitB         hb;
				const Foto   antes = Mira(*w, x.kb);
				const bool   okb   = LookupBufferMh(*w, x.kb, hb, err);
				if (okb) { // acierto con la pagina sucia, sin subidas ni escrituras durante toda la busqueda: error de T
					const Foto despues = Mira(*w, x.kb);
					if (antes.sucia && despues.sucia && antes.escr == despues.escr && antes.sub == despues.sub)
						w->aciertos_sucios.fetch_add(1, std::memory_order_relaxed);
				}
				const Ticket ti  = ResolveImageMt(*w, x.ki);
				if (!okb) (void)Trad::Cortar<HitB, Ticket>(Trad::Motivo::FalloBufer);
				if (ti.id == 0) (void)Trad::Cortar<HitB, Ticket>(Trad::Motivo::FalloImagen);
				if (ctx.corte != Trad::Motivo::Ninguno && err != Error::NoCorta) {
					pet = {x.kb, x.ki};
					fin = i;
					break;
				}
				ctx.corte = Trad::Motivo::Ninguno;
				Trad::ApuntaBufer<HitB, Ticket>(hb);
				Trad::ApuntaImagen<HitB, Ticket>(ti);
				pos.push_back({i, out.cmds.size(), out.efectos.size()});
				out.cmds.push_back(CmdDraw(x.kb, hb.id, x.ki, ti.id));
			} else if (x.tipo == Elem::Etiqueta) {
				out.cmds.push_back(Cmd(2, x.dir, x.valor));
				out.efectos.push_back(Cmd(2, x.dir, x.valor));
			}
		}
		if (err == Error::CtxSinLimpiar) {
			anterior.buferes.assign(ctx.buferes.begin() + static_cast<std::ptrdiff_t>(viejos), ctx.buferes.end());
			anterior.imagenes.assign(ctx.imagenes.begin() + static_cast<std::ptrdiff_t>(viejos), ctx.imagenes.end());
		}
		// Aciertos apuntados -> lista para MaterializarAciertos (en orden; bufer e imagen del mismo elemento).
		const size_t nb = ctx.buferes.size(), np = pos.size();
		for (size_t j = 0; j < nb && j < ctx.imagenes.size(); ++j) {
			const size_t el = ctx.buferes[j].first;
			const Pos&   p  = j + np >= nb ? pos[j + np - nb] : Pos {el, 0, 0}; // (los del trozo son los ultimos np)
			const Elem   xe = el < e.size() ? e[el] : Elem {}; // (control: un acierto viejo puede ser de otro envio)
			out.aciertos.push_back({el, p.cmd, p.ef, xe.kb, xe.ki, ctx.buferes[j].second, ctx.imagenes[j].second});
		}
		return fin;
	}
	void Materializar(const Peticion& p) { // (la peticion de un fallo de bufer pasa por ObtainBuffer: sube y certifica)
		(void)MaterializeBufferMh(*w, p.kb, nullptr, err);
		w->Obtain(p.kb);
		(void)MaterializeImage(*w, p.ki, Ticket {}, err);
	}
	void TraducirUnoEnSerie(const Elem& x, Salida& out) { SerialElem(x, out, true); }
	size_t MaterializarAciertos(Salida& out) {
		for (size_t n = 0; n < out.aciertos.size(); ++n) {
			const Acierto& a = out.aciertos[n];
			if (verifica) { // (el atajo de epoca frente a lo que daria FindBuffer/FindImage ahora; ya existen: sin efectos)
				const uint64_t fb = w->idx->Load(a.kb), fi = w->img[a.ki].load(std::memory_order_acquire);
				const uint64_t mb = MaterializeBufferMh(*w, a.kb, &a.hb, err), mi = MaterializeImage(*w, a.ki, a.ti, err);
				// (§13: mb == 0 es el rechazo por paginas ensuciadas, no un id viejo; la union lo descarta igual)
				if (fb != 0 && fi != 0 && ((mb != 0 && fb != mb) || fi != mi)) {
					if (dif_atajo++ < 3)
						std::printf("[mt-verifica] draw %zu: causa: acierto materializado con id viejo (bufer %u, imagen %u)\n",
						            a.elem, a.kb, a.ki);
				}
			}
			const uint64_t ii = MaterializeImage(*w, a.ki, a.ti, err);
			const size_t   nd = w->datos.size();
			const uint64_t ib = MaterializeBufferMh(*w, a.kb, &a.hb, err, ii == a.ti.id);
			if (ib != a.hb.id || ii != a.ti.id) { // id distinto: se descarta lo grabado desde este draw
				const size_t elem = a.elem;
				out.cmds.resize(a.pos_cmd);
				out.efectos.resize(a.pos_ef);
				out.aciertos.clear();
				w->datos.resize(nd); // (el dato de un draw descartado no cuenta)
				return elem;
			}
		}
		out.aciertos.clear();
		return SIZE_MAX;
	}
	// Camino serial actual de un elemento (FindBuffer/FindImage en el momento). Sin aplicar efectos.
	// `datos` = false (verificador): sin subir ni apuntar datos.
	void SerialElem(const Elem& x, Salida& s, bool datos = true) {
		if (x.tipo == Elem::Draw) {
			const uint64_t b = w->FindBuffer(x.kb);
			if (datos) w->ObtainYDato(x.kb);
			const uint64_t i = w->FindImage(x.ki);
			s.cmds.push_back(CmdDraw(x.kb, b, x.ki, i));
		} else if (x.tipo == Elem::Etiqueta) {
			s.cmds.push_back(Cmd(2, x.dir, x.valor));
			s.efectos.push_back(Cmd(2, x.dir, x.valor));
		} else {
			TraducirEnOrden(x, s);
		}
	}
	ResultadoVerifica Verificar(std::span<const Elem> e, size_t desde, size_t hasta, const Salida& out) {
		ResultadoVerifica r;
		r.diferencias = std::exchange(dif_atajo, 0);
		if (w->reregistros != reregistros_tras_unir) { // un acierto anterior del trozo pudo cambiar despues de usarse
			r.omitido = true;
			return r;
		}
		Salida s;
		for (size_t i = desde; i < hasta; ++i) SerialElem(e[i], s, false);
		if (s.cmds.size() != out.cmds.size() || s.efectos.size() != out.efectos.size()) {
			++r.diferencias;
			std::printf("[mt-verifica] trozo %zu-%zu: causa: numero de llamadas %zu/%zu, efectos %zu/%zu\n", desde, hasta,
			            out.cmds.size(), s.cmds.size(), out.efectos.size(), s.efectos.size());
			return r;
		}
		for (size_t i = 0; i < s.cmds.size(); ++i)
			if (s.cmds[i] != out.cmds[i]) {
				if (r.diferencias++ < 2) std::printf("[mt-verifica] trozo %zu-%zu: causa: llamada %zu distinta (ids)\n", desde, hasta, i);
			}
		for (size_t i = 0; i < s.efectos.size(); ++i)
			if (s.efectos[i] != out.efectos[i]) ++r.diferencias;
		return r;
	}
	void TraducirEnOrden(const Elem& x, Salida& out) {
		const uint32_t m = w->mem.count(x.dir) ? w->mem[x.dir] : 0;
		if (x.tipo == Elem::Espera) {
			out.cmds.push_back(Cmd(3, x.dir, m));
		} else if (x.tipo == Elem::EscribeCpu) { // efecto en orden: lo aplica Unir
			out.efectos.push_back(Cmd(5, x.kb, 0));
		} else { // LeeMem: draw cuyo dato depende de memoria escrita por efectos anteriores
			const uint64_t b = w->FindBuffer(x.kb);
			w->ObtainYDato(x.kb);
			out.cmds.push_back(Cmd(4, x.kb, b ^ m));
		}
	}
	void Unir(Salida&& s) {
		if (s.secundario) {
			w->pase_abierto = false;                   // EndRendering antes de Pools::Execute
			if (w->pase_abierto) ++w->protocolo_mal;   // (Execute con el pase abierto)
			w->estado_ligado = false;                  // InvalidateGraphicsState despues
		} else {
			w->pase_abierto  = true; // el primario graba (abre pase si hace falta)
			w->estado_ligado = true;
		}
		for (auto c: s.cmds) w->comandos.push_back(c);
		std::vector<uint64_t> ef = s.efectos;
		if (err == Error::EfectosFueraDeOrden && ef.size() > 1) std::swap(ef.front(), ef.back());
		for (auto f: ef) {
			w->efectos.push_back(f);
			if ((f >> 60) == 5) w->EscribeCpu(static_cast<uint32_t>((f >> 32) & 0xFFFFFFF)); // (§13) la CPU escribe
			else w->mem[static_cast<uint32_t>((f >> 32) & 0xFFFFFFF)] = static_cast<uint32_t>(f & 0xFFFFFFFF);
		}
		reregistros_tras_unir = w->reregistros;
	}
};

// Referencia: un solo hilo, en orden, elemento a elemento (el hilo de render de hoy).
void Serial(Mundo& w, const std::vector<Elem>& e) {
	Backend be;
	be.w = &w;
	for (const Elem& x: e) {
		Backend::Salida s;
		be.SerialElem(x, s);
		be.Unir(std::move(s));
	}
}

struct Totales {
	uint64_t casos = 0, diferencias = 0, trozos = 0, cortes = 0, descartes = 0, verificados = 0, omitidos = 0,
	         verif_dif = 0, protocolo = 0;
	uint64_t viejos = 0, aciertos_sucios = 0, en_serie = 0, escrituras_cpu = 0, dif_datos = 0; // (§13)
};

// Un orquestador por numero de hilos, reutilizado en toda la prueba: los hilos de traduccion son fijos, como en el
// emulador (cada hilo toma para siempre una de las 64 ranuras EBR de BcMh; sin ranura, LookupBufferMh da miss).
Backend                                              g_be;
std::array<std::unique_ptr<Orquestador<Backend>>, 9> g_orq;

// `cpu_hilo`: ademas de las escrituras en orden (EscribeCpu), un hilo del "juego" escribe en buferes al azar durante
// todo el envio (sin orden con la GPU): entonces no se compara con la referencia (depende del momento), solo oraculos.
Totales Correr(int casos, uint64_t semilla, Error err, bool verifica, int hilos_max, bool cpu_hilo = false) {
	Totales  tot;
	Backend& be = g_be;
	be.err      = err;
	be.verifica = verifica;
	be.dif_atajo = 0;
	auto& orq   = g_orq;
	std::mt19937_64 rng(semilla);
	for (int c = 0; c < casos; ++c) {
		const size_t   n_env  = 1 + rng() % 4;
		const uint32_t claves = 2 + rng() % (MaxClaves - 2);
		const int pct_et = rng() % 10, pct_wait = rng() % 4, pct_lee = rng() % 4, pct_cpu = rng() % 6;
		std::vector<std::vector<Elem>> envios(n_env);
		for (auto& env: envios) {
			env.resize(rng() % 3000);
			for (auto& x: env) {
				int r   = rng() % 100;
				x.kb    = rng() % claves;
				x.ki    = rng() % claves;
				x.dir   = rng() % 16;
				x.valor = rng() % 1000;
				x.tipo  = r < pct_et ? Elem::Etiqueta : r < pct_et + pct_wait ? Elem::Espera
				        : r < pct_et + pct_wait + pct_lee                       ? Elem::LeeMem
				        : r < pct_et + pct_wait + pct_lee + pct_cpu             ? Elem::EscribeCpu
				                                                                : Elem::Draw;
			}
		}
		auto ref = std::make_unique<Mundo>(), par = std::make_unique<Mundo>();
		for (uint32_t k = 0; k < claves; ++k) { // cache medio caliente (fotogramas anteriores), igual en los dos
			if (rng() % 2) (void)ref->FindBuffer(k), (void)par->FindBuffer(k), ref->Obtain(k), par->Obtain(k);
			if (rng() % 2) (void)ref->FindImage(k), (void)par->FindImage(k);
		}
		for (auto& env: envios) Serial(*ref, env);
		Config cfg;
		cfg.activo               = true;
		cfg.verifica             = verifica;
		cfg.hilos                = 1 + static_cast<uint32_t>(rng() % static_cast<uint64_t>(hilos_max));
		cfg.tam_trozo            = 8 + static_cast<uint32_t>(rng() % 400);
		be.w                     = par.get();
		be.reregistros_tras_unir = par->reregistros;
		auto& o                  = orq.at(cfg.hilos);
		if (!o) o = std::make_unique<Orquestador<Backend>>(be, cfg);
		o->SetTamTrozo(cfg.tam_trozo);
		o->SetVerifica(cfg.verifica);
		std::atomic<bool> parar {false};
		std::thread       juego;
		if (cpu_hilo)
			juego = std::thread([&, sem = rng()] {
				std::mt19937_64 r(sem);
				while (!parar.load(std::memory_order_relaxed)) {
					par->EscribeCpu(static_cast<uint32_t>(r() % claves));
					for (int s = 0; s < 64; ++s) std::atomic_signal_fence(std::memory_order_seq_cst);
				}
			});
		for (auto& env: envios) {
			auto m = o->Procesar(env);
			tot.cortes += m.cortes, tot.trozos += m.trozos, tot.descartes += m.descartes, tot.en_serie += m.en_serie;
			tot.verificados += m.verificados, tot.omitidos += m.verifica_omitidos, tot.verif_dif += m.verifica_diferencias;
		}
		parar = true;
		if (juego.joinable()) juego.join();
		const bool igual = cpu_hilo || (ref->comandos == par->comandos && ref->efectos == par->efectos && ref->mem == par->mem &&
		                                ref->gen == par->gen && ref->img_sig == par->img_sig);
		if (!cpu_hilo && ref->datos != par->datos) ++tot.dif_datos;
		tot.protocolo += par->protocolo_mal;
		tot.viejos += par->viejos;
		tot.aciertos_sucios += par->aciertos_sucios.load();
		for (uint32_t k = 0; k < claves; ++k) tot.escrituras_cpu += par->escrituras[k];
		++tot.casos;
		if (!igual) ++tot.diferencias;
	}
	return tot;
}

void Imprime(const char* nombre, uint64_t semilla, const Totales& t) {
	std::printf("[mt-sim] %s semilla %llu: casos %llu, diferencias %llu, trozos %llu, cortes %llu, descartes %llu, "
	            "verificados %llu, omitidos %llu, diferencias del verificador %llu, protocolo %llu\n"
	            "        (CPU) escrituras %llu, datos distintos de la referencia %llu, datos viejos grabados %llu, aciertos "
	            "sobre paginas sucias %llu, en serie %llu\n",
	            nombre, static_cast<unsigned long long>(semilla), static_cast<unsigned long long>(t.casos),
	            static_cast<unsigned long long>(t.diferencias), static_cast<unsigned long long>(t.trozos),
	            static_cast<unsigned long long>(t.cortes), static_cast<unsigned long long>(t.descartes),
	            static_cast<unsigned long long>(t.verificados), static_cast<unsigned long long>(t.omitidos),
	            static_cast<unsigned long long>(t.verif_dif), static_cast<unsigned long long>(t.protocolo),
	            static_cast<unsigned long long>(t.escrituras_cpu), static_cast<unsigned long long>(t.dif_datos),
	            static_cast<unsigned long long>(t.viejos), static_cast<unsigned long long>(t.aciertos_sucios),
	            static_cast<unsigned long long>(t.en_serie));
}

} // namespace

int main(int argc, char** argv) {
	const int casos    = argc > 1 ? std::atoi(argv[1]) : 2000;
	const int semillas = argc > 2 ? std::atoi(argv[2]) : 3;
	bool      ok       = true;
	for (int s = 0; s < semillas; ++s) {
		const uint64_t sem = 12345 + 1000003ull * static_cast<uint64_t>(s);
		const Totales  uno = Correr(casos, sem, Error::Ninguno, true, 1); // N = 1
		const Totales  var = Correr(casos, sem, Error::Ninguno, true, 8); // N = 1..8
		const Totales  cpu = Correr(casos / 4 + 1, sem, Error::Ninguno, true, 8, true); // + hilo del juego escribiendo
		Imprime("N=1  ", sem, uno);
		Imprime("N=1-8", sem, var);
		Imprime("N=1-8 + CPU concurrente", sem, cpu);
		for (const Totales* t: {&uno, &var, &cpu})
			ok = ok && t->diferencias == 0 && t->verif_dif == 0 && t->protocolo == 0 && t->descartes > 0 && t->dif_datos == 0 &&
			     t->viejos == 0 && t->aciertos_sucios == 0 && t->escrituras_cpu > 0;
	}
	// Controles: cada error metido a proposito tiene que verse (contra la referencia y, si aplica, en el verificador).
	const int     cc = casos < 400 ? casos : 400;
	const Totales c1 = Correr(cc, 777, Error::NoCorta, true, 4);
	const Totales c2 = Correr(cc, 777, Error::NoComparaId, true, 4);
	const Totales c3 = Correr(cc, 777, Error::EfectosFueraDeOrden, false, 4);
	Imprime("CONTROL no corta ante fallo   ", 777, c1);
	Imprime("CONTROL no compara el id      ", 777, c2);
	const Totales c4 = Correr(cc, 777, Error::CtxSinLimpiar, true, 4);
	const Totales c5 = Correr(cc, 777, Error::NoMiraSucio, false, 4);
	const Totales c6 = Correr(cc, 777, Error::NoMiraSucioM, false, 4);
	const Totales c7 = Correr(cc / 4 + 1, 777, Error::NoMiraSucioM, false, 4, true);
	Imprime("CONTROL efectos fuera de orden", 777, c3);
	Imprime("CONTROL contexto sin limpiar  ", 777, c4);
	Imprime("CONTROL no mira paginas sucias", 777, c5);
	Imprime("CONTROL M no revisa lo sucio  ", 777, c6);
	Imprime("CONTROL M no revisa + CPU conc", 777, c7);
	// Enganche (mt/enganche.h): en el paso 3 ningun envio entra al orquestador; todas las combinaciones tienen motivo.
	uint64_t combinaciones = 0, al_orquestador = 0;
	for (int g = 0; g < 2; ++g)
		for (int c = 0; c < 2; ++c)
			for (uint32_t q = 0; q < 3; ++q)
				for (int ccb = 0; ccb < 2; ++ccb)
					for (uint32_t sp = 0; sp < 5; ++sp)
						for (uint32_t tj = 0; tj < 3; ++tj) {
							const Enganche::Envio env {g == 1, c == 1, q, ccb == 1, sp, tj};
							++combinaciones;
							if (Enganche::Nota(env)) ++al_orquestador;
						}
	Enganche::Log(true);
	std::printf("[mt-sim] enganche: %llu combinaciones, al orquestador %llu (debe ser 0 en el paso 3)\n",
	            static_cast<unsigned long long>(combinaciones), static_cast<unsigned long long>(al_orquestador));
	ok = ok && al_orquestador == 0;
	const bool controles = c1.diferencias > 0 && c1.verif_dif > 0 && c2.diferencias > 0 && c2.verif_dif > 0 && c3.diferencias > 0 &&
	                       (c4.diferencias > 0 || c4.verif_dif > 0) && c5.viejos > 0 && c5.dif_datos > 0 &&
	                       c5.aciertos_sucios > 0 && c6.viejos > 0 && c6.dif_datos > 0 && c7.viejos > 0;
	std::printf("[mt-sim] resultado: %s; controles detectados: %s\n", ok ? "0 diferencias" : "HAY DIFERENCIAS",
	            controles ? "si" : "NO");
	return ok && controles ? 0 : 1;
}
