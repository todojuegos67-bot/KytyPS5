// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (souls-ui) The look of the port's own in-game overlays (not the game's): the F3 summon list and everything under it
// (the Sí / No notice, the countdown, the round's cup / defeat, the gift notices, the online notices top right),
// soulslike as Demon's Souls / Dark Souls / Elden Ring draw theirs: dark semi-transparent stone, a bone hairline and a
// gold one inside, rhombi and small brackets in the corners, a light that runs along the border now and then, tracked
// Cinzel capitals in aged gold (letters shaded top light -> deep metal), names and text in Palatino, rules with rhombi,
// the central band of "VICTORY ACHIEVED" / "YOU DIED", embers and soul motes. Everything with draw lists, by real time
// (Anim::Now), at fixed font sizes (an animated scale moves the vertices: Anim::ScaleVertices, never a new glyph size),
// and no font, texture or sound is made while playing: the faces were added by the system overlay at start
// (systemOverlay.cpp: Cinzel from the exe, Windows' Palatino Linotype Bold / Georgia Bold), the countdown's bells are
// made on a worker thread when the online starts. Included by ds-menu.cpp before ChatUi (uses ds-style.h, Anim).
namespace SoulsUi {

// ---- Faces.
ImFont* Cjk() {
	for (const char* n: {"msyh", "simhei", "simsun"})
		if (ImFont* f = FindFont(n); f != nullptr) return f;
	return nullptr;
}
ImFont* Text() { // names and text: Palatino Linotype Bold, else Georgia Bold, else the UI face
	for (const char* n: {"palab", "georgiab"})
		if (ImFont* f = FindFont(n); f != nullptr) return f;
	if (g_font_semi != nullptr) return g_font_semi;
	if (ImFont* f = FindFont("segoeuib"); f != nullptr) return f;
	return ImGui::GetFont();
}
ImFont* Display() { // titles: Cinzel
	if (ImFont* f = FindFont("Cinzel"); f != nullptr) return f;
	if (DisplayFont() != nullptr) return DisplayFont();
	return Text();
}
uint32_t Next(const char*& p) {
	const auto c = static_cast<unsigned char>(*p);
	const int  n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
	uint32_t   v = n == 1 ? c : n == 2 ? (c & 0x1fu) : n == 3 ? (c & 0x0fu) : (c & 0x07u);
	for (int i = 1; i < n && p[i] != 0; i++) v = (v << 6u) | (static_cast<unsigned char>(p[i]) & 0x3fu);
	for (int i = 0; i < n && *p != 0; i++) p++;
	return v;
}
// 0 Latin (Cinzel draws it), 1 Greek / Cyrillic... (Palatino), 2 CJK (the system's CJK face).
int Script(const std::string& s) {
	int k = 0;
	for (const char* p = s.c_str(); *p != 0;) {
		const uint32_t cp = Next(p);
		if (cp >= 0x2E80) return 2;
		if (cp >= 0x250 && cp < 0x2000) k = 1;
	}
	return k;
}
ImFont* TextFor(const std::string& s) {
	ImFont* c = Script(s) == 2 ? Cjk() : nullptr;
	return c != nullptr ? c : Text();
}
ImFont* TitleFor(const std::string& s) {
	return Script(s) == 0 ? Display() : TextFor(s);
}
std::string Caps(const std::string& s) { return Script(s) == 0 ? DsStyle::Upper(s.c_str()) : s; }

using DsStyle::C;
using DsStyle::Rgb;
constexpr Rgb kInk = DsStyle::kInk, kStone = DsStyle::kStone, kBone = DsStyle::kBone, kBoneDim = DsStyle::kBoneDim;
constexpr Rgb kGold = DsStyle::kGold, kGoldHi = DsStyle::kGoldHi, kSoul = DsStyle::kSoul, kCandle = DsStyle::kCandle;
constexpr Rgb kGoldLight {255, 236, 186}, kBlood {150, 28, 22}, kBloodHi {226, 74, 58};

float Ease(float t) { // ease-out cubic, 0..1
	t = std::clamp(t, 0.0f, 1.0f);
	return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}
float Smooth(float e0, float e1, float x) {
	const float k = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return k * k * (3.0f - 2.0f * k);
}

// Tracked text, the letters shaded top `light` -> bottom `deep`, a dark drop shadow; dl == nullptr: only measured.
float Heading(ImDrawList* dl, ImFont* f, float size, ImVec2 at, const std::string& t, float alpha, float tracking, Rgb light = kGoldLight,
              Rgb deep = kGold) {
	if (dl == nullptr) return DsStyle::TrackedWidth(f, size, t.c_str(), tracking);
	at = {std::round(at.x), std::round(at.y)};
	DsStyle::TrackedText(dl, f, size, {at.x + std::max(1.0f, size * 0.05f), at.y + std::max(1.0f, size * 0.06f)}, IM_COL32(0, 0, 0, static_cast<int>(210 * alpha)),
	                     t.c_str(), tracking);
	const int v0 = dl->VtxBuffer.Size;
	DsStyle::TrackedText(dl, f, size, at, IM_COL32(255, 255, 255, static_cast<int>(255 * std::clamp(alpha, 0.0f, 1.0f))), t.c_str(), tracking);
	ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, {at.x, at.y + size * 0.15f}, {at.x, at.y + size}, C(light, 1), C(deep, 1));
	return DsStyle::TrackedWidth(f, size, t.c_str(), tracking);
}
// Plain text with a soft dark shadow (whole pixels).
void Ink(ImDrawList* dl, ImFont* f, float size, ImVec2 at, ImU32 col, const std::string& t, float wrap = 0.0f) {
	at              = {std::round(at.x), std::round(at.y)};
	const int alpha = static_cast<int>((col >> IM_COL32_A_SHIFT) & 0xFF);
	dl->AddText(f, size, {at.x + 1, at.y + 2}, IM_COL32(0, 0, 0, alpha * 3 / 4), t.c_str(), nullptr, wrap);
	dl->AddText(f, size, at, col, t.c_str(), nullptr, wrap);
}

// The panel: a soft shadow, dark semi-transparent stone (light from the top), a bone hairline outside and a gold one
// inside, small gold brackets and rhombi in the corners, a little crest (rhombus and fading lines) at the top's middle, and
// every ~7 s a light running along the top edge and back along the bottom one. `since`: seconds since it appeared (the
// first run of the light comes at once).
// (hud-br) The in-game panels (Sala PVP, Bot aleatorio, Contrarreloj) live in the bottom-right corner, 3 % from the
// edges, stacked upwards without overlapping (each frame the first one asking takes the bottom). Semi-transparent:
// Panel(alpha kHudPanel) gives a background of ~0.45 and a faint border; their text is drawn at kHudInk.
constexpr float kHudPanel = 0.52f, kHudInk = 0.85f;
ImVec2 CornerSlot(float width, float height, float w, float h, float unit) {
	static int   frame = -1;
	static float used  = 0.0f;
	if (ImGui::GetFrameCount() != frame) frame = ImGui::GetFrameCount(), used = 0.0f;
	const ImVec2 p {std::round(width - width * 0.03f - w), std::round(height - height * 0.03f - used - h)};
	used += h + std::round(12 * unit);
	return p;
}
void Panel(ImDrawList* dl, ImVec2 a, ImVec2 b, float unit, float alpha, float time, float since = 99.0f) {
	a             = {std::round(a.x), std::round(a.y)};
	b             = {std::round(b.x), std::round(b.y)};
	const float t = std::max(1.0f, std::round(unit));
	for (int k = 4; k >= 1; k--) {
		const float e = static_cast<float>(k) * 3.0f * unit;
		dl->AddRectFilled({a.x - e, a.y - e + 5 * unit}, {b.x + e, b.y + e + 6 * unit}, IM_COL32(0, 0, 0, static_cast<int>(22 * alpha)), e);
	}
	dl->AddRectFilledMultiColor(a, b, C({24, 26, 33}, alpha * 0.86f), C({24, 26, 33}, alpha * 0.86f), C(kInk, alpha * 0.93f), C(kInk, alpha * 0.93f));
	const float hh = std::min(90.0f * unit, (b.y - a.y) * 0.5f);
	dl->AddRectFilledMultiColor(a, {b.x, a.y + hh}, C({120, 128, 150}, alpha * 0.07f), C({120, 128, 150}, alpha * 0.07f), C({120, 128, 150}, 0), C({120, 128, 150}, 0));
	dl->AddRect(a, b, C(kBoneDim, alpha * 0.60f), 0, 0, t);
	dl->AddRect({a.x + 5 * t, a.y + 5 * t}, {b.x - 5 * t, b.y - 5 * t}, C(kGold, alpha * 0.38f), 0, 0, t);
	const float br = std::round(16 * unit);
	for (int q = 0; q < 4; q++) {
		const ImVec2 p {q & 1 ? b.x - 5 * t : a.x + 5 * t, q & 2 ? b.y - 5 * t : a.y + 5 * t};
		const float  sx = q & 1 ? -1.0f : 1.0f, sy = q & 2 ? -1.0f : 1.0f;
		dl->AddLine(p, {p.x + sx * br, p.y}, C(kGoldHi, alpha * 0.85f), 2 * t);
		dl->AddLine(p, {p.x, p.y + sy * br}, C(kGoldHi, alpha * 0.85f), 2 * t);
		DsStyle::Rhombus(dl, {q & 1 ? b.x : a.x, q & 2 ? b.y : a.y}, 5 * unit, C(kGoldHi, alpha * 0.95f));
	}
	{ // the crest on the top edge
		const float cx = std::round((a.x + b.x) * 0.5f), w = std::min(70 * unit, (b.x - a.x) * 0.2f);
		dl->AddRectFilledMultiColor({cx - w, a.y - t}, {cx - 8 * unit, a.y + t}, C(kGoldHi, 0), C(kGoldHi, alpha * 0.9f), C(kGoldHi, alpha * 0.9f), C(kGoldHi, 0));
		dl->AddRectFilledMultiColor({cx + 8 * unit, a.y - t}, {cx + w, a.y + t}, C(kGoldHi, alpha * 0.9f), C(kGoldHi, 0), C(kGoldHi, 0), C(kGoldHi, alpha * 0.9f));
		DsStyle::Rhombus(dl, {cx, a.y}, 7 * unit, C(kInk, alpha));
		DsStyle::Rhombus(dl, {cx, a.y}, 7 * unit, C(kGoldHi, alpha), false);
		DsStyle::Rhombus(dl, {cx, a.y}, 3 * unit, C(kSoul, alpha * (0.6f + 0.4f * DsStyle::Breath(time, 2.0f))));
	}
	// The running light: once on appearing, then every 7 s.
	const float cyc = since < 1.6f ? since - 0.2f : std::fmod(time, 7.0f);
	if (const float p = cyc / 1.4f; p > 0.0f && p < 1.0f) {
		const float k = alpha * std::sin(p * 3.14159f), len = std::min(110 * unit, (b.x - a.x) * 0.25f);
		for (int e = 0; e < 2; e++) {
			const float y = e == 0 ? a.y : b.y, xc = e == 0 ? a.x + (b.x - a.x) * p : b.x - (b.x - a.x) * p;
			const float x0 = std::max(a.x, xc - len), x1 = std::min(b.x, xc + len);
			dl->AddRectFilledMultiColor({x0, y - 3 * t}, {xc, y + 3 * t}, C(kGoldHi, 0), C(kGoldHi, k * 0.22f), C(kGoldHi, k * 0.22f), C(kGoldHi, 0));
			dl->AddRectFilledMultiColor({xc, y - 3 * t}, {x1, y + 3 * t}, C(kGoldHi, k * 0.22f), C(kGoldHi, 0), C(kGoldHi, 0), C(kGoldHi, k * 0.22f));
			dl->AddRectFilledMultiColor({x0, y - 0.5f * t}, {xc, y + 0.5f * t}, C(kGoldLight, 0), C(kGoldLight, k), C(kGoldLight, k), C(kGoldLight, 0));
			dl->AddRectFilledMultiColor({xc, y - 0.5f * t}, {x1, y + 0.5f * t}, C(kGoldLight, k), C(kGoldLight, 0), C(kGoldLight, 0), C(kGoldLight, k));
		}
	}
}

// The central band of the games' "VICTORY ACHIEVED" / "YOU DIED": black, soft at its four edges, `bh` high on each side
// of cy, `bw` wide.
void Band(ImDrawList* dl, float cx, float cy, float bw, float bh, float alpha, Rgb tint = {0, 0, 0}) {
	const float x0 = cx - bw * 0.5f, x1 = cx + bw * 0.5f, fade = bw * 0.26f;
	const ImU32 k0 = C(tint, 0), k1 = C(tint, alpha);
	for (int half = 0; half < 2; half++) {
		const float y0 = half == 0 ? cy - bh : cy, y1 = half == 0 ? cy : cy + bh;
		const ImU32 top = half == 0 ? k0 : k1, bot = half == 0 ? k1 : k0;
		dl->AddRectFilledMultiColor({x0, y0}, {x0 + fade, y1}, k0, top, bot, k0);
		dl->AddRectFilledMultiColor({x0 + fade, y0}, {x1 - fade, y1}, top, top, bot, bot);
		dl->AddRectFilledMultiColor({x1 - fade, y0}, {x1, y1}, top, k0, k0, bot);
	}
}
// The banner's title: centred at (cx, y), a glow of the metal around it, a short flash at its start, the letter spacing
// opening slowly with `open` (0..1). Returns its width.
float BannerTitle(ImDrawList* dl, ImFont* f, float size, float cx, float y, const std::string& text, float alpha, float t, float open, Rgb light,
                  Rgb deep) {
	const bool  latin = Script(text) == 0;
	const float tr    = std::round(size * (latin ? 0.08f + 0.07f * open : 0.02f));
	const float w     = DsStyle::TrackedWidth(f, size, text.c_str(), tr);
	const float x     = std::round(cx - w * 0.5f);
	const float flash = std::exp(-t * 3.5f) * Smooth(0.0f, 0.25f, t);
	for (int d = 0; d < 8; d++) {
		const float an = static_cast<float>(d) * 0.785398f, r = size * 0.09f;
		DsStyle::TrackedText(dl, f, size, {x + std::cos(an) * r, y + std::sin(an) * r}, C(deep, alpha * (0.06f + 0.10f * flash)), text.c_str(), tr);
	}
	Heading(dl, f, size, {x, y}, text, alpha, tr, light, deep);
	if (flash > 0.02f) DsStyle::TrackedText(dl, f, size, {x, y}, IM_COL32(255, 250, 235, static_cast<int>(110 * alpha * flash)), text.c_str(), tr);
	return w;
}
// Embers (warm) and soul motes (pale) rising through a rect, a fixed cycle each (no state).
void Ash(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha, float time, int count, float unit, bool red = false) {
	for (int i = 0; i < count; i++) {
		const float r0 = DsStyle::Hash(i * 3 + 1), r1 = DsStyle::Hash(i * 3 + 2);
		const float ph = std::fmod(r1 + time * (0.16f + 0.22f * r0), 1.0f);
		const float x  = a.x + (b.x - a.x) * r0 + std::sin(time * (0.6f + r1) + static_cast<float>(i)) * 14.0f * unit;
		const float y  = b.y - (b.y - a.y) * ph;
		const float k  = alpha * std::sin(ph * 3.14159f) * (0.55f + 0.45f * std::sin(time * (6.0f + 4.0f * r1) + static_cast<float>(i)));
		const float r  = (0.9f + 1.4f * r1) * unit;
		const bool  soul = !red && (i % 3) == 0;
		const Rgb   hue  = soul ? kSoul : red ? Rgb {255, 96, 60} : kCandle;
		dl->AddCircleFilled({x, y}, r * 3.2f, C(hue, k * 0.16f), 10);
		dl->AddCircleFilled({x, y}, r, soul ? C({224, 234, 255}, k) : C({255, 236, 200}, k), 8);
	}
}
// A medallion for an item kind of the gifts (W weapon, A armour, R ring, M magic, else a consumable).
DsStyle::Icon IconFor(char kind) {
	switch (kind) {
		case 'W': return DsStyle::Icon::Sword;
		case 'A': return DsStyle::Icon::Helm;
		case 'R': return DsStyle::Icon::Ring;
		case 'M': return DsStyle::Icon::Flame;
		case 'S': return DsStyle::Icon::Soul;
		default: return DsStyle::Icon::Potion;
	}
}

// ---- (souls-ui) The countdown's bells: deep bronze bells with a hall's reverberation, one strike on each number
// (5, 4, 3, 2, 1) and, at zero, a stronger and lower one with a boom under it and a metal shimmer. One WAV for the whole
// countdown (so no strike cuts the last one's tail, and the timing does not depend on the frames), synthesized here (no
// file, no third-party sound), made on a worker thread when the online starts and again only if the launcher's volume
// (volumen_general) changed; scaled to it after normalizing (never clipped). While it plays, the chat's chime waits.
namespace Bell {
std::mutex                            g_m;
std::shared_ptr<std::vector<uint8_t>> g_wav, g_playing; // the countdown; the one PlaySoundW is reading
float                                 g_made_for = -1.0f; // the volume g_wav was made for
bool                                  g_building = false;
std::atomic<int64_t>                  g_busy_until {0}; // steady ms: the chime waits until then

std::vector<uint8_t> Make(float volume) {
	constexpr int   kRate = 44100;
	constexpr float kPi2  = 6.2831853f;
	const float     len   = 10.0f;
	const int       n     = static_cast<int>(len * kRate);
	std::vector<float> dry(static_cast<size_t>(n), 0.0f);
	uint32_t           seed = 0x2545F491u;
	const auto         noise = [&] {
        seed ^= seed << 13u;
        seed ^= seed >> 17u;
        seed ^= seed << 5u;
        return static_cast<float>(seed & 0xffffu) / 32767.5f - 1.0f;
	};
	// A bell's partials (minor-third bell: hum, prime, tierce, quint, nominal, upper ones): ratio, level, decay (1/s).
	struct Partial {
		float r, a, d;
	};
	static const Partial kBell[] = {{0.5f, 0.55f, 0.75f}, {1.0f, 1.0f, 1.25f}, {1.19f, 0.42f, 1.9f}, {1.5f, 0.28f, 2.4f}, {2.0f, 0.50f, 2.9f},
	                                {2.51f, 0.22f, 3.8f}, {2.66f, 0.18f, 4.2f}, {3.01f, 0.14f, 5.0f}, {4.07f, 0.09f, 7.0f}, {5.42f, 0.06f, 9.5f}};
	const auto strike = [&](float at, float f0, float amp, float sustain, bool last) {
		const int s0 = static_cast<int>(at * kRate), m = std::min(n - s0, static_cast<int>((last ? 6.5f : 3.6f) * kRate));
		float     thump_phase = 0.0f, prev = 0.0f;
		for (int i = 0; i < m; i++) {
			const float u = static_cast<float>(i) / kRate;
			float       v = 0.0f;
			for (int k = 0; k < 10; k++) {
				const Partial& p   = kBell[k];
				const float    env = std::exp(-p.d * u / sustain);
				if (env < 1e-4f) continue;
				v += p.a * env * std::sin(kPi2 * f0 * p.r * u + static_cast<float>(k));
				if (k < 5) v += p.a * 0.35f * env * std::sin(kPi2 * f0 * p.r * 1.0021f * u); // a slow beat: the bronze's warmth
			}
			v *= std::min(1.0f, u * 500.0f); // 2 ms attack: no click
			// The hammer's metal tick (bright noise, a few ms) and the low thump of the strike.
			if (u < 0.06f) {
				const float w = noise(), hp = w - prev;
				prev = w;
				v += hp * 0.30f * std::exp(-u * 160.0f) * (last ? 1.4f : 1.0f);
			}
			const float tf = last ? 30.0f + 62.0f * std::exp(-u * 18.0f) : 44.0f + 50.0f * std::exp(-u * 28.0f);
			thump_phase += kPi2 * tf / kRate;
			v += (last ? 1.05f : 0.6f) * std::min(1.0f, u * 400.0f) * std::exp(-u * (last ? 5.5f : 13.0f)) * std::sin(thump_phase);
			if (last) { // a shimmer of high metal, and the hum an octave under
				for (int k = 0; k < 6; k++)
					v += 0.022f * std::exp(-u * (2.2f + 0.4f * k)) * std::sin(kPi2 * (1870.0f + 413.0f * k + 37.0f * k * k) * u + k);
				v += 0.35f * std::exp(-u * 0.55f) * std::min(1.0f, u * 60.0f) * std::sin(kPi2 * f0 * 0.25f * u);
			}
			dry[static_cast<size_t>(s0 + i)] += amp * v;
		}
	};
	for (int k = 0; k < 5; k++) strike(static_cast<float>(k), 110.0f, k == 4 ? 0.95f : 0.8f, 1.0f, false); // A2: 5, 4, 3, 2, 1
	strike(5.0f, 73.42f, 1.5f, 1.8f, true);                                                                  // D2: zero
	// The hall: Freeverb-style (8 damped combs, 4 all-passes per side), 25 ms pre-delay; the right side's delays longer.
	std::vector<int16_t> pcm(static_cast<size_t>(n) * 2);
	std::vector<float>   out(static_cast<size_t>(n) * 2);
	const int            pre = kRate * 25 / 1000;
	for (int side = 0; side < 2; side++) {
		static const int kComb[8] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617}, kAll[4] = {556, 441, 341, 225};
		std::vector<float> comb[8], all[4];
		int                ci[8] = {}, ai[4] = {};
		float              store[8] = {};
		for (int k = 0; k < 8; k++) comb[k].assign(static_cast<size_t>(kComb[k] + side * 23), 0.0f);
		for (int k = 0; k < 4; k++) all[k].assign(static_cast<size_t>(kAll[k] + side * 23), 0.0f);
		for (int i = 0; i < n; i++) {
			const float in  = i >= pre ? dry[static_cast<size_t>(i - pre)] * 0.015f : 0.0f;
			float       wet = 0.0f;
			for (int k = 0; k < 8; k++) {
				float& cell = comb[k][static_cast<size_t>(ci[k])];
				const float o = cell;
				store[k]      = o * 0.75f + store[k] * 0.25f; // damping
				cell          = in + store[k] * 0.86f;         // feedback: a large stone hall
				ci[k]         = (ci[k] + 1) % static_cast<int>(comb[k].size());
				wet += o;
			}
			for (int k = 0; k < 4; k++) {
				float&      cell = all[k][static_cast<size_t>(ai[k])];
				const float o    = cell;
				cell             = wet + o * 0.5f;
				wet              = o - wet;
				ai[k]            = (ai[k] + 1) % static_cast<int>(all[k].size());
			}
			out[static_cast<size_t>(i) * 2 + side] = dry[static_cast<size_t>(i)] * 0.85f + wet * 1.1f;
		}
	}
	// A slow fade over the last 1.5 s (the tail ends in silence, never cut), then normalized and set to the volume.
	float peak = 1e-6f;
	for (int i = 0; i < n; i++) {
		const float tail = std::clamp((len - static_cast<float>(i) / kRate) / 1.5f, 0.0f, 1.0f);
		for (int c = 0; c < 2; c++) {
			float& v = out[static_cast<size_t>(i) * 2 + c];
			v *= tail * tail;
			peak = std::max(peak, std::fabs(v));
		}
	}
	const float gain = std::clamp(0.45f * std::clamp(volume, 50.0f, 300.0f) / 100.0f, 0.1f, 0.92f) / peak;
	for (size_t i = 0; i < out.size(); i++) pcm[i] = static_cast<int16_t>(std::lround(std::clamp(out[i] * gain, -1.0f, 1.0f) * 32767.0f));
	std::vector<uint8_t> w;
	w.reserve(44 + pcm.size() * 2);
	const auto put32 = [&](uint32_t v) {
		for (int k = 0; k < 4; k++) w.push_back(static_cast<uint8_t>(v >> (8 * k)));
	};
	const auto put16 = [&](uint16_t v) {
		w.push_back(static_cast<uint8_t>(v));
		w.push_back(static_cast<uint8_t>(v >> 8));
	};
	const uint32_t bytes = static_cast<uint32_t>(pcm.size() * 2);
	for (char c: std::string("RIFF")) w.push_back(static_cast<uint8_t>(c));
	put32(36 + bytes);
	for (char c: std::string("WAVEfmt ")) w.push_back(static_cast<uint8_t>(c));
	put32(16);
	put16(1);
	put16(2);
	put32(kRate);
	put32(kRate * 4);
	put16(4);
	put16(16);
	for (char c: std::string("data")) w.push_back(static_cast<uint8_t>(c));
	put32(bytes);
	const auto* b = reinterpret_cast<const uint8_t*>(pcm.data());
	w.insert(w.end(), b, b + bytes);
	return w;
}
// Makes the bells for the launcher's volume now, on a worker thread, unless they are made (or being made) already.
void Prepare() {
	const float volume = g_saved.volume;
	{
		std::lock_guard lock(g_m);
		if (g_building || (g_wav != nullptr && g_made_for == volume)) return;
		g_building = true;
	}
	std::thread([volume] {
		auto wav = std::make_shared<std::vector<uint8_t>>(Make(volume));
		std::lock_guard lock(g_m);
		g_wav      = std::move(wav);
		g_made_for = volume;
		g_building = false;
	}).detach();
}
// The countdown starts: the whole of it plays from here (asynchronous). Not made yet: silent this time.
void Play() {
#if defined(_WIN32)
	std::shared_ptr<std::vector<uint8_t>> wav;
	{
		std::lock_guard lock(g_m);
		wav = g_wav;
		if (wav != nullptr) g_playing = wav; // (kept alive while PlaySoundW reads it)
	}
	Prepare(); // (the volume changed: the next one is made for it)
	if (wav == nullptr) return;
	const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	g_busy_until.store(now + 9000, std::memory_order_relaxed);
	PlaySoundW(reinterpret_cast<LPCWSTR>(wav->data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#endif
}
bool Busy() {
	const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	return now < g_busy_until.load(std::memory_order_relaxed);
}
} // namespace Bell

} // namespace SoulsUi
