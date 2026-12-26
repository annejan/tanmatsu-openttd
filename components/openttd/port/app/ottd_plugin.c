// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The loader of the engine. The engine is a file on the SD card
// (openttd.plg): a raw image linked to run at the address of
// ottd_plugin_area, with the app's own functions at their fixed addresses
// (plugin/plugin.ld, link_plugin.py). Loading is a copy, a cache sync and the
// engine's constructors. The image's head names the app build it was linked
// against: with any other it would call into the wrong places, so it is
// refused. The method is tanmatsu-scummvm's and tanmatsu-rct's.

#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_cache.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ottd_app.h"
#include "ottd_plugin_head.h"
#include "ottd_tanmatsu.h"
#include "tpk_crashlog.h"
#include "tpk_profiler.h"

static const char TAG[] = "ottd-plugin";

// Code, data and .bss of the engine, in PSRAM, which the ESP32-P4 can run
// code from. link_plugin.py reads the address and the size from the app's
// ELF file.
EXT_RAM_BSS_ATTR __attribute__((aligned(128))) uint8_t ottd_plugin_area[OTTD_PLUGIN_AREA_KB * 1024];

typedef struct {
    const char*  path;
    char*        error;
    size_t       error_size;
    bool         ok;
    TaskHandle_t waiter;
} job_t;

// libgcc's record of one set of unwind tables (unwind-dw2-fde.h).
struct object {
    long words[10];
};
void __register_frame_info(const void* begin, struct object* ob);

static const ottd_plugin_head_t* head(void) {
    return (const ottd_plugin_head_t*)ottd_plugin_area;
}

static bool refuse(job_t* job, FILE* f, const char* why) {
    ESP_LOGE(TAG, "%s: %s", job->path, why);
    snprintf(job->error, job->error_size, "%s:\n%s\n\nInstall the app again from the app repository, or copy openttd.plg\nof the same release as the app to the folder\n%s",
             why, job->path, OTTD_FOLDER);
    if (f != NULL) {
        fclose(f);
    }
    memset(ottd_plugin_area, 0, sizeof(ottd_plugin_head_t));
    return false;
}

static bool load(job_t* job) {
    FILE* f = fopen(job->path, "rb");
    if (f == NULL) {
        return refuse(job, NULL, "The engine file is missing");
    }
    setvbuf(f, NULL, _IONBF, 0);  // no buffer of the C library between the card and the area
    ottd_plugin_head_t h;
    char               sha[65];
    // ESP-IDF gives the first CONFIG_APP_RETRIEVE_LEN_ELF_SHA characters (9
    // by default): those are compared.
    esp_app_get_elf_sha256(sha, sizeof(sha));
    if (fread(&h, 1, sizeof(h), f) != sizeof(h) || h.magic != OTTD_PLUGIN_MAGIC || h.version != OTTD_PLUGIN_VERSION) {
        return refuse(job, f, "This is not an engine file");
    }
    if (strlen(sha) < 8 || strncmp(h.app_sha256, sha, strlen(sha)) != 0) {
        ESP_LOGE(TAG, "the file is of app %.16s, this app is %.16s", h.app_sha256, sha);
        return refuse(job, f, "The engine file does not belong to this app");
    }
    const size_t file_size = h.file_end - h.address;
    const size_t mem_size  = h.end - h.address;
    if (h.address != (uint32_t)ottd_plugin_area || mem_size > sizeof(ottd_plugin_area) || file_size > mem_size) {
        return refuse(job, f, "The engine file does not fit this app");
    }
    const int64_t t0 = esp_timer_get_time();
    rewind(f);
    size_t got = 0;
    while (got < file_size) {
        const size_t want = file_size - got < 256 * 1024 ? file_size - got : 256 * 1024;
        const size_t n    = fread(ottd_plugin_area + got, 1, want, f);
        if (n == 0) {
            break;
        }
        got += n;
        tpk_crashlog_progress();
        ottd_screen_progress("Loading the game...", NULL, (unsigned)(got * 100 / file_size));
    }
    if (got != file_size) {
        return refuse(job, f, "The engine file could not be read");
    }
    fclose(f);
    memset(ottd_plugin_area + file_size, 0, mem_size - file_size);
    // The code went in through the data cache: write it out to PSRAM, and
    // drop what the instruction cache has of these addresses. Through
    // esp_cache_msync(), which holds the lock that the SD card driver uses
    // too. The size is rounded up to 128 bytes: either L2 cache line fits.
    const size_t sync_size = (mem_size + 127) & ~(size_t)127;
    __asm__ volatile("fence rw, rw" ::: "memory");
    if (esp_cache_msync(ottd_plugin_area, sync_size, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_TYPE_DATA) != ESP_OK ||
        esp_cache_msync(ottd_plugin_area, sync_size, ESP_CACHE_MSYNC_FLAG_DIR_M2C | ESP_CACHE_MSYNC_FLAG_TYPE_INST) != ESP_OK) {
        return refuse(job, NULL, "The engine could not be made ready (cache sync)");
    }
    __asm__ volatile("fence.i" ::: "memory");
    ESP_LOGI(TAG, "%s: %u bytes in %u ms, %u bytes with .bss, area %u", job->path, (unsigned)file_size,
             (unsigned)((esp_timer_get_time() - t0) / 1000), (unsigned)mem_size, (unsigned)sizeof(ottd_plugin_area));
    return true;
}

static void load_task(void* arg) {
    job_t* job = arg;
    job->ok    = load(job);
    xTaskNotifyGive(job->waiter);
    vTaskDelete(NULL);
}

bool ottd_plugin_load(const char* path, char* error, size_t error_size) {
    // On a task with its stack in internal RAM: the caller's stack is in
    // PSRAM, the memory whose cache is synced here.
    job_t job = {path, error, error_size, false, xTaskGetCurrentTaskHandle()};
    if (xTaskCreatePinnedToCore(load_task, "ottd-load", 8192, &job, 5, NULL, 0) != pdPASS) {
        snprintf(error, error_size, "Not enough memory to load the game.");
        return false;
    }
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if (!job.ok) {
        return false;
    }
    // The crash record and the profiler must know that this is code.
    tpk_crashlog_code_range(ottd_plugin_area, ottd_plugin_area + sizeof(ottd_plugin_area));
    tpk_profiler_code_range(ottd_plugin_area, ottd_plugin_area + sizeof(ottd_plugin_area));
    // An exception that passes through the engine's code needs its unwind
    // tables; the app's own were registered at start-up.
    static struct object tables;
    __register_frame_info(head()->eh_frame, &tables);
    const int64_t t0 = esp_timer_get_time();
    unsigned      n  = 0;
    for (const ottd_plugin_func_t* c = head()->ctors; c < head()->ctors_end; c++, n++) {
        (*c)();
    }
    ESP_LOGI(TAG, "%u constructors in %u ms", n, (unsigned)((esp_timer_get_time() - t0) / 1000));
    return true;
}

int ottd_plugin_run(void) {
    return head()->entry();
}
