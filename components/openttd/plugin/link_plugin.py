#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Links the engine plugin against the app (plugin.ld).

    link_plugin.py --app application.elf --lib libottd_engine.a
        --head plugin_head.o --lds plugin.ld --out openttd.plg
        --cc riscv32-esp-elf-gcc --nm ... --objcopy ... [flags]

The plugin is linked to run at the app's plugin area, with the app's symbols
(--just-symbols) and every --wrap that the app was linked with. The result is
a raw image whose head carries the SHA-256 of the app's ELF file: the app
refuses a plugin of another build.
"""
import argparse
import hashlib
import subprocess
import sys

MARK = b"ottd-plugin-sha-mark-0123456789abcdef0123456789abcdef0123456789a"
AREA = "ottd_plugin_area"


def symbols_of(nm, elf, only_defined):
    out = subprocess.run([nm, "-S"] + (["--defined-only"] if only_defined else []) + [elf],
                         check=True, capture_output=True, text=True).stdout
    table = {}
    for line in out.splitlines():
        f = line.split()
        if len(f) == 4:
            table[f[3]] = (int(f[0], 16), int(f[1], 16))
        elif len(f) == 3:
            table[f[2]] = (int(f[0], 16), 0)
    return table


def main():
    p = argparse.ArgumentParser()
    for opt in ("app", "lib", "head", "lds", "out", "cc", "nm", "objcopy"):
        p.add_argument("--" + opt, required=True)
    p.add_argument("flags", nargs="*")
    a = p.parse_args()

    app = symbols_of(a.nm, a.app, True)
    if AREA not in app:
        sys.exit(f"link_plugin: the app has no {AREA}")
    area, size = app[AREA]
    wraps = sorted(s[len("__wrap_"):] for s in app if s.startswith("__wrap_"))
    # The plugin's own: its fopen() gives a file a larger buffer (tanmatsu_os.cpp).
    wraps += ["fopen", "fclose", "rename"]

    elf = a.out + ".elf"
    cmd = [a.cc, *a.flags, "-nostdlib", "-nostartfiles", "-Wl,--gc-sections", "-Wl,--no-warn-rwx-segments",
           f"-Wl,--defsym=__plugin_area={area:#x}", f"-Wl,--defsym=__plugin_area_end={area + size:#x}",
           f"-Wl,-T,{a.lds}", f"-Wl,--just-symbols={a.app}", *[f"-Wl,--wrap={w}" for w in wraps],
           a.head, "-Wl,--whole-archive", a.lib, "-Wl,--no-whole-archive", "-Wl,-Map," + a.out + ".map", "-o", elf]
    r = subprocess.run(cmd)
    if r.returncode:
        sys.exit(r.returncode)
    subprocess.run([a.objcopy, "-O", "binary", elf, a.out], check=True)

    image = bytearray(open(a.out, "rb").read())
    at = image.find(MARK)
    if at < 0 or image.find(MARK, at + 1) >= 0:
        sys.exit("link_plugin: the head's SHA mark is not there once")
    image[at:at + 64] = hashlib.sha256(open(a.app, "rb").read()).hexdigest().encode()

    own = symbols_of(a.nm, elf, False)
    # objcopy stops at the last byte of data; the loader reads up to
    # __plugin_file_end, which is aligned past it.
    file_end = own["__plugin_file_end"][0] - area
    if len(image) > file_end:
        sys.exit(f"link_plugin: {len(image)} bytes, more than __plugin_file_end ({file_end})")
    image += bytes(file_end - len(image))
    open(a.out, "wb").write(image)
    print(f"plugin: {len(image)} bytes in the file, {own['__plugin_end'][0] - area} in memory, area {size}")


if __name__ == "__main__":
    main()
