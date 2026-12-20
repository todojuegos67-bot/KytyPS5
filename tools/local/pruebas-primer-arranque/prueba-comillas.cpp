// (precomp-causa) A path as one argument of kyty_shader_precompile.exe's command line (ds-main ComillasRuta, ds-precompile
// Quote): split again by Windows' rules (CommandLineToArgvW and the C runtime: 2n backslashes before a quote are n and the
// quote counts; 2n+1 are n and a literal quote), every path comes back whole: a drive's root "E:\", trailing backslashes,
// spaces, Unicode.
#include <cstdio>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;
#include "extraido-comillas.inc"

static std::vector<std::wstring> Split(const std::wstring& line) {
	std::vector<std::wstring> out;
	size_t                    i = 0;
	const size_t              n = line.size();
	for (;;) {
		while (i < n && (line[i] == L' ' || line[i] == L'\t')) i++;
		if (i >= n) break;
		std::wstring arg;
		bool         quoted = false;
		while (i < n) {
			size_t bs = 0;
			while (i < n && line[i] == L'\\') bs++, i++;
			if (i < n && line[i] == L'"') {
				arg.append(bs / 2, L'\\');
				if (bs % 2 == 1) {
					arg += L'"';
					i++;
				} else if (quoted && i + 1 < n && line[i + 1] == L'"') {
					arg += L'"';
					i += 2;
				} else {
					quoted = !quoted;
					i++;
				}
				continue;
			}
			arg.append(bs, L'\\');
			if (i >= n) break;
			if (!quoted && (line[i] == L' ' || line[i] == L'\t')) break;
			arg += line[i++];
		}
		out.push_back(arg);
	}
	return out;
}

int main() {
	int fail = 0, ok = 0;
	const auto check = [&](const std::wstring& path) {
		for (int which = 0; which < 2; which++) {
			const std::wstring q    = which == 0 ? ComillasRuta(path) : Quote(fs::path(path));
			const auto         args = Split(L"\"C:\\x\\kyty_shader_precompile.exe\" --game " + q + L" --seeds \"C:\\x\\s.seeds\" --status");
			const bool good = args.size() == 6 && args[2] == path && args[3] == L"--seeds" && args[4] == L"C:\\x\\s.seeds" && args[5] == L"--status";
			if (good) ok++;
			else if (++fail < 20) std::printf("FALLO comillas (%s): %ls -> %zu argumentos\n", which == 0 ? "ComillasRuta" : "Quote", path.c_str(), args.size());
		}
	};
	for (const wchar_t* p: {L"E:\\", L"E:\\\\", L"D:\\Juegos\\Demon's Souls", L"D:\\Juegos\\Demon's Souls\\", L"\\\\servidor\\juegos\\DS\\",
	                        L"C:\\Users\\Jos\u00e9\\Desktop\\Dem\u00f3n \u00f1", L"C:\\\u0418\u0433\u0440\u044b\\\u30c7\u30e2\u30f3\\",
	                        L"C:\\a b\\c d\\\\\\", L"C:\\%PATH%\\!x!\\^y&z"})
		check(p);
	std::mt19937 rng(42);
	const std::wstring letters = L"ab \\\\\\:'&%!^()[]\u00f1\u00e9\u0416\u65e5.-_";
	for (int n = 0; n < 20000; n++) {
		std::wstring p = L"C:\\";
		const int    len = 1 + static_cast<int>(rng() % 40);
		for (int k = 0; k < len; k++) p += letters[rng() % letters.size()];
		check(p);
	}
	std::printf("comillas: %d comprobaciones, %d fallos\n", ok + fail, fail);
	return fail == 0 ? 0 : 1;
}
