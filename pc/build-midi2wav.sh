#!/bin/sh
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# Build host/pc/midi2wav: the badge's music player on the PC (pc/midi2wav.c).
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=$ROOT/host/pc
mkdir -p "$OUT/obj-midi"
D=$ROOT/components/dbopl
A=$ROOT/components/openttd/port/app
${CXX:-g++} -O2 -w -I"$D" -I"$D/include" -c "$D/dbopl_c.cpp" -o "$OUT/obj-midi/dbopl_c.o"
${CXX:-g++} -O2 -w -I"$D" -c "$D/dosbox/dbopl.cpp" -o "$OUT/obj-midi/dbopl.o"
${CC:-gcc} -O2 -Wall -Wextra -I"$A" -I"$D/include" -c "$A/ottd_midi.c" -o "$OUT/obj-midi/ottd_midi.o"
${CC:-gcc} -O2 -Wall -Wextra -I"$A" -c "$ROOT/pc/midi2wav.c" -o "$OUT/obj-midi/midi2wav.o"
${CXX:-g++} "$OUT/obj-midi/midi2wav.o" "$OUT/obj-midi/ottd_midi.o" "$OUT/obj-midi/dbopl_c.o" "$OUT/obj-midi/dbopl.o" -lm -o "$OUT/midi2wav"
echo "$OUT/midi2wav"
