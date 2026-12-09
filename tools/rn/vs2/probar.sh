#!/bin/bash
# (sombras16) Regenera la familia VS2 (shaders + tabla) desde los desensamblados vs-<hash>.se y la prueba en la CPU: el
# cuerpo GLSL compilado como C++ + RnVs2::Describir contra el interprete del frente de onda (wave.py), bit a bit.
# Un VS nuevo: su volcado VS-ENTERO del log -> llvm-mc --disassemble -triple=amdgcn -mcpu=gfx1013 --show-encoding ->
# vs-<hash>.se; anadirlo a PROGS de gen.py (y su SPIR-V en dsSombrasNativas.inc RnsInitVs2 y en CMakeLists.txt).
set -e
D=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$D/../../.." && pwd)
O=${TMPDIR:-/tmp}/vs2-prueba
mkdir -p "$O"
python3 -I -B "$D/gen.py" "$R" "$D"
clang++ -std=c++20 -O1 -ffp-contract=off -I"$R/src" -I"$R/src/graphics/host_gpu/shaders" "$D/prueba.cpp" -o "$O/prueba"
for h in 62823ff67d74aee2 7e272ed27b8eb7f0 fd43f5833e2ec699 4e6c93aca34d7bbf; do
	python3 -I -B "$D/casos.py" $h ${CASOS:-60} "$O"
	"$O/prueba" "$O/casos-${h:0:8}.txt" ${h:0:8}
done
