#!/bin/bash
# wolv-weave-c (paso 3): simulacion de las escrituras de bufer (cabecera REAL src/local/weave-buffer-writes.h).
# Uso: run.sh [pasos]; BUGX=1 sin barrera exigida, 2 sin mirar las subidas, 3 sin DropOp del recorte; TSAN=1.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-esc.XXXX)
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$W/src/local"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp -o $D/sim
$D/sim ${1:-1000000}
