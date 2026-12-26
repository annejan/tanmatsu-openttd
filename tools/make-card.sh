#!/bin/bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# Puts together the folder "openttd" for the SD card:
#   data/   OpenTTD's own files (openttdd.grf, openttdw.grf, opntitle.dat,
#           no_sound.obs) and the graphics set OpenGFX
#   gm/     no_music.obm, the music set without music
#   lang/   english.lng
#   openttd.cfg  the first settings, when there is none
# Usage: make-card.sh <unpacked OpenGFX folder> <gen folder with lang/english.lng> <out folder>
# OpenGFX comes from https://cdn.openttd.org/opengfx-releases/ (GPL-2.0): this
# version of the game needs 0.4.7 or older, 8.0 stops it at the start.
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
[ -e "$OUT/openttd.cfg" ] || cp "$ROOT/tools/openttd.cfg" "$OUT/openttd.cfg"
du -sh "$OUT"
