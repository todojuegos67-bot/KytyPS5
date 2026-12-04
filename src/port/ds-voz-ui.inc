// (voz1) The voice chat's place in the port's overlay (the voice itself: ds-voz.cpp). Included by ds-menu.cpp after
// ChatUi and before ds-invocar.inc (the F3 list has the "Chat de voz" row and mutes players).
//  - Talk: hold V (chat_voz_tecla in settings.ini; an SDL key name), or the pad's mic button (DualSense: SDL's MISC1;
//    Xbox Series: Share), or START + Square (X) (ds-invocar.inc: START is already held back for START + Cross).
//    None of these is taken from the game (V is not in the game's keyboard map; MISC1 is no PS5 button).
//  - F3 list: the last row "Chat de voz: ..." cycles Apagado -> Pulsar para hablar -> Micro abierto (Enter / Cross);
//    M / Square (X) on a player mutes it. Saved at once in settings.ini (a worker thread writes the file).
//  - A small indicator on the left of the screen: who is speaking (and "Tú"), only while someone speaks. Nothing is
//    drawn, nor any overlay frame asked, when nobody speaks (WantsOverlay reads one atomic).
namespace VozUi {
namespace V = ::Port::Voz;

std::atomic<bool>        g_started {false};
std::atomic<SDL_Keycode> g_key {SDLK_v};
std::atomic<int>         g_pending {0}; // 1: mode / mutes changed (window thread): saved by the next Draw / Tick
std::atomic<bool>        g_noticed {false};

std::string ServerHost() { return ::Port::Online::ServerHost(); }
std::string Token() { return ::Libs::Network::Online::Token(); }

std::string KeyLabel() { return SDL_GetKeyName(g_key.load()); } // "V" (chat_voz_tecla)

const char* ModeName(int m) {
	return m == V::kOff ? I18n::T("Apagado") : m == V::kOpen ? I18n::T("Micro abierto") : I18n::T("Pulsar para hablar");
}

// settings.ini: chat_voz, chat_voz_silenciados, chat_voz_aviso_visto (read again and written whole, off the frame).
void SaveNow() {
	const int         mode   = V::GetMode();
	const std::string muted  = V::MutedCsv();
	const bool        notice = g_noticed.load();
	for (Settings* s: {&g_saved, &g_edit}) s->voice_mode = mode, s->voice_muted = muted, s->voice_notice = s->voice_notice || notice;
	const std::string ini = g_rt.ini_path;
	std::thread([ini, mode, muted, notice] {
		static std::mutex m;
		std::lock_guard   lock(m);
		Settings          on_disk;
		if (!LoadSettings(ini, &on_disk)) return;
		on_disk.voice_mode   = mode;
		on_disk.voice_muted  = muted;
		on_disk.voice_notice = on_disk.voice_notice || notice;
		(void)SaveSettings(ini, on_disk);
	}).detach();
}

// Once, from Presented: only with the online on and an account (the same as the F3 list).
void Start() {
	if (g_started.load(std::memory_order_relaxed) || !Invocar::Enabled()) return;
	if (g_started.exchange(true)) return;
	V::SetMode(g_saved.voice_mode);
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
			              V::GetMode() == V::kOpen ? I18n::T("Micro abierto con los jugadores de tu sesión. Cámbialo o apágalo en F3.")
			                                       : I18n::T("Mantén V (mando: botón del micro o START + Cuadrado) para hablar con los jugadores de tu sesión. Apágalo en F3."),
			              true);
		}
		std::printf("[voz] aviso de privacidad mostrado (primera vez)\n");
		std::fflush(stdout);
		SaveNow();
		Bump();
	}
}

void Cycle() { // the F3 row (window thread)
	const int m = (V::GetMode() + 1) % 3;
	V::SetMode(m);
	g_pending = 1;
}
bool ToggleMute(const std::string& name) {
	const bool on = V::ToggleMuted(name);
	std::printf("[voz] %s %s\n", name.c_str(), on ? "silenciado" : "ya no esta silenciado");
	std::fflush(stdout);
	g_pending = 1;
	return on;
}
void PadTalk(bool down) {
	if (g_started.load()) V::SetTalk(1, down);
}

// Window thread, first of all: the push to talk. Never takes the event (the game and the menus see it as before).
void OnEvent(const SDL_Event& e, bool menu_open) {
	if (!g_started.load(std::memory_order_relaxed)) return;
	switch (e.type) {
		case SDL_KEYDOWN:
			if (e.key.repeat == 0 && !menu_open && e.key.keysym.sym == g_key.load()) V::SetTalk(0, true);
			break;
		case SDL_KEYUP:
			if (e.key.keysym.sym == g_key.load()) V::SetTalk(0, false);
			break;
		case SDL_CONTROLLERBUTTONDOWN:
			if (e.cbutton.button == SDL_CONTROLLER_BUTTON_MISC1 && !menu_open) V::SetTalk(1, true);
			break;
		case SDL_CONTROLLERBUTTONUP:
			if (e.cbutton.button == SDL_CONTROLLER_BUTTON_MISC1) V::SetTalk(1, false);
			break;
		case SDL_WINDOWEVENT:
			if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) V::SetTalk(0, false), V::SetTalk(1, false);
			break;
		default: break;
	}
}

bool Wanted() { return V::IndicatorWanted(); }

// A small microphone: the capsule, the stand's arc, the foot.
void MicGlyph(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
	dl->AddRectFilled({c.x - s * 0.28f, c.y - s * 0.62f}, {c.x + s * 0.28f, c.y + s * 0.12f}, col, s * 0.28f);
	dl->PathArcTo({c.x, c.y - s * 0.12f}, s * 0.45f, 0.0f, 3.14159f, 12);
	dl->PathStroke(col, 0, std::max(1.0f, s * 0.1f));
	dl->AddLine({c.x, c.y + s * 0.33f}, {c.x, c.y + s * 0.55f}, col, std::max(1.0f, s * 0.1f));
	dl->AddLine({c.x - s * 0.22f, c.y + s * 0.55f}, {c.x + s * 0.22f, c.y + s * 0.55f}, col, std::max(1.0f, s * 0.1f));
}

// Who speaks: left side, under the middle, each name with a soul light that breathes with its voice.
void Draw(float width, float height) {
	if (!Wanted()) return;
	const auto talkers = V::Talkers();
	if (talkers.empty()) {
		Bump();
		return;
	}
	const float unit = std::max(std::min(width / 1920.0f, height / 1080.0f), 0.5f);
	auto*       dl   = ImGui::GetForegroundDrawList();
	ImFont*     f    = SoulsUi::Text();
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
