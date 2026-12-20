#!/bin/bash
# wolv-weave-b (2g-2h): simulacion del camino completo (lector -> workers -> empalme) con weave.h, weave.cpp,
# weave-walk.h y weave-cut.h REALES. Uso: run.sh [envios] ; BUGX=1..5 mete un error (ver sim.cpp); TSAN=1.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-camino.XXXX)
mkdir -p $D/common
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n#define EXIT_NOT_IMPLEMENTED(x) EXIT_IF(x)\n' > $D/common/assert.h
F="-std=c++20 -O2 -w -pthread -fexceptions -DBUGX=${BUGX:-0} -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen -I/tmp/wb/xx -I${TP:-$W/3rdparty}/fmt/include -I${TP:-$W/3rdparty}/magic_enum/include"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim
$D/sim ${1:-20000}
