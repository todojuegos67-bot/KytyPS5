// (lanzador-fx4) Off-line look at the launcher's letters: the same lines drawn with ImGui's own loader (as before) and with
// ds-letra.h, 1:1, on the menu's colours. letras <fonts dir> <cinzel.ttf> <out.ppm> [percent]
#include "port/ds-letra.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
struct Line { int font; float px; const char* t; unsigned char c[3]; };
int main(int argc, char** argv) {
	const float k = argc > 4 ? std::atof(argv[4]) / 100.0f : 1.0f;
	const Line  L[] = {{0, 18, "Resolución  Reescalado  Preset DLSS  Nitidez  Texturas: nítidas", {255, 252, 247}},
	                   {0, 18, "Escritorio (1440p)   DLSS Calidad   Übergröße  Ação  français  0123456789", {237, 230, 212}},
	                   {1, 16, "Saltar intro y vídeos de inicio: Sí   Añadir a Steam   Opciones", {237, 230, 212}},
	                   {1, 14, "Version instalada: DemonsSoulsPC   Fork: todojuegos67   Juego 01.007.000", {220, 214, 200}},
	                   {1, 12.5f, "Modo rendimiento - quedan unos 10 min (retomada desde el 38 %)", {204, 176, 122}},
	                   {2, 13, "Opciones dentro del juego   Modo ventana   Cuenta y amigos", {252, 246, 232}},
	                   {2, 20, "CALIDAD GRÁFICA   Frame Generation   Randomizer", {204, 176, 122}},
	                   {2, 32, "JUGAR   Trofeos 10 / 38", {218, 206, 178}}};
	const std::string dir = argv[1];
	std::ifstream     in(argv[2], std::ios::binary);
	std::string       cz((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	ImGui::CreateContext();
	auto& io = ImGui::GetIO();
	io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	ImFont* f[2][3];
	for (int m = 0; m < 2; m++)
		for (int i = 0; i < 3; i++) {
			ImFontConfig cfg;
			cfg.OversampleH = cfg.OversampleV = 1;
			cfg.PixelSnapH = true;
			if (m == 1) cfg.FontLoader = Port::Letra::Loader();
			else cfg.RasterizerMultiply = i == 2 ? 1.08f : 1.15f;
			if (i == 2) cfg.GlyphExtraAdvanceX = 2.0f, cfg.FontDataOwnedByAtlas = false;
			f[m][i] = i == 2 ? io.Fonts->AddFontFromMemoryTTF(cz.data(), (int)cz.size(), 0, &cfg) : io.Fonts->AddFontFromFileTTF((dir + (i == 0 ? "/segoeui.ttf" : "/seguisb.ttf")).c_str(), 0, &cfg);
		}
	io.DisplaySize = {100, 100};
	ImGui::NewFrame();
	const int W = (int)(620 * k * 1.0f) + 40;
	int       H = 10;
	for (const Line& l: L) H += 2 * ((int)std::round(l.px * k) + 4) + 10;
	std::vector<unsigned char> px((size_t)W * H * 3);
	for (int i = 0; i < W * H; i++) px[i * 3] = 24, px[i * 3 + 1] = 26, px[i * 3 + 2] = 34;
	int y = 8;
	for (const Line& l: L) {
		const float s = std::round(l.px * k);
		for (int m = 0; m < 2; m++) {
			ImFontBaked* b = f[m][l.font]->GetFontBaked(s, 1.0f);
			float        x = 8;
			for (const char* p = l.t; *p;) {
				unsigned int c = 0;
				p += ImTextCharFromUtf8(&c, p, nullptr);
				const ImFontGlyph* g = b->FindGlyph((ImWchar)c);
				auto*              t = io.Fonts->TexData;
				const int          u = (int)std::lround(g->U0 * t->Width), v = (int)std::lround(g->V0 * t->Height), w = (int)std::lround(g->X1 - g->X0), h = (int)std::lround(g->Y1 - g->Y0);
				if (g->Visible)
					for (int j = 0; j < h; j++)
						for (int i = 0; i < w; i++) {
							const int X = (int)(x + g->X0) + i, Y = (int)(y + g->Y0) + j;
							if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
							const int a = ((unsigned char*)t->GetPixelsAt(u + i, v + j))[t->BytesPerPixel - 1];
							for (int q = 0; q < 3; q++) {
								auto& d = px[((size_t)Y * W + X) * 3 + q];
								d       = (unsigned char)(d + (l.c[q] - d) * a / 255);
							}
						}
				x += g->AdvanceX;
			}
			y += (int)s + 4;
		}
		y += 10;
	}
	std::FILE* o = std::fopen(argv[3], "wb");
	std::fprintf(o, "P6 %d %d 255\n", W, H);
	std::fwrite(px.data(), 1, px.size(), o);
	std::fclose(o);
}
