#!/bin/bash
# Pieza (d): epocas y registro de buferes e imagenes (src/graphics/host_gpu/renderer/cache/weaveEpochs.h, el real).
# Simulacion frente a la historia completa (workers leyendo a la vez que el hilo GPU registra), errores metidos (cada
# uno debe dar DIFERENCIAS o lecturas viejas aceptadas) y TSan (g++). Uso: run.sh [operaciones, def. 1000000].
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(cd $H/../../.. && pwd); N=${1:-1000000}; B=$(mktemp -d)
CXX="clang++ -std=c++20 -O2 -w -pthread"
F=graphics/host_gpu/renderer/cache/weaveEpochs.h
mkdir -p $B/ok/$(dirname $F); cp $W/src/$F $B/ok/$F
$CXX -I$B/ok $H/sim.cpp -o $B/sim
$B/sim $N
mutate() { # $1 nombre  $2 texto  $3 reemplazo
  rm -rf $B/m; mkdir -p $B/m/$(dirname $F); cp $W/src/$F $B/m/$F
  python3 -I -c 'import sys; p,a,b=sys.argv[1:4]; s=open(p).read(); assert s.count(a)==1, "mutacion ambigua: "+a; open(p,"w").write(s.replace(a,b))' "$B/m/$F" "$2" "$3"
  if ! $CXX -I$B/m $H/sim.cpp -o $B/sim_m 2>/dev/null; then echo "cazado (no compila): $1"; return; fi
  if timeout 300 $B/sim_m $((N/5)) >/dev/null 2>&1; then echo "ERROR METIDO NO CAZADO: $1"; exit 1; else echo "cazado: $1"; fi
}
mutate "epoca de region igual a la pedida tomada como cambio" '			if (r >= RegionCount || m_regions[r].load(std::memory_order_acquire) > epoch) return true;' '			if (r >= RegionCount || m_regions[r].load(std::memory_order_acquire) >= epoch) return true;'
mutate "epoca global publicada antes que las de region" '		m_granules.Stamp(begin, size, epoch);
		if (size != 0)' '		m_granules.Stamp(begin, size, epoch);
		m_epoch.store(epoch, std::memory_order_release);
		if (size != 0)'
mutate "Since sin la ultima region del tramo" 'for (uint64_t r = vaddr >> RegionBits, last = (vaddr + size - 1) >> RegionBits; r <= last; ++r)' 'for (uint64_t r = vaddr >> RegionBits, last = (vaddr + size - 1) >> RegionBits; r < last; ++r)'
mutate "granulos exactos sin la ultima hoja" '				for (uint64_t i = e & LeafMask; i <= (stop & LeafMask); ++i)' '				for (uint64_t i = e & LeafMask; i < (stop & LeafMask); ++i)'
mutate "Note sin sellar los granulos" '		m_granules.Stamp(begin, size, epoch);' ''
mutate "el log alcanza una epoca de mas" '		return m_log.empty() || m_log.front().epoch <= epoch + 1;' '		return m_log.empty() || m_log.front().epoch <= epoch + 2;'
mutate "Exact sin mirar si el log alcanza" '		if (!LogReaches(epoch)) return false;
		for (auto entry' '		for (auto entry'
mutate "registro sin sellar las imagenes solapadas" '		for (const uint64_t id: overlapping) m_overlap[id] = epoch;' '		if (!overlapping.empty()) m_overlap[overlapping.back()] = epoch;'
mutate "paginas de imagen sin sellar" '		m_pages.Stamp(begin, end - begin, epoch);' ''
mutate "borrado sin mover EraseEpoch" '	void NoteErase() noexcept { m_erase_epoch.fetch_add(1, std::memory_order_release); }' '	void NoteErase() noexcept {}'
mutate "log recortado sin quitar la epoca de su cabeza" '		if (m_log.size() >= LogMax) m_log.erase(m_log.begin(), m_log.begin() + LogMax / 2);' '		if (m_log.size() >= LogMax) m_log.erase(m_log.begin() + 1, m_log.begin() + LogMax / 2);'
# TSan (clang 18 de la maquina no trae libclang_rt.tsan: g++)
g++ -std=c++20 -O1 -g -w -fsanitize=thread -pthread -I$B/ok $H/sim.cpp -o $B/sim_tsan
$B/sim_tsan $((N/20)) 2>&1 | grep -E "WARNING: ThreadSanitizer|DIFERENCIAS|^OK" | sort | uniq -c
rm -rf $B
