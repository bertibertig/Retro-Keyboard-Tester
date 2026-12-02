#!/bin/sh
# Run RKT7.exe under Wine/Xvfb and play an action script.
# Usage: tools/wine-session.sh <outdir> <actions.sh> [exe args...]
# The action script is sourced; it can use $X $Y $WIDTH $HEIGHT (window
# geometry), shot NAME (screenshot to outdir/NAME.png) and xdotool.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=$1; ACT=$2; shift 2
mkdir -p "$OUT"
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-rkt}
export WINEDEBUG=-all
# no sound from test runs (click/alarm would play on the host)
export WINEDLLOVERRIDES="winepulse.drv,winealsa.drv,wineoss.drv,winecoreaudio.drv=d"
DISP=:${RKT_DISPLAY:-96}
Xvfb $DISP -screen 0 1280x900x24 >/dev/null 2>&1 &
XPID=$!
trap 'kill $XPID 2>/dev/null; wineserver -k 2>/dev/null || true' EXIT
sleep 1
export DISPLAY=$DISP
shot() { import -window root "$OUT/$1.png"; }
LANG=${RKT_LANG:-de_DE.UTF-8} wine "$ROOT/win7/build/RKT7.exe" "$@" &
sleep ${RKT_WAIT:-6}
WID=$(xdotool search --name "Retro Keyboard Tester" | head -1)
xdotool windowactivate --sync "$WID" 2>/dev/null || true
eval "$(xdotool getwindowgeometry --shell "$WID")"
. "$ACT"
echo "$OUT"
