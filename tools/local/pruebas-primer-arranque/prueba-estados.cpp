// (precomp-causa) pass-states.json inside kyty_shader_precompile.exe (kytyPassStates.inc, made by cmake/kyty-pass-states.cmake
// exactly as CMakeLists.txt does): the same bytes as the file, a JSON object with its "groups".
#include <nlohmann/json.hpp>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static const unsigned char kBytes[] = {
#include "kytyPassStates.inc"
};

int main(int argc, char** argv) {
	if (argc < 2) return 2;
	std::ifstream     in(argv[1], std::ios::binary);
	const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	const std::string inside(reinterpret_cast<const char*>(kBytes), sizeof(kBytes));
	int               fail = 0;
	if (file.empty() || inside != file) {
		std::printf("FALLO estados: la copia de dentro (%zu bytes) no es el archivo (%zu bytes)\n", inside.size(), file.size());
		fail++;
	}
	const auto json = nlohmann::json::parse(inside, nullptr, false);
	if (json.is_discarded() || !json.is_object() || !json.contains("groups") || !json["groups"].is_object() || json["groups"].empty()) {
		std::printf("FALLO estados: la copia de dentro no es un pass-states.json valido\n");
		fail++;
	}
	std::printf("pass-states.json dentro del precompilador: %zu bytes, %s\n", inside.size(), fail == 0 ? "igual que el archivo" : "MAL");
	return fail == 0 ? 0 : 1;
}
