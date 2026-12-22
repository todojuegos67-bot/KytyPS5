#!/usr/bin/env bash
# (ram-23) Prueba de src/generate_translator_id.cmake: la identidad del traductor cambia con todo lo que cambia una traduccion y
# solo con eso. Sobre una copia de src/ (nada se toca en el arbol). Uso: prueba-traductor-id.sh [carpeta de trabajo]
set -euo pipefail
ROOT="$(cd "$(dirname "$(readlink -f "$0")")/../../.." && pwd)"
W="${1:-$(mktemp -d)}"; mkdir -p "$W"; rm -rf "$W/src"; cp -r "$ROOT/src" "$W/src"
GIT="$(command -v git)"; ok=0; mal=0
id() {
	cmake -D SOURCE_DIR="$W/src" -D OUTPUT_FILE="$W/id.h" -D LIST_FILE="$W/lista.txt" -D GIT_EXECUTABLE="${2-$GIT}" \
		-D GIT_WORKING_DIRECTORY="$ROOT" -D "COMPILER=${1-Clang 19 Windows Release}" -P "$ROOT/src/generate_translator_id.cmake" 2>/dev/null
	sed -n 's/#define KYTY_TRANSLATOR_ID "\(.*\)"/\1/p' "$W/id.h"
}
di() { if [ "$2" = 1 ]; then ok=$((ok + 1)); echo "bien: $1"; else mal=$((mal + 1)); echo "MAL:  $1"; fi; }
base="$(id)"; [ ${#base} = 32 ] && di "identidad de 32 digitos ($base, $(wc -l < "$W/lista.txt") fuentes)" 1 || di "identidad" 0
[ "$(id)" = "$base" ] && di "la misma dos veces" 1 || di "la misma dos veces" 0
cambia() { # descripcion, archivo, texto que se anade, esperado (distinta|igual)
	cp "$W/src/$2" "$W/guarda"; printf '%s\n' "$3" >> "$W/src/$2"; local n; n="$(id)"; cp "$W/guarda" "$W/src/$2"
	if [ "$4" = distinta ]; then [ "$n" != "$base" ] && di "$1" 1 || di "$1" 0; else [ "$n" = "$base" ] && di "$1" 1 || di "$1" 0; fi
}
P=graphics/host_gpu/renderer/pipeline/pipelineCache.cpp
# Toda fuente de la lista cuenta (menos pipelineCache.h, que se deja fuera a proposito).
faltan=0
while read -r f; do
	[ -n "$f" ] || continue
	case "$f" in */pipeline/pipelineCache.h) continue ;; esac
	cp "$f" "$W/guarda"; echo "// x" >> "$f"; [ "$(id)" != "$base" ] || { faltan=$((faltan + 1)); echo "no cuenta: $f"; }; cp "$W/guarda" "$f"
done < <(if [ "${RAPIDA:-0}" = 1 ]; then awk 'NR%9==1' "$W/lista.txt"; else cat "$W/lista.txt"; fi)
[ $faltan = 0 ] && di "cada fuente de la lista cambia la identidad" 1 || di "$faltan fuentes no cuentan" 0
id > /dev/null
cambia "un cambio en el render no la cambia" graphics/host_gpu/renderer/cache/bufferCache.h "// x" igual
cambia "ni en graphicContext.h" graphics/host_gpu/graphicContext.h "// x" igual
cambia "ni en pipelineCache.cpp fuera de las marcas" $P "// x" igual
cambia "ni en el lanzador" port/ds-settings.cpp "// x" igual
# Dentro de cada marca, si.
for n in 1 2 3 4 5; do
	cp "$W/src/$P" "$W/guarda"
	awk -v n=$n '{print} /\[traductor-id: principio\]/{if(++c==n) print "// cambiado"}' "$W/guarda" > "$W/src/$P"
	[ "$(id)" != "$base" ] && di "un cambio dentro de la marca $n la cambia" 1 || di "marca $n" 0
	cp "$W/guarda" "$W/src/$P"
done
# Una cabecera nueva, incluida desde otra del traductor, cuenta sola (y a dos pasos).
echo '#define X 1' > "$W/src/local/nueva-b.h"; echo '#include "nueva-b.h"' > "$W/src/local/nueva-a.h"
printf '#include "local/nueva-a.h"\n' >> "$W/src/graphics/shader/recompiler/ir/ShaderIR.h"
uno="$(id)"; echo '#define X 2' > "$W/src/local/nueva-b.h"; dos="$(id)"
[ "$uno" != "$base" ] && [ "$uno" != "$dos" ] && di "una cabecera nueva a dos pasos cuenta" 1 || di "cabecera nueva" 0
cp "$ROOT/src/graphics/shader/recompiler/ir/ShaderIR.h" "$W/src/graphics/shader/recompiler/ir/ShaderIR.h"
[ "$(id 'Clang 20 Windows Release')" != "$base" ] && di "otro compilador la cambia" 1 || di "compilador" 0
rm -rf "$W/lf"; cp -r "$W/src/graphics/shader" "$W/lf"; find "$W/src/graphics/shader" "$W/src/$P" -type f -exec sed -i 's/$/\r/' {} +
[ "$(id)" = "$base" ] && di "con finales de linea CRLF, la misma" 1 || di "CRLF" 0
rm -rf "$W/src/graphics/shader"; cp -r "$W/lf" "$W/src/graphics/shader"; cp "$ROOT/src/$P" "$W/src/$P"
[ "$(sed -n 's/.*KYTY_TRANSLATOR_SOURCES) != "\([0-9a-f]*\)".*/\1/p' "$W/src/$P")" = "$(id > /dev/null; sed -n 's/#define KYTY_TRANSLATOR_SOURCES "\(.*\)"/\1/p' "$W/id.h")" ] && di "la lista de builds viejas es de estas fuentes" 1 || di "la lista de builds viejas ya no es de estas fuentes (se puede quitar)" 1
# Lo que no se puede saber: sin identidad (y la cache va por el exe, como antes).
[ -z "$(id 'Clang 19 Windows Release' '')" ] && di "sin git: vacia" 1 || di "sin git" 0
cp "$W/src/$P" "$W/guarda"; sed -i '0,/\[traductor-id: fin\]/s///' "$W/src/$P"; [ -z "$(id)" ] && di "una marca sin cerrar: vacia" 1 || di "marca sin cerrar" 0
cp "$W/guarda" "$W/src/$P"
grep -q 'KYTY_LANE_LOCAL,' "$W/id.h" && grep -q 'KYTY_CUBE_SEAM_FIX' "$W/id.h" && ! grep -q 'KYTY_RTQ2_IBL' "$W/id.h" && di "los interruptores del traductor, en la clave" 1 || di "interruptores" 0
echo "$ok bien, $mal mal"; [ $mal = 0 ]
