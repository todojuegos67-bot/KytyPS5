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
for h in 62823ff67d74aee2 7e272ed27b8eb7f0 fd43f5833e2ec699 4e6c93aca34d7bbf 01e5b430ffd4ec1d 51962496351ceb3e; do
	python3 -I -B "$D/casos.py" $h ${CASOS:-60} "$O"
	"$O/prueba" "$O/casos-${h:0:8}.txt" ${h:0:8}
done
# (12-09n) MODO=P: los gpu_rn_vs2p_* de sombras-puras (VS2_FLUJOS: un SSBO por flujo con el resto de desplazamiento que
# pone Vs2Draw, camara con registros 0; los casos con indices negativos o flujos grandes van al juego, como en produccion)
# y el orden registro -> SSBO del .vert generado igual que RnVs2::FlujoUbo.
python3 -I -B - "$R" <<'PY'
import json, os, re, sys
R = sys.argv[1]
for T in json.load(open(os.path.join(R, 'tools/rn/vs2/tablas.json'))):
    f = os.path.join(R, 'src/graphics/host_gpu/shaders/gpu_rn_vs2p_%s.vert' % T['name'][:8])
    if not os.path.exists(f): continue
    got = [(int(a), int(b)) for a, b in re.findall(r'vs2_flujo == (\d+)\) return f(\d+)', open(f).read())]
    want = [(v['ubo'], k) for k, v in enumerate(x for x in T['vs'] if x['kind'] != 'row')]
    if got != want: sys.exit('vs2p %s: registros %s, esperado %s' % (T['name'][:8], got, want))
print('vs2p: orden de los SSBO = FlujoUbo')
PY
for h in fd43f5833e2ec699 4e6c93aca34d7bbf 01e5b430ffd4ec1d 51962496351ceb3e; do
	n=$(MODO=P "$O/prueba" "$O/casos-${h:0:8}.txt" ${h:0:8} | tee /dev/stderr | sed -n 's/.*(\([0-9]*\) al juego), \([0-9]*\) carriles.*/\2/p')
	[ "${n:-0}" -gt 0 ] || { echo "vs2p ${h:0:8}: ningun carril comparado"; exit 1; }
done
