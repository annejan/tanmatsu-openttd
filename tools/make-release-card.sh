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
cp "$BUILD/openttd.plg" "$CARD/openttd.plg"
cp "$ROOT/README.md" "$CARD/README.md"
cp "$ROOT/metadata/LICENSE" "$CARD/LICENSE.txt"
rm -f "$OUT"
# The same bytes from the same files: sorted names, fixed times.
(cd "$WORK/card" && find openttd -exec touch -d '2010-11-20 00:00:00 UTC' {} + && find openttd -type f | LC_ALL=C sort | zip -q -X -@ "$OUT")
echo "$OUT: $(stat -c %s "$OUT") bytes, $(unzip -l "$OUT" | tail -1 | awk '{print $2}') files"
