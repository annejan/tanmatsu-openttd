#!/bin/bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# The engine's side of the port, built for this PC with pc_host.c in place of
# the app: host/pc/openttd-pc. For tests of the video driver and the test
# script without a badge. One compiler job at a time; a second run compiles
# only what is missing (remove host/pc/obj after a change of a header).
# Usage: pc/build.sh        environment: CXX, CC, EXTRA (more compiler flags),
# AI=1 (with the computer players, in host/pc-ai)
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
C=$ROOT/components/openttd
UP=$C/OpenTTD
OUT=$ROOT/host/pc
AIARG=
if [ "${AI:-0}" = 1 ]; then
    OUT=$ROOT/host/pc-ai
    AIARG=AI
    EXTRA="${EXTRA:-} -DENABLE_AI -I$UP/src/3rdparty/squirrel/include -I$UP/src/script/api"
fi
GEN=$OUT/gen
mkdir -p "$OUT/obj"
"$C/tools/gen_engine.sh" "$UP" "$GEN"
FLAGS="-O1 -g -w -std=gnu++98 -fpermissive -fno-strict-aliasing -fno-strict-overflow -fno-lifetime-dse
 -fno-delete-null-pointer-checks -fno-aggressive-loop-optimizations -DUNIX -DNO_THREADS -DWITH_ZLIB -DNDEBUG
 -DGLOBAL_DATA_DIR=ottd_host_dir() -include $C/port/plugin/ottd_prefix.h -include $C/port/ottd_host.h
 -I$UP/src -I$GEN -I$C/port -I$C/port/plugin ${EXTRA:-}"
{
    python3 "$C/tools/engine_sources.py" "$UP" $AIARG | grep -v '/blitter/32bpp'
    echo "$GEN/rev.cpp"
    ls "$C"/port/plugin/*.cpp
} > "$OUT/files.txt"
fail=0
while read -r f; do
    o=$OUT/obj/$(echo "${f#$ROOT/}" | tr '/' '_').o
    [ -s "$o" ] && [ "$o" -nt "$f" ] && continue
    extra=
    case "$f" in */src/debug.cpp) extra="-include $C/port/plugin/ottd_debug_prefix.h" ;; esac
    if ! ${CXX:-g++} $FLAGS $extra -c "$f" -o "$o"; then
        echo "FAILED: $f"
        rm -f "$o"
        fail=1
    fi
done < "$OUT/files.txt"
[ $fail = 0 ] || exit 1
# The app's input map, with the badge's own event header (bsp/input.h of the
# managed component, which a badge build fetches) over three stub headers.
BSP=$ROOT/managed_components/badgeteam__badge-bsp
[ -f "$BSP/bsp/input.h" ] || { echo "No $BSP: make a badge build first"; exit 1; }
HOSTINC="-I$C/port -I$C/port/app -I$ROOT/pc/stubs -I$BSP"
${CC:-gcc} -O1 -g -Wall $HOSTINC -c "$C/port/app/ottd_input_map.c" -o "$OUT/obj/ottd_input_map.o"
# The music: the app's player and the OPL emulator.
D=$ROOT/components/dbopl
${CC:-gcc} -O1 -g -Wall $HOSTINC -I"$D/include" -c "$C/port/app/ottd_midi.c" -o "$OUT/obj/ottd_midi.o"
${CC:-gcc} -O1 -g -Wall $HOSTINC -c "$C/port/app/ottd_first_run.c" -o "$OUT/obj/ottd_first_run.o"
${CC:-gcc} -O1 -g -Wall $HOSTINC -c "$C/port/app/ottd_music.c" -o "$OUT/obj/ottd_music.o"
[ "$OUT/obj/dbopl.o" -nt "$D/dosbox/dbopl.cpp" ] || ${CXX:-g++} -O2 -w -I"$D" -c "$D/dosbox/dbopl.cpp" -o "$OUT/obj/dbopl.o"
${CXX:-g++} -O2 -w -I"$D" -I"$D/include" -c "$D/dbopl_c.cpp" -o "$OUT/obj/dbopl_c.o"
${CC:-gcc} -O1 -g $HOSTINC -c "$ROOT/pc/pc_host.c" -o "$OUT/obj/pc_host.o"
${CXX:-g++} "$OUT"/obj/*.o -Wl,--wrap=fopen -Wl,--wrap=fclose -Wl,--wrap=rename -lz -lm -o "$OUT/openttd-pc"
ls -la "$OUT/openttd-pc"
