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
	// Valido como secundario DENTRO del rendering que hereda: solo draws (y ClearAttachments).
	[[nodiscard]] bool SecondaryOk() const noexcept {
		return copies == 0 && barriers == 0 && begins == 0 && ends == 0 && execs == 0 && dispatches == 0;
	}
};

inline thread_local bool  t_on = false;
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
