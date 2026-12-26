// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// What the files of port/app share.
#pragma once

#include "ottd_host.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void ottd_input_start(void);
void ottd_input_stop(void);

// Back to the launcher on a task of its own (the power button's second press).
void ottd_leave_now(void);
// A key or a mouse button: a person plays, no time limit (ottd_app.c).
void ottd_autotest_person(void);
// The volume keys: a step of the speaker's volume, kept for the next start.
void ottd_volume_step(int step);

// Loads the engine from `path` into the plugin area and runs its
// constructors. On failure: false, with a text for the player in `error`.
bool ottd_plugin_load(const char* path, char* error, size_t error_size);
// Runs the loaded engine until the game ends; its return value.
int  ottd_plugin_run(void);

// Pictures since the last call, and the time the app spent on them.
typedef struct {
    uint32_t pictures;
    uint32_t pixels;      // pixels that were turned into the panel's colours, all pictures
    uint32_t recolours;   // pictures in which the pixels of changed colours were written
    uint32_t convert_us;  // 8 bits to the panel's colours, all pictures
    uint32_t wait_us;     // waiting for the panel to let go of a picture
} ottd_video_stats_t;
void ottd_video_take_stats(ottd_video_stats_t* out);
void ottd_video_stop(void);
