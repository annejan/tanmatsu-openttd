// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// From the badge's input events to the engine's (ottd_host.h). No task and no
// queue in here, so that the PC test build (pc/pc_host.c) runs the same code
// on the same bsp_input_event_t.
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "bsp/input.h"
#include "ottd_host.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int     move_x, move_y;  // of the mouse, not given to the engine yet
    uint8_t buttons;         // of the last event that was given
} ottd_mouse_sum_t;

// True: `out` goes to the engine. `volume_step` gets -5, 0 or 5: the volume
// keys stay in the app.
bool ottd_input_from_bsp(const bsp_input_event_t* in, ottd_input_t* out, int* volume_step);

// One report of the USB mouse. Movement alone waits (false) while `room` is
// false: the engine is busy, and one event with the sum is enough.
bool ottd_input_from_mouse(ottd_mouse_sum_t* sum, int dx, int dy, int wheel, uint8_t buttons, uint8_t changed,
                           bool room, ottd_input_t* out);

// A line of the test script to an event of the badge:
//   scan <hex>                    a scancode, with its release bit
//   nav <space_l|space_m|space_r|vol_up|vol_down> <0|1>
//   power
//   mouse <dx> <dy> <wheel> <buttons>      buttons: 1 left, 2 right, 4 middle
// Returns 1 for a BSP event in `event`, 2 for a mouse report in the four
// numbers, 0 for a line that it does not know.
int ottd_input_parse_test(const char* line, bsp_input_event_t* event, int* dx, int* dy, int* wheel, int* buttons);

#ifdef __cplusplus
}
#endif
