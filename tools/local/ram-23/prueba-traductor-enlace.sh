#!/usr/bin/env bash
# (ram-23) Que funciones de fuera de sus fuentes llama el traductor: compila las fuentes .cpp que cuentan en KYTY_TRANSLATOR_ID y mira
# los simbolos sin definir de sus objetos. Los del emulador que queden tienen que ser de registro, avisos o arranque: nada que
# cambie una traduccion. Uso: INC="-std=c++20 -I ..." prueba-traductor-enlace.sh <carpeta de objetos>
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/../../.."; O="$1"; mkdir -p "$O"
{ find src/graphics/shader/recompiler -name '*.cpp'; echo src/graphics/shader/shaderBindings.cpp; echo src/graphics/shader/shaderPixelParameter.cpp; echo src/graphics/guest_gpu/gpu_format.cpp; echo src/local/resource-plan-serial.cpp; } |
	xargs -P "$(nproc)" -I{} sh -c 'o="$2/$(echo "$1" | tr / _).o"; [ "$o" -nt "$1" ] || clang++ $3 -O1 -c "$1" -o "$o"' _ {} "$O" "$INC"
nm -C --defined-only "$O"/*.o | awk 'NF>=3{$1="";$2="";print}' | sed 's/^ *//' | sort -u > "$O/def.txt"
nm -C -u "$O"/*.o | sed -n 's/^ *U //p' | sort -u > "$O/undef.txt"
echo "sin definir en las fuentes del traductor (del emulador):"
comm -13 "$O/def.txt" "$O/undef.txt" | grep -E 'Libs::|Common::|Config::|LocalPlatform|JitArena|Live|Log|kyty_|Prestamo|Parpadeos' || echo "  ninguno"
