#!/bin/bash
# wolv-weave-b (2d): simulacion de la busqueda de programas sin crear con el codigo REAL (weaveProgramLookup.h + weave.cpp).
# Uso: run.sh [parcelas] ; BUGX=1..6 mete un error; TSAN=1 compila con -fsanitize=thread.
#  1 el worker no apunta sus lecturas; 2 el empalme no revalida; 3 el worker recorre hacia la entrada compartida;
#  4 permutacion nueva sin Hold; 5 Find sin walk_mutex; 6 cualquier modulo vale.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-prog.XXXX)
mkdir -p $D/common $D/graphics/host_gpu/renderer/pipeline
printf '#pragma once\n#include <cstdio>\n#include <cstdlib>\n#define EXIT_IF(x) do { if (x) { std::fprintf(stderr, "EXIT_IF %%s\\n", #x); std::abort(); } } while (0)\n#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)\n#define EXIT_NOT_IMPLEMENTED(x) EXIT_IF(x)\n' > $D/common/assert.h
H=$W/src/graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h; L=$D/graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h
cp $H $L
if [ "${BUGX:-0}" = 5 ]; then
 python3 -I - $L <<'P'
import sys; p=sys.argv[1]; s=open(p).read()
o="\t\tstd::unique_lock walk_lock(source.walk_mutex, std::try_to_lock);\n\t\tif (!walk_lock.owns_lock()) {\n\t\t\treturn miss(Miss::Busy);\n\t\t}\n"
assert o in s; s=s.replace(o,""); open(p,'w').write(s)
P
fi
grep -q "struct Worker" $L || { echo "no se pudo preparar la cabecera"; exit 1; }
F="-std=c++20 -O2 -w -pthread -DBUGX=${BUGX:-0} -I$D -I$W/src -I$W/src/local -I/tmp/wb/gen -I/tmp/wb/xx -I$W/3rdparty/fmt/include -I$W/3rdparty/magic_enum/include"
[ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $S/sim.cpp $W/src/local/weave.cpp $W/src/local/weave-switches.cpp -o $D/sim
$D/sim ${1:-200000}
