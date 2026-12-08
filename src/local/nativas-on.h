#pragma once
// (12-08e) Interruptor UNICO de las sombras nativas (KYTY_SOMBRAS_NATIVAS) y de las mallas nativas (KYTY_MALLA_NATIVA):
// todos los sitios del emulador leen estas dos funciones (antes cada uno leia la variable a su manera).
// ENCENDIDAS POR DEFECTO en Demon's Souls: el lanzador (port/ds-settings.cpp) pone las dos a "1" si no se han puesto, y
// "=0" las apaga (validadas por el usuario: logs 20261208-072242-664, viaje m02->m01->m06->m01->m02 sin cierres ni sombras
// raras, y 20261208-074724-840, calidad, 9,5 ms/f). En el emulador solo cuenta el valor ya puesto ("1" = encendida): otro
// juego, sin el lanzador de Demon's Souls, no las enciende (los ganchos y direcciones son de Demon's Souls 01.007.000).
#include <cstdlib>

namespace NativasOn {
[[nodiscard]] inline bool Uno(const char* k) {
	const char* v = std::getenv(k);
	return v != nullptr && v[0] == '1';
}
[[nodiscard]] inline bool Sombras() {
	static const bool on = Uno("KYTY_SOMBRAS_NATIVAS");
	return on;
}
[[nodiscard]] inline bool Malla() {
	static const bool on = Uno("KYTY_MALLA_NATIVA");
	return on;
}
} // namespace NativasOn
