#!/bin/bash
# Pieza (b): grabacion por hilo (src/local/vulkan-recording.cpp + local-vulkan-recording.inc generado). Paralelo frente a
# un hilo: la secuencia Vulkan final tiene que ser identica (sim.cpp), en el camino de Wolverine (modo 0: ReplayList,
# TakeApartPart/ReplayTakenApartPart sin productor) y en el del fork (modo 1: productor + hilo Kyty.Record).
# Errores metidos a proposito (cada uno debe dar DIFERENCIAS o romperse) y TSan (g++).
# Uso: run.sh [segmentos, def. 400000]. Necesita 3rdparty enlazado y tracy en $TRACY (ver NOTAS-WEAVE-B.md).
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(cd $H/../../.. && pwd); T=$W/3rdparty; N=${1:-400000}; B=$(mktemp -d)
TRACY=${TRACY:-/home/claude/tracy-src/public}
INC="-I$W/src/local -I$W/src -I$T/VulkanMemoryAllocator/include -I$T/fmt/include -I$T/xxHash -I$T/magic_enum/include/magic_enum -I$T/magic_enum/include -I$T/Vulkan-Headers/include -I$T/SDL3/include -I$T/SPIRV-Headers/include -I$T/SPIRV-Tools/include -I$TRACY ${EXTRA_INC:-}"
CXX="clang++ -std=c++20 -O2 -w -pthread -mavx2 -DTRACY_ENABLE"
# El generado versionado es el que da el generador con estas cabeceras de Vulkan.
python3 -I $W/src/local/generate-vulkan-recording.py $T/Vulkan-Headers/registry/vk.xml \
  $T/Vulkan-Headers/include/vulkan/vulkan.hpp $B/gen.inc >/dev/null
cmp -s $B/gen.inc $W/src/local/local-vulkan-recording.inc && echo "generado: igual al versionado" || { echo "GENERADO DISTINTO DEL VERSIONADO"; exit 1; }
$CXX $INC $H/sim.cpp $W/src/local/vulkan-recording.cpp -o $B/sim
$B/sim $N 8 0
$B/sim $((N/4)) 8 1
# Errores metidos: copias de src/local con un cambio cada una.
mutate() { # $1 nombre  $2 fichero de src/local  $3 texto  $4 reemplazo
  rm -rf $B/m; cp -r $W/src/local $B/m
  python3 -I -c 'import sys; p,a,b=sys.argv[1:4]; s=open(p).read(); assert s.count(a)==1, "mutacion ambigua: "+a; open(p,"w").write(s.replace(a,b))' "$B/m/$2" "$3" "$4"
  if ! $CXX -I$B/m $INC $H/sim.cpp $B/m/vulkan-recording.cpp -o $B/sim_m 2>/dev/null; then echo "cazado (no compila): $1"; return; fi
  if timeout 120 $B/sim_m $((N/20)) 4 ${5:-0} >/dev/null 2>&1; then echo "ERROR METIDO NO CAZADO: $1"; exit 1; else echo "cazado: $1"; fi
}
mutate "copia de arreglos con un elemento menos" vulkan-recording.cpp 'std::memcpy(target, source, count * sizeof(T));' 'std::memcpy(target, source, (count - (count > 1)) * sizeof(T));'
mutate "placeholder sin resolver al command buffer real" vulkan-recording.cpp 'return command == Placeholder() ? t_splice_target : command;' 'return command;'
mutate "barreras de imagen sin copia profunda" vulkan-recording.cpp '                value.pImageMemoryBarriers = Copy(value.pImageMemoryBarriers, value.imageMemoryBarrierCount);' ''
mutate "parte aparte desde la llamada siguiente" weave-recording.inc 'if (walked >= begin && walked < end) {' 'if (walked > begin && walked < end) {'
mutate "parte aparte que repite llamadas aceptada" weave-recording.inc 'if (begin < taken || begin >= end || end > calls) return false;' 'if (begin >= end || end > calls) return false;'
mutate "lista fallida reproducida igual" vulkan-recording.cpp '    if (list.failed || t_passive || target == nullptr) {' '    if (t_passive || target == nullptr) {'
mutate "envoltorio generado sin copiar los viewports" local-vulkan-recording.inc 'original.vkCmdSetViewport(ResolveCommand(commandBuffer), firstViewport, viewportCount, copied_pViewports);' 'original.vkCmdSetViewport(ResolveCommand(commandBuffer), firstViewport, viewportCount, pViewports);'
mutate "segmento pasivo que pierde su ultima llamada encadenada" vulkan-recording.cpp '                ++segment_commands;' '                ++segment_commands; if (chunk.count == 7) { --chunk.count; chunk.last = chunk.first; reinterpret_cast<Header*>(chunk.data.data() + chunk.first)->next = End; }'
mutate "Splice del fork sin destino" vulkan-recording.cpp '            chunk->target = target;' '            chunk->target = nullptr;' 1
# TSan (clang 18 de la maquina no trae libclang_rt.tsan: g++)
g++ -std=c++20 -O1 -g -w -fsanitize=thread -pthread -mavx2 -DTRACY_ENABLE $INC $H/sim.cpp $W/src/local/vulkan-recording.cpp -o $B/sim_tsan
for m in 0 1; do $B/sim_tsan $((N/200)) 8 $m 2>&1 | grep -E "WARNING: ThreadSanitizer|DIFERENCIAS" | sort | uniq -c; done
rm -rf $B
