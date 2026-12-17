#!/bin/bash
# wolv-weave-b (2e): simulacion de las puertas de las estaticas (weave.h y weave.cpp REALES) + cobertura de los sitios.
# Uso: run.sh [parcelas] ; BUGX=1..5 mete un error (1 worker entra en la estatica de estado; 2 sale sin desconfiar;
# 3 TakeDistrust solo tras el primer draw; 4 diagnostico sin puerta (TSan); 5 el empalme no revalida); TSAN=1.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-est.XXXX)
mkdir -p $D/common
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n#define EXIT_NOT_IMPLEMENTED(x) EXIT_IF(x)\n' > $D/common/assert.h
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen -I/tmp/wb/xx -I$W/3rdparty/fmt/include -I$W/3rdparty/magic_enum/include"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim
$D/sim ${1:-200000}
[ "${TSAN:-0}" = 1 ] || $D/sim ${1:-200000} off
