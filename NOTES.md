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
3. **The AI is left out** of this build (`OTTD_AI` in `components/openttd/CMakeLists.txt`): 0.43 MB of code,
   and in the scout seven AIs took 14 MB of heap with no limit. A game is then the player alone.
4. **No sound and no music yet**: the null drivers, the sets NoSound and NoMusic. OpenSFX 0.2.3 is under
   Creative Commons Sampling Plus 1.0, not a free-software licence; OpenMSX is GPL-2.0 and is MIDI, which
   needs a synthesizer that the engine does not have.
5. **The engine is a plugin on the card** because AppFS had 15 pages free and the whole game as one app needs
   about 36. With room in AppFS it could be one ordinary app (a CMake change, no code change).
6. The port kit submodule points at `c2030ba` of `~/Projects/tanmatsu-port-kit`; check that this commit is
   on GitHub before the repository is published.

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
