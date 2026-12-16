#ifndef LOCAL_WEAVE_SIN_MT_H
#define LOCAL_WEAVE_SIN_MT_H
// (traslado del weave, parte 3) KYTY_WEAVE=1 (el weave de DevList1454/KytyPS5 weave-base, GPL-2) y nuestro multihilo
// son excluyentes: con el weave pedido, nuestro MT queda apagado entero antes de que nada lo lea (KYTY_MT, KYTY_MT_*:
// KYTY_MT_WEAVE, la foto y su hilo lector Kyty.Foto, el reparto; KYTY_CACHE_MT, las caches MT). Con KYTY_WEAVE sin poner
// o 0 no se toca nada. Se llama al principio de main, antes de cualquier lectura de esas variables.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <stdlib.h>
#else
extern "C" char** environ; // NOLINT
#endif

namespace WeaveSinMt {

[[nodiscard]] inline bool WeavePedido() {
	const char* v = std::getenv("KYTY_WEAVE");
	return v != nullptr && *v != '\0' && std::strtoul(v, nullptr, 10) != 0;
}

[[nodiscard]] inline bool EsDelMt(const char* entrada) {
	return std::strncmp(entrada, "KYTY_MT=", 8) == 0 || std::strncmp(entrada, "KYTY_MT_", 8) == 0 ||
	       std::strncmp(entrada, "KYTY_CACHE_MT=", 14) == 0;
}

inline void Aplica() {
	if (!WeavePedido()) return;
#if defined(_WIN32)
	char** env = _environ;
#else
	char** env = environ;
#endif
	std::vector<std::string> nombres;
	for (char** e = env; e != nullptr && *e != nullptr; ++e) {
		if (!EsDelMt(*e)) continue;
		const char* igual = std::strchr(*e, '=');
		if (igual != nullptr) nombres.emplace_back(*e, static_cast<size_t>(igual - *e));
	}
	std::string quitadas;
	for (const auto& n: nombres) {
#if defined(_WIN32)
		(void)_putenv_s(n.c_str(), "");
#else
		(void)unsetenv(n.c_str());
#endif
		quitadas += (quitadas.empty() ? "" : " ") + n;
	}
	std::printf("[weave] KYTY_WEAVE=1: nuestro multihilo apagado (KYTY_MT*, KYTY_MT_WEAVE, la foto y Kyty.Foto)%s%s\n",
	            quitadas.empty() ? "" : "; quitadas: ", quitadas.c_str());
	std::fflush(stdout);
}

} // namespace WeaveSinMt

#endif // LOCAL_WEAVE_SIN_MT_H
