#!/bin/bash
# Mutants of src/local/mem-nativa.h: each must make tests/mem_nativa_test.cpp fail. Run from the repo root.
set -u
W=$(mktemp -d); vivos=0
run(){ rm -rf $W/src; mkdir -p $W/src/local; cp src/local/native-memory.h $W/src/local/; sed "$1" src/local/mem-nativa.h > $W/src/local/mem-nativa.h
 cmp -s src/local/mem-nativa.h $W/src/local/mem-nativa.h && { echo "no aplicado: $1"; vivos=$((vivos+1)); return; }
 g++ -O2 -std=c++20 -pthread -I $W/src tests/mem_nativa_test.cpp -o $W/t && ! $W/t >/dev/null && echo "cazado: $1" || { echo "VIVO: $1"; vivos=$((vivos+1)); }; }
run 's/t.low_avail \/ 2)/t.low_avail \/ 4)/'
run 's/s.ram_avail < t.low_avail)/s.ram_avail <= t.low_avail)/'
run 's/(commit_known \&\& head < t.low_headroom) ||/(commit_known \&\& head <= t.low_headroom) ||/'
run 's/ || s.os_low)/)/'
run 's/if (!c.IsSet(g)) continue;/if (c.IsSet(g)) continue;/'
run 's/if (r.incoherent++ == 0)/if (++r.incoherent == 0)/'
run 's/g + 1 == granules ? 0 : g + 1/g + 1/'
run 's/sixteenth > 1024 \* mib/sixteenth < 1024 * mib/'
run 's/head < t.low_headroom \/ 2/head < t.low_headroom/'
rm -rf $W; echo "vivos: $vivos"; exit $vivos
