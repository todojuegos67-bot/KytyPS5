#!/bin/bash
# wolv-weave-b (2f-b): simulacion de las deudas de imagen, el enlace por worker y las losas (weave-debts.h, weave.h y
# weave.cpp REALES). Uso: run.sh [parcelas]; BUGX=1..7 mete un error (1 deja dos estados de una imagen en la parcela;
# 2 el pago no comprueba vistas ni HTile; 3 el worker escribe el enlace compartido; 4 la losa vuelve con tick 0 aunque
# se empalmo; 5 el worker lee la cache sin candado; 6 deja pasar escrituras de shader sin la regla de un draw; 7 el
# worker crea vistas); TSAN=1; SIM_STORAGE=n: un draw de cada n escribe (storage), 400 por defecto.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-deudas.XXXX)
mkdir -p $D/common
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n#define EXIT_NOT_IMPLEMENTED(x) EXIT_IF(x)\n' > $D/common/assert.h
F="-std=c++20 -O2 -w -pthread -fexceptions -DBUGX=${BUGX:-0} -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen -I/tmp/wb/xx -I$W/3rdparty/fmt/include -I$W/3rdparty/magic_enum/include"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim
$D/sim ${1:-100000}; r=$?
[ "${TSAN:-0}" = 1 ] || $D/sim ${1:-100000} off
exit $r
