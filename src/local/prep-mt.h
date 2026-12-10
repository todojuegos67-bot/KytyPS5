#pragma once
// (prep-mt) KYTY_PREP_MT, FASE 1: la evaluacion de las tablas de recursos de los draws (RenderExecutor::TableEvaluate:
// leer de la memoria del juego los descriptores que leen los shaders) hecha por adelantado en un hilo trabajador
// (Kyty.Prep), sin efectos: el hilo de render la consume en su sitio, en el orden de siempre, y si algo de lo que el
// trabajador uso cambio desde entonces la rehace el mismo (la traduccion de siempre).
//
// Por que asi (y no como KYTY_TRADUCCION_MT / tej / par-render / especulacion): el trabajador NO traduce, NO graba Vulkan,
// NO toca BufferCache / TextureCache / PageManager / etiquetas y NO escribe nada que el render lea salvo su propio
// resultado (un bloque de palabras por draw). Todos los efectos siguen en el hilo de render en orden estricto: no hay
// orden de etiquetas que romper (el crash de GIScene::ReadbackOcclusionResults 0x9a44c8 venia de etiquetas fuera de
// orden), ni commit, ni costura.
//
// Como:
//  - Al empezar el render una DCB de la cola grafica (primer trozo, despues del barrido de escrituras de la CPU), copia su
//    estado de registros a un procesador del trabajador (CopyStateFrom) y se lo da (JobBegin).
//  - El trabajador pasa la DCB en modo solo-estado (CommandProcessor::SetStateOnly, la pasada de KYTY_SPECULATE/tej: solo
//    registros; las escrituras a memoria a un registro propio que nadie lee). En cada draw: el par de shaders del catalogo
//    del render (bajo CatalogRead), y si es de tabla en forma plana sin sondas indirectas, la evaluacion: las mismas
//    lecturas que TableEvaluate hace por el camino ligero, SOLO de paginas sin vigilancia de lectura (las que el render lee
//    directo; otra: no se prepara), con la prueba de mapeo de siempre. Guarda: el par, las user data de los dos stages,
//    las paginas leidas, la secuencia de escrituras del emulador (prep-mt-notas.h), las epocas de mapeo y del catalogo y
//    el resultado (slots leidos del bloque, words, lod_stats).
//  - Se para en el primer WAIT_REG_MEM (lo que viene despues puede leer lo que la CPU escribe antes de la etiqueta) y
//    cuando el render acaba la DCB (JobEnd: la memoria de la DCB es del juego otra vez; el render espera a que el
//    trabajador suelte la DCB, como mucho un paquete).
//  - En TableDraw (mismo punto que TrustedDepth): si hay resultado para ESE paquete (puntero del paquete) y todo coincide
//    (mismo par, mismas user data, epocas de mapeo y catalogo iguales, ninguna escritura anotada en sus paginas desde que
//    se leyeron, paginas aun sin vigilancia de lectura), se usa en vez de TableEvaluate; si no, TableEvaluate (rehecho).
//    Solo sin ganchos de diagnostico de la evaluacion (los mismos que apagan el camino ligero).
//
// KYTY_PREP_MT=1 enciende (0/ausente: nada cambia; un global constante por paquete y por draw).
// KYTY_PREP_VERIFICA=1: 1 de cada 4 draws servibles se evalua tambien en serie y se compara (palabra a palabra: slots
//   leidos, words, lod_stats); se usa SIEMPRE el resultado en serie en los comparados. Diferencias: deben ser 0.
// KYTY_PREP_AB=1: ventanas alternas de 5 s A (el trabajador prepara, el render NO consume) / B (consume): ms/fot del
//   render en las dos dentro de la misma partida.
// Linea [prep-mt] cada 5 s (ver Print).
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <span>
#include <thread>
#include <vector>

#include "local/prep-mt-notas.h"

namespace Libs::Graphics {
class CommandProcessor;
class RenderContext;
class Speculation;
} // namespace Libs::Graphics

namespace PrepMt {

[[nodiscard]] inline int EnvInt(const char* name, int fallback) {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] != '\0' ? std::atoi(v) : fallback;
}
// (Leidos una vez; constantes despues: apagado = una carga de un global por paquete/draw.)
inline const bool g_mode   = EnvInt("KYTY_PREP_MT", 0) != 0;
inline const bool g_verify = g_mode && EnvInt("KYTY_PREP_VERIFICA", 0) != 0;
inline const bool g_ab     = g_mode && EnvInt("KYTY_PREP_AB", 0) != 0;
[[nodiscard]] inline bool On() noexcept { return g_mode; }

inline constexpr uint32_t UdWords   = 32; // UserSgprInfo::SGPRS_MAX
inline constexpr uint32_t MaxPages  = 8;  // paginas de 4 KiB distintas por draw (mas: no se prepara)
inline constexpr uint32_t SlotCount = 8192;
inline constexpr uint32_t IndexBits = 14; // 16384 entradas de indice (factor de carga <= 0.5)
inline constexpr uint32_t PoolWords = 1u << 21u; // 8 MiB de resultados por DCB

// Un draw preparado. El trabajador lo escribe entero y publica la clave (release); el render solo lo lee.
struct Slot {
	const uint32_t* packet = nullptr;
	const void*     pair   = nullptr;
	uint64_t        seq = 0, catalog_epoch = 0, mapping_epoch = 0;
	uint32_t        stages = 0, npages = 0;
	uint64_t        pages[MaxPages] {};
	uint32_t        ud[2][UdWords] {};
	uint32_t        block_off[2] {}, block_n[2] {};
	uint32_t        words_off = 0, words_n = 0, lod_off = 0, lod_n = 0;
};

// Contadores. Trabajador y render en lineas distintas (lo que uno escribe el otro no lo lee en cada draw).
enum WCount : uint32_t {
	WJobs, WDraws, WPrepared, WNoPair, WPairState, WNotFlat, WWatched, WUnmapped, WManyPages, WFull, WWaitStop, WCancel,
	WPassNs, WEvalNs, WCount_
};
enum RCount : uint32_t {
	RDraws, RServed, RNotReady, RRefused, RInvPair, RInvUd, RInvEpoch, RInvWrite, RInvWatched, RVerified, RVerifyDiff,
	RBeginNs, REndNs, RConsumeNs, REndWaits, RProcessNsA, RProcessNsB, RFramesA, RFramesB, RCount_
};
struct alignas(64) WBank {
	std::atomic<uint64_t> c[WCount_] {};
};
struct alignas(64) RBank {
	uint64_t c[RCount_] {};
};
inline WBank g_w;
inline RBank g_r; // (solo el hilo de render)

inline thread_local bool            t_worker = false;  // hilo del trabajador
inline thread_local const uint32_t* t_packet = nullptr; // (render) el paquete de draw en curso

[[nodiscard]] inline uint64_t NowNs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline void WAdd(WCount k, uint64_t v = 1) { g_w.c[k].fetch_add(v, std::memory_order_relaxed); }

// La DCB en curso y sus resultados.
struct Job {
	std::atomic<uint64_t>  gen {0};       // la DCB que el render dio (sube en cada JobBegin)
	std::atomic<uint64_t>  ready_gen {0}; // la que el trabajador ya preparo para leer (indice limpio)
	std::atomic<uint32_t>  busy {0};      // el trabajador esta dentro de la DCB
	std::atomic<uint32_t>  cancel {0};
	std::span<const uint32_t> commands;
	std::atomic<uint32_t>  index[1u << IndexBits] {}; // slot + 1 (0: vacio)
	std::vector<Slot>      slots;
	std::vector<uint32_t>  pool;
	uint32_t               used_slots = 0, used_pool = 0; // (solo el trabajador)
	Job(): slots(SlotCount), pool(PoolWords) {}
};

[[nodiscard]] inline uint32_t IndexOf(const uint32_t* packet) noexcept {
	return static_cast<uint32_t>((reinterpret_cast<uint64_t>(packet) * 0x9e3779b97f4a7c15ull) >> (64u - IndexBits));
}

// El trabajador y su DCB. Uno (fase 1).
class Worker {
public:
	// (render) start: el procesador del render al empezar la DCB.
	void Begin(Libs::Graphics::RenderContext& r, const Libs::Graphics::CommandProcessor& start, std::span<const uint32_t> commands);
	// (render) la DCB acabo: el trabajador la suelta antes de volver.
	void End();
	// (render) el resultado del paquete, o null (no listo / no preparado).
	[[nodiscard]] const Slot* Find(const uint32_t* packet) const noexcept {
		const auto gen = m_job.gen.load(std::memory_order_relaxed);
		if (gen == 0 || m_job.ready_gen.load(std::memory_order_acquire) != gen) return nullptr;
		for (uint32_t i = IndexOf(packet), n = 0; n < 64; ++n, i = (i + 1) & ((1u << IndexBits) - 1)) {
			const uint32_t v = m_job.index[i].load(std::memory_order_acquire);
			if (v == 0) return nullptr;
			const Slot& s = m_job.slots[v - 1];
			if (s.packet == packet) return &s;
		}
		return nullptr;
	}
	[[nodiscard]] const uint32_t* Pool() const noexcept { return m_job.pool.data(); }
	[[nodiscard]] bool            Active() const noexcept { return m_active; }

	// (trabajador) espacio para un draw; Publish lo deja visible.
	Slot* NewSlot(uint32_t pool_words, uint32_t*& pool_out) {
		if (m_job.used_slots >= SlotCount || m_job.used_pool + pool_words > PoolWords) return nullptr;
		Slot* s  = &m_job.slots[m_job.used_slots];
		pool_out = m_job.pool.data() + m_job.used_pool;
		return s;
	}
	[[nodiscard]] uint32_t PoolAt(const uint32_t* p) const noexcept { return static_cast<uint32_t>(p - m_job.pool.data()); }
	void Publish(Slot* s, uint32_t pool_words) {
		const uint32_t slot = m_job.used_slots++;
		m_job.used_pool += pool_words;
		for (uint32_t i = IndexOf(s->packet), n = 0; n < 64; ++n, i = (i + 1) & ((1u << IndexBits) - 1)) {
			if (m_job.index[i].load(std::memory_order_relaxed) == 0) {
				m_job.index[i].store(slot + 1, std::memory_order_release);
				return;
			}
		}
	}
	[[nodiscard]] bool Cancelled() const noexcept { return m_job.cancel.load(std::memory_order_relaxed) != 0; }

private:
	void Run();
	Libs::Graphics::RenderContext*                     m_r = nullptr;
	std::unique_ptr<Libs::Graphics::CommandProcessor> m_pass; // la pasada: el render le copia su estado al empezar la DCB
	Libs::Graphics::Speculation*                      m_shadow = nullptr; // (ejecutores y ranura del hilo, como tej)
	Job                                               m_job;
	std::thread                                       m_thread;
	std::atomic<uint64_t>                             m_wake {0};
	bool                                              m_active = false; // (render) una DCB dada y no acabada
};

inline Worker* g_worker = nullptr; // (creado por el render en el primer Begin)

// (render) Ventana B (consume) o A (solo prepara). Sin KYTY_PREP_AB: siempre B.
inline bool g_window_b = true;

// (render, en cada FrameBoundary) cuenta fotogramas y cada 5 s imprime la linea.
inline void OnFrame() {
	if (!g_mode) return;
	static uint64_t start = 0, frames = 0;
	++frames;
	++g_r.c[g_window_b ? RFramesB : RFramesA];
	const uint64_t now = NowNs();
	if (start == 0) start = now;
	if (now - start < 5'000'000'000ull) return;
	const double f   = static_cast<double>(std::max<uint64_t>(frames, 1));
	const double ms  = 1e-6;
	auto&        r   = g_r.c;
	uint64_t     w[WCount_];
	for (uint32_t i = 0; i < WCount_; ++i) w[i] = g_w.c[i].exchange(0, std::memory_order_relaxed);
	const double draws  = static_cast<double>(std::max<uint64_t>(r[RDraws], 1));
	std::printf("[prep-mt] %s%.0f fot: render draws de tabla %.0f/fot, servidos preparados %.1f%%, no listos %.1f%%, "
	            "no preparados %.1f%%, rehechos por invalidacion %.1f%% (par %.0f, user data %.0f, epocas %.0f, escritura %.0f, "
	            "vigilada %.0f)/fot | render: consumir %.3f ms/fot, empezar DCB %.3f ms/fot, acabar DCB %.3f ms/fot "
	            "(esperas %.1f/fot)\n",
	            g_ab ? (g_window_b ? "[B consume] " : "[A no consume] ") : "", f, r[RDraws] / f, 100.0 * r[RServed] / draws,
	            100.0 * r[RNotReady] / draws, 100.0 * r[RRefused] / draws,
	            100.0 * (r[RInvPair] + r[RInvUd] + r[RInvEpoch] + r[RInvWrite] + r[RInvWatched]) / draws, r[RInvPair] / f,
	            r[RInvUd] / f, r[RInvEpoch] / f, r[RInvWrite] / f, r[RInvWatched] / f, r[RConsumeNs] * ms / f,
	            r[RBeginNs] * ms / f, r[REndNs] * ms / f, r[REndWaits] / f);
	std::printf("[prep-mt] trabajador: DCB %.1f/fot, draws vistos %.0f/fot, preparados %.0f/fot; no: sin par %.0f, par no listo "
	            "%.0f, no plano/indirecto %.0f, pagina vigilada %.0f, sin mapear %.0f, >%u paginas %.0f, lleno %.0f; paradas en "
	            "WAIT_REG_MEM %.1f/fot, canceladas %.1f/fot | tiempo trabajador %.3f ms/fot (evaluar %.3f)\n",
	            w[WJobs] / f, w[WDraws] / f, w[WPrepared] / f, w[WNoPair] / f, w[WPairState] / f, w[WNotFlat] / f,
	            w[WWatched] / f, w[WUnmapped] / f, MaxPages, w[WManyPages] / f, w[WFull] / f, w[WWaitStop] / f,
	            w[WCancel] / f, w[WPassNs] * ms / f, w[WEvalNs] * ms / f);
	if (g_verify)
		std::printf("[prep-mt] VERIFICA: comparados %llu, diferencias %llu (deben ser 0)\n",
		            static_cast<unsigned long long>(r[RVerified]), static_cast<unsigned long long>(r[RVerifyDiff]));
	if (g_ab && r[RFramesA] != 0 && r[RFramesB] != 0)
		std::printf("[prep-mt] A/B acumulado: render en Process A %.3f ms/fot (%llu fot) | B %.3f ms/fot (%llu fot) | B-A %.3f ms\n",
		            r[RProcessNsA] * ms / r[RFramesA], static_cast<unsigned long long>(r[RFramesA]),
		            r[RProcessNsB] * ms / r[RFramesB], static_cast<unsigned long long>(r[RFramesB]),
		            r[RProcessNsB] * ms / r[RFramesB] - r[RProcessNsA] * ms / r[RFramesA]);
	else
		std::printf("[prep-mt] render en Process %.3f ms/fot\n", (r[RProcessNsA] + r[RProcessNsB]) * ms / f);
	std::fflush(stdout);
	// (Lo de la ventana se pone a 0; el A/B y la verificacion se acumulan toda la partida.)
	for (uint32_t k: {RDraws, RServed, RNotReady, RRefused, RInvPair, RInvUd, RInvEpoch, RInvWrite, RInvWatched, RBeginNs,
	                  REndNs, RConsumeNs, REndWaits})
		r[k] = 0;
	if (!g_ab) r[RProcessNsA] = r[RProcessNsB] = r[RFramesA] = r[RFramesB] = 0;
	start  = now;
	frames = 0;
	if (g_ab) g_window_b = !g_window_b;
}

// (render) tiempo de GuestGpu::Process de una entrega.
struct ProcessTimer {
	uint64_t t0;
	ProcessTimer(): t0(g_mode ? NowNs() : 0) {}
	~ProcessTimer() {
		if (t0 != 0) g_r.c[g_window_b ? RProcessNsB : RProcessNsA] += NowNs() - t0;
	}
};

} // namespace PrepMt
