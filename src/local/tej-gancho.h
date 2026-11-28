#pragma once
// (tej-corte, KYTY_TEJ=4) Ganchos del emulador/port que graban trabajo no-draw ENTRE draws solo en el hilo de render
// (el trabajador no los replica: FrameGen HUD-less/composite/escena/particulas nativas, native-xpr/table store...).
// Who: etiqueta lo que se graba dentro (la sonda lo apunta en el detalle de VERIFICA) y, si es un gancho solo-render
// y cierra el rendering abierto (EndRendering real dentro), APRENDE ese rendering (vistas de sus attachments): TejCose::Try
// ya no cose un paquete que empiece en un rendering aprendido (al coser, la traduccion se salta y el gancho no correria).
// Coste: dos lecturas thread_local por gancho; el aprendizaje solo con KYTY_TEJ=4, en el hilo de render.
#include <cstdint>

#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderTarget.h"
#include "local/live-census.h"
#include "local/tej-coser-sonda.h"

namespace TejGancho {

inline constexpr uint32_t kN = 256;
inline uint64_t           g_keys[kN] {}; // (solo el hilo de render)
inline uint32_t           g_n       = 0;
inline uint64_t           g_learned = 0, g_full = 0, g_refused = 0;

[[nodiscard]] inline uint64_t Key(const Libs::Graphics::RenderState& s) noexcept {
	uint64_t h = 0xcbf29ce484222325ull ^ s.num_color_attachments;
	const auto mix = [&](uint64_t v) { h = (h ^ v) * 0x100000001b3ull; };
	for (uint32_t i = 0; i < s.num_color_attachments && i < s.color_attachments.size(); ++i)
		mix(reinterpret_cast<uint64_t>(static_cast<VkImageView>(s.color_attachments[i].image_view)));
	mix(reinterpret_cast<uint64_t>(static_cast<VkImageView>(s.depth_stencil_attachment.image_view)));
	mix((uint64_t {s.width} << 32u) | s.height);
	return h | 1u;
}
[[nodiscard]] inline bool Has(uint64_t k) noexcept {
	for (uint32_t i = 0; i < g_n; ++i)
		if (g_keys[i] == k) return true;
	return false;
}
// Lleno: no se puede recordar uno mas; TejCose lo trata como 'todo aprendido' (no cose nada) para no saltarse un gancho.
[[nodiscard]] inline bool Full() noexcept { return g_full != 0; }
inline void Learn(uint64_t k) noexcept {
	if (Has(k)) return;
	if (g_n >= kN) {
		++g_full;
		return;
	}
	g_keys[g_n++] = k, ++g_learned;
}

struct Who {
	const char* prev;
	bool        prev_port;
	bool        armed = false;
	uint32_t    ends0 = 0;
	uint64_t    key   = 0;
	Who(const char* what, const Libs::Graphics::CommandBuffer& cb, bool render_only) noexcept
	    : prev(TejCoser::t_who), prev_port(TejCoser::t_who_port) {
		TejCoser::t_who      = what;
		TejCoser::t_who_port = render_only;
		if (render_only && TejCoser::Wanted4() && LiveCensus::g_render && cb.IsRendering()) {
			armed = true;
			ends0 = TejCoser::t_ends;
			key   = Key(cb.CurrentRenderState());
		}
	}
	// (tej-ids) solo etiqueta (sin aprender): para caminos del emulador sin command buffer a mano
	explicit Who(const char* what) noexcept : prev(TejCoser::t_who), prev_port(TejCoser::t_who_port) {
		TejCoser::t_who = what, TejCoser::t_who_port = false;
	}
	~Who() {
		TejCoser::t_who = prev, TejCoser::t_who_port = prev_port;
		if (armed && TejCoser::t_ends != ends0) Learn(key);
	}
	Who(const Who&)            = delete;
	Who& operator=(const Who&) = delete;
};

} // namespace TejGancho
