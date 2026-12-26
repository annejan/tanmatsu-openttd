#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Make a small sound set for the badge from OpenSFX.

    tools/make-sfx.py <folder with opensfx.cat and opensfx.obs> <card folder>/data/opensfx

OpenSFX 1.0.3 is 73 sounds of 44.1 kHz and 16 bits, 13 MB. OpenTTD 1.0.5 reads
a sound from the card each time it plays it: the largest is 357 KB, a quarter
of a second of the card for one sound. This writes them at 11025 Hz and 8 bits
(the rate and size of the original game's sounds): 1.6 MB, and 45 KB at most.

The result is a changed copy of OpenSFX: its licence (CC BY-SA 3.0 for 1.0.3)
goes with it, with a line that says what was changed. It is not in this
repository.
"""
import hashlib
import os
import struct
import sys

RATE = 11025


def wav_parts(blob):
    """The format and the samples of a RIFF file, and its whole length."""
    if blob[:4] != b"RIFF" or blob[8:12] != b"WAVE":
        raise ValueError("not a WAV file")
    length = 8 + struct.unpack_from("<I", blob, 4)[0]
    at, fmt, data = 12, None, None
    while at + 8 <= length:
        tag, size = blob[at:at + 4], struct.unpack_from("<I", blob, at + 4)[0]
        if tag == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", blob, at + 8)
        elif tag == b"data":
            data = blob[at + 8:at + 8 + size]
            break
        at += 8 + size + (size & 1)
    if fmt is None or data is None:
        raise ValueError("WAV file without format or samples")
    return fmt, data, length


def smaller(fmt, data):
    """Mono samples of any rate and 8 or 16 bits as unsigned 8 bits at RATE."""
    _, channels, rate, _, _, bits = fmt
    if channels != 1 or bits not in (8, 16):
        raise ValueError("%d channels of %d bits" % (channels, bits))
    if bits == 16:
        samples = [s[0] for s in struct.iter_unpack("<h", data[:len(data) & ~1])]
    else:
        samples = [(b - 128) << 8 for b in data]
    step = rate / RATE
    out = bytearray()
    at = 0.0
    while at < len(samples):
        # The mean of the samples that one new sample covers.
        part = samples[int(at):max(int(at) + 1, int(at + step))]
        out.append(max(0, min(255, (sum(part) // len(part) >> 8) + 128)))
        at += step
    return bytes(out)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    source, target = sys.argv[1], sys.argv[2]
    cat = open(os.path.join(source, "opensfx.cat"), "rb").read()
    count = (struct.unpack_from("<I", cat, 0)[0] & 0x7FFFFFFF) // 8
    table = [struct.unpack_from("<II", cat, i * 8) for i in range(count)]
    starts = [offset & 0x7FFFFFFF for offset, _ in table] + [len(cat)]
    entries = []
    for i in range(count):
        entry = cat[starts[i]:starts[i + 1]]
        name_end = 1 + entry[0]
        fmt, data, length = wav_parts(entry[name_end:])
        samples = smaller(fmt, data)
        wav = (b"RIFF" + struct.pack("<I", 36 + len(samples)) + b"WAVE" +
               b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, RATE, RATE, 1, 8) +
               b"data" + struct.pack("<I", len(samples)) + samples)
        # The sound's title follows the file.
        entries.append((entry[:name_end], wav, entry[name_end + length:]))
    out = bytearray()
    at = count * 8
    for i, (name, wav, rest) in enumerate(entries):
        # Bit 31 of the first offset: the sounds have their own rate.
        out += struct.pack("<II", at | (0x80000000 if i == 0 else 0), len(wav))
        at += len(name) + len(wav) + len(rest)
    for name, wav, rest in entries:
        out += name + wav + rest
    os.makedirs(target, exist_ok=True)
    open(os.path.join(target, "opensfx.cat"), "wb").write(out)

    md5 = hashlib.md5(out).hexdigest()
    obs = []
    for line in open(os.path.join(source, "opensfx.obs"), encoding="utf-8"):
        if line.startswith("opensfx.cat") and "=" in line and len(line.split("=")[1].strip()) == 32:
            line = "opensfx.cat = %s\n" % md5
        obs.append(line)
    open(os.path.join(target, "opensfx.obs"), "w", encoding="utf-8").write("".join(obs))
    print("%d sounds, %d bytes (from %d), the largest %d" %
          (count, len(out), len(cat), max(len(w) for _, w, _ in entries)))


if __name__ == "__main__":
    main()
