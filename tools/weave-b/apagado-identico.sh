#!/bin/bash
# wolv-weave-b: demuestra que con KYTY_WEAVE apagado no se ejecuta ningun camino nuevo frente a wolv-base-v2.
# Regla: cada funcion/cabecera nueva solo puede tener llamadores dentro del weave (src/local/weave*, scout, speculation)
# o detras de Weave::Enabled()/Active(). Uso: tools/weave-b/apagado-identico.sh  (sale 1 si algo nuevo se alcanza)
set -u
cd "$(git rev-parse --show-toplevel)"
fail=0
check() { # $1 simbolo  $2 regex de ficheros permitidos (definicion o caminos del weave)
  local hits
  hits=$(git grep --untracked -n -E "$1" -- 'src/*.cpp' 'src/*.h' 'src/*.inc' | grep -v -E "$2")
  if [ -n "$hits" ]; then echo "ALCANZABLE SIN WEAVE: $1"; echo "$hits"; fail=1; else echo "ok  $1: solo en el weave"; fi
}
WEAVE='^src/local/(weave|scout|speculation|write-guard|fresh-memory|live-switch|mode-toggle|hoist-watch)|^src/graphics/guest_gpu/(scout|speculation)'
check 'TryGetBackingPointer\(' "$WEAVE|^src/kernel/memory\.(h|cpp):"
check 'TryWriteCpuBacking\('  "$WEAVE|^src/kernel/memory\.(h|cpp):"
check 'BackingView\('         "$WEAVE|^src/kernel/memory\.(h|cpp):"
check 'BackingMappingEnd\('   "$WEAVE|^src/kernel/memory\.(h|cpp):|^src/kernel/memoryAddressSpace\.inc:"
check 'MappingEndOf\('        "^src/kernel/memoryAddressSpace\.inc:"
check 'GuardedCopy\('         "$WEAVE|^src/common/guardedCopy\.(h|cpp):|^src/common/hostException\.cpp:.*ResumeGuardedCopy"
check 'WriteGuard::'          "$WEAVE"
check 'FreshMemory::'         "$WEAVE|^src/kernel/memory\.cpp:.*FreshMemory::MarkBacking"
check '#include.*(write-guard\.h|fresh-memory\.h|mode-toggle\.h|live-switch\.h|hoist-watch\.h)' "$WEAVE|^src/kernel/memory\.cpp:2:#include \"local/fresh-memory\.h\""
# Protect con 4 argumentos (proteccion anterior): solo write-guard.h
hits=$(git grep --untracked -n -E 'VirtualMemory::Protect\([^;]*,[^;]*,[^;]*,' -- 'src/*.cpp' 'src/*.h' 'src/*.inc' | grep -v -E "$WEAVE")
[ -n "$hits" ] && { echo "ALCANZABLE SIN WEAVE: Protect(old)"; echo "$hits"; fail=1; } || echo "ok  Protect(..., old_mode): solo en el weave"
# FreshMemory::Enabled exige Weave::Enabled(): MarkBacking no crea nada con el weave apagado
grep -q 'if (!Weave::Enabled()) return false;' src/local/fresh-memory.h && echo "ok  FreshMemory exige Weave::Enabled()" || { echo "FALTA puerta Weave en fresh-memory.h"; fail=1; }
# Los interruptores nuevos nacen a 0
grep -E '\{[1-9]' src/local/weave-switches.cpp && { echo "interruptor encendido por defecto"; fail=1; } || echo "ok  interruptores nuevos a 0"
# Unico cambio en un camino existente: hostException compara RIP con la etiqueta de GuardedCopy (sin llamadores fuera del weave)
[ $fail = 0 ] && echo "APAGADO = IDENTICO: ningun camino nuevo alcanzable sin KYTY_WEAVE" || echo "FALLO"
exit $fail
