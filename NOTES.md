# Notes: OpenTTD on the Tanmatsu

A PC-only scout of 2026-12-25. The result is in `SCOUT.md`. No port exists yet.

## The human's answers

- The owner approved this scout and was away while it ran (the coordinator's brief, 2026-12-25).
- Open, to ask before a port starts: yes or no on OpenTTD 1.0.5; "no AI, no music, no network in the first
  build"; the licence question (GPL-2.0-only against Apache-2.0 ESP-IDF and the GPL-3 sibling files) before
  any release; whether a USB mouse is acceptable as the pointer.

## Decisions

- Recommended version: tag `1.0.5`, unchanged, as a submodule. Reasons and numbers: `SCOUT.md`.
- Game data for 1.0.5: OpenGFX 0.4.7 (or 0.3.3), OpenSFX 0.2.3 or 1.0.3, OpenMSX 0.3.1, from
  `cdn.openttd.org`. OpenGFX 8.0 does not work with 1.0.5.
- Local commits only; no remote.

## The badge protocol

Nothing was sent to the badge. No badgelink command, no claim.

## Build list

| Build | What | Result |
|---|---|---|
| PC, 16.0 | CMake `RelWithDebInfo`, one core, 23 minutes; null video driver patched | runs; text 14.3 MB |
| PC, 1.0.5 | `configure` and `make`, one core, 2 minutes; needs `scout/patches/1.0.5-config-gcc-version.patch`, `-std=gnu++98 -fpermissive -fno-lifetime-dse -fno-delete-null-pointer-checks` and five forced C headers | runs; text 3.9 MB |
| PC, 1.3.3 | as 1.0.5 | built for its size only: text 5.2 MB, bss 1.5 MB |
| PC, 1.10.3 | dedicated build, `-fpermissive -fno-lifetime-dse` | built for its size only: bss 19.3 MB |
| RV32 objects | `scout/rv32-objects.sh` for 1.0.5 (80 s), 1.3.3, 16.0 (about 15 minutes) | sizes in `SCOUT.md` |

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
