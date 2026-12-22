#!/bin/bash
# Pruebas de render-22b (Linux). T: 3rdparty del emulador con los submodulos; XBYAK: sus cabeceras; GENERADO: las que genera
# CMake; ANTES: el arbol de 0b1dfe164 (sin el, lo saca git); SALIDA: donde compilar; SOLO_CORRER=1: sin compilar.
cd "$(dirname "$0")/../.." || exit 1
R=$PWD; T=${T:-$R/3rdparty}; O=${SALIDA:-$(mktemp -d)}; mal=0
A=${ANTES:-$O/antes}; [ -d "$A/src" ] || { mkdir -p "$A" && git archive 0b1dfe164 src | tar -x -C "$A"; } || exit 1
monta() { # arbol salida prueba [opciones]
	local d=$1 o=$2 p=$3; shift 3
	(cd "$d" && I=src/graphics/shader/recompiler/ir && ${CXX:-clang++} -std=c++20 -O2 -w -mavx2 "$@" -I src -I src/local ${XBYAK:+-I $XBYAK} ${GENERADO:+-I $GENERADO} \
		-I $T/fmt/include -I $T/magic_enum/include/magic_enum -I $T/magic_enum/include -I $T/spdlog/include -I $T/xxHash -I $T/tracy/public \
		-I $T/Vulkan-Headers/include -I $T/SPIRV-Headers/include -I $T/VulkanMemoryAllocator/include "$p" $I/BdaReadPlan.cpp src/graphics/guest_gpu/gpu_format.cpp \
		$I/passes/ResourceMaterialization.cpp $I/passes/SrtWalker.cpp src/local/jit-arena.cpp $T/fmt/src/format.cc -o "$o" -lpthread) || { echo "no compila: $o"; exit 1; }
}
P=$R/tools/render-22b/prestamo-test.cpp
[ -n "$SOLO_CORRER" ] || {
monta "$A" $O/pa $P; monta $R $O/pn $P; monta $R $O/pf $P -DKYTY_PRUEBA_PRESTAMO_FALLO=1
monta $R $O/rm $R/tests/ResourceMaterializationTests.cpp; (export CXX=${CXX_TSAN:-g++}; monta $R $O/pt $P -g -O1 -fsanitize=thread)
}
${CXX:-clang++} -std=c++20 -O2 -I src/local tools/render-22b/ruta-normal-test.cpp -o $O/rn -lpthread || exit 1
${CXX_TSAN:-g++} -std=c++20 -O1 -g -fsanitize=thread -I src/local tools/render-22b/ruta-normal-test.cpp -o $O/rnt -lpthread || exit 1
falla() { (ulimit -v 3000000; timeout 60 "$O/pf" "$@"); } # (el fallo puede hacerle crecer sin fin)
resumen() { "$@" 2>/dev/null | grep '^resumen' || echo "sin resumen"; }
for s in 22 1234 99; do
	antes=$(resumen $O/pa ${N:-20000} $s); echo "antes:           $antes"
	for m in 0 1; do
		r=$(KYTY_PRESTAMO=$m resumen $O/pn ${N:-20000} $s)
		[ "$r" = "$antes" ] && echo "KYTY_PRESTAMO=$m: igual" || { echo "KYTY_PRESTAMO=$m: DISTINTO $r"; mal=1; }
	done
	export SOLO_VALORES=1
	[ "$(KYTY_PRESTAMO=2 resumen $O/pn ${N:-20000} $s)" = "$(resumen $O/pa ${N:-20000} $s)" ] && echo "KYTY_PRESTAMO=2: igual" || { echo "KYTY_PRESTAMO=2: DISTINTO"; mal=1; }
	unset SOLO_VALORES
	[ "$(KYTY_PRESTAMO=1 resumen falla 300 $s)" = "$(resumen $O/pa 300 $s)" ] && { echo "el fallo inyectado (no vaciar al devolver) NO se ve"; mal=1; } || echo "el fallo inyectado se ve"
done
SOLO_VALORES=1 KYTY_PRESTAMO=2 $O/pn ${N:-3000} 5 2>/dev/null | grep -q DISTINTA && { echo "modo 2: da diferencias falsas"; mal=1; } || echo "modo 2: ninguna diferencia"
SOLO_VALORES=1 KYTY_PRESTAMO=2 falla 300 5 2>/dev/null | grep -q DISTINTA && echo "modo 2 ve el fallo inyectado" || { echo "modo 2 NO ve el fallo inyectado"; mal=1; }
KYTY_PRESTAMO=1 $O/pt 400 2>&1 | grep -q "WARNING: ThreadSanitizer" && { echo "TSan: carreras"; mal=1; } || echo "TSan: limpio"
for m in 0 1 2; do KYTY_PRESTAMO=$m $O/rm || mal=1; done
$O/pa 1 2>&1 | grep "por mat"; KYTY_PRESTAMO=1 $O/pn 1 2>&1 | grep "por mat"
$O/rn || mal=1; $O/rnt | tail -1; [ ${PIPESTATUS[0]} = 0 ] || mal=1
[ $mal = 0 ] && echo "TODO BIEN" || { echo "HAY FALLOS"; exit 1; }
