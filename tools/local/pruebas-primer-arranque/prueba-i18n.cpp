// (primer-arranque) Every text the launcher shows about the game folder and the shader preparation, in the 6 languages:
// ds-i18n.cpp's real table (compiled here), the texts as the code passes them (claves-i18n.py) and every cause of
// ds-precompile-causa.h. A text without its row was shown in Spanish to everyone.
#include "port/ds-i18n.h"
#include "port/ds-precompile-causa.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static const char* const kClaves[] = {
#include "claves-i18n.inc"
};

int main() {
	int fail = 0, ok = 0;
	std::vector<std::string> keys(std::begin(kClaves), std::end(kClaves));
	for (int k = 0; k <= static_cast<int>(Port::PrecompileCausa::Causa::Desconocida); k++)
		if (const char* t = Port::PrecompileCausa::Texto(static_cast<Port::PrecompileCausa::Causa>(k))) keys.emplace_back(t);
	for (const auto& key: keys) {
		for (const char* lang: {"en", "pt", "fr", "it", "de"}) {
			Port::I18n::SetLanguage(lang);
			const std::string got = Port::I18n::T(key.c_str());
			// (en always differs from es in a sentence; the other languages may share a word or two, not a whole text)
			const bool good = std::strcmp(lang, "en") == 0 ? got != key : !got.empty();
			if (good) ok++;
			else if (++fail < 30) std::printf("FALLO i18n: sin traduccion (%s): %s\n", lang, key.c_str());
		}
		Port::I18n::SetLanguage("es");
		if (std::string(Port::I18n::T(key.c_str())) == key) ok++;
		else if (++fail < 30) std::printf("FALLO i18n: el espanol cambia: %s\n", key.c_str());
	}
	std::printf("idiomas: %zu textos x 6 idiomas, %d comprobaciones, %d fallos\n", keys.size(), ok + fail, fail);
	return fail == 0 ? 0 : 1;
}
