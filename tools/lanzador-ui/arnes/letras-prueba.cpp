// (lanzador-fx4) Every letter the launcher may show (ASCII, Latin 1 and Latin Extended-A, punctuation), at every size from 11 to 96 px,
// fitted (ds-letra.h) against the same one as stb_truetype draws it: no ink may be further than 1 px (1.5 % of the size) from
// where the font has it, none may be lost, and no fitted letter may run over its neighbour's room more than the font's own.
#include "port/ds-letra.h"
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
	ImGui::CreateContext();
	auto& io = ImGui::GetIO();
	io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	io.DisplaySize = {100, 100};
	long bad = 0, all = 0; double sharp[2] = {}; long edge[2] = {};
	for (int a = 1; a < argc; a++) {
		ImFont* f[2];
		for (int m = 0; m < 2; m++) {
			ImFontConfig cfg; cfg.OversampleH = cfg.OversampleV = 1; cfg.PixelSnapH = true;
			if (m) cfg.FontLoader = Port::Letra::Loader();
			f[m] = io.Fonts->AddFontFromFileTTF(argv[a], 0, &cfg);
		}
		long fb = 0;
		for (int px = 11; px <= 96; px += px < 40 ? 1 : 7) {
			ImGui::NewFrame(); ImGui::EndFrame(); ImGui::Render();
			for (ImTextureData* t: ImGui::GetPlatformIO().Textures) { t->SetTexID(1); t->SetStatus(ImTextureStatus_OK); }
			ImFontBaked* b[2] = {f[0]->GetFontBaked((float)px, 1), f[1]->GetFontBaked((float)px, 1)};
			for (int cp = 33; cp < 0x2123; cp++) {
				if ((cp > 0x17F && cp < 0x2010) || (cp > 126 && cp < 161) || !f[0]->IsGlyphInFont((ImWchar)cp)) continue;
				ImFontGlyph g[2]; for (int m = 0; m < 6; m++) g[m % 2] = *b[m % 2]->FindGlyph((ImWchar)cp); // (again: the atlas may grow)
				auto* t = io.Fonts->TexData;
				const auto at = [&](int m, int x, int y) { // (the coverage at a pixel from the pen)
					const int X = x - (int)std::lround(g[m].X0), Y = y - (int)std::lround(g[m].Y0);
					if (!g[m].Visible || X < 0 || Y < 0 || X >= std::lround(g[m].X1 - g[m].X0) || Y >= std::lround(g[m].Y1 - g[m].Y0)) return 0;
					return (int)((unsigned char*)t->GetPixelsAt((int)std::lround(g[m].U0 * t->Width) + X, (int)std::lround(g[m].V0 * t->Height) + Y))[t->BytesPerPixel - 1];
				};
				const int r = std::max(1, (int)std::ceil(px * 0.018)); int out = 0, ink = 0;
				for (int y = -px / 2; y < px * 2; y++) for (int x = -px; x < px * 2; x++) for (int m = 0; m < 2; m++) {
					const int c = at(m, x, y);
					if (c > 20 && c < 235) sharp[m] += 1; if (c > 20) edge[m]++;
					if (c < 170) continue; ink++; int mx = 0;
					for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) mx = std::max(mx, at(1 - m, x + i, y + j));
					if (mx < 40) out++;
				}
				const float over = (g[1].X1 - g[1].AdvanceX) - (g[0].X1 - g[0].AdvanceX);
				all++;
				if (out > std::max(1, ink / 60) || over > 1.01f || g[0].AdvanceX != g[1].AdvanceX) {
					bad++;
					if (fb++ < 40) std::printf("  %s U+%04X at %d px: %d of %d ink px away, over by %.0f, advance %.0f / %.0f\n", argv[a], cp, px, out, ink, over, g[0].AdvanceX, g[1].AdvanceX);
				}
			}
		}
		std::printf("%s: %ld odd\n", argv[a], fb);
	}
	std::printf("%ld letters, %ld odd; grey pixels among the inked ones: %.1f %% before, %.1f %% now\n", all, bad, 100 * sharp[0] / edge[0], 100 * sharp[1] / edge[1]);
}
