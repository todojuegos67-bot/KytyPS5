#!/bin/bash
# Riesgo de la pieza (b): base de repeticion tras empalmar. Con SpliceSerial: 0 repeticiones equivocadas; el fallo de
# antes (sin SpliceSerial) tiene que dar DIFERENCIAS.
set -e
H=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
clang++ -std=c++20 -O2 $H/sim.cpp -o $B/sim
$B/sim ${1:-20000000} 0
if $B/sim ${1:-20000000} 1 >/dev/null; then echo "ERROR METIDO NO CAZADO: base sin SpliceSerial"; exit 1; else echo "cazado: base sin SpliceSerial (el fallo de antes)"; fi
rm -rf $B
