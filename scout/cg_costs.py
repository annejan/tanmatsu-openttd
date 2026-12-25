#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Scout tool: instructions a game tick, a usual frame and a full redraw, from a
callgrind file of a run made with scout/run.sh (the hooks ScoutGameLoop,
ScoutUsualFrame and ScoutFullRedraw are in the null video driver patch).

Usage: cg_costs.py <ticks> <redraws> callgrind.out [...]
"""
import re
import subprocess
import sys

WANT = [
    ("total", r"PROGRAM TOTALS"),
    ("tick", r"null_v\.cpp:ScoutGameLoop\(\)"),
    ("ai", r"ai_core\.cpp:AI::GameLoop\(\)"),
    ("vehicles", r"vehicle\.cpp:CallVehicleTicks\(\)"),
    ("tileloop", r"landscape\.cpp:RunTileLoop\(\)"),
    ("frame", r"null_v\.cpp:ScoutUsualFrame\(\)"),
    ("redraw", r"null_v\.cpp:ScoutFullRedraw\(\)"),
    ("load", r"saveload\.cpp:SaveOrLoad\("),
    ("sprites", r"gfxinit\.cpp:GfxLoadSprites\(\)"),
]


def main():
    ticks, redraws = int(sys.argv[1]), int(sys.argv[2])
    for path in sys.argv[3:]:
        out = subprocess.run(["callgrind_annotate", "--inclusive=yes", "--threshold=100", path],
                             capture_output=True, text=True).stdout
        got = {}
        for line in out.splitlines():
            m = re.match(r"^\s*([0-9,]+) \([ 0-9.]+%\)\s+(.*)$", line)
            if not m:
                continue
            for name, rx in WANT:
                if name not in got and re.search(rx, m.group(2)):
                    got[name] = int(m.group(1).replace(",", ""))
        g = lambda k: got.get(k, 0)
        startup = g("total") - g("tick") - g("frame") - g("redraw")
        print(f"{path}")
        print(f"  a tick        {g('tick') / ticks / 1e6:8.3f} M  (AI scripts {g('ai') / ticks / 1e6:.3f} M, vehicles {g('vehicles') / ticks / 1e6:.3f} M, tile loop {g('tileloop') / ticks / 1e6:.3f} M)")
        print(f"  a usual frame {g('frame') / max(ticks, 1) / 1e6:8.3f} M")
        if redraws:
            print(f"  a full redraw {g('redraw') / redraws / 1e6:8.3f} M")
        print(f"  start-up to the first tick {startup / 1e6:8.1f} M (of it sprite index and NewGRF {g('sprites') / 1e6:.1f} M)")


if __name__ == "__main__":
    main()
