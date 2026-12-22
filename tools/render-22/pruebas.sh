#!/bin/bash
# Pruebas de render-22 (Linux, clang). T: 3rdparty del emulador con los submodulos; SALIDA: donde compilar.
cd "$(dirname "$0")/../.." || exit 1
T=${T:-3rdparty}; O=${SALIDA:-$(mktemp -d)}; CXX=${CXX:-clang++}; mal=0
F="-std=c++20 -O2 -w -mavx2 -I src -I src/local -I tools/render-22 -I $T/fmt/include -I $T/spdlog/include -I $T/xxHash -I $T/tracy/public -I $T/Vulkan-Headers/include"
prueba() { echo "+ $*"; "$@" || { echo "   FALLA"; mal=1; }; }
G=${GENERADO:+-I $GENERADO}
$CXX $F $G tools/render-22/etiqueta-gpu-test.cpp -o $O/et || exit 1
$CXX $F $G tools/render-22/etiqueta-gpu-sim.cpp -o $O/es -lpthread || exit 1
${CXX_TSAN:-g++} $F $G -g -fsanitize=thread tools/render-22/etiqueta-gpu-sim.cpp -o $O/est -lpthread || exit 1
$CXX $F $G tools/render-22/notas-super-test.cpp -o $O/ns || exit 1
python3 tools/render-22/recorta.py src/kernel/memoryAddressSpace.inc $O/recorte.inc || exit 1
$CXX $F $G -I $O tools/render-22/copia-unica-test.cpp -o $O/cu || exit 1
prueba $O/et
prueba $O/es 8000; prueba $O/es 1500 1; prueba $O/es 1500 2
prueba $O/est 1500
prueba $O/ns 3000000; prueba $O/ns 300000 1; prueba $O/ns 300000 2
prueba $O/cu 2000000; prueba $O/cu 1000000 1
[ $mal = 0 ] && echo "TODO BIEN" || { echo "HAY FALLOS"; exit 1; }
