#!/bin/bash
# wolv-weave-d: la cuenta de [weave] balance (weave-balance.h real). Uso: run.sh [entradas] [semilla]; BUGX=1..3; TSAN=1.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-balance.XXXX)
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$W/src/local"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp -o $D/sim
$D/sim ${1:-2000000} ${2:-1}
