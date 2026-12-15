// Simulacion del detector de glitches (glitchCore.h, el mismo codigo que el emulador) con imagenes
// sinteticas 320x180 tipo juego: texturas, vineta, bloom, noche, camara en movimiento, cortes de
// escena, fundidos a negro, destellos legitimos (disparos/rayos de 2-4 fotogramas), HUD.
// En un fotograma de cada 10 se mete un defecto de un solo fotograma de un tipo al azar.
// clang++ -std=c++20 -O2 -pthread -I../../src sim_detector.cpp -o sim_detector && ./sim_detector [fotogramas]
#include "graphics/presentation/window/glitchCore.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

using namespace Kyty::GlitchCore;

struct Scene {
	std::vector<uint8_t> tex; // 640x360 RGB
	float night = 1.0f;
	int   ox = 0, oy = 0, vx = 0, vy = 0;
	bool  hud = false;
};

static void MakeScene(Scene& s, std::mt19937& rng) {
	const int TW = 640, TH = 360;
	s.tex.resize(TW * TH * 3);
	std::uniform_real_distribution<float> u(0, 1);
	float base[3] = {u(rng) * 160 + 30, u(rng) * 160 + 30, u(rng) * 160 + 30};
	float fx[4], fy[4], ph[4], amp[4][3];
	for (int k = 0; k < 4; k++) {
		fx[k] = u(rng) * 0.08f; fy[k] = u(rng) * 0.08f; ph[k] = u(rng) * 6.28f;
		for (int c = 0; c < 3; c++) amp[k][c] = (u(rng) - 0.5f) * 90;
	}
	// cielo plano-degradado arriba en algunas escenas
	const bool sky = u(rng) < 0.5f;
	for (int y = 0; y < TH; y++) {
		for (int x = 0; x < TW; x++) {
			for (int c = 0; c < 3; c++) {
				float v = base[c];
				for (int k = 0; k < 4; k++) v += amp[k][c] * std::sin(fx[k] * x + fy[k] * y + ph[k]);
				v += (static_cast<int>(rng() % 31) - 15);
				if (sky && y < TH / 3) v = (c == 2 ? 200.f : 150.f) - y * 0.2f + (rng() % 3);
				s.tex[(y * TW + x) * 3 + c] = static_cast<uint8_t>(std::clamp(v, 0.f, 255.f));
			}
		}
	}
	s.night = u(rng) < 0.3f ? 0.08f + u(rng) * 0.25f : 1.0f;
	s.ox = rng() % 300; s.oy = rng() % 170;
	s.vx = static_cast<int>(rng() % 7) - 3; s.vy = static_cast<int>(rng() % 3) - 1;
	s.hud = u(rng) < 0.5f;
}

static void Render(const Scene& s, int t, float fade, float flash, int fl_x, int fl_y, uint8_t* out) {
	const int TW = 640;
	int ox = (s.ox + s.vx * t) % 300; if (ox < 0) ox += 300;
	int oy = (s.oy + s.vy * t) % 170; if (oy < 0) oy += 170;
	for (int y = 0; y < (int)Height; y++) {
		for (int x = 0; x < (int)Width; x++) {
			const uint8_t* p = &s.tex[((y + oy) * TW + (x + ox)) * 3];
			const float dx = (x - 160) / 160.f, dy = (y - 90) / 90.f;
			const float vig = 1.0f - 0.55f * (dx * dx + dy * dy) / 2.f; // vineta
			const float bx = (x - 220) / 30.f, by = (y - 50) / 30.f;
			const float bloom = 90.f * std::exp(-(bx * bx + by * by)); // bloom de una luz
			float fl = 0;
			if (flash > 0) { const float fx = (x - fl_x) / 25.f, fy = (y - fl_y) / 25.f; fl = flash * 220.f * std::exp(-(fx * fx + fy * fy)); }
			uint8_t* o = out + (y * Width + x) * 4;
			for (int c = 0; c < 3; c++) {
				float v = p[c] * s.night * vig * fade + bloom * s.night + fl * (c == 0 ? 1.f : c == 1 ? 0.8f : 0.5f);
				o[c] = static_cast<uint8_t>(std::clamp(v, 0.f, 255.f));
			}
			o[3] = 255;
		}
	}
	if (s.hud) { // HUD: barra de vida roja (no pura) y texto blanco
		for (int y = 160; y < 166; y++) for (int x = 10; x < 90; x++) { uint8_t* o = out + (y * Width + x) * 4; o[0] = 200; o[1] = 30; o[2] = 35; }
		for (int y = 10; y < 14; y++) for (int x = 250; x < 310; x += 2) { uint8_t* o = out + (y * Width + x) * 4; o[0] = o[1] = o[2] = 250; }
	}
}

enum Defect { None, DebugBlue, DebugRed, DebugMagenta, FlatGreen, Stripes, BlackFrame, WhiteFrame, NanBlock, FlickerBlock, DefectCount };
static const char* DName[] = {"ninguno", "azul-reserva", "rojo-reserva", "magenta-reserva", "triangulo-verde", "rayas", "negro-1f", "blanco-1f", "nan-negro", "parpadeo"};

static void Inject(Defect d, uint8_t* img, std::mt19937& rng) {
	const int w = 8 + rng() % 40, h = 8 + rng() % 30; // de 64x64 a 384x304 px a 1440p
	const int x0 = rng() % (Width - w), y0 = rng() % (CellsY * Cell - h);
	auto put = [&](int x, int y, int r, int g, int b) { uint8_t* o = img + (y * Width + x) * 4; o[0] = r; o[1] = g; o[2] = b; };
	switch (d) {
		case DebugBlue: case DebugRed: case DebugMagenta:
			for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++)
				put(x, y, d == DebugBlue ? 0 : 255, 0, d == DebugRed ? 0 : 255);
			break;
		case FlatGreen: { // triangulo verde plano
			const int s = 20 + rng() % 40;
			const int tx = rng() % (Width - s), ty = rng() % (CellsY * Cell - s);
			for (int y = 0; y < s; y++) for (int x = 0; x <= y; x++) put(tx + x, ty + y, 20, 220, 30);
			break;
		}
		case Stripes: { // franja con columnas alternas
			const int band = rng() % 4, x1 = rng() % (Width - 60);
			for (int y = band * 44; y < band * 44 + 44; y++) for (int x = x1; x < x1 + 60; x += 3) put(x, y, 250, 250, 250);
			break;
		}
		case BlackFrame: case WhiteFrame:
			for (uint32_t i = 0; i < Width * Height; i++) { const int v = d == BlackFrame ? (rng() % 3) : 253 + rng() % 3; img[i * 4] = img[i * 4 + 1] = img[i * 4 + 2] = v; }
			break;
		case NanBlock:
			for (int y = y0; y < y0 + std::max(h, 16); y++) for (int x = x0; x < x0 + std::max(w, 16); x++) if (y < (int)Height && x < (int)Width) put(x, y, 0, 0, 0);
			break;
		case FlickerBlock: {
			const int r = rng() % 256, g = rng() % 256, b = rng() % 256;
			for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) {
				uint8_t* o = img + (y * Width + x) * 4;
				o[0] = static_cast<uint8_t>(255 - o[0] / 2 + r / 8 > 255 ? 255 : (o[0] > 127 ? r / 4 : 200 + r / 5));
				o[1] = static_cast<uint8_t>(o[1] > 127 ? g / 4 : 200 + g / 5);
				o[2] = static_cast<uint8_t>(o[2] > 127 ? b / 4 : 200 + b / 5);
			}
			break;
		}
		default: break;
	}
}

static bool Expected(Defect d, uint32_t kinds) {
	switch (d) {
		case DebugBlue: case DebugRed: case DebugMagenta: return kinds & KindDebugColor;
		case FlatGreen: return kinds & (KindFlat | KindFlicker);
		case Stripes: return kinds & KindStripes;
		case BlackFrame: case WhiteFrame: return kinds & KindBlackWhite;
		case NanBlock: return kinds & (KindNan | KindFlicker);
		case FlickerBlock: return kinds & KindFlicker;
		default: return false;
	}
}

int main(int argc, char** argv) {
	const uint32_t total = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 1000000u;
	const unsigned threads = std::max(1u, std::thread::hardware_concurrency());
	std::atomic<uint64_t> shown[DefectCount] {}, caught[DefectCount] {}, shown_v[DefectCount] {}, caught_v[DefectCount] {}, clean {0}, fp {0}, judged {0};
	std::atomic<uint64_t> fp_kind[6] {};
	std::atomic<uint64_t> ns_measure {0}, ns_judge {0};
	std::vector<std::thread> ts;
	for (unsigned t = 0; t < threads; t++) {
		ts.emplace_back([&, t] {
			std::mt19937 rng(1000 + t);
			Scene        scene;
			std::vector<uint8_t> img[3];
			for (auto& i: img) i.resize(Width * Height * 4);
			FrameStats st[3];
			Defect     defect[3] = {None, None, None};
			bool       vis[3] = {true, true, true};
			int        frame = 0, cut_in = 0, fade_left = 0, flash_left = 0, flx = 0, fly = 0;
			float      fade = 1.f;
			for (uint32_t n = t; n < total; n += threads) {
				if (frame == 0 || cut_in-- <= 0) { MakeScene(scene, rng); cut_in = 60 + rng() % 400; }
				if (fade_left == 0 && rng() % 300 == 0) fade_left = 30;   // fundido a negro y vuelta
				if (fade_left > 0) { fade_left--; fade = std::abs(fade_left - 15) / 15.f; } else fade = 1.f;
				if (flash_left == 0 && rng() % 40 == 0) { flash_left = 2 + rng() % 3; flx = rng() % Width; fly = rng() % Height; }
				const float flash = flash_left > 0 ? 1.f : 0.f;
				if (flash_left > 0) flash_left--;
				const int k = frame % 3;
				Render(scene, frame, fade, flash, flx, fly, img[k].data());
				Defect d = None;
				// Defecto en el fotograma central de su terna: nunca dos seguidos.
				if (defect[(frame + 2) % 3] == None && rng() % 10 == 0) d = static_cast<Defect>(1 + rng() % (DefectCount - 1));
				std::vector<uint8_t> before;
				if (d != None) before = img[k];
				Inject(d, img[k].data(), rng);
				bool visible = true;
				if (d != None) { // visible: cambio medio de luma >= 25 en los pixeles tocados
					uint64_t sum = 0, cnt = 0;
					for (uint32_t i = 0; i < Width * Height; i++) {
						const int l0 = Luma(&before[i * 4]), l1 = Luma(&img[k][i * 4]);
						if (before[i*4] != img[k][i*4] || before[i*4+1] != img[k][i*4+1] || before[i*4+2] != img[k][i*4+2]) { sum += std::abs(l1 - l0); cnt++; }
					}
					visible = cnt > 0 && sum / cnt >= 25;
				}
				vis[k] = visible;
				defect[k] = d;
				auto a = std::chrono::steady_clock::now();
				Measure(img[k].data(), st[k]);
				auto b = std::chrono::steady_clock::now();
				if (frame >= 2) {
					const int mid = (frame + 2) % 3, prev = (frame + 1) % 3;
					const Result r = Judge(st[prev], st[mid], st[k]);
					auto c = std::chrono::steady_clock::now();
					ns_judge += std::chrono::duration_cast<std::chrono::nanoseconds>(c - b).count();
					judged++;
					const Defect dm = defect[mid];
					if (dm != None) {
						shown[dm]++;
						if (Expected(dm, r.kinds)) caught[dm]++;
						if (vis[mid]) { shown_v[dm]++; if (Expected(dm, r.kinds)) caught_v[dm]++; }
					} else if (defect[prev] == None && defect[k] == None) {
						clean++;
						if (r.kinds != 0) {
							fp++;
							for (int q = 0; q < 6; q++) if (r.kinds >> q & 1) fp_kind[q]++;
						}
					}
				}
				ns_measure += std::chrono::duration_cast<std::chrono::nanoseconds>(b - a).count();
				frame++;
			}
		});
	}
	for (auto& t: ts) t.join();
	uint64_t errors = 0;
	std::printf("imagenes %u (320x180), juzgadas %llu\n", total, (unsigned long long)judged.load());
	for (int d = 1; d < DefectCount; d++) {
		const double all  = shown[d] ? 100.0 * caught[d] / shown[d] : 0;
		const double rate = shown_v[d] ? 100.0 * caught_v[d] / shown_v[d] : 0;
		std::printf("  %-16s %7llu con defecto: detectados %6.2f %% de los visibles (%llu, contraste >= 25), %6.2f %% de todos\n", DName[d],
		            (unsigned long long)shown[d].load(), rate, (unsigned long long)shown_v[d].load(), all);
		if (rate < 95.0) errors++;
	}
	const double fpr = clean ? 100.0 * fp / clean : 0;
	std::printf("  limpias (vineta, bloom, noche, destellos, cortes, fundidos, HUD): %llu, falsos positivos %llu = %.4f %%\n",
	            (unsigned long long)clean.load(), (unsigned long long)fp.load(), fpr);
	for (int q = 0; q < 6; q++) if (fp_kind[q]) std::printf("    falsos de %s: %llu\n", KindName(1u << q), (unsigned long long)fp_kind[q].load());
	std::printf("coste CPU por fotograma: medir %.1f us, juzgar %.1f us\n", ns_measure / 1000.0 / total, ns_judge / 1000.0 / std::max<uint64_t>(1, judged));
	if (fpr > 0.1) errors++;
	std::printf("ERRORES (deteccion < 95 %% o falsos > 0,1 %%): %llu\n", (unsigned long long)errors);
	return errors == 0 ? 0 : 1;
}
