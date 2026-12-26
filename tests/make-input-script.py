#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
"""Write the input test script: the badge's own events through the app's input
map (the script's "bsp" lines), with pictures after each step.

    tests/make-input-script.py > <game folder>/script.txt

Runs in the PC test build (pc/build.sh) and in a debug build on the badge.
What each picture must show is in tests/README.md.
"""
SET1 = {c: i for i, c in {
    0x02: "1", 0x03: "2", 0x04: "3", 0x05: "4", 0x06: "5", 0x07: "6", 0x08: "7", 0x09: "8", 0x0A: "9", 0x0B: "0",
    0x0C: "-", 0x0D: "=", 0x10: "q", 0x11: "w", 0x12: "e", 0x13: "r", 0x14: "t", 0x15: "y", 0x16: "u", 0x17: "i",
    0x18: "o", 0x19: "p", 0x1A: "[", 0x1B: "]", 0x1E: "a", 0x1F: "s", 0x20: "d", 0x21: "f", 0x22: "g", 0x23: "h",
    0x24: "j", 0x25: "k", 0x26: "l", 0x27: ";", 0x28: "'", 0x2B: "\\", 0x2C: "z", 0x2D: "x", 0x2E: "c", 0x2F: "v",
    0x30: "b", 0x31: "n", 0x32: "m", 0x33: ",", 0x34: ".", 0x35: "/"}.items()}
SHIFTED = dict(zip('!@#$%^&*()_+{}:"|<>?', "1234567890-=[];'\\,./"))
out = []


def key(code, hold=40):
    """Press and release; an escaped key (0xE0xx) keeps its prefix."""
    out.append("bsp scan %x" % code)
    out.append("wait %d" % hold)
    out.append("bsp scan %x" % (code | 0x80))
    out.append("wait 40")


def text(s):
    for ch in s:
        if ch == " ":
            out.extend(["bsp nav space_m 1", "wait 40", "bsp nav space_m 0", "wait 40"])
            continue
        shift = ch.isupper() or ch in SHIFTED
        base = SHIFTED.get(ch, ch.lower())
        if shift:
            out.append("bsp scan 2a")
        key(SET1[base])
        if shift:
            out.append("bsp scan aa")


def shot(name):
    out.extend(["wait 300", "shot " + name])


out += ["wait 3000", "console newgame 5", "ticks 10", "wait 500"]
shot("in0-start")                      # the pointer in the middle

# The pointer by keys: Fn with the right arrow for 0.8 s, then Fn with down.
out += ["bsp scan 55", "bsp scan e04d", "wait 800", "bsp scan e0cd", "bsp scan e050", "wait 400", "bsp scan e0d0",
        "bsp scan d5"]
shot("in1-pointer-by-keys")

# The USB mouse to the finances button of the toolbar, a click with the left space key.
out += ["move 400 240", "bsp mouse -117 -229 0 0", "wait 100", "bsp nav space_l 1", "wait 80", "bsp nav space_l 0"]
shot("in2-space-l-click")

# A click with the mouse's own button on the same button closes the window again.
out += ["bsp mouse 0 0 0 1", "wait 80", "bsp mouse 0 0 0 0"]
shot("in3-mouse-click")

# Text: the console (backquote), letters, capitals, digits, signs, the space
# bar's middle key, Backspace, and Fn with Backspace as Delete.
key(0x29)
text('echo "Hi 5! (a_b) +=<>?"')
shot("in4-text")
text("xy")
key(0x0E)                              # Backspace takes the y
key(0xE04B)                            # left arrow: before the x
out.append("bsp scan 55")
key(0x0E)                              # Fn+Backspace: Delete takes the x
out.append("bsp scan d5")
shot("in5-backspace-delete")
key(0x1C)                              # Enter: the console prints the text
shot("in6-enter")
key(0x29)                              # the console closes

# The map by the arrows, 0.5 s down.
out += ["bsp scan e050", "wait 500", "bsp scan e0d0"]
shot("in7-arrow-scroll")

# Right-drag with the mouse: the map moves, the pointer stays.
out += ["bsp mouse 0 200 0 0", "wait 100", "bsp mouse 0 0 0 2", "wait 60"]
out += ["bsp mouse -20 -10 0 2", "wait 30"] * 6
out += ["bsp mouse 0 0 0 0"]
shot("in8-right-drag")

# The right space key held, and the pointer by keys: the same drag without a mouse.
out += ["bsp nav space_r 1", "wait 60", "bsp scan 55", "bsp scan e04b", "wait 500", "bsp scan e0cb", "bsp scan d5",
        "bsp nav space_r 0"]
shot("in9-space-r-drag")

# The wheel over the map: one step out, one step in.
out += ["move 600 300", "bsp mouse 0 0 -1 0"]
shot("in10-wheel-out")
out += ["bsp mouse 0 0 1 0"]
shot("in11-wheel-in")

# The volume keys: two up, one down. The log has the values.
for name in ("vol_up", "vol_up", "vol_down"):
    out += ["bsp nav %s 1" % name, "wait 60", "bsp nav %s 0" % name, "wait 60"]

# F1 pauses, F1 again goes on; Fn with F1 is F7 (the rail tools).
key(0x3B)
shot("in12-f1-pause")
key(0x3B)
out.append("bsp scan 55")
key(0x3B)
out.append("bsp scan d5")
shot("in13-fn-f1-is-f7")

# Tab held: fast forward. The date in the status bar is later.
out += ["stats before-tab", "bsp scan f", "wait 300", "bsp scan 8f", "stats after-tab"]
shot("in14-after-tab")

# The power button asks whether to leave.
out += ["bsp power"]
shot("in15-power")
out += ["quit"]
print("\n".join(out))
