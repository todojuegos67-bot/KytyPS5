#!/bin/bash
# Arnes de [buf-single]: compila el codigo real contra un falso dispositivo y lo prueba con semillas.
# Uso: tools/bufsingle-sim/run.sh <xxHash dir> [semilla fotogramas modo(0 aleatorio, 1 censo)]
set -e
D=$(cd "$(dirname "$0")" && pwd); R=$D/../..; O=${TMPDIR:-/tmp}/bufsingle-sim; mkdir -p $O
awk '/\[buf-single\] \(bufSingle.h, KYTY_BUF_SINGLE=1\). Buferes/{f=1} /\[buf-censo\] \(KYTY_BUF_CENSUS=1\): clasificacion/{f=0} f' $R/src/graphics/host_gpu/renderer/cache/bufferCache.cpp > $O/impl.inc
mkdir -p $O/stub/graphics/host_gpu/renderer/cache && cp -r $D/stub/* $O/stub/ && cp $R/src/graphics/host_gpu/renderer/cache/bufSingle.h $O/stub/graphics/host_gpu/renderer/cache/
printf '#define XXH_IMPLEMENTATION\n#define XXH_STATIC_LINKING_ONLY\n#include "xxhash.h"\n' > $O/xxh.c && gcc -O2 -c -I "$1" $O/xxh.c -o $O/xxh.o
MALLOC_ARENA_MAX=2 true; g++ -O2 -std=c++20 -pthread -I $O -I $O/stub -I "$1" -o $O/sim $D/sim.cpp $R/src/graphics/host_gpu/renderer/cache/bufSingle.cpp $O/xxh.o
$O/sim ${2:-1} ${3:-3000} ${4:-0}
