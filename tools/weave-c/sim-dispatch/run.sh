#!/bin/bash
# wolv-weave-c (pasos 4-5): simulacion del flujo con dispatches y draws en las parcelas (cabeceras REALES weave-walk.h,
# weave-cut.h, weave-buffer-writes.h). Uso: run.sh [envios] [semilla]; BUGX=1..7 errores metidos (ver sim.cpp); TSAN=1.
set -u
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-disp.XXXX)
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$W/src/local"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp -o $D/sim || exit 2
$D/sim ${1:-100000} ${2:-0}
