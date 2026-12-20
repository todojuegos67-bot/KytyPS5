#!/bin/bash
# Errores metidos a proposito en una copia de src/local/weave-pocos-hilos.h: la prueba (tools/weave-pocos-hilos-test.cpp)
# tiene que fallar con cada uno. Uso: bash tools/weave-pocos-hilos-mutantes.sh (desde la raiz del repo).
set -u
H=src/local/weave-pocos-hilos.h
T=$(mktemp -d)
cazados=0; total=0
muta() { # nombre, sed, [tsan]
	total=$((total+1))
	mkdir -p "$T/m$total"
	sed "$2" "$H" > "$T/m$total/weave-pocos-hilos.h"
	if cmp -s "$H" "$T/m$total/weave-pocos-hilos.h"; then echo "MUTANTE $1: el sed no cambio nada"; return; fi
	if [ "${3:-}" = tsan ]; then
		g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -I "$T/m$total" tools/weave-pocos-hilos-test.cpp -o "$T/m$total/t" 2>/dev/null
		out=$(TSAN_OPTIONS=halt_on_error=1 "$T/m$total/t" 400 2>&1); rc=$?
	else
		g++ -std=c++20 -O2 -pthread -I "$T/m$total" tools/weave-pocos-hilos-test.cpp -o "$T/m$total/t" 2>/dev/null
		out=$("$T/m$total/t" 4000 2>&1); rc=$?
	fi
	if [ $rc -ne 0 ]; then cazados=$((cazados+1)); echo "cazado:    $1"; else echo "NO CAZADO: $1"; fi
}
muta "decide encendido sin ganar (signo)"      's/m_busy_gain >= m_s.min_gain/m_busy_gain >= -m_s.min_gain/'
muta "sin orden ABBA"                          's/const bool even = (m_gains.size() + m_bad) % 2 == 0;/const bool even = true;/'
muta "sin mirar el fotograma"                  's/ \&\& m_frame_gain >= -m_s.max_frame_loss//'
muta "par con escenas distintas vale"          's/std::abs(m_on.draws - m_off.draws) <= m_s.max_draw_diff \* std::max(m_on.draws, m_off.draws)/true/'
muta "decide en el menu (sin carga minima)"    's/if (w.draws >= m_s.min_draws \&\& w.max_frame_ms <= m_s.slow_ms) {/if (true) {/'
muta "par con tirones o cargas vale"          's/m_off.max_frame_ms <= m_s.slow_ms \&\& m_on.max_frame_ms <= m_s.slow_ms \&\&//'
muta "tabla: 10-11 hilos con 2"                's/if (cpus >= 10) return std::min(max_workers, 3u);/if (cpus >= 10) return std::min(max_workers, 2u);/'
muta "tabla: 6-7 hilos arrancan"               's/if (cpus >= 8) return std::min(max_workers, 2u);/if (cpus >= 6) return std::min(max_workers, 2u);/'
muta "tabla: 12 o mas cambia"                  's/if (cpus >= 12) return std::min(max_workers, cpus - 8);/if (cpus >= 12) return std::min(max_workers, cpus - 7);/'
muta "subida: la primera espera no sube"       's/if (m_count\[worker\]++ == 0) set(worker, true);/if (m_count[worker]++ == 1) set(worker, true);/'
muta "subida: baja con esperas dentro"         's/if (m_count\[worker\] != 0 \&\& --m_count\[worker\] == 0) set(worker, false);/if (m_count[worker] != 0 \&\& --m_count[worker] <= 1) set(worker, false);/'
muta "subida sin cerrojo (TSan)"               's/const std::lock_guard lock(m_mutex\[worker\]);/(void)0;/' tsan
echo "mutantes cazados: $cazados de $total"
rm -rf "$T"
[ $cazados -eq $total ]
