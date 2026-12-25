#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Scout tool: summarise a valgrind massif file.

Prints the heap at the peak and at the last snapshot, and for the detailed
snapshot nearest to each, the allocation sites: every tree path is followed
down past allocator and container frames to the first frame of the game, and
the bytes are summed per such frame.

Usage: massif_sites.py massif.out [top_n]
       massif_sites.py --cats massif.out   (every detailed snapshot by category)
"""
import re
import sys
from collections import defaultdict

SKIP = re.compile(
    r"(\bmalloc\b|\bcalloc\b|\brealloc\b|operator new|MallocT|CallocT|ReallocT|ReallocArray|"
    r"std::|__gnu_cxx|_M_|allocate|SmallVector|SmallMap|ReusableBuffer|sq_vm_malloc|sq_vm_realloc|sq_malloc|sq_realloc|"
    r"stredup|strdup|ZeroedMemoryAllocator|MemCpyT|AllocT|fmt::|new_allocator|make_unique|make_shared|"
    r"emplace_back|push_back|\bresize\b|\breserve\b|\bAppend\b|vector<|basic_string|unique_ptr|construct|stl_|\bDoAlloc\b|SQVector|sqvector|sqmem|new_allocator)")


def parse(path):
    snaps = []
    cur = None
    for line in open(path, errors="replace"):
        line = line.rstrip("\n")
        if line.startswith("snapshot="):
            cur = {"n": int(line.split("=")[1]), "tree": []}
            snaps.append(cur)
        elif cur is None:
            continue
        elif line.startswith("mem_heap_B="):
            cur["heap"] = int(line.split("=")[1])
        elif line.startswith("mem_heap_extra_B="):
            cur["extra"] = int(line.split("=")[1])
        elif line.startswith("time="):
            cur["time"] = int(line.split("=")[1])
        elif line.startswith("heap_tree="):
            cur["kind"] = line.split("=")[1]
        else:
            m = re.match(r"^( *)n(\d+): (\d+) (.*)$", line)
            if m:
                cur["tree"].append((len(m.group(1)), int(m.group(2)), int(m.group(3)), m.group(4)))
    return snaps


def sites(tree):
    out = defaultdict(int)
    i = 0
    n = len(tree)

    def walk(idx, through):
        depth, nchild, size, text = tree[idx]
        j = idx + 1
        kids = []
        for _ in range(nchild):
            kids.append(j)
            d = tree[j][0]
            j += 1
            while j < n and tree[j][0] > d:
                j += 1
        if "in " in text and "below massif" in text:
            out["(sites below the threshold)"] += size
            return j
        is_skip = depth == 0 or SKIP.search(text) is not None
        if is_skip and kids and through:
            used = 0
            for k in kids:
                used += tree[k][2]
                walk(k, True)
            if size - used > 0:
                out[re.sub(r"^0x[0-9A-F]+: ", "", text)] += size - used
        else:
            out[re.sub(r"^0x[0-9A-F]+: ", "", text)] += size
        return j

    if tree:
        walk(0, True)
    return out


CATS = [
    ("sprite cache", r"GfxInitSpriteMem|UniquePtrSpriteAllocator|SpriteAllocator|AllocateSpriteCache|spritecache|spriteloader|ReadGRFSpriteOffsets|ReadSprite"),
    ("scout screen buffer (4 B a pixel)", r"VideoDriver_Null::Start|unix_main.cpp"),
    ("Squirrel VM (AI scripts)", r"sq[a-z]*\.(h|cpp)|squirrel|Squirrel|AIAbstractList|ScriptList|script_|ai_[a-z]*\.(cpp|hpp)|ScriptObject|ScriptText"),
    ("pathfinder work arrays", r"fixedsizearray|binaryheap|hashtable\.hpp|queue\.cpp|yapf|nodelist|Hash\b|aystar|npf"),
    ("sound samples", r"sound\.cpp|SetBankSource|LoadSound|soundloader|mixer"),
    ("map array", r"AllocateMap|Map::Allocate"),
    ("pools (vehicles, stations, towns, orders...)", r"pool_func|AllocateItem|Pool<|pool_type|ResizeFor"),
    ("NewGRF tables", r"newgrf|OverrideManager|grf"),
    ("language pack and strings", r"ReadLanguagePack|strings\.cpp|ReadFileToMem|language"),
    ("link graph", r"linkgraph|LinkGraph|flowmapper|mcf|demands"),
    ("below massif threshold", r"sites below"),
]


def categories(st):
    out = defaultdict(int)
    for text, size in st.items():
        for name, rx in CATS:
            if re.search(rx, text):
                out[name] += size
                break
        else:
            out["other"] += size
    return out


def cats_main(path):
    snaps = parse(path)
    detailed = [s for s in snaps if s["tree"]]
    names = [c[0] for c in CATS] + ["other"]
    print(f"{path}: detailed snapshots, bytes per category")
    for s in detailed:
        c = categories(sites(s["tree"]))
        print(f"snapshot {s['n']:>3} time {s['time']:>14,} heap {s['heap']:>11,}: " + "; ".join(f"{n} {c[n]:,}" for n in names if c[n]))


def main():
    if sys.argv[1] == "--cats":
        cats_main(sys.argv[2])
        return
    path = sys.argv[1]
    top = int(sys.argv[2]) if len(sys.argv) > 2 else 25
    snaps = parse(path)
    peak = max(snaps, key=lambda s: s["heap"])
    last = snaps[-1]
    print(f"{path}: {len(snaps)} snapshots")
    print(f"peak heap  {peak['heap']:>12,} B (+{peak['extra']:,} overhead) at snapshot {peak['n']}")
    print(f"last heap  {last['heap']:>12,} B (+{last['extra']:,} overhead) at snapshot {last['n']}")
    detailed = [s for s in snaps if s["tree"]]
    for name, ref in (("peak", peak), ("last", last)):
        s = min(detailed, key=lambda d: abs(d["n"] - ref["n"]))
        print(f"\n== sites at detailed snapshot {s['n']} (nearest to {name}), heap {s['heap']:,} B")
        for text, size in sorted(sites(s["tree"]).items(), key=lambda kv: -kv[1])[:top]:
            print(f"{size:>12,}  {text[:150]}")


if __name__ == "__main__":
    main()
