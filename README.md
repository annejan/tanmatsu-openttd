# OpenTTD for the Tanmatsu

OpenTTD 1.0.5 (2010) on the Tanmatsu badge (ESP32-P4). Not published: a port in progress, see `NOTES.md`.
`SCOUT.md` says why this release was chosen and what it costs.

The app is small (10 AppFS pages). It loads the engine, `openttd.plg`, from the SD card into PSRAM and runs
it there. The engine is the unchanged OpenTTD source of the tag `1.0.5` with four files of this port: a
video driver, a sound driver, the operating system's side, and a test script.

State on 2026-12-26: on the badge it starts, shows the title, makes a new game, loads a 256x256 game of ten
years with 20 MB of PSRAM free, saves, and changes between the two sizes. That was proven by scripts and
frame dumps with nobody at the badge: the keys, the mouse and the sound are not yet tried by a person.

## What is in and what is not

- In: the game with the 8-bit blitter at 800x480 or at 400x240 doubled, save and load, the built-in
  keyboard, a USB mouse and keyboard.
- In but not proven: sound effects, when the folder `data/opensfx` is on the card.
- A build option, off by default: the computer players (`make build AI=1`; their scripts and
  `ai/compat_*.nut` go in `ai/` on the card).
- Not in: network play, music, PNG heightmaps and screenshots, TrueType fonts.

## The SD card

One folder, `/openttd`:

| Path | What | From |
|---|---|---|
| `openttd.plg` | the engine, of the same build as the app | `build/tanmatsu/` |
| `data/openttdd.grf`, `openttdw.grf`, `opntitle.dat`, `no_sound.obs` | OpenTTD's own files | the submodule's `bin/data` |
| `data/opengfx/` | the graphics set OpenGFX **0.4.7** (GPL-2.0) | https://cdn.openttd.org/opengfx-releases/0.4.7/ |
| `data/opensfx/` (optional) | the sounds: OpenSFX 1.0.3 made smaller by `tools/make-sfx.py` | https://cdn.openttd.org/opensfx-releases/1.0.3/ |
| `gm/no_music.obm` | the music set without music | the submodule's `bin/gm` |
| `lang/english.lng` | the texts | made by the build |
| `openttd.cfg` | the settings | `tools/openttd.cfg` the first time |
| `save/` | the saved games | the game |

`tools/make-card.sh <unpacked OpenGFX> <build>/esp-idf/openttd/gen <out>/openttd` puts the folder together.
OpenGFX 8.0 does not work with this version of the game: it stops at the start. No file of the original
Transport Tycoon is needed.

## Keys

A USB mouse is the pointer. Without one: Fn with the arrows moves the pointer, and the keys below the space
bar are the left (first) and right (third) mouse button. The arrows alone scroll the map. Fn with F1 to F6
is F7 to F12. Hold Tab for fast forward. The power button is the game's Exit; a second press leaves at
once. The other keys are OpenTTD's own.

## Build

```
git submodule update --init
make build NINJA_FLAGS=-j1     # build/tanmatsu/application.bin and openttd.plg
make install                   # the app, over badgelink; never over a serial port
```

Needs ESP-IDF v6.0.2 (its path in `.IDF_PATH`) and a C++ compiler for this machine (OpenTTD's `strgen`).
The plugin belongs to one build of the app: after every build, copy `openttd.plg` to the card again.

`pc/build.sh` builds the engine's side for a PC, with `pc/pc_host.c` in place of the app: no window, the
test script drives it and saves pictures.

## A test with nobody at the badge

`/sd/openttd/script.txt` is read at the start and removed; `port/plugin/tanmatsu_script.cpp` lists its
commands (`console newgame 1`, `shot name`, `stats label`, `size 400 240`, `quit`). A debug build leaves
for the launcher after 300 s, or the number of seconds in `/sd/openttd/autotest.txt`, unless a key or a
mouse button says that a person plays. The log is `/sd/openttd/ottd-log.txt`.

## Licence

OpenTTD is GPL-2.0-only, and so are this port's own files unless their first lines say otherwise. The
question of GPL-2.0-only code linked with ESP-IDF (Apache-2.0) is open: `NOTES.md`, "The licence record".
This port is not made or endorsed by the OpenTTD team.
