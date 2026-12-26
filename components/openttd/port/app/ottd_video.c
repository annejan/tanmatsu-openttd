// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The engine's picture on the panel. The engine draws 8 bits a pixel; here
// the rows that changed are turned into RGB565 through the palette, and
// tpk_display puts the picture on the panel (which stands on its side) from
// its own task. Two pictures: the next one is made while the panel still
// reads the last. Both are 800x480; the engine's smaller size (400x240) uses
// their top left corner and is shown doubled.

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "ottd_app.h"
#include "ottd_host.h"
#include "ottd_tanmatsu.h"
#include "tpk_crashlog.h"
#include "tpk_display.h"
#include "tpk_heartbeat.h"

static const char TAG[] = "ottd-video";

#define FULL_W 800
#define FULL_H 480

static uint16_t* pictures[2];
static int       first_row[2], end_row[2];  // the rows of each picture that are behind the engine's
static int       drawing;
static int       width, height;
static bool      ready, shown;
static uint16_t  palette[256];

static ottd_video_stats_t stats;

bool ottd_host_video_start(int w, int h) {
    if ((w != FULL_W || h != FULL_H) && (w != FULL_W / 2 || h != FULL_H / 2)) {
        return false;
    }
    if (!ready) {
        // The start screen's buffer goes first: its text stays on the panel.
        ottd_screen_end();
        for (int i = 0; i < 2; i++) {
            pictures[i] = tpk_display_alloc_buffer(FULL_W, FULL_H);
            if (pictures[i] == NULL) {
                ESP_LOGE(TAG, "No memory for the pictures");
                return false;
            }
        }
        const esp_err_t res = tpk_display_init(FULL_W, FULL_H);
        if (res != ESP_OK) {
            ESP_LOGE(TAG, "The display did not start: %s", esp_err_to_name(res));
            return false;
        }
        ready = true;
    } else {
        tpk_display_present_wait_ms(500);
    }
    width  = w;
    height = h;
    for (int i = 0; i < 2; i++) {
        first_row[i] = 0;
        end_row[i]   = h;
    }
    ESP_LOGI(TAG, "Picture %dx%d", w, h);
    return true;
}

// The lowest colour number that changed since each picture was written; 256: none.
static unsigned recolour[2] = {256, 256};

void ottd_host_palette(const uint8_t* rgbx, int first, int count) {
    bool changed = false;
    for (int i = 0; i < count && first + i < 256; i++) {
        const uint8_t* c      = rgbx + i * 4;
        const uint16_t colour = (uint16_t)(((c[0] & 0xF8) << 8) | ((c[1] & 0xFC) << 3) | (c[2] >> 3));
        if (palette[first + i] != colour) {
            if (!changed) {
                // The colours are in rising order: this is the lowest that changed.
                for (int p = 0; p < 2; p++) {
                    if ((unsigned)(first + i) < recolour[p]) {
                        recolour[p] = (unsigned)(first + i);
                    }
                }
                changed = true;
            }
            palette[first + i] = colour;
        }
    }
}

__attribute__((optimize("O3"))) static void convert_rows(uint16_t* picture, const uint8_t* bits, int pitch, int first,
                                                         int end) {
    const uint16_t* const pal = palette;
    for (int y = first; y < end; y++) {
        const uint8_t* src = bits + (size_t)y * (size_t)pitch;
        uint16_t*      dst = picture + (size_t)y * FULL_W;
        int            x   = 0;
        for (; x + 4 <= width; x += 4) {
            const uint16_t a = pal[src[x]], b = pal[src[x + 1]], c = pal[src[x + 2]], d = pal[src[x + 3]];
            dst[x]           = a;
            dst[x + 1]       = b;
            dst[x + 2]       = c;
            dst[x + 3]       = d;
        }
        for (; x < width; x++) {
            dst[x] = pal[src[x]];
        }
    }
}

// Only the pixels with a colour number from `low` up: after a change of the
// animated colours (water, lights: 28 of the 256). The picture is read, and
// written only where such a pixel is: a third of the memory traffic of
// convert_rows. A pixel above the changed range gets its own colour again,
// which harms nothing.
__attribute__((optimize("O3"))) static void recolour_rows(uint16_t* picture, const uint8_t* bits, int pitch, int first,
                                                          int end, unsigned low) {
    typedef uint32_t __attribute__((may_alias)) word_t;
    const uint16_t* const pal  = palette;
    // Bit 7 of a byte of `hit` is set when that byte is `low` or more (for a low of 128 or more).
    const uint32_t        add  = (0x80u - (low - 128u)) * 0x01010101u;
    const bool            fast = low >= 128 && (pitch & 3) == 0 && ((uintptr_t)bits & 3) == 0;
    for (int y = first; y < end; y++) {
        const uint8_t* src = bits + (size_t)y * (size_t)pitch;
        uint16_t*      dst = picture + (size_t)y * FULL_W;
        int            x   = 0;
        if (fast) {
            for (; x + 4 <= width; x += 4) {
                const uint32_t w   = *(const word_t*)(src + x);
                const uint32_t hit = ((w & 0x7F7F7F7Fu) + add) & w & 0x80808080u;
                if (hit != 0) {
                    dst[x]     = pal[src[x]];
                    dst[x + 1] = pal[src[x + 1]];
                    dst[x + 2] = pal[src[x + 2]];
                    dst[x + 3] = pal[src[x + 3]];
                }
            }
        }
        for (; x < width; x++) {
            if (src[x] >= low) {
                dst[x] = pal[src[x]];
            }
        }
    }
}

// The rows in two halves, the lower one on core 1. The conversion is bound by
// the PSRAM, which both cores share: a full 800x480 picture is 12.6 ms on one
// core and 10 ms on two.
#define NO_RECOLOUR 256u
static TaskHandle_t      helper;
static SemaphoreHandle_t helper_go, helper_done;
static struct {
    uint16_t*      picture;
    const uint8_t* bits;
    int            pitch, first, end;
    unsigned       low;
} helper_job;

static void some_rows(uint16_t* picture, const uint8_t* bits, int pitch, int first, int end, unsigned low) {
    if (low == NO_RECOLOUR) {
        convert_rows(picture, bits, pitch, first, end);
    } else {
        recolour_rows(picture, bits, pitch, first, end, low);
    }
}

static void helper_task(void* arg) {
    (void)arg;
    for (;;) {
        xSemaphoreTake(helper_go, portMAX_DELAY);
        some_rows(helper_job.picture, helper_job.bits, helper_job.pitch, helper_job.first, helper_job.end,
                  helper_job.low);
        xSemaphoreGive(helper_done);
    }
}

static void convert(uint16_t* picture, const uint8_t* bits, int pitch, int first, int end, unsigned low) {
    if (end <= first) {
        return;
    }
    if (helper == NULL && helper_go == NULL) {
        helper_go   = xSemaphoreCreateBinary();
        helper_done = xSemaphoreCreateBinary();
        if (helper_go == NULL || helper_done == NULL ||
            xTaskCreatePinnedToCore(helper_task, "ottd-rows", 3072, NULL, 5, &helper, 1) != pdPASS) {
            ESP_LOGW(TAG, "No second task: one core converts");
            helper = NULL;
        }
    }
    // A few rows are done sooner than a task is woken.
    if (helper == NULL || end - first < 32) {
        some_rows(picture, bits, pitch, first, end, low);
        return;
    }
    const int mid      = (first + end) / 2;
    helper_job.picture = picture;
    helper_job.bits    = bits;
    helper_job.pitch   = pitch;
    helper_job.first   = mid;
    helper_job.end     = end;
    helper_job.low     = low;
    xSemaphoreGive(helper_go);
    some_rows(picture, bits, pitch, first, mid, low);
    xSemaphoreTake(helper_done, portMAX_DELAY);
}

void ottd_host_present(const uint8_t* bits, int pitch, int first, int end) {
    tpk_crashlog_progress();
    if (!ready) {
        return;
    }
    if (first < 0) {
        first = 0;
    }
    if (end > height) {
        end = height;
    }
    // Both pictures are now behind in these rows.
    for (int i = 0; i < 2 && end > first; i++) {
        if (end_row[i] <= first_row[i]) {
            first_row[i] = first;
            end_row[i]   = end;
        } else {
            first_row[i] = first < first_row[i] ? first : first_row[i];
            end_row[i]   = end > end_row[i] ? end : end_row[i];
        }
    }
    if (end_row[drawing] <= first_row[drawing] && recolour[drawing] == NO_RECOLOUR) {
        return;
    }
    const int64_t t0      = esp_timer_get_time();
    uint16_t*     picture = pictures[drawing];
    // The panel must have let go of the picture before it is written.
    while (tpk_display_picture_busy(picture)) {
        vTaskDelay(1);
    }
    const int64_t t1 = esp_timer_get_time();
    if (end_row[drawing] <= first_row[drawing]) {
        first_row[drawing] = end_row[drawing] = 0;
    }
    convert(picture, bits, pitch, first_row[drawing], end_row[drawing], NO_RECOLOUR);
    if (recolour[drawing] != NO_RECOLOUR) {
        // The rows that were not converted keep their pixels; only the
        // changed colours are written.
        convert(picture, bits, pitch, 0, first_row[drawing], recolour[drawing]);
        convert(picture, bits, pitch, end_row[drawing], height, recolour[drawing]);
        stats.recolours++;
    }
    stats.rows        += (uint32_t)(end_row[drawing] - first_row[drawing]);
    first_row[drawing] = end_row[drawing] = 0;
    recolour[drawing]  = NO_RECOLOUR;
    if (width == FULL_W) {
        tpk_display_present_async(picture);
    } else {
        tpk_display_present_async_sized(picture, (size_t)width, (size_t)height, FULL_W);
    }
    drawing          ^= 1;
    shown             = true;
    const int64_t t2  = esp_timer_get_time();
    stats.wait_us    += (uint32_t)(t1 - t0);
    stats.convert_us += (uint32_t)(t2 - t1);
    stats.pictures++;
    tpk_heartbeat_frame();
}

bool ottd_host_shot(const char* name) {
    if (!shown) {
        return false;
    }
    char path[128];
    mkdir(OTTD_GAME_DIR "/shots", 0777);
    snprintf(path, sizeof(path), OTTD_GAME_DIR "/shots/%s.raw", name);
    const esp_err_t res = tpk_display_dump(path, false);
    if (res != ESP_OK) {
        ESP_LOGW(TAG, "%s: %s", path, esp_err_to_name(res));
    }
    return res == ESP_OK;
}

void ottd_video_take_stats(ottd_video_stats_t* out) {
    *out = stats;
    memset(&stats, 0, sizeof(stats));
}

void ottd_video_stop(void) {
    if (ready) {
        tpk_display_present_wait_ms(500);
    }
}
