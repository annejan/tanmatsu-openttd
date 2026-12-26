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

1. **The licence, before any release.** See "The licence record" below. Nothing was decided.
2. **The port's own files carry `GPL-2.0-only`** (the engine's licence), and several of them follow files of
   tanmatsu-rct that are `GPL-3.0-or-later`: the plugin loader and its link tools (`components/openttd/plugin/`,
   `port/app/ottd_plugin.c`), the input task (`port/app/ottd_input.c`), the game task (`port/app/ottd_app.c`)
   and `main/main.c`. They were written again for this port, but after reading those files, and the method
   and some lines are the same. Both sets have one author, so the author can give them this licence: that
   needs the owner's word. `ottd_screen.c` was copied (it is `GPL-2.0-or-later`), `usb_mouse.c` and its header
   too (MIT), `ottd_font.h` too (CC0).
3. **The computer players: a build option, off by default.** `make build AI=1` gives a build with them; it
   ran on the badge (run 6). Two AIs in a new 128x128 game cost about 1.5 MB and the game stays fast; seven
   AIs in a 256x256 game of ten years leave 8 MB at the worst moment and take the game to a third of its
   speed, with a load of 49 s. There is no limit on an AI's memory in 1.0.5. To decide: ship with the AI
   and `max_no_competitors` at 1 or 2, or without. The AI scripts are other people's works with their own
   licences (PathZilla, AdmiralAI: from the game's content service); none is in this repository.
4. **Sound is written and not proven; no music.** The sound driver runs on the badge (44,100 frames a second
   go to the codec), and both on the PC and on the badge (run 6: loudest sample up to 10364 of 32767) the mixer
   gives samples for the button beep and the vehicles. The host's
   microphone heard no difference in run 5, at volume 50: a person must listen. The volume is fixed at 30 in
   `ottd_app.c`; the volume keys are not handled. The sound set on the card is a copy of OpenSFX 1.0.3 at
   11025 Hz and 8 bits (`tools/make-sfx.py`, 1.7 MB in place of 13 MB, because 1.0.5 reads a sound from the
   card each time it plays): OpenSFX 1.0.3 says CC BY-SA 3.0 (its `.obs` also names GPLv2 and CDDL 1.1 for
   parts; `readme.txt` has the list), so a release must ship the changed copy under that licence with a line
   on the change, or ship the original 13 MB. OpenMSX is GPL-2.0 and is MIDI, which needs a synthesizer that
   the engine does not have: the set NoMusic is on the card.
5. **The engine is a plugin on the card** because AppFS had 15 pages free and the whole game as one app needs
   about 36. With room in AppFS it could be one ordinary app (a CMake change, no code change).
6. The port kit submodule points at `c2030ba` of `~/Projects/tanmatsu-port-kit`; check that this commit is
   on GitHub before the repository is published.
7. **Keys, the pointer by keys and the USB mouse are not proven on the badge.** Nobody was at the badge: the
   script gave clicks and scancodes inside the engine, which does not pass the app's input task. The log of
   run 1 shows that the USB mouse was found ("Mouse layout: report id 1, 5 buttons").
8. **800x480 is the size in `openttd.cfg`.** Both sizes are in the game's own list (Game Options). At
   400x240 the toolbar loses buttons and the windows of 1.0.5 that are wider than 400 do not fit; at 800x480
   everything fits and only scrolling in a busy game is below full speed. To decide by eye.
9. **The text rows of some windows touch** (the finances window in `host/badge/run3/busy.png`): the letters
   of OpenGFX 0.4.7 are taller than the 10 pixels a row that 1.0.5 gives them. The PC reference build shows
   the same. An older OpenGFX of 2010 may fit; not tried.
10. **Start-up is 8 to 9 s and a new game or a load 7 to 13 s**, with the start screen's text on the panel
   and no progress. 40% of the start was waiting for the card.
11. A release build (`RELEASE=1`) has not been made or run; all runs were the debug build with a time limit.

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
