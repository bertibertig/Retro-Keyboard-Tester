#!/bin/sh
# Mouse tab smoke test under Wine/Xvfb. Usage: tools/wine-mouse-test.sh [outdir]
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=${1:-$ROOT/win7/build/wine-mouse-test}
mkdir -p "$OUT"
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-rkt}
export WINEDEBUG=-all
# no sound from test runs (click/alarm would play on the host)
export WINEDLLOVERRIDES="winepulse.drv,winealsa.drv,wineoss.drv,winecoreaudio.drv=d"
DISP=:98
Xvfb $DISP -screen 0 1280x900x24 >/dev/null 2>&1 &
XPID=$!
trap 'kill $XPID 2>/dev/null; wineserver -k 2>/dev/null || true' EXIT
sleep 1
export DISPLAY=$DISP
LANG=${RKT_LANG:-de_DE.UTF-8} wine "$ROOT/win7/build/RKT7.exe" &
sleep ${RKT_WAIT:-6}
WID=$(xdotool search --name "Retro Keyboard Tester" | head -1)
xdotool windowactivate --sync "$WID" 2>/dev/null || true
eval "$(xdotool getwindowgeometry --shell "$WID")"
# second tab ("Maus"/"Mouse") sits right of the first one below menu bar and toolbar
xdotool mousemove $((X + 95)) $((Y + 72)) click 1
sleep 0.5
import -window root "$OUT/01-tab.png"
CX=$((X + 300)); CY=$((Y + 300))
xdotool mousemove $CX $CY
# circles
i=0; while [ $i -lt 120 ]; do
  dx=$(( (i % 40) - 20 )); xdotool mousemove_relative -- $((dx / 4)) $(( (i / 40 % 2) * 2 - 1 )); i=$((i + 1)); done
xdotool mousemove $CX $CY
xdotool click 1; sleep 0.2; xdotool click 3; sleep 0.2; xdotool click 2; sleep 0.2
xdotool click 8; sleep 0.2; xdotool click 9; sleep 0.2
xdotool click --repeat 5 --delay 30 5; sleep 0.3; xdotool click --repeat 3 --delay 30 4; sleep 0.2
xdotool click 5; sleep 0.05; xdotool click 4    # fast reversal
xdotool click 6; xdotool click 7
sleep 0.3
xdotool mousedown 1; sleep 0.05; xdotool mouseup 1; sleep 0.01; xdotool mousedown 1; sleep 0.05; xdotool mouseup 1  # double click defect
sleep 0.5
import -window root "$OUT/02-after.png"
echo "$OUT"
