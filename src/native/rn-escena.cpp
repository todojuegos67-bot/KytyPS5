// (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3) La parte del hilo del juego: el pase GBuffer capturado draw a draw (claves de
// estado con los registros en bruto de su DCB, user data, indices, argumentos), su grabacion (el grabador del renderer,
// graphics/host_gpu/renderer/rnEscena.inc) y su registro como tramo para el hilo de render. Ver native/rn/rn-escena.h.
#include "native/rn/rn-escena.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace RnEscena {

namespace P = Libs::Graphics::Pm4;
using RenderNativo::Shadow;

namespace {
std::atomic<int> g_modo {-1};
uint32_t         g_verif_n = 16;

[[gnu::noinline]] int LeerModo() {
	const char* v = std::getenv("KYTY_ESCENA_NATIVA");
	int         m = (v != nullptr && v[0] >= '2' && v[0] <= '3') ? v[0] - '0' : 0;
	if (const char* n = std::getenv("KYTY_ESCENA_VERIFICAR_N"); n != nullptr && *n != '\0')
		g_verif_n = static_cast<uint32_t>(std::clamp(std::strtol(n, nullptr, 10), 1L, 100000L));
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, m, std::memory_order_relaxed)) {
		if (m != 0) {
			std::printf("[escena-nativa] KYTY_ESCENA_NATIVA=%d: el GBuffer (0xa05430) grabado en Vulkan en el hilo del juego con "
			            "recetas del hilo de render; el hilo de render ejecuta la lista y salta sus draws%s\n",
			            m, m == 3 ? "; VERIFICAR 1 de cada KYTY_ESCENA_VERIFICAR_N pases (estado por draw contra el emulador)" : "");
			if (m == 3) std::printf("[escena-nativa] VERIFICAR 1 de cada %u pases\n", g_verif_n);
			std::fflush(stdout);
		}
		return m;
	}
	return esperado;
}

// Lo de cada captura abierta (indice de render-nativo; la toca solo el hilo que graba esa DCB).
struct Est {
	Pase*              p      = nullptr;
	std::vector<Pase*> hechos;          // (12-08b) tramos ya cortados del ambito: se graban y registran al cerrarlo
	uint32_t           cx_ver = ~0u, sh_ver = ~0u, uc_ver = ~0u;
	uint64_t           h_cx = 0, h_sh = 0, h_uc = 0;
	uint64_t           draws    = 0;     // draws del ambito (todos los tramos, tambien los de detras de un corte terminal)
	bool               desborde = false; // (del tramo en curso)
	bool               verificar = false, abierto = false;
	uint64_t           ambito = 0;
};
Est g_est[RenderNativo::MaxCaps];

std::mutex          g_reserva_mx;
std::vector<Pase*>  g_reserva;
std::atomic<uint64_t> g_seq {0};
std::atomic<uint32_t> g_verif_cont {0};
std::atomic<uint64_t> g_ambito_seq {0};

Pase* Nuevo() {
	Pase* p = nullptr;
	{
		std::lock_guard lk(g_reserva_mx);
		if (!g_reserva.empty()) {
			p = g_reserva.back();
			g_reserva.pop_back();
		}
	}
	if (p == nullptr) p = new Pase;
	p->inicio = p->fin = nullptr;
	p->seq       = g_seq.fetch_add(1, std::memory_order_relaxed) + 1;
	p->verificar = false;
	p->aprender  = true;
	p->hueco     = -1;
	p->idx_base  = 0;
	p->hueco_aprender = false;
	p->ambito         = 0;
	p->draws.clear();
	p->datos = nullptr;
	p->t0    = RnEnvio::AhoraNs();
	return p;
}

// Hash de los registros PUESTOS en el ambito (solo los bits de `set`; en orden de registro).
template <size_t N>
[[nodiscard]] uint64_t HashPuestos(const uint32_t* v, const uint64_t (&set)[N], uint32_t num, bool sin_user_data) {
	uint64_t h = 0x51ed27e1ull;
	for (uint32_t w = 0; w < N; ++w) {
		uint64_t bits = set[w];
		while (bits != 0) {
			const uint32_t b = static_cast<uint32_t>(__builtin_ctzll(bits));
			bits &= bits - 1;
			const uint32_t r = w * 64u + b;
			if (r >= num) break;
			if (sin_user_data && Shadow::ShUserData(r)) continue;
			h = Mezcla(h, (uint64_t {r} << 32u) | v[r]);
		}
	}
	return h;
}
} // namespace

int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? LeerModo() : m;
}
uint32_t VerificarN() {
	(void)Modo();
	return g_verif_n;
}
bool Activo() {
	if (Modo() < 2 || RnEnvio::Modo() == 0 || !RnEnvio::g_listo.load(std::memory_order_acquire) || !RnEnvio::Hibrido()) return false;
	// (etapa 1) Sin el grabador del renderer (rnEscena.inc, etapa 2) no se captura nada: inerte.
	return g_grabar != nullptr;
}

void Liberar(Pase* p) {
	if (p == nullptr) return;
	if (p->datos != nullptr && g_liberar_datos != nullptr) g_liberar_datos(p->datos);
	p->datos = nullptr;
	p->draws.clear();
	std::lock_guard lk(g_reserva_mx);
	if (g_reserva.size() < 64) {
		g_reserva.push_back(p);
		return;
	}
	delete p;
}

namespace {
// Suelta el tramo en curso y los ya cortados del ambito.
void Soltar(Est& e) {
	if (e.p != nullptr) Liberar(e.p);
	e.p = nullptr;
	for (Pase* q: e.hechos) Liberar(q);
	e.hechos.clear();
}
// Cierra el tramo en curso en `fin`: a la lista del ambito si tiene draws (se graba al cerrarse el ambito).
void CerrarTramo(Est& e, const uint32_t* fin) {
	Pase* p = e.p;
	e.p     = nullptr;
	if (p == nullptr) return;
	p->fin = fin;
	if (e.desborde) { // (draws sin capturar: nunca sustituible)
		e.desborde = false;
		Suma(CJBloqueo);
		Liberar(p);
		return;
	}
	if (p->draws.empty() || p->fin <= p->inicio) { // (sin draws entre dos cortes: nada que sustituir)
		Liberar(p);
		return;
	}
	e.hechos.push_back(p);
}
} // namespace

void OnOpen(uint32_t cap, const uint32_t* inicio) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est& e = g_est[cap];
	Soltar(e);
	e.cx_ver = e.sh_ver = e.uc_ver = ~0u;
	e.h_cx = e.h_sh = e.h_uc = 0;
	e.draws     = 0;
	e.desborde  = false;
	e.abierto   = true;
	e.verificar = Modo() == 3 && (g_verif_cont.fetch_add(1, std::memory_order_relaxed) % VerificarN()) == 0;
	e.ambito       = g_ambito_seq.fetch_add(1, std::memory_order_relaxed) + 1;
	e.p            = Nuevo();
	e.p->inicio    = inicio;
	e.p->verificar = e.verificar; // (=3: todos los tramos del ambito)
	e.p->ambito    = e.ambito;
}

void OnCorte(uint32_t cap, const uint32_t* fin, const uint32_t* sigue, Motivo m, bool terminal) {
	if (cap >= RenderNativo::MaxCaps) return;
	if (m < MN) g_mot[m].fetch_add(1, std::memory_order_relaxed);
	Est& e = g_est[cap];
	if (!e.abierto || e.p == nullptr) return; // (ya terminado por un corte terminal)
	CerrarTramo(e, fin);
	if (terminal) {
		Suma(CCortesFin);
		return;
	}
	Suma(CCortes);
	e.p            = Nuevo();
	e.p->inicio    = sigue;
	e.p->verificar = e.verificar;
	e.p->ambito    = e.ambito;
}

void OnDraw(uint32_t cap, const Shadow& s, const uint32_t* packet, uint32_t len) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est& e = g_est[cap];
	++e.draws;
	if (e.p == nullptr || e.desborde) return;
	if (e.p->draws.empty()) // (el tramo empieza en un paquete: el hilo de render salta el relleno de una palabra sin mirarlo)
		while (e.p->inicio < packet && *e.p->inicio == 0x80000000u) ++e.p->inicio;
	if (e.p->draws.size() >= 16384) {
		e.desborde = true;
		return;
	}
	// Clave de ESTADO: los registros puestos en el ambito (lo heredado lo valida el hilo de render con el estado previo),
	// rehecha por espacio solo si algo cambio.
	if (s.cx_ver != e.cx_ver) e.cx_ver = s.cx_ver, e.h_cx = Mezcla(HashPuestos(s.cx, s.cx_set, P::CX_NUM, false), s.cx_firma);
	if (s.sh_ver != e.sh_ver) e.sh_ver = s.sh_ver, e.h_sh = HashPuestos(s.sh, s.sh_set, P::SH_NUM, true);
	if (s.uc_ver != e.uc_ver) {
		e.uc_ver   = s.uc_ver;
		uint64_t h = 0x7a3c11ull;
		for (uint32_t i = 0; i < Shadow::UcN; ++i) {
			if ((s.uc_set >> i & 1u) == 0) continue;
			const uint32_t r = Shadow::UcBase + i;
			if (r == 0x24Au) continue; // (GE_INDX_OFFSET: un dato del draw, no del estado)
			h = Mezcla(h, (uint64_t {r} << 32u) | s.uc[i]);
		}
		e.h_uc = Mezcla(h, static_cast<uint64_t>(static_cast<int64_t>(s.itype)));
	}
	DrawJ d;
	d.paquete = packet;
	d.len     = len;
	d.op      = (packet[0] >> 8u) & 0xffu;
	for (uint32_t i = 0; i < 5 && i < len; ++i) d.pk[i] = packet[i];
	uint64_t k = Mezcla(Mezcla(Mezcla(e.h_cx, e.h_sh), e.h_uc), d.op);
	if (d.op == P::IT_DRAW_INDEX_INDIRECT && len >= 4) k = Mezcla(k, d.pk[3] & 0xffffu); // (START_INST_LOC: el SGPR de instancia)
	d.clave = k | 1u;
	for (uint32_t i = 0; i < 32; ++i) {
		if (s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + i)) d.ud_gs[i] = s.sh[P::SPI_SHADER_USER_DATA_GS_0 + i], d.ud_gs_set |= 1u << i;
		if (s.HasSh(P::SPI_SHADER_USER_DATA_PS_0 + i)) d.ud_ps[i] = s.sh[P::SPI_SHADER_USER_DATA_PS_0 + i], d.ud_ps_set |= 1u << i;
	}
	d.idx       = s.idx;
	d.idx_set   = s.idx_set;
	d.args      = s.args;
	d.args_set  = s.args_set;
	d.itype     = s.itype;
	d.ninst     = s.ninst;
	d.ninst_set = s.ninst_set;
	d.isize     = s.isize;
	d.isize_set = s.isize_set;
	if ((s.uc_set >> (0x24Au - Shadow::UcBase) & 1u) != 0) d.geoff = s.uc[0x24Au - Shadow::UcBase], d.geoff_set = true;
	const auto idx = static_cast<int32_t>(e.p->draws.size());
	e.p->draws.push_back(d);
	Anotar(packet, len, d.clave, e.p->seq, idx);
}

void OnAbort(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est& e = g_est[cap];
	Soltar(e);
	e.abierto = false;
}

namespace {
// (12-08e10) La grabacion de los tramos de un ambito (antes en OnClose, en el hilo del juego).
void Procesar(std::vector<Pase*>& hechos) {
	void*    ex     = g_ex.load(std::memory_order_acquire);
	uint32_t piezas = 0;
	for (Pase* p: hechos) {
		while (p != nullptr) {
			// (12-08c) El grabador para en un HUECO (un draw que la lista no puede llevar): lo grabado hasta ahi es un tramo,
			// el draw lo traduce el emulador en su sitio y lo de detras es otro tramo (mismas notas: misma seq, idx_base).
			p->hueco          = -1;
			p->hueco_aprender = false;
			if (ex == nullptr || g_grabar == nullptr) {
				Suma(CJSinGrabador); // (se registra igual: el hilo de render aprende y fija el grabador)
			} else {
				(void)g_grabar(ex, *p); // (false: datos == nullptr o sin lista; el tramo se traduce y aprende)
			}
			Pase* resto = nullptr;
			if (p->hueco >= 0 && static_cast<size_t>(p->hueco) < p->draws.size()) {
				Suma(CHuecos);
				const auto     di = static_cast<size_t>(p->hueco);
				const DrawJ&   d  = p->draws[di];
				const uint32_t* tras = d.paquete + d.len;
				// (12-08e9) tope 384 (antes 96): log 20261209-023615, HUECOS ~100 por ambito = el tope; lo de detras del
				// trozo 96 no se grababa (tramos 0,4 por ambito)
				if (piezas == 383) Suma(CJTopeTrozos);
				if (++piezas < 384 && di + 1 < p->draws.size() && tras < p->fin) {
					resto            = Nuevo();
					resto->seq       = p->seq;
					resto->idx_base  = p->idx_base + static_cast<int32_t>(di) + 1;
					resto->inicio    = tras;
					resto->fin       = p->fin;
					resto->verificar = p->verificar;
					resto->ambito    = p->ambito;
					resto->draws.assign(p->draws.begin() + static_cast<std::ptrdiff_t>(di) + 1, p->draws.end());
					// (12-08d) el hilo de render salta el relleno de una palabra sin mirarlo (graphicsRun: 0x80000000 antes del
					// punto de los tramos): el trozo empieza en el primer paquete de verdad, como OnDraw hace con el primero.
					while (resto->inicio < resto->draws.front().paquete && *resto->inicio == 0x80000000u) ++resto->inicio;
				}
				// (12-08d) Un hueco por lo que falta (sin estructura / receta / traza): el draw va en su propio trozo de 1 draw
				// SIN lista, que el hilo de render traduce APRENDIENDO (RnEscenaInicio sin datos -> aprender): la receta
				// aparece y el fotograma siguiente el draw ya va en la lista. Antes (12-08c) el pase entero volvia al emulador en
				// su primer draw sin receta (log 20261208-110402: "sin estructura" 1 + "sin receta" 4 por ambito = cada tramo,
				// SUSTITUIDOS 0) y los demas draws del tramo nunca se intentaban.
				if (p->hueco_aprender && piezas < 384) {
					Pase* ap      = Nuevo();
					ap->seq       = p->seq;
					ap->idx_base  = p->idx_base + static_cast<int32_t>(di);
					ap->inicio    = d.paquete;
					ap->fin       = tras;
					ap->verificar = false;
					ap->aprender  = true;
					ap->ambito    = p->ambito;
					ap->draws.push_back(d);
					if (Registrar(ap)) {
						Suma(CTrozosAprender);
					} else {
						Liberar(ap);
					}
				}
				p->fin = d.paquete;
				p->draws.resize(di);
				// (un trozo de menos de 4 draws: no compensa el corte de la pasada de render; lo traduce el emulador)
				if (p->datos == nullptr || p->draws.size() < 4 || p->fin <= p->inicio) {
					if (p->datos != nullptr) Suma(CHuecosCortos);
					Liberar(p);
					p = resto;
					continue;
				}
			}
			Suma(CPases);
			if (!Registrar(p)) {
				Suma(CJTramo);
				Liberar(p);
			}
			p = resto;
		}
	}
}

std::mutex                       g_cola_mx;
std::condition_variable          g_cola_cv;
std::deque<std::vector<Pase*>>   g_cola;
std::once_flag                   g_trab_once;
void Trabajador() {
	// (12-08e11) Por debajo de los JobWorkers del juego (prioridad normal): con 12 hilos el trabajador de la escena no les
	// quita CPU; si se retrasa, sus tramos los traduce el emulador (la cola tira lo de hace 8 ambitos: "tirados").
#ifdef _WIN32
	(void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
	for (;;) {
		std::vector<Pase*> lote;
		{
			std::unique_lock lk(g_cola_mx);
			g_cola_cv.wait(lk, [] { return !g_cola.empty(); });
			lote = std::move(g_cola.front());
			g_cola.pop_front();
		}
		// (12-09b) PRESUPUESTO por fotograma (KYTY_ESCENA_TRAB_US, 1000 us por defecto). Log 20261209-042715: 10,4 ms/f de
		// CPU grabando para un 11,5 % sustituido; con 12 hilos eso se lo quita al juego (25 FPS). Pasado el presupuesto, el
		// lote no se graba: sus tramos no se registran y el hilo de render los traduce como siempre (como el freno).
		static const uint64_t presupuesto = [] {
			const char* v = std::getenv("KYTY_ESCENA_TRAB_US");
			const long  n = v != nullptr ? std::strtol(v, nullptr, 10) : 1000;
			return static_cast<uint64_t>(n > 0 ? n : 1000) * 1000u;
		}();
		static uint64_t fot_gasto = ~0ull, gasto = 0;
		const uint64_t  fot_ahora = g_fot.load(std::memory_order_relaxed);
		if (fot_ahora != fot_gasto) fot_gasto = fot_ahora, gasto = 0;
		if (gasto >= presupuesto) {
			Suma(CTrabPresupuesto);
			for (Pase* q: lote) Liberar(q);
			continue;
		}
		const uint64_t t0 = RnEnvio::AhoraNs();
		Procesar(lote);
		gasto += RnEnvio::AhoraNs() - t0;
		Suma(CTrabLotes);
		Suma(CNsTrabajador, RnEnvio::AhoraNs() - t0);
	}
}
void Encolar(std::vector<Pase*>&& hechos) {
	std::call_once(g_trab_once, [] { std::thread(Trabajador).detach(); });
	std::vector<Pase*> tirar;
	{
		std::lock_guard lk(g_cola_mx);
		if (g_cola.size() >= 8) { // (el trabajador va 8 ambitos por detras: lo mas viejo ya no llegaria a tiempo)
			tirar = std::move(g_cola.front());
			g_cola.pop_front();
		}
		g_cola.push_back(std::move(hechos));
	}
	g_cola_cv.notify_one();
	if (!tirar.empty()) {
		Suma(CTrabTirados);
		for (Pase* q: tirar) Liberar(q);
	}
}
} // namespace

void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t raros) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est& e = g_est[cap];
	if (!e.abierto) return;
	e.abierto = false;
	Suma(CAmbitos);
	Suma(CDJuego, e.draws);
	e.draws = 0;
	if (raros != 0) { // (rotos / otro bloque: nada del ambito es sustituible, ni se aprende)
		Suma(CJBloqueo);
		Soltar(e);
		return;
	}
	// (12-08e4) FRENO: si la escena lleva 256 ambitos sin sustituir ningun tramo, el hilo del juego graba 1 de cada 8 (los
	// de =3 VERIFICAR siempre): lo demas lo traduce el emulador como siempre. Log 20261208-232218: 2,25 ms/f grabando listas
	// que ANTES descartaba. Al primer tramo sustituido (ANTES) vuelve a grabarlos todos.
	// (12-08e5) Por EXITO REAL: cada 256 ambitos, sustituidos / tramos registrados en esa ventana. Log 20261209-015105:
	// el freno de 12-08e4 (cero sustituciones) no actuaba con 2 sustituciones y el hilo del juego gastaba 1,56 ms/f para
	// un 2,4 %. Por debajo del 25 % se graba 1 de cada 8 ambitos (los de VERIFICAR siempre): sigue aprendiendo y midiendo.
	{
		static std::atomic<uint64_t> amb {0}, ant_sust {0}, ant_pases {0};
		const uint64_t               n = amb.fetch_add(1, std::memory_order_relaxed) + 1;
		if ((n & 255u) == 0) {
			const uint64_t s  = g_c[CSustituidos].load(std::memory_order_relaxed);
			const uint64_t pz = g_c[CPases].load(std::memory_order_relaxed);
			const uint64_t ds = s - ant_sust.exchange(s, std::memory_order_relaxed);
			const uint64_t dp = pz - ant_pases.exchange(pz, std::memory_order_relaxed);
			// (los tramos de la ventana se cuentan solo en los ambitos grabados: con el freno puesto son 1 de cada 8)
			const uint32_t pct = dp != 0 ? static_cast<uint32_t>(100u * ds / dp) : 0u;
			g_freno_pct.store(pct, std::memory_order_relaxed);
			// (12-08e6) El aprendizaje (texturas, recetas) sale de los ambitos que se graban: con el freno a 1/8 la tabla se
			// llenaba 8 veces mas despacio (log 20261209-021746: 0,3 tramos por ambito). Mientras se aprende (trozos de
			// aprender >= 1 por ambito) se graba todo, hasta 8 ventanas seguidas (~2000 ambitos); si los trozos vuelven a
			// subir (escena nueva: x1,5 sobre la ventana anterior) se recargan las 8 ventanas.
			static std::atomic<uint64_t> ant_trozos {0}, ant_tpa {0};
			const uint64_t t   = g_c[CTrozosAprender].load(std::memory_order_relaxed);
			const uint64_t dt  = t - ant_trozos.exchange(t, std::memory_order_relaxed);
			const uint64_t tpa = dt * 100u / 256u; // (trozos por ambito x100)
			const uint64_t prev = ant_tpa.exchange(tpa, std::memory_order_relaxed);
			if (prev != 0 && tpa * 2u > prev * 3u) g_freno_aprende.store(2, std::memory_order_relaxed);
			bool aprende = false;
			if (tpa >= 100u && g_freno_aprende.load(std::memory_order_relaxed) > 0) {
				g_freno_aprende.fetch_sub(1, std::memory_order_relaxed);
				aprende = true;
			}
			// (12-08e12) Log 20261209-035605: el trabajador gastaba 1,9 ms/f de CPU sustituyendo el 1,7 % y el juego perdia FPS.
			// Con exito < 25 % se graba 1 de cada 32 ambitos (tambien los de VERIFICAR: sin sustituir no hace falta verificar),
			// y el aprendizaje sin freno dura 2 ventanas (antes 8).
			g_freno_div.store(pct < 25u && !aprende ? 32u : 1u, std::memory_order_relaxed);
		}
		const uint32_t div = g_freno_div.load(std::memory_order_relaxed);
		if (div > 1 && (n % div) != 0) {
			Suma(CJFreno);
			Soltar(e);
			return;
		}
	}
	const uint64_t t0 = RnEnvio::AhoraNs();
	CerrarTramo(e, cmd_fin);
	if (e.hechos.empty()) {
		Suma(CJVacio);
		return;
	}
	// (12-08e10) La grabacion (traza, descriptores, lista de Vulkan, huecos, registro) va a un HILO TRABAJADOR de la escena:
	// antes corria aqui, dentro del job del juego que graba el GBuffer (0xa04ed0 -> 0xab6080), y lo alargaba: log
	// 20261209-031714, hilo del juego 4,35 ms/f y esperas "cull-0xa1f290" de 12-31 ms en [pico-causa] (los otros hilos
	// esperan a ese job). Si el trabajador llega tarde, el hilo de render ya paso el tramo: se traduce como siempre
	// (BarrerTramos lo recoge a los 2 fotogramas).
	Encolar(std::move(e.hechos));
	e.hechos.clear();
	Suma(CNsJuego, RnEnvio::AhoraNs() - t0);
}

void Informe(uint32_t recetas, uint32_t estructuras) {
	static uint64_t prox = 0;
	static uint64_t ant[CN] {};
	const uint64_t  ahora = RnEnvio::AhoraNs();
	if (prox == 0) prox = ahora + 5000000000ull;
	if (ahora < prox) return;
	prox = ahora + 5000000000ull;
	uint64_t d[CN];
	for (uint32_t i = 0; i < CN; ++i) {
		const uint64_t v = g_c[i].load(std::memory_order_relaxed);
		d[i]             = v - ant[i];
		ant[i]           = v;
	}
	static uint64_t ant_m[MN] {};
	uint64_t        dm[MN];
	for (uint32_t i = 0; i < MN; ++i) {
		const uint64_t v = g_mot[i].load(std::memory_order_relaxed);
		dm[i]            = v - ant_m[i];
		ant_m[i]         = v;
	}
	static uint64_t ant_i[3] {};
	uint64_t        di[3];
	for (uint32_t i = 0; i < 3; ++i) {
		const uint64_t v = g_ind[i].load(std::memory_order_relaxed);
		di[i]            = v - ant_i[i];
		ant_i[i]         = v;
	}
	const double fot  = d[CFot] != 0 ? static_cast<double>(d[CFot]) : 1.0;
	const double pase = d[CPases] != 0 ? static_cast<double>(d[CPases]) : 1.0;
	// (~1,73-1,95 us por draw traducido: techo 12-07; lo que el hilo de render deja de hacer por cada draw saltado)
	const double ahorro_ms = static_cast<double>(d[CDSaltados]) * 1.8e-3 / fot;
	std::printf("[escena-nativa] %.0f fot: tramos %llu, SUSTITUIDOS %llu (%.1f%%), aprender %llu, verificados %llu | recetas %u, "
	            "estructuras %u, nuevas %llu (+%llu estructuras, %llu ya estaban, %llu reemplazos, tabla llena %llu; no: sin nota "
	            "%llu, no valida %llu, sin traza %llu) | draws nativos %.1f/f, saltados %.1f/f | ms/f: hilo del juego %.3f, render "
	            "ANTES %.3f + enviar %.3f, traduccion ahorrada ~%.2f (neto ~%.2f)\n",
	            fot, static_cast<unsigned long long>(d[CPases]), static_cast<unsigned long long>(d[CSustituidos]),
	            100.0 * static_cast<double>(d[CSustituidos]) / pase, static_cast<unsigned long long>(d[CAprender]),
	            static_cast<unsigned long long>(d[CVerificados]), recetas, estructuras,
	            static_cast<unsigned long long>(d[CPRecetas]), static_cast<unsigned long long>(d[CPEstructuras]),
	            static_cast<unsigned long long>(d[CPYaEstaba]), static_cast<unsigned long long>(d[CPReemplazos]),
	            static_cast<unsigned long long>(d[CPLlena]), static_cast<unsigned long long>(d[CPSinNota]),
	            static_cast<unsigned long long>(d[CPNoValida]), static_cast<unsigned long long>(d[CPTraza]),
	            static_cast<double>(d[CDNativos]) / fot, static_cast<double>(d[CDSaltados]) / fot,
	            static_cast<double>(d[CNsJuego]) / fot / 1e6, static_cast<double>(d[CNsAntes]) / fot / 1e6,
	            static_cast<double>(d[CNsEnviar]) / fot / 1e6, ahorro_ms,
	            ahorro_ms - static_cast<double>(d[CNsAntes] + d[CNsEnviar]) / fot / 1e6);
	std::printf("[escena-nativa] TRAMOS: ambitos GBuffer %llu, tramos %llu (%.1f por ambito), cortes %llu, terminales %llu | draws "
	            "del GBuffer %.1f/f, nativos %.1f/f = %.1f%% | cortes por paquete: WAIT_REG_MEM %llu, WRITE_DATA %llu, EVENT/"
	            "RELEASE/ACQUIRE %llu, DMA %llu, dispatch %llu, NOP del HLE en la sombra %llu (sin corte), indirectos %llu "
	            "(terminal; forma %llu, direccion 0 %llu, lectura %llu), otros %llu (terminal)\n",
	            static_cast<unsigned long long>(d[CAmbitos]), static_cast<unsigned long long>(d[CPases]),
	            d[CAmbitos] != 0 ? static_cast<double>(d[CPases]) / static_cast<double>(d[CAmbitos]) : 0.0,
	            static_cast<unsigned long long>(d[CCortes]), static_cast<unsigned long long>(d[CCortesFin]),
	            static_cast<double>(d[CDJuego]) / fot, static_cast<double>(d[CDNativos]) / fot,
	            d[CDJuego] != 0 ? 100.0 * static_cast<double>(d[CDNativos]) / static_cast<double>(d[CDJuego]) : 0.0,
	            static_cast<unsigned long long>(dm[MEspera]), static_cast<unsigned long long>(dm[MEscritura]),
	            static_cast<unsigned long long>(dm[MEvento]), static_cast<unsigned long long>(dm[MDma]),
	            static_cast<unsigned long long>(dm[MDispatch]), static_cast<unsigned long long>(dm[MNopHle]),
	            static_cast<unsigned long long>(dm[MIndirecto]), static_cast<unsigned long long>(di[0]),
	            static_cast<unsigned long long>(di[1]), static_cast<unsigned long long>(di[2]), static_cast<unsigned long long>(dm[MOtro]));
	static uint64_t ant_nv[NvN] {};
	uint64_t        dn[NvN];
	for (uint32_t i = 0; i < NvN; ++i) {
		const uint64_t v = g_nv[i].load(std::memory_order_relaxed);
		dn[i]            = v - ant_nv[i];
		ant_nv[i]        = v;
	}
	std::printf("[escena-nativa] HUECOS %llu (de no valida %llu, trozos cortos %llu), tramos barridos sin llegar %llu | no valida "
	            "por: mesh/flip %llu, directo %llu, indices de CPU %llu, buferes de vertices %llu, forma %llu, clear %llu, "
	            "feedback %llu, gds/tabla/uniforme %llu, bufer escrito %llu, imagen %llu, imagen=RT %llu\n",
	            static_cast<unsigned long long>(d[CHuecos]), static_cast<unsigned long long>(d[CHuecosNoValida]),
	            static_cast<unsigned long long>(d[CHuecosCortos]), static_cast<unsigned long long>(d[CBarridos]),
	            static_cast<unsigned long long>(dn[NvMeshFlip]), static_cast<unsigned long long>(dn[NvDirecto]),
	            static_cast<unsigned long long>(dn[NvIndicesCpu]), static_cast<unsigned long long>(dn[NvVertices]),
	            static_cast<unsigned long long>(dn[NvForma]), static_cast<unsigned long long>(dn[NvClear]),
	            static_cast<unsigned long long>(dn[NvFeedback]), static_cast<unsigned long long>(dn[NvGdsTablaUniforme]),
	            static_cast<unsigned long long>(dn[NvBuferEscrito]), static_cast<unsigned long long>(dn[NvImagen]),
	            static_cast<unsigned long long>(dn[NvImagenRt]));
	std::printf("[escena-nativa] descartes hilo del juego: bloqueo %llu, sin grabador %llu, sin lista %llu, sin estructura %llu, "
	            "sin receta %llu, traza %llu, user data %llu, vertices %llu, indices %llu, buferes %llu, imagenes %llu, "
	            "descriptores %llu, draw %llu, tramo %llu, vacio %llu, anillo %llu | hilo de render (ANTES): estado previo %llu, "
	            "pipeline %llu, bufer %llu, imagen %llu, RT %llu, argumentos %llu, anillo %llu, enviar %llu\n",
	            static_cast<unsigned long long>(d[CJBloqueo]), static_cast<unsigned long long>(d[CJSinGrabador]),
	            static_cast<unsigned long long>(d[CJSinLista]), static_cast<unsigned long long>(d[CJSinEstructura]),
	            static_cast<unsigned long long>(d[CJSinReceta]), static_cast<unsigned long long>(d[CJTraza]),
	            static_cast<unsigned long long>(d[CJUserData]), static_cast<unsigned long long>(d[CJVertices]),
	            static_cast<unsigned long long>(d[CJIndices]), static_cast<unsigned long long>(d[CJBuferes]),
	            static_cast<unsigned long long>(d[CJImagenes]), static_cast<unsigned long long>(d[CJDescriptores]),
	            static_cast<unsigned long long>(d[CJDraw]), static_cast<unsigned long long>(d[CJTramo]),
	            static_cast<unsigned long long>(d[CJVacio]), static_cast<unsigned long long>(d[CJAnillo]),
	            static_cast<unsigned long long>(d[CAPrehash]), static_cast<unsigned long long>(d[CAPipeline]),
	            static_cast<unsigned long long>(d[CABufer]), static_cast<unsigned long long>(d[CAImagen]),
	            static_cast<unsigned long long>(d[CART]), static_cast<unsigned long long>(d[CAArgs]),
	            static_cast<unsigned long long>(d[CAAnillo]), static_cast<unsigned long long>(d[CAEnviar]));
	{
		static uint64_t ant_f[FN] {}, ant_k[KdN] {}, ant_kc = 0;
		uint64_t        df[FN], dk[KdN];
		for (uint32_t i = 0; i < FN; ++i) {
			const uint64_t v = g_forma[i].load(std::memory_order_relaxed);
			df[i] = v - ant_f[i], ant_f[i] = v;
		}
		for (uint32_t i = 0; i < KdN; ++i) {
			const uint64_t v = g_kdif[i].load(std::memory_order_relaxed);
			dk[i] = v - ant_k[i], ant_k[i] = v;
		}
		const uint64_t kc = g_kdif_casos.load(std::memory_order_relaxed);
		const uint64_t dkc = kc - ant_kc;
		ant_kc             = kc;
		const auto u = [](uint64_t v) { return static_cast<unsigned long long>(v); };
		std::printf("[escena-nativa] 12-08d: huecos por lo que falta %llu (trozos de aprender %llu), por user data heredado %llu, "
		            "tablas rotadas %llu | forma: no indexado %llu, opcode %llu, varios argumentos %llu; indirectos con argumentos "
		            "de la CPU (validos) %llu | ANTES argumentos de una imagen %llu\n",
		            u(d[CHuecosFalta]), u(d[CTrozosAprender]), u(d[CHuecosUd]), u(d[CPRotaciones]), u(df[FNoIndexado]),
		            u(df[FOpcode]), u(df[FVarios]), u(df[FIndCpu]), u(d[CAArgsImagen]));
		static uint64_t ant_i2[IwN] {}, ant_m2[ImN] {};
		uint64_t        di2[IwN], dm2[ImN];
		for (uint32_t i = 0; i < IwN; ++i) {
			const uint64_t v = g_idx[i].load(std::memory_order_relaxed);
			di2[i] = v - ant_i2[i], ant_i2[i] = v;
		}
		for (uint32_t i = 0; i < ImN; ++i) {
			const uint64_t v = g_img[i].load(std::memory_order_relaxed);
			dm2[i] = v - ant_m2[i], ant_m2[i] = v;
		}
		{
			static uint64_t ant_g[GdN] {};
			uint64_t        dg[GdN];
			for (uint32_t i = 0; i < GdN; ++i) {
				const uint64_t v = g_gd[i].load(std::memory_order_relaxed);
				dg[i] = v - ant_g[i], ant_g[i] = v;
			}
			std::printf("[escena-nativa] 12-08e11: plan de la SRT evaluado en el grabador %llu (fallos %llu, palabras de descriptor "
			            "corregidas respecto a la traza %llu) | sin receta: ninguna %llu, otra clave en su hueco %llu, otra forma %llu, "
			            "otro programa %llu\n",
			            u(d[CPlanEval]), u(d[CPlanFallo]), u(d[CPlanCorrige]), u(d[CSrNinguna]), u(d[CSrOtraClave]), u(d[CSrForma]),
			            u(d[CSrPrograma]));
			std::printf("[escena-nativa] 12-08e10 trabajador de la escena: %.3f ms/f grabando (fuera del hilo del juego), lotes %llu, "
			            "tirados por llegar tarde %llu, sin grabar por presupuesto %llu | trozos de aprender inutiles %llu, "
			            "VERIFICAR fuera de presupuesto %llu\n",
			            static_cast<double>(d[CNsTrabajador]) / fot / 1e6, u(d[CTrabLotes]), u(d[CTrabTirados]),
			            u(d[CTrabPresupuesto]), u(d[CTrozoInutil]), u(d[CVerifPresupuesto]));
			std::printf("[escena-nativa] 12-08e7: datos del SRT releidos en ANTES %llu (fallos %llu, CAMBIADOS desde el cierre del "
			            "ambito %llu) | recetas verificadas IGUAL %llu, draws sin verificar al emulador (=3) %llu | T# destino/general "
			            "(hueco sin aprender) %llu | ambitos en el tope de trozos %llu\n",
			            u(d[CARelee]), u(d[CAReleeFallo]), u(d[CAReleeCambio]), u(d[CVBuenas]), u(d[CJSinVerificar]),
			            u(d[CJTexDestino]), u(d[CJTopeTrozos]));
			std::printf("[escena-nativa] 12-08e6 verif: recetas marcadas malas %llu, draws de recetas malas al emulador %llu | "
			            "datos distintos por palabra: SRT aplanado %llu, shader data de user data %llu, LOD stats %llu, palabra de "
			            "bufer %llu, otra %llu | freno: ventanas de aprendizaje que quedan %u\n",
			            u(d[CVMalas]), u(d[CJMala]), u(dg[GdFlat]), u(dg[GdUd]), u(dg[GdLod]), u(dg[GdBufWord]), u(dg[GdOtro]),
			            g_freno_aprende.load(std::memory_order_relaxed));
		}
		std::printf("[escena-nativa] 12-08e4: indices/argumentos/buferes del VkBuffer de MALLA-NATIVA %llu | ambitos sin grabar "
		            "por el freno %llu (exito de la ultima ventana %u %%, se graba 1 de cada %u) | T# validados por identidad %llu\n",
		            u(d[CJMalla]), u(d[CJFreno]), g_freno_pct.load(std::memory_order_relaxed),
		            g_freno_div.load(std::memory_order_relaxed),
		            u(g_et[EtTexIdentidad].load(std::memory_order_relaxed)));
		std::printf("[escena-nativa] 12-08e indices: tipo 8 bits %llu, tipo otro %llu, tipo heredado (grabado) %llu, heredado "
		            "mezclado %llu, ANTES tipo distinto %llu, sin direccion %llu, bufer de indices: ninguno %llu, no cubre %llu, sin "
		            "alinear %llu | argumentos: ninguno %llu, no cubre %llu | usados con lectura de vuelta pendiente: indices %llu, "
		            "argumentos %llu\n",
		            u(di2[IwTipo8]), u(di2[IwTipoOtro]), u(di2[IwTipoHeredado]), u(di2[IwTipoMezcla]), u(d[CAIndexTipo]),
		            u(di2[IwSinDir]), u(di2[IwIdxSinBufer]), u(di2[IwIdxFuera]), u(di2[IwIdxAlin]), u(di2[IwArgSinBufer]),
		            u(di2[IwArgFuera]), u(di2[IwPendIdx]), u(di2[IwPendArg]));
		std::printf("[escena-nativa] 12-08e imagenes: T# sin resolver: no muestreada %llu, sin estado %llu, sin entrada %llu, "
		            "epoca %llu, imagen ya no vale %llu, no usable %llu | textura=RT de la lista %llu, dos disposiciones %llu\n",
		            u(dm2[ImNoMuestreada]), u(dm2[ImSinEstado]), u(dm2[ImSinEntrada]), u(dm2[ImEpoca]), u(dm2[ImImagenMal]),
		            u(dm2[ImNoUsable]), u(dm2[ImRtLista]), u(dm2[ImDosDisp]));
		{
			static uint64_t ant_e[EtN] {}, ant_w[DwN] {};
			uint64_t        de[EtN], dw[DwN];
			for (uint32_t i = 0; i < EtN; ++i) {
				const uint64_t v = g_et[i].load(std::memory_order_relaxed);
				de[i] = v - ant_e[i], ant_e[i] = v;
			}
			for (uint32_t i = 0; i < DwN; ++i) {
				const uint64_t v = g_dw[i].load(std::memory_order_relaxed);
				dw[i] = v - ant_w[i], ant_w[i] = v;
			}
			std::printf("[escena-nativa] 12-08e3 tabla de la escena: T# encontrados %llu (imagen ya no vale %llu), S# encontrados "
			            "%llu, publicados T# %llu S# %llu | trozos de aprender traducidos %llu, sin presupuesto %llu | "
			            "descriptores: desplazamiento %llu, sampler %llu, SRT vacio %llu, shader data vacio %llu, Build %llu | "
			            "buferes: sin alinear %llu, lectura CPU %llu, > 4 KiB sin registrar %llu, demasiado grande %llu, mismo rango con "
			            "dos VkBuffer (trozo entero fuera) %llu, ninguno cubre el rango entero %llu\n",
			            u(de[EtTexHit]), u(de[EtTexMal]), u(de[EtSmpHit]), u(de[EtTexPub]), u(de[EtSmpPub]), u(de[EtTrozoHecho]),
			            u(de[EtTrozoSinPresupuesto]), u(dw[DwMemOff]), u(dw[DwSampler]), u(dw[DwFlat]), u(dw[DwSd]), u(dw[DwBuild]),
			            u(dw[DwBufAlin]), u(dw[DwBufLee]), u(dw[DwBufSinReg]), u(dw[DwBufGrande]), u(dw[DwBufDup]), u(dw[DwBufNoCubre]));
			const double fot2 = d[CFot] != 0 ? static_cast<double>(d[CFot]) : 1.0;
			std::printf("[escena-nativa] 12-09c ANTES bufer: ObtainBuffer nulo %llu, otro VkBuffer (hoy la malla) %llu, otro VkBuffer "
			            "(hoy la cache) %llu, otro desplazamiento %llu, epoca movida %llu | ANTES en tramos fallidos %.3f ms/f de %.3f\n",
			            u(de[EtBufNulo]), u(de[EtBufOtroVkMalla]), u(de[EtBufOtroVkCache]), u(de[EtBufOtroOff]), u(de[EtBufEpoca]),
			            static_cast<double>(de[EtNsAntesFallo]) / fot2 / 1e6, static_cast<double>(d[CNsAntes]) / fot2 / 1e6);
		}
		std::printf("[escena-nativa] CLAVE inestable (estructura conocida, clave sin receta, contra la ultima clave de esa "
		            "estructura): casos %llu | V# palabra 0 %llu, 1 %llu, 2 %llu, 3 %llu | T# 0 %llu, 1 %llu, 2 %llu, 3 %llu, 4 %llu, "
		            "5 %llu, 6 %llu, 7 %llu | S# %llu | lectura fija/sin descriptor %llu | user data %llu\n",
		            u(dkc), u(dk[KdV0]), u(dk[KdV1]), u(dk[KdV2]), u(dk[KdV3]), u(dk[KdT0]), u(dk[KdT1]), u(dk[KdT2]), u(dk[KdT3]),
		            u(dk[KdT4]), u(dk[KdT5]), u(dk[KdT6]), u(dk[KdT7]), u(dk[KdS]), u(dk[KdFija]), u(dk[KdUd]));
	}
	if (Modo() == 3)
		std::printf("[escena-nativa-verif] draws comparados %llu, IGUALES %llu (%.2f%%), sin huella %llu | distintos por grupo: "
		            "pipeline %llu, vertices %llu, indices %llu, argumentos %llu, RT %llu, texturas %llu, samplers %llu, buferes %llu, "
		            "datos %llu\n",
		            static_cast<unsigned long long>(d[CVDraws]), static_cast<unsigned long long>(d[CVIguales]),
		            d[CVDraws] != 0 ? 100.0 * static_cast<double>(d[CVIguales]) / static_cast<double>(d[CVDraws]) : 0.0,
		            static_cast<unsigned long long>(d[CVPerdidos]), static_cast<unsigned long long>(d[CVP]),
		            static_cast<unsigned long long>(d[CVV]), static_cast<unsigned long long>(d[CVI]),
		            static_cast<unsigned long long>(d[CVA]), static_cast<unsigned long long>(d[CVR]),
		            static_cast<unsigned long long>(d[CVT]), static_cast<unsigned long long>(d[CVS]),
		            static_cast<unsigned long long>(d[CVB]), static_cast<unsigned long long>(d[CVD]));
	std::fflush(stdout);
}

} // namespace RnEscena
