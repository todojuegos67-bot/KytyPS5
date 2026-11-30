#pragma once
// (convar-ab) KYTY_CONVAR_AB (apagado por defecto): mide en el MISMO sitio, quieto, que convar del juego cuesta el render.
// Valor: ventanas separadas por '|', cada una una lista de "nombre:valor" separados por ','. Cada 10 s pasa a la ventana
// siguiente (en ciclo) y manda sus ordenes a la consola del motor ("+nombre valor", en el hilo del juego, como el comando
// gamecmd de live-control: loader/demonsSoulsWarp.h), una cada 4 flips. Linea "[convar-ab] ventana N (segundo S): ..." en
// cada cambio; [fps] y [medir-fases] (KYTY_MEDIR_FASES=1, por ventana) dan el coste. Al salir del proceso no se restaura
// nada: el juego vuelve a leer settings.ini en el siguiente arranque. No toca los ajustes del port.
// Ejemplo: KYTY_CONVAR_AB=sunShadowMaxDistance:250,r_enableAmbientShadowing:true|sunShadowMaxDistance:90|...
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "loader/demonsSoulsWarp.h"
#include "local/medir-fases.h"

namespace ConvarAb {

struct State {
	bool                                  ready = false;
	std::vector<std::vector<std::string>> windows;
	std::chrono::steady_clock::time_point t0 {};
	int                                   current = -1;
	size_t                                next    = 0; // la siguiente orden de la ventana actual
	uint32_t                              flips   = 0;
};
inline State g_state; // (hilo de render solo)

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		if (v == nullptr || *v == '\0') return false;
		auto&       s = g_state;
		std::string text(v);
		size_t      at = 0;
		while (at <= text.size() && s.windows.size() < 8) {
			const size_t end = std::min(text.find('|', at), text.size());
			std::vector<std::string> cmds;
			const std::string        window = text.substr(at, end - at);
			for (size_t a = 0; a <= window.size();) {
				const size_t b    = std::min(window.find(',', a), window.size());
				std::string  item = window.substr(a, b - a);
				if (const size_t c = item.find(':'); c != std::string::npos && c > 0)
					cmds.push_back("+" + item.substr(0, c) + " " + item.substr(c + 1));
				a = b + 1;
			}
			if (!cmds.empty()) s.windows.push_back(std::move(cmds));
			at = end + 1;
		}
		std::printf("[convar-ab] KYTY_CONVAR_AB: %zu ventanas de 10 s en ciclo\n", s.windows.size());
		for (size_t i = 0; i < s.windows.size(); ++i) {
			std::printf("[convar-ab]  ventana %zu:", i);
			for (const auto& c: s.windows[i]) std::printf(" \"%s\"", c.c_str());
			std::printf("\n");
		}
		std::fflush(stdout);
		return s.windows.size() >= 2;
	}();
	return on;
}

// Cada flip, hilo de render. Apagado: una carga.
inline void OnFlip() {
	if (!On()) return;
	auto&      s   = g_state;
	const auto now = std::chrono::steady_clock::now();
	if (!s.ready) s.ready = true, s.t0 = now;
	const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now - s.t0).count();
	const int  want = static_cast<int>((secs / 10) % static_cast<long long>(s.windows.size()));
	if (want != s.current) {
		s.current = want;
		s.next    = 0;
		s.flips   = 0;
		MedirFases::g_bda_side.store(3 + want, std::memory_order_relaxed);
		std::printf("[convar-ab] ventana %d (segundo %lld)\n", want, static_cast<long long>(secs));
		std::fflush(stdout);
	}
	const auto& cmds = s.windows[static_cast<size_t>(s.current)];
	if (s.next < cmds.size() && (s.flips++ % 4u) == 0) {
		const bool ok = Loader::DemonsSoulsWarp::QueueCommand(cmds[s.next]);
		std::printf("[convar-ab]  orden \"%s\"%s\n", cmds[s.next].c_str(), ok ? "" : " (NO se pudo: otra version del juego)");
		std::fflush(stdout);
		++s.next;
	}
}

} // namespace ConvarAb
