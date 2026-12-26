#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Write components/openttd/port/app/genmidi_freedoom.h from the GENMIDI lump
of a Freedoom WAD (freedoom1.wad of the release, read from the zip or loose).

    python3 -I tools/make-genmidi.py freedoom1.wad > .../genmidi_freedoom.h
"""
import hashlib
import struct
import sys

data = open(sys.argv[1], "rb").read()
count, table = struct.unpack_from("<II", data, 4)
for i in range(count):
    at, size, name = struct.unpack_from("<II8s", data, table + i * 16)
    if name.rstrip(b"\0") == b"GENMIDI":
        lump = data[at:at + size]
        break
else:
    sys.exit("no GENMIDI lump")
body = lump[:8 + 175 * 36]
print("""// SPDX-FileCopyrightText: 2001-2024 Contributors to the Freedoom project
// SPDX-License-Identifier: BSD-3-Clause
//
// The GENMIDI lump of Freedoom 0.13.0 (freedoom1.wad of the release at
// https://github.com/freedoom/freedoom/releases/tag/v0.13.0; SHA-256 of the
// lump %s),
// without the instrument names at its end: 175 instruments for an OPL chip,
// the 128 of General MIDI and the 47 drums of notes 35 to 81. Made by
// tools/make-genmidi.py; port/app/ottd_midi.c has the format.
#pragma once
#include <stdint.h>

static const uint8_t genmidi_freedoom[%d] = {""" % (hashlib.sha256(lump).hexdigest(), len(body)))
for j in range(0, len(body), 20):
    print("    " + ", ".join("0x%02x" % b for b in body[j:j + 20]) + ",")
print("};")
