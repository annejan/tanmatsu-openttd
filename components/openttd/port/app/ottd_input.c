// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// Input for the engine: a task takes the badge's keys from the BSP's queue
// and the USB mouse from the HID host (usb_mouse.c), and puts both in one
// queue that the engine empties with ottd_host_input(). A USB keyboard's
// keys come through the BSP's queue, as the built-in one's.

#include "bsp/input.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "ottd_app.h"
#include "ottd_host.h"
#include "usb_mouse.h"

static const char TAG[] = "ottd-input";

#define PLACES 256
static QueueHandle_t         events;
static volatile TaskHandle_t task;
static volatile bool         stopping, lost;

static void put(const ottd_input_t* event) {
    if (xQueueSend(events, event, 0) != pdTRUE) {
        lost = true;
    }
}

static bool from_bsp(const bsp_input_event_t* in, ottd_input_t* out) {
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
                default: return false;
            }
        case INPUT_EVENT_TYPE_ACTION:
            out->kind = OTTD_IN_POWER;
            return in->args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON && in->args_action.state;
        default: return false;
    }
}

static void input_task(void* arg) {
    const QueueHandle_t source = (QueueHandle_t)arg;
    int                 power  = 0;
    int                 move_x = 0, move_y = 0;  // of the mouse, not in the queue yet
    uint8_t             last_buttons = 0;
    while (!stopping) {
        bsp_input_event_t in;
        ottd_input_t      event = {0};
        const bool        got   = xQueueReceive(source, &in, pdMS_TO_TICKS(8)) == pdTRUE;
        event.t                 = esp_timer_get_time();
        if (got && from_bsp(&in, &event)) {
            ottd_autotest_person();
            // The first press asks the game to end; the second one does not
            // wait for a game that no longer listens.
            if (event.kind == OTTD_IN_POWER && ++power > 1) {
                ottd_leave_now();
            }
            put(&event);
        }
        int     dx, dy, wheel;
        uint8_t buttons, changed;
        if (usb_mouse_poll(&dx, &dy, &wheel, &buttons, &changed)) {
            move_x += dx;
            move_y += dy;
            // Movement alone waits while the queue is half full: the engine
            // is busy, and one event with the sum is enough.
            if (changed != 0 || wheel != 0 || buttons != last_buttons || uxQueueSpacesAvailable(events) > PLACES / 2) {
                event.kind    = OTTD_IN_MOUSE;
                event.dx      = (int16_t)move_x;
                event.dy      = (int16_t)move_y;
                event.wheel   = (int8_t)wheel;
                event.buttons = last_buttons = buttons;
                event.changed = changed;
                if (changed != 0) {
                    ottd_autotest_person();
                }
                put(&event);
                move_x = move_y = 0;
            }
        }
    }
    task = NULL;
    vTaskDelete(NULL);
}

void ottd_input_start(void) {
    QueueHandle_t source = NULL;
    if (bsp_input_get_queue(&source) != ESP_OK || source == NULL) {
        ESP_LOGE(TAG, "No input queue");
        return;
    }
    events              = xQueueCreateWithCaps(PLACES, sizeof(ottd_input_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    TaskHandle_t handle = NULL;
    if (events == NULL || xTaskCreatePinnedToCore(input_task, "ottd-input", 3072, source, 6, &handle, 1) != pdPASS) {
        ESP_LOGE(TAG, "The input task did not start");
        return;
    }
    task = handle;
    usb_mouse_start();
}

void ottd_input_stop(void) {
    stopping = true;
    for (int i = 0; i < 20 && task != NULL; ++i) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

bool ottd_host_input(ottd_input_t* out) {
    if (lost) {
        lost = false;
        ESP_LOGW(TAG, "Input events were lost");
    }
    return events != NULL && xQueueReceive(events, out, 0) == pdTRUE;
}
