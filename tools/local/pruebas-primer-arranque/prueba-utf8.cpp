// (primer-arranque) ds-settings.cpp Utf8Valido: a settings.ini saved as ANSI by hand (Notepad) told apart from UTF-8.
#include <cstdio>
#include <string>
#include "extraido-utf8.inc"
int main() {
	int fail = 0, ok = 0;
	const auto check = [&](const std::string& t, bool expected) {
		if (Utf8Valido(t) == expected) ok++;
		else if (++fail < 20) std::printf("FALLO utf8: [%s] -> %d\n", t.c_str(), !expected);
	};
	for (const char* t: {"D:\\Juegos\\Demon's Souls", "D:\\Juegos\\Dem\xC3\xB3n \xC3\xB1", "C:\\\xD0\x98\xD0\xB3\xD1\x80\xD1\x8B", "\xE3\x83\x87\xE3\x83\xA2",
	                     "\xF0\x9F\x98\x80", ""})
		check(t, true);
	for (const char* t: {"D:\\Juegos\\Dem\xF3n", "A\xF1o", "\xC3", "\xE3\x83", "\xF0\x9F\x98", "\x80", "\xC0\xAF", "\xFF"})
		check(t, false);
	std::printf("utf8: %d comprobaciones, %d fallos\n", ok + fail, fail);
	return fail == 0 ? 0 : 1;
}
