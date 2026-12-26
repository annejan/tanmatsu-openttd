#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Make the app repository's entry from a release's files.

    tools/make-store.py <openttd-card.zip> <openttd-tanmatsu.bin> <store folder>
    tools/make-store.py --list <openttd-card.zip>      write the asset list into metadata/metadata.json

The entry is <store folder>/com.annejan.openttd: metadata.json, the icons and
LICENSE from metadata/, the app as openttd.bin, and every file of the zip but
its README and LICENSE as an asset under the same path. The launcher puts the
assets in /sd/apps/com.annejan.openttd, where the app looks first.
"""
import json
import os
import shutil
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SLUG = "com.annejan.openttd"
NOT_ASSETS = {"README.md", "LICENSE.txt"}


def assets_of(z):
    names = sorted(n[len("openttd/"):] for n in z.namelist() if n.startswith("openttd/") and not n.endswith("/"))
    return [n for n in names if n not in NOT_ASSETS]


def metadata_with(names):
    meta = json.load(open(os.path.join(ROOT, "metadata", "metadata.json")))
    meta["application"][0]["assets"] = [{"source_file": n, "target_file": n} for n in names]
    return json.dumps(meta, indent=2) + "\n"


if sys.argv[1] == "--list":
    text = metadata_with(assets_of(zipfile.ZipFile(sys.argv[2])))
    open(os.path.join(ROOT, "metadata", "metadata.json"), "w").write(text)
    sys.exit(0)

z = zipfile.ZipFile(sys.argv[1])
names = assets_of(z)
out = os.path.join(sys.argv[3], SLUG)
shutil.rmtree(out, ignore_errors=True)
os.makedirs(out)
total = 0
for n in names:
    if n.startswith("/") or ".." in n.split("/"):
        sys.exit("a path that leaves the folder: " + n)
    target = os.path.join(out, n)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    data = z.read("openttd/" + n)
    open(target, "wb").write(data)
    total += len(data)
text = metadata_with(names)
if text != open(os.path.join(ROOT, "metadata", "metadata.json")).read():
    sys.exit("metadata/metadata.json has another asset list: run tools/make-store.py --list <zip> and commit")
open(os.path.join(out, "metadata.json"), "w").write(text)
for f in ("icon16.png", "icon32.png", "icon64.png", "LICENSE"):
    shutil.copy(os.path.join(ROOT, "metadata", f), out)
shutil.copy(sys.argv[2], os.path.join(out, "openttd.bin"))
longest = max(names, key=len)
print("%s: %d assets, %d bytes, longest path %d (%s)" % (out, len(names), total, len(longest), longest))
