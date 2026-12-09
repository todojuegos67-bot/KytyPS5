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
	} else {
		what = T("Shaders listos");
		done = total = 1;
	}
	const float frac = total == 0 ? 0.0f : std::clamp(static_cast<float>(done) / static_cast<float>(total), 0.0f, 1.0f);

	ImDrawList* dl    = ImGui::GetForegroundDrawList();
	const float scale = std::max(1.0f, height / 1080.0f);
	const float x0 = width * 0.06f, x1 = width * 0.94f;
	const float y1 = height - 48.0f * scale, y0 = y1 - 10.0f * scale;
	dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), Port::Style::Col(Port::Style::kSteelDark, 0.85f));
	dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + (x1 - x0) * frac, y1), Port::Style::Col(Port::Style::kAmber));
	dl->AddRectFilled(ImVec2(x0, y1), ImVec2(x0 + (x1 - x0) * frac, y1 + 2.0f * scale), Port::Style::Col(Port::Style::kRed));

	char line[256];
	if (total > 1) {
		std::snprintf(line, sizeof(line), "%s  %u / %u  (%d %%)", what, done, total, static_cast<int>(frac * 100.0f));
	} else {
		std::snprintf(line, sizeof(line), "%s", what);
	}
	ImFont*     font = ImGui::GetFont();
	const float fs   = ImGui::GetFontSize() * 1.4f * scale;
	dl->AddText(font, fs, ImVec2(x0, y0 - fs - 6.0f * scale), Port::Style::Col(Port::Style::kText), line);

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
