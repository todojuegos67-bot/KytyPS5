#!/bin/bash
# wolv-weave-d: simulacion de srt-early y multi-draw con el weave (ver sim.cpp). Uso: run.sh [pasos] [semilla];
# BUGX=1..5 mete un error; TSAN=1 con ThreadSanitizer.
set -eu
S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-atajos.XXXX)
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0}"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp -o $D/sim
$D/sim ${1:-2000000} ${2:-1}
