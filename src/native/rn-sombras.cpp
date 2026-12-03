// (RENDER-NATIVO F2b) Las cascadas de sombras grabadas en Vulkan en el hilo del juego. Ver native/rn/rn-sombras.h.
// Este archivo: la parte del hilo del juego (captura -> lista de rn-envio -> punto o tramo) y la linea [rn-sombras]
// de la grabacion. La parte del hilo de render (imagenes A/B, comparacion, sustitucion) esta en
// graphics/host_gpu/renderer/dsSombrasNativas.inc (reutiliza DsNatInit: pipeline de gpu_ds_sombras.vert y compute de
// comparacion).
#include "native/rn/rn-sombras.h"

#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"
#include "local/malla-nativa.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace RnSombras {

namespace {
std::atomic<int>  g_modo {-1};
std::atomic<int>* g_ab_slot = nullptr;
bool              g_ab      = false;

[[gnu::noinline]] int LeerModo() {
	const char* v  = std::getenv("KYTY_RN_SOMBRAS");
	const char* ab = std::getenv("KYTY_CONVAR_AB");
	int         m  = (v != nullptr && (v[0] == '1' || v[0] == '2')) ? v[0] - '0' : 0;
	g_ab           = ab != nullptr && std::strstr(ab, "KYTY_RN_SOMBRAS_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, m, std::memory_order_relaxed)) {
		if (m != 0) {
			std::printf("[rn-sombras] KYTY_RN_SOMBRAS=%d: cascadas de sombras grabadas en Vulkan en el hilo del juego (rn-envio) "
			            "%s%s\n",
			            m, m == 1 ? "+ VERIFICAR contra la capa del emulador (la imagen es la de siempre)"
			                      : "+ SUSTITUIR el tramo en las cascadas validadas (experimental)",
			            g_ab ? "; solo en las ventanas KYTY_RN_SOMBRAS_AB de KYTY_CONVAR_AB" : "");
			std::fflush(stdout);
		}
		return m;
	}
	return esperado;
}

// Lo de cada captura abierta (indice de render-nativo; la toca solo el hilo que graba esa DCB).
struct Dibujo {
	const uint32_t* paquete; // (su paquete en la DCB: en =2 solo van en la lista los del tramo)
	uint64_t vbase, ibase;
	uint32_t vbytes, icount, istart, index32, vs;
	float    push[16];
	// (F2c) PS que descarta (gpu_rn_sombras_ps.frag): ver RenderNativo::Rec
	uint32_t frag;
	float    fp[12];
	uint32_t tn[8], sn[4], ta[8], sa[4];
	uint64_t uvbase;
	uint32_t uvstride, uvrecords, uvword3;
};

// (F2c) Media precision -> float (IEEE 754 binary16).
[[nodiscard]] float Media(uint16_t h) {
	const uint32_t sg = (h & 0x8000u) << 16u, e = (h >> 10u) & 0x1fu, m = h & 0x3ffu;
	uint32_t       f  = 0;
	if (e == 0) {
		if (m == 0) {
			f = sg;
		} else { // (subnormal: m * 2^-24)
			float v = static_cast<float>(m) * (1.0f / 16777216.0f);
			std::memcpy(&f, &v, 4);
			f |= sg;
		}
	} else if (e == 31) {
		f = sg | 0x7f800000u | (m << 13u);
	} else {
		f = sg | ((e + 112u) << 23u) | (m << 13u);
	}
	float r;
	std::memcpy(&r, &f, 4);
	return r;
}
// (F2c) buffer_load_format_xy del VS con el V# de la UV: el elemento `i` (x, y) en float; false si el formato no se sabe
// leer (el draw se omite). Formatos unificados de GFX10 (gpu_defs.h BufferFormat), DST_SEL x = X, y = Y.
[[nodiscard]] bool UvFormato(uint32_t word3, uint32_t& bytes) {
	if ((word3 & 0x3fu) != (4u | 5u << 3u)) return false;
	switch ((word3 >> 12u) & 0x7fu) {
		case 29: bytes = 4; return true;  // 16_16 Float
		case 23: bytes = 4; return true;  // 16_16 UNorm
		case 24: bytes = 4; return true;  // 16_16 SNorm
		case 64: bytes = 8; return true;  // 32_32 Float
		case 71: bytes = 8; return true;  // 16_16_16_16 Float
		case 74: bytes = 12; return true; // 32_32_32 Float
		case 77: bytes = 16; return true; // 32_32_32_32 Float
		default: return false;
	}
}
void UvLeer(uint32_t word3, const uint8_t* p, float& x, float& y) {
	uint16_t h[2];
	switch ((word3 >> 12u) & 0x7fu) {
		case 29:
		case 71:
			std::memcpy(h, p, 4);
			x = Media(h[0]), y = Media(h[1]);
			return;
		case 23:
			std::memcpy(h, p, 4);
			x = static_cast<float>(h[0]) / 65535.0f, y = static_cast<float>(h[1]) / 65535.0f;
			return;
		case 24: {
			int16_t q[2];
			std::memcpy(q, p, 4);
			x = std::max(static_cast<float>(q[0]) / 32767.0f, -1.0f), y = std::max(static_cast<float>(q[1]) / 32767.0f, -1.0f);
			return;
		}
		default:
			std::memcpy(&x, p, 4);
			std::memcpy(&y, p + 4, 4);
			return;
	}
}
struct Estado {
	bool                 activo = false, sustituir = false, mezcla_camara = false;
	uint32_t             cascada = 0, omitidos = 0;
	const uint32_t*      ultimo_omitido = nullptr;
	uint64_t             cam = 0;
	uint64_t             cam_dst = 0; // (diagnostico: el destino de la copia, lista[1])
	RnEnvio::Lista*      l_inicio = nullptr; // (12-03: la lista vacia del punto de inicio, asociada en el PRIMER draw)
	const uint32_t*      inicio = nullptr; // (primer paquete tras el RELEASE_MEM de inicio del ambito)
	RnEnvio::Lista*      lista  = nullptr;
	uint64_t             t0     = 0;
	std::vector<Dibujo>  dibujos;
};
Estado g_est[RenderNativo::MaxCaps];

[[nodiscard]] uint32_t CascadaDe(const char* nombre) {
	// "RenderShadowCascade N": el ultimo digito del nombre del perfilador.
	uint32_t c = 0xFFu;
	for (const char* p = nombre; p != nullptr && *p != '\0'; ++p)
		if (*p >= '0' && *p <= '9') c = static_cast<uint32_t>(*p - '0');
	return c;
}
} // namespace

int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? LeerModo() : m;
}
bool Activo() {
	const int m = Modo();
	if (m == 0 || RnEnvio::Modo() == 0 || !RnEnvio::g_listo.load(std::memory_order_acquire) || !RnEnvio::Hibrido())
		return false;
	return !g_ab || AbInterruptores::Cached(g_ab_slot, "KYTY_RN_SOMBRAS_AB") != 0;
}

void OnOpen(uint32_t cap, const char* nombre, const uint32_t* cmd_inicio) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (e.lista != nullptr) RnEnvio::Descartar(e.lista); // (una captura anterior sin cierre)
	if (e.l_inicio != nullptr) RnEnvio::Descartar(e.l_inicio);
	e = Estado {};
	e.dibujos.reserve(512);
	if (!Activo()) return;
	const uint32_t c = CascadaDe(nombre);
	if (c >= 4) return;
	e.cascada = c;
	Suma(c, CInstancias);
	if (g_apagada[c].load(std::memory_order_relaxed)) return Suma(c, CApagadas); // (imagen distinta: ni lista ni GPU)
	e.sustituir = Modo() == 2 && g_proven[c].load(std::memory_order_acquire);
	if (!e.sustituir) {
		// VERIFICAR: un punto vacio al inicio del ambito (el hilo de render prepara ahi la imagen propia A[c]).
		RnEnvio::Lista* l0 = RnEnvio::Abrir(nombre);
		if (l0 == nullptr) return Suma(c, CSinLista);
		RnEnvio::Cerrar(l0);
		// (12-03, log 20261203-212958-644: pixel central de A 4003.77 / 1.49 / 3.36, B 0.04-0.28) El punto de inicio va en el
		// PRIMER DRAW del ambito, no en su apertura: entre la apertura y el primer draw el juego limpia la capa (y antes de
		// limpiarla esa memoria guarda otra cosa: A copiaba eso). Ahi el emulador ya hizo todo lo de antes (o tiene el clear
		// HTILE pendiente, que RnSombrasDespues aplica a A).
		e.l_inicio = l0;
	}
	e.lista = RnEnvio::Abrir(nombre); // (la lista del pase, abierta al abrirse su ambito: rn-envio)
	if (e.lista == nullptr) return Suma(c, CSinLista);
	e.inicio = cmd_inicio + 8;
	e.t0     = RnEnvio::AhoraNs();
	e.activo = true;
}

void OnDraw(uint32_t cap, const RenderNativo::Rec& r, const uint32_t* packet) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo) return;
	// (12-03, log 20261203-214241-693: cascadas 0/1 con B > A en TODOS los pixeles y "nativo mas cerca" 0: los draws que la
	// lista no reproduce y van antes -p. ej. el que pone el fondo de la capa- no estaban en A) El punto de inicio va antes
	// del primer draw que la lista SI dibuja: lo de antes ya esta en la capa que se copia a A.
	if (e.l_inicio != nullptr && r.desc == RenderNativo::DOk && r.vstride == 12u) { // (el punto de inicio)
		RnEnvio::Lista* l0 = e.l_inicio;
		e.l_inicio         = nullptr;
		if (!RnSombras::Registrar(packet, e.cascada, TInicio, 0)) {
			RnEnvio::Descartar(l0);
			Suma(e.cascada, CSinLista);
		} else if (!RnEnvio::AsociarPunto(l0, packet)) {
			Suma(e.cascada, CSinLista);
		}
	}
	if (r.desc != RenderNativo::DOk || r.vstride != 12u) {
		++e.omitidos;
		e.ultimo_omitido = packet;
		return;
	}
	if (e.cam == 0) e.cam = r.cam_src, e.cam_dst = r.cam_dst;
	else if (e.cam != r.cam_src) e.mezcla_camara = true;
	Dibujo d {};
	d.paquete = packet;
	d.vbase   = r.vbase;
	d.ibase   = r.ibase;
	d.vbytes  = r.vrecords * 12u;
	d.icount  = r.icount;
	d.istart  = r.istart;
	d.index32 = r.index32;
	d.vs      = r.vs;
	std::memcpy(d.push, r.obj, sizeof(r.obj));
	std::memcpy(d.push + 12, r.t3, sizeof(r.t3));
	d.frag = r.frag;
	if (d.frag != 0) {
		std::memcpy(d.fp, r.fp, sizeof(d.fp));
		std::memcpy(d.tn, r.tn, sizeof(d.tn));
		std::memcpy(d.sn, r.sn, sizeof(d.sn));
		std::memcpy(d.ta, r.ta, sizeof(d.ta));
		std::memcpy(d.sa, r.sa, sizeof(d.sa));
		d.uvbase = r.uvbase, d.uvstride = r.uvstride, d.uvrecords = r.uvrecords, d.uvword3 = r.uvword3;
	}
	e.dibujos.push_back(d);
}

void OnAbort(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (e.lista != nullptr) RnEnvio::Descartar(e.lista);
	if (e.l_inicio != nullptr) RnEnvio::Descartar(e.l_inicio);
	e.lista    = nullptr;
	e.l_inicio = nullptr;
	e.activo   = false;
}

// (12-03, log 20261203-205912-171: VERIFICAR iguales 0 %, "nativo mas cerca" en todo) Cada 5 s por cascada, el primer
// draw instanciado de la lista transformado EN LA CPU con lo mismo que recibe gpu_rn_sombras.vert (filas, camara+0xc0 /
// +0x1c0 del anillo): 3 vertices -> clip, NDC y pixel con el viewport; y la camara de origen frente al destino (lista[1],
// la copia del fotograma anterior: con la camara quieta deberian coincidir).
template <typename E, typename En, typename Dy>
void Diagnostico(uint32_t c, const E& e, const void* cam, const En* enl, const Dy& d) {
	static std::atomic<uint64_t> proximo[4] {};
	const uint64_t ahora = RnEnvio::AhoraNs();
	uint64_t       p     = proximo[c].load(std::memory_order_relaxed);
	if (ahora < p || !proximo[c].compare_exchange_strong(p, ahora + 5000000000ull)) return;
	const auto* C = static_cast<const float*>(cam);
	const auto  Cf = [&](uint32_t off) { return C[off / 4u]; };
	// origen frente a destino
	float dst[0x720 / 4];
	float max_d = 0;
	uint32_t distintos = 0;
	const bool dst_ok = e.cam_dst != 0 && RenderNativo::Lee(e.cam_dst, dst, sizeof(dst));
	if (dst_ok)
		for (uint32_t i = 0; i < 0x720 / 4; ++i)
			if (dst[i] != C[i]) ++distintos, max_d = std::max(max_d, std::fabs(dst[i] - C[i]));
	std::printf("[rn-sombras-diag] cascada %u: camara origen 0x%llx destino 0x%llx: %s %u de 456 floats distintos (max %g) | "
	            "matriz +0xc0: %g %g %g %g / %g %g %g %g / %g %g %g %g / %g %g %g %g | +0x1c0: %g %g | viewport %g %g %g %g "
	            "[%g, %g] tijera %d %d %d %d, prueba %u escritura %u op %u, sesgo %u (%g %g %g), cara %u/%u\n",
	            c, static_cast<unsigned long long>(e.cam), static_cast<unsigned long long>(e.cam_dst), dst_ok ? "" : "(destino ilegible)",
	            distintos, double(max_d), Cf(0xc0), Cf(0xc4), Cf(0xc8), Cf(0xcc), Cf(0xd0), Cf(0xd4), Cf(0xd8), Cf(0xdc), Cf(0xe0),
	            Cf(0xe4), Cf(0xe8), Cf(0xec), Cf(0xf0), Cf(0xf4), Cf(0xf8), Cf(0xfc), Cf(0x1c0), Cf(0x1c4), d.vp[0], d.vp[1],
	            d.vp[2], d.vp[3], d.vp[4], d.vp[5], d.sc[0], d.sc[1], d.sc[2], d.sc[3], d.depth_test, d.depth_write,
	            d.depth_compare, d.bias_enable, d.bias_constant, d.bias_clamp, d.bias_slope, d.cull, d.face);
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if (dr.vs != 1 || enl[k].vb == VK_NULL_HANDLE) continue;
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		uint32_t       idx[3] {};
		for (uint32_t j = 0; j < 3 && j < dr.icount; ++j) {
			uint32_t v = 0;
			if (!RenderNativo::Lee(dr.ibase + (uint64_t {dr.istart} + j) * isz, &v, isz)) return;
			idx[j] = isz == 2u ? (v & 0xffffu) : v;
		}
		std::printf("[rn-sombras-diag] cascada %u draw %zu de %zu: indices %u (inicio %u), V# base 0x%llx, filas %g %g %g %g / %g %g "
		            "%g %g / %g %g %g %g, PS %u\n",
		            c, k, e.dibujos.size(), dr.icount, dr.istart, static_cast<unsigned long long>(dr.vbase), dr.push[0], dr.push[1],
		            dr.push[2], dr.push[3], dr.push[4], dr.push[5], dr.push[6], dr.push[7], dr.push[8], dr.push[9], dr.push[10],
		            dr.push[11], dr.frag);
		for (uint32_t j = 0; j < 3; ++j) {
			float q[3] {};
			if (!RenderNativo::Lee(dr.vbase + uint64_t {idx[j]} * 12u, q, sizeof(q))) return;
			const float* r = dr.push;
			const float wx = r[3] + r[2] * q[2] + r[1] * q[1] + r[0] * q[0];
			const float wy = r[7] + r[6] * q[2] + r[5] * q[1] + r[4] * q[0];
			const float wz = r[11] + r[10] * q[2] + r[9] * q[1] + r[8] * q[0];
			const float X = Cf(0xc0) * wx + Cf(0xc4) * wy + Cf(0xc8) * wz + Cf(0xcc);
			const float Y = Cf(0xd0) * wx + Cf(0xd4) * wy + Cf(0xd8) * wz + Cf(0xdc);
			const float Z = Cf(0xe0) * wx + Cf(0xe4) * wy + Cf(0xe8) * wz + Cf(0xec);
			const float W = Cf(0xf0) * wx + Cf(0xf4) * wy + Cf(0xf8) * wz + Cf(0xfc);
			const float Xf = X + Cf(0x1c0) * W, Yf = Y + Cf(0x1c4) * W;
			const float nx = Xf / W, ny = Yf / W, nz = Z / W;
			std::printf("[rn-sombras-diag]   v%u (indice %u): pos %g %g %g -> mundo %g %g %g -> clip %g %g %g %g -> NDC %g %g %g -> "
			            "pixel %g %g, profundidad %g\n",
			            j, idx[j], q[0], q[1], q[2], wx, wy, wz, Xf, Yf, Z, W, nx, ny, nz, d.vp[0] + (nx + 1.0f) * 0.5f * d.vp[2],
			            d.vp[1] + (ny + 1.0f) * 0.5f * d.vp[3], d.vp[4] + nz * (d.vp[5] - d.vp[4]));
		}
		break;
	}
	std::fflush(stdout);
}

// Al cerrarse el ambito: graba la lista (este hilo, su pool) y la asocia a su punto de fin (=1) o a su tramo (=2).
void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t raros, const uint32_t* tras_raro) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo || e.lista == nullptr) return;
	const uint32_t c       = e.cascada;
	if (e.l_inicio != nullptr) { // (ambito sin draws: sin punto de inicio)
		RnEnvio::Descartar(e.l_inicio);
		e.l_inicio = nullptr;
	}
	RnEnvio::Lista* l      = e.lista;
	e.lista                = nullptr;
	e.activo               = false;
	// (12-03, log 20261203-205912-171) Lo que cuesta AL HILO DEL JUEGO es solo esto (grabar al cerrar); el ambito entero
	// (apertura -> cierre) es el trabajo del propio juego y sus esperas: se cuenta aparte (CAmbitoNs). Tope: si grabar
	// pasa de KYTY_RN_SOMBRAS_TOPE_US (1000 us), la lista se abandona (el PM4 la dibuja como siempre).
	const uint64_t t_cierre = RnEnvio::AhoraNs();
	Suma(c, CAmbitoNs, t_cierre - e.t0);
	static const uint64_t tope_ns = [] {
		const char* v = std::getenv("KYTY_RN_SOMBRAS_TOPE_US");
		return (v != nullptr ? std::strtoull(v, nullptr, 10) : 1000ull) * 1000ull;
	}();
	// (12-03, log 20261203-211711-683: abandonadas 2575 de 2577 -> sin comparaciones ni diagnostico) 1 de cada 32 instancias
	// por cascada se graba SIN tope (para VERIFICAR y [rn-sombras-diag]).
	static std::atomic<uint32_t> n_inst[4] {};
	// (12-03, log 20261203-221021-391: las sin tope costaban hasta 27 ms) 1 de cada 128, con tope x3 (no ilimitado).
	const bool sin_tope = (n_inst[c].fetch_add(1, std::memory_order_relaxed) & 127u) == 0;
	const auto tarde = [&] { return RnEnvio::AhoraNs() - t_cierre > (sin_tope ? 3u : 1u) * tope_ns; };
	// Medida por partes (ns): antes de los draws, mallas (Lee + anillo), grabar, cerrar/asociar.
	uint64_t t_parte = t_cierre;
	const auto parte = [&](Cuenta k) {
		const uint64_t a = RnEnvio::AhoraNs();
		Suma(c, k, a - t_parte);
		t_parte = a;
	};
	struct Medida {
		uint32_t c;
		uint64_t t;
		~Medida() { Suma(c, CGrabNs, RnEnvio::AhoraNs() - t); }
	} medida {c, t_cierre};
	const auto descartar = [&](Cuenta k) {
		Suma(c, k);
		Suma(c, CDescartadas);
		RnEnvio::Descartar(l);
		// (12-03, log 20261203-120006-237: F2b no grabo nada) Aunque esta instancia no se grabe, en VERIFICAR el hilo de
		// render tiene que pasar por el FIN del ambito: alli aprende la imagen de la cascada (para el punto de inicio del
		// fotograma siguiente) y deja de publicar su estado dinamico. Sin esto: sin imagen -> sin punto de inicio -> sin
		// estado dinamico -> todas las listas descartadas (sin_estado_dinamico) para siempre. Un punto de fin con una lista
		// vacia (0 draws: no se compara nada).
		if (e.sustituir) return;
		RnEnvio::Lista* l2 = RnEnvio::Abrir("RenderShadowCascade (aprender)");
		if (l2 == nullptr) return;
		RnEnvio::Cerrar(l2);
		if (!Registrar(cmd_fin, c, TFin, 0)) {
			RnEnvio::Descartar(l2);
			return;
		}
		(void)RnEnvio::AsociarPunto(l2, cmd_fin);
	};
	if (e.dibujos.empty()) return descartar(COmitidos);
	if (e.mezcla_camara || e.cam == 0) return descartar(CSinCamara);
	Dyn d {};
	if (!LeerDyn(c, d)) return descartar(CSinDyn);
	const auto pipe   = static_cast<VkPipeline>(reinterpret_cast<void*>(g_vk.pipeline.load(std::memory_order_acquire)));
	const auto pipe_i = static_cast<VkPipeline>(reinterpret_cast<void*>(g_vk.pipeline_inst.load(std::memory_order_acquire)));
	const auto layout = static_cast<VkPipelineLayout>(reinterpret_cast<void*>(g_vk.layout.load(std::memory_order_acquire)));
	const auto pipe_f = static_cast<VkPipeline>(reinterpret_cast<void*>(g_vk.pipeline_frag.load(std::memory_order_acquire)));
	const auto lay_f  = static_cast<VkPipelineLayout>(reinterpret_cast<void*>(g_vk.layout_frag.load(std::memory_order_acquire)));
	const uint32_t ancho = g_vk.ancho.load(std::memory_order_relaxed), alto = g_vk.alto.load(std::memory_order_relaxed);
	// Sustituir solo si el tramo es entero nuestro: empieza tras lo ultimo que la lista no reproduce (la copia de la
	// camara de 0xa00eb0, etiquetas, ...), todos sus draws descritos, mismo bloque. Los draws de antes: el PM4.
	if (tras_raro != nullptr && tras_raro > e.inicio && tras_raro <= cmd_fin) e.inicio = tras_raro;
	bool sustituir = e.sustituir && raros == 0 && cmd_fin > e.inicio &&
	                 (e.ultimo_omitido == nullptr || e.ultimo_omitido < e.inicio);
	if (sustituir) // (en la lista solo los draws del tramo)
		e.dibujos.erase(std::remove_if(e.dibujos.begin(), e.dibujos.end(),
		                               [&](const Dibujo& dr) { return dr.paquete < e.inicio || dr.paquete >= cmd_fin; }),
		                e.dibujos.end());
	if (sustituir && e.dibujos.empty()) sustituir = false;
	const uint64_t vista = sustituir ? g_emu_view[c].load(std::memory_order_acquire)
	                                 : g_vk.a_view[c].load(std::memory_order_acquire);
	if (pipe == VK_NULL_HANDLE || layout == VK_NULL_HANDLE || vista == 0 || ancho == 0) return descartar(CSinVk);
	// Vertices e indices: MALLA-NATIVA (VkBuffer ya hecho); lo que no este, omitido (y entonces no se sustituye).
	struct Enlace {
		VkBuffer     vb, ib;
		VkDeviceSize vo, io;
		int32_t      voff  = 0; // (subida: vertexOffset = -indice minimo)
		uint32_t     first = 0; // (primer indice: istart con MALLA-NATIVA, 0 con la subida)
		VkBuffer     uvb   = VK_NULL_HANDLE; // (F2c: la UV en float, enlace 1)
		VkDeviceSize uvo   = 0;
		uint64_t     vista_n = 0, mu_n = 0, vista_a = 0, mu_a = 0; // (F2c: ruido y alfa)
	};
	// (12-03, log 20261203-193606-127: sin_malla 43570, listas grabadas 0) MALLA-NATIVA solo tiene VkBuffer de los bloques
	// que el hilo de render ya envolvio (y nada si esta apagada). Lo que no tenga: los indices del draw y SOLO los vertices
	// que usan ([min, max] de sus indices) se copian de la memoria del juego (Lee: copia del backing) al anillo de subida de
	// este hilo (rn-envio), una vez por malla y lista; el draw usa vertexOffset = -min. Lo que no quepa: omitido.
	struct Subido {
		uint64_t     vbase, ibase;
		uint32_t     istart, icount;
		VkBuffer     buf;
		VkDeviceSize vo, io;
		int32_t      voff;
		uint64_t     uvbase;
		VkDeviceSize uvo;
	};
	std::vector<Subido> subidos;
	// (12-03, log 20261203-221021-391: "mallas" 2-27 ms por instancia EN EL HILO DEL JUEGO -> fotograma +30 ms y picos de
	// 300 ms) Leer las mallas de la memoria del juego (Lee) es lo caro: presupuesto por lista de 512 KiB leidos (tambien en
	// las instancias sin tope) y por draw 16 K indices / 64 KiB de vertices; lo que no quepa se omite (cobertura).
	uint64_t leidos = 0;
	constexpr uint64_t PresupuestoLista = 512u << 10u;
	const auto subir = [&](const Dibujo& dr, Enlace& en) -> bool {
		for (const auto& u: subidos)
			if (u.vbase == dr.vbase && u.ibase == dr.ibase && u.istart == dr.istart && u.icount == dr.icount &&
			    (dr.frag == 0 || u.uvbase == dr.uvbase)) {
				en.vb = en.ib = u.buf, en.vo = u.vo, en.io = u.io, en.voff = u.voff, en.first = 0;
				if (dr.frag != 0) en.uvb = u.buf, en.uvo = u.uvo;
				return true;
			}
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		if (dr.icount == 0 || dr.icount > (16u << 10u)) return false; // (12-03: mas de 16 K indices por draw: no se sube)
		if (leidos + uint64_t {dr.icount} * 4u > PresupuestoLista) return false;
		const uint64_t ibytes = uint64_t {dr.icount} * isz;
		const RnEnvio::Subida si = RnEnvio::Subir(l, ibytes, 16);
		if (si.cpu == nullptr || !RenderNativo::Lee(dr.ibase + uint64_t {dr.istart} * isz, si.cpu, ibytes)) return false;
		uint32_t lo = ~0u, hi = 0;
		for (uint32_t i = 0; i < dr.icount; ++i) {
			const uint32_t v = isz == 4u ? static_cast<const uint32_t*>(si.cpu)[i] : static_cast<const uint16_t*>(si.cpu)[i];
			lo = std::min(lo, v), hi = std::max(hi, v);
		}
		if (lo > hi || uint64_t {hi} * 12u + 12u > uint64_t {dr.vbytes} || uint64_t {hi - lo + 1u} * 12u > (64ull << 10u) ||
		    leidos + uint64_t {dr.icount} * 4u + uint64_t {hi - lo + 1u} * 20u > PresupuestoLista)
			return false;
		const uint64_t vbytes = uint64_t {hi - lo + 1u} * 12u;
		const RnEnvio::Subida sv = RnEnvio::Subir(l, vbytes, 16);
		if (sv.cpu == nullptr || !RenderNativo::Lee(dr.vbase + uint64_t {lo} * 12u, sv.cpu, vbytes)) return false;
		// (12-03, log 20261203-212958-644: [rn-sombras-diag] "pos 0 0 0" en las cascadas 1-3) Vertices que la memoria del
		// juego tiene a cero (los escribio la GPU: el backing de la CPU no los tiene): no se dibujan basura.
		{
			// (y log 20261203-214241-693: cascada 3 "pos 2.79e16 5.8e7 ..." = basura: posiciones no finitas o de mas de 1e5 m
			// en espacio de objeto tampoco se dibujan; daban "nativo mas cerca")
			const auto* q = static_cast<const uint32_t*>(sv.cpu);
			const auto* fq = static_cast<const float*>(sv.cpu);
			bool        todo_cero = true, basura = false;
			for (uint64_t i = 0; i < vbytes / 4u; ++i) {
				todo_cero = todo_cero && (q[i] & 0x7fffffffu) == 0;
				basura    = basura || !(std::fabs(fq[i]) < 1.0e5f);
			}
			if (todo_cero || basura) {
				Suma(c, CVertCero);
				return false;
			}
		}
		if (sv.bufer != si.bufer) return false;
		// (F2c) La UV de los mismos vertices [lo, hi], en float (x, y), para el enlace 1.
		uint64_t uvbytes = 0;
		VkDeviceSize uvo = 0;
		if (dr.frag != 0) {
			uint32_t eb = 0;
			if (!UvFormato(dr.uvword3, eb) || dr.uvstride < eb) {
				Suma(c, CSinUv);
				return false;
			}
			const uint32_t n = hi - lo + 1u;
			uvbytes          = uint64_t {n} * 8u;
			const RnEnvio::Subida su = RnEnvio::Subir(l, uvbytes, 16);
			if (su.cpu == nullptr || su.bufer != si.bufer) return false;
			thread_local std::vector<uint8_t> crudo;
			const uint32_t hasta = std::min(hi + 1u, dr.uvrecords); // (fuera de rango: 0, como el V#)
			auto* out = static_cast<float*>(su.cpu);
			std::memset(out, 0, uvbytes);
			if (hasta > lo) {
				crudo.resize(uint64_t {hasta - lo - 1u} * dr.uvstride + eb);
				if (!RenderNativo::Lee(dr.uvbase + uint64_t {lo} * dr.uvstride, crudo.data(), crudo.size())) return false;
				for (uint32_t i = 0; i < hasta - lo; ++i) UvLeer(dr.uvword3, crudo.data() + uint64_t {i} * dr.uvstride, out[2 * i], out[2 * i + 1]);
			}
			uvo = su.offset;
		}
		en.vb = sv.bufer, en.ib = si.bufer, en.vo = sv.offset, en.io = si.offset, en.voff = -static_cast<int32_t>(lo), en.first = 0;
		if (dr.frag != 0) en.uvb = sv.bufer, en.uvo = uvo;
		subidos.push_back({dr.vbase, dr.ibase, dr.istart, dr.icount, sv.bufer, sv.offset, si.offset, en.voff, dr.uvbase, uvo});
		Suma(c, CSubidas);
		Suma(c, CSubidaBytes, ibytes + vbytes + uvbytes);
		leidos += ibytes + vbytes + uvbytes;
		return true;
	};
	std::vector<Enlace> enl(e.dibujos.size());
	uint32_t            listos = 0;
	uint64_t            tex_usadas[4] {};
	uint32_t            sin_tex = 0;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if (k == 0) parte(CNsAntes);
		if (tarde()) {
			parte(CNsMallas);
			return descartar(CTarde);
		}
		if (dr.vs == 1 && pipe_i == VK_NULL_HANDLE) { // (sin el pipeline de los VS instanciados)
			enl[k] = {};
			continue;
		}
		if (dr.frag != 0) {
			// (F2c) El PS que descarta: su pipeline, sus dos texturas ya resueltas por el hilo de render y la malla con su UV
			// (siempre por el anillo: la UV va convertida a float).
			enl[k] = {};
			if (pipe_f == VK_NULL_HANDLE || lay_f == VK_NULL_HANDLE) continue;
			const int tn = BuscarTex(dr.tn, dr.sn, enl[k].vista_n, enl[k].mu_n);
			const int ta = BuscarTex(dr.ta, dr.sa, enl[k].vista_a, enl[k].mu_a);
			if (tn < 0 || ta < 0) {
				enl[k] = {};
				++sin_tex;
				Suma(c, CSinTextura);
				continue;
			}
			if (!subir(dr, enl[k])) {
				enl[k] = {};
				Suma(c, CSinMalla);
				continue;
			}
			tex_usadas[tn >> 6] |= 1ull << (tn & 63);
			tex_usadas[ta >> 6] |= 1ull << (ta & 63);
			++listos;
			continue;
		}
		uint64_t    vlo = 0, ilo = 0;
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		void* vg = MallaNativa::LeerListo(dr.vbase, dr.vbytes, &vlo);
		void* ig = MallaNativa::LeerListo(dr.ibase, (uint64_t {dr.istart} + dr.icount) * isz, &ilo);
		enl[k]   = {};
		if (vg == nullptr || ig == nullptr || (dr.vbase - vlo) % 4u != 0 || (dr.ibase - ilo) % isz != 0) {
			if (!subir(dr, enl[k])) {
				enl[k] = {};
				Suma(c, CSinMalla);
				continue;
			}
			++listos;
			continue;
		}
		enl[k].vb    = reinterpret_cast<VkBuffer>(BufferHandle(vg));
		enl[k].ib    = reinterpret_cast<VkBuffer>(BufferHandle(ig));
		enl[k].vo    = dr.vbase - vlo;
		enl[k].io    = dr.ibase - ilo;
		enl[k].first = dr.istart;
		++listos;
	}
	if (listos == 0) return descartar(sin_tex != 0 ? CSinTextura : CSinMalla);
	if (listos != e.dibujos.size()) sustituir = false;
	if (e.sustituir && !sustituir) return descartar(COmitidos); // (en =2 la cascada validada: o entera o como siempre)
	// La camara de la cascada (0x720 bytes de la vista en la memoria del juego) al anillo de este hilo.
	const RnEnvio::Subida cam = RnEnvio::Subir(l, 0x720, 256);
	if (cam.cpu == nullptr) return descartar(CSinVk);
	// (lectura segura del backing, como la descripcion: la vista de la cascada la escribio la CPU del juego)
	if (!RenderNativo::Lee(e.cam, cam.cpu, 0x720)) return descartar(CSinCamara);
	parte(CNsMallas);
	if (tarde()) return descartar(CTarde);
	Diagnostico(c, e, cam.cpu, enl.data(), d);
	const auto&     D  = RnEnvio::Vk();
	VkCommandBuffer cb = RnEnvio::Comandos(l);
	if (cb == VK_NULL_HANDLE) return descartar(CSinLista);
	VkRenderingAttachmentInfo depth {};
	depth.sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depth.imageView   = reinterpret_cast<VkImageView>(vista);
	depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depth.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	depth.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {};
	ri.sType             = VK_STRUCTURE_TYPE_RENDERING_INFO;
	ri.renderArea.extent = {ancho, alto};
	ri.layerCount        = 1;
	ri.pDepthAttachment  = &depth;
	D.vkCmdBeginRendering(cb, &ri);
	D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
	uint32_t ligado = 0; // (0: gpu_ds_sombras.vert; 1: gpu_rn_sombras.vert; mismo layout: el descriptor empujado vale)
	VkDescriptorBufferInfo cbi {cam.bufer, cam.offset, 0x720};
	VkWriteDescriptorSet   w {};
	w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	w.dstBinding      = 0;
	w.descriptorCount = 1;
	w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	w.pBufferInfo     = &cbi;
	D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &w);
	const VkViewport vp {d.vp[0], d.vp[1], d.vp[2], d.vp[3], d.vp[4], d.vp[5]};
	const VkRect2D   sc {{d.sc[0], d.sc[1]}, {static_cast<uint32_t>(d.sc[2]), static_cast<uint32_t>(d.sc[3])}};
	D.vkCmdSetViewport(cb, 0, 1, &vp);
	D.vkCmdSetScissor(cb, 0, 1, &sc);
	D.vkCmdSetDepthTestEnable(cb, d.depth_test);
	D.vkCmdSetDepthWriteEnable(cb, d.depth_write);
	D.vkCmdSetDepthCompareOp(cb, static_cast<VkCompareOp>(d.depth_compare));
	D.vkCmdSetDepthBiasEnable(cb, d.bias_enable);
	D.vkCmdSetDepthBias(cb, d.bias_constant, d.bias_clamp, d.bias_slope);
	D.vkCmdSetCullMode(cb, d.cull);
	D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.face));
	uint32_t hechos = 0, con_ps = 0;
	uint64_t tex_puestas[4] {~0ull, ~0ull, ~0ull, ~0ull}; // (F2c: vista/muestreador de ruido y alfa empujados)
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		if (enl[k].vb == VK_NULL_HANDLE) continue;
		const auto& dr = e.dibujos[k];
		const uint32_t quiero = dr.frag != 0 ? 2u : dr.vs;
		if (quiero != ligado) {
			// (0 y 1 comparten layout; 2 tiene el suyo: al cambiar de layout se vuelve a empujar el descriptor de la camara)
			const bool otro_layout = (quiero == 2u) != (ligado == 2u);
			ligado = quiero;
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, ligado == 2u ? pipe_f : ligado == 1u ? pipe_i : pipe);
			if (otro_layout) {
				if (ligado != 2u) D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &w);
				for (auto& t: tex_puestas) t = ~0ull;
			}
		}
		if (ligado == 2u) {
			if (tex_puestas[0] != enl[k].vista_n || tex_puestas[1] != enl[k].mu_n || tex_puestas[2] != enl[k].vista_a ||
			    tex_puestas[3] != enl[k].mu_a) {
				VkDescriptorImageInfo ii[2] {};
				ii[0].sampler     = reinterpret_cast<VkSampler>(enl[k].mu_n);
				ii[0].imageView   = reinterpret_cast<VkImageView>(enl[k].vista_n);
				ii[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				ii[1].sampler     = reinterpret_cast<VkSampler>(enl[k].mu_a);
				ii[1].imageView   = reinterpret_cast<VkImageView>(enl[k].vista_a);
				ii[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				VkWriteDescriptorSet ws[3] {w, w, w};
				for (uint32_t j = 1; j < 3; ++j) {
					ws[j].dstBinding     = j;
					ws[j].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					ws[j].pBufferInfo    = nullptr;
					ws[j].pImageInfo     = &ii[j - 1];
				}
				D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, lay_f, 0, 3, ws);
				tex_puestas[0] = enl[k].vista_n, tex_puestas[1] = enl[k].mu_n;
				tex_puestas[2] = enl[k].vista_a, tex_puestas[3] = enl[k].mu_a;
			}
			const VkBuffer     vbs[2] {enl[k].vb, enl[k].uvb};
			const VkDeviceSize vos[2] {enl[k].vo, enl[k].uvo};
			D.vkCmdBindVertexBuffers(cb, 0, 2, vbs, vos);
			float pc[28];
			std::memcpy(pc, dr.push, sizeof(dr.push));
			std::memcpy(pc + 16, dr.fp, sizeof(dr.fp));
			D.vkCmdPushConstants(cb, lay_f, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc), pc);
			++con_ps;
		} else {
			D.vkCmdBindVertexBuffers(cb, 0, 1, &enl[k].vb, &enl[k].vo);
			D.vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(dr.push), dr.push);
		}
		D.vkCmdBindIndexBuffer(cb, enl[k].ib, enl[k].io, dr.index32 != 0 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		D.vkCmdDrawIndexed(cb, dr.icount, 1, enl[k].first, enl[k].voff, 0);
		++hechos;
	}
	Suma(c, CFrag, con_ps);
	D.vkCmdEndRendering(cb);
	parte(CNsGrabar);
	RnEnvio::Cerrar(l);
	Suma(c, CDraws, hechos);
	Suma(c, COmitidos, e.omitidos + (e.dibujos.size() - listos));
	if (sustituir) {
		Suma(c, CSustituibles);
		const auto dw = static_cast<uint32_t>(cmd_fin - e.inicio);
		if (!Registrar(e.inicio, c, TSustituir, hechos, tex_usadas)) return descartar(CSinLista);
		if (!RnEnvio::AsociarTramo(l, e.inicio, dw)) return Suma(c, CDescartadas);
		Suma(c, CTramos);
	} else {
		if (!Registrar(cmd_fin, c, TFin, hechos, tex_usadas)) return descartar(CSinLista);
		if (!RnEnvio::AsociarPunto(l, cmd_fin)) return Suma(c, CDescartadas);
	}
	Suma(c, CGrabadas);
}

} // namespace RnSombras
