#!/bin/bash
# wolv-weave-c (paso 2): simulacion de computo sin crear con el codigo REAL (weaveComputeLookup.h + weave.cpp).
# Uso: run.sh [pasos] ; BUGX=1..5 mete un error; TSAN=1 compila con -fsanitize=thread.
#  1 sin mirar build_ready; 2 worker sin DrawScope (TSan); 3 Publish sin Hold (TSan); 4 borrado sin Hold (TSan);
#  5 build_ready sin release (TSan); 6 Clear sin Hold (clave vista de otra epoca / TSan); 7 trazado aceptado.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-comp.XXXX)
mkdir -p $D/common; cp $S/sim.cpp $D/sim.cpp
mkdir -p $D/common $D/graphics/host_gpu/renderer/pipeline
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n#define EXIT_NOT_IMPLEMENTED(x) EXIT_IF(x)\n' > $D/common/assert.h
H=$W/src/graphics/host_gpu/renderer/pipeline/weaveComputeLookup.h; L=$D/graphics/host_gpu/renderer/pipeline/weaveComputeLookup.h
cp $H $L
case "${BUGX:-0}" in
 1) sed -i 's/(found.build_ready != nullptr \&\& !found.build_ready->load(std::memory_order_acquire)) || //' $L ;;
 6) python3 -I - $L <<'P'
import sys; p=sys.argv[1]; s=open(p).read()
s=s.replace("\t\tconst Weave::Hold hold;\n\t\tm_keys.clear();","\t\tm_keys.clear();",1); open(p,'w').write(s)
P
 ;;
 7) sed -i 's/if (found.rt_ready != nullptr || found.rt_dropped != nullptr) {/if (false) {/' $L ;;
esac
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen -I/tmp/wb/xx -I$W/3rdparty/fmt/include -I$W/3rdparty/magic_enum/include"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $D/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim
$D/sim ${1:-1000000}
