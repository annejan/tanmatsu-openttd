# Notes: OpenTTD on the Tanmatsu

A PC-only scout of 2026-12-25 (result: `SCOUT.md`), and from 2026-12-26 the port of OpenTTD 1.0.5: an app
of 10 AppFS pages that loads the engine, `openttd.plg`, from the SD card into PSRAM. Nothing is published:
local commits only, no remote.

## The human's answers

- The owner approved this scout and was away while it ran (the coordinator's brief, 2026-12-25).
- Open, to ask before a port starts: yes or no on OpenTTD 1.0.5; "no AI, no music, no network in the first
  build"; the licence question (GPL-2.0-only against Apache-2.0 ESP-IDF and the GPL-3 sibling files) before
  any release; whether a USB mouse is acceptable as the pointer.

- 2026-12-26, about 03:10, by way of the coordinator: "let's go on OpenTTD and Mega Drive etc". The owner
  then went to sleep. The port was made with nobody at the badge; every decision below that the owner did
  not make is listed under "Open points for the owner".

## Open points for the owner

**The owner at the store test, 2026-12-26 about 16:00.** During run 9 (the test build with the data in
`/sd/apps/com.annejan.openttd`) the owner was at the badge and said "looked and sounded goog" (good). The
coordinator reads it as about that test: a person's check of picture and sound for that build, the title
and a short new game by script, not a game played by hand.

**The owner's test play, 2026-12-26.** The owner played the installed release build (`host/up-rel`, built
from `0288cae`, data in `/sd/openttd`) by hand and said: "OpenTTD plays, looks and sounds good". That is
play, picture and sound by hand. They did not say whether they saved and loaded, used a USB mouse or the
pointer by keys: those stand as tested by script (runs 3, 5 and 7), not by a person. The build of the
release differs from the one played ("The release, prepared and not done").

State on 2026-12-26, afternoon (task 3: "ready to publish after a test play"). Commit `0288cae` and later.

1. **Closed: the licence of the whole.** The owner's answer, 2026-12-26: OpenTTD may be released with one
   plain sentence in the README about GPL-2.0-only beside ESP-IDF's Apache-2.0 parts, after their test
   play. The sentence is in the README's "Licence" part; "The licence record" below keeps the facts.
2. **Closed: the files that follow tanmatsu-rct keep GPL-2.0-only.** The owner's word, 2026-12-26: "engine
   license by default . . but MIT prefered", and "my own GPL files can always becode MIT (should be MIT
   when fitting)". So the owner's own files carry the engine's licence, as they stood; the files that were
   MIT in tanmatsu-rct are MIT here too (`usb_mouse.c`, `usb_mouse.h`, `tools/mklicense.sh`,
   `tools/reuse-check.sh`, `.github/workflows/build.yml`); `ottd_font.h` is CC0-1.0 and `ottd_screen.c`
   GPL-2.0-or-later, as there. The check that this rests on: tanmatsu-rct has one author in its 36 commits,
   and its counterpart files name only the owner in their headers. Every tracked file here was compared,
   line by line (lines of 30 characters and more, comments and includes left out), with the OpenRCT2
   submodule of tanmatsu-rct, with tanmatsu-rct's own port files and with OpenTTD 1.0.5: no file shares a
   line with OpenRCT2. The lines shared with tanmatsu-rct's port files are the owner's own (`main.c` 29 of
   37, `ottd_app.c` 57 of 138, `ottd_plugin.c` 15 of 49, `ottd_video.c` 25 of 101, the plugin tools 28 of
   73, `ottd_input.c` 9 of 35). The engine's side shares 34 lines with OpenTTD, whose licence it has.
   Nothing had to be rewritten. Not covered by a line comparison: `ottd_midi.c` was written with the
   voice rules of Chocolate Doom's `i_oplmusic.c` (GPL-2.0-or-later) in mind, with no line copied; under
   GPL-2.0-only that is in order either way.
3. **Run 8 did part of the badge work.** Music and the kept volume run; the first-time cost of scrolling
   is measured. Not measured: the game's speed while scrolling with the skipped pictures (the save's seven
   AIs made every tick late). Not seen: the release build's screen, the screen for missing data. No
   OpenTTD app is installed; `/sd/openttd/openttd.plg` is the release build's (`host/up-rel`), and the
   card has `gm/openmsx`. Install `host/up-rel/application.bin` for the test play.
4. **A person must check** (the list for the test play):
   - the keys by hand: letters in a text field, Fn with the arrows as the pointer, the space bar's left and
     right key as mouse buttons, the volume keys;
   - a USB mouse: right-drag scrolls, the wheel zooms;
   - the sound of the effects and of the music, and their balance (the music window has both sliders);
   - whether the FM sound of the music is pleasant: `host/pc/midi2wav 22050 out.wav <song.mid>` writes on
     the PC what the badge plays;
   - scrolling at 800x480 in a busy game: the game keeps its speed, the picture moves in fewer steps;
   - the rows of text that stand close (the finances window);
   - a game with one or two computer players.
5. **The text rows of some windows touch.** OpenGFX 0.2.4, 0.3.2 and 0.4.7 give the same picture on the PC
   (`host/pc/runfont`): it is the font of the set in the 10 pixels a row of 1.0.5, not the set's version.
   The cure would be a TrueType font (FreeType, not in the build) or a change of the engine. Left as it is.
6. **The sounds on the card are a changed copy of OpenSFX 1.0.3** (11025 Hz, 8 bits, `tools/make-sfx.py`:
   1.7 MB in place of 13 MB). OpenSFX is CC BY-SA 3.0 with parts under GPL-2.0-or-later and CDDL 1.1: a
   release ships the changed copy under those licences with a line on the change.
7. **No AI script is in the package**: they are other people's works with their own licences. The README
   says where they come from. The game's own download window needs a network, which is not in the build.
8. Closed: the port kit commit `c2030ba` is on GitHub (a clean clone fetched it). `metadata.json` names
   `github.com/annejan/tanmatsu-openttd`, which is made at the release.
9. **Start-up is 8 to 9 s and a new game or a load 7 to 13 s**, with a text on the panel and no progress.

### What is left on the badge

1. The speed while scrolling: build `AI=0` debug, the busy save, `host/up/script9.txt`; read the three
   `scroll-*` lines (60 ticks in 1800 ms is full speed) and "ticks not drawn".
2. The release build's first screen, by a person or with the camera uncovered.
3. A start without `/sd/openttd/data` to see the message.

## The release, prepared and not done

Nothing is published: no repository on GitHub, no push, no tag, no pull request. The owner plays first and
says so.

**What the release is, against the installed test build (`host/up-rel`, built from `0288cae`).** The
binaries of a release are built by GitHub Actions from the tagged commit, so they are never the same bytes
as a local build: ESP-IDF puts `git describe` in the app, and the engine file carries the app's hash. In
source the release differs from the test build in the app and in one port file of the engine, and in
nothing of OpenTTD itself (`git diff 0288cae <tag> -- components main` shows it all):

- `ottd_app.c`: the engine is looked for in `/sd/apps/com.annejan.openttd/openttd.plg` first (where the
  app repository installs it), then in `/sd/openttd/openttd.plg` as before; the game's data is looked for
  in the same two places; the app makes `/sd/openttd` and the first `openttd.cfg`; the texts of the error
  screens;
- `ottd_first_run.c` (new, 50 lines): the first `openttd.cfg`, never over an existing one;
- `tanmatsu_os.cpp` (in the engine file): the engine gets the store folder as its second search path, and
  looks for the sounds and the music in both.

The game's data in the store entry and in `openttd-card.zip` is byte for byte the folder that ran on the
badge (OpenGFX, the small OpenSFX, OpenMSX, `english.lng`), plus licence texts, `CHANGED.txt` for OpenSFX
and `SOURCES.txt`. So the owner's play test holds for the game itself. It does not cover: the data read
from `/sd/apps/com.annejan.openttd`, the first start with no `/sd/openttd`, and the install by the
launcher. On the PC all three layouts ran (below); the badge slot is for the first two.

**The store layout (2026-12-26, the owner's decision: the free data goes into the entry).** The entry has
58 assets, 11,157,271 bytes, with `source_file` equal to `target_file`: `openttd.plg`, `SOURCES.txt`,
`ai/` (2), `data/` (4 and the sets' folders `opengfx` 8 and `opensfx` 5), `gm/` (1 and `openmsx` 34),
`lang/` (1). Two levels of folders; the longest path has 37 characters. What the launcher does with it
(`tanmatsu-launcher/main/app_management.c` at `98acfb4`): it makes the folders on the way, has 256 bytes
for a file's URL and 512 for its path, shows "Downloading asset '<name>'" in 64 bytes (a long name is cut
on the screen only), has **no check of free space**, and on any failed download removes the whole app
folder again. The last part of `target_file` is always the file, with or without a dot. Theme Hospital's
entry has 402 assets five levels deep with paths up to 72 characters, Supaplex 117: 58 files two levels
deep is well inside what works, so nothing is packed. Packing was looked at and not done: OpenTTD 1.0.5
reads `.tar` files for graphics and AI, but not for a music set (`base_media_base.h:175`), and one file
more or less is no gain against a second code path that no one tested on the badge.

**Tested on the PC (2026-12-26)**, with the PC build of the same port files and a run folder per case; each
case starts, makes a 64x64 game, saves it and takes a picture, with the sound and music drivers loaded:

| Case | Data in | Player's folder before | Result |
|---|---|---|---|
| store | the store entry itself, made read-only | empty | runs; the folder gets `openttd.cfg` (800x480, OpenGFX), `save/t1.sav`, `hs.dat`; no file of the entry changed (SHA-256 of all) |
| by hand | the player's folder (the zip unpacked) | data and an own `openttd.cfg` (400,240; map 128) | runs at 400x240; the own settings are kept |
| both | both | data, no `openttd.cfg` | runs; saves in the player's folder |
| none | nowhere | empty | "The game's files are missing", and nothing is written |

**Checked on 2026-12-26:**

- A clean clone of the commit builds: `host/clean/src`, with OpenTTD and zlib from GitHub and port-kit
  `c2030ba` from GitHub (so that commit is public), `make build RELEASE=1` as the CI file does.
- The history: one author, no file over 200 KB, no game data (no `.grf`, `.cat`, `.mid`, `.sav`, `.plg`,
  `.bin`), no session link, no e-mail address but the author's, no home path, no secret (the one hit for
  "token" is `GH_TOKEN: ${{ github.token }}` in the CI file).
- `tools/reuse-check.sh` passes. `check-metadata.sh` passes on the store folder's copy (in the port's own
  `metadata/` it reports the 58 assets as missing, which is expected: they are not in git).
- The description has under 256 characters and only the characters the validator allows.
- The branch is `master`; the CI file runs on `main` and `master`.

**The store folder** is `~/Projects/tanmatsu-openttd-store`: `com.annejan.openttd/` (metadata, icons,
LICENSE, `openttd.bin` and the 58 assets, made by `tools/make-store.py` from the local clean build, to be
made again from the CI files), `pull-request.md` and `release-notes.md` with FILL IN marks,
`openttd-card.zip` of the local build.

**The sets' sources.** OpenGFX and OpenMSX are GPL-2.0, and the entry gives them in the form the game
reads (`.grf` made from NML and pictures, `.mid`), so their source is offered with them: `SOURCES.txt` in
the entry and in the zip names the three source archives, CI attaches them to the GitHub release beside
the zip (20 MB together, SHA-256 pinned in `tools/make-release-card.sh`), and they stay at
cdn.openttd.org. OpenSFX asks for the authors' names and the licence with every copy (its `readme.txt`
and `license.txt` go along) and that a changed copy says so (`CHANGED.txt`). Whether an offer in a file
that points to another site is enough for the app repository's own copy is the owner's call; the facts
are these.

**The public history, checked on 2026-12-26** (every commit, files and messages, without the
OpenTTD submodule): no path in a home folder (`/home/`), no session link (`claude.ai/code`, `session_0`,
`Claude-Session`), no scratch or download path, no name of the folder with BIOS files; one author and
committer, the owner's public address. So one clean root commit is not needed for those. What the tree
does say, in `NOTES.md` and `SCOUT.md` and so in any history: paths of sibling folders as `~/Projects/...`
(this port, its store folder, the skills), the name `tanmatsu-rct` (a port without a public repository
yet; two source files and the licence record name it as where code came from), and in the badge protocol
the names of the other port sessions (descent, themehospital, rct, picodrive, rr). None is a secret; if
the owner does not want other ports named before their release, the two lines of `NOTES.md` under "The badge protocol" that list them are the
two to shorten, or the release is made as one root commit of a tree without `NOTES.md`'s badge protocol,
with this history kept on a local branch `private/history`.

**The test folder.** `make build GAME_FOLDER=/openttd-test` makes a test build (`build/tanmatsu-testfolder`)
that keeps settings and saved games in `/sd/openttd-test`: the first start with no folder can be tested
on a card where `/sd/openttd` has the owner's games, which the test never touches. A release is built
without it; CI checks that the release app does not hold the string `openttd-test`.

**The badge slot for the store layout: done, run 9** (row 9 of the badge protocol). Data from
`/sd/apps/com.annejan.openttd` and a first start with no player folder both work on the badge, with a
test build that writes in `/sd/openttd-test`. The slot found that changed settings were never kept on the
card (the engine's rename of `openttd.cfg.new` over `openttd.cfg` fails on FAT); the fix (`__wrap_rename`
in `tanmatsu_os.cpp`, removes the old file first) is built, runs on the PC and passed on the badge in run 10. Still not tested: the install by the launcher itself, and the release binary's first screen
by a person. The owner's `/sd/openttd` has an `openttd.cfg.new` from the old build; it is harmless and
the next save of the settings replaces it.

**0.1.0 is out; 0.1.1 is prepared.** The owner made the repository and pushed on 2026-12-26
(`github.com/annejan/tanmatsu-openttd`); `v0.1.0` is the build of `e69d9d7`, with the music an octave too
low. 0.1.1 is commit `52f78f5` and what follows it, local until the owner's or the coordinator's push.
Nothing went to the app repository yet.

The commands for 0.1.1, in `~/Projects/tanmatsu-openttd`, after the start check on the badge ("The start
check of 0.1.1" below) and with the date of 0.1.1 filled in in `CHANGELOG.md` and committed:

```
git push origin master
gh run watch -R annejan/tanmatsu-openttd          # reuse and build must pass before the tag
git tag -a v0.1.1 -m "OpenTTD for Tanmatsu 0.1.1" && git push origin refs/tags/v0.1.1
gh run watch -R annejan/tanmatsu-openttd
gh release edit v0.1.1 -R annejan/tanmatsu-openttd --notes-file ~/Projects/tanmatsu-openttd-store/release-notes.md
# The store entry from the CI files.
cd ~/Projects/tanmatsu-openttd-store
gh release download v0.1.1 -R annejan/tanmatsu-openttd -p openttd-tanmatsu.bin -p openttd-card.zip --clobber
python3 ~/Projects/tanmatsu-openttd/tools/make-store.py openttd-card.zip openttd-tanmatsu.bin .
bash ~/Projects/tanmatsu-skills/skills/tanmatsu/scripts/check-metadata.sh com.annejan.openttd/metadata.json
# The pull request (only on the owner's word): port-game skill, references/release.md, "Pull request to
# Nicolai-Electronics/app-repository", steps 2 to 8, with com.annejan.openttd/ and pull-request.md.
```

**The start check of 0.1.1** (done: run 11 of the badge protocol; the release build starts and plays, and a held note 69 is at 440.0 Hz). The files are in `host/up-0.1.1/`,
not in git:

| File | Build | Bytes | SHA-256 |
|---|---|---|---|
| `application.bin` | release, clean clone at `d1b8ea1` | 507,952 (8 pages) | `be1fb2cbf304ac8fc788a3cf81ba41b2047c86456cdb505bb84dd052c8f534da` |
| `openttd.plg` | the same build | 2,332,432 | `41e9c4aefac1ac312b7dff4ae49e262e03ce0a39fef6511211ee77c585a382a8` |
| `debug/application.bin`, `debug/openttd.plg` | debug build of the same commit | 677,920 (11 pages), 2,332,720 | for part B only |

Part A, the release build starts and plays (3 minutes). The claim's folders: `/sd/openttd`. One badgelink
call at a time.

1. `appfs_install` `host/up-0.1.1/application.bin` as `com.annejan.openttd`; `fs_upload`
   `host/up-0.1.1/openttd.plg` to `/sd/openttd/openttd.plg`; `fs_stat` it: 2,332,432 bytes. (The engine
   belongs to one build of the app: both or neither.)
2. Read `/sd/openttd/volume.txt` and keep its value; write `100` to it for the check.
3. `app_start`; the title music starts about 25 s after the start. `badge_listen` for 30 s from second 25.
   A release build has no log: sound in the recording, well above the room, is the proof that it started,
   loaded the engine and plays. A person can say more in one look: the title screen.
4. `badge_recover` with `host/up-0.1.1/application.elf`; write the old value back to `volume.txt`.

The recording of part A does not show the octave: two fits of a recording's long-term spectrum against
the PC renders of the title song (`ref/theme-0.1.1.wav`, `ref/theme-0.1.0.wav`) could not tell the two
apart on the PC, since most of a note's harmonics are the same an octave up. The owner's ear can: both
renders are there to play on the PC beside the badge.

Part B, the pitch by a held note (2 more minutes; needs 11 AppFS pages and writes three test files in
`/sd/openttd`, which it removes): install `debug/application.bin`, upload `debug/openttd.plg` as
`/sd/openttd/openttd.plg`, `note69.mid` and `debug/script.txt` (as `script.txt`) to `/sd/openttd`; start;
`badge_listen` 14 s from second 16 (the script plays one note 69 on a recorder for 10 s, then quits);
`python3 host/up-0.1.1/ref/pitch-of.py <recording>` says "RIGHT PITCH: 440 Hz" or "AN OCTAVE LOW" (on
the PC renders it says the first for the new player and the second for 0.1.0's: 440 Hz at 29,000 times
the noise floor against 220 Hz and 660 Hz). Then remove `note69.mid` and the log files of this run, and
put the release build and its `openttd.plg` back as in part A, step 1. The debug build rewrites
`openttd.cfg` with the same settings when it quits.

**The release check in CI was no check until 0.1.1.** The three lines `! grep -a -q ... ` in the build
step could never stop the job: `set -e` ignores a command after `!`. `tools/check-release.sh` does the
same three checks with `exit 1`; run locally it passes on the release build and fails on the debug build
(two finds) and on the test-folder build (three). 0.1.0's binaries were checked by hand at the time.

## The licence record

Facts only; the decision is the owner's.

- **OpenTTD 1.0.5 is GPL-2.0-only.** Every source file says "under the terms of the GNU General Public
  License as published by the Free Software Foundation, version 2", with no "or any later version". Later
  OpenTTD releases are the same.
- **zlib** (in the plugin) is under the zlib licence, which goes with any GPL.
- **The port kit** is MIT and BSD-2-Clause, badge-bsp is MIT: both go with GPL-2.0.
- **ESP-IDF is Apache-2.0** (FreeRTOS in it is MIT, picolibc/newlib BSD-like, mbedTLS Apache-2.0 or
  GPL-2.0-or-later by its own dual licence). The Apache Software Foundation's own page says: "the FSF has
  never considered the Apache License to be compatible with GPL version 2", because of the patent
  termination and indemnification terms; Apache-2.0 code can go into a GPLv3 work
  (https://www.apache.org/licenses/GPL-compatibility.html, read 2026-12-26). The FSF's licence list says
  the same; that page did not load tonight, so its wording is not quoted here.
- So, read strictly, a binary that links GPL-2.0-only code with ESP-IDF's Apache-2.0 code cannot meet both
  licences. GPL-2.0 section 3 has an exception for "anything that is normally distributed ... with the major
  components (compiler, kernel, and so on) of the operating system on which the executable runs, unless
  that component itself accompanies the executable". On a microcontroller the kernel and the C library are
  linked into the app, so they do accompany it; whether the exception still covers them is a legal
  question.
- **What this port's layout changes.** `openttd.plg` holds OpenTTD, zlib and the port's engine-side files
  only: no Apache-2.0 code. The app holds ESP-IDF, the BSP, the port kit and the port's app-side files: no
  line of OpenTTD. But the plugin is linked against the app's addresses and runs in the app's address
  space, which the FSF treats as one combined work. The split keeps the files apart; it does not settle
  the question.
- **What other ESP-IDF ports of GPL-2.0 programs do.** retro-go (ducalex/retro-go, firmware for ESP32
  devices, built with ESP-IDF) states "Everything in this project is licensed under the GPLv2 license" with
  two named exceptions, and says nothing about ESP-IDF's licence (its README, read 2026-12-26). From
  memory, not checked tonight: Espressif's own esp32-doom (PrBoom, GPL-2.0-or-later) and the many Doom,
  Quake and emulator ports publish GPL-2.0 code linked with ESP-IDF in the same way, without a statement;
  code that is "or later" can be taken as GPL-3.0, where Apache-2.0 fits, and OpenTTD cannot. The owner's
  own ports so far were GPL-3.0 or "or later" engines; PicoDrive (own licence) is the other exception.
- **The ways out that exist**, for the owner to weigh: (a) publish as the other ESP32 GPL-2.0 projects do
  and name the question in the README; (b) ask the OpenTTD team for a linking exception or their view
  (OpenTTD is built for Android and with Apple's SDKs, which raises the same kind of question); (c) keep the
  port unpublished.
- **Game data**: OpenGFX is GPL-2.0 (`license.txt` in the set), OpenMSX GPL-2.0, OpenSFX 0.2.3 Creative
  Commons Sampling Plus 1.0 (no advertising use, attribution). OpenTTD's own `openttdd.grf`,
  `openttdw.grf`, `opntitle.dat` and `english.lng` are part of OpenTTD (GPL-2.0-only). No original
  Transport Tycoon file is needed. Nothing of it is in git.

## Decisions

- **The engine is unchanged**: `components/openttd/OpenTTD` is the tag `1.0.5`. What the port needs goes in
  by the compiler's command line: forced headers (`port/plugin/ottd_prefix.h`), `getcwd` and `chdir`
  replaced, `GLOBAL_DATA_DIR=ottd_host_dir()`, and for `debug.cpp` alone `fprintf` replaced, so its lines
  reach the SD log. The source list is OpenTTD's own `source.list`, read by `tools/engine_sources.py`.
- **A plugin in PSRAM** (tanmatsu-rct's method): app 624 KB (10 pages), engine on the card.
- **One folder on the card**, `/sd/openttd`: `data/`, `lang/`, `gm/`, `openttd.cfg`, `save/`,
  `openttd.plg`. The engine's search path is that folder alone (the working and binary directory are "/",
  which the engine does not scan).
- **The picture**: the engine draws 8 bits a pixel into one 800x480 buffer; the app turns only the rows that
  changed into RGB565 (two pictures, so each keeps its own list of rows that are behind). 400x240 uses the
  top left corner and `tpk_display_present_async_sized()`.
- **Keys** as tanmatsu-rct: Fn with arrows moves the pointer, the three keys below the space bar are the
  mouse buttons (the middle one does nothing), Fn F1..F6 is F7..F12, Tab held is fast forward, the power
  button is the game's Exit, twice leaves at once.
- **Input is one map for the badge and the PC** (`port/app/ottd_input_map.c`): the badge's events
  (`bsp_input_event_t`) and USB mouse reports become the engine's events in pure functions. The script's
  `bsp` lines feed them in: on the badge through `bsp_input_inject_event()`, so they pass the app's input
  task; on the PC through the same map. The space bar's three keys share scancode 0x39, so the scancode is
  ignored: left and right are the mouse buttons, the middle one is Space. Fn with Backspace is Delete.
- **The volume** is the speaker's (`tpk_audio_set_volume`), default 50, steps of 5, kept in `volume.txt`,
  written from the heartbeat and at the end, never on the input task.
- **Music**: the port's own MIDI player (`port/app/ottd_midi.c`, 18 voices of two operators, GENMIDI
  instruments) on the DOSBox OPL3 emulator (`components/dbopl`, GPL-2.0-or-later, the component of
  tanmatsu-doom) with Freedoom 0.13.0's instrument bank (BSD-3-Clause). It runs on the audio task (core 1)
  at 22050 Hz, each frame twice. libADLMIDI, which Descent and Duke use, was not taken: its core is
  GPL-3.0-or-later, and the app is GPL-2.0-only. Crispy Doom's `i_oplmusic.c` (GPL-2.0-or-later) would fit
  the licence but hangs on Doom's WAD and timer code.
- **A late tick is not drawn.** The next tick is due 30 ms after the last was due. A tick that begins a
  whole tick late skips drawing and showing, at most twice in a row; more than three ticks behind, the
  clock starts again. Painting the view in two halves on both cores was looked at and not done: see the
  numbers below.
- **Computer players**: in the default build (`AI=0` leaves them out), `max_no_competitors` 0 in the first
  settings, and the driver's loop holds the setting at 2 or less. The difficulty window still shows more.
- **A test script in the engine's side** (`port/plugin/tanmatsu_script.cpp`): the same `script.txt` runs on
  the PC build (`pc/build.sh`, `pc/pc_host.c`) and on the badge, and uses the game's own console for new
  game, save and load.

- Recommended version: tag `1.0.5`, unchanged, as a submodule. Reasons and numbers: `SCOUT.md`.
- Game data for 1.0.5: OpenGFX 0.4.7 (or 0.3.3), OpenSFX 0.2.3 or 1.0.3, OpenMSX 0.3.1, from
  `cdn.openttd.org`. OpenGFX 8.0 does not work with 1.0.5.
- Local commits only; no remote.

## The badge protocol

The badge is shared (descent-port, themehospital-port, rct-port, picodrive-port, rr-port). This port: holder
`openttd-port`, slots of at most 8 minutes, SD folder `/sd/openttd` only, the app deleted after each round
(`badgelink.sh appfs delete com.annejan.openttd`). All sub-sessions have one claim identity for the MCP
server ("yours" under every holder's name): the holder's name in `badge_status` is the only guard, so a
claim is made only on a plain "claim: free".

| Run | When | What | Result |
|---|---|---|---|
| 1 | 2026-12-26 03:10 to 03:15 | 16 data files (6.1 MB) and `openttd.plg` up in about 3 minutes; app `d3764a6c6` (10 pages) installed; `script1.txt`: title, new game 64x64, 300 ticks | Ran at the first try. Title screen and game proven by frame dumps (`host/badge/run1/*.png`). App deleted, badge left in BadgeLink mode. |
| 2 | 03:35 to 03:40 | app `ef7fc9a06`-before (rows on two cores), `script2.txt`: title, new 256x256 game, scroll, fast forward, save, load, 400x240, back | All steps ran; 55 s. Pictures in `host/badge/run2`. |
| 3 | 03:46 to 03:51 | app `f2849872b` (4 KB file buffer, not aligned: no gain), the scout's save of a 256x256 game after 10 years with AI companies, `script3.txt` | Loads and plays. Pictures and the profile in `host/badge/run3`. |
| 4 | 03:58 to 04:03 | app `a4da73cb5`: engine at `-O2`, file buffers at a multiple of 64, recolouring; a small OpenSFX on the card; `script4.txt` (script 3 and 6 s of button clicks) | Ran. No sound: the engine had taken NoSound (see the lessons). |
| 5 | 04:09 to 04:13 | app `3128cab43`: changed pixels by row, pictures at the normal pace in fast forward, `-S OpenSFX`, volume 50 | Ran. The microphone heard no difference (-62.5 dBFS before and during): sound is NOT proven. |
| 6 | 04:27 to 04:33 (turn 5 of the coordinator's order) | the AI build (`AI=1`): app `aaef57830` (642,656 bytes, 10 pages), plugin 2,329,680 bytes; PathZilla 6, AdmiralAI 25, 8 libraries and the two `compat_*.nut` in `/sd/openttd/ai`; `script7.txt` | Ran to the time limit of 200 s (the script was not at its end: the last part, 4000 ticks of a two-AI game, was cut). App deleted, badge released, picodrive-port told. |
| 7 | 12:33 to 12:38 (after rct-port, on a plain "free") | debug build `fbf575f7a` without computer players, `script8.txt`: the input script through the app's input task, then a 1 kHz tone 1 s on and off, then button beeps | All steps ran; 79 s. Pictures and log in `host/badge/run7`. App deleted after. |
| 8 | 14:28 to 14:42 (the coordinator's turn; 10 minutes and 4 more for the cleanup) | debug build with computer players (`host/up9`), `script9.txt`: the busy save, three scrolls, music, the test song, the 1 kHz tone; then the release build started once | The script ran to its end (121 s). The busy save started its seven AIs again, so the game's ticks were 39 to 81 ms and the scroll numbers do not show the game's speed. Release build: started, 30 s later the P4 was in the app's code (JTAG) and went to the launcher; the camera's picture was black, so its screen was not seen. App deleted after. Log in `host/badge/run8`. |
| 9 | 2026-12-26 15:54 to 16:04 (the coordinator's slot for the store layout) | test build of `3cc71a3` with `GAME_FOLDER=/openttd-test` (`host/up-store`, 677,920 bytes, 11 pages); the 58 assets in `/sd/apps/com.annejan.openttd`; start 1 with no `/sd/openttd-test`, start 2 with an own `openttd.cfg` and a script | **The store layout works.** Start 1: "The game's data: /sd/apps/com.annejan.openttd", the engine loaded from there (2,332,592 bytes in 295 ms), OpenMSX found there, all four drivers loaded, the title at 28.9 to 30.6 fps, "music 3033" and "3534", PSRAM 19.5 MB free; the app made `/sd/openttd-test` with `openttd.cfg` (the 11 lines of the app), `save/`, `scenario/`, `volume.txt`. Start 2: the own settings were read (64x64 map), new game, `save/store1.sav` written, two pictures saved (201 and 187 colours: real pictures). The owner was at the badge and said "looked and sounded goog" (good); the coordinator reads that as about this test. **Found: the game never kept changed settings on the card**: the engine wrote `openttd.cfg.new` and its rename over `openttd.cfg` failed (FAT); the owner's `/sd/openttd` shows the same (`openttd.cfg` of 03:12, `openttd.cfg.new` of 14:40). Fixed after the slot (`__wrap_rename`), not yet run on the badge. Nothing in `/sd/openttd` was written. Tyrian (12 pages) was taken off AppFS for room, as the coordinator allowed; afterwards both test folders were removed, `host/up-rel` was put back (8 pages, 14 free), BadgeLink mode, claim released. Mistake of mine: three badgelink calls sent at once raced on the one USB link (mkdir timeouts); all 58 files arrived and were listed after. Files: `host/badge/run9/` |
| 10 | 2026-12-26 16:27 to 16:36 (the settings check) | test build of `e69d9d7` in the test folders, the 58 assets; start 1 with an own `openttd.cfg` (`starting_year = 1977`) and a script that sets 1961, makes a game, saves `same` twice and quits; start 2 reads and quits | **Changed settings are kept.** After start 1 `openttd.cfg` has the game's 320 lines with `starting_year = 1961` and the own `map_x = 6`, and no `openttd.cfg.new`; after start 2 it is written again and still says 1961. `save/same.sav` (12,108 bytes) was saved twice without an error in the log. Afterwards: test folders removed, the release build of `e69d9d7` installed (507,888 bytes, 8 pages) with its `openttd.plg` in `/sd/openttd` (2,332,432 bytes); nothing else there changed. One call at a time. Files: `host/badge/run10/` |
| 11 | 2026-12-26 20:23 to 20:31 (the start check of 0.1.1) | A: the release build of `d1b8ea1` (`host/up-0.1.1`, 507,952 bytes) with its `openttd.plg` in `/sd/openttd`, volume 100 (the owner's value), the microphone from second 22. B: the debug build of the same commit, `note69.mid` (one note 69, recorder, 10 s) by script | **A: the release build starts and plays**: the room was at -54 to -55 dBFS with a hum at 371 Hz; from second 10 of the recording the level rose to -48 to -52 dBFS with the strongest frequency moving between 1262 and 1570 Hz. Faint in the microphone, and nobody saw the screen. **B: the pitch is right**: for seven seconds the recording has 440.0 Hz (22 times the level before the note), 1320.0 Hz (163 times) and 2200.2 Hz (356 times), and nothing new at 220, 660 or 1100 Hz; `pitch-of.py` says "RIGHT PITCH: 440 Hz". Afterwards: the release build and its `openttd.plg` (2,332,432 bytes) are back, `note69.mid` removed, the owner's `openttd.cfg` (207 bytes) and `volume.txt` put back and read back identical; no save touched. Changed in `/sd/openttd` by the debug run: the stray `openttd.cfg.new` is gone (the fixed rename used it; a copy is in `host/badge/run11/owner/`), and `ottd-log.txt`, `ottd-log.old.txt`, `ottd-profile.bin` and perhaps `hs.dat` were rewritten. Files: `host/badge/run11/` |

At 04:12 the coordinator set an order for the badge (rct, picodrive, rr, rct, then this port); run 5 was
claimed at 04:09 on a plain "free" and released at 04:13.

Numbers of run 1 (on the badge, debug build, `-Os`, one core converts):

- Plugin load 191 ms (1,465,296 bytes), 116 constructors 2 ms. Engine start to the title's first tick 8.5 s:
  the base set check 2.5 s, three GRF passes of 0.5 s, the title game.
- PSRAM free: 28.3 MB before the plugin's start, 20.9 MB at the title, 21.6 MB in a 64x64 game; least ever
  13.7 MB (while a new game is made: the old and the new map are both there). Internal RAM 355 KB free.
  Stack of the game task: 250 KB of 256 KB left.
- A new 64x64 game: 7 s from the command to the first picture.
- Play, 64x64, nothing built, view at rest: 300 ticks in 9011 ms (full speed is 30 ms a tick); a tick's game
  part 126 us, drawing 145 us.
- A full 800x480 picture to the panel's colours: 11.5 to 12.6 ms on one core.

Numbers of run 2 (debug build, engine at `-Os`, rows on two cores), a new 256x256 game with nothing built:

- Title screen: 151 ticks in 4936 ms (full speed is 30 ms a tick); game 8.6 ms and drawing 3.3 ms a tick.
- New 256x256 game: 7.3 s to make. At rest: game 0.85 ms, drawing 0.09 ms a tick.
- Scrolling at 800x480 (over the map's edge, so mostly sea and the void): drawing 9.8 ms a tick, 31.7 ms a tick in all.
- Fast forward: 503 ticks in 5189 ms, 10 ms a tick; the picture's conversion is what it waits for.
- Save: 1.0 s (98 KB). Load of that save: 5.1 s.
- 400x240: at rest drawing 0.05 ms, scrolling 1.25 ms a tick.
- PSRAM free in play 20.8 MB, least 13.5 MB (during the making of the new game).

Numbers of run 3 (the same build with a file buffer that did nothing), the scout's 256x256 save after 10 years
with AI companies (214 KB; the AIs do not run in this build, their vehicles do):

- Load: 13.4 s from the command to play.
- 800x480 at rest: game 17.8 ms, drawing 1.3 ms a tick; 151 ticks in 4770 ms: full speed.
- 800x480 scrolling: game 17.3 ms, drawing 24.3 ms, conversion 10 ms: 51.7 ms a tick, 19 pictures a second and
  the game at 58% of its speed for as long as the view moves.
- Fast forward at 800x480: 604 ticks in 20.4 s, 34 ms a tick: no faster than normal speed.
- 400x240: at rest game 14.4 ms, drawing 4.7 ms; scrolling 60 ticks in 1854 ms: full speed.
- Save: 2.4 s (195 KB). PSRAM free 20.3 MB.
- Profile of the fast-forward part (19 s, 10 ms samples): 27% in the conversion to the panel's colours (the
  palette's animated colours made every picture a whole one), 4% `Blitter_8bppOptimized::Draw`, 3.3%
  `GetTileType` as a real call, 6.6% `__riscv_save`/`__riscv_restore`. From that: the engine at `-O2` and the
  recolouring of only the changed colours (run 4).
- Profile of the start (12 s): 40% waiting for the card in `fread`, one sector a command
  (`sdmmc_read_sectors`, not `sdmmc_read_sectors_dma`): the C library's buffer is not at a multiple of 64.

Numbers of runs 4 and 5 (debug build of the app, engine at `-O2`), the same busy 256x256 save:

| | run 3, `-Os` | run 4, `-O2` | run 5, and pixels by row |
|---|---|---|---|
| Start of the engine to the script | 8.9 s | 9.6 s (with the sound set's check) | 8.3 s |
| Load of the save | 13.4 s | 12.5 s | 12.1 s |
| 800x480 at rest, game a tick | 17.8 ms | 11.6 ms | 11.5 ms |
| 800x480 scrolling down, a tick in all | 51.7 ms | 43.8 ms | 46.2 ms |
| of which game, drawing | 17.3, 24.3 ms | 11.7, 21.6 ms | 11.7, 21.9 ms |
| Fast forward, 600 ticks | 20.4 s | 18.6 s | 12.1 s |
| 400x240 at rest, game and drawing | 14.4, 4.7 ms | 9.3, 3.9 ms | 9.4, 3.8 ms |
| 400x240 scrolling, 60 ticks | 1854 ms | 1809 ms | 1819 ms |
| Save (195 KB) | 2.4 s | 2.6 s | 2.4 s |

- The game is at full speed (30 ms a tick) at rest in both sizes, and while the view scrolls at 400x240. At
  800x480 the game runs at about two thirds of its speed for as long as the view scrolls (22 pictures a
  second). Fast forward is 1.5 times the normal speed in this game; an empty game was 3 times in run 2.
- A picture at rest in the busy view is 100,000 to 200,000 changed pixels of 384,000: the changed pixels of
  a row are one span, and two vehicles far apart in the same rows make the whole row a span.
- The aligned file buffers did not make the start shorter (8.3 to 9.6 s in all runs). Not looked into
  further: where the start's time goes after this change is not measured.
- PSRAM free in play 20.3 MB with the engine at `-O2` (2.19 MB of the 2.56 MB area); internal 336 KB.
- Profile of the scrolling part of run 4 (2.2 s): conversion 22%, `memmove` and `memcpy` 9% (the engine moves
  the picture), `AllocSprite` 5.5% (the sprite cache of 4 MB is searched for room).

Numbers of run 6, the build with the computer players (engine 2.71 MB in a 3.58 MB area):

- PSRAM free at the title 19.7 MB. Internal 336 KB.
- The busy save has seven AI companies. With the AI in the build they start again (two of them, NoCAB and
  Convoy, were not on the card: "A random other AI will be loaded in its place"): the load took 48.8 s, of
  which one tick 25 s. PSRAM free in play 12.6 MB, least 8.07 MB.
- That game then ran at 36 to 82 ms a tick for the game part alone (957 vehicles, seven AIs): a third to
  four fifths of full speed at rest, 604 ticks of fast forward in 33.4 s. Without the AIs the same game is
  11.5 ms a tick.
- A new 128x128 game with PathZilla and AdmiralAI: 7.7 s to make; the 100 ticks in which the AIs start took
  11.2 s (one tick 3.0 s); PSRAM free 18.1 to 18.8 MB, so about 1.5 MB for the two; then 8.5 to 13.4 ms a
  tick in fast forward (about 100 ticks a second, 3 times normal speed).
- Sound: the heartbeat's loudest sample was 0 at the title and 1826 to 10364 of 32767 in play, at 441,000
  frames in 10 s: the engine's mixer gives sound on the badge. Whether the speaker plays it, nobody heard.

Run 7 (2026-12-26, 12:33 to 12:38), the input script on the badge (`tests/make-input-script.py`, debug
build `fbf575f7a` without computer players): 16 pictures, the six fetched ones are the PC's pictures (the
finances window by the left space key, the console's text with capitals, signs, Space, Backspace and
Delete, the right-drag, the wheel, Fn F1 as F7, the Exit question by the power button). The log has
"Volume 55", "Volume 60", "Volume 55" and `volume.txt` holds 55. A 1 kHz tone for 1 s on and 1 s off: the
host's microphone had 1000 Hz as the strongest frequency in the seconds 2, 4 and 6, and 113 to 691 Hz in
the others; the level was the room's in all (-58 dBFS). So the speaker plays what the mixer gives; how
loud is for a person.

Run 8 (14:28 to 14:42), the build with computer players, music and the skipped pictures:

- **Music runs on the badge.** The heartbeat has "music 2611" to "music 3984" in every line from the title
  on, with 440,320 to 441,344 sound frames in each 10 s: the synthesizer on core 1 keeps up with the codec
  while the game loads and plays. "Volume 55" at the start: the value of run 7 came back from `volume.txt`.
- **The microphone did not prove it.** The room was louder than in run 7 (-50 to -28 dBFS, 594 Hz and
  113 Hz the strongest). In the spectrum the test song's 988 Hz stands 4 to 6 times over its neighbours in
  the seconds 2 and 4, and the tone's 1000 Hz 4 to 7 times in the seconds 7, 9, 12 and 14, which is the
  on and off rhythm; in the other seconds both are at 1 to 3 times. Faint: a person must listen.
- **Drawing while the view scrolls** (a tick's average over 62 ticks): the first time down 22.7 ms (longest
  113), back up 11.3 ms, down again over the same ground 8.9 ms (longest 22). So more than half of the
  21.9 ms of runs 4 and 5 was sprites read from the card the first time they are seen.
- **The game's speed with the skipped pictures is not measured.** The busy save has seven AI companies and
  this build starts them again: the load took 42 s and a tick's game part was 39 to 81 ms, so every tick
  was late for another reason. The limit of two holds new games only. A measure needs the build without
  computer players (`AI=0`) or a busy save without AI companies.
- PSRAM free in play 12.4 MB, least 8.0 MB; internal 302 KB (the music's chip and code took 34 KB).
- The release build (8 pages) was installed and started with no script on the card. After 30 s the P4 ran
  the app's code and `badge_recover` sent it to the launcher. The camera gave a black picture: what it
  showed is not known.

Scrolling at 800x480, where the time goes (PC, callgrind, the busy save, 60 ticks):

- At rest 1.6 M instructions a tick, scrolling down 3.3 M. Of the scrolling tick: the blitter's `Draw` 12%,
  `Encode` 9% and `LoadSprite` 5% (sprites seen for the first time are read from the GRF and packed),
  `memcpy` 5% (the engine moves the whole picture), `ViewportDoDraw` 3%. The second time over the same
  ground `Encode` and `LoadSprite` are gone.
- On the badge (run 4 and 5) a scrolling tick was 46 ms: game 11.7, drawing 21.9, changing the picture to
  RGB565 10. The game's part is 7.8 ns for a PC instruction, the drawing 13 ns: drawing writes and moves
  PSRAM, and reads sprites from the card the first time.
- Two halves on two cores: not done. The view is drawn in two steps: the tiles put their sprites in lists
  (`_vd`, one static record, with `_cur_ti` and the game's state), then the lists are blitted through
  `_cur_dpi`, a global, and `GetSprite()`, which loads into and evicts from the sprite cache. None of it is
  made for two threads, and all of it is in the unchanged engine (`viewport.cpp`, `gfx.cpp`,
  `spritecache.cpp`). Only the blitting could be split, about half of the drawing's instructions, and it
  writes PSRAM: the same kind of work as changing the picture to RGB565, which went from 12.6 ms on one
  core to 10 ms on two. Expected gain 2 to 3 ms of 46, for a patch of three engine files.
- Done instead: a late tick is not drawn. Expected on the badge: two ticks and one picture in about 55 ms,
  so the game at full speed and 18 pictures a second while the view scrolls. **Not measured on the badge**
  (the badge did not answer); on the PC nothing is late and no tick is skipped.

Music on the PC (`host/pc/midi2wav`, chip at 22050 Hz): all 31 songs of OpenMSX 0.4.2 play to their end, 61
to 247 s, 843 to 6094 notes; two songs need more than 18 voices at a time (`keep_on_rolling` 530 notes ended
early, `tttheme2` 91). A minute of music costs 40 to 115 ms of one PC core; the same emulator in
tanmatsu-doom cost 14 to 33% of core 1 at 44100 Hz on the badge, so about 7 to 17% is expected here. The
loudest sample of a song is 5269 to 18304 of 32767; the mixer adds the music at 3/4. Single notes have the
right pitch (piano 60: 261 Hz; a bend of two semitones: 219 to 246 Hz); the flute of the bank sounds an
octave under its key. In the game on the PC a song starts at the title and in play ("music 3534"). **Not
heard and not run on the badge.**

Sizes of the last build: debug app 677,072 bytes (11 pages), release app 507,200 bytes (8 pages), engine
with computer players 2,331,008 bytes in the file and 2,708,640 in memory (area 3,584 KB). The music added
46 KB to the app (emulator in IRAM, bank 6.3 KB).

## Build list

| Build | What | Result |
|---|---|---|
| PC, 16.0 | CMake `RelWithDebInfo`, one core, 23 minutes; null video driver patched | runs; text 14.3 MB |
| PC, 1.0.5 | `configure` and `make`, one core, 2 minutes; needs `scout/patches/1.0.5-config-gcc-version.patch`, `-std=gnu++98 -fpermissive -fno-lifetime-dse -fno-delete-null-pointer-checks` and five forced C headers | runs; text 3.9 MB |
| PC, 1.3.3 | as 1.0.5 | built for its size only: text 5.2 MB, bss 1.5 MB |
| PC, 1.10.3 | dedicated build, `-fpermissive -fno-lifetime-dse` | built for its size only: bss 19.3 MB |
| RV32 objects | `scout/rv32-objects.sh` for 1.0.5 (80 s), 1.3.3, 16.0 (about 15 minutes) | sizes in `SCOUT.md` |
| PC reference, `pc/build.sh` | the port's engine side with `pc/pc_host.c`, one core, 2 minutes | title, new game, save, load, 400x240 by script; pictures in `host/pc/run/shots` |
| Badge, `fee6bef` | first build: app 624,384 bytes, plugin 1,463,408 in the file and 1,808,960 in memory | not run |
| Badge, `2eb824a`+ (ELF `d3764a6c6`) | sound driver, key repeat; app 628,528, plugin 1,465,296 | run 1 |
| Badge, `7b81220` | rows on two cores; app 628,992 | run 2 |
| Badge, ELF `f2849872b` | `--wrap=fopen` with a 4 KB buffer from `setvbuf(NULL)` | run 3: no gain |
| Badge AI, `a4ea5ca` (ELF `aaef57830`) | `make build AI=1`: build folder `build/tanmatsu-ai`, plugin area 3584 KB | run 6 |
| Badge release, `8e73139` | `make build RELEASE=1`: app 461,120 bytes (8 pages); builds | not run |
| Badge, ELF `025093212` | engine at `-O2 -mno-save-restore` (.text 906 KB to 1238 KB, plugin 1,816,112 in the file, 2,187,360 in memory), file buffers at a multiple of 64, recolouring | run 4 |

## Lessons for the skill

- Between an old release and the current one, the middle releases can be the worst: limits are often
  raised in static tables first and moved to the heap years later. OpenTTD `.bss` on x86-64: 0.5 MB in
  1.0.5, 1.5 MB in 1.3.3, 19.3 MB in 1.10.3 (`_grf_text` 12.6 MB since 1.7, `_object_specs` 4.6 MB since
  1.4), 2.4 MB in 16.0. Run `size` and `nm -S --size-sort -C <binary> | tail` on each candidate tag, and
  find the tag where a table grew with `git grep -h '<table name>\[' <tag> -- src` over the tags, without a
  build. Source: `SCOUT.md`, "Which version". Badge: no. Belongs: choosing.md, "An old release of a modern
  rewrite".
- Build the oldest candidate first. OpenTTD 1.0.5 built in 2 minutes on one core and gave the verdict;
  16.0 took 23 minutes and its RV32 objects about 15 more. Source: build list above. Badge: no. Belongs:
  choosing.md, "An old release of a modern rewrite".
- Pre-2015 C++ on a current GCC needs `-fno-lifetime-dse`: the compiler removes a store that a destructor
  makes when nothing reads the object after it by the language's rules. OpenTTD 1.0.5 marks a closed
  window that way (`window_class = WC_INVALID`) and crashed in `Window::ReInit` on a stale object;
  `-flifetime-dse=1` was not enough. With it go `-fno-delete-null-pointer-checks`, `-fpermissive`,
  `-std=gnu++98` and forced includes of `unistd.h`, `string.h`, `stdlib.h`, `limits.h`, `stddef.h`. An old
  `configure` may refuse the compiler by its version number (here: "gcc older than 3.3", from reading "16"
  as "1.6"). Source: build list; `scout/patches/1.0.5-config-gcc-version.patch`. Badge: no. Belongs:
  scaffold/toolchain.md.
- A null video driver that upstream keeps for its regression test is the scout's harness: let it pick the
  real 8-bit blitter and a `calloc` buffer, and wrap the tick, the usual frame and a forced full redraw in
  three `noinline` functions. One callgrind run then gives all three by dividing each function's inclusive
  count by its calls, and the same binary gives massif heaps and a screenshot as a PPM. A patch of 115
  lines in one file. Source: `scout/patches/1.0.5-null-video-scout.patch`, `scout/cg_costs.py`. Badge: no.
  Belongs: choosing.md, "Build natively first"; diagnostics.md, "Test on the host first".
- A frame that draws only the changed parts can cost more than a full redraw. OpenTTD 16.0 with a busy town
  in view: 10.6 M instructions a usual frame against 6.6 M for the whole 800x480 screen, because the dirty
  rectangles of dozens of vehicles overlap; a quiet view of the same game is 0.9 M. Measure the frame on a
  busy view, not only the full redraw. Source: `SCOUT.md`, CPU table. Badge: no. Belongs: choosing.md,
  where the scout measurements are listed.
- Print the smallest size of each window before a half-resolution mode is promised. One hook that opens a
  window and prints its minimum (`nested_root->smallest_x`, `smallest_y` in OpenTTD) showed that 6 of 13
  windows do not fit 400x240, while all fit 800x480. Source: `SCOUT.md`, "The interface". Badge: no.
  Belongs: choosing.md, "Limits" (plan for the game's own resolution).
- Peak RSS of a long unattended run can be far over the heap seen in a short massif window: 66 MB against
  24 MB in play in OpenTTD 1.0.5 with seven script AIs, whose virtual machines have no memory limit there.
  Take `/usr/bin/time -v` of the long run as well as massif of the loaded save, and plan a cap (a wrapped
  allocator) for any script engine. Source: `SCOUT.md`, heap table. Badge: no. Belongs: choosing.md,
  "Build natively first", step 4.
- An engine may checksum its data at every start. OpenTTD 1.0.5 reads 66 MB for 22 MB of files: an MD5 sum
  of every file of every base set, the 13 MB sound file twice. `strace -f -e trace=openat,read,lseek` and a
  sum of the bytes for each file shows it in a minute. Source: `SCOUT.md`, "Data files". Badge: no.
  Belongs: storage-memory.md, "Read speed".
- An old engine release needs an old data release. OpenTTD 1.0.5 crashes with OpenGFX 8.0 and runs with
  0.4.7 and 0.3.3; the official site keeps every release under `cdn.openttd.org/opengfx-releases/`.
  OpenSFX 1.0.3 still loads. Source: `SCOUT.md`, "Data files". Badge: no. Belongs: choosing.md, game data
  notes.
- Good sign to grep for: the engine's own `configure` lists small machines and has a switch for each thing
  the badge lacks. OpenTTD 1.0.5: `--os=PSP|WINCE|DOS`, `--without-threads`, `--disable-network`, and a
  driver class for video (6 methods), sound and music. Source: `upstream-1.0.5/config.lib:489`,
  `src/video/video_driver.hpp`. Badge: no. Belongs: choosing.md, "Good signs".
- OpenTTD is GPL-2.0-only: every file header says "version 2" with no "or later". GPL-3.0-or-later sibling
  files and Apache-2.0 files cannot go into such an app; the port kit (MIT) can. ESP-IDF is Apache-2.0 too,
  which makes the release a question for the human. Source: `upstream-1.0.5/src/openttd.cpp:5`. Badge: no.
  Belongs: choosing.md, "Licence checks".
- With CMake, `-DCMAKE_DISABLE_FIND_PACKAGE_<Name>=ON` switches off an optional library that has no option
  of its own (freetype, ICU, curl, fluidsynth in OpenTTD 16.0), without a patch. Source: `SCOUT.md`,
  "Measured numbers". Badge: no. Belongs: choosing.md, "Build natively first", step 1.
- Add-on scripts can be fetched headless through the game's own console: OpenTTD's dedicated server reads
  commands on stdin, so `(sleep 4; echo "content update"; sleep 10; echo "content select <id>"; echo
  "content download"; sleep 20; echo quit) | openttd -D` took eight AIs and their libraries from the
  official content server. Source: this scout's session; the files are in `host/home16/content_download`.
  Badge: no. Belongs: choosing.md, game data notes.
- For a size scout of code with sockets, a stub header of 85 lines (types, constants, prototypes) lets the
  network files compile with the bare `riscv32-esp-elf` toolchain: 43 of 502 files of OpenTTD 16.0 failed
  on `sys/ioctl.h` without it, and the size came out 1.3 MB too low. Source: `scout/rv32-stubs/`.
  Badge: no. Belongs: choosing.md, next to the code-size scout.
- A macro on a C library function in a forced header (`-include`) does not last in C++: `<cstdio>` has
  `#undef fopen`, and the engine's own header had `#define fopen(file, mode) fopen(OTTD2FS(file), mode)`,
  which replaced it without an error under `-w`. The build was "done" twice with no change in the object
  (`nm` on `fileio.cpp.obj` still showed `U fopen`). The linker's `--wrap=fopen` on the plugin's link does it
  with no header. Source: `components/openttd/plugin/link_plugin.py`, `port/plugin/tanmatsu_os.cpp`.
  Badge: yes (run 4 used it). Belongs: build-traps.md.
- `-D` of a libc function on the command line (`-Dfprintf=...`) breaks `<cstdio>` (`using ::fprintf`); a
  second forced header for that one file, included after `<cstdio>`, works. Source:
  `port/plugin/ottd_debug_prefix.h`. Badge: no. Belongs: build-traps.md.
- CMake removes a repeated `-include` from `target_compile_options` (two forced headers became
  `-include a.h b.h`, "cannot specify -o with -c and multiple files"): write each as
  `"SHELL:-include path"`. A source file's `COMPILE_OPTIONS` property does not take `SHELL:`; use the
  `COMPILE_FLAGS` string there. Source: `components/openttd/CMakeLists.txt`. Badge: no. Belongs:
  build-traps.md.
- An engine that lives on the card as a PSRAM plugin has no reason to be built at `-Os`: its size is not the
  app partition's. OpenTTD at `-Os -msave-restore` had the map's one-line accessors as real calls
  (`GetTileType` 3.3% of the samples, `__riscv_save`/`__riscv_restore` 6.6%); at `-O2 -mno-save-restore` the
  game part of a tick went from 17.8 to 11.6 ms, for 332 KB more code (906 to 1238 KB). Source: runs 3 and 4
  above. Badge: yes. Belongs: performance.md, next to the RCT2 `-O2` lesson; psram-plugin notes.
- An 8-bit game with palette animation makes every picture a whole one if a palette change marks the whole
  picture changed: 10 ms of conversion a picture, 27% of the game task in the profile. After a change of
  colours from number `low` up, only the pixels of those colours need a new value: read the 8-bit picture
  four bytes at a time, test "any byte >= low" with `((w & 0x7F7F7F7F) + (0x80 - (low - 128)) * 0x01010101)
  & w & 0x80808080`, and write only where it hits. Source: `port/app/ottd_video.c`, `recolour_rows`. Badge:
  yes (runs 4 and 5; its own time was not measured apart). Belongs: performance.md, display.
- The conversion of 800x480 from 8 bits to RGB565, both in PSRAM, is bound by the PSRAM and not by the
  core: 12.6 ms on one core, 10 ms on two. Fewer pixels is the gain, not more cores. Source: runs 1 and 2.
  Badge: yes. Belongs: performance.md, display.
- A start-up profile shows "ready" samples at `esp_crosscore_int_send` called from `vPortYield`: that is the
  game task in `vTaskDelay(1)`, sampled at the tick that woke it. It is idle time, not work. Source: run 2's
  profile (24% there, in a script that waited). Badge: yes. Belongs: the profiler's notes in testing.md.
- A statistic "since the last stats line" in a test script includes a frame dump taken in between (2.5 s for
  800x480 to the card): scroll-left read 87 ms a tick, the truth was 52. Take the stats line before the
  dump. Source: runs 3 to 5, `busy-scroll-left` against `busy-scroll-down`. Badge: yes. Belongs: testing.md.
- OpenTTD 1.0.5 takes, of two base sound sets without a missing file, the first it finds, and NoSound has no
  file to miss: with OpenSFX on the card it still played nothing. `-S OpenSFX` names the set. A PC host that
  asks the mixer for samples and prints the loudest found it in one run, after a badge run with a
  microphone had only said "silence". Source: `pc/pc_host.c`, `port/plugin/tanmatsu_os.cpp`. Badge: no.
  Belongs: audio.md (prove the mixer's output on the PC before a badge slot); choosing.md, OpenTTD notes.
- OpenTTD 1.0.5 needs a music set to start ("Failed to find a music set"): `gm/no_music.obm` from its own
  `bin/gm`. A global debug level (`-d 1`) writes desync dumps (`dmp_cmds_*.sav`) to the card; give levels
  by name. OpenGFX 8.0 crashes 1.0.5; 0.4.7 works. Source: this port's first PC runs. Badge: no. Belongs:
  choosing.md, OpenTTD notes.
- `fs_mkdir` of a new top folder on the card answered "Receive timed out", and the folder was there: the
  mkdirs of its sub-folders right after it worked. Check with `fs_list` before a retry. Source: run 1.
  Badge: yes. Belongs: the tanmatsu skill, badgelink notes.
- The claim file `~/.local/state/tanmatsu-badge/claim.json` can be watched from a shell loop (holder,
  expires) to wait for a free badge without MCP calls; a worker that uploads in parts frees and claims
  again within seconds, so "free" must last some seconds before it counts. Source: this session. Badge: yes.
  Belongs: the tanmatsu skill, sharing the badge.
- `badge_look` at night gives a black picture and `badge_listen` could not tell a short beep at volume 50
  from the room (-62.5 dBFS both): neither proves a port with the owner asleep. Frame dumps and a
  loudest-sample number in the heartbeat do. Source: runs 3 and 5. Badge: yes. Belongs: testing.md.
- OpenTTD 1.0.5's AIs need `ai/compat_0.7.nut` and `ai/compat_1.0.nut` from the game's own `bin/ai` next to
  the AI tars: without them PathZilla 6 died at its start with "the index 'GetMaxProduction' does not
  exist", which reads like a wrong AI version and is a missing file. Source: the PC runs in `host/pc-ai`.
  Badge: yes (run 6 had them). Belongs: choosing.md, OpenTTD notes.
- A save made by a build with AIs is a fair load test in a build without them (the vehicles run, 11.5 ms a
  tick), and a very different one in a build with them: the AIs start again at the load (49 s, 36 to 82 ms
  a tick). Say which build a number is from. Source: runs 5 and 6. Badge: yes. Belongs: testing.md.
- A build variant in its own build folder (`AI=1`: `build/tanmatsu-ai`) keeps the default build's objects:
  the change between the two is a link, not 240 compiles. A CMake `CACHE` variable for the plugin's area
  kept its old value when the default in the file changed; a plain `set()` that depends on the option does
  not. Source: `Makefile`, `components/openttd/CMakeLists.txt`. Badge: no. Belongs: build-traps.md.
- A test that injects into the engine does not test the input: put the mapping from the badge's events to
  the engine's in pure functions with no task and no queue, build that file for the PC with the BSP's real
  `bsp/input.h` over three stub headers (`esp_err.h`, `freertos/FreeRTOS.h`, `freertos/queue.h`), and let
  the test script feed it event lines. On the badge the same lines go through `bsp_input_inject_event()`,
  so the input task, the queue and the engine's poll are all in the test. The 16 pictures of the badge were
  the PC's. Source: `port/app/ottd_input_map.c`, `tests/make-input-script.py`, run 7. Badge: yes. Belongs:
  testing.md, input.md.
- The microphone finds a tone where it does not find a level: the room was -58 dBFS with and without the
  badge's sound, but a 1 kHz triangle of a quarter of full scale, 1 s on and 1 s off, was the strongest
  frequency in exactly the "on" seconds of `badge_listen`. A debug build's audio callback can add such a
  tone on a script's word (20 lines). For music, a test song of one held note on six channels does the
  same through the synthesizer. Source: run 7, `ottd_app.c` (`ottd_host_test_tone`),
  `tests/make-music-test.py`. Badge: yes (the tone); the song is not run yet. Belongs: testing.md, audio.md.
- MIDI music for a GPL-2.0-only engine: libADLMIDI's core is GPL-3.0-or-later and cannot go in. What fits:
  the DOSBox OPL emulator alone (GPL-2.0-or-later, `components/dbopl` of tanmatsu-doom, with two
  LGPL-2.1-or-later headers), Freedoom's GENMIDI bank (BSD-3-Clause, 6.3 KB, taken from the release's WAD by
  a 20-line script), and a MIDI player of one's own on top (450 lines: tracks, tempo, 18 two-operator
  voices, volume, pan, bend, pedal). Check single notes by FFT on the PC, and write a WAV tool so that a
  person can hear the badge's music on the PC. Source: `port/app/ottd_midi.c`, `pc/midi2wav.c`,
  `tools/make-genmidi.py`. Badge: no. Belongs: audio.md (a row in the MIDI table), licences.
- When a tick is late because of drawing, skip the picture and not the tick: due times that advance by a
  fixed step (not "now plus 30 ms"), and no drawing for a tick that begins a whole step late, at most twice
  in a row. The game keeps its speed and the picture rate gives. Source: `tanmatsu_v.cpp`, `MainLoop`.
  Badge: no (not measured yet). Belongs: performance.md.
- Before painting on two cores, check whether the first split already scaled: here changing the picture to
  RGB565 went from 12.6 to 10 ms on two cores, because both wait for PSRAM. An engine whose drawing goes
  through globals (`_cur_dpi`, one sprite list, a sprite cache that evicts) and writes a PSRAM picture
  gains little from a second core and costs a patch. Source: this port's runs 2 to 5 and the callgrind
  profile. Badge: partly. Belongs: performance.md.
- callgrind without its header file: start with `--instr-atstart=no`, let the test script print marks, and
  let a shell loop that watches the log call `callgrind_control -i on` and `-i off`, `-d`, `-z` at the
  marks. Leave a second of script after the last mark, or the last dump is lost in the exit. Source: this
  session. Badge: no. Belongs: performance.md, PC profiling.
- A call of the badge's MCP server can hang for its whole time-out (30 minutes here) when another
  session's install leaves the badge without an answer. Keep PC work that does not need the badge for
  such a time, and stage every file of the next badge run in one folder with the steps written down, so
  that the run is ten minutes whenever the badge is back. Source: 13:00, this session. Badge: yes.
  Belongs: the tanmatsu skill, sharing the badge.
- A busy save made with computer players is the wrong load test for a build that has them: the AIs start
  again, the load takes 42 s and the game's tick alone is over the budget, so nothing about drawing or
  pacing can be read from it. Keep one busy save whose companies are all human-made (or use the build
  without AI) for speed runs. Source: run 8. Badge: yes. Belongs: testing.md.
- A release build has no console and no time limit: with nobody at the badge it leaves only by
  `badge_recover` with its own ELF (it worked: "cpu0 sent to bsp_device_restart_to_launcher"), and the
  camera is the only eye. Check the camera's picture before the slot, not in it. Source: run 8. Badge: yes.
  Belongs: testing.md, release builds as test builds.
- Scrolling over new ground cost 22.7 ms of drawing a tick, the same ground again 8.9 ms: measure a scroll
  three times (there, back, there) before taking its first number as the cost of drawing. Source: run 8.
  Badge: yes. Belongs: performance.md.

- **Free game data as assets: the app's folder is read-only data, the player's folder is elsewhere, and
  the app makes the player's folder itself.** OpenTTD's free data (58 files, 11.2 MB) goes into the app
  repository entry as assets and lands in `/sd/apps/<slug>/`, which the launcher deletes on every update;
  settings and saves stay in `/sd/openttd`, which the app makes with a first settings file written from a
  string in the app, never over an existing file. The engine needed no change for two folders: it has a
  list of search paths, and the port gives it the store folder as "the folder of the program" (the
  port's own `getcwd`/`chdir` answer what the engine sets) and the player's folder as the installation
  folder and the place of the settings file. A zip that also holds a first settings file would replace
  the player's own on an update: leave it out of the zip.
  Source: `components/openttd/port/app/ottd_first_run.c`, `port/plugin/tanmatsu_os.cpp`, PC test table in
  "The release, prepared and not done". Badge: no (PC only so far). Belongs: port-game
  `references/release.md` (assets), `references/storage-memory.md`.
- **The launcher's asset install, read from its source.** `source_file` and `target_file` may have folders
  (made on the way), a file's URL has 256 bytes and its path 512, the name on the screen 64; there is no
  check of free space on the card; a failed download removes the whole app folder; the last part of
  `target_file` is always the file, with or without a dot (`filesystem_utils.c:203-225`). Existing entries go to 402 assets and five levels (Theme Hospital).
  Source: `tanmatsu-launcher/main/app_management.c:135-240` at `98acfb4`;
  `app-repository/com.annejan.themehospital/metadata.json` at `bdfe8ef`. Badge: no. Belongs: tanmatsu
  `references/conventions/packaging.md`.
- **A free set under the GPL is "object code" too: ship its licence file, name its source, and keep the
  source archive beside your own release.** OpenGFX's `.grf` files are built from NML and pictures; its
  source archive is 9.9 MB at cdn.openttd.org beside the binary zip (`*-source.tar.xz`). OpenSFX
  (CC BY-SA 3.0) asks for the authors and the licence with every copy and a note on a changed copy.
  Source: the sets' `license.txt` and `readme.txt`; `tools/make-release-card.sh` (`SOURCES.txt`).
  Badge: no. Belongs: port-game `references/release.md`.
- **FAT does not rename over an existing file, and an engine that saves its settings by "write a new file,
  rename it over the old one" then never saves them, without any error.** OpenTTD's `ini.cpp` writes
  `openttd.cfg.new` and calls `rename()` without looking at the result; on the card the old file stayed
  for a whole day of tests, and no test saw it because every test wrote its own settings file first. Wrap
  `rename()` for the engine (`--wrap=rename`: when it fails and the source exists, remove the target and
  rename again), and test "change a setting, start again, is it kept" on the badge, not on the PC, where
  the rename works.
  Source: run 9 (`host/badge/run9/openttd.cfg.new` beside the unchanged `openttd.cfg`; the owner's folder
  had the same pair, 03:12 and 14:40); `components/openttd/port/plugin/tanmatsu_os.cpp` `__wrap_rename`.
  Badge: yes for the fault (2026-12-26), no for the fix. Belongs: port-game `references/storage-memory.md`
  (SD card), `references/debugging.md` symptom table.
- **A test folder as a build option lets a first start be tested on the owner's card.**
  `GAME_FOLDER=/openttd-test` gave run 9 an absent player folder while `/sd/openttd` held the owner's
  games; the release build has no such option (CI greps for the name).
  Source: `Makefile`, `ottd_tanmatsu.h`, run 9. Badge: yes (2026-12-26). Belongs: port-game
  `references/playtest.md`.
- **Badgelink calls must go one after another.** Three tool calls in one step (an AppFS delete, an
  install, a loop of uploads) ran at the same time on the one USB link: the folder calls timed out with
  "Receive timed out" while the install ran. Nothing was lost here, but check the card after.
  Source: run 9. Badge: yes (2026-12-26). Belongs: tanmatsu `references/badgelink.md` or the MCP server's notes.
- **Freedoom's GENMIDI bank counts notes an octave below MIDI; a player that makes the frequency from the
  MIDI note must add 12, also to the fixed notes.** The player the bank was made for (Chocolate Doom's
  `i_oplmusic.c`: index 64 + 32 x note into a curve whose first entry, 0x133 in block 0, is 14.56 Hz)
  sounds note 0 at 16.35 Hz, which is MIDI 12. 0.1.0 went out an octave low: no level check, no "a song
  plays" line and no listener without the tune in their head finds that. The check that does: render note
  69 for all 128 programs and take the pitch by Fourier (before: 42 at 440 Hz, 59 at 220 Hz; after: 92 at
  440 Hz; the rest are timbres where the detector takes a harmonic). Found by the Abuse port's worker by
  reading this code after the same fault there.
  Source: `components/openttd/port/app/ottd_midi.c` `voice_pitch()`; tanmatsu-doom's
  `candidates/chocolate-doom/src/i_oplmusic.c:167,837`; the measurement in the changelog of 0.1.1.
  Badge: no. Belongs: port-game `references/audio.md` (OPL music).
- **`! grep -q text file` in a CI step is not a check.** The shell's `set -e` ignores the result of a
  command that starts with `!`, so the step goes on when the text is there. Write
  `if grep -q ...; then echo ...; exit 1; fi`, or a script, and run it once on a build that must fail.
  Source: `.github/workflows/build.yml` before 0.1.1; `tools/check-release.sh`; local proof in "The release
  check in CI". Badge: no. Belongs: tanmatsu `references/conventions/packaging.md` (CI) or port-game
  `references/release.md`.
- **An octave cannot be read from the long-term spectrum of a song; play one held note.** Two attempts to
  tell the fixed player from the old one by fitting a recording's spectrum to a PC render failed on the PC
  already (correlation 0.975 between the two renders; a shift fit chose +12 for a band-limited copy of the
  low one). One note 69 on a near-sine instrument (General MIDI 74, recorder) gives 440 Hz alone when
  right and 220 Hz with 660 Hz when an octave low: also a small speaker that drops 220 Hz still shows
  660 Hz and no 440 Hz.
  Source: `host/up-0.1.1/ref/pitch-of.py` and the renders there (not in git). Badge: no. Belongs:
  port-game `references/audio.md`, `references/playtest.md` (badge_listen).
