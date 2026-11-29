#pragma once
// (tej-coser etapa 1, KYTY_TEJ=3) Sonda de llamadas Vulkan por hilo: hash de la secuencia de comandos de TRABAJO
// (draw, dispatch, copias, limpiezas, barreras, comienzos/fines de rendering, ExecuteCommands) con sus argumentos
// escalares de 32 bits (cuentas, primeros indices, desplazamientos de vertice, dimensiones de dispatch...). Sin handles
// ni VkDeviceSize: el trabajador usa sus propios anillos/sets, la secuencia de trabajo y sus cuentas deben ser iguales.
// Los binds y el estado dinamico no entran (el render los reutiliza/elide de otra forma: no cambian lo que se dibuja si
// la secuencia de trabajo y el estado de registros coinciden, eso ya lo valida F1d).
// Coste apagado: una lectura de un thread_local por comando (t_on). Solo se enciende en paquetes que se miden.
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>

namespace TejCoser {

// Clases (las pone el generador de vulkan-recording por nombre).
enum Cls : uint32_t {
	CDraw = 1,     // draw / ClearAttachments (validos dentro de un rendering, en un secundario)
	CCopy = 2,     // copias, rellenos, limpiezas de imagen, blit, resolve, UpdateBuffer: NO validos dentro de un rendering
	CBarrier = 3,  // barreras: no se permiten dentro del paquete secundario
	CBegin = 4,    // vkCmdBeginRendering
	CEnd = 5,      // vkCmdEndRendering
	CExec = 6,     // vkCmdExecuteCommands
	CStamp = 7,    // timestamps (diagnostico: fuera del hash)
	CDispatch = 8, // dispatch: no valido dentro de un rendering
};

struct Probe {
	uint64_t hash = 0xcbf29ce484222325ull;
	uint32_t draws = 0, copies = 0, barriers = 0, begins = 0, ends = 0, execs = 0, dispatches = 0, calls = 0;
	// (tej-coser diag) Desglose para saber QUE escalar difiere cuando el hash no coincide con los mismos draws:
	// seq = llamadas no-draw (id+escalares+posicion en draws), ids = secuencia de ids de draw, arg[k] = k-esimo escalar
	// de cada vkCmdDraw*, rel[k] = el mismo relativo al primer valor del paquete (igual rel y distinto arg = desplazamiento
	// constante: anillo propio del trabajador, equivalente al remapear), clr = escalares de ClearAttachments.
	static constexpr uint32_t kArgs = 5;
	uint64_t seq = 0, ids = 0, clr = 0, arg[kArgs] {}, rel[kArgs] {};
	uint64_t base[kArgs] {};
	bool     based = false;
	// (tej-cose B2) Posicion del trabajo no-draw respecto a los draws: nd = llamadas no-draw (barrera/copia/Begin/End/
	// Exec/dispatch); lead = las de antes del primer vkCmdDraw; at_last = nd al grabar el ultimo vkCmdDraw. Dentro (entre
	// draws) = at_last - lead; cola (despues del ultimo draw) = nd - at_last. Primera llamada de antes del primer draw y
	// primera de despues de algun draw (con los draws que llevaba): el detalle del motivo.
	uint32_t nd = 0, lead = 0, at_last = 0, lead_id = 0, post_id = 0, post_draws = 0;
	// (tej-corte) Quien grabo la primera de antes/despues (gancho que la envolvio: t_who; null = traduccion normal) y
	// cuantas no-draw (sin BeginRendering: siempre consecuencia de un End) NO eran de un gancho solo-render del port.
	const char* lead_who = nullptr;
	const char* post_who = nullptr;
	uint32_t    ndo = 0, ndo_at_last = 0;
	// (tej-end) Pila (direcciones del exe como en el .map: 0x140000000 + rva) de la primera no-draw entre draws sin gancho
	// (solo el hilo de render, t_stack) y si el BeginRendering siguiente a un End entre draws volvio al MISMO rendering
	// (-1 no hubo, 0 otro, 1 el mismo: End/Begin sin trabajo = cierre espureo del render).
	static constexpr uint32_t kStack = 6;
	uint64_t    post_stack[kStack] {};
	uint32_t    post_n     = 0;
	int         begin_same = -1;
	// (tej-mismo) no-draw de ganchos solo-render; Ends sin gancho que un Begin al MISMO rendering (sin clear) deshizo
	uint32_t    nd_port = 0, ends_open = 0, ndo_same = 0;
	uint32_t    trips = 0, trips_at_last = 0; // (tej-barrera) End+barrera+Begin mismo rendering sin gancho (2 ndo cada uno)
	// (tej-ids) las primeras no-draw despues de algun draw: id del vkCmd, gancho que la envolvio y draws que llevaba
	static constexpr uint32_t kIds = 10;
	uint32_t    ids_n = 0, ids_id[kIds] {}, ids_draws[kIds] {};
	const char* ids_who[kIds] {};
	[[nodiscard]] uint32_t Inner() const noexcept { return at_last > lead ? at_last - lead : 0; }
	[[nodiscard]] uint32_t Tail() const noexcept { return nd > at_last ? nd - at_last : 0; }
	// El render la hace EN ORDEN si se reproduce la lista: nada antes del primer draw ni entre draws (la cola, despues del
	// ultimo draw del paquete, la graba el render por su camino despues de la lista: mismo orden).
	[[nodiscard]] bool InOrderOk() const noexcept { return draws == 0 ? nd == 0 : lead == 0 && Inner() == 0; }
	// Valido como secundario DENTRO del rendering que hereda: solo draws (y ClearAttachments).
	[[nodiscard]] bool SecondaryOk() const noexcept {
		return copies == 0 && barriers == 0 && begins == 0 && ends == 0 && execs == 0 && dispatches == 0;
	}
};

inline thread_local bool  t_on = false;
// (tej-corte) Gancho del emulador/port que esta grabando ahora (TejGancho::Who); t_who_port: es un gancho que SOLO hace
// el hilo de render (el trabajador no lo replica). t_ends: EndRendering reales de este hilo (CommandBuffer::EndRendering).
inline thread_local const char* t_who      = nullptr;
inline thread_local bool        t_who_port = false;
inline thread_local uint32_t    t_ends     = 0;
// (tej-end) solo el hilo de render captura pilas; clave del ultimo rendering cerrado y si el Begin en curso lo repite
inline thread_local bool        t_stack      = false;
inline thread_local uint64_t    t_end_key    = 0;
inline thread_local bool        t_begin_same = false;
// (tej-barrera) End -> barrera -> Begin del MISMO rendering por la traduccion normal (no gancho) en el hilo de render (log
// 20261129-193355-498: tras 8 de 28 draws; VERIFICA apagaba): el rendering se aprende como los de gancho (TejGancho) y
// TejCose::Try deja de coser paquetes que empiecen en el (al coser, esa barrera no se grabaria). Pendientes hasta Try.
inline thread_local uint32_t t_eb = 0; // 0 nada, 1 End sin gancho, 2 End + barrera
inline thread_local uint64_t t_bar_keys[8] {};
inline thread_local uint32_t t_bar_n = 0;
inline std::atomic<uint64_t> g_bar_seen {0};
#if defined(_WIN32)
extern "C" __declspec(dllimport) unsigned short __stdcall RtlCaptureStackBackTrace(unsigned long, unsigned long, void**, unsigned long*);
extern "C" char __ImageBase;
#endif
[[gnu::noinline]] inline uint32_t CaptureStack(uint64_t* out, uint32_t n) noexcept {
#if defined(_WIN32)
	void*          f[8] {};
	const uint32_t c    = RtlCaptureStackBackTrace(2, n < 8 ? n : 8, f, nullptr);
	const auto     base = reinterpret_cast<uint64_t>(&__ImageBase);
	for (uint32_t i = 0; i < c; ++i) {
		const auto a = reinterpret_cast<uint64_t>(f[i]);
		out[i]       = a >= base && a < base + 0x8000000 ? a - base + 0x140000000ull : a;
	}
	return c;
#else
	(void)out, (void)n;
	return 0;
#endif
}
// (tej-cose B2) Hubo trabajo no-draw (vkCmd no-draw, hueco, dispatch, marca) desde el ultimo draw PM4 del trabajador.
inline thread_local bool  t_nd_event = false;
inline thread_local Probe t_probe;
inline std::atomic<bool>  g_installed {false}; // (la sonda solo existe con KYTY_LOCAL_VULKAN_RECORDING: Install)

[[nodiscard]] constexpr uint32_t Id(const char* s) noexcept {
	uint32_t h = 2166136261u;
	for (; *s != 0; ++s) h = (h ^ static_cast<uint8_t>(*s)) * 16777619u;
	return h;
}
[[nodiscard]] inline uint64_t Mix(uint64_t h, uint64_t v) noexcept {
	h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
	return h * 0x100000001b3ull;
}

[[gnu::noinline]] inline void Call(uint32_t id, uint32_t cls, std::initializer_list<uint64_t> scalars) noexcept {
	auto& p = t_probe;
	++p.calls;
	if (cls == CDraw) {
		if (p.draws == 0) p.lead = p.nd;
		p.at_last = p.nd, p.ndo_at_last = p.ndo, p.trips_at_last = p.trips;
	} else if (cls != CStamp) {
		++p.nd;
		if (t_stack && !t_who_port) { // (tej-barrera, solo el hilo de render)
			if (cls == CEnd) t_eb = 1;
			else if (cls == CBarrier && t_eb != 0) t_eb = 2;
			else {
				if (cls == CBegin && t_eb == 2 && t_begin_same && t_end_key != 0) {
					if (t_bar_n < 8) t_bar_keys[t_bar_n++] = t_end_key;
					++p.trips;
					g_bar_seen.fetch_add(1, std::memory_order_relaxed);
				}
				t_eb = 0;
			}
		}
		if (t_who_port) ++p.nd_port;
		if (p.draws != 0 && p.ids_n < Probe::kIds) p.ids_id[p.ids_n] = id, p.ids_who[p.ids_n] = t_who, p.ids_draws[p.ids_n++] = p.draws;
		if (!t_who_port && cls != CBegin) ++p.ndo;
		if (!t_who_port && cls == CEnd) ++p.ends_open;
		else if (cls == CBegin && p.ends_open != 0 && t_begin_same && !t_who_port) --p.ends_open, --p.ndo, ++p.ndo_same;
		else if (cls != CBegin) p.ends_open = 0; // (trabajo entre End y Begin: ya no es un par vacio)
		t_nd_event = true; // (tej-cose B2: el trabajador corta el paquete en el draw siguiente)
		if (p.draws == 0 && p.lead_id == 0) p.lead_id = id, p.lead_who = t_who;
		if (p.draws != 0 && p.post_id == 0) {
			p.post_id = id, p.post_draws = p.draws, p.post_who = t_who;
			if (t_who == nullptr && t_stack) p.post_n = CaptureStack(p.post_stack, Probe::kStack);
		}
		if (cls == CBegin && p.draws != 0 && p.post_id != 0 && p.begin_same < 0) p.begin_same = t_begin_same ? 1 : 0;
	}
	switch (cls) {
		case CDraw: ++p.draws; break;
		case CCopy: ++p.copies; break;
		case CBarrier: ++p.barriers; break;
		case CBegin: ++p.begins; break;
		case CEnd: ++p.ends; break;
		case CExec: ++p.execs; break;
		case CDispatch: ++p.dispatches; break;
		default: return; // (CStamp: fuera del hash)
	}
	p.hash = Mix(p.hash, id);
	for (const auto v: scalars) p.hash = Mix(p.hash, v);
	if (cls != CDraw) {
		p.seq = Mix(Mix(p.seq, id), p.draws);
		for (const auto v: scalars) p.seq = Mix(p.seq, v);
		return;
	}
	p.ids = Mix(p.ids, id);
	constexpr uint32_t kClear = Id("vkCmdClearAttachments");
	if (id == kClear) {
		for (const auto v: scalars) p.clr = Mix(p.clr, v);
		return;
	}
	// vkCmdDraw no tiene vertexOffset: se normaliza a (count, instances, first, 0, firstInstance) como DrawIndexed.
	uint64_t a[Probe::kArgs] {};
	uint32_t i = 0;
	const bool indexed = scalars.size() >= 5;
	for (const auto v: scalars) {
		if (!indexed && i == 3) a[i++] = 0;
		if (i < Probe::kArgs) a[i++] = v;
	}
	if (!p.based) {
		for (uint32_t k = 0; k < Probe::kArgs; ++k) p.base[k] = a[k];
		p.based = true;
	}
	for (uint32_t k = 0; k < Probe::kArgs; ++k) {
		p.arg[k] = Mix(p.arg[k], a[k]);
		p.rel[k] = Mix(p.rel[k], static_cast<uint32_t>(a[k] - p.base[k]));
	}
}

// (tej-cose B2) Nombre de una llamada no-draw por su Id (detalle de VERIFICA).
[[nodiscard]] inline const char* NdName(uint32_t id) noexcept {
	static constexpr const char* names[] = {
	    "vkCmdPipelineBarrier", "vkCmdPipelineBarrier2", "vkCmdBeginRendering", "vkCmdEndRendering", "vkCmdBeginRenderPass",
	    "vkCmdBeginRenderPass2", "vkCmdEndRenderPass", "vkCmdEndRenderPass2", "vkCmdCopyBuffer", "vkCmdCopyBuffer2",
	    "vkCmdCopyImage", "vkCmdCopyImage2", "vkCmdCopyBufferToImage", "vkCmdCopyBufferToImage2", "vkCmdCopyImageToBuffer",
	    "vkCmdCopyImageToBuffer2", "vkCmdFillBuffer", "vkCmdUpdateBuffer", "vkCmdClearColorImage",
	    "vkCmdClearDepthStencilImage", "vkCmdBlitImage", "vkCmdBlitImage2", "vkCmdResolveImage", "vkCmdResolveImage2",
	    "vkCmdDispatch", "vkCmdDispatchIndirect", "vkCmdDispatchBase", "vkCmdExecuteCommands"};
	for (const char* n: names)
		if (Id(n) == id) return n;
	return id == 0 ? "-" : "otra";
}

inline void Start() noexcept {
	t_probe = {};
	t_on    = g_installed.load(std::memory_order_relaxed);
}
[[nodiscard]] inline Probe Stop() noexcept {
	t_on = false;
	return t_probe;
}

// KYTY_TEJ=3 (lo lee tambien vulkanWindow.cpp para maintenance7, antes que tej.h). (tej-cose) KYTY_TEJ=4 = PASO B: coser
// de verdad (tej-cose.h); usa la misma captura que 3.
[[nodiscard]] inline int WantedMode() noexcept {
	static const int w = [] {
		const char* v = std::getenv("KYTY_TEJ");
		const int   m = v != nullptr ? std::atoi(v) : 0;
		return m == 3 || m == 4 ? m : 0;
	}();
	return w;
}
[[nodiscard]] inline bool Wanted() noexcept { return WantedMode() != 0; }
[[nodiscard]] inline bool Wanted4() noexcept { return WantedMode() == 4; }
// maintenance7 (renderingContentsInline: draws propios y secundarios en el mismo rendering) activado en el dispositivo.
inline std::atomic<bool> g_m7 {false};

} // namespace TejCoser
