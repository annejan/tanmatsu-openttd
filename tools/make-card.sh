#!/bin/bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# Puts together the folder "openttd" for the SD card:
#   data/   OpenTTD's own files (openttdd.grf, openttdw.grf, opntitle.dat,
#           no_sound.obs) and the graphics set OpenGFX
#   gm/     no_music.obm, the music set without music
#   lang/   english.lng
#   ai/     compat_*.nut, which every computer player needs; no players
#   openttd.cfg  the first settings, when there is none
#   gm/openmsx/        the music set OpenMSX, when its folder is given
# Usage: make-card.sh <unpacked OpenGFX folder> <gen folder with lang/english.lng> <out folder> [<unpacked OpenMSX folder>]
# OpenGFX comes from https://cdn.openttd.org/opengfx-releases/ (GPL-2.0): this
# version of the game needs 0.4.7 or older, 8.0 stops it at the start.
# OpenMSX comes from https://cdn.openttd.org/openmsx-releases/ (GPL-2.0);
# 0.4.2 works. The sounds are made by tools/make-sfx.py.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
GFX=$1
GEN=$2
OUT=$3
BIN=$ROOT/components/openttd/OpenTTD/bin
mkdir -p "$OUT/data/opengfx" "$OUT/lang" "$OUT/gm"
cp "$BIN/data/openttdd.grf" "$BIN/data/openttdw.grf" "$BIN/data/opntitle.dat" "$BIN/data/no_sound.obs" "$OUT/data/"
cp "$GFX"/*.grf "$GFX"/*.obg "$GFX"/license.txt "$GFX"/readme.txt "$OUT/data/opengfx/"
cp "$BIN/gm/no_music.obm" "$OUT/gm/"
cp "$GEN/lang/english.lng" "$OUT/lang/"
# What every computer player needs; the players themselves are not in the
# package (README.md says where they come from).
mkdir -p "$OUT/ai/library"
cp "$BIN"/ai/compat_*.nut "$OUT/ai/"
if [ $# -ge 4 ]; then
    mkdir -p "$OUT/gm/openmsx"
    cp "$4"/*.mid "$4"/openmsx.obm "$4"/license.txt "$4"/readme.txt "$OUT/gm/openmsx/"
fi
[ -e "$OUT/openttd.cfg" ] || cp "$ROOT/tools/openttd.cfg" "$OUT/openttd.cfg"
du -sh "$OUT"
