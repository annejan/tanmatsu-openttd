# OpenTTD for the Tanmatsu

OpenTTD 1.0.5 (2010), the free transport game after Transport Tycoon Deluxe, on the Tanmatsu badge
(ESP32-P4): build railways, roads, harbours and airports, and carry passengers and cargo at a profit. It
uses the free sets OpenGFX, OpenSFX and OpenMSX: no file of the original game is needed.

`NOTES.md` has the state and the numbers, `SCOUT.md` says why this old release was chosen.

## What you get

- The whole game of 1.0.5 on the 800x480 screen, with sound effects and music.
- The built-in keyboard alone is enough; a USB mouse makes it much easier.
- Saved games and settings on the SD card.
- Up to two computer players, when you put their scripts on the card.
- Not in: network play, the in-game content download, PNG heightmaps and screenshots, TrueType fonts,
  other languages than English.

## Install

Install OpenTTD from the app repository on the badge and start it: there is nothing to copy. The first
start takes about 10 seconds.

The app repository installs the app, and beside it, in `/apps/com.annejan.openttd` on the SD card, the
game's engine (`openttd.plg`), OpenTTD's own data files and the free sets OpenGFX, OpenSFX and OpenMSX:
58 files, 11 MB. An update replaces that folder.

Everything that you or the game write is in another folder, `/openttd` on the card, which no update
touches: `openttd.cfg` (the settings), `save/` (the saved games), `volume.txt`, and in a debug build
`ottd-log.txt`. The app makes that folder and a first `openttd.cfg` at the first start, and never replaces
an `openttd.cfg` that is there.

### Without the app repository

The release on GitHub has `openttd-tanmatsu.bin` and `openttd-card.zip`. Unpack the zip on the SD card: it
makes the folder `/openttd` with the same files (`data`, `gm`, `lang`, `ai`, `openttd.plg`) and no
`openttd.cfg`, so it is safe over an older copy. Install the app with badgelink (`make install`, or
`badgelink appfs upload`). The engine belongs to one build of the app: take both from the same release.

The game looks for its data in `/apps/com.annejan.openttd` first and then in `/openttd`. Your own files (a
computer player in `/openttd/ai`, a NewGRF in `/openttd/data`) are found in both cases. When the data is in
neither folder, the app says so and returns to the launcher on a key.

## Keys

With a USB mouse: the left button selects, the right button held scrolls the map, the wheel zooms.

Without a mouse: hold **Fn** and press the arrows to move the pointer. The space bar has three keys: the
left one is the left mouse button, the right one is the right mouse button, the middle one is Space.

| Key | Does |
|---|---|
| Arrows | scroll the map |
| Fn + arrows | move the pointer |
| Space bar, left and right key | left and right mouse button |
| F1 | pause |
| F2 to F6 | game options, save and load, map, towns, subsidies |
| Fn + F1 to F6 | F7 to F12: stations, finances, company, graphs, league table, industries |
| Fn + Backspace | Delete |
| Tab, held | fast forward |
| Volume keys | louder and quieter, in steps of 5; kept for the next start |
| ` (backquote) | the game's console |
| Power button | the game's Exit question; a second press leaves at once |

The other keys are OpenTTD's own: letters in text fields, Enter, Esc, Ctrl and Shift with the mouse buttons.

## Good to know

- **Speed.** A game on a 256x256 map with a thousand vehicles runs at full speed. While the map scrolls the
  game keeps its speed and shows fewer pictures a second. Fast forward is 1.5 to 3 times the normal speed.
- **Screen size.** 800x480 by default. "Game options", "Screen resolution" also offers 400x240, shown
  doubled: everything is twice as large, but the toolbar loses buttons and some windows do not fit.
- **Map size.** 256x256 is the default and was tried with a thousand vehicles. Larger maps were not tried
  on the badge; a 64x64 or 128x128 map starts faster.
- **Autosave** is off: a save takes 2 to 3 seconds, in which the game stands still. Save by hand (F3).
- **Text.** The rows of some windows (the finances) stand close together. That is this old version of the
  game with OpenGFX; it is the same on a PC.
- **Music.** The songs of OpenMSX are played by an emulated FM chip (OPL3), as a sound card of 1994 would:
  not the sound of a modern General MIDI synthesizer. The music window of the game chooses songs and volume.
- **Computer players.** None by default. Put AI scripts (`.tar` files) in `/openttd/ai` and their
  libraries in `/openttd/ai/library`, then set "Number of competitors" in the difficulty window; more than
  2 becomes 2. AIs made for OpenTTD 0.7 or 1.0 work: get them from https://bananas.openttd.org (choose a
  version of 2010 or older), since the game's own download window needs a network and is not in this
  build. PathZilla 6 and AdmiralAI 25 were tried. A game with computer players takes longer to load.
- **Leaving.** Save first: the power button asks, and a second press leaves without saving.

## The SD card folder

| Path | What | From |
|---|---|---|
| `openttd.plg` | the engine, of the same build as the app (only for an app installed by hand) | `build/tanmatsu-release/` |
| `data/openttdd.grf`, `openttdw.grf`, `opntitle.dat`, `no_sound.obs` | OpenTTD's own files | the submodule's `bin/data` |
| `data/opengfx/` | the graphics set OpenGFX **0.4.7** (GPL-2.0) | https://cdn.openttd.org/opengfx-releases/0.4.7/ |
| `data/opensfx/` | the sounds: OpenSFX 1.0.3 made smaller by `tools/make-sfx.py` | https://cdn.openttd.org/opensfx-releases/1.0.3/ |
| `gm/openmsx/` | the music set OpenMSX 0.4.2 (GPL-2.0) | https://cdn.openttd.org/openmsx-releases/0.4.2/ |
| `gm/no_music.obm` | the music set without music | the submodule's `bin/gm` |
| `lang/english.lng` | the texts | made by the build |
| `ai/compat_0.7.nut`, `ai/compat_1.0.nut` | what every computer player needs | the submodule's `bin/ai` |
| `SOURCES.txt` | what each part is, its licence and where its source is | `tools/make-release-card.sh` |

`tools/make-release-card.sh <build folder> openttd-card.zip <downloads>` downloads the sets and their
sources and makes the zip of a release; `tools/make-store.py` makes the app repository's entry from that
zip, with every file as an asset; `tools/make-card.sh` and `tools/make-sfx.py` are its two steps. Without `data/opensfx` the game is silent;
without `gm/openmsx` it has no music. OpenGFX 8.0 does not work with this version of the game: it stops at
the start.

## How it works

The app is small (8 AppFS pages). It loads the engine, `openttd.plg` (2.3 MB), from the SD card into PSRAM
and runs it there. The engine is the unchanged OpenTTD source of the tag `1.0.5` with five files of this
port: a video driver, a sound driver, a music driver, the operating system's side, and a test script. The
app has the screen, the keys, the mouse, the sound output and the music synthesizer: a MIDI player of this
port (`port/app/ottd_midi.c`) on the DOSBox OPL3 emulator with the instrument bank of Freedoom.

## Build

```
git submodule update --init
make build NINJA_FLAGS=-j1     # build/tanmatsu/application.bin and openttd.plg
make build RELEASE=1           # build/tanmatsu-release: no log, console or test script
make build AI=0                # build/tanmatsu-noai: without the computer players
make install                   # the app, over badgelink; never over a serial port
```

Needs ESP-IDF v6.0.2 (its path in `.IDF_PATH`) and a C++ compiler for this machine (OpenTTD's `strgen`).
The plugin belongs to one build of the app: after every build, copy `openttd.plg` to the card again.

`pc/build.sh` builds the engine's side for a PC, with `pc/pc_host.c` in place of the app: no window, the
test script drives it and saves pictures. `pc/build-midi2wav.sh` builds `host/pc/midi2wav`, which writes a
song as the badge plays it to a WAV file.

## A test with nobody at the badge

`/sd/openttd/script.txt` is read at the start and removed; `port/plugin/tanmatsu_script.cpp` lists its
commands (`console newgame 1`, `shot name`, `stats label`, `size 400 240`, `quit`). A debug build leaves
for the launcher after 300 s, or the number of seconds in `/sd/openttd/autotest.txt`, unless a key or a
mouse button says that a person plays. The log is `/sd/openttd/ottd-log.txt`. A release build reads no
script and has no time limit.

`tests/make-input-script.py` writes the script that feeds the keyboard's, the mouse's and the volume keys'
own events through the app's input code; `tests/make-music-test.py` writes a song for a microphone.

## Thanks

The letters of the start and error screens are [Unscii](http://viznut.fi/unscii/) by Viznut, a bitmap font
in the public domain.

## Licence

OpenTTD is under the GNU General Public License, version 2 only, and so are this port's own files unless
their first lines say otherwise. `LICENSE` lists every part with its licence, `LICENSES/` has the texts,
and `metadata/LICENSE` is both together, for the package.

The app links OpenTTD, which is GPL-2.0-only, with ESP-IDF, most of which is under the Apache License 2.0;
the Free Software Foundation and the Apache Software Foundation both describe these two licences as not
compatible with each other.

This port is not made or endorsed by the OpenTTD team.
