#!/bin/bash
# Pieza (c): lecturas vigiladas (src/graphics/host_gpu/readWatchMirror.h, el real). Simulacion con escrituras
# concurrentes del hilo GPU y del juego frente a un modelo, errores metidos (cada uno debe dar DIFERENCIAS o lecturas
# viejas aceptadas) y TSan (g++). Uso: run.sh [operaciones, def. 4000000].
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(cd $H/../../.. && pwd); N=${1:-4000000}; B=$(mktemp -d)
CXX="clang++ -std=c++20 -O2 -w -pthread"
mkdir -p $B/ok/graphics/host_gpu; cp $W/src/graphics/host_gpu/readWatchMirror.h $B/ok/graphics/host_gpu/
$CXX -I$B/ok $H/sim.cpp -o $B/sim
$B/sim $N 4
mutate() { # $1 nombre  $2 texto  $3 reemplazo
  rm -rf $B/m; mkdir -p $B/m/graphics/host_gpu; cp $W/src/graphics/host_gpu/readWatchMirror.h $B/m/graphics/host_gpu/
  python3 -I -c 'import sys; p,a,b=sys.argv[1:4]; s=open(p).read(); assert s.count(a)==1, "mutacion ambigua: "+a; open(p,"w").write(s.replace(a,b))' "$B/m/graphics/host_gpu/readWatchMirror.h" "$2" "$3"
  if ! $CXX -I$B/m $H/sim.cpp -o $B/sim_m 2>/dev/null; then echo "cazado (no compila): $1"; return; fi
  if timeout 300 $B/sim_m $((N/4)) 4 >/dev/null 2>&1; then echo "ERROR METIDO NO CAZADO: $1"; exit 1; else echo "cazado: $1"; fi
}
mutate "EndRead sin comparar la secuencia" 'return SequenceSum(find, vaddr, size, &now) && now == stamp;' 'return SequenceSum(find, vaddr, size, &now);'
mutate "Begin sin secuencia impar" '	mirror.seq.store(mirror.seq.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
	std::atomic_thread_fence' '	std::atomic_thread_fence'
mutate "filtro de granulos al reves" '		if (!granules.Test(g)) continue;' '		if (granules.Test(g)) continue;'
mutate "granulo sin marcar al adueñarse" '	if ((bits & Owned) != 0) granules.Mark' '	if ((bits & Owned) == 0xff) granules.Mark'
mutate "granulo borrado con paginas adueñadas" '			if (!owned) granules.Clear' '			granules.Clear'
mutate "offload (buf-single) no cuenta como adueñada" '	Owned   = Access | Offload,' '	Owned   = Access,'
mutate "AnyOwned sin la ultima pagina del tramo" 'for (uint64_t page = from; page <= to; ++page)' 'for (uint64_t page = from; page < to; ++page)'
mutate "modo de escritura vigilada sin mirar native" '	if ((bits & Write) != 0 && !native) return Mode::Read;' '	if ((bits & Write) != 0) return Mode::Read;'
mutate "paginas stale fuera de los tramos vigilados" '	if ((bits & (Owned | Stale)) != 0) return Mode::NoAccess;' '	if ((bits & Owned) != 0) return Mode::NoAccess;'
mutate "tramos sin unir entre regiones" '			if (open_bytes != 0 && open_address + open_bytes == address && open_mode == mode) {' '			if (open_bytes != 0 && open_address + open_bytes == address && open_mode == mode && (page % REGION_PAGES) != 0) {'
# TSan (clang 18 de la maquina no trae libclang_rt.tsan: g++)
g++ -std=c++20 -O1 -g -w -fsanitize=thread -pthread -I$B/ok $H/sim.cpp -o $B/sim_tsan
$B/sim_tsan $((N/40)) 4 2>&1 | grep -E "WARNING: ThreadSanitizer|DIFERENCIAS|^OK" | sort | uniq -c
rm -rf $B
