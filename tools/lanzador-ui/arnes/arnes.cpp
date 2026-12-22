// (lanzador-fx4) Off-line test of the launcher's own UI: the real src/port/ds-menu.cpp (included whole) drawn by ImGui's
// OpenGL backend on an EGL surface-less context (llvmpipe is enough), with its own clock and a script of mouse, keyboard
// and pad input. Linux only, never part of the port. Built and driven by ../ui.py.
//   arnes <W> <H> <fps> <seconds> <script> <out: *.rgb raw frames | dir/> <ini> <fonts dir> [bg.rgb raw frames of W x H]
// Script lines "<t> <command> [args]": mouse x y [glide seconds] | down | up | click | wheel n | key NAME | pad NAME |
// more 0/1 | options 0/1 | update 0/1 | shaders 0/1 | scroll y | shot name | game 0/1 | version
#include "shim.h"

double g_arnes_time = 100.0;

#include "ds-menu.cpp" // (R/src/port, by the include path)

#include "imgui_impl_opengl3.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>

#include "stubs.inc"

using namespace Port;

static GLuint g_bg_tex = 0;
void ArnesFondo(ImDrawList* dl, float w, float h) {
	if (g_bg_tex != 0) dl->AddImage(static_cast<ImTextureID>(g_bg_tex), {0, 0}, {w, h});
}

struct Cmd {
	double                   t;
	std::vector<std::string> a;
};
static ImGuiKey KeyOf(const std::string& n) {
	for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; k++)
		if (n == ImGui::GetKeyName(static_cast<ImGuiKey>(k))) return static_cast<ImGuiKey>(k);
	std::fprintf(stderr, "key? %s\n", n.c_str());
	return ImGuiKey_None;
}

// How many glyphs of this frame are not drawn 1:1 on whole pixels (resampled by the bilinear filter: blurred).
static void Glyphs(const ImDrawData* dd, int* all, int* soft, bool list) {
	const ImFontAtlas* at = ImGui::GetIO().Fonts;
	for (const ImDrawList* l: dd->CmdLists)
		for (const ImDrawCmd& c: l->CmdBuffer) {
			if (c.UserCallback != nullptr || c.TexRef._TexData != at->TexData) continue;
			for (unsigned i = c.IdxOffset; i + 6 <= c.IdxOffset + c.ElemCount;) {
				const ImDrawIdx* x = &l->IdxBuffer[i];
				const auto       V = [&](int k) -> const ImDrawVert& { return l->VtxBuffer[c.VtxOffset + x[k]]; };
				// (a glyph's quad: 0 1 2 0 2 3)
				if (x[3] != x[0] || x[4] != x[2] || x[1] != x[0] + 1 || x[2] != x[0] + 2 || x[5] != x[0] + 3) { i += 3; continue; }
				const ImDrawVert &a = V(0), &b = V(2);
				const float       tw = (b.uv.x - a.uv.x) * at->TexData->Width, th = (b.uv.y - a.uv.y) * at->TexData->Height;
				if (tw < 0.9f || th < 0.9f || a.pos.y != V(1).pos.y || a.pos.x != V(3).pos.x) { i += 6; continue; }
				(*all)++;
				const float w = b.pos.x - a.pos.x, h = b.pos.y - a.pos.y;
				const auto  frac = [](float v) { return std::fabs(v - std::round(v)); };
				if (std::fabs(w - tw) > 0.02f || std::fabs(h - th) > 0.02f || frac(a.pos.x) > 0.02f || frac(a.pos.y) > 0.02f) {
					(*soft)++;
					if (list) std::fprintf(stderr, "  soft at %.2f,%.2f  %.2fx%.2f drawn, %.2fx%.2f baked (%s)\n", a.pos.x, a.pos.y, w, h, tw, th, l->_OwnerName);
				}
				i += 6;
			}
		}
}

int main(int argc, char** argv) {
	if (argc < 9) return 2;
	const int         W = std::atoi(argv[1]), H = std::atoi(argv[2]);
	const double      fps = std::atof(argv[3]), secs = std::atof(argv[4]);
	const std::string script = argv[5], out = argv[6], ini = argv[7], fonts = argv[8], bgf = argc > 9 ? argv[9] : "";
	EGLDisplay        dpy = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
	eglInitialize(dpy, nullptr, nullptr);
	eglBindAPI(EGL_OPENGL_API);
	const EGLint ca[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE};
	EGLConfig    cfg;
	EGLint       n = 0;
	eglChooseConfig(dpy, ca, &cfg, 1, &n);
	const EGLint xa[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3, EGL_NONE};
	EGLContext   ctx  = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, xa);
	if (eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx) == EGL_FALSE) return 3;
	GLuint fbo = 0, col = 0;
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glGenTextures(1, &col);
	glBindTexture(GL_TEXTURE_2D, col);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, col, 0);

	SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
	SDL_InitSubSystem(SDL_INIT_VIDEO);
	ArnesRuntime(ini);
	ImGui::CreateContext();
	auto& io       = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
	io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
	g_start_mode = true;
	ArnesFonts(fonts);
	if (eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx) == EGL_FALSE || glGetString(GL_VERSION) == nullptr) {
		std::fprintf(stderr, "arnes: no OpenGL (egl %x, ctx %p, n %d)\n", eglGetError(), (void*)ctx, n);
		return 3;
	}
	ImGui_ImplOpenGL3_Init("#version 330");
	g_start_mode = true;
	g_fx_anim    = true;
	EnsureBackground();

	std::vector<Cmd> cmds;
	{
		std::ifstream in(script);
		std::string   line;
		while (std::getline(in, line)) {
			std::istringstream ss(line);
			Cmd                c;
			if (line.empty() || line[0] == '#' || !(ss >> c.t)) continue;
			std::string w;
			while (ss >> w) c.a.push_back(w);
			if (!c.a.empty()) cmds.push_back(c);
		}
		std::stable_sort(cmds.begin(), cmds.end(), [](const Cmd& a, const Cmd& b) { return a.t < b.t; });
	}
	const int  bg_every = std::getenv("ARNES_FONDO_CADA") != nullptr ? std::max(1, std::atoi(std::getenv("ARNES_FONDO_CADA"))) : 1; // (the background's frames last this many)
	std::FILE* bg = bgf.empty() ? nullptr : std::fopen(bgf.c_str(), "rb");
	std::FILE* fo = out == "-" ? stdout : out.back() == '/' ? nullptr : std::fopen(out.c_str(), "wb");
	std::vector<unsigned char> rgb(static_cast<size_t>(W) * H * 3), flip(rgb.size());
	std::vector<std::pair<double, std::pair<ImGuiKey, bool>>> later; // (key releases)
	const double t0 = g_arnes_time;
	size_t       at = 0;
	float        mx = -100, my = -100, gx0 = 0, gy0 = 0, gx1 = 0, gy1 = 0;
	double       ga = 0, gb = 0;
	bool         click_up = false;
	double       cpu_sum = 0, cpu_max = 0;
	size_t       vtx_max = 0, cmd_max = 0;
	int          frames = static_cast<int>(secs * fps + 0.5), measured = 0;
	for (int f = 0; f < frames; f++) {
		const double t = f / fps;
		g_arnes_time   = t0 + t;
		io.DisplaySize = {static_cast<float>(W), static_cast<float>(H)};
		io.DeltaTime   = static_cast<float>(1.0 / fps);
		std::string shot;
		if (click_up) io.AddMouseButtonEvent(0, false), click_up = false;
		for (auto it = later.begin(); it != later.end();)
			if (it->first <= t) io.AddKeyEvent(it->second.first, false), it = later.erase(it);
			else ++it;
		for (; at < cmds.size() && cmds[at].t <= t + 1e-9; at++) {
			const auto& a = cmds[at].a;
			const auto  F = [&](size_t i, double d = 0) { return i < a.size() ? std::atof(a[i].c_str()) : d; };
			if (a[0] == "mouse") gx0 = mx, gy0 = my, gx1 = F(1), gy1 = F(2), ga = t, gb = t + F(3, 0.0);
			else if (a[0] == "down") io.AddMouseButtonEvent(0, true);
			else if (a[0] == "up") io.AddMouseButtonEvent(0, false);
			else if (a[0] == "click") io.AddMouseButtonEvent(0, true), click_up = true;
			else if (a[0] == "wheel") io.AddMouseWheelEvent(0, static_cast<float>(F(1)));
			else if (a[0] == "key" || a[0] == "pad") io.AddKeyEvent(KeyOf(a[1]), true), later.push_back({t + 0.05, {KeyOf(a[1]), true}});
			else if (a[0] == "options") g_show_settings = F(1) != 0;
			else if (a[0] == "more") SetLauncherMore(F(1) != 0);
			else if (a[0] == "shaders") g_arnes_shaders = static_cast<int>(F(1));
			else if (a[0] == "version") g_ver_ask = true;
			else if (a[0] == "cuenta") Multiplayer::OpenAccountDialog();
			else if (a[0] == "game") g_show_game_settings = F(1) != 0;
			else if (a[0] == "controls") g_show_controls = F(1) != 0;
			else if (a[0] == "scroll") {
				if (ImGuiWindow* w = ImGui::FindWindowByName("##launcher-options")) ImGui::SetScrollY(w, U(static_cast<float>(F(1)))); }
			else if (a[0] == "shot") shot = a[1];
			else std::fprintf(stderr, "? %s\n", a[0].c_str());
		}
		if (t <= gb || gx1 != mx || gy1 != my) {
			double k = gb > ga ? std::clamp((t - ga) / (gb - ga), 0.0, 1.0) : 1.0;
			k        = k * k * (3 - 2 * k);
			mx       = gx0 + (gx1 - gx0) * static_cast<float>(k);
			my       = gy0 + (gy1 - gy0) * static_cast<float>(k);
			io.AddMousePosEvent(mx, my);
		}
		if (bg != nullptr && f % bg_every == 0) {
			if (std::fread(rgb.data(), 1, rgb.size(), bg) != rgb.size()) std::fseek(bg, 0, SEEK_SET), (void)!std::fread(rgb.data(), 1, rgb.size(), bg);
			if (g_bg_tex == 0) glGenTextures(1, &g_bg_tex);
			glBindTexture(GL_TEXTURE_2D, g_bg_tex);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
			glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		}
		ImGui_ImplOpenGL3_NewFrame();
		const auto c0 = std::chrono::high_resolution_clock::now();
		ImGui::NewFrame();
		DrawLauncher(io.DisplaySize.x, io.DisplaySize.y);
		Multiplayer::AccountDialog();
#if !defined(ARNES_VIEJO)
		Mov::Tick();
#endif
		if (std::getenv("ARNES_FOCO") != nullptr) { // (where the focus is, each time it moves: two versions compared)
			static ImGuiID     last = 0;
			const ImGuiContext& g = *ImGui::GetCurrentContext();
			if (g.NavId != last) std::fprintf(stderr, "foco %.2f %08x %s y %.0f\n", t, g.NavId, g.NavWindow != nullptr ? g.NavWindow->Name : "-", g.NavWindow != nullptr ? ImGui::WindowRectRelToAbs(g.NavWindow, g.NavWindow->NavRectRel[0]).GetCenter().y - (g.NavWindow->Pos.y - g.NavWindow->Scroll.y) : 0.0f);
			last = g.NavId;
		}
		ImGui::Render();
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - c0).count();
		if (f > 5) cpu_sum += ms, measured++, cpu_max = std::max(cpu_max, ms);
		ImDrawData* dd = ImGui::GetDrawData();
		size_t      cm = 0;
		for (auto* l: dd->CmdLists) cm += l->CmdBuffer.Size;
		vtx_max = std::max<size_t>(vtx_max, dd->TotalVtxCount), cmd_max = std::max(cmd_max, cm);
		if (fo == nullptr && shot.empty() && out.back() == '/') {
			// (nothing to write: only the textures ImGui asks for)
			if (dd->Textures != nullptr)
				for (ImTextureData* tex: *dd->Textures)
					if (tex->Status != ImTextureStatus_OK) ImGui_ImplOpenGL3_UpdateTexture(tex);
			continue;
		}
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		glViewport(0, 0, W, H);
		glClearColor(0, 0, 0, 1);
		glClear(GL_COLOR_BUFFER_BIT);
		ImGui_ImplOpenGL3_RenderDrawData(dd);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
		for (int y = 0; y < H; y++) std::memcpy(&flip[static_cast<size_t>(y) * W * 3], &rgb[static_cast<size_t>(H - 1 - y) * W * 3], static_cast<size_t>(W) * 3);
		if (fo != nullptr) std::fwrite(flip.data(), 1, flip.size(), fo);
		if (!shot.empty()) {
			int all = 0, soft = 0;
			Glyphs(dd, &all, &soft, std::getenv("ARNES_LISTA") != nullptr);
			std::fprintf(stderr, "%s: %d glyphs, %d resampled (not 1:1 on whole pixels), unit %.4f\n", shot.c_str(), all, soft, static_cast<double>(g_unit));
		}
		if (!shot.empty()) // (a P6: ui.py makes the PNG)
			if (std::FILE* p = std::fopen((shot + ".ppm").c_str(), "wb"); p != nullptr) std::fprintf(p, "P6 %d %d 255\n", W, H), std::fwrite(flip.data(), 1, flip.size(), p), std::fclose(p);
	}
	std::fprintf(stderr, "arnes: %d frames %dx%d, UI CPU %.3f ms mean, %.2f worst; vertices %zu, draws %zu, unit %.3f, atlas %dx%d\n", frames, W, H, cpu_sum / std::max(1, measured), cpu_max,
	             vtx_max, cmd_max, static_cast<double>(g_unit), io.Fonts->TexData->Width, io.Fonts->TexData->Height);
	std::fflush(nullptr);
	std::_Exit(0);
}
