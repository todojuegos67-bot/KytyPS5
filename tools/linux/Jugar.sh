#!/usr/bin/env bash
# Demon's Souls PC (Linux, experimental): starts kyty_emulator with the same settings as the Windows package
# (launch.json: environment switches + command line). Equivalent of run.cmd / run-windows.ps1 -Prompt -Follow.
#   ./Jugar.sh                     the remembered game folder (game-path.txt), asked the first time
#   ./Jugar.sh <game folder|.zar>  the game (folder with eboot.bin, PPSA01341) and remember it
#   ./Jugar.sh <game> --fullscreen extra emulator options after the game
set -euo pipefail
DIR="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
cd "$DIR"
EXE="$DIR/kyty_emulator"
[ -x "$EXE" ] || { echo "No se encuentra kyty_emulator junto a Jugar.sh." >&2; exit 1; }

GAME="${1:-}"; [ $# -gt 0 ] && shift
if [ -z "$GAME" ] && [ -s game-path.txt ]; then GAME="$(head -n1 game-path.txt)"; fi
if [ -z "$GAME" ]; then
	if command -v zenity >/dev/null 2>&1; then GAME="$(zenity --file-selection --directory --title="Carpeta del juego (PPSA01341, con eboot.bin)" || true)"
	else read -r -p "Ruta de la carpeta del juego (con eboot.bin): " GAME; fi
fi
if [ ! -f "$GAME/eboot.bin" ] && [[ ! ( "$GAME" == *.zar && -f "$GAME" ) ]]; then
	echo "No es una carpeta del juego (falta eboot.bin): $GAME" >&2; exit 1
fi
printf '%s\n' "$GAME" > game-path.txt

# Environment and command line from launch.json (the Windows run-windows.json), without the Windows-only parts.
mapfile -t ENVS < <(python3 -c 'import json,sys
d=json.load(open("launch.json"))
for k,v in d.get("environment",{}).items():
    if k=="KYTY_SRT_AOT_LIBRARY": continue
    print(f"{k}={v}")')
mapfile -t OPTS < <(python3 -c 'import json
c=json.load(open("launch.json")).get("command",[])
if c and c[0]=="--": c=c[1:]
c=c[1:]  # the executable
i=0
while i<len(c):
    if c[i]=="--game": i+=2; continue
    print(c[i]); i+=1')
for e in "${ENVS[@]}"; do export "$e"; done

mkdir -p _Logs
STAMP="$(date +%Y%m%d-%H%M%S)"
export KYTY_RUN_LOG="$DIR/_Logs/$STAMP.out.log"
echo "Juego: $GAME"
echo "Log:   $KYTY_RUN_LOG"
set +e
"$EXE" --game "$GAME" "${OPTS[@]}" --redzone "$@" > >(tee "$KYTY_RUN_LOG") 2> "$DIR/_Logs/$STAMP.err.log"
rc=$?
set -e
[ $rc -ne 0 ] && echo "El emulador termino con codigo $rc (mira _Logs/$STAMP.err.log)."
exit $rc
