// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// OpenTTD on the Tanmatsu: what main/ and port/app share.
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OTTD_SD_MOUNT "/sd"
// The game's folder as the player sees it on the card.
// The player's folder. A test build can take another one (make build
// GAME_FOLDER=/openttd-test), so that a first start with no folder can be
// tested on a card that has a player's own games.
#ifndef OTTD_FOLDER
#define OTTD_FOLDER   "/openttd"
#endif
#define OTTD_GAME_DIR OTTD_SD_MOUNT OTTD_FOLDER
// The engine: too large for the room that AppFS has, so it is a file that
// the app loads into PSRAM (port/app/ottd_plugin.c).
#define OTTD_PLUGIN   OTTD_GAME_DIR "/openttd.plg"
// Where the app repository puts what came with the app: the engine and the
// game's data. An update of the app replaces this folder, so the game writes
// nothing there.
#define OTTD_STORE_DIR    OTTD_SD_MOUNT "/apps/com.annejan.openttd"
#define OTTD_PLUGIN_STORE OTTD_STORE_DIR "/openttd.plg"

// Shows a message and goes back to the launcher. Does not return.
typedef void (*ottd_fatal_fn)(const char* message);

// Starts the game on a task of its own and returns at once. The task loads
// the engine and runs it. The game's end, exit() and the power button lead
// to the launcher.
void ottd_tanmatsu_start(ottd_fatal_fn fatal);

// Back to the launcher from any task: stops picture, input and USB, closes
// the log. Does not return. When a step hangs, a timer restarts the badge
// after 10 s.
void ottd_tanmatsu_quit(void);

// The start and error screens (app/ottd_screen.c): text only, and not while
// the game shows pictures. Long lines are broken at 44 characters.
void ottd_screen_show(const char* message, const char* footer);
// The same with a bar: name can be NULL, percent is 0 to 100.
void ottd_screen_progress(const char* message, const char* name, unsigned percent);
// Gives the screen's memory back. The picture stays on the panel.
void ottd_screen_end(void);

#ifndef OTTD_RELEASE
// Debug builds, first thing in app_main(): a timer that goes back to the
// launcher after OTTD_GAME_DIR/autotest.txt's number of seconds (300 without
// the file), so that badgelink can reach a badge that nobody is at. A key or
// a mouse button ends the limit.
void ottd_autotest_guard(void);
void ottd_autotest_load(void);
#endif

#ifdef __cplusplus
}
#endif
