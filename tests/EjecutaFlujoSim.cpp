// (kyty-base-multihilo, paso 3c-a, docs/DISENO-MULTIHILO.md §31) Modelo del flujo de Kyty.Record con paquetes de draw y
// paquetes ExecuteCommands intercalados, sobre el MISMO mt/ejecutaFlujo.h que usa GrabacionKyty::EjecutaEnFlujo.
//
// Hilos: T (graba segmentos en Slots de un Lane: reutiliza un Slot solo con tick Libre o tick <= completado), render (M:
// mezcla draws en serie y listas de segmentos; el primario es solo estado de CPU y cada llamada va como paquete/llamada
// cruda a la cola del grabador; cola llena -> vacia y graba en linea, como ReplayInline), Kyty.Record (reproduce la
// cola en el primario del frame y lo entrega al enviar) y GPU (expande cada ExecuteCommands con el contenido del Slot EN
// ESE MOMENTO, valida Vulkan: nada de Begin con pase abierto, Execute dentro de un pase, End/Draw sin pase; compara con la
// REFERENCIA y publica el tick completado).
// Referencia (la serie): por segmento, la union de GrabacionKyty::Ejecuta grabada en linea (barreras previas, End,
// contenido del secundario en linea, Resume si su ultimo pase limpia); descarte (ReabreConLimpieza o al azar) -> sus
// draws en serie.
// Controles (deben detectarse): orden (handles del paquete al reves), pase (sin EndRendering), valla (Slot Libre antes de
// que la GPU termine), barrera (sin las barreras previas), reanuda (sin ResumeRendering).
//   g++ -std=c++20 -O2 -pthread -I src tests/EjecutaFlujoSim.cpp -o /tmp/efsim && /tmp/efsim 1000000 3 [control]
//   TSan: -O1 -g -fsanitize=thread
#include "graphics/guest_gpu/mt/ejecutaFlujo.h"

#include <algorithm>
#include <atomic>
#include <span>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {
using U64 = uint64_t;
enum Tipo : U64 { TBegin = 1, TEnd, TDraw, TBarrera, TExec, TSubmit };
U64 Op(Tipo t, U64 a = 0, U64 b = 0) { return (U64(t) << 56) | ((a & 0xffffffffull) << 8) | (b & 0xff); }
struct Pase {
	uint32_t id = 0;
	bool     limpia = false;
	bool operator==(const Pase&) const = default;
};
U64 OpBegin(Pase p) { return Op(TBegin, p.id, p.limpia); }

std::string g_control;
constexpr U64 Libre = 0, Ocupada = UINT64_MAX;
constexpr int K = 128;

struct Slot {
	std::atomic<U64> tick {Libre};
	std::vector<U64> contenido; // (lo escribe T; lo lee la GPU al ejecutar)
};
Slot g_slots[K];
std::atomic<U64> g_completado {0};
std::atomic<bool> g_fin {false};

struct Seg {
	U64              id = 0;
	int              slot = -1; // -1: vacio
	bool             previas = false;
	bool             descarte_azar = false;
	std::vector<std::pair<Pase, uint32_t>> draws; // (pase, draw)
	Pase             primero {}, ultimo {};
};
// El contenido de un segmento (determinista): pases de 1..3 con 1..4 draws.
Seg Contenido(U64 semilla, U64 id) {
	std::mt19937_64 r(semilla * 0x9e3779b97f4a7c15ull ^ id);
	Seg s;
	s.id = id;
	s.previas = r() % 10 < 3;
	s.descarte_azar = r() % 100 < 3;
	if (r() % 20 == 0) return s; // vacio
	const int np = 1 + int(r() % 3);
	for (int i = 0; i < np; ++i) {
		Pase p {uint32_t(r() % 6), r() % 10 < 3};
		const int nd = 1 + int(r() % 4);
		for (int j = 0; j < nd; ++j) s.draws.push_back({p, uint32_t(id * 16 + i * 4 + j)});
	}
	s.primero = s.draws.front().first;
	s.ultimo  = s.draws.back().first;
	return s;
}
std::vector<U64> Secundario(const Seg& s) {
	std::vector<U64> v;
	bool abierto = false;
	Pase act {};
	for (const auto& [p, d]: s.draws) {
		if (!abierto || !(act == p)) {
			if (abierto) v.push_back(Op(TEnd));
			v.push_back(OpBegin(p));
			abierto = true, act = p;
		}
		v.push_back(Op(TDraw, d));
	}
	if (abierto) v.push_back(Op(TEnd));
	return v;
}

// ------------------------------------------------------------------- cola T -> render
std::mutex              g_tm;
std::condition_variable g_tcv;
std::deque<Seg>         g_tq;

// ------------------------------------------------------------------- cola del grabador (Kyty.Record)
struct Paquete {
	U64              op = 0;
	std::vector<U64> handles;           // (TExec)
	std::vector<U64> esperado;          // (TSubmit: la referencia del frame)
	U64              tick = 0;          // (TSubmit)
};
std::mutex              g_rm;
std::condition_variable g_rcv;
std::deque<Paquete>     g_rq;
bool                    g_rec_ocupado = false;
std::vector<U64>        g_frame; // el primario del frame (lo graba Kyty.Record; en linea, el render tras vaciar)
constexpr size_t        Cap = 64;

struct Frame {
	std::vector<U64> prim, esperado;
	U64              tick = 0;
};
std::mutex              g_gm;
std::condition_variable g_gcv;
std::deque<Frame>       g_gq;

void Aplica(Paquete& p) { // (Kyty.Record o en linea)
	if ((p.op >> 56) == TExec) {
		g_frame.push_back(Op(TExec, p.handles.size()));
		for (U64 h: p.handles) g_frame.push_back(h);
	} else if ((p.op >> 56) == TSubmit) {
		Frame f {std::move(g_frame), std::move(p.esperado), p.tick};
		g_frame.clear();
		std::lock_guard l(g_gm);
		g_gq.push_back(std::move(f));
		g_gcv.notify_one();
	} else
		g_frame.push_back(p.op);
}
U64 g_inline = 0;
void Encola(Paquete p) { // render
	std::unique_lock l(g_rm);
	if (g_rq.size() >= Cap) { // ReplayInline: vacia y graba en linea
		g_rcv.wait(l, [] { return g_rq.empty() && !g_rec_ocupado; });
		++g_inline;
		Aplica(p);
		return;
	}
	g_rq.push_back(std::move(p));
	g_rcv.notify_all();
}

// ------------------------------------------------------------------- el render: primario (estado de CPU) y P
struct Primario {
	bool abierto = false;
	Pase act {};
	void Begin(Pase p, std::vector<U64>* ref) {
		if (ref) ref->push_back(OpBegin(p));
		else Encola({OpBegin(p)});
		abierto = true, act = p;
	}
	void End(std::vector<U64>* ref) {
		if (!abierto) return;
		if (ref) ref->push_back(Op(TEnd));
		else Encola({Op(TEnd)});
		abierto = false;
	}
	void Resume(Pase p, std::vector<U64>* ref) {
		Begin(Pase {p.id, false}, ref);
		act = p; // (m_render_state = state, con sus limpiezas)
	}
	void Barrera(U64 id, std::vector<U64>* ref) { // (Transit: EndRendering + barrera)
		End(ref);
		if (ref) ref->push_back(Op(TBarrera, id));
		else Encola({Op(TBarrera, id)});
	}
	void DrawSerie(Pase p, uint32_t d, std::vector<U64>* ref) {
		if (!abierto || !(act == p)) {
			End(ref);
			Begin(p, ref);
		}
		if (ref) ref->push_back(Op(TDraw, d));
		else Encola({Op(TDraw, d)}); // paquete de draw (record_draw)
	}
};
bool Descarta(const Primario& pr, const Seg& s) {
	return (pr.abierto && pr.act.id == s.primero.id && s.primero.limpia) || s.descarte_azar; // ReabreConLimpieza
}

struct P {
	Primario&               pr;
	std::vector<Seg*>&      segs;
	bool Vacio(size_t i) const { return segs[i]->draws.empty(); }
	void LibreVacio(size_t) const {}
	bool Descarta(size_t i) const { return ::Descarta(pr, *segs[i]); }
	void Suelta(size_t i) const { g_slots[segs[i]->slot].tick.store(Libre, std::memory_order_release); }
	bool HayPrevias(size_t i) const { return segs[i]->previas && g_control != "barrera"; }
	void Previas(size_t i) const { pr.Barrera(segs[i]->id, nullptr); }
	bool Abierto() const { return pr.abierto && g_control != "pase"; }
	void Cierra() const { pr.End(nullptr); }
	void Efectos(size_t) const {}
	U64  Handle(size_t i) const { return U64(segs[i]->slot); }
	void Emite(std::span<const U64> h) const {
		Paquete p {Op(TExec)};
		p.handles.assign(h.begin(), h.end());
		if (g_control == "orden") std::reverse(p.handles.begin(), p.handles.end());
		Encola(std::move(p));
	}
	void Marca(size_t i, U64 tick) const {
		g_slots[segs[i]->slot].tick.store(g_control == "valla" ? Libre : tick, std::memory_order_release);
	}
	void Invalida() const {}
	bool Reanuda(size_t i) const { return segs[i]->ultimo.limpia && g_control != "reanuda"; }
	void Resume(size_t i) const { pr.Resume(segs[i]->ultimo, nullptr); }
	// (en el control "pase" Cierra no se llama, pero el estado de CPU si se cierra como lo haria el secundario)
};

struct Res {
	U64 frames = 0, difs = 0, invalidos = 0, segs = 0, ejecutados = 0, descartes = 0, paquetes_multi = 0, valla_mal = 0;
};
Res g_res;

void Gpu() {
	for (;;) {
		Frame f;
		{
			std::unique_lock l(g_gm);
			g_gcv.wait(l, [] { return !g_gq.empty() || g_fin.load(); });
			if (g_gq.empty()) return;
			f = std::move(g_gq.front());
			g_gq.pop_front();
		}
		std::vector<U64> ex;
		for (size_t i = 0; i < f.prim.size(); ++i) {
			const U64 o = f.prim[i];
			if ((o >> 56) == TExec) {
				const U64 n = (o >> 8) & 0xffffffff;
				if (n > 1) ++g_res.paquetes_multi;
				for (U64 j = 0; j < n; ++j) {
					const auto& sl = g_slots[f.prim[++i]];
					// (la valla del Slot tiene que ser la de esta entrega hasta que la GPU la complete)
					if (sl.tick.load(std::memory_order_acquire) != f.tick) ++g_res.valla_mal;
					const auto& c = sl.contenido;
					ex.push_back(Op(TExec));
					ex.insert(ex.end(), c.begin(), c.end());
				}
			} else
				ex.push_back(o);
		}
		// Validez Vulkan
		bool abierto = false, inval = false;
		std::vector<U64> sin;
		for (U64 o: ex) {
			const U64 t = o >> 56;
			if (t == TExec) { // (secundario sin RENDER_PASS_CONTINUE: fuera de un pase)
				if (abierto) inval = true;
				continue;
			}
			if (t == TBegin) inval |= abierto, abierto = true;
			else if (t == TEnd) inval |= !abierto, abierto = false;
			else if (t == TDraw) inval |= !abierto;
			else if (t == TBarrera) inval |= abierto;
			sin.push_back(o);
		}
		g_res.invalidos += inval;
		g_res.difs += sin != f.esperado;
		++g_res.frames;
		g_completado.store(f.tick, std::memory_order_release);
	}
}
void Grabador() {
	for (;;) {
		Paquete p;
		{
			std::unique_lock l(g_rm);
			g_rcv.wait(l, [] { return !g_rq.empty() || g_fin.load(); });
			if (g_rq.empty()) return;
			p = std::move(g_rq.front());
			g_rq.pop_front();
			g_rec_ocupado = true;
		}
		Aplica(p);
		{
			std::lock_guard l(g_rm);
			g_rec_ocupado = false;
		}
		g_rcv.notify_all();
	}
}
void HiloT(U64 semilla, U64 total) {
	int cur = 0; // (empieza siempre por el Slot 0: un Slot soltado antes de tiempo se reutiliza enseguida)
	for (U64 id = 0; id < total; ++id) {
		Seg s = Contenido(semilla, id);
		if (!s.draws.empty()) {
			for (;;) { // un Slot libre o completado
				const U64 c = g_completado.load(std::memory_order_acquire);
				bool ok = false;
				for (int k = 0; k < K && !ok; ++k) {
					auto& sl = g_slots[(cur + k) % K];
					const U64 t = sl.tick.load(std::memory_order_acquire);
					if (t == Libre || (t != Ocupada && t <= c)) {
						s.slot = (cur + k) % K;
						ok     = true;
					}
				}
				if (ok) break;
				std::this_thread::yield();
			}
			auto& sl = g_slots[s.slot];
			sl.tick.store(Ocupada, std::memory_order_relaxed);
			sl.contenido = Secundario(s);
		}
		std::unique_lock l(g_tm);
		g_tcv.wait(l, [] { return g_tq.size() < 8; });
		g_tq.push_back(std::move(s));
		g_tcv.notify_all();
	}
}

Res Corre(U64 semilla, U64 total) {
	g_res = {};
	g_inline = 0;
	g_fin = false;
	g_completado = 0;
	for (auto& s: g_slots) s.tick = Libre, s.contenido.clear();
	g_frame.clear();
	std::thread gpu(Gpu), rec(Grabador), t(HiloT, semilla, total);
	std::mt19937_64 r(semilla);
	Primario pt, pr; // prueba / referencia
	std::vector<U64> ref;
	U64 tick = 1, usados = 0, hechos = 0, draw_serie = 1u << 30;
	std::vector<Seg> lista;
	std::vector<Seg*> ptrs;
	std::vector<U64> pend;
	std::vector<size_t> idx;
	const auto envia = [&] { // (el envio cierra el pase abierto, como CommandBuffer::End)
		pt.End(nullptr);
		pr.End(&ref);
		Paquete p {Op(TSubmit)};
		p.esperado = std::move(ref);
		ref.clear();
		p.tick = tick++;
		Encola(std::move(p));
		usados = 0;
	};
	while (hechos < total) {
		// draws en serie (paquetes de draw)
		for (int n = int(r() % 4); n > 0; --n) {
			const Pase p {uint32_t(r() % 6), r() % 10 < 3};
			const uint32_t d = uint32_t(draw_serie++);
			pt.DrawSerie(p, d, nullptr);
			pr.DrawSerie(p, d, &ref);
		}
		// una lista de 1..6 segmentos
		lista.clear();
		const U64 n = std::min<U64>(1 + r() % 6, total - hechos);
		{
			std::unique_lock l(g_tm);
			for (U64 i = 0; i < n; ++i) {
				g_tcv.wait(l, [] { return !g_tq.empty(); });
				lista.push_back(std::move(g_tq.front()));
				g_tq.pop_front();
			}
			g_tcv.notify_all();
		}
		hechos += n;
		g_res.segs += n;
		// Referencia: la union de un segmento cada vez, en linea.
		for (auto& s: lista) {
			if (s.draws.empty()) continue;
			if (Descarta(pr, s)) {
				for (const auto& [p, d]: s.draws) pr.DrawSerie(p, d, &ref);
				continue;
			}
			if (s.previas) pr.Barrera(s.id, &ref);
			pr.End(&ref);
			const auto c = Secundario(s);
			ref.insert(ref.end(), c.begin(), c.end());
			if (s.ultimo.limpia) pr.Resume(s.ultimo, &ref);
		}
		// Prueba: EjecutaFlujo por el flujo del grabador; tras un descarte, sus draws en serie y el resto otra vez.
		ptrs.clear();
		for (auto& s: lista) ptrs.push_back(&s);
		size_t base = 0;
		while (base < ptrs.size()) {
			std::vector<Seg*> resto(ptrs.begin() + base, ptrs.end());
			P p {pt, resto};
			const bool control_pase = g_control == "pase";
			const size_t k = Libs::Graphics::Mt::EjecutaFlujo::Ejecuta(p, resto.size(), tick, pend, idx);
			(void)control_pase;
			for (size_t i = 0; i < k; ++i) g_res.ejecutados += !resto[i]->draws.empty();
			base += k;
			if (base < ptrs.size()) {
				++g_res.descartes;
				for (const auto& [pp, d]: ptrs[base]->draws) pt.DrawSerie(pp, d, nullptr);
				++base;
			}
		}
		for (auto& s: lista) usados += s.slot >= 0;
		if (usados >= 24 || r() % 8 == 0) envia();
	}
	envia();
	t.join();
	{
		std::unique_lock l(g_rm);
		g_rcv.wait(l, [] { return g_rq.empty() && !g_rec_ocupado; });
	}
	for (;;) {
		{
			std::lock_guard l(g_gm);
			if (g_gq.empty() && g_completado.load() == tick - 1) break;
		}
		std::this_thread::yield();
	}
	g_fin = true;
	g_rcv.notify_all();
	g_gcv.notify_all();
	rec.join();
	gpu.join();
	return g_res;
}
} // namespace

int main(int argc, char** argv) {
	const U64 total   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000;
	const int semillas = argc > 2 ? std::atoi(argv[2]) : 3;
	g_control = argc > 3 ? argv[3] : "";
	U64 difs = 0, inval = 0;
	for (int s = 1; s <= semillas; ++s) {
		const Res r = Corre(U64(s) * 7919, total);
		std::printf("semilla %d: segmentos %llu, ejecutados %llu, descartes %llu, frames %llu, paquetes con >1 secundario "
		            "%llu, en linea (cola llena) %llu | DIFERENCIAS %llu, INVALIDOS %llu, VALLA %llu\n",
		            s, (unsigned long long)r.segs, (unsigned long long)r.ejecutados, (unsigned long long)r.descartes,
		            (unsigned long long)r.frames, (unsigned long long)r.paquetes_multi, (unsigned long long)g_inline,
		            (unsigned long long)r.difs, (unsigned long long)r.invalidos, (unsigned long long)r.valla_mal);
		difs += r.difs, inval += r.invalidos + r.valla_mal;
	}
	const bool mal = difs + inval != 0;
	if (g_control.empty()) {
		std::printf(mal ? "FALLO\n" : "OK\n");
		return mal;
	}
	std::printf("control %s: %s\n", g_control.c_str(), mal ? "DETECTADO" : "NO detectado");
	return mal ? 0 : 1;
}
