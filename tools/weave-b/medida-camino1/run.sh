#!/bin/bash
# Mide lo que le falta a Wolverine para el traductor de catalogo del fork (camino 1).
# Mete native-xpr.inc y table-xpr.inc de origin/clon-weave-dsw (7bc1a47b2, DevList1454/KytyPS5 weave-base, GPL-2)
# al final del namespace de renderDraw.cpp (donde los incluye el fork) en una copia temporal y cuenta errores de
# clang -fsyntax-only. No cambia nada del arbol. Uso: run.sh <worktree> <syn.sh>
HERE=$(cd "$(dirname "$0")" && pwd)
W=${1:-/tmp/wt-weave-b}; SYN=${2:-/tmp/wb/syn.sh}; R=origin/clon-weave-dsw; T=$(mktemp -d)
cd $W || exit 1
for f in native-xpr table-xpr weave-draw; do git show $R:src/local/$f.inc > $T/$f.inc; done
git show $R:src/local/draw-state-observer.h > $T/draw-state-observer.h
D=src/graphics/host_gpu/renderer
for v in n t; do
  head -n -1 $D/renderDraw.cpp > $D/zz_$v.cpp
  echo "#include \"$T/native-xpr.inc\"" >> $D/zz_$v.cpp
  [ $v = t ] && echo "#include \"$T/table-xpr.inc\"" >> $D/zz_$v.cpp
  echo '}' >> $D/zz_$v.cpp
done
cp $T/weave-draw.inc $T/draw-state-observer.h src/local/
for v in n t; do bash $SYN linux $D/zz_$v.cpp > $T/$v.err; echo "$v errores=$(grep -c error $T/$v.err)"; done
rm -f $D/zz_n.cpp $D/zz_t.cpp src/local/weave-draw.inc src/local/draw-state-observer.h
grep -oE "no (member|type|template) named '[^']+' in '[^']+'|use of undeclared identifier '[^']+'|unknown type name '[^']+'" $T/t.err | sort -u > $T/faltan.txt
echo "distintos=$(wc -l < $T/faltan.txt) (cota inferior)"; diff -q $T/faltan.txt "$HERE/faltan-en-wolverine.txt" && echo "igual a la medida guardada"
