#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Writes the linker options that keep in the app what the plugin uses.

    plugin_externs.py --nm riscv32-esp-elf-nm --out externs.rsp lib.a [lib.a ...]

The app is linked with --gc-sections: a function that only the plugin calls
would be dropped. Every symbol that the plugin needs and does not define gets
an --undefined= option for the app's link. Weak references (w, v in nm)
count: left out, they would be 0 in the plugin without an error.
"""
import argparse
import subprocess

OWN = {"ottd_engine_main", "__plugin_area", "__plugin_area_end"}


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--nm", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("libs", nargs="+")
    a = p.parse_args()

    undefined, defined = set(), set()
    for lib in a.libs:
        out = subprocess.run([a.nm, "-g", "-P", lib], check=True, capture_output=True, text=True).stdout
        for line in out.splitlines():
            f = line.split()
            if len(f) < 2 or line.endswith(":"):
                continue
            (undefined if f[1] in ("U", "w", "v") else defined).add(f[0])
    text = "".join(f"--undefined={n}\n" for n in sorted(undefined - defined - OWN))
    try:
        if open(a.out).read() == text:
            return
    except OSError:
        pass
    open(a.out, "w").write(text)


if __name__ == "__main__":
    main()
