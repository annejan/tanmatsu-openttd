// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only

#include "ottd_input_map.h"
#include <stdio.h>
#include <string.h>

bool ottd_input_from_bsp(const bsp_input_event_t* in, ottd_input_t* out, int* volume_step) {
    *volume_step = 0;
    switch (in->type) {
        case INPUT_EVENT_TYPE_SCANCODE:
            out->kind = OTTD_IN_SCANCODE;
            out->code = in->args_scancode.scancode;
            return true;
        case INPUT_EVENT_TYPE_NAVIGATION:
            out->code = in->args_navigation.state;
            switch (in->args_navigation.key) {
                case BSP_INPUT_NAVIGATION_KEY_SPACE_L: out->kind = OTTD_IN_SPACE_L; return true;
                case BSP_INPUT_NAVIGATION_KEY_SPACE_M: out->kind = OTTD_IN_SPACE_M; return true;
                case BSP_INPUT_NAVIGATION_KEY_SPACE_R: out->kind = OTTD_IN_SPACE_R; return true;
                case BSP_INPUT_NAVIGATION_KEY_VOLUME_UP:
                    *volume_step = in->args_navigation.state ? 5 : 0;
                    return false;
                case BSP_INPUT_NAVIGATION_KEY_VOLUME_DOWN:
                    *volume_step = in->args_navigation.state ? -5 : 0;
                    return false;
                default: return false;
            }
        case INPUT_EVENT_TYPE_ACTION:
            out->kind = OTTD_IN_POWER;
            return in->args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON && in->args_action.state;
        default: return false;
    }
}

bool ottd_input_from_mouse(ottd_mouse_sum_t* sum, int dx, int dy, int wheel, uint8_t buttons, uint8_t changed,
                           bool room, ottd_input_t* out) {
    sum->move_x += dx;
    sum->move_y += dy;
    if (changed == 0 && wheel == 0 && buttons == sum->buttons && !room) {
        return false;
    }
    out->kind    = OTTD_IN_MOUSE;
    out->dx      = (int16_t)sum->move_x;
    out->dy      = (int16_t)sum->move_y;
    out->wheel   = (int8_t)wheel;
    out->buttons = sum->buttons = buttons;
    out->changed = changed;
    sum->move_x = sum->move_y = 0;
    return true;
}

int ottd_input_parse_test(const char* line, bsp_input_event_t* event, int* dx, int* dy, int* wheel, int* buttons) {
    char     name[16] = "";
    unsigned code     = 0;
    int      state    = 0;
    memset(event, 0, sizeof(*event));
    if (sscanf(line, "scan %x", &code) == 1) {
        event->type                   = INPUT_EVENT_TYPE_SCANCODE;
        event->args_scancode.scancode = (bsp_input_scancode_t)code;
        return 1;
    }
    if (sscanf(line, "nav %15s %d", name, &state) == 2) {
        static const struct {
            const char*                name;
            bsp_input_navigation_key_t key;
        } keys[] = {
            {"space_l", BSP_INPUT_NAVIGATION_KEY_SPACE_L},   {"space_m", BSP_INPUT_NAVIGATION_KEY_SPACE_M},
            {"space_r", BSP_INPUT_NAVIGATION_KEY_SPACE_R},   {"vol_up", BSP_INPUT_NAVIGATION_KEY_VOLUME_UP},
            {"vol_down", BSP_INPUT_NAVIGATION_KEY_VOLUME_DOWN},
        };
        for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
            if (strcmp(name, keys[i].name) == 0) {
                event->type                  = INPUT_EVENT_TYPE_NAVIGATION;
                event->args_navigation.key   = keys[i].key;
                event->args_navigation.state = state != 0;
                return 1;
            }
        }
        return 0;
    }
    if (strncmp(line, "power", 5) == 0) {
        event->type              = INPUT_EVENT_TYPE_ACTION;
        event->args_action.type  = BSP_INPUT_ACTION_TYPE_POWER_BUTTON;
        event->args_action.state = true;
        return 1;
    }
    if (sscanf(line, "mouse %d %d %d %d", dx, dy, wheel, buttons) == 4) {
        return 2;
    }
    return 0;
}
