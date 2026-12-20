// (primer-arranque) The game folder as a new player gives it, against the port's real code (ds-main.cpp's NormalizarRutaJuego,
// GameProblem, GameWarning, IsGame, FindGameRoot, CheckGamePath, TitleIdOf; ds-settings.h's IsGameImage, copied by
// extraer.py): strange names (spaces, accents, ñ, apostrophes, Cyrillic, CJK, emoji, cmd's special characters), the
// folder chosen one to three levels off, a file of the game chosen, quotes / spaces / separators around it, a drive
// unplugged, OneDrive without the files, a PKG, a damaged eboot.bin, no sce_sys, another game, a path too long.
// Windows' own calls are stand-ins here (their answers set by each case); everything else is the code that ships.
#include <nlohmann/json.hpp>

#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <locale>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using UINT  = unsigned;
using DWORD = unsigned long;
constexpr int MB_YESNO = 4, MB_ICONQUESTION = 0x20, MB_TOPMOST = 0x40000, IDYES = 6, IDNO = 7;

namespace {
// Windows' answers in this case.
bool g_drive_gone = false, g_cloud_only = false, g_long_paths = false;
int  g_answer = IDYES;
std::string g_message, g_asked;

std::wstring Wide(const std::string& s) { return fs::u8path(s).wstring(); }
std::string  Utf8(const std::wstring& w) {
    const auto u = fs::path(w).u8string();
    return {u.begin(), u.end()};
}
std::string Tr(const char* es) { return es; }
int MessageBoxW(void*, const wchar_t* text, const wchar_t*, int) {
	g_asked = Utf8(text);
	return g_answer;
}
void Message(const std::string& text) { g_message = text; }
bool UnidadNoDisponible(const fs::path&) { return g_drive_gone; }
bool NubeSinDescargar(const fs::path&) { return g_cloud_only; }
bool RutasLargasActivas() { return g_long_paths; }
struct GameVersion { std::string title; };
void ReadSfo(const fs::path&, GameVersion* v) { v->title.clear(); }
std::string ImageProblem(const std::string&, const fs::path&) { return "imagen"; }
} // namespace

namespace Port {
#include "extraido-settings-h.inc"
}

namespace {
std::string TitleIdOf(const fs::path& sys);
#include "extraido-ruta.inc"
}

static int g_fail = 0, g_ok = 0;
#define CHECK(cond, ...)                                                                                                         \
	do {                                                                                                                         \
		if (cond) {                                                                                                              \
			g_ok++;                                                                                                              \
		} else {                                                                                                                 \
			if (g_fail < 40) {                                                                                                   \
				std::printf("FALLO %s:%d: %s -- ", __FILE__, __LINE__, #cond);                                                 \
				std::printf(__VA_ARGS__);                                                                                        \
				std::printf("\n");                                                                                               \
			}                                                                                                                    \
			g_fail++;                                                                                                            \
		}                                                                                                                        \
	} while (0)

static std::string U8(const fs::path& p) {
	const auto u = p.u8string();
	return {u.begin(), u.end()};
}

static void Write(const fs::path& f, const std::string& bytes) {
	fs::create_directories(f.parent_path());
	std::ofstream(f, std::ios::binary) << bytes;
}

// A dumped game in `dir`: eboot.bin (an ELF or a PS5 SELF) and sce_sys/param.json of that title.
static void MakeGame(const fs::path& dir, const std::string& title = "PPSA01341", bool self = false) {
	Write(dir / "eboot.bin", self ? std::string("\x54\x14\xF5\xEE", 4) + std::string(60, '\0') : std::string("\x7F" "ELF", 4) + std::string(60, '\0'));
	Write(dir / "sce_sys" / "param.json", "{\"titleId\":\"" + title + "\",\"contentVersion\":\"01.007.000\"}");
}

static void Reset() {
	g_drive_gone = g_cloud_only = false;
	g_long_paths = false;
	g_answer     = IDYES;
	g_message.clear();
	g_asked.clear();
}

int main(int argc, char** argv) {
	std::setlocale(LC_ALL, "C.UTF-8");
	std::locale::global(std::locale("C.UTF-8"));
	const fs::path base = argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "pruebas-primer-arranque";
	fs::remove_all(base);
	const char sep = static_cast<char>(fs::path::preferred_separator);

	// 1. NormalizarRutaJuego as a string (Windows-style inputs are tested with the separator of this build).
	{
		const std::string S(1, sep);
		const struct {
			std::string in, out;
		} cases[] = {
		    {"  \"D:" + S + "Juegos" + S + "Demon's Souls\"  ", "D:" + S + "Juegos" + S + "Demon's Souls"},
		    {"'D:" + S + "Juegos'", "D:" + S + "Juegos"},
		    {"\"D:" + S + "Juegos", "D:" + S + "Juegos"},
		    {"D:" + S + "Juegos\"", "D:" + S + "Juegos"},
		    {"D:" + S + "Juegos" + S, "D:" + S + "Juegos"},
		    {"D:" + S + "Juegos" + S + S + S, "D:" + S + "Juegos"},
		    {"E:" + S, "E:" + S},
		    {"E:" + S + S, "E:" + S},
		    {"E:", "E:" + S},
		    {"\tE:" + S + "Año Demón\r\n", "E:" + S + "Año Demón"},
		    {std::string("D:") + (sep == '/' ? '\\' : '/') + "x" + (sep == '/' ? '\\' : '/') + "y", "D:" + S + "x" + S + "y"},
		    {"", ""},
		    {"   ", ""},
		    {"\"\"", ""},
		};
		for (const auto& c: cases) {
			const std::string got = NormalizarRutaJuego(c.in);
			CHECK(got == c.out, "Normalizar(%s) = [%s], se esperaba [%s]", c.in.c_str(), got.c_str(), c.out.c_str());
			CHECK(NormalizarRutaJuego(got) == got, "Normalizar no es estable en [%s]", got.c_str());
		}
	}

	// 2. The folder in every strange name, chosen every way.
	const std::vector<std::string> names = {
	    "Demon's Souls", "Demón Sóuls", "Año ñandú", "Juegos (PS5) [v1.07]", "a&b %PATH% !x! ^y; z,=+~#", "Игры", "デモンズソウル",
	    "Δαίμονας", "😀 juego", "espacios  dobles  dentro", "OneDrive - Personal", "Archivos de programa (x86)", "a.b.c", "PPSA01341-app",
	    "Ç ü ß ø å é è ê ë"};
	int folder = 0;
	for (const auto& name: names) {
		for (const bool self: {false, true}) {
			const fs::path top  = base / ("t" + std::to_string(folder++)) / fs::u8path(name);
			const fs::path game = top / "Juegos" / "PS5" / fs::u8path(name + " app");
			MakeGame(game, "PPSA01341", self);
			const std::string g = U8(game);
			Reset();
			CHECK(GameProblem(g).empty(), "juego bueno rechazado: %s -> %s", g.c_str(), GameProblem(g).c_str());
			CHECK(IsGame(g), "IsGame %s", g.c_str());
			CHECK(GameWarning(g).empty() || U8(game).size() + 156 > 259, "aviso de mas: %s", GameWarning(g).c_str());
			// Chosen 1, 2 and 3 levels above, sce_sys, eboot.bin, param.json: the game found.
			for (const fs::path& off: {game.parent_path(), game.parent_path().parent_path(), top, game / "sce_sys", game / "eboot.bin",
			                           game / "sce_sys" / "param.json"}) {
				const std::string found = FindGameRoot(U8(off));
				CHECK(found == g, "FindGameRoot(%s) = [%s], se esperaba [%s]", U8(off).c_str(), found.c_str(), g.c_str());
				std::string chosen = U8(off);
				Reset();
				CHECK(CheckGamePath(&chosen) && chosen == g, "CheckGamePath(%s) -> [%s] (%s)", U8(off).c_str(), chosen.c_str(), g_message.c_str());
				std::string declined = U8(off);
				Reset();
				g_answer = IDNO;
				CHECK(!CheckGamePath(&declined) && !g_message.empty(), "rechazado y sin mensaje: %s", U8(off).c_str());
			}
			// As pasted or typed: quotes, spaces, trailing separators.
			for (const std::string& typed: {"\"" + g + "\"", "  " + g + "  ", g + std::string(1, sep), "'" + g + "'", "\"" + g + std::string(1, sep) + "\"\r\n"}) {
				std::string t = typed;
				Reset();
				CHECK(CheckGamePath(&t) && t == g, "escrita [%s] -> [%s] (%s)", typed.c_str(), t.c_str(), g_message.c_str());
				CHECK(g_asked.empty(), "pregunto sin hacer falta: %s", g_asked.c_str());
			}
		}
	}

	// 3. What is wrong, said (never a good answer for a bad folder).
	{
		const fs::path root = base / "malos" / fs::u8path("Demón ñ");
		Reset();
		const std::string missing = U8(root / "no-existe");
		CHECK(GameProblem(missing).find("no existe") != std::string::npos, "%s", GameProblem(missing).c_str());
		g_drive_gone = true;
		CHECK(GameProblem(missing).find("unidad de esa carpeta no está conectada") != std::string::npos, "%s", GameProblem(missing).c_str());
		Reset();
		Write(root / "juego.pkg", "\x7F" "CNT");
		CHECK(GameProblem(U8(root / "juego.pkg")).find("PKG") != std::string::npos, "pkg");
		CHECK(FindGameRoot(U8(root / "juego.pkg")).empty(), "pkg: no se busca alrededor");
		Write(root / "danado" / "eboot.bin", "MZ\x90");
		fs::create_directories(root / "danado" / "sce_sys");
		CHECK(GameProblem(U8(root / "danado")).find("no es válido") != std::string::npos, "%s", GameProblem(U8(root / "danado")).c_str());
		Write(root / "vacio" / "eboot.bin", "");
		g_cloud_only = true;
		CHECK(GameProblem(U8(root / "vacio")).find("OneDrive") != std::string::npos, "%s", GameProblem(U8(root / "vacio")).c_str());
		Reset();
		Write(root / "sinsys" / "eboot.bin", std::string("\x7F" "ELF", 4));
		CHECK(GameProblem(U8(root / "sinsys")).find("sce_sys") != std::string::npos, "%s", GameProblem(U8(root / "sinsys")).c_str());
		MakeGame(root / "otro", "PPSA01476");
		CHECK(GameProblem(U8(root / "otro")).find("no es Demon's Souls") != std::string::npos, "%s", GameProblem(U8(root / "otro")).c_str());
		for (const char* id: {"PPSA01340", "PPSA01341", "PPSA01342"}) {
			MakeGame(root / id, id);
			CHECK(GameProblem(U8(root / id)).empty(), "%s rechazado", id);
		}
		fs::create_directories(root / "solo-carpetas" / "a" / "b" / "c" / "d");
		CHECK(FindGameRoot(U8(root / "solo-carpetas")).empty(), "encontro un juego donde no hay");
		CHECK(GameProblem("").find("sin elegir") != std::string::npos, "vacia");
		std::string empty;
		CHECK(!CheckGamePath(&empty) && !g_message.empty(), "vacia sin mensaje");
	}

	// 4. A path too long for Windows without long paths: warned (the game's deepest file is 155 characters below it).
	{
		fs::path deep = base / "largas";
		while (U8(deep).size() < 130) deep /= fs::u8path("carpeta con ñ y acentos áé");
		MakeGame(deep);
		Reset();
		CHECK(GameProblem(U8(deep)).empty(), "larga rechazada");
		CHECK(GameWarning(U8(deep)).find("demasiado larga") != std::string::npos, "sin aviso de ruta larga (%zu)", U8(deep).size());
		g_long_paths = true;
		CHECK(GameWarning(U8(deep)).empty(), "aviso con rutas largas activas");
		Reset();
		const fs::path shallow = base / "c";
		MakeGame(shallow);
		CHECK(GameWarning(U8(shallow)).empty(), "aviso en ruta corta: %s", GameWarning(U8(shallow)).c_str());
	}

	// 5. Random folders: thousands of names of random letters (Latin-1, Cyrillic, CJK, emoji, cmd's specials) and depths.
	{
		std::mt19937 rng(20261220);
		const std::vector<std::string> pieces = {"a", "Z", "0", " ", "ñ", "á", "Ü", "ß", "'", "&", "%", "!", "^", "(", ")", "[", "]",
		                                         "#", "+", "~", ",", ";", "=", "Д", "ж", "日", "本", "😀", "€", "-", "_", "."};
		for (int n = 0; n < 1500; n++) {
			std::string name;
			const int   len = 1 + static_cast<int>(rng() % 24);
			for (int k = 0; k < len; k++) name += pieces[rng() % pieces.size()];
			// (Windows' rules for a name: no trailing spaces or dots; its first letters may be anything else.)
			while (!name.empty() && (name.back() == ' ' || name.back() == '.')) name.pop_back();
			name = "x" + name;
			const int depth = static_cast<int>(rng() % 3);
			fs::path  top   = base / "azar" / std::to_string(n);
			fs::path  game  = top;
			for (int d = 0; d < depth; d++) game /= fs::u8path(name + std::to_string(d));
			game /= fs::u8path(name);
			MakeGame(game);
			const std::string g = U8(game);
			Reset();
			CHECK(IsGame(g), "azar IsGame [%s]", g.c_str());
			CHECK(FindGameRoot(U8(top)) == g, "azar FindGameRoot [%s] -> [%s]", U8(top).c_str(), FindGameRoot(U8(top)).c_str());
			const std::string tail  = rng() % 2 ? std::string(1, sep) : std::string();
			std::string       typed = rng() % 2 ? "\"" + g + tail + "\"" : "  " + g + tail + " \r\n";
			const std::string before = typed;
			CHECK(CheckGamePath(&typed) && typed == g, "azar escrita [%s] -> [%s] (%s)", before.c_str(), typed.c_str(), g_message.c_str());
		}
	}

	fs::remove_all(base);
	std::printf("ruta del juego: %d comprobaciones, %d fallos\n", g_ok + g_fail, g_fail);
	return g_fail == 0 ? 0 : 1;
}
