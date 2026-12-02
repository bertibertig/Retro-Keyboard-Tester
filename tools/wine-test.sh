#!/bin/sh
# Start RKT7.exe under Wine on a virtual X display, press some keys and take
# screenshots. Usage: tools/wine-test.sh [outdir]
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=${1:-$ROOT/win7/build/wine-test}
EXE=$ROOT/win7/build/RKT7.exe
mkdir -p "$OUT"
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-rkt}
export WINEDEBUG=-all
# no sound from test runs (click/alarm would play on the host)
export WINEDLLOVERRIDES="winepulse.drv,winealsa.drv,wineoss.drv,winecoreaudio.drv=d"
DISP=:97
Xvfb $DISP -screen 0 1280x900x24 >/dev/null 2>&1 &
XPID=$!
trap 'kill $XPID 2>/dev/null; wineserver -k 2>/dev/null || true' EXIT
sleep 1
export DISPLAY=$DISP
[ -d "$WINEPREFIX" ] || wineboot -i >/dev/null 2>&1
LANG=${RKT_LANG:-de_DE.UTF-8} wine "$EXE" &
sleep ${RKT_WAIT:-6}
WID=$(xdotool search --name "Retro Keyboard Tester" | head -1)
xdotool windowactivate --sync "$WID" 2>/dev/null || xdotool windowfocus "$WID"
sleep 1
import -window root "$OUT/01-start.png"
for k in Escape F1 q w e r t z a s d f Return Shift_L Control_L Alt_L space Up Left Home KP_1 KP_Add Super_L; do
  xdotool key --delay 40 "$k"
done
# hold three keys at once
xdotool keydown a keydown s keydown d; sleep 0.3; import -window root "$OUT/02-held.png"
xdotool keyup a keyup s keyup d
# typematic: hold j
xdotool keydown j; sleep 1.5; xdotool keyup j
# chatter: very fast double tap
xdotool key --delay 5 k k
sleep 0.5
import -window root "$OUT/03-after.png"
echo "$OUT"
