#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Write a MIDI file for a microphone: one note for a second, a second of
silence, four times. The note sounds as 988 Hz (the flute of the bank plays
an octave under its key), on twelve channels at once: one voice of the chip
is too quiet to find in a room.

    tests/make-music-test.py > <game folder>/test.mid
    script: music test.mid
"""
import struct
import sys


def vlq(n):
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.insert(0, (n & 0x7F) | 0x80)
        n >>= 7
    return bytes(out)


CHANNELS = [c for c in range(13) if c != 9]
events = b"".join(vlq(0) + bytes([0xC0 | c, 73, 0xB0 | c, 7, 127]) for c in CHANNELS)
for _ in range(4):
    events += b"".join(vlq(0) + bytes([0x90 | c, 95, 127]) for c in CHANNELS)
    events += vlq(960) + b"".join(vlq(0) + bytes([0x80 | c, 95, 0]) for c in CHANNELS)[1:]
    events += vlq(960) + bytes([0xB0, 123, 0])
events += vlq(0) + b"\xff\x2f\x00"
sys.stdout.buffer.write(b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(events)) + events)
