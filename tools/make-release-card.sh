#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# Makes openttd-card.zip, the folder "openttd" for the SD card that goes with
# a release: OpenTTD's own data files and texts (from the build), the engine,
# and the free sets OpenGFX 0.4.7, OpenSFX 1.0.3 (made smaller by
# tools/make-sfx.py) and OpenMSX 0.4.2 from cdn.openttd.org. The sets are
# checked against the SHA-256 values below. No file of the original game.
#
# The zip is two things: unpacked on the SD card it is the folder /openttd of
# an install by hand, and tools/make-store.py makes the app repository's
# entry from it, where the same files are the app's assets.
#
# The source archives of the three sets are downloaded too and stay in the
# downloads folder: CI attaches them to the release, so that the sources are
# offered from the place that offers the sets (SOURCES.txt in the zip).
#
#   tools/make-release-card.sh <build folder> <out.zip> [<folder that has or gets the downloads>]
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=$(cd "$1" && pwd)
OUT=$(realpath "$2")
CACHE=${3:-$(mktemp -d)}
mkdir -p "$CACHE"
CACHE=$(cd "$CACHE" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

fetch() {  # <path under cdn.openttd.org> <sha256>
    local file=$CACHE/$(basename "$1")
    [ -s "$file" ] || curl -sSfL -o "$file" "https://cdn.openttd.org/$1"
    echo "$2  $file" | sha256sum -c - >/dev/null || { echo "Wrong SHA-256: $file"; exit 1; }
    echo "$file"
}
GFX=$(fetch opengfx-releases/0.4.7/opengfx-0.4.7-all.zip 10032c683f98b4d378c0651118a4858ae6d3f0a5059302dc3f96bfbfcdc67241)
SFX=$(fetch opensfx-releases/1.0.3/opensfx-1.0.3-all.zip e0a218b7dd9438e701503b0f84c25a97c1c11b7c2f025323fb19d6db16ef3759)
MSX=$(fetch openmsx-releases/0.4.2/openmsx-0.4.2-all.zip 5a4277a2e62d87f2952ea5020dc20fb2f6ffafdccf9913fbf35ad45ee30ec762)

fetch opengfx-releases/0.4.7/opengfx-0.4.7-source.tar.xz 96fb5db8246cbc676057d4d2f7ea7aa3e0772c18f2df49f0a4126b20af5f3695 >/dev/null
fetch opensfx-releases/1.0.3/opensfx-1.0.3-source.tar.xz 43cacb3ca2d86e5729d19c7fcf2533e1bb9c9a32a39f515cf6cbe665ec32635c >/dev/null
fetch openmsx-releases/0.4.2/openmsx-0.4.2-source.tar.xz 0f5196f9045c9123ed9207930a73871811654e46e7de2d079be8f8ee501ba840 >/dev/null

# Unpack with Python: the archives are data, nothing of them is run. Every
# file goes flat into its folder, whatever path the archive gives it.
python3 -I - "$GFX" "$SFX" "$MSX" "$WORK" <<'PY'
import io, os, sys, tarfile, zipfile
for archive, name in zip(sys.argv[1:4], ("gfx", "sfx", "msx")):
    out = os.path.join(sys.argv[4], name)
    os.makedirs(out)
    z = zipfile.ZipFile(archive)
    for n in z.namelist():
        if n.endswith(".tar"):
            t = tarfile.open(fileobj=io.BytesIO(z.read(n)))
            for m in t.getmembers():
                if m.isfile():
                    open(os.path.join(out, os.path.basename(m.name)), "wb").write(t.extractfile(m).read())
        elif not n.endswith("/"):
            open(os.path.join(out, os.path.basename(n)), "wb").write(z.read(n))
PY

CARD=$WORK/card/openttd
mkdir -p "$CARD"
"$ROOT/tools/make-card.sh" "$WORK/gfx" "$BUILD/esp-idf/openttd/gen" "$CARD" "$WORK/msx" >/dev/null
python3 -I "$ROOT/tools/make-sfx.py" "$WORK/sfx" "$CARD/data/opensfx" >/dev/null
cp "$WORK/sfx/license.txt" "$WORK/sfx/readme.txt" "$CARD/data/opensfx/"
cat > "$CARD/data/opensfx/CHANGED.txt" <<'TXT'
This folder is a changed copy of OpenSFX 1.0.3 (https://cdn.openttd.org/opensfx-releases/1.0.3/).
Changed for the Tanmatsu port of OpenTTD: every sound is at 11025 Hz and 8 bits, in place of
44100 Hz and 16 bits, and opensfx.obs has the checksum of the changed opensfx.cat. Nothing else.
The licences of OpenSFX apply to this copy as they do to the original: license.txt and readme.txt.
The tool that made it: tools/make-sfx.py of the port's repository.
TXT
cat > "$CARD/SOURCES.txt" <<'TXT'
What is in this folder, its licence, and where its source is.

The source archives named below are attached to the releases of this port:
https://github.com/annejan/tanmatsu-openttd/releases

openttd.plg, data/openttdd.grf, data/openttdw.grf, data/opntitle.dat, data/no_sound.obs,
gm/no_music.obm, lang/english.lng, ai/compat_0.7.nut, ai/compat_1.0.nut
    OpenTTD 1.0.5, GNU General Public License version 2. openttd.plg is the game's engine, built
    for the Tanmatsu. Source: https://github.com/annejan/tanmatsu-openttd (the port, with OpenTTD
    as a git submodule at the tag 1.0.5 of https://github.com/OpenTTD/OpenTTD). The licence texts
    of everything in the engine and the app are in the app's LICENSE file.

data/opengfx/
    OpenGFX 0.4.7, unchanged, GNU General Public License version 2 (data/opengfx/license.txt).
    Source: opengfx-0.4.7-source.tar.xz, with the release of this port on GitHub and at
    https://cdn.openttd.org/opengfx-releases/0.4.7/

data/opensfx/
    OpenSFX 1.0.3, changed (data/opensfx/CHANGED.txt): Creative Commons Attribution-ShareAlike 3.0
    Unported, with some sounds also under the GNU General Public License version 2 or later and
    the Common Development and Distribution License 1.1. data/opensfx/readme.txt names the author
    and the licence of every sound; data/opensfx/license.txt has the texts. Source:
    opensfx-1.0.3-source.tar.xz, with the release of this port on GitHub and at
    https://cdn.openttd.org/opensfx-releases/1.0.3/ ; the change is made by tools/make-sfx.py of
    the port's repository.

gm/openmsx/
    OpenMSX 0.4.2, unchanged, GNU General Public License version 2 (gm/openmsx/license.txt;
    gm/openmsx/readme.txt names the author of every song). Source: openmsx-0.4.2-source.tar.xz,
    with the release of this port on GitHub and at https://cdn.openttd.org/openmsx-releases/0.4.2/
TXT
cp "$BUILD/openttd.plg" "$CARD/openttd.plg"
cp "$ROOT/README.md" "$CARD/README.md"
cp "$ROOT/metadata/LICENSE" "$CARD/LICENSE.txt"
rm -f "$OUT"
# The same bytes from the same files: sorted names, fixed times.
(cd "$WORK/card" && find openttd -exec touch -d '2010-11-20 00:00:00 UTC' {} + && find openttd -type f | LC_ALL=C sort | zip -q -X -@ "$OUT")
echo "$OUT: $(stat -c %s "$OUT") bytes, $(unzip -l "$OUT" | tail -1 | awk '{print $2}') files"
