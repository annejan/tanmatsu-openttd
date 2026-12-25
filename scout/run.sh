#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Scout tool: run a patched OpenTTD (scout/patches/*-null-video-scout.patch) headless
# on one core, with the 8bpp blitter drawing into a memory buffer.
# Usage: scout/run.sh <16|105> <cfg> <ticks> <WxH> [wrapper...] -- [openttd args, e.g. -g save.sav]
#   scout/run.sh 16 cfg8 3000 800x480 valgrind --tool=massif --massif-out-file=m.out -- -g host/saves/v16_m8_y10.sav
# Environment (read by the patch): SCOUT_NODRAW, SCOUT_TOWN, SCOUT_REDRAW=n, SCOUT_SHOT=file.ppm,
# SCOUT_SAVE=file.sav, SCOUT_WINDOWS=n. SCOUT_BLITTER is set here unless given.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
CORE=${CORE:-9}
ver=$1; cfg=$2; ticks=$3; res=$4; shift 4
wrap=()
while [ $# -gt 0 ] && [ "$1" != "--" ]; do wrap+=("$1"); shift; done
[ $# -gt 0 ] && shift
if [ "$ver" = 16 ]; then
    cd "$ROOT/host/b16" || exit 1
    export HOME=$ROOT/host/home16 XDG_DATA_HOME=$ROOT/host/home16/xdg XDG_CONFIG_HOME=$ROOT/host/home16/xdg
else
    cd "$ROOT/upstream-1.0.5/bin" || exit 1
    export HOME=$ROOT/host/home105
fi
export SCOUT_BLITTER=${SCOUT_BLITTER:-8bpp-optimized}
[ $# -eq 0 ] && set -- -g
exec taskset -c "$CORE" "${wrap[@]}" ./openttd -x -c "$HOME/$cfg.cfg" -v "null:ticks=$ticks" -s null -m null -r "$res" "$@"
