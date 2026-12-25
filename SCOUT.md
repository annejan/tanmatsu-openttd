# Scout: OpenTTD (Transport Tycoon Deluxe) on the Tanmatsu

**Verdict: go, with cuts, and with the old release 1.0.5, not the current one.**
OpenTTD 1.0.5 (2010) is 1.99 MB as RV32 code without network play (measured), so it fits the 3.2 MB app
limit as an ordinary app, without a plugin. A new game holds 8.4 MB of heap on the PC, 4.2 MB of it a sprite
cache that works at 1 MB (measured). A game tick costs 0.07 to 4.0 million host instructions and a full
800x480 redraw 2.1 to 4.3 million (measured). The current release 16.0 would fit in memory too, but it is
6.9 MB of RV32 code and needs C++20, threads and lzma.

The cuts: no network play, no music in the first build, at most one or two AI companies with a memory cap,
a 2 MB sprite cache, the 800x480 picture at its own size (not 400x240 doubled), and the old OpenGFX 0.4.7.

Scouted 2026-12-25 on a PC only. Nothing ran on the badge, and no badge command was given. No port code
exists. Upstream `OpenTTD/OpenTTD` (GPL-2.0-only), cloned whole into `upstream/` (master `fadc162fbc`),
with work trees for the tags `16.0` (`c86acf0b05`, 2026-12-19), `1.0.5` (`8e75c44016`, 2010-11-20),
`1.3.3` (`ef30238d28`) and `1.10.3` (`baf5bf29fa`). Graphics, sound and music: OpenGFX, OpenSFX and OpenMSX
from `cdn.openttd.org`, in `data/` (not committed). No file of the original game was used.
Judged by `tanmatsu-skills` `port-game/references/choosing.md`.

Words used below: **read** = I read it in the code; **ran** = I ran it and give the output; **estimate** =
my estimate from those. Every number in a table is "ran" unless the column says estimate.

## Which version, and why (ran, read)

Four releases were built on the PC. The middle ones are worse than both ends:

| Release | Date | `.cpp` files, lines | x86-64 `size`: text | bss | RV32 `-Os` image (below) |
|---|---|---|---|---|---|
| 1.0.5 | 2010-11 | 351, 262,000 | 3,941,016 | 535,256 | 1.99 MB (no network), 2.16 MB (with) |
| 1.3.3 | 2013-11 | not counted | 5,159,698 | 1,490,256 | 2.56 MB (no network) |
| 1.10.3 | 2020-07 | 424, 351,000 | 6,188,161 (dedicated build) | **19,268,008** | not built |
| 16.0 | 2026-12 | 565, 478,000 | 14,327,113 | 2,373,144 | 6.90 MB (network in it) |

- **1.0.5 runs on the free sets alone** (ran; `upstream-1.0.5/readme.txt` section 4.1.1 offers OpenGFX,
  OpenSFX and OpenMSX in place of the original files). It is the last fix release of 1.0, of 2010-11-20.
  From memory, 1.0.0 was the first release that could do so; not checked.
- **The limits were raised in static tables first.** `NUM_OBJECTS` went from 256 to 64,000 in 1.4
  (`_object_specs`, 4.6 MB of `.bss` in 1.10.3) and the NewGRF text table was multiplied by 256 in 1.7
  (`_grf_text`, 12.6 MB). Both are still static in 12.2; in 16.0 they are on the heap. On the PC untouched
  `.bss` pages cost nothing; on the badge they are 19 MB of the 25. So 1.3.3 is the newest release with
  small tables, and 1.4 to about 13 are out. (ran: `nm -S --size-sort`; read: `git grep` over the tags)
- **1.0.5 still has its small-machine switches** (read, `upstream-1.0.5/config.lib`): `--os=PSP`, `WINCE`
  and `DOS` (PSP and WinCE were removed in 1.9, DOS in 1.10), `--without-threads` (`-DNO_THREADS`,
  `src/thread/thread_none.cpp`), `--disable-network`, and each library optional.
- **It has a driver interface of its own** (read): a video driver is 6 methods (`Start`, `Stop`,
  `MakeDirty`, `MainLoop`, `ChangeResolution`, `ToggleFullscreen`, `src/video/video_driver.hpp`), a sound
  driver is `Start` and `Stop` around the game's own mixer (`MxMixSamples`), a music driver is 4. SDL is
  used only in `video/sdl_v.cpp` (639 lines) and `sound/sdl_s.cpp` (52): 31 SDL functions in all. A port
  adds three small driver files and replaces `os/unix/unix.cpp` (314 lines). Nothing in the engine changes.
- 1.3.3 is the alternative when a newer game is wanted (game scripts, lzma saves, more NewGRF): 2.56 MB of
  RV32 code, which with ESP-IDF is over the app limit and needs the plugin method. Only its size was
  measured.
- 16.0 is not the choice: 6.9 MB of code before zlib, lzma and ESP-IDF (the plugin method of
  tanmatsu-rct could carry it), C++20 with `std::filesystem` in 14 files, `find_package(Threads REQUIRED)`,
  its title game and its saves are lzma, and a busy frame costs ten times more (below). Its heap is not the
  problem: 12 to 33 MB, close to 1.0.5.

## Measured numbers

Host: AMD Ryzen AI 7 PRO 350, GCC 16.2.1, valgrind 3.27.1, one core (`taskset -c 9`, `-j1`).
1.0.5: upstream's `configure` and `make`, `-O2`, with SDL, zlib, lzo, png; without freetype, fontconfig,
ICU, iconv. 16.0: CMake `RelWithDebInfo` (`-O2 -g`), without freetype, fontconfig, ICU, harfbuzz, curl,
fluidsynth, opusfile, soxr, OpenGL (`-DCMAKE_DISABLE_FIND_PACKAGE_<name>=ON`); the host has no lzma headers,
so no lzma. Both got one patch, in the null video driver only (`scout/patches/`): it draws with the 8bpp
blitter (`8bpp-optimized`) into a memory buffer and wraps a tick, a usual frame and a full redraw in three
functions that the tools can count. Run with `scout/run.sh`.

The games: a new game (temperate, 1950, no AI) run for 1,000 to 2,000 ticks; and a game run for ten game
years (270,100 ticks) with AI companies from the official content server (1.0.5: AdmiralAI, NoCAB, Convoy,
PathZilla, seven companies; 16.0: those and SimpleAI, AIAI, ChooChoo, OtviAI), saved, loaded again and
measured for 1,000 to 3,000 ticks more. A tick is 30 ms of game time (`sdl_v.cpp:501`); a game day is 74
ticks.

| Game after ten years | Companies | Vehicles | Stations | Towns | Save file (zlib) |
|---|---|---|---|---|---|
| 1.0.5, 64x64 | 7 | 108 | 43 | 2 | 29,902 bytes |
| 1.0.5, 256x256 | 7 | 940 | 143 | 24 | 214,398 bytes |
| 16.0, 64x64 | 7 | 290 | 91 | 5 | 75,180 bytes |
| 16.0, 256x256 | 7 | 1,426 | 245 | 26 | 308,360 bytes |

### Heap (ran: massif; `scout/massif_sites.py`)

PC figures, 64-bit. Each includes the sprite cache and the scout's own screen buffer of 4 bytes a pixel
(1,536,000 bytes; an 8-bit 800x480 picture is 384,000).

| Game | Heap in play | Heap peak | Peak RSS of the whole ten-year run |
|---|---|---|---|
| 1.0.5, new, 64x64 | 8.2 MB | 8.2 MB | |
| 1.0.5, new, 256x256 | 8.3 MB | 8.4 MB | 18 MB (500 ticks) |
| 1.0.5, ten years, 64x64, 7 AI | 19.2 MB | 24.1 MB | 31 MB |
| 1.0.5, ten years, 256x256, 7 AI | 22.4 to 24.2 MB | 30.6 MB | 66 MB |
| 16.0, new, 64x64 | 11.2 to 12.0 MB | 12.0 MB | |
| 16.0, new, 256x256 | 12.6 MB | 12.6 MB | |
| 16.0, ten years, 64x64, 7 to 8 AI | 25.7 MB | 27.0 MB | 46 MB |
| 16.0, ten years, 256x256, 7 to 8 AI | 28 to 30.5 MB | 32.6 MB | 70 MB |

What holds it, 1.0.5, 256x256 after ten years, one snapshot in play (24,218,220 bytes):

| Bytes | What | Can it shrink |
|---|---|---|
| 13,966,694 | Squirrel virtual machines of the 7 AI companies (function prototypes 3.2 MB, classes 3.5 MB, tables, strings) | Yes: it is zero without AI. About 2 MB for each AI on the PC, where a Squirrel value is 16 bytes (`_SQ64`); 8 on RV32. |
| 4,456,448 | sprite cache: one 4 MB block (`spritecache.cpp:564`, setting `sprite_cache_size`, 1 to 64) and its index | Yes: after 3,000 ticks and two views 633,288 bytes of it were in use, and the redraw cost was the same with 1, 2 and 4 MB. |
| 1,536,000 | the scout's screen buffer | 384,000 at 8 bits |
| 664,280 | pools: vehicles, stations, towns, orders, cargo packets | No; it follows the game. 940 vehicles here. |
| 524,288 | the map: 8 bytes a tile (`map.cpp:61`); 65,536 more for the second array | No. 64x64 is 36,864 bytes; 512x512 would be 2.4 MB. |
| 475,048 | sound samples being played, read from `opensfx.cat` for each play (`sound.cpp:119`), at most 8 channels; 1.8 MB seen in the 64x64 game | The 13 MB sound file stays on the card. |
| 335,872 | pathfinder tables at rest | |
| 2,259,590 | the rest: language pack 0.1 MB, chat box buffer 0.2 MB, sites under massif's threshold | |

Two things come on top:
- **The train pathfinder takes 6.4 MB for each search and gives it back** (`CNodeList_HashTableT`, one
  4.2 MB node block, a 1.6 MB heap, a 0.5 MB hash; `yapf_rail.cpp:519`). That is the 30.6 MB peak. The node
  is smaller on RV32; not measured.
- **The AI memory has no limit in 1.0.5** (read: no such setting; 16.0 has `script_max_memory_megabytes`,
  default 1024). The peak RSS of the ten-year run was 66 MB where the heap in play at its end was 24 MB.
  Which AI took it was not looked at; everything else in the massif runs is small, so I take it for the AI
  (estimate).

Without AI, with a 2 MB cache and an 8-bit picture, the late 256x256 game is about **6.7 MB** in play
(4.3 MB game state, 2.1 MB cache and index, 0.4 MB picture) and about 13 MB while a train looks for a path
(estimate from the table; 64-bit sizes, so RV32 is lower).

### CPU (ran: callgrind; `scout/cg_costs.py`)

Million host instructions. "Usual frame" is what the game draws after one tick: only the parts that
changed. "Full redraw" is the whole 800x480 screen, toolbar, status bar and the finances window that the
game opens itself each new year included. The view is on the largest town.

| Game | A tick | of it AI | A usual frame | A full redraw | Frame at 400x240 | Redraw at 400x240 |
|---|---|---|---|---|---|---|
| 1.0.5, new, 64x64 | 0.068 | 0 | 0.073 | 2.10 | | |
| 1.0.5, new, 256x256 | 0.126 | 0 | 0.068 | 3.22 | | |
| 1.0.5, ten years, 64x64 | 2.715 | 1.979 | 0.530 | 3.52 | 0.244 | 0.91 |
| 1.0.5, ten years, 256x256 | 3.993 | 2.195 | 0.964 | 4.31 | 0.477 | 1.25 |
| 16.0, new, 64x64 | 0.343 | 0 | 0.615 | 3.07 | | |
| 16.0, new, 256x256 | 0.565 | 0 | 0.324 | 3.43 | | |
| 16.0, ten years, 64x64 | 3.910 | 1.157 | **10.646** | 6.63 | 0.356 | 0.64 |
| 16.0, ten years, 256x256 | 4.531 | 1.998 | 0.922 | 5.21 | 0.273 | 0.91 |

- Each AI may run 10,000 Squirrel operations a tick (`ai_max_opcode_till_suspend`); seven of them are half
  of a late tick. Without AI the 256x256 tick is 1.8 M, of which the vehicles are 1.1 M.
- The 10.6 M frame is real: the saved view of that game is a town centre with queues of trams. Dozens of
  moving vehicles make the dirty rectangles overlap, and the frame costs more than one clean full redraw.
  1.0.5 was not caught in such a view; expect the same kind of worst case there.
- Start-up to the first tick: 520 to 740 M in 1.0.5, 630 to 690 M in 16.0, with a new world or a loaded
  save. Host time of a start with a loaded 256x256 save: 0.07 s.
- Host time, 10,000 ticks of the ten-year games: 1.0.5 0.36 ms a tick and 0.11 ms more with the frame
  (256x256), 0.49 and 0.08 (64x64); 16.0 0.46 and 0.03 (256x256), 0.17 and 0.56 (64x64).

### Estimate for the P4 (estimate; nothing ran on the badge)

Two ways, and they do not agree:
- **By instructions**: one core at 360 MHz gives about 100 to 180 million host instructions' worth a second
  when the data is in PSRAM (the figure the tanmatsu-rct scout used; 0.3 to 0.5 instructions a cycle).
- **By time**: the same PC ran Hexen II 21 times faster than the badge (`choosing.md`).

| Case, 1.0.5 at 800x480 | Instructions | By instructions | By time (x21) |
|---|---|---|---|
| New game, a tick and its frame | 0.2 M | 1 to 2 ms | under 1 ms |
| Late 256x256 game without AI, a tick and its frame | 2.8 M | 15 to 28 ms | about 5 ms |
| The same with 7 AI | 5.0 M | 28 to 50 ms | about 10 ms |
| A full redraw (a scroll, a window moved) | 4.3 M | 24 to 43 ms | about 8 ms |
| Start-up, CPU only | 520 to 740 M | 3 to 7 s | about 1.5 s |

A tick has 30 ms. So a new and a middle game run at full speed by both ways. A late game on a 256x256 map
is between a third of a core and a little slower than real time, and seven AI companies are not affordable
by the first way. The palette step and the present (6 to 16 ms a frame in the sibling ports, `display.md`)
come on top and can run on the second core. The game has fast forward; that will be modest. The first badge
build must measure this: it is the largest unknown.

### Code size (ran: `scout/rv32-objects.sh`)

RV32 objects with `riscv32-esp-elf-g++` 15.2.0, `-Os`, rv32imafc/ilp32f, `-ffunction-sections`, then one
trial link with `--gc-sections,-e,main,--unresolved-symbols=ignore-all` and libstdc++ linked in. zlib's
headers are borrowed from the host; the socket API is a stub header (`scout/rv32-stubs`); `int32_t` is
forced to `int`. No zlib, no SDL, no ESP-IDF in it.

| Build | Files | `.text` | `.rodata` | unwind tables | **Flash image** | `.data` | `.bss` |
|---|---|---|---|---|---|---|---|
| 1.0.5, AI, no network | 319 of 320 | 1,282,554 | 366,888 | 340,770 | **1,990,212** | 47,336 | 345,532 |
| 1.0.5, no AI, no network | 313 of 320 | 997,224 | 330,888 | 233,878 | **1,561,990** | 45,268 | 342,204 |
| 1.0.5, AI and network | 320 of 320 | 1,392,548 | 392,030 | 370,910 | **2,155,488** | 49,260 | 356,584 |
| 1.3.3, no network | 370 of 370 | 1,692,876 | 436,440 | 430,138 | **2,559,454** | 43,556 | 856,356 |
| 16.0 (network cannot be left out) | 499 of 501 | 4,597,042 | 1,045,028 | 1,258,125 | **6,900,195** | 57,956 | 1,686,164 |

- The app limit is 3,200 KB. The app of tanmatsu-rct, which is ESP-IDF, the port kit and a loader, is
  887,408 bytes. 1.0.5 with AI and without network is then about 2.9 MB with zlib (estimate): it fits as one
  app, with little room. Without AI it is about 2.5 MB. If it does not fit, the AI (0.43 MB) is the part to
  move into a plugin.
- `.data` is 47 KB: no problem for the internal RAM (330 KB free at start). `.bss` can go to PSRAM.
- **1.0.5 compiles with `int32_t` as `long`** (ran: all 320 files with `-fsyntax-only` and no override, 0
  failures). It has its own `int32` and `uint32` types. Not counted for 16.0.
- The failed files are `os/unix/crashlog_unix.cpp` (1.0.5), the 7 AI files when the AI is off, and two
  `os/unix` files in 16.0. A port replaces them.

## C++ features, threads and libraries (read; counts ran with grep)

| Feature | 1.0.5 | 16.0 |
|---|---|---|
| Standard | C++98 with GNU extensions; built here as `gnu++98 -fpermissive` | C++20 |
| Exceptions | `throw` in 22 files: Squirrel, the AI (`AI_VMSuspend`, `AI_FatalError`), the savegame loader, NewGRF. Needed. | 34 files, and 12 in bundled libraries |
| `setjmp` | savegame loader, PNG reader | |
| RTTI | `dynamic_cast` in 12 files, all windows and widgets; no `typeid` | 25 files, `typeid` in 2 |
| `thread_local` | none | 1 (`debug.h`), 20 bytes of `.tbss` |
| Threads | 7 `ThreadObject::New` sites: world generation, the save, SDL drawing, 4 network. Each goes on without a thread when `New` fails, and `--without-threads` builds `thread_none.cpp`, where it always fails. The AI does not use threads. | `std::thread`: game loop, link graph job, save, network, HTTP. `std::mutex` and friends in 24 files. CMake demands threads. |
| `std::filesystem` | none | 14 files |
| `double` | 16 files: terrain generator, console, GUI text. None in the tick or the blitter that I saw; not profiled one by one. | 35 files |
| 64-bit money | `OverflowSafeInt64`: software on RV32, not in a hot loop | same |

Since 1.0.5 can be one ordinary app, the plugin problems (no thread-local storage, exception tables,
`errno`) do not arise. They would for 1.3.3 and 16.0, and tanmatsu-rct has solved them for a C++ engine.

| Library | 1.0.5 | Can it go |
|---|---|---|
| zlib | the save format (`zlib` is the default; `lzo` and `none` exist), the title game `opntitle.dat` | No. Small. |
| lzo2 | old saves only | Yes |
| lzma | not used before 1.1 | n/a. In 16.0 the title game and the default save need it ("Loader for 'lzma' is not available", ran). |
| libpng | screenshots, heightmaps, 32-bit sprites | Yes: the OpenGFX files are 8-bit GRF, not PNG |
| freetype, fontconfig | TrueType fonts in place of the sprite font | Yes (ran without) |
| ICU | right-to-left text, sorting | Yes (ran without) |
| iconv | macOS only | Yes |
| SDL, Allegro | video, sound, keyboard, mouse | Replaced by three port drivers |
| MIDI player | the music drivers only hand a `.mid` file name to the system (extmidi, timidity, Allegro, Windows) | There is no synthesizer in the tree. Music is off until the port brings one. |
| Squirrel, md5 | bundled in `src/3rdparty` | Squirrel goes with the AI |

## The interface at 800x480 and at 400x240 (ran: window sizes printed by the scout patch)

The game's own default is 640x480 (`table/settings.h:258`), so 800x480 is more than it asks. The sprite
font is 10 pixels high, the small one 6, the large one 18 (`fontcache.cpp:1062`). The toolbar is 640x23
(22 in 16.0) and the status bar 640x12.

Smallest size of each window in 1.0.5, with the sprite font:

| Window | Smallest | Fits 800x480 | Fits 400x240 |
|---|---|---|---|
| Game options | 362x436 | yes, with 9 lines to spare between the bars | no |
| Operating profit graph | 576x206 | yes | no |
| Industry list | 492x38 | yes | no |
| Road vehicle list | 461x142 | yes | no |
| Finances | 458x216 | yes | no |
| World generation | 444x266 | yes | no |
| Company | 353x175 | yes | yes |
| Station list | 358x90 | yes | yes |
| Small map | 350x216 | yes | no (205 lines between the bars) |
| Build train | 240x194 | yes | yes |
| Town list | 210x204 | yes | yes |
| Fund industry | 174x128 | yes | yes |
| Save game | 112x181 | yes | yes |

16.0 is alike: game options 423x367, graph 660x250, world generation 477x298.

- **800x480 at its own size works unchanged.** I looked at the pictures: toolbar, status bar, town names,
  the finances and the game options windows are complete (`host/win/sheet_105_windows.png`,
  `host/cg/sheet_y10.png`; not committed).
- **400x240 doubled does not.** The toolbar folds to half its buttons with a switch button (upstream's own
  narrow mode), but six of the thirteen windows are wider or higher than the screen and are cut off.
  Making it work means changing window layouts: not platform glue.
- So the port draws 800x480 in 8 bits and has no cheaper mode to fall back to. A 10-pixel font on that
  panel is small; whether it reads well is for the human to say on the first build.
- The game needs a pointer. A USB mouse fits; a cursor moved from the keyboard has to be written.

## Data files, load time and saves (ran: strace)

| File | Size on the card | Read at a start with a save loaded |
|---|---|---|
| `opensfx.cat` (OpenSFX 0.2.3) | 13.1 MB | 27.5 MB: read twice whole |
| `ogfx1_base.grf` (OpenGFX 0.3.3) | 2.6 MB | 15.5 MB in 3,790 reads, 3,404 seeks |
| `ogfxe_extra.grf` | 0.8 MB | 9.6 MB |
| the three other climates and the logos | 1.6 MB | 3.8 MB |
| `openttdd.grf`, `openttdw.grf` (in the source tree) | 0.6 MB | 2.9 MB |
| OpenMSX, 30 `.mid` files | 0.8 MB | 1.5 MB |
| AI scripts and libraries (11 tar files) | 2.3 MB | 4.5 MB |
| `english.lng` | 0.1 MB | 0.1 MB |
| the save | 0.2 MB | 0.2 MB |
| **Sum** | about 22 MB | **66.4 MB** |

- 1.0.5 makes an MD5 sum of every file of every base set it finds, at each start, and reads the sprite
  files again to index them. On the badge, through stdio (about 2.8 MB/s, `storage-memory.md`), 66 MB is
  about 24 s. With the MD5 check wrapped away and no AI it is about 14 MB: 5 s (estimate).
- The file layer reads 512 bytes at a time (`fileio.cpp:37`) and loads a sprite from the GRF when it is
  first drawn. Each miss is a seek on the card in the middle of a draw. The six GRF files of one climate
  are about 4.5 MB: holding them in PSRAM removes the seeks (estimate; not tried).
- A save is 30 KB (64x64) to 214 KB (256x256, ten years), zlib. Saving did not raise the heap peak (ran:
  massif with a save at the end; the buffers are 128 KB blocks).
- **1.0.5 needs old data.** With OpenGFX 8.0 it crashes at the start; OpenGFX 0.4.7 and 0.3.3
  load and draw; OpenSFX 1.0.3 and 0.2.3 both load. All are on the official download site under
  `opengfx-releases/` and `opensfx-releases/`. (ran)
- All three sets are free (GPL-2.0, CC Sampling Plus 1.0 for the sounds) and could come along in the app
  package as `assets`; check the sound licence with the human first.

## Against `choosing.md`

| Check | Result |
|---|---|
| Code bases | The original game has no source. OpenTTD is the reimplementation; its releases are the choice. |
| Port to a small machine | In the 1.0.5 tree itself: PSP (333 MHz, 32 MB), WinCE, DOS. Outside it I remember a Nintendo DS and an Android port; not checked today. |
| Software renderer, in use | Yes: the 8-bit blitters are the original ones; `8bpp-optimized` is what the scout ran. |
| Platform calls | 31 SDL functions, in two driver files. |
| Original minimum hardware | Transport Tycoon Deluxe (1995): a 486 with 8 MB, 640x480 in 8 bits. From memory, not checked today. |
| "A modern rewrite with raised limits" | Yes for 1.4 to 13 (19 MB of static tables). No for 1.0.5. 16.0 is big in code, not in memory. |
| "A cache sized from the data" | No: the sprite cache has a fixed size and evicts. |
| "A loader that reads a whole file" | No: sprites and sounds are read one at a time. |
| Static tables with start values | 47 KB. No problem. |
| App image | 1.99 MB plus ESP-IDF: fits. |
| Saves | The engine saves and loads itself. |
| Licence | **GPL-2.0-only** ("version 2", no "or later", in every file header). See the risks. |
| Game data | Free, from the official site; an old release of it. |
| 8-bit paletted output | Yes. Palette animation (water, lights) is a palette change, which the PPA colour table does for free. |

## The three biggest risks

1. **Speed in a late game, and the speed of a frame at 800x480.** The two estimates differ by a factor of
   3 to 5. A busy town cost 10.6 M instructions a frame in 16.0: at 33 frames a second that is 350 M a
   second, two to three times what one core gives by the slow estimate. And there is no smaller picture to
   fall back to, because the windows do not fit 400x240. The port's loop may draw fewer frames than ticks.
   The first badge build settles it.
2. **The licence.** OpenTTD is GPL-2.0-only. The sibling ports' files that are GPL-3.0-or-later (shims,
   some crash records) cannot be copied in, nor Apache-2.0 files such as the patched PPA driver; the port
   kit is MIT and can. ESP-IDF itself is Apache-2.0, and whether a GPL-2.0-only program may be given away
   linked to it is a question for the human, before any release. It does not stop a build for the owner's
   own badge.
3. **A 2010 C++ code base on a 2025 compiler, and the AI.** The PC build of 1.0.5 crashed in
   `Window::ReInit` until `-fno-lifetime-dse` was added (GCC removes the store a destructor makes, and the
   window list relies on it; `-flifetime-dse=1` was not enough). The badge compiler is GCC 15: expect
   more of that kind, and keep the PC build with the same flags as the reference. The AI is the other
   half: its memory has no cap in 1.0.5 (66 MB peak RSS on the PC), it is half of a late tick, the AI
   scripts come from the content server, and the old AIs that 1.0.5 can run are few.

Smaller ones: no music without a synthesizer (and one with a licence that goes with GPL-2.0-only); the
6.4 MB that the train pathfinder takes and frees at each search; the 10-pixel font; a mouse is needed.

## The first week's plan

1. Day 1: get the human's yes on 1.0.5, on "no AI, no music, no network in the first build", and on the
   licence question. Repository from tanmatsu-port-kit (MIT) plus the scaffold of the closest sibling whose
   files are not GPL-3 (check each file). `upstream` as a submodule at tag `1.0.5`, unchanged.
2. Day 1 to 2: PC reference build with the badge's choices: `--without-threads --disable-network`, zlib
   only, `-fno-lifetime-dse -fno-delete-null-pointer-checks`, and the port's video driver first written
   against a plain memory buffer (the scout patch is that driver in small). Compare its pictures with the
   SDL build.
3. Day 2 to 3: the three drivers for the badge: video (8-bit 800x480 buffer, `MakeDirty` rectangles to the
   PPA colour table path of `display.md`, the game loop of `sdl_v.cpp` with its 30 ms tick), sound (the
   mixer callback to I2S at 11025 or 22050 Hz), a null music driver; `os` file for paths on the card;
   keyboard and USB mouse to `HandleKeypress` and the cursor variables. The eyes of rule 2: SD log, crash
   record, heartbeat with free PSRAM, "data not found" screen.
4. Day 3: first boot with a new 64x64 game, sprite cache 2 MB. Measure at once: ms a tick, ms a frame, ms
   a full redraw, free PSRAM, start-up time. These replace the estimates above.
5. Day 4: the start-up (wrap the MD5 check, read buffers aligned and larger than 512 bytes, perhaps the
   GRF files in PSRAM), `.bss` to PSRAM, a 256x256 game, save and load on the card.
6. Day 5: a human plays an hour. Then decide with the numbers: AI (one company, with a wrapped allocator
   as the cap and fewer operations a tick), music (which synthesizer), the cursor from the keyboard, the
   map size limit to offer (256x256, or 512x512 at 2.4 MB of map).

## What was not verified

- Nothing on the badge. Every P4 figure is an estimate, and the two ways to estimate differ.
- A game that a person played. The AI companies built the ten-year games; a human builds denser rail.
- The worst frame in 1.0.5 (a busy town in view), scrolling, and the cost of opening windows.
- The RV32 sizes of the heap items (pointers and Squirrel values are half the size), the pathfinder node,
  and the size of zlib and ESP-IDF on top of the 1.99 MB.
- Sound and music: the mixer was built but never heard; no synthesizer was looked for.
- Maps over 256x256, the other climates, NewGRF sets, scenarios, old saves.
- 1.3.3 beyond its size: it was not run. 1.1 and 1.2 were not built.
- Which AI made the 66 MB peak, and whether one AI stays within a few MB.
- The original game's minimum hardware and the other small ports are from memory.

## Files

- `scout/run.sh`: runs a patched build headless on one core.
- `scout/patches/`: the null video driver patch for 1.0.5 and 16.0 (measuring hooks, not port code), and
  the one-line change that lets 1.0.5's `configure` accept GCC 16.
- `scout/massif_sites.py`, `scout/cg_costs.py`: read massif and callgrind files.
- `scout/rv32-objects.sh`, `scout/rv32-stubs/`: the RV32 object build and trial link.
- Not committed: `upstream*/` (clone and work trees), `data/` (the downloaded sets), `host/` (builds,
  saves in `host/saves`, massif files in `host/m`, callgrind files and pictures in `host/cg`, window
  pictures in `host/win`, RV32 objects in `host/rv32-*`).

To repeat a measurement (after the builds of "Measured numbers"):

```
cd ~/Projects/tanmatsu-openttd
SCOUT_TOWN=1 SCOUT_REDRAW=5 scout/run.sh 105 cfg8 1000 800x480 \
    valgrind --tool=callgrind --callgrind-out-file=$PWD/host/cg/x.out -- -g $PWD/host/saves/v105_m8_y10.sav
python3 scout/cg_costs.py 1000 5 host/cg/x.out
taskset -c 9 scout/rv32-objects.sh 105
```
