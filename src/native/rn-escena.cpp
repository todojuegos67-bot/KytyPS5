// (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3) La parte del hilo del juego: el pase GBuffer capturado draw a draw (claves de
// estado con los registros en bruto de su DCB, user data, indices, argumentos), su grabacion (el grabador del renderer,
// graphics/host_gpu/renderer/rnEscena.inc) y su registro como tramo para el hilo de render. Ver native/rn/rn-escena.h.
#include "native/rn/rn-escena.h"

#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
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
	Pase*    p      = nullptr;
	uint32_t cx_ver = ~0u, sh_ver = ~0u, uc_ver = ~0u;
	uint64_t h_cx = 0, h_sh = 0, h_uc = 0;
	bool     desborde = false;
};
Est g_est[RenderNativo::MaxCaps];

std::mutex          g_reserva_mx;
std::vector<Pase*>  g_reserva;
std::atomic<uint64_t> g_seq {0};
std::atomic<uint32_t> g_verif_cont {0};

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

void OnOpen(uint32_t cap, const uint32_t* inicio) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est& e = g_est[cap];
	if (e.p != nullptr) Liberar(e.p);
	e = Est {};
	e.p         = Nuevo();
	e.p->inicio = inicio;
	if (Modo() == 3) e.p->verificar = (g_verif_cont.fetch_add(1, std::memory_order_relaxed) % VerificarN()) == 0;
}

void OnDraw(uint32_t cap, const Shadow& s, const uint32_t* packet, uint32_t len) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est& e = g_est[cap];
	if (e.p == nullptr || e.desborde) return;
	if (e.p->draws.size() >= 16384) {
		e.desborde = true;
		return;
	}
	// Clave de ESTADO: los registros puestos en el ambito (lo heredado lo valida el hilo de render con el estado previo),
	// rehecha por espacio solo si algo cambio.
	if (s.cx_ver != e.cx_ver) e.cx_ver = s.cx_ver, e.h_cx = HashPuestos(s.cx, s.cx_set, P::CX_NUM, false);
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
	if (e.p != nullptr) Liberar(e.p);
	e.p = nullptr;
}

void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t bloqueos) {
	if (cap >= RenderNativo::MaxCaps) return;
	Est&  e = g_est[cap];
	Pase* p = e.p;
	e.p     = nullptr;
	if (p == nullptr) return;
	Suma(CPases);
	const uint64_t t0 = RnEnvio::AhoraNs();
	p->fin            = cmd_fin;
	if (bloqueos != 0 || e.desborde) { // (nunca sustituible: ni se aprende)
		Suma(CJBloqueo);
		Liberar(p);
		return;
	}
	if (p->draws.empty() || p->fin <= p->inicio) {
		Suma(CJVacio);
		Liberar(p);
		return;
	}
	void* ex = g_ex.load(std::memory_order_acquire);
	if (ex == nullptr || g_grabar == nullptr) {
		Suma(CJSinGrabador); // (se registra igual: el hilo de render aprende y fija el grabador)
	} else {
		(void)g_grabar(ex, *p); // (false: datos == nullptr o sin lista; el pase se traduce y aprende)
	}
	if (!Registrar(p)) {
		Suma(CJTramo);
		Liberar(p);
	}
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
	const double fot  = d[CFot] != 0 ? static_cast<double>(d[CFot]) : 1.0;
	const double pase = d[CPases] != 0 ? static_cast<double>(d[CPases]) : 1.0;
	// (~1,73-1,95 us por draw traducido: techo 12-07; lo que el hilo de render deja de hacer por cada draw saltado)
	const double ahorro_ms = static_cast<double>(d[CDSaltados]) * 1.8e-3 / fot;
	std::printf("[escena-nativa] %.0f fot: pases %llu, SUSTITUIDOS %llu (%.1f%%), aprender %llu, verificados %llu | recetas %u, "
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
