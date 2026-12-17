#!/bin/bash
# Cabeceras SPIR-V generadas, de mentira (solo para syntax-only y el IR del grafo): /tmp/wb/stub/<dir>/<x>_spv.h.
W=${1:-/tmp/wt-weave-b}; D=/tmp/wb/stub
grep -rhoE '#include "(gpu_[a-z_]+_shaders/[a-z0-9_]+_spv\.h)"' $W/src | sed 's/#include "//; s/"//' | sort -u | while read h; do
 mkdir -p $D/$(dirname $h); n=$(basename $h .h | tr a-z A-Z)
 printf '#pragma once\n#include <cstdint>\nstatic const uint32_t %s[] = {0x07230203u};\n' "$n" > $D/$h
done
