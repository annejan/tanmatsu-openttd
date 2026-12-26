#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Prints the engine's source files for this port, one a line.

    engine_sources.py <OpenTTD> [AI]

Reads OpenTTD's own source.list with the conditions of this port: no SDL, no
Allegro, no threads, no PNG, not dedicated; the AI only when asked for. The
files of another machine are left out: port/plugin has their replacements.
"""
import os
import sys

LEFT_OUT = (
    "os/unix/",          # port/plugin/tanmatsu_os.cpp
    "music/extmidi.cpp",  # starts another program
    "rev.cpp",           # made by gen_engine.sh
)


def main():
    root = sys.argv[1]
    true = set(sys.argv[2:])
    stack = []
    for line in open(os.path.join(root, "source.list")):
        line = line.strip()
        if line.startswith("#if "):
            stack.append(line[4:].strip() in true)
        elif line == "#else":
            stack[-1] = not stack[-1]
        elif line == "#end":
            stack.pop()
        elif line and not line.startswith("#") and all(stack):
            if line.endswith(".cpp") and not line.startswith(LEFT_OUT):
                print(os.path.join(root, "src", line))


if __name__ == "__main__":
    main()
