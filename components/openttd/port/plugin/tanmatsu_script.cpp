// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// A test with nobody at the badge. The file script.txt in the game's folder
// is read at the start and removed; its lines are done one after the other:
//
//   wait <ms>            wait
//   ticks <n>            wait for n game ticks
//   console <command>    a command of the game's console: "newgame 1",
//                        "set map_x 6", "save name", "load name", ...
//   shot <name>          the picture on the panel to shots/<name>
//   stats <label>        a log line: ticks and their times since the last one
//   move <x> <y>         the pointer
//   click <x> <y>        a click of the left button; rclick: the right one
//   scancode <hex>       a key of the keyboard, as the badge sends it; goes to the engine directly
//   bsp <event>          an event of the badge that goes through the app's input task:
//                        scan <hex>, nav <space_l|space_m|space_r|vol_up|vol_down> <0|1>,
//                        power, mouse <dx> <dy> <wheel> <buttons>
//   music <file>         play this MIDI file of the game's folder through the music synthesizer
//   tone <Hz>            a test tone over the game's sound; 0 ends it
//   fast <0|1>           fast forward
//   size <w> <h>         another size of the picture
//   log <text>           a line in the log
//   quit                 leave the game, as the game's own Exit does
//
// The engine's own file, so the same script runs on a PC (host/pc).

#include "stdafx.h"
#include "openttd.h"
#include "debug.h"
#include "gfx_func.h"
#include "console_func.h"
#include "window_func.h"
#include "core/alloc_func.hpp"
#include "company_base.h"
#include "vehicle_base.h"
#include "ottd_host.h"
#include "tanmatsu_script.h"

#include <stdarg.h>


static char *_script;        ///< The whole file; NULL: no script
static char *_next;          ///< The next line
static int64 _wait_until;    ///< Wait for this time, in microseconds
static uint _wait_ticks;     ///< Wait for this many game ticks
static int _release_button = -1;  ///< A click's button that is still down
static bool _fast;

static uint _ticks, _tick_us, _draw_us, _tick_max, _draw_max;
static int64 _stats_at;

static void CDECL Log(const char *format, ...)
{
	char line[400];
	va_list va;
	va_start(va, format);
	vsnprintf(line, sizeof(line), format, va);
	va_end(va);
	ottd_host_log(line);
}

void TanmatsuScriptLoad()
{
#ifdef OTTD_RELEASE
	return; // a release build has no test script
#endif
	char path[MAX_PATH];
	snprintf(path, sizeof(path), "%s/script.txt", ottd_host_dir());
	FILE *f = fopen(path, "rb");
	if (f == NULL) return;
	_script = CallocT<char>(16384);
	size_t n = fread(_script, 1, 16383, f);
	fclose(f);
	unlink(path);
	_next = _script;
	_stats_at = ottd_host_time_us();
	Log("script: %u bytes", (uint)n);
}

void TanmatsuScriptTick(uint tick_us, uint draw_us)
{
	_ticks++;
	_tick_us += tick_us;
	_draw_us += draw_us;
	if (tick_us > _tick_max) _tick_max = tick_us;
	if (draw_us > _draw_max) _draw_max = draw_us;
	if (_wait_ticks > 0) _wait_ticks--;
}

bool TanmatsuScriptFast()
{
	return _fast;
}

extern uint _not_drawn; // tanmatsu_v.cpp

static void Stats(const char *label)
{
	int64 now = ottd_host_time_us();
	uint ms = (uint)((now - _stats_at) / 1000);
	uint n = _ticks != 0 ? _ticks : 1;
	unsigned psram, block, internal;
	ottd_host_memory(&psram, &block, &internal);
	Log("script stats %s: %u ticks in %u ms; a tick: game %u us (longest %u), drawing %u us (longest %u); "
		"free: PSRAM %u (block %u), internal %u; picture %dx%d; %u companies, %u vehicles; %u ticks not drawn",
		label, _ticks, ms, _tick_us / n, _tick_max, _draw_us / n, _draw_max, psram, block, internal,
		_screen.width, _screen.height, (uint)Company::GetNumItems(), (uint)Vehicle::GetNumItems(), _not_drawn);
	_not_drawn = 0;
	_ticks = _tick_us = _draw_us = _tick_max = _draw_max = 0;
	_stats_at = now;
}

static void Command(char *line)
{
	char *arg = strchr(line, ' ');
	if (arg != NULL) {
		*arg++ = '\0';
		while (*arg == ' ') arg++;
	} else {
		arg = line + strlen(line);
	}
	int a = 0, b = 0;
	sscanf(arg, "%d %d", &a, &b);

	if (strcmp(line, "wait") == 0) {
		_wait_until = ottd_host_time_us() + (int64)a * 1000;
	} else if (strcmp(line, "ticks") == 0) {
		_wait_ticks = a;
	} else if (strcmp(line, "console") == 0) {
		Log("script: console %s", arg);
		IConsoleCmdExec(arg);
	} else if (strcmp(line, "shot") == 0) {
		TanmatsuPresentAll();
		bool ok = ottd_host_shot(arg);
		Log("script: shot %s %s", arg, ok ? "written" : "FAILED");
	} else if (strcmp(line, "stats") == 0) {
		Stats(arg);
	} else if (strcmp(line, "move") == 0) {
		TanmatsuPointerTo(a, b);
	} else if (strcmp(line, "click") == 0 || strcmp(line, "rclick") == 0) {
		TanmatsuPointerTo(a, b);
		_release_button = line[0] == 'r' ? 1 : 0;
		TanmatsuButton(_release_button, true);
		_wait_ticks = 2;
	} else if (strcmp(line, "bsp") == 0) {
		if (!ottd_host_test_input(arg)) Log("script: bsp %s FAILED", arg);
	} else if (strcmp(line, "music") == 0) {
		char path[MAX_PATH];
		snprintf(path, sizeof(path), "%s/%s", ottd_host_dir(), arg);
		if (!ottd_host_music_play(path)) Log("script: music %s FAILED", arg);
	} else if (strcmp(line, "tone") == 0) {
		ottd_host_test_tone(a);
	} else if (strcmp(line, "scancode") == 0) {
		TanmatsuScancode((uint32)strtoul(arg, NULL, 16));
	} else if (strcmp(line, "fast") == 0) {
		_fast = a != 0;
	} else if (strcmp(line, "size") == 0) {
		bool ok = ChangeResInGame(a, b);
		Log("script: size %dx%d %s", a, b, ok ? "set" : "FAILED");
	} else if (strcmp(line, "log") == 0) {
		Log("script: %s", arg);
	} else if (strcmp(line, "quit") == 0) {
		Log("script: quit");
		_exit_game = true;
	} else if (line[0] != '\0' && line[0] != '#') {
		Log("script: unknown line '%s'", line);
	}
}

void TanmatsuScriptStep()
{
	if (_next == NULL) return;
	if (_wait_ticks > 0 || ottd_host_time_us() < _wait_until) return;
	if (_release_button >= 0) {
		TanmatsuButton(_release_button, false);
		_release_button = -1;
		return;
	}
	if (*_next == '\0') {
		Log("script: done");
		free(_script);
		_script = _next = NULL;
		return;
	}
	char *line = _next;
	char *end = strchr(line, '\n');
	if (end != NULL) {
		*end = '\0';
		_next = end + 1;
	} else {
		_next = line + strlen(line);
	}
	size_t len = strlen(line);
	if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';
	Command(line);
}
