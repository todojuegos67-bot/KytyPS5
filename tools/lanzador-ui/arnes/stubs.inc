// (arnes) What the launcher's page asks of the rest of the port, answered with fixed data. Anything else stays unresolved
// (the linker ignores it): a script that reaches it stops there, with its name in the debugger.
static int g_arnes_shaders = 0; // 1: the shaders' panel as while they precompile
namespace Port {
void CloseSplash() {}
void RequestRestart(bool) {}
void NoteFirstFrame() {}
namespace Precompile {
View State() {
	View v;
	v.finished = true;
	v.playable = true;
	if (g_arnes_shaders != 0) {
		v.finished = false;
		v.running  = true;
		v.total    = 250;
		v.progress = std::fmod(g_arnes_time * 0.02, 1.0);
		v.done     = static_cast<int>(v.progress * 250);
		v.eta_s    = 600;
		v.text     = "Preparando los shaders para tu gr\xC3\xA1""fica\n";
	}
	return v;
}
void        Start() {}
void        Stop(bool) {}
void        SetAllThreads(bool) {}
bool        AllThreads() { return true; }
void        SetGame(const std::string&) {}
void        Choose(const std::string&, Settings*) {}
bool        CacheCurrent() { return true; }
const char* ShaderCacheId() { return "arnes"; }
std::string InstalledShaderCache() { return "arnes"; }
void        MarkPrecompileAfterUpdate(const std::filesystem::path&, const std::string&) {}
void        Configure(const Setup&) {}
std::string ToolProblem(const std::filesystem::path&) { return {}; }
} // namespace Precompile
namespace Steam {
bool         RunAddToSteamScript(const std::filesystem::path&, std::string*) { return false; }
bool         AddToSteam(const std::filesystem::path&, std::string*) { return false; }
ScriptResult RunAddToSteamPs1(const std::filesystem::path&, std::string*) { return ScriptResult::Added; }
bool         SteamIconRgba(int, std::vector<unsigned char>*) { return false; }
} // namespace Steam
namespace Update {
bool        CheckLatest(Release*, std::string* e) { *e = "arnes"; return false; }
bool        Download(const Release&, const fs::path&, const std::function<void(int64_t, int64_t)>&, const bool*, std::string*) { return false; }
bool        Writable(const fs::path&) { return true; }
Result      InstallZip(const fs::path&, const fs::path&, const std::string&, const fs::path&) { return {}; }
Result      RunElevated(const fs::path&, const std::vector<std::wstring>&) { return {}; }
} // namespace Update
namespace Online {
std::string ServerHost() { return "arnes"; }
void        PrefetchServer() {}
bool        Probe(const std::string&, std::string*) { return false; }
bool        Autostart() { return false; }
bool        FirewallReady() { return true; }
std::string ServerState(const std::string&) { return {}; }
std::string InvokeGroup() { return "todojuegos67"; }
void        SetInvokeGroup(const std::string&) {}
bool        Ranking(const std::string&, const std::string&, RankingState* r) {
	const char* n[5] = {"portador", "Ostrava", "Astraea", "Biorr", "Yuria"};
	for (int i = 0; i < 5; i++) r->top.push_back({i + 1, n[i], 4200 - i * 730, 0});
	return true;
}
RegResult    RegisterAccount(const std::string&, const std::string&, const std::string&, std::string*) { return kRegNoAnswer; }
RegResult    LoginAccount(const std::string&, const std::string&, const std::string&, std::string*) { return kRegNoAnswer; }
ChangeResult ChangePassword(const std::string&, const std::string&, const std::string&, const std::string&, std::string*) { return kChgNoAnswer; }
bool         Chat(const std::string&, const std::string&, const std::string&, const std::string&, const std::string&, std::vector<ChatMessage>*, std::vector<std::string>*, std::string*) { return false; }
std::string  LanIp() { return "192.168.1.2"; }
std::string  PublicIp() { return {}; }
bool         EnsureHost(int) { return false; }
void         StopServer() {}
bool         SetAutostart(bool, int) { return false; }
bool         AddFirewallRule(int) { return false; }
void         SetRandoAdopta(bool) {}
} // namespace Online
namespace Voz {
void SetMode(int) {}
int  GetMode() { return 0; }
void SetVolume(int) {}
int  GetVolume() { return 100; }
void SetBump(void (*)()) {}
bool IndicatorWanted() { return false; }
bool Active() { return false; }
bool MicOn() { return false; }
bool ServerHasVoice() { return false; }
std::vector<Talker>      Talkers() { return {}; }
std::vector<std::string> Peers() { return {}; }
bool IsMuted(const std::string&) { return false; }
} // namespace Voz
} // namespace Port
namespace Libs::Trophy {
bool        IsUnlocked(int) { return false; }
void        SetBlocker(const char* (*)()) {}
bool        Snapshot(std::vector<Info>*, std::vector<int>*) { return false; }
bool        GetInfo(int, Info*) { return false; }
int         Count() { return 0; }
void        Preload() {}
bool        UnlockTimes(std::map<int, int64_t>*) { return false; }
void        RandoMedal(int size, std::vector<uint8_t>* o) { o->assign(static_cast<size_t>(size) * size * 4, 160); }
void        RandoMedal(int size, int, std::vector<uint8_t>* o) { RandoMedal(size, o); }
void        PortMedal(int size, int, std::vector<uint8_t>* o) { RandoMedal(size, o); }
int         TrySnapshot(std::vector<Info>*, std::map<int, int64_t>*) { return 0; }
std::string GameTitle() { return "Demon's Souls"; }
} // namespace Libs::Trophy

static void ArnesRuntime(const std::string& ini) {
	using namespace Port;
	g_rt                = {};
	g_rt.exe_dir        = "./";
	g_rt.ini_path       = ini;
	g_rt.image_path     = std::string(ARNES_RAIZ) + "/fondo-launcher.jpg";
	g_rt.pc.gpu         = "NVIDIA GeForce RTX 5080";
	g_rt.pc.vram        = 16ull << 30;
	g_rt.pc.cpu         = "AMD Ryzen 9 9950X3D 16-Core Processor";
	g_rt.pc.ram_gb      = 64;
	g_rt.pc.screen_h    = 1440;
	g_rt.pc.screen_w    = 2560;
	g_rt.pc.refresh_hz  = 240;
	g_rt.pc.cpu_cores   = 16;
	g_rt.pc.cpu_threads = 32;
	RecommendFor(&g_rt.pc);
	g_rt.exe_path     = "./Demon's Souls.exe";
	g_rt.is_game      = [](const std::string&) { return true; };
	g_rt.pick_folder  = [] { return std::string(); };
	g_rt.game_version = [](const std::string&, std::string* t, std::string* v) { *t = "PPSA01341", *v = "01.007.000"; return true; };
	Settings s;
	LoadSettings(ini, &s);
	if (s.game.empty()) s.game = "E:/demons souls remake/PPSA01341-app0";
	if (s.menu_language.empty()) s.menu_language = "es";
	I18n::SetLanguage(s.menu_language);
	g_saved = g_edit = s;
	g_rt.launched    = s;
}

// The fonts: Segoe UI is Windows' own; off-line, the closest free face there is (same proportions and stem weights).
static void ArnesFonts(const std::string& dir) {
	using namespace Port;
	const auto read = [](const std::string& f) {
		std::ifstream in(f, std::ios::binary);
		return new std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	};
	std::string* cz = read(std::string(ARNES_RAIZ) + "/src/port/cinzel.ttf");
#if defined(ARNES_VIEJO)
	auto& io = ImGui::GetIO();
	const auto load = [&](const char* name) {
		ImFontConfig cfg;
		cfg.OversampleH = cfg.OversampleV = 1;
		cfg.PixelSnapH                    = true;
		cfg.RasterizerMultiply            = 1.15f;
		return io.Fonts->AddFontFromFileTTF((dir + "/" + name).c_str(), 0.0f, &cfg);
	};
	g_font_body  = load("segoeui.ttf");
	g_font_semi  = load("seguisb.ttf");
	g_font_serif = g_font_semi;
	ImFontConfig cfg;
	cfg.FontDataOwnedByAtlas = false;
	cfg.OversampleH = cfg.OversampleV = 1;
	cfg.PixelSnapH                    = true;
	cfg.RasterizerMultiply            = 1.08f;
	cfg.GlyphExtraAdvanceX            = 2.0f;
	g_font_display                    = io.Fonts->AddFontFromMemoryTTF(cz->data(), static_cast<int>(cz->size()), 0.0f, &cfg);
#else
	LauncherFonts(dir, cz->data(), static_cast<int>(cz->size()));
#endif
}
