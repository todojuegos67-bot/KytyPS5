#!/bin/bash
# wolv-weave-b (2a): simulacion de la busqueda de pipelines sin crear con el codigo REAL (weavePipelineLookup.h + weave.cpp).
# Uso: run.sh [parcelas] ; BUGX=1..4 mete un error; TSAN=1 compila con -fsanitize=thread.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-pipe.XXXX)
mkdir -p $D/common $D/graphics/host_gpu/renderer/pipeline
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n#define EXIT_NOT_IMPLEMENTED(x) EXIT_IF(x)\n' > $D/common/assert.h
H=$W/src/graphics/host_gpu/renderer/pipeline/weavePipelineLookup.h; L=$D/graphics/host_gpu/renderer/pipeline/weavePipelineLookup.h
cp $S/sim.cpp $D/sim.cpp
case "${BUGX:-0}" in
 0) cp $H $L ;;
 1) sed 's/if (found.pending != nullptr || !found.pipeline) {/if (false) {/' $H > $L ;;                       # no mira si compila
 2) cp $H $L; sed -i 's/const Weave::DrawScope scope(w);/(void)w;/' $D/sim.cpp ;;                                  # worker sin DrawScope (lo caza TSan)
 3) awk '/^void Finish/{f=1} f&&/const Weave::Hold hold;/{next} {print}' $H | sed 's/\tpipeline.pipeline = handle;\n\tpipeline.pending.reset();//' > $L
    python3 -I - $L <<'P'
import sys; p=sys.argv[1]; s=open(p).read()
s=s.replace("\tpipeline.pipeline = handle;\n\tpipeline.pending.reset();","\tpipeline.pending.reset();\n\tfor (volatile int i = 0; i < 2000; ++i) {}\n\tpipeline.pipeline = handle;")
open(p,'w').write(s)
P
    sed -i 's/if (found.pending != nullptr || !found.pipeline) {/if (found.pending != nullptr) {/' $L ;;        # Finish sin Hold y orden roto
 4) awk '/^auto Publish/{f=1} f&&/const Weave::Hold hold;/{f=0;next} {print}' $H > $L ;;                         # Publish sin Hold
esac
grep -q FindNoCreate $L || { echo "no se pudo preparar la cabecera"; exit 1; }
F="-std=c++20 -O2 -w -pthread -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen -I/tmp/wb/xx -I$W/3rdparty/fmt/include -I$W/3rdparty/magic_enum/include"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $D/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim
$D/sim ${1:-1000000}
