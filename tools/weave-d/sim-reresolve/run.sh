#!/bin/bash
# wolv-weave-d: re-busqueda de imagenes al empalmar (weave-reresolve.h real). Uso: run.sh [parcelas] [semilla];
# BUGX=1..4; TSAN=1.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-reres.XXXX)
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$W/src/local"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp -o $D/sim
$D/sim ${1:-1000000} ${2:-1}
