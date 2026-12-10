#!/bin/bash
# Uso: fault_pc.sh <pc> [pc...]   (pc = offset "game+..." del log [fault-pcs], base 0)
# Funcion contenedora + decompilacion resumida (Ghidra) y llamadores (desensamblado completo).
G=${GHIDRA:-/home/claude/tools/ghidra_12.2_PUBLIC}; P=${PROJ:-/home/claude/wolv/proj}; DIS=${DIS:-/home/claude/wolv/dis_all.txt}
export JAVA_HOME=${JAVA_HOME:-/home/claude/tools/jdk-25.0.5+8}
PCS=$(for a in "$@"; do echo "${a#game+}"; done)
OUT=$("$G/support/analyzeHeadless" "$P" Wolverine -process -noanalysis -readOnly -scriptPath "$(cd "$(dirname "$0")" && pwd)" -postScript FaultPc.java $PCS 2>&1 | grep "FaultPc.java>" | sed 's/^INFO  FaultPc.java> //;s/ (GhidraScript) *$//')
echo "$OUT"
for e in $(echo "$OUT" | grep -o "@ [0-9a-f]* size" | awk '{print $2}' | sort -u); do
  echo "== llamadores de $e:"; grep -m8 "call   0x$(echo $e | sed 's/^0*//')\$" "$DIS"
done
