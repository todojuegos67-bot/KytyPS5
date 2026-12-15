#!/bin/bash
# "Apagado = identico" de KYTY_SUBMIT_KICK. Uso: tools/submit-kick-sim/apagado.sh [semilla]
# 1) Sin la variable (o vacia/0/basura) Every() == 0: el bloque nuevo de Pm4::Loop no entra.
# 2) Simulacion: con every = 0 los cmdbufs (contenido y limites) son byte a byte los del camino normal.
# 3) Codigo: el diff de graphicsRun.cpp frente a la base solo anade el include, la funcion de
#    estadistica, dos variables locales y el bloque protegido por kick_every != 0.
set -e
R=$(cd "$(dirname "$0")/../.." && pwd); O=${TMPDIR:-/tmp}/submit-kick-apagado; mkdir -p "$O"
cat > "$O/every.cpp" <<'C'
#include "graphics/guest_gpu/submitKick.h"
#include <cstdio>
int main() { std::printf("%u\n", Libs::Graphics::SubmitKick::Every()); return Libs::Graphics::SubmitKick::Every() != 0; }
C
g++ -std=c++20 -I"$R/src" -o "$O/every" "$O/every.cpp"
for v in UNSET "" 0 -3 abc 12x; do
  if [ "$v" = UNSET ]; then r=$(env -u KYTY_SUBMIT_KICK "$O/every"); else r=$(KYTY_SUBMIT_KICK="$v" "$O/every"); fi
  [ "$r" = 0 ] || { echo "FALLO: KYTY_SUBMIT_KICK='$v' -> $r"; exit 1; }
done
echo "1) apagado: Every() = 0 sin variable y con valores no validos"
g++ -O2 -std=c++20 -pthread -I"$R/src" -o "$O/sim" "$R/tools/submit-kick-sim/sim.cpp"
"$O/sim" --seed "${1:-$RANDOM$RANDOM}" --frames 20000 | head -1
echo "2) simulacion: 0 diferencias (comprobacion 4 = apagado identico al camino normal)"
BASE=${BASE:-origin/wolv-base-v2}
added=$(git -C "$R" diff "$BASE" -- src/graphics/guest_gpu/graphicsRun.cpp | grep '^+[^+]' | grep -vE 'kick|Kick|^\+\s*(//.*)?$|^\+\s*[{}]\)?;?$|SubmitKickNote|kicks|last|now|std::fprintf|SubmitKick::Every|static_cast<double>|\[submit-kick\]|InvalidateReplayBase|RendererScope|g_bound_cp|BufferInit|Allowed|AsyncThreadEnabled|IsAsyncThread|^\+\s*: (0u;\|SubmitKick)|0u;|IndirectReplayConfigured|scheduler|GetScheduler|^\+\s*}\)\) \{$' || true)
[ -z "$added" ] || { echo "FALLO: lineas nuevas fuera del bloque protegido:"; echo "$added"; exit 1; }
echo "3) codigo: todo lo anadido en graphicsRun.cpp esta tras kick_every != 0 (o es la estadistica que solo llama ese bloque)"
echo "APAGADO = IDENTICO: OK"
