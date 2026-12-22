// (lanzador-fx4) The launcher's motion, one language for all of it. Included by ds-menu.cpp after g_unit; only the launcher
// before the game (the in-game F2 menu draws as always). KYTY_LANZADOR_MOV=0: everything at once, as before.
//
//   what comes in    fades and settles from a few px away, 0.20 s, ease-out; lists and rows one after another (22 ms)
//   what goes away   0.12 s, already out of the way: only its last picture is drawn (Ghost), no input waits for it
//   the selection    one soft gold plate that glides from row to row (about 0.13 s), the same with mouse, keys and pad
//   focus            a gold line sweeps once along the lower edge (0.24 s) and the edge stays lit
//   press            the thing sinks one px and darkens, at once; it comes back in 0.12 s
//   on / off, bars   the tick is drawn, the knob travels to its value (0.15 s)
//
// Nothing here changes a size, a position or an answer: the page is laid out and answers the input in its final place, and
// then the vertices it wrote are moved and faded (Shift). Times are ImGui's clock (even steps, any refresh rate); everything
// can turn back half way.
namespace Mov {

constexpr float kIn = 0.20f, kOut = 0.12f, kStep = 0.022f, kSweep = 0.24f;

bool On() {
	static const bool off = [] {
		const char* v = std::getenv("KYTY_LANZADOR_MOV");
		return v != nullptr && v[0] == '0' && v[1] == 0;
	}();
	return !off && g_start_mode && !g_config_mode;
}

double g_live = -1.0; // something moves until then (the launcher's loop draws at the quicker rate meanwhile)
void Live() {
	g_live = ImGui::GetTime() + 0.05;
	Bump();
}
bool Moving() { return ImGui::GetTime() < g_live; }

// When a thing that is drawn every frame came in: seconds since then (negative while it waits its turn).
struct Seen {
	int    frame = -10;
	double at    = 0.0;
};
std::map<ImGuiID, Seen> g_seen;
float Since(ImGuiID id, float wait = 0.0f) {
	Seen&     s = g_seen[id];
	const int f = ImGui::GetFrameCount();
	if (s.frame < f - 1) s.at = ImGui::GetTime() + wait;
	s.frame = f;
	return static_cast<float>(ImGui::GetTime() - s.at);
}
// 0..1, eased out, of something that began `s` seconds ago and lasts `len`.
float Ease(float s, float len) {
	const float t = std::clamp(s / len, 0.0f, 1.0f);
	if (t < 1.0f) Live();
	return Anim::EaseOut(t);
}
// A value on its way to `to`, the same at any frame rate (`rate` 18: nine tenths in 0.13 s).
float Follow(float* v, float to, float rate, float done) {
	*v += (to - *v) * (1.0f - std::exp(-std::clamp(ImGui::GetIO().DeltaTime, 0.0f, 0.1f) * rate));
	if (std::fabs(to - *v) < done) *v = to;
	else Live();
	return *v;
}
std::map<ImGuiID, float> g_follow;
float FollowId(ImGuiID id, float to, float rate, float done) {
	const auto [it, fresh] = g_follow.try_emplace(id, to);
	return Follow(&it->second, to, rate, done);
}

// The vertices a list got since `from`: moved and faded.
void Shift(ImDrawList* dl, int from, float dx, float dy, float alpha) {
	const int a = std::clamp(static_cast<int>(alpha * 256.0f + 0.5f), 0, 256);
	if (a == 256 && dx == 0.0f && dy == 0.0f) return;
	for (int i = from; i < dl->VtxBuffer.Size; i++) {
		ImDrawVert& v = dl->VtxBuffer[i];
		v.pos.x += dx;
		v.pos.y += dy;
		if (a != 256) v.col = (v.col & ~IM_COL32_A_MASK) | ((((v.col >> IM_COL32_A_SHIFT) & 0xFFu) * static_cast<unsigned>(a) >> 8) << IM_COL32_A_SHIFT);
	}
}

// ---- what went away: its last picture, fading ----
struct Ghost {
	ImVector<ImDrawVert> vtx;
	ImVector<ImDrawIdx>  idx;
	ImVector<ImDrawCmd>  cmd;
	std::vector<int>     tex; // each command's texture (ImTextureData::UniqueID; 0: none)
	double               at    = 0.0;
	ImVec2               mid {}, off {};
	float                shrink = 0.0f;
	bool                 front  = true, veil = false;
};
struct Tracked {
	ImGuiWindow* win   = nullptr;
	int          frame = 0;
	ImVec2       off {};
	float        shrink = 0.0f;
	bool         front  = true, veil = false;
};
std::map<ImGuiID, Tracked>          g_tracked;
std::vector<std::unique_ptr<Ghost>> g_ghosts;
// Called each frame a window (the current one) is drawn: when it is not any more, it leaves by `off` px, `shrink` smaller.
void Track(ImVec2 off, float shrink, bool front = true, bool veil = false) {
	ImGuiWindow* w      = ImGui::GetCurrentWindow();
	g_tracked[w->ID]    = {w, ImGui::GetFrameCount(), off, shrink, front, veil};
}
// A texture's number while ImGui still has it and will keep it (0: gone, or on its way out). A ghost outlives the frame its
// picture was made in: the letters' atlas may have grown since (another texture, other places) or an image been freed.
int LiveTexture(const ImTextureData* t) {
	if (t == nullptr) return 0;
	for (const ImTextureData* o: ImGui::GetPlatformIO().Textures) // (looked for by its address first: `t` may be freed)
		if (o == t) return o->WantDestroyNextFrame || o->Status == ImTextureStatus_WantDestroy || o->Status == ImTextureStatus_Destroyed ? 0 : o->UniqueID + 2;
	return 0;
}
void Tick() {
	const int  f   = ImGui::GetFrameCount();
	const auto now = ImGui::GetTime();
	for (auto it = g_tracked.begin(); it != g_tracked.end();) {
		const Tracked& t = it->second;
		if (t.frame == f) {
			++it;
			continue;
		}
		if (t.frame == f - 1 && t.win != nullptr && t.win->DrawList != nullptr && t.win->DrawList->VtxBuffer.Size > 0 && t.win->DrawList->VtxBuffer.Size < 40000) {
			auto g     = std::make_unique<Ghost>();
			g->vtx     = t.win->DrawList->VtxBuffer;
			g->idx     = t.win->DrawList->IdxBuffer;
			g->cmd     = t.win->DrawList->CmdBuffer;
			for (const ImDrawCmd& c: g->cmd) g->tex.push_back(LiveTexture(c.TexRef._TexData));
			g->at      = now;
			g->mid     = t.win->Rect().GetCenter();
			g->off     = t.off;
			g->shrink  = t.shrink;
			g->front   = t.front;
			g->veil    = t.veil;
			g_ghosts.push_back(std::move(g));
		}
		it = g_tracked.erase(it);
	}
	for (auto it = g_ghosts.begin(); it != g_ghosts.end();) {
		Ghost&      g = **it;
		const float t = static_cast<float>((now - g.at) / kOut);
		bool        lost = false;
		for (int i = 0; i < g.cmd.Size; i++)
			if (g.cmd[i].UserCallback == nullptr && g.cmd[i].ElemCount > 0) lost = lost || g.tex[i] == 0 || LiveTexture(g.cmd[i].TexRef._TexData) != g.tex[i];
		if (t >= 1.0f || lost) {
			it = g_ghosts.erase(it);
			continue;
		}
		Live();
		const float k  = t * t * (3.0f - 2.0f * t), scale = 1.0f - g.shrink * k;
		ImDrawList* dl = g.front ? ImGui::GetForegroundDrawList() : ImGui::GetBackgroundDrawList();
		if (g.veil) { // (the dark behind a dialog goes with it)
			ImVec4 c = ImGui::GetStyleColorVec4(ImGuiCol_ModalWindowDimBg);
			c.w *= 1.0f - k;
			dl->AddRectFilled({0, 0}, ImGui::GetIO().DisplaySize, ImGui::ColorConvertFloat4ToU32(c));
		}
		const int   n  = g.vtx.Size;
		bool        first = true;
		unsigned    base  = 0;
		for (const ImDrawCmd& c: g.cmd) {
			if (c.UserCallback != nullptr || c.ElemCount == 0 || c.VtxOffset != 0) continue;
			dl->PushClipRect({c.ClipRect.x, c.ClipRect.y}, {c.ClipRect.z, c.ClipRect.w}, false);
			dl->PushTexture(c.TexRef);
			dl->PrimReserve(static_cast<int>(c.ElemCount), first ? n : 0);
			if (first) {
				first        = false;
				base         = dl->_VtxCurrentIdx;
				const auto a = static_cast<unsigned>((1.0f - k) * 256.0f);
				for (int i = 0; i < n; i++) {
					ImDrawVert v = g.vtx[i];
					v.pos        = {g.mid.x + (v.pos.x - g.mid.x) * scale + g.off.x * k, g.mid.y + (v.pos.y - g.mid.y) * scale + g.off.y * k};
					v.col        = (v.col & ~IM_COL32_A_MASK) | ((((v.col >> IM_COL32_A_SHIFT) & 0xFFu) * a >> 8) << IM_COL32_A_SHIFT);
					dl->_VtxWritePtr[i] = v;
				}
				dl->_VtxWritePtr += n;
				dl->_VtxCurrentIdx += static_cast<unsigned>(n);
			}
			for (unsigned i = 0; i < c.ElemCount; i++) dl->_IdxWritePtr[i] = static_cast<ImDrawIdx>(base + g.idx[static_cast<int>(c.IdxOffset + i)]);
			dl->_IdxWritePtr += c.ElemCount;
			dl->PopTexture();
			dl->PopClipRect();
		}
		++it;
	}
}
void Shutdown() {
	g_seen.clear();
	g_follow.clear();
	g_tracked.clear();
	g_ghosts.clear();
	g_live = -1.0;
}

// ---- the selection's plate ----
struct Plate {
	bool  want = false, shown = false;
	float ty0 = 0, ty1 = 0, x0 = 0, x1 = 0; // where it should be (from this frame's rows, drawn in the next)
	float y0 = 0, y1 = 0, a = 0.0f;
	void  Target(ImVec2 p, ImVec2 q) {
        want = true;
        x0 = p.x, x1 = q.x, ty0 = p.y, ty1 = q.y;
	}
	// Once per frame, before the rows: moves towards the row the last frame gave (`dy`: how much the page scrolled since;
	// `hold`: it stays where it is, a list is open over its row).
	void Step(float dy, bool hold = false) {
		ty0 += dy, ty1 += dy, y0 += dy, y1 += dy;
		if (hold && a > 0.3f) want = true;
		if (want && a < 0.02f) y0 = ty0, y1 = ty1; // (it was not there: it lights up in its place)
		if (want) {
			// (the edge that leads goes first: it stretches a little on the way)
			const bool down = ty0 > y0;
			Follow(&y0, ty0, down ? 17.0f : 25.0f, 0.3f);
			Follow(&y1, ty1, down ? 25.0f : 17.0f, 0.3f);
		}
		Follow(&a, want ? 1.0f : 0.0f, want ? 20.0f : 11.0f, 0.01f);
		want = false;
	}
	void Draw(ImDrawList* dl, float al = 1.0f) const {
		if (a <= 0.01f) return;
		const float  u  = g_unit, k = a * al;
		const ImVec2 p {std::round(x0), std::round(y0)}, q {std::round(x1), std::round(y1)};
		const auto   C = [k](int r, int g, int b, float v) { return IM_COL32(r, g, b, static_cast<int>(v * k)); };
		dl->AddRectFilledMultiColor(p, q, C(222, 190, 128, 40), C(222, 190, 128, 7), C(222, 190, 128, 7), C(222, 190, 128, 40));
		const float line = std::max(1.0f, std::round(u * 0.8f));
		dl->AddRectFilledMultiColor(p, {q.x, p.y + line}, C(232, 204, 146, 52), C(232, 204, 146, 0), C(232, 204, 146, 0), C(232, 204, 146, 52));
		dl->AddRectFilledMultiColor({p.x, q.y - line}, q, C(232, 204, 146, 52), C(232, 204, 146, 0), C(232, 204, 146, 0), C(232, 204, 146, 52));
		dl->AddRectFilled(p, {p.x + std::max(2.0f, std::round(2.2f * u)), q.y}, C(238, 208, 146, 235));
	}
};
Plate g_plate;      // the options' rows
Plate g_list_plate; // an open list's
bool  g_in_options = false;

// The row [a, b] of the current window: is the mouse, or the keyboard's / pad's focus, on it?
bool RowHot(ImVec2 a, ImVec2 b) {
	const ImGuiContext& g = *ImGui::GetCurrentContext();
	ImGuiWindow*        w = ImGui::GetCurrentWindow();
	if (g.NavCursorVisible && g.NavId != 0) {
		if (g.NavWindow != w) return false;
		const ImVec2 c = ImGui::WindowRectRelToAbs(w, w->NavRectRel[ImGuiNavLayer_Main]).GetCenter();
		return c.x >= a.x && c.x < b.x && c.y >= a.y && c.y < b.y;
	}
	return ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(a, b);
}

// A gold spark running once along the lower edge of [a, b] when the item gets the focus or the mouse.
std::map<ImGuiID, double> g_sweep;
void Sweep(ImDrawList* dl, ImGuiID id, bool on, ImVec2 a, ImVec2 b, float inset, float alpha) {
	const auto it = g_sweep.find(id);
	if (!on) {
		if (it != g_sweep.end()) g_sweep.erase(it);
		return;
	}
	const double at = it != g_sweep.end() ? it->second : (g_sweep[id] = ImGui::GetTime());
	const float  t  = static_cast<float>((ImGui::GetTime() - at) / kSweep);
	if (t >= 1.0f) return;
	Live();
	const float k  = 1.0f - (1.0f - t) * (1.0f - t);
	const float w  = b.x - a.x - 2.0f * inset, half = w * 0.22f, x = a.x + inset + (w + 2.0f * half) * k - half;
	const float h  = std::max(1.0f, std::round(1.4f * g_unit)), y = std::round(b.y - h);
	const auto  c1 = IM_COL32(255, 232, 176, static_cast<int>(235 * alpha * std::min(1.0f, (1.0f - t) * 3.0f))), c0 = IM_COL32(236, 200, 128, 0);
	dl->PushClipRect({a.x + inset, y - 1.0f}, {b.x - inset, y + h + 1.0f}, true);
	dl->AddRectFilledMultiColor({x - half, y}, {x, y + h}, c0, c1, c1, c0);
	dl->AddRectFilledMultiColor({x, y}, {x + half * 0.5f, y + h}, c1, c0, c0, c1);
	dl->PopClipRect();
}

// How far down a pressed item is now (0..1).
std::map<ImGuiID, float> g_press;
float Press(ImGuiID id, bool held) {
	const auto it = g_press.find(id);
	if (!held && it == g_press.end()) return 0.0f;
	float& v = it != g_press.end() ? it->second : g_press[id];
	if (held) v = 1.0f;
	else if (Follow(&v, 0.0f, 24.0f, 0.02f) <= 0.0f) {
		g_press.erase(id);
		return 0.0f;
	}
	return v;
}

ImVec4 Mix(const ImVec4& a, const ImVec4& b, float k) {
	return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, a.w + (b.w - a.w) * k};
}
void Chevron(ImDrawList* dl, ImVec2 c, float s, float angle, ImU32 col, float thick) { // (angle 0: ^)
	const float  cs = std::cos(angle), sn = std::sin(angle);
	const auto   P  = [&](float x, float y) { return ImVec2 {c.x + x * cs - y * sn, c.y + x * sn + y * cs}; };
	const ImVec2 p[3] = {P(-s, s * 0.45f), P(0, -s * 0.45f), P(s, s * 0.45f)};
	dl->AddPolyline(p, 3, col, 0, thick);
}

// ---- a tick box: ImGui's own (its size, its answer), drawn here ----
bool Check(const char* label, bool* v) {
	if (!On()) return ImGui::Checkbox(label, v);
	const ImGuiID id   = ImGui::GetID(label);
	const float   side = ImGui::GetFrameHeight(), u = g_unit;
	const ImVec2  at   = ImGui::GetCursorScreenPos();
	for (const ImGuiCol c: {ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive, ImGuiCol_CheckMark, ImGuiCol_CheckboxSelectedBg, ImGuiCol_Border}) ImGui::PushStyleColor(c, ImVec4 {0, 0, 0, 0});
	const bool changed = ImGui::Checkbox(label, v);
	ImGui::PopStyleColor(6);
	auto*       dl  = ImGui::GetWindowDrawList();
	const float al  = ImGui::GetStyle().Alpha;
	const bool  on  = ImGui::IsItemHovered() || ImGui::IsItemFocused();
	const float hot = Anim::Hot(id, on), press = Press(id, ImGui::IsItemActive());
	const float k   = FollowId(id, *v ? 1.0f : 0.0f, 19.0f, 0.004f);
	const float in  = std::round(side * 0.11f + press * u);
	const ImVec2 a {std::round(at.x) + in, std::round(at.y) + in}, b {std::round(at.x + side) - in, std::round(at.y + side) - in};
	const float  r  = std::round(4.0f * u);
	const auto   C  = [al](int R, int G, int B, float A) { return IM_COL32(R, G, B, static_cast<int>(std::clamp(A, 0.0f, 1.0f) * 255.0f * al)); };
	dl->AddRectFilled(a, b, C(static_cast<int>(20 + 26 * hot + 30 * k), static_cast<int>(20 + 22 * hot + 22 * k), static_cast<int>(24 + 16 * hot + 4 * k), 1.0f), r);
	dl->AddRect(a, b, C(static_cast<int>(112 + 110 * std::max(hot, k)), static_cast<int>(106 + 90 * std::max(hot, k)), static_cast<int>(92 + 48 * std::max(hot, k)), 0.80f + 0.2f * hot), r, 0,
	            std::max(1.0f, std::round(u)));
	if (k > 0.0f) {
		// (drawn as a hand would: down the short stroke, then up the long one; taken back the same way)
		const float  s = b.x - a.x;
		const ImVec2 p0 {a.x + s * 0.24f, a.y + s * 0.53f}, p1 {a.x + s * 0.43f, a.y + s * 0.71f}, p2 {a.x + s * 0.77f, a.y + s * 0.30f};
		const float  first = 0.35f, k1 = std::min(1.0f, k / first), k2 = std::max(0.0f, (k - first) / (1.0f - first));
		const ImVec2 q[3]  = {p0, {p0.x + (p1.x - p0.x) * k1, p0.y + (p1.y - p0.y) * k1}, {p1.x + (p2.x - p1.x) * k2, p1.y + (p2.y - p1.y) * k2}};
		dl->AddPolyline(q, k2 > 0.0f ? 3 : 2, C(238, 208, 146, 1.0f), 0, std::max(2.0f, std::round(2.3f * u)));
	}
	return changed;
}

// ---- a bar: ImGui's own slider (its answer, its number), the groove, the fill and the knob drawn here under the number ----
bool Slider(const char* label, float* v, float lo, float hi, const char* format) {
	if (!On()) return ImGui::SliderFloat(label, v, lo, hi, format);
	const ImGuiID id = ImGui::GetID(label);
	const float   u = g_unit, w = ImGui::CalcItemWidth(), h = ImGui::GetFrameHeight(), al = ImGui::GetStyle().Alpha;
	const ImVec2  at = ImGui::GetCursorScreenPos();
	const bool    held = ImGui::GetActiveID() == id;
	const float   to = std::clamp((*v - lo) / std::max(hi - lo, 0.0001f), 0.0f, 1.0f);
	const float   k  = FollowId(id, to, held ? 45.0f : 18.0f, 0.0005f); // (in the hand it does not lag)
	const float   hot = Anim::g_hot[id], grip = FollowId(id ^ 0x5151u, held ? 1.0f : 0.0f, 20.0f, 0.01f);
	auto*         dl = ImGui::GetWindowDrawList();
	const auto    C  = [al](int R, int G, int B, float A) { return IM_COL32(R, G, B, static_cast<int>(std::clamp(A, 0.0f, 1.0f) * 255.0f * al)); };
	const ImVec2  a {std::round(at.x), std::round(at.y)}, b {std::round(at.x + w), std::round(at.y + h)};
	const float   r = std::round(4.0f * u), kw = std::round(5.0f * u), pad = std::round(3.0f * u);
	const float   x = std::round(a.x + pad + (b.x - a.x - 2.0f * pad - kw) * k);
	dl->AddRectFilled(a, b, C(static_cast<int>(20 + 18 * hot), static_cast<int>(21 + 16 * hot), static_cast<int>(27 + 14 * hot), 1.0f), r);
	if (x > a.x + pad) dl->AddRectFilledMultiColor({a.x + pad, a.y + pad}, {x, b.y - pad}, C(150, 116, 58, 0.30f), C(204, 164, 92, 0.52f + 0.16f * hot), C(178, 138, 72, 0.52f + 0.16f * hot), C(126, 96, 48, 0.30f));
	dl->AddRect(a, b, C(static_cast<int>(96 + 120 * hot), static_cast<int>(94 + 98 * hot), static_cast<int>(92 + 50 * hot), 0.85f), r, 0, std::max(1.0f, std::round(u)));
	if (grip > 0.0f) dl->AddRectFilled({x - 3.0f * u * grip, a.y - u}, {x + kw + 3.0f * u * grip, b.y + u}, C(240, 206, 136, 0.20f * grip), r);
	dl->AddRectFilled({x, a.y + pad * 0.5f}, {x + kw, b.y - pad * 0.5f}, C(static_cast<int>(212 + 34 * hot), static_cast<int>(182 + 36 * hot), static_cast<int>(124 + 44 * hot), 1.0f), std::round(2.0f * u));
	for (const ImGuiCol c: {ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive, ImGuiCol_Border}) ImGui::PushStyleColor(c, ImVec4 {0, 0, 0, 0});
	const bool changed = ImGui::SliderFloat(label, v, lo, hi, format);
	ImGui::PopStyleColor(6);
	Anim::Hot(id, ImGui::IsItemHovered() || ImGui::IsItemFocused() || ImGui::IsItemActive());
	return changed;
}

// ---- windows that come in: called with the window's own contents already drawn, before its End ----
// A tooltip: fades in rising a little; another text starts again.
void TipIn(const char* text) {
	if (!On()) return;
	const float k = Ease(Since(ImHashStr(text)), 0.13f);
	Shift(ImGui::GetWindowDrawList(), 0, 0.0f, (1.0f - k) * 5.0f * g_unit, k);
	Track({0.0f, 0.0f}, 0.0f);
}
// A dialog: grows from 95 % and fades in.
void DialogIn() {
	if (!On()) return;
	ImGuiWindow* w = ImGui::GetCurrentWindow();
	const float  k = Ease(Since(w->ID), kIn);
	if (k < 1.0f) {
		Anim::ScaleVertices(w->DrawList, 0, w->Rect().GetCenter(), 0.95f + 0.05f * k);
		Shift(w->DrawList, 0, 0.0f, 0.0f, k);
	}
	Track({0.0f, 0.0f}, 0.04f, true, (w->Flags & ImGuiWindowFlags_Modal) != 0);
}

// ---- a part that folds: its height grows and shrinks, what is under it slides with it ----
struct FoldState {
	float k = 0.0f, h = 0.0f;
	bool  seen = false;
};
std::map<std::string, FoldState>            g_folds;
std::vector<std::pair<FoldState*, ImVec2>>  g_fold_stack;
bool FoldBegin(const char* id, bool open) {
	if (!On()) return open;
	FoldState& f = g_folds[id];
	if (!f.seen) f.k = open ? 1.0f : 0.0f, f.seen = true;
	Follow(&f.k, open ? 1.0f : 0.0f, open ? 15.0f : 21.0f, 0.004f);
	if (f.k <= 0.0f && !open) return false;
	const ImVec2 at = ImGui::GetCursorScreenPos();
	const auto*  w  = ImGui::GetCurrentWindow();
	ImGui::PushClipRect({w->ClipRect.Min.x, at.y}, {w->ClipRect.Max.x, f.k >= 1.0f ? w->ClipRect.Max.y : at.y + f.h * f.k}, true);
	g_fold_stack.push_back({&f, at});
	return true;
}
void FoldEnd() {
	if (!On() || g_fold_stack.empty()) return;
	const auto [f, at] = g_fold_stack.back();
	g_fold_stack.pop_back();
	ImGui::PopClipRect();
	f->h = ImGui::GetCursorScreenPos().y - at.y;
	if (f->k < 1.0f) {
		ImGui::SetCursorScreenPos({at.x, at.y + std::round(f->h * f->k)});
		ImGui::Dummy({1.0f, 0.0f});
	}
}

// The first time: the tiles and the column rise into their places one after another, under the launcher's own fade.
void Entrance() {
	if (!On()) return;
	static const char* const names[] = {"##launcher-bottom", "##trophy-tab", "##online-tab", "##nocheats-tab", "##rando-tab", "##crono-tab", "##crono-chevron"};
	const float s = Since(ImHashStr("##entrada"));
	if (s > 1.2f) return;
	for (int i = 0; i < 7; i++) {
		ImGuiWindow* w = ImGui::FindWindowByName(names[i]);
		if (w == nullptr || !w->Active) continue;
		const float k = Ease(s - 0.16f - 0.06f * static_cast<float>(std::min(i, 4)), 0.30f);
		Shift(w->DrawList, 0, 0.0f, (1.0f - k) * 20.0f * g_unit, k);
	}
}

} // namespace Mov

