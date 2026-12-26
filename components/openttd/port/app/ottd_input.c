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
#include "ottd_input_map.h"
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

// Reports for the test script, in place of a USB mouse.
static QueueHandle_t test_mouse;
typedef struct {
    int16_t dx, dy;
    int8_t  wheel;
    uint8_t buttons, changed;
} test_report_t;

static void input_task(void* arg) {
    const QueueHandle_t source = (QueueHandle_t)arg;
    int                 power  = 0;
    ottd_mouse_sum_t    sum    = {0};
    while (!stopping) {
        bsp_input_event_t in;
        ottd_input_t      event  = {0};
        int               volume = 0;
        const bool        got    = xQueueReceive(source, &in, pdMS_TO_TICKS(8)) == pdTRUE;
        event.t                  = esp_timer_get_time();
        if (got && ottd_input_from_bsp(&in, &event, &volume)) {
            ottd_autotest_person();
            // The first press asks the game to end; the second one does not
            // wait for a game that no longer listens.
            if (event.kind == OTTD_IN_POWER && ++power > 1) {
                ottd_leave_now();
            }
            put(&event);
        }
        if (volume != 0) {
            ottd_volume_step(volume);
        }
        int           dx, dy, wheel;
        uint8_t       buttons, changed;
        test_report_t report;
        bool          mouse = usb_mouse_poll(&dx, &dy, &wheel, &buttons, &changed);
        if (!mouse && test_mouse != NULL && xQueueReceive(test_mouse, &report, 0) == pdTRUE) {
            dx      = report.dx;
            dy      = report.dy;
            wheel   = report.wheel;
            buttons = report.buttons;
            changed = report.changed;
            mouse   = true;
        } else if (mouse && changed != 0) {
            ottd_autotest_person();
        }
        if (mouse && ottd_input_from_mouse(&sum, dx, dy, wheel, buttons, changed,
                                           uxQueueSpacesAvailable(events) > PLACES / 2, &event)) {
            put(&event);
        }
    }
    task = NULL;
    vTaskDelete(NULL);
}

bool ottd_host_test_input(const char* line) {
#ifdef OTTD_RELEASE
    (void)line;
    return false;
#else
    static uint8_t    last_buttons;
    bsp_input_event_t event;
    int               dx, dy, wheel, buttons;
    switch (ottd_input_parse_test(line, &event, &dx, &dy, &wheel, &buttons)) {
        case 1:
            // Into the BSP's own queue: the input task takes it from there as a real key.
            return bsp_input_inject_event(&event) == ESP_OK;
        case 2: {
            if (test_mouse == NULL) {
                test_mouse = xQueueCreate(32, sizeof(test_report_t));
            }
            const test_report_t report = {(int16_t)dx, (int16_t)dy, (int8_t)wheel, (uint8_t)buttons,
                                          (uint8_t)(buttons ^ last_buttons)};
            last_buttons               = (uint8_t)buttons;
            return test_mouse != NULL && xQueueSend(test_mouse, &report, 0) == pdTRUE;
        }
        default: return false;
    }
#endif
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
