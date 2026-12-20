#!/usr/bin/env bash
# (primer-arranque) The battery of a new player's first start, on Linux (no Windows needed): the game folder (strange
# names, chosen off, typed with quotes, drives, OneDrive, long paths), settings.ini in ANSI, the precompile's command line,
# pass-states.json inside the precompile program, why a precompile failed and what the run does then, and every text
# in the 6 languages. Against the port's real code (extraer.py copies its functions). Then the same battery against
# errors put in on purpose (mutar.py): each one must be caught.
#   tools/local/pruebas-primer-arranque/run.sh            all
#   SIN_MUTACIONES=1 tools/local/pruebas-primer-arranque/run.sh
set -u
AQUI=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$AQUI/../../.." && pwd)
CXX=${CXX:-g++}
NLOHMANN=${NLOHMANN:-}
for d in "$REPO/3rdparty/nlohmann_json/single_include" "$REPO/3rdparty/nlohmann_json/include" /home/claude/KytyPS5/3rdparty/nlohmann_json/single_include; do
	[ -z "$NLOHMANN" ] && [ -f "$d/nlohmann/json.hpp" ] && NLOHMANN=$d
done
[ -z "$NLOHMANN" ] && { echo "falta nlohmann/json.hpp (NLOHMANN=<carpeta>)"; exit 2; }
W=$(mktemp -d /tmp/pruebas-primer-arranque.XXXXXX)
trap 'rm -rf "$W"' EXIT

# bateria <overlay>: the battery with the files of <overlay> (a copy of some of the repo's, maybe with an error put in)
# over the repo's. 0 = everything passed.
bateria() {
	local O=$1 B=$1/build
	mkdir -p "$B"
	fuente() { if [ -f "$O/$1" ]; then echo "$O/$1"; else echo "$REPO/$1"; fi; }
	local MAIN SET SETH PRE I18N CMK
	MAIN=$(fuente src/port/ds-main.cpp); SET=$(fuente src/port/ds-settings.cpp); SETH=$(fuente src/port/ds-settings.h)
	PRE=$(fuente src/port/ds-precompile.cpp); I18N=$(fuente src/port/ds-i18n.cpp); CMK=$(fuente cmake/kyty-pass-states.cmake)
	python3 "$AQUI/extraer.py" "$MAIN" "$B/extraido-ruta.inc" \
		"std::string LowerExt(const fs::path& p) {" "std::string NormalizarRutaJuego(std::string path) {" \
		"std::string GameProblem(const std::string& path) {" "std::string GameWarning(const std::string& path) {" \
		"bool IsGame(const std::string& path) {" "std::string FindGameRoot(const std::string& path) {" \
		"bool CheckGamePath(std::string* game) {" "std::string TitleIdOf(const fs::path& sys) {" || return 1
	python3 "$AQUI/extraer.py" "$SETH" "$B/extraido-settings-h.inc" "inline bool IsGameImage(const std::string& path) {" || return 1
	python3 "$AQUI/extraer.py" "$SET" "$B/extraido-utf8.inc" "static bool Utf8Valido(const std::string& t) {" || return 1
	python3 "$AQUI/extraer.py" "$MAIN" "$B/extraido-comillas-a.inc" "std::wstring ComillasRuta(const std::wstring& w) {" || return 1
	python3 "$AQUI/extraer.py" "$PRE" "$B/extraido-comillas-b.inc" "std::wstring Quote(const fs::path& p) {" || return 1
	cat "$B/extraido-comillas-a.inc" "$B/extraido-comillas-b.inc" > "$B/extraido-comillas.inc"
	python3 "$AQUI/claves-i18n.py" "$B/claves-i18n.inc" "$B/extraido-ruta.inc" "$PRE" || return 1
	cat > "$B/estados.cmake" <<CM
include($CMK)
kyty_pass_states_inc("$REPO/tools/local/static-precompile/pass-states.json" "$B/kytyPassStates.inc")
CM
	cmake -P "$B/estados.cmake" > "$B/cmake.log" 2>&1 || { cat "$B/cmake.log"; return 1; }
	# (the cause header from the overlay: an error put in it)
	mkdir -p "$B/inc/port"
	cp "$(fuente src/port/ds-precompile-causa.h)" "$B/inc/port/ds-precompile-causa.h"
	local F="-std=c++20 -O1 -w -I$B -I$B/inc -I$REPO/src -I$NLOHMANN"
	local r=0 T="timeout 300"
	# (ds-i18n.cpp, the long one, compiled once unless the overlay has its own)
	local I18N_O="$W/ds-i18n.o"
	if [ "$I18N" != "$REPO/src/port/ds-i18n.cpp" ]; then I18N_O="$B/ds-i18n.o"; fi
	[ -f "$I18N_O" ] || $CXX $F -c "$I18N" -o "$I18N_O" || r=1
	$CXX $F "$AQUI/prueba-causa.cpp" -o "$B/causa" && $T "$B/causa" || r=1
	# (the code's own [ruta-juego] log lines kept in ruta.log)
	$CXX $F "$AQUI/prueba-ruta.cpp" -o "$B/ruta" && $T "$B/ruta" "$B/carpetas" > "$B/ruta.log" 2>&1 || r=1
	grep -E 'FALLO|comprobaciones' "$B/ruta.log"
	$CXX $F "$AQUI/prueba-comillas.cpp" -o "$B/comillas" && $T "$B/comillas" || r=1
	$CXX $F "$AQUI/prueba-utf8.cpp" -o "$B/utf8" && $T "$B/utf8" || { r=1; echo "FALLO utf8 (o no termina)"; }
	$CXX $F "$AQUI/prueba-i18n.cpp" "$I18N_O" -o "$B/i18n" && $T "$B/i18n" || r=1
	$CXX $F "$AQUI/prueba-estados.cpp" -o "$B/estados" && $T "$B/estados" "$REPO/tools/local/static-precompile/pass-states.json" || r=1
	return $r
}

echo "== bateria del primer arranque (codigo real)"
mkdir -p "$W/real"
if ! bateria "$W/real"; then
	echo "RESULTADO: HAY FALLOS"
	exit 1
fi
echo "== codigo real: 0 fallos"
[ "${SIN_MUTACIONES:-0}" = 1 ] && exit 0

# Errors put in on purpose: each must make the battery fail.
n=0; cazados=0
mutacion() { # <name> <file> <old> <new>
	n=$((n + 1))
	local O="$W/m$n"
	mkdir -p "$O/$(dirname "$2")"
	cp "$REPO/$2" "$O/$2"
	python3 "$AQUI/mutar.py" "$O/$2" "$3" "$4" || { echo "MUTACION $1: no se pudo meter"; return; }
	if bateria "$O" > "$O/salida.txt" 2>&1; then
		echo "MUTACION NO CAZADA: $1"
	else
		cazados=$((cazados + 1))
		echo "cazada: $1 ($(grep -m1 -E 'FALLO|error' "$O/salida.txt" | cut -c1-110))"
	fi
}
mutacion "sin reconocer la falta de semillas" src/port/ds-precompile-causa.h 'if (Contiene(log, "Shader seeds: cannot read")) return Causa::Semillas;' ''
mutacion "un antivirus que bloquea un momento para todo" src/port/ds-precompile-causa.h 'return intentos >= 2 || (c != Causa::SinEscritura && c != Causa::DiscoLleno && c != Causa::NoArranca);' 'return true;'
mutacion "nada funciona y no para" src/port/ds-precompile-causa.h 'if (bien == 0 && fallidos >= 3) return true;' 'if (bien == 0 && fallidos >= 3000) return true;'
mutacion "'out of memory' de los planes tomado por falta de memoria" src/port/ds-precompile-causa.h 'Contiene(log, "nearly out of memory")' 'Contiene(log, "out of memory")'
mutacion "comillas sin quitar" src/port/ds-main.cpp "((path.front() == '\"' && path.back() == '\"') ||" "(false ||"
mutacion "busqueda a 2 niveles" src/port/ds-main.cpp 'for (int depth = 0; depth < 3 && seen < 4000; depth++) {' 'for (int depth = 0; depth < 2 && seen < 4000; depth++) {'
mutacion "un archivo del juego elegido no lleva a su carpeta" src/port/ds-main.cpp 'fs::is_regular_file(p, ec) && ext != ".pkg"' 'false && ext != ".pkg"'
mutacion "unidad desconectada sin decir" src/port/ds-main.cpp 'if (!path.empty() && !fs::is_directory(p, ec) && UnidadNoDisponible(p))' 'if (false)'
mutacion "ruta larga sin aviso" src/port/ds-main.cpp 'Wide(path).size() + kDeepest > 259 && !RutasLargasActivas()' 'false'
mutacion "barra final sin quitar" src/port/ds-main.cpp 'while (path.size() > 3 && path.back() == sep) path.pop_back();' ''
mutacion "E:\\ sin doblar la barra (ComillasRuta)" src/port/ds-main.cpp "return L\"\\\"\" + w + std::wstring(n, L'\\\\') + L\"\\\"\";" 'return L"\"" + w + L"\"";'
mutacion "E:\\ sin doblar la barra (Quote)" src/port/ds-precompile.cpp "w.append(n, L'\\\\');" ''
mutacion "ANSI tomado por UTF-8" src/port/ds-settings.cpp 'if (n < 0 || i + static_cast<size_t>(n) >= t.size() + (n == 0 ? 1 : 0)) return false;' 'if (false) return false;'
mutacion "texto sin traducir" src/port/ds-i18n.cpp --borrar-linea '{{"Tu gráfica o su driver no tienen Vulkan 1.3'
mutacion "pass-states.json de dentro cortado" cmake/kyty-pass-states.cmake 'file(READ "${input}" hex HEX)' 'file(READ "${input}" hex HEX LIMIT 4000)'
echo "== errores metidos a proposito: $cazados de $n cazados"
[ "$cazados" = "$n" ] || { echo "RESULTADO: LA BATERIA NO CAZA TODO"; exit 1; }
echo "RESULTADO: 0 fallos; $n de $n errores cazados"
