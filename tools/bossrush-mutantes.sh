#!/bin/bash
# (br-victoria) Errores metidos a proposito en src/port/ds-bossrush-victoria.h: tests/BossRushVictoriaTests.cpp tiene que
# cazarlos todos. Uso: tools/bossrush-mutantes.sh [casos]
cd "$(dirname "$0")/.." || exit 1
N=${1:-300000}
H=src/port/ds-bossrush-victoria.h
T=$(mktemp -d)
mkdir -p "$T/port"
vivos=0 total=0
m() { # nombre, texto, cambio
	total=$((total + 1))
	python3 -I - "$H" "$T/port/ds-bossrush-victoria.h" "$2" "$3" <<'P' || { echo "MUTANTE SIN APLICAR: $1"; vivos=$((vivos + 1)); return; }
import sys
s = open(sys.argv[1], encoding='utf8').read()
if s.count(sys.argv[3]) != 1: sys.exit(1)
open(sys.argv[2], 'w', encoding='utf8').write(s.replace(sys.argv[3], sys.argv[4]))
P
	if ! g++ -std=c++20 -O2 -w -I "$T" tests/BossRushVictoriaTests.cpp -o "$T/t"; then echo "NO COMPILA: $1"; vivos=$((vivos + 1)); return; fi
	r=$(timeout 300 "$T/t" "$N") && { echo "VIVO: $1"; vivos=$((vivos + 1)); return; }
	echo "cazado: $1 -> $(echo "$r" | grep FALLO | head -1)"
}
m "la bandera sola nunca vale (regla antigua)" "if (in.ms - m_flag_ms >= kConfirmMs) return Done(Verdict::FlagConfirmed);" ""
m "una carga no quita la base" "m_base    = false; //" "//"
m "entidad que no esta = muerta" "else if (in.e[i].present && in.e[i].hp == 0 && m_alive[i])" "else if (!in.e[i].present || in.e[i].hp == 0)"
m "basta una de las dos (Devorahombres)" "used > 0 && dead == used" "used > 0 && dead >= 1"
m "sin base al armar" "m_on = m_base = true;" "m_on = true;"
m "sin la segunda red (cuerpo sin bandera)" "in.ms - m_body_ms >= kBodyMs" "false"
m "cuerpo sin espera" "in.ms - m_body_ms >= kBodyMs" "true"
m "revivir no cuenta" "m_alive[i] = true, m_dead[i] = false;" "m_alive[i] = true;"
m "partida cargada: se queda ahi" "in.ms - m_broken >= kBrokenMs" "false"
m "sigue vigilando tras ganar" "		m_on = false;
		return v;" "		return v;"
m "orden sin reintento" "if (in.ms - m_ordered < kRetryMs) return Order::None;" "return Order::None;"
m "almas cambiando sin tope" "|| dt >= kTopMs))" "))"
m "cinematica sin tope" "if (in.cine && dt < kCineMs)" "if (in.cine)"
m "muerto sin tope" "if (in.ms - m_dead_ms < kDeadMs) return Order::None;" "return Order::None;"
m "viaja con el jugador muerto" "if (m_dead_ms >= 0) {" "if (false) {"
m "ignora el final del juego" "if (in.ending) {" "if (false) {"
m "Allant espera como los demas" "if (m_last) {" "if (false) {"
m "Allant con jefe detras" "&& !in.ending && !m_last && m_next" "&& m_next"
m "siguiente jefe sin limite" "m_next < kNextMax" "true"
m "nunca la via segura" "if (m_end >= kEndMax) return Order::Safe;" ""
m "sale antes del letrero" "(dt >= kSeeMs && steady)" "(steady)"
m "copia del mundo equivocado" "k = static_cast<uint32_t>(w) - 1u;" "k = static_cast<uint32_t>(w);"
m "segunda ventana mal" "0x2b1cu + 0x200u * k" "0x2b1cu + 400u * k"
rm -rf "$T"
echo "mutantes $total, vivos $vivos"
[ "$vivos" = 0 ]
