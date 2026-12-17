#!/bin/bash
# Paso 1: simulacion de la vista de respaldo + WriteGuard + FreshMemory (cabeceras reales de src/local), con errores
# metidos a proposito (cada uno debe dar diferencias) y TSan (g++). Uso: run.sh [lecturas por hilo, def. 2000000]
set -e
H=$(cd "$(dirname "$0")" && pwd); S=$H/../../../src/local; B=$(mktemp -d); N=${1:-2000000}
cp -r $H/inc $B/; for f in write-guard.h fresh-memory.h hoist-watch.h live-switch.h mode-toggle.h; do cp $S/$f $B/inc/; done
sed -i 's#"kernel/memory.h"#"memstub.h"#; s#"local/weave.h"#"weave.h"#' $B/inc/fresh-memory.h
clang++ -std=c++20 -O2 -pthread -I$B/inc $H/sim.cpp -o $B/sim && $B/sim $N | tail -1
for b in BUG_CACHE_NOGEN BUG_RANGE BUG_NO_OFFLOAD BUG_HONOUR; do
  clang++ -std=c++20 -O2 -pthread -I$B/inc -D$b $H/sim.cpp -o $B/sim_$b
  if $B/sim_$b $((N/2)) >/dev/null 2>&1; then echo "ERROR METIDO NO CAZADO: $b"; exit 1; else echo "cazado: $b"; fi
done
g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I$B/inc $H/sim.cpp -o $B/sim_tsan && $B/sim_tsan $((N/10)) 2>&1 | grep -E "WARNING: ThreadSanitizer|DIFERENCIAS" | sort | uniq -c
