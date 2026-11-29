#pragma once
// (tej-corte, KYTY_TEJ=4) Ganchos del emulador/port que graban trabajo no-draw ENTRE draws solo en el hilo de render
// (el trabajador no los replica: FrameGen HUD-less/composite/escena/particulas nativas, native-xpr/table store...).
// Who: etiqueta lo que se graba dentro (la sonda lo apunta en el detalle de VERIFICA) y, si es un gancho solo-render
// y cierra el rendering abierto (EndRendering real dentro), APRENDE ese rendering (vistas de sus attachments): TejCose::Try
// ya no cose un paquete que empiece en un rendering aprendido (al coser, la traduccion se salta y el gancho no correria).
// Coste: dos lecturas thread_local por gancho; el aprendizaje solo con KYTY_TEJ=4, en el hilo de render.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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


// (tej-gancho-pos, solo KYTY_TECHO=1) Candidato rechazado por gancho solo-render (MHook): el render lo traduce y aqui se
// mira DONDE cae el primer gancho solo-render dentro del paquete (draws antes / despues) y cual es. Decide si se puede
// coser por partes (antes del gancho y despues) con KeepMin draws en cada parte. Solo el hilo de render.
inline bool TechoOn() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TECHO");
		return v != nullptr && std::atoi(v) != 0;
	}();
	return on;
}
struct Pos {
	static constexpr uint32_t kNames = 8;
	bool        on = false;
	uint64_t    end_key = 0;
	uint32_t    total = 0, drawn = 0;
	const char* names[kNames] {};
	uint64_t    n[kNames + 1] {}, before[kNames + 1] {}, after[kNames + 1] {}, both4[kNames + 1] {}, before4[kNames + 1] {};
	uint64_t    armed = 0, none = 0, beyond = 0;
};
inline Pos g_pos;
// TejCose::Try al rechazar por MHook (el render esta en el primer draw del paquete).
inline void PosArm(uint64_t end_key, uint32_t draws) noexcept {
	if (!TechoOn()) return;
	auto& w = g_pos;
	if (w.on) ++w.none;
	w.on = true, w.end_key = end_key, w.total = draws, w.drawn = 1, ++w.armed;
}
// Tej::GpuDraw, al empezar cada draw PM4 del render.
inline void PosTick(uint64_t key) noexcept {
	auto& w = g_pos;
	if (!w.on) return;
	if (key >= w.end_key) w.on = false, ++w.none; // (el paquete acabo sin gancho solo-render)
	else ++w.drawn;
}
inline void PosHook(const char* what, uint32_t keep_min) noexcept {
	auto& w = g_pos;
	if (!w.on) return;
	w.on = false;
	uint32_t i = 0;
	for (; i < Pos::kNames; ++i) {
		if (w.names[i] == nullptr) w.names[i] = what;
		if (w.names[i] == what || (what != nullptr && std::strcmp(w.names[i], what) == 0)) break;
	}
	if (w.drawn > w.total) {
		++w.beyond;
		return;
	}
	const uint32_t b = w.drawn, a = w.total - w.drawn; // (+-1: el gancho puede ir antes o despues de su draw)
	++w.n[i], w.before[i] += b, w.after[i] += a;
	if (b >= keep_min) ++w.before4[i];
	if (b >= keep_min && a >= keep_min) ++w.both4[i];
}
inline void PosPrint(double f) {
	auto& w = g_pos;
	if (!TechoOn() || w.armed == 0) return;
	std::printf("[tej-gancho-pos] rechazados por gancho %.1f/fot, sin gancho dentro %.1f/fot, fuera de cuenta %.1f/fot |", w.armed / f,
	            w.none / f, w.beyond / f);
	for (uint32_t i = 0; i <= Pos::kNames; ++i)
		if (w.n[i] != 0)
			std::printf(" %s: %.1f/fot, draws antes %.1f despues %.1f (medias), antes>=KeepMin %.0f %%, las dos partes>=KeepMin %.0f %% |",
			            i < Pos::kNames && w.names[i] != nullptr ? w.names[i] : "otro", w.n[i] / f,
			            static_cast<double>(w.before[i]) / w.n[i], static_cast<double>(w.after[i]) / w.n[i],
			            100.0 * w.before4[i] / w.n[i], 100.0 * w.both4[i] / w.n[i]);
	std::printf("\n");
	const char* names[Pos::kNames];
	std::memcpy(names, w.names, sizeof(names));
	w = {};
	std::memcpy(w.names, names, sizeof(names));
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
		if (render_only && g_pos.on && LiveCensus::g_render) PosHook(what, 4);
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
