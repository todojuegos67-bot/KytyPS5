#!/bin/bash
# uso: run.sh [arbol] [dispatches por hilo]. Normal x3 semillas, errores metidos 1-4 (deben FALLAR), TSan.
W=${1:-/tmp/wt-weave-c}; N=${2:-1000000}; D=$(mktemp -d); ok=1
g++ -std=c++20 -O2 -pthread -include optional -include mutex -I$W/src $W/tools/weave-c/sim-censo/sim.cpp -o $D/sim || exit 1
for s in 1 2 3; do $D/sim $N $s || ok=0; done
for b in 1 2 3 4; do if BUGX=$b $D/sim 200000 9 >/dev/null 2>&1; then echo "BUGX=$b NO cazado"; ok=0; else echo "BUGX=$b cazado"; fi; done
g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -include optional -include mutex -I$W/src $W/tools/weave-c/sim-censo/sim.cpp -o $D/tsan || exit 1
TSAN_OPTIONS=halt_on_error=1 $D/tsan 200000 5 2>&1 | tail -2; [ ${PIPESTATUS[0]} = 0 ] || ok=0
rm -rf $D; [ $ok = 1 ] && echo "SIM-CENSO OK" || echo "SIM-CENSO FALLO"
