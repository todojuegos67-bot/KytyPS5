// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (voz1) The voice chat's place in the port's overlay (the voice itself: ds-voz.cpp). Included by ds-menu.cpp after
// ChatUi and before ds-invocar.inc (the F3 list has the "Chat de voz" row and mutes players).
//  - (voz2) Open mic always, silenced by default: V (chat_voz_tecla in settings.ini; an SDL key name), the pad's mic
//    button (DualSense: SDL's MISC1; Xbox Series: Share) or START + Square (X) (ds-invocar.inc: START is already held
//    back for START + Cross) toggle my microphone Silenciado / Activo. None of these is taken from the game (V is not
//    in the game's keyboard map; MISC1 is no PS5 button). Silenced, the capture device is closed (nothing captured);
//    the others are still heard. chat_voz_micro=0/1 in settings.ini (0, silenced, the default).
//  - F3 list: the last row "Micro: Silenciado / Activo" toggles it (Enter / Cross); M / Square (X) on a player mutes
//    it. Saved at once in settings.ini (a worker thread writes the file). The voice chat itself (on / off) and the
//    volume are the launcher's.
//  - On the left of the screen: a small microphone (crossed out when silenced) while there is a session with voice,
//    and who is speaking (and "Tú") while someone speaks. Nothing is drawn, nor any overlay frame asked, without a
//    session with voice (WantsOverlay reads two atomics).
namespace VozUi {
namespace V = ::Port::Voz;

std::atomic<bool>        g_started {false};
std::atomic<SDL_Keycode> g_key {SDLK_v};
std::atomic<int>         g_pending {0}; // 1: mode / mutes changed (window thread): saved by the next Draw / Tick
std::atomic<bool>        g_noticed {false};
std::atomic<int>         g_save_game {-1}, g_save_voice {-1}; // (voz-vol) the F3 volume rows: to settings.ini (-1: unchanged)

std::string ServerHost() { return ::Port::Online::ServerHost(); }
std::string Token() { return ::Libs::Network::Online::Token(); }

std::string KeyLabel() { return SDL_GetKeyName(g_key.load()); } // "V" (chat_voz_tecla)

const char* MicName(bool on) { return on ? I18n::T("Activo") : I18n::T("Silenciado"); } // (voz2)

// settings.ini: chat_voz_micro, chat_voz_silenciados, chat_voz_aviso_visto (read again and written whole, off the frame).
void SaveNow() {
	const bool        mic    = V::MicOn();
	const std::string muted  = V::MutedCsv();
	const bool        notice = g_noticed.load();
	const int         game   = g_save_game.exchange(-1), voice = g_save_voice.exchange(-1); // (voz-vol)
	for (Settings* s: {&g_saved, &g_edit}) {
		s->voice_mic = mic, s->voice_muted = muted, s->voice_notice = s->voice_notice || notice;
		if (game >= 0) s->volume = static_cast<float>(game);
		if (voice >= 0) s->voice_volume = voice;
	}
	const std::string ini = g_rt.ini_path;
	std::thread([ini, mic, muted, notice, game, voice] {
		static std::mutex m;
		std::lock_guard   lock(m);
		Settings          on_disk;
		if (!LoadSettings(ini, &on_disk)) return;
		on_disk.voice_mic    = mic;
		on_disk.voice_muted  = muted;
		on_disk.voice_notice = on_disk.voice_notice || notice;
		if (game >= 0) on_disk.volume = static_cast<float>(game);
		if (voice >= 0) on_disk.voice_volume = voice;
		const bool ok = SaveSettings(ini, on_disk);
		if (game >= 0 || voice >= 0) { // (voz-vol)
			if (game >= 0) std::printf("[volumen-general] %d %% (F3) %s\n", game, ok ? "guardado en settings.ini" : "NO se pudo guardar settings.ini");
			if (voice >= 0) std::printf("[voz] volumen de las voces %d %% (F3) %s\n", voice, ok ? "guardado en settings.ini" : "NO se pudo guardar settings.ini");
			std::fflush(stdout);
		}
	}).detach();
}

// Once, from Presented: only with the online on and an account (the same as the F3 list).
void Start() {
	if (g_started.load(std::memory_order_relaxed) || !Invocar::Enabled()) return;
	if (g_started.exchange(true)) return;
	V::SetMode(g_saved.voice_mode);
	V::SetMicOn(g_saved.voice_mic); // (voz2) silenced unless chat_voz_micro=1
	V::SetVolume(g_saved.voice_volume);
	V::SetMuted(g_saved.voice_muted);
	g_noticed = g_saved.voice_notice;
	const SDL_Keycode k = SDL_GetKeyFromName(g_saved.voice_key.c_str());
	g_key               = k != SDLK_UNKNOWN ? k : SDLK_v;
	V::SetBump(&Bump);
	V::Start(&ServerHost, &Token);
}

// Every presented frame: two relaxed atomic loads (the first-time notice and a pending save).
void Tick() {
	if (!g_started.load(std::memory_order_relaxed)) return;
	if (g_pending.load(std::memory_order_relaxed) != 0 && g_pending.exchange(0) != 0) SaveNow();
	if (!g_noticed.load(std::memory_order_relaxed) && V::Active()) { // (privacy) told once, the first time it can hear me
		g_noticed = true;
		{
			std::lock_guard tl(ChatUi::g_cm);
			ChatUi::Toast(I18n::T("Chat de voz"),
			              V::MicOn() ? I18n::T("Tu micro está activo: te oyen los jugadores de tu sesión. Siléncialo con V (mando: botón del micro o START + Cuadrado) o en F3.")
			                         : I18n::T("Oyes a los jugadores de tu sesión; tu micro está silenciado. Actívalo con V (mando: botón del micro o START + Cuadrado) o en F3."),
			              true);
		}
		std::printf("[voz] aviso de privacidad mostrado (primera vez)\n");
		std::fflush(stdout);
		SaveNow();
		Bump();
	}
}

// (voz2) My microphone Silenciado <-> Activo: the F3 row, V, the pad's mic button, START + Square (window thread).
void ToggleMic() {
	if (!g_started.load() || V::GetMode() == V::kOff) return;
	const bool on = !V::MicOn();
	V::SetMicOn(on);
	g_pending = 1;
	{
		std::lock_guard tl(ChatUi::g_cm);
		ChatUi::Toast(I18n::T("Chat de voz"), on ? I18n::T("Micro activo") : I18n::T("Micro silenciado"), true);
	}
	Bump();
}
// (voz-vol) The F3 rows "Volumen del juego" / "Volumen de las voces" (Left / Right, D-pad): steps of 10, live at once
// (the game: PortLive::volumen, the same bar as the launcher / F2 menu, read by audio.cpp each grain; the voices:
// Port::Voz::SetVolume, its own WASAPI stream), and written to settings.ini by the next Tick (a worker thread).
// Independent: the game's gain is applied to the emulated audio ports only (audio.cpp); the voices never pass there.
int GameVolume() {
	const float live = PortLive::volumen.load(std::memory_order_relaxed);
	const float v    = live > 0.0f ? live * 100.0f : g_saved.volume;
	return static_cast<int>(std::lround(std::clamp(v, 50.0f, 300.0f)));
}
int VoiceVolume() { return V::GetVolume(); }
void StepGameVolume(int dir) {
	const int v = std::clamp((GameVolume() + 5) / 10 * 10 + dir * 10, 50, 300);
	PortLive::volumen = static_cast<float>(v) / 100.0f;
	g_save_game       = v;
	g_pending         = 1;
	Bump();
}
void StepVoiceVolume(int dir) {
	const int v = std::clamp((VoiceVolume() + 5) / 10 * 10 + dir * 10, 0, 300);
	V::SetVolume(v);
	g_save_voice = v;
	g_pending    = 1;
	Bump();
}
// A soulslike level bar: a dark groove with gold hairlines, the fill in shaded gold up to the level, a small rhombus at
// its end; the 100 % mark as a bone tick. lo-hi: the row's range.
void LevelBar(ImDrawList* dl, ImVec2 p0, ImVec2 p1, int value, int lo, int hi, float a, float unit, bool sel) {
	const float t  = std::clamp(static_cast<float>(value - lo) / static_cast<float>(hi - lo), 0.0f, 1.0f);
	const float x  = p0.x + (p1.x - p0.x) * t;
	const float my = (p0.y + p1.y) * 0.5f;
	dl->AddRectFilled(p0, p1, DsStyle::C(DsStyle::kInk, a * 0.85f), 2 * unit);
	if (x > p0.x + 1) dl->AddRectFilledMultiColor({p0.x + 1, p0.y + 1}, {x, p1.y - 1}, DsStyle::C(DsStyle::kGold, a * 0.55f), DsStyle::C(DsStyle::kGoldHi, a * (sel ? 0.95f : 0.75f)),
		                                          DsStyle::C(DsStyle::kGoldHi, a * (sel ? 0.95f : 0.75f)), DsStyle::C(DsStyle::kGold, a * 0.55f));
	dl->AddRect(p0, p1, DsStyle::C(DsStyle::kGold, a * (sel ? 0.7f : 0.4f)), 2 * unit, 0, std::max(1.0f, unit));
	if (lo < 100 && hi > 100) {
		const float tx = p0.x + (p1.x - p0.x) * (100.0f - lo) / static_cast<float>(hi - lo);
		dl->AddLine({tx, p0.y - 2 * unit}, {tx, p1.y + 2 * unit}, DsStyle::C(DsStyle::kBone, a * 0.6f), std::max(1.0f, unit));
	}
	DsStyle::Rhombus(dl, {x, my}, 4.5f * unit, DsStyle::C(sel ? DsStyle::kGoldHi : DsStyle::kBone, a));
}

bool ToggleMute(const std::string& name) {
	const bool on = V::ToggleMuted(name);
	std::printf("[voz] %s %s\n", name.c_str(), on ? "silenciado" : "ya no esta silenciado");
	std::fflush(stdout);
	g_pending = 1;
	return on;
}
// Window thread, first of all: V / the mic button toggle my microphone. Never takes the event (the game and the menus
// see it as before). Not while a text is typed (the chat): a "v" there is a letter.
void OnEvent(const SDL_Event& e, bool menu_open) {
	if (!g_started.load(std::memory_order_relaxed)) return;
	switch (e.type) {
		case SDL_KEYDOWN:
			if (e.key.repeat == 0 && !menu_open && e.key.keysym.sym == g_key.load() && SDL_IsTextInputActive() == SDL_FALSE) ToggleMic();
			break;
		case SDL_CONTROLLERBUTTONDOWN:
			if (e.cbutton.button == SDL_CONTROLLER_BUTTON_MISC1 && !menu_open) ToggleMic();
			break;
		default: break;
	}
}

// (voz2) the mic icon while there is a session with voice, and who speaks: two relaxed atomic loads
bool Wanted() { return V::IndicatorWanted() || V::Active(); }

// A small microphone: the capsule, the stand's arc, the foot.
void MicGlyph(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
	dl->AddRectFilled({c.x - s * 0.28f, c.y - s * 0.62f}, {c.x + s * 0.28f, c.y + s * 0.12f}, col, s * 0.28f);
	dl->PathArcTo({c.x, c.y - s * 0.12f}, s * 0.45f, 0.0f, 3.14159f, 12);
	dl->PathStroke(col, 0, std::max(1.0f, s * 0.1f));
	dl->AddLine({c.x, c.y + s * 0.33f}, {c.x, c.y + s * 0.55f}, col, std::max(1.0f, s * 0.1f));
	dl->AddLine({c.x - s * 0.22f, c.y + s * 0.55f}, {c.x + s * 0.22f, c.y + s * 0.55f}, col, std::max(1.0f, s * 0.1f));
}

// (voz2) My microphone's state: a small microphone, gold when active, dim and crossed out (red) when silenced.
void MicState(ImDrawList* dl, ImVec2 c, float unit, bool on) {
	dl->AddCircleFilled(c, 15 * unit, DsStyle::C(DsStyle::kInk, 0.72f), 20);
	dl->AddCircle(c, 15 * unit, DsStyle::C(DsStyle::kGold, on ? 0.55f : 0.3f), 20, std::max(1.0f, unit));
	MicGlyph(dl, c, 13.0f * unit, on ? DsStyle::C(DsStyle::kGoldHi, 0.95f) : DsStyle::C(DsStyle::kBoneDim, 0.8f));
	if (!on) dl->AddLine({c.x - 9 * unit, c.y + 9 * unit}, {c.x + 9 * unit, c.y - 9 * unit}, IM_COL32(230, 120, 100, 235), std::max(1.5f, 2.2f * unit));
}

// Who speaks: left side, under the middle, each name with a soul light that breathes with its voice; above them, my
// microphone's state (only while there is a session with voice).
void Draw(float width, float height) {
	if (!Wanted()) return;
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	auto*       dl   = ImGui::GetForegroundDrawList();
	if (V::Active()) MicState(dl, {std::round(46 * unit), std::round(height * 0.58f - 26 * unit)}, unit, V::MicOn());
	if (!V::IndicatorWanted()) return; // the icon alone: drawn again only when it changes (ds-voz.cpp Indicator bumps)
	const auto talkers = V::Talkers();
	if (talkers.empty()) {
		Bump();
		return;
	}
	const float ts = std::round(22 * unit), row = std::round(34 * unit), tm = static_cast<float>(Anim::Now());
	float       y  = std::round(height * 0.58f);
	for (const auto& t: talkers) {
		const std::string name = t.me ? std::string(I18n::T("Tú")) : t.name;
		ImFont*           nf   = SoulsUi::TextFor(name);
		const float       tw   = nf->CalcTextSizeA(ts, FLT_MAX, 0, name.c_str()).x;
		const ImVec2      p0 {std::round(28 * unit), y}, p1 {p0.x + tw + 70 * unit, y + row - 4 * unit};
		dl->AddRectFilledMultiColor(p0, p1, DsStyle::C(DsStyle::kInk, 0.78f), DsStyle::C(DsStyle::kInk, 0.0f), DsStyle::C(DsStyle::kInk, 0.0f),
		                            DsStyle::C(DsStyle::kInk, 0.78f));
		dl->AddLine({p0.x, p1.y}, {p1.x, p1.y}, DsStyle::C(DsStyle::kGold, 0.35f), std::max(1.0f, unit));
		const float  lv = std::clamp(t.level * 1.6f, 0.15f, 1.0f);
		const ImVec2 c {p0.x + 18 * unit, (p0.y + p1.y) * 0.5f};
		for (int g = 3; g >= 1; g--)
			dl->AddCircleFilled(c, 5.0f * unit * (0.8f + 0.55f * g), DsStyle::C(DsStyle::kSoul, 0.05f + 0.07f * lv * (0.7f + 0.3f * DsStyle::Breath(tm, 6.0f))), 16);
		MicGlyph(dl, c, 13.0f * unit, DsStyle::C(t.me ? DsStyle::kGoldHi : DsStyle::kSoul, 0.95f));
		SoulsUi::Ink(dl, nf, ts, {p0.x + 40 * unit, std::round((p0.y + p1.y - ts) * 0.5f)}, DsStyle::C(t.me ? DsStyle::kGoldHi : DsStyle::kBone, 0.95f), name);
		y += row;
	}
	Bump(); // while someone speaks the overlay keeps drawing (the light breathes); it stops 0.3 s after the last word
}

} // namespace VozUi
