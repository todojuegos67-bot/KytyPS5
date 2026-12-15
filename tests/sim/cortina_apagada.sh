#!/bin/bash
# KYTY_LOAD_CURTAIN apagado = identico a la base. Uso: tests/sim/cortina_apagada.sh [base] (por defecto origin/wolv-base-v2)
# 1) Codigo: cada linea nueva que llama a LoadCurtain:: o a la ventana KYTY_BINDLESS_LOAD_EXIT va detras de su Enabled().
# 2) Comportamiento: el arnes con el codigo real (loadCurtain.h) sin KYTY_LOAD_CURTAIN da los mismos fotogramas
#    (subida, mostrado, VRAM sobre presupuesto) que sin cortina, en todos los escenarios.
# 3) Mutacion: si TrimBytesPerSecond no mirara Enabled(), la prueba 2 lo caza.
set -u
cd "$(git rev-parse --show-toplevel)"
BASE=${1:-origin/wolv-base-v2}
fail=0
echo "== 1) llamadas nuevas y su guarda (diff contra $BASE)"
git diff "$BASE" -U0 -- src | grep '^+' | grep -v '^+++' | grep -n 'LoadCurtain::\|BindlessLoadExitWindow\|ResetNext()' > /tmp/cortina_llamadas.txt
cat /tmp/cortina_llamadas.txt
# Guardas conocidas: Enabled() en la misma expresion, o dentro de funciones que solo se llaman con ella.
while IFS= read -r l; do
	case "$l" in
		*"LoadCurtain::Enabled()"*|*"BindlessLoadExitEnabled()"*) ;;   # guarda en la misma linea
		*"curtain ? curtain_left"*|*"Gate::Make"*|*"UpdateMsPerMb"*|*"DrainGate"*|*"LoadCurtain::Gate gate"*|*"LoadCurtain::Get().drain.store"*) ;; # dentro de if (curtain|curtain_on|drain), que exigen Enabled()
		*"Fsr3::FrameGen::ResetNext();"*|*"Dlssg::ResetNext();"*) ;;    # dentro del if (... Enabled() && TakeFgReset())
		*"void ResetNext()"*|*"g_reset_next"*|*"static bool BindlessLoadExitWindow("*) ;; # definiciones
		*"LoadCurtain::Get().drain.load("*) ;;                          # continua la linea anterior: !curtain_on && Enabled() &&
		*"TrimBytesPerSecond(TrimBytesPerSecond())"*) ;;                # devuelve el normal si !Enabled() (prueba 2)
		*) echo "SIN GUARDA: $l"; fail=1 ;;
	esac
done < /tmp/cortina_llamadas.txt
echo "== 2) comportamiento con la cortina apagada (codigo real)"
T=$(mktemp -d)
g++ -O2 -std=c++20 -Isrc -o "$T/arnes" tests/sim/cortina_carga_arnes.cpp || exit 1
CORTINA_APAGADA=1 "$T/arnes" 2700001 2700100 20 2>/dev/null | grep APAGADO | tee "$T/out.txt"
grep -q 'diferencias=[1-9]' "$T/out.txt" && fail=1
echo "== 3) mutacion: TrimBytesPerSecond sin mirar Enabled()"
mkdir -p "$T/src/common" && cp src/common/*.h "$T/src/common/"
sed -i 's/return Enabled() \&\& Holding() ? (std::max)(normal, curtain) : normal;/return (std::max)(normal, curtain);/' "$T/src/common/loadCurtain.h"
g++ -O2 -std=c++20 -I"$T/src" -Isrc -o "$T/mut" tests/sim/cortina_carga_arnes.cpp || exit 1
CORTINA_APAGADA=1 "$T/mut" 2700001 2700100 20 2>/dev/null | grep APAGADO | tail -1 | tee "$T/mut.txt"
grep -q 'diferencias=[1-9]' "$T/mut.txt" || { echo "LA MUTACION NO SE CAZO"; fail=1; }
rm -rf "$T"
[ $fail = 0 ] && echo "RESULTADO: apagado = identico" || echo "RESULTADO: FALLO"
exit $fail
