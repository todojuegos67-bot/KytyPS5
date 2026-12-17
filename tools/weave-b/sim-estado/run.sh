#!/bin/bash
# Pieza (a): estado copiable del procesador de comandos (commandProcessorState.inc) contra el modelo de sim.cpp, con
# errores metidos a proposito (cada uno debe dar DIFERENCIAS) y TSan (hilos que copian y comparan un estado comun).
# Uso: run.sh [casos, def. 2000000]. Necesita 3rdparty enlazado (ver NOTAS-WEAVE-B.md) y tracy en $TRACY.
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(cd $H/../../.. && pwd); T=$W/3rdparty; N=${1:-2000000}; B=$(mktemp -d)
TRACY=${TRACY:-/home/claude/tracy-src/public}
INC="-I$W/src -I$W/src/local -I$T/VulkanMemoryAllocator/include -I$T/fmt/include -I$T/xxHash -I$T/magic_enum/include/magic_enum -I$T/magic_enum/include -I$T/Vulkan-Headers/include -I$T/SDL3/include -I$T/SPIRV-Headers/include -I$T/SPIRV-Tools/include -I$TRACY ${EXTRA_INC:-}"
CXX="clang++ -std=c++20 -O2 -w -DTRACY_ENABLE"
$CXX $INC $H/sim.cpp -o $B/sim && $B/sim $N | tail -3
# Errores metidos: copias de la cabecera y del .inc con un cambio cada una, delante en la ruta de includes.
CP=src/graphics/guest_gpu/command_processor
mutate() { # $1 nombre  $2 fichero (commandProcessor.h|commandProcessorState.inc)  $3 expresion sed
  rm -rf $B/m; mkdir -p $B/m/$CP; cp $W/$CP/commandProcessor.h $W/$CP/commandProcessorState.inc $B/m/$CP/
  sed -i "$3" $B/m/$CP/$2
  if cmp -s $W/$CP/$2 $B/m/$CP/$2; then echo "MUTACION SIN EFECTO: $1"; exit 1; fi
  if ! $CXX -I$B/m/src $INC $H/sim.cpp -o $B/sim_m 2>/dev/null; then echo "cazado (no compila): $1"; return; fi
  if $B/sim_m $((N/20)) >/dev/null 2>&1; then echo "ERROR METIDO NO CAZADO: $1"; exit 1; else echo "cazado: $1"; fi
}
mutate "miembro de estado sin copiar (m_num_instances_args fuera de la lista)" commandProcessor.h '/X(D, uint64_t, m_num_instances_args, 0)/d'
mutate "estado de draw sin comparar (m_de_count como N)"            commandProcessor.h 's/X(D, uint32_t, m_de_count, 0)/X(N, uint32_t, m_de_count, 0)/'
mutate "miembro nuevo en CommandProcessor sin estado"                commandProcessor.h 's/^\tbool      m_predicate_skip              = false;/&\n\tuint32_t  m_nuevo = 0;/'
mutate "RAM de constantes comparada siempre igual"                   commandProcessorState.inc 's/return std::memcmp(a, b.data(), sizeof(a)) == 0;/return true;/'
mutate "RAM de constantes copiada a medias"                          commandProcessorState.inc '0,/std::memcpy(to, from.data(), sizeof(to));/s//std::memcpy(to, from.data(), sizeof(to) \/ 2);/'
mutate "SaveStateTo copia la RAM a medias"                           commandProcessorState.inc 's/std::memcpy(to.data(), from, sizeof(from));/std::memcpy(to.data(), from, sizeof(from) - 4);/'
mutate "SameDrawState sin el estado de draw"                         commandProcessorState.inc '0,/#define KYTY_CP_STATE_SAME_D(name) \&\& CommandProcessorStateDetail::SameMember(name, other.name)/s//#define KYTY_CP_STATE_SAME_D(name)/'
mutate "SameState sin los registros"                                 commandProcessorState.inc 's/^#define KYTY_CP_STATE_SAME_R(name) \&\& CommandProcessorStateDetail::SameMember(name, other.name)/#define KYTY_CP_STATE_SAME_R(name)/'
mutate "CopyStateParts copia al reves (estado sin guardar)"          commandProcessorState.inc 's/CopyStateParts(state, \*this);/(void)state;/'
# TSan (clang 18 de la maquina no trae libclang_rt.tsan: g++)
g++ -std=c++20 -O1 -g -w -fsanitize=thread -pthread -DTRACY_ENABLE $INC $H/sim.cpp -o $B/sim_tsan
$B/sim_tsan $((N/100)) 8 2>&1 | grep -E "WARNING: ThreadSanitizer|DIFERENCIAS" | sort | uniq -c
rm -rf $B
