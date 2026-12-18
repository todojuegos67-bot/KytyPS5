#!/bin/bash
# wolv-weave-b (18/12 f): sim-pase (el render pass a traves del empalme, con src/local/weave-pass.h real).
# Uso: run.sh [casos]; SIM_ERR=1..5 mete un error; SIM_SEED; TSAN=1.
set -eu
S=$(dirname "$(readlink -f "$0")"); F="-std=c++20 -O2"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp -o /tmp/sim-pase.$$
SIM_N=${1:-100000} /tmp/sim-pase.$$; r=$?; rm -f /tmp/sim-pase.$$; exit $r
