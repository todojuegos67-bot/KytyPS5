#pragma once
// (censo-nativo) KYTY_CENSO_NATIVO=1 (apagado por defecto). Solo mide (no cambia nada de lo que se dibuja): los datos que
// faltan para pasar a nativo dos trozos del hilo de render.
//
// 1) VirtualGeometryRendering::PreRenderJob (eboot 0xa5d4f0, ACB #4 de a0ed3e; ver local/vgeo-nativo.h): sus 3 CS
//    (objeto global +0x1360 / +0x1370 / +0x1380; los resuelve VgeoNativo::Resolve, aqui tambien con KYTY_NATIVO_VGEO=0).
//    Por cada dispatch de esos CS que llega a RenderExecutor::TableDispatch: V# escritas y leidas (TableBlocks), cuantas
//    V# (direccion base + tamano del V#) ya estaban en el fotograma anterior, y los us de bda (TablePrepareBda +
//    TableWatchBegin), bloq_escrito, bloq_leido y bloq_resolver (las mismas fronteras que RnFases F6f).
//    Linea [censo-vgeo] cada 5 s, con el hash de cada CS.
// 2) Sombras XPR: CommandProcessor::TryNativeXprDraws dentro de una cascada del sol (RenderShadowCascade 0xa13650 ->
//    0xa13e60, DCB 0xa0ee77; el tramo lo da SombrasCascadas, que esta variable enciende, con sus marcas CENS del gancho
//    de 0xab57d0). Por fotograma: grupos (llamadas que dibujan), draws, us de registro de estado (desde la entrada hasta
//    la emision: tanda, huecos de registros, CheckBuffer), us de emision (TableContinue / NativeXprTry) y, dentro de
//    ella, barreras de escritura de TableDraw (EndRendering + ShaderWriteBarrier): cuantas y sus us.
//    Linea [censo-sombras-xpr] cada 5 s.
// Apagado: una carga de un bool estatico por dispatch / llamada.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <unordered_set>

#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

#include "local/vgeo-nativo.h"

namespace CensoNativo {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_CENSO_NATIVO");
		const bool  is = v != nullptr && v[0] == '1' && v[1] == '\0';
		if (is) {
			std::printf("[censo-nativo] KYTY_CENSO_NATIVO=1: lineas [censo-vgeo] y [censo-sombras-xpr] cada 5 s. Solo mide.\n");
			std::fflush(stdout);
		}
		return is;
	}();
	return on;
}

[[nodiscard]] inline uint64_t TscPorUs() {
	static const uint64_t f = [] {
		const auto     t0 = std::chrono::steady_clock::now();
		const uint64_t c0 = __rdtsc();
		while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(20)) {
		}
		const uint64_t c = __rdtsc() - c0;
		return c / 20000u > 0 ? c / 20000u : 1u;
	}();
	return f;
}

// ---------------------------------------------------------------- 1) VirtualGeometry PreRenderJob
enum VFase : uint32_t { VBda, VEscrito, VLeido, VResolver, VOtro, VFases };

struct VCs {
	std::atomic<uint64_t> hash {0}, cs {0};
	std::atomic<uint64_t> n {0}, escritas {0}, leidas {0}, repetidas {0}, ciclos[VFases] {};
};
inline VCs g_v[3];
inline std::atomic<uint32_t> g_frames {0};

inline thread_local int      t_v      = -1; // CS (0..2) del dispatch medido ahora en este hilo
inline thread_local uint64_t t_ultimo = 0;
inline thread_local VFase    t_cat    = VOtro;

inline std::mutex                   g_set_mutex;
inline std::unordered_set<uint64_t> g_prev, g_cur;

// Cada fotograma (hilo GPU, CommandProcessor, junto a VgeoNativo::OnFrame).
inline void OnFrame(uint32_t frame) {
	if (!On()) return;
	static uint32_t last = ~0u;
	if (frame == last) return;
	last = frame;
	if (VgeoNativo::Mode() == 0) VgeoNativo::Resolve(); // (con la via corta ya lo hace VgeoNativo::OnFrame)
	{
		std::lock_guard lock(g_set_mutex);
		g_prev.swap(g_cur);
		g_cur.clear();
	}
	g_frames.fetch_add(1, std::memory_order_relaxed);
	using Clock = std::chrono::steady_clock;
	static Clock::time_point t0 = Clock::now();
	if (Clock::now() - t0 < std::chrono::seconds(5)) return;
	t0             = Clock::now();
	const double f = static_cast<double>(g_frames.exchange(0));
	if (f <= 0) return;
	const double us = static_cast<double>(TscPorUs());
	static const char* const nombres[3] = {"+0x1360 1x1x1", "+0x1370 indirecto objeto", "+0x1380 indirecto submalla"};
	std::printf("[censo-vgeo] %.0f fot:", f);
	for (int i = 0; i < 3; ++i) {
		auto&          v  = g_v[i];
		const uint64_t n  = v.n.exchange(0), e = v.escritas.exchange(0), l = v.leidas.exchange(0), r = v.repetidas.exchange(0);
		uint64_t       c[VFases];
		for (uint32_t k = 0; k < VFases; ++k) c[k] = v.ciclos[k].exchange(0);
		std::printf(" | CS %s 0x%llx hash 0x%016llx: %.1f disp/f, V# escritas %.1f/f leidas %.1f/f, repetidas del fot anterior "
		            "%.1f/f (%.0f%%); us/f bda %.1f bloq_escrito %.1f bloq_leido %.1f bloq_resolver %.1f resto %.1f",
		            nombres[i], static_cast<unsigned long long>(VgeoNativo::g_cs[i].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(v.hash.load(std::memory_order_relaxed)), n / f, e / f, l / f, r / f,
		            e + l != 0 ? 100.0 * r / static_cast<double>(e + l) : 0.0, c[VBda] / us / f, c[VEscrito] / us / f,
		            c[VLeido] / us / f, c[VResolver] / us / f, c[VOtro] / us / f);
	}
	std::printf("\n");
	std::fflush(stdout);
}

// TableDispatch, a la entrada de la parte de bufferes (justo despues de TableSet). `hash`: el del CS (0 si no se sabe).
inline void VEmpieza(uint64_t cs, uint64_t hash) {
	t_v = -1;
	if (!On() || cs == 0) return;
	for (int i = 0; i < 3; ++i)
		if (cs == VgeoNativo::g_cs[i].load(std::memory_order_relaxed)) {
			t_v = i;
			g_v[i].n.fetch_add(1, std::memory_order_relaxed);
			if (hash != 0 && g_v[i].hash.load(std::memory_order_relaxed) != hash) g_v[i].hash.store(hash, std::memory_order_relaxed);
			t_cat    = VBda;
			t_ultimo = __rdtsc();
			return;
		}
}
inline void VMarca() {
	const uint64_t now = __rdtsc();
	g_v[t_v].ciclos[t_cat].fetch_add(now - t_ultimo, std::memory_order_relaxed);
	t_ultimo = now;
}
// TableBlocks: un V# de la categoria `cat` empieza (escrito / leido / resolver: el leido que hay que resolver otra vez).
inline void VVsharp(VFase cat, uint64_t address, uint64_t size) {
	if (t_v < 0) return;
	VMarca();
	t_cat = cat;
	if (cat == VResolver) return; // (el mismo V# ya contado como leido)
	(cat == VEscrito ? g_v[t_v].escritas : g_v[t_v].leidas).fetch_add(1, std::memory_order_relaxed);
	const uint64_t key = address ^ (size * 0x9e3779b97f4a7c15ull);
	std::lock_guard lock(g_set_mutex);
	g_cur.insert(key);
	if (g_prev.contains(key)) g_v[t_v].repetidas.fetch_add(1, std::memory_order_relaxed);
}
// Al salir de TableBlocks: lo que sigue (argumentos, emision) es "resto".
inline void VBloquesFin() {
	if (t_v < 0) return;
	VMarca();
	t_cat = VOtro;
}
// Al salir de TableDispatch (por cualquier camino).
struct VScope {
	~VScope() {
		if (t_v < 0) return;
		VMarca();
		t_v = -1;
	}
};

// ---------------------------------------------------------------- 2) Sombras XPR
inline std::atomic<uint64_t> g_s_grupos {0}, g_s_draws {0}, g_s_reg {0}, g_s_emit {0}, g_s_barreras {0}, g_s_barr_ciclos {0},
    g_s_llamadas {0}, g_s_frames {0};
inline thread_local bool t_s_dentro = false; // (TryNativeXprDraws de una cascada en curso en este hilo)

// TryNativeXprDraws: `en_cascada` = SombrasCascadas::t_state.cur >= 0.
struct SScope {
	uint64_t t0 = 0, t_emit = 0;
	explicit SScope(bool en_cascada) {
		if (On() && en_cascada) {
			t0         = __rdtsc();
			t_s_dentro = true;
			g_s_llamadas.fetch_add(1, std::memory_order_relaxed);
		}
	}
	void Emite() {
		if (t0 != 0 && t_emit == 0) t_emit = __rdtsc();
	}
	void Dibujado(uint32_t draws) {
		if (t0 == 0) return;
		g_s_grupos.fetch_add(1, std::memory_order_relaxed);
		g_s_draws.fetch_add(draws, std::memory_order_relaxed);
	}
	~SScope() {
		if (t0 == 0) return;
		t_s_dentro     = false;
		const uint64_t now = __rdtsc();
		const uint64_t e   = t_emit != 0 ? t_emit : now;
		g_s_reg.fetch_add(e - t0, std::memory_order_relaxed);
		g_s_emit.fetch_add(now - e, std::memory_order_relaxed);
	}
};
// TableDraw: la barrera de escritura (EndRendering + ShaderWriteBarrier).
struct SBarrera {
	uint64_t t0 = 0;
	SBarrera() {
		if (t_s_dentro) t0 = __rdtsc();
	}
	~SBarrera() {
		if (t0 == 0) return;
		g_s_barreras.fetch_add(1, std::memory_order_relaxed);
		g_s_barr_ciclos.fetch_add(__rdtsc() - t0, std::memory_order_relaxed);
	}
};

// Cada flip (hilo de render).
inline void OnFlip() {
	if (!On()) return;
	g_s_frames.fetch_add(1, std::memory_order_relaxed);
	using Clock = std::chrono::steady_clock;
	static Clock::time_point t0 = Clock::now();
	if (Clock::now() - t0 < std::chrono::seconds(5)) return;
	t0             = Clock::now();
	const double f = static_cast<double>(g_s_frames.exchange(0));
	if (f <= 0) return;
	const double   us = static_cast<double>(TscPorUs());
	const uint64_t g = g_s_grupos.exchange(0), d = g_s_draws.exchange(0), r = g_s_reg.exchange(0), e = g_s_emit.exchange(0),
	               b = g_s_barreras.exchange(0), bc = g_s_barr_ciclos.exchange(0), ll = g_s_llamadas.exchange(0);
	std::printf("[censo-sombras-xpr] %.0f fot: llamadas %.1f/f, grupos dibujados %.1f/f, draws %.1f/f (%.1f draws/grupo); us/f registro de estado %.1f, "
	            "emision %.1f (de ella barreras %.1f/f = %.1f us/f); total %.1f us/f (%.2f us/draw)\n",
	            f, ll / f, g / f, d / f, g != 0 ? static_cast<double>(d) / g : 0.0, r / us / f, e / us / f, b / f, bc / us / f,
	            (r + e) / us / f, d != 0 ? (r + e) / us / static_cast<double>(d) : 0.0);
	std::fflush(stdout);
}

} // namespace CensoNativo
