// Marvel's Wolverine PC port: the shader preparation's progress bar on the loading screen. Frank v0.5.1 already
// prepares the shaders at start (ProgramCache::StartPrecompile + the pipeline warm-up, ShaderPrecompileProgress);
// this panel replaces its English one with the port's look and language (PortHooks::replaces_precompile_panel).
// The keys stay Frank's (window.cpp PrecompileSkipInput): Esc offers to skip, Y / Intro skips, N keeps preparing.
#include "graphics/host_gpu/renderer/pipeline/shaderPrecompileProgress.h"
#include "port-wolv/wv-i18n.h"
#include "port-wolv/wv-port.h"
#include "port-wolv/wv-style.h"

#include "imgui.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>

namespace Port::Precompile {

using I18n::T;

void DrawPanel(float width, float height) {
	const auto& p = Libs::Graphics::GetShaderPrecompileProgress();
	const char* what  = nullptr;
	uint32_t    done  = 0, total = 0;
	if (p.importing.load(std::memory_order_relaxed)) {
		what  = p.reading_game.load(std::memory_order_relaxed) ? T("Buscando los shaders en los archivos del juego")
		                                                         : T("Leyendo la caché de shaders");
		done  = p.import_done.load(std::memory_order_relaxed);
		total = p.import_total.load(std::memory_order_relaxed);
	} else if (p.active.load(std::memory_order_relaxed)) {
		what  = T("Preparando shaders");
		done  = p.done.load(std::memory_order_relaxed);
		total = p.total.load(std::memory_order_relaxed);
	} else if (p.pipelines_active.load(std::memory_order_relaxed)) {
		what  = T("Preparando pipelines");
		done  = p.pipelines_done.load(std::memory_order_relaxed);
		total = p.pipelines_total.load(std::memory_order_relaxed);
	} else if (p.gpl_warm_active.load(std::memory_order_relaxed)) {
		what  = T("Preparando pipelines");
		done  = p.gpl_warm_done.load(std::memory_order_relaxed);
		total = p.gpl_warm_total.load(std::memory_order_relaxed);
	} else if (p.gpl_preload_active.load(std::memory_order_relaxed) && !p.startup_wait_done.load(std::memory_order_relaxed)) {
		what  = T("Preparando pipelines");
		done  = p.gpl_preload_done.load(std::memory_order_relaxed);
		total = p.gpl_preload_total.load(std::memory_order_relaxed);
	} else {
		what = T("Shaders listos");
		done = total = 1;
	}
	const float frac = total == 0 ? 0.0f : std::clamp(static_cast<float>(done) / static_cast<float>(total), 0.0f, 1.0f);

	// (barra-verde) A green bar that fills smoothly (eased toward the real fraction, never back while the same phase
	// runs), a moving shine on it and the percentage in big digits on its right. Same place as before.
	static float       shown      = 0.0f;
	static const char* last_what  = nullptr;
	static double      last_t     = ImGui::GetTime();
	const double       now_t      = ImGui::GetTime();
	const float        dt         = static_cast<float>(std::clamp(now_t - last_t, 0.0, 0.1));
	last_t                        = now_t;
	if (what != last_what) {
		last_what = what;
		if (frac < shown) shown = 0.0f; // a new phase starts over
	}
	shown += (frac - shown) * std::min(1.0f, dt * 6.0f);
	if (frac >= 1.0f && shown > 0.995f) shown = 1.0f;

	ImDrawList* dl    = ImGui::GetForegroundDrawList();
	const float scale = std::max(1.0f, height / 1080.0f);
	const float x0 = width * 0.06f, x1 = width * 0.94f;
	const float y1 = height - 48.0f * scale, y0 = y1 - 12.0f * scale;
	const float xf = x0 + (x1 - x0) * shown;
	const ImU32 g_dark = IM_COL32(22, 120, 52, 255), g_lite = IM_COL32(88, 222, 112, 255);
	dl->AddRectFilled(ImVec2(x0 - 2.0f * scale, y0 - 2.0f * scale), ImVec2(x1 + 2.0f * scale, y1 + 2.0f * scale), IM_COL32(0, 0, 0, 150), 3.0f * scale);
	dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), Port::Style::Col(Port::Style::kSteelDark, 0.85f), 2.0f * scale);
	if (xf > x0) {
		dl->AddRectFilledMultiColor(ImVec2(x0, y0), ImVec2(xf, y1), g_dark, g_lite, g_lite, g_dark);
		dl->AddRectFilled(ImVec2(x0, y0), ImVec2(xf, y0 + 3.0f * scale), IM_COL32(190, 255, 200, 90)); // top light
		// the shine running along the filled part
		const float run = static_cast<float>(std::fmod(now_t * 0.6, 1.0));
		const float sx  = x0 + (xf - x0) * run, sw = 60.0f * scale;
		dl->PushClipRect(ImVec2(x0, y0), ImVec2(xf, y1), true);
		dl->AddRectFilledMultiColor(ImVec2(sx - sw, y0), ImVec2(sx, y1), IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 80), IM_COL32(255, 255, 255, 80),
		                            IM_COL32(255, 255, 255, 0));
		dl->AddRectFilledMultiColor(ImVec2(sx, y0), ImVec2(sx + sw, y1), IM_COL32(255, 255, 255, 80), IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0),
		                            IM_COL32(255, 255, 255, 80));
		dl->PopClipRect();
		const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(now_t * 6.0));
		dl->AddCircleFilled(ImVec2(xf, (y0 + y1) * 0.5f), 7.0f * scale, IM_COL32(88, 222, 112, static_cast<int>(60 + 60 * pulse)));
	}

	char line[256];
	if (total > 1) {
		std::snprintf(line, sizeof(line), "%s  %u / %u", what, done, total);
	} else {
		std::snprintf(line, sizeof(line), "%s", what);
	}
	ImFont*     font = ImGui::GetFont();
	const float fs   = ImGui::GetFontSize() * 1.4f * scale;
	dl->AddText(font, fs, ImVec2(x0, y0 - fs - 6.0f * scale), Port::Style::Col(Port::Style::kText), line);
	char pct[16];
	std::snprintf(pct, sizeof(pct), "%d %%", static_cast<int>(shown * 100.0f + 0.5f));
	const float  pfs = fs * 1.5f;
	const ImVec2 psz = font->CalcTextSizeA(pfs, FLT_MAX, 0.0f, pct);
	dl->AddText(font, pfs, ImVec2(x1 - psz.x + 2.0f * scale, y1 + 6.0f * scale - 2.0f * scale + 2.0f * scale), IM_COL32(0, 0, 0, 160), pct);
	dl->AddText(font, pfs, ImVec2(x1 - psz.x, y1 + 6.0f * scale - 2.0f * scale), g_lite, pct);

	const int skip = p.skip_state.load(std::memory_order_relaxed);
	const char* hint = nullptr;
	if (skip == 1) {
		hint = T("¿Saltar y jugar ya? Y / Intro / Círculo: sí   N / Cuadrado / Esc: seguir preparando (puede haber tirones hasta que acabe)");
	} else if (p.skip_offered.load(std::memory_order_relaxed)) {
		hint = T("Esc: saltar la preparación");
	}
	if (hint != nullptr) {
		const ImVec2 sz = font->CalcTextSizeA(fs * 0.8f, FLT_MAX, 0.0f, hint);
		dl->AddText(font, fs * 0.8f, ImVec2(x1 - sz.x, y0 - fs * 0.8f - 6.0f * scale), Port::Style::Col(Port::Style::kAmber), hint);
	}
}

} // namespace Port::Precompile
