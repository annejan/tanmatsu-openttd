// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The game's task on the badge: checks the files on the card, loads the
// engine (ottd_plugin.c) and runs it. Around it: the heartbeat line, the
// small services that the engine asks of the app (ottd_host.h), the time
// limit of a run that nobody watches, and the way back to the launcher.

#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "badge_hid_host.h"
#include "bsp/device.h"
#include "bsp/power.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "ottd_app.h"
#include "ottd_first_run.h"
#include "ottd_host.h"
#include "ottd_music.h"
#include "ottd_tanmatsu.h"
#include "tpk_audio.h"
#include "tpk_crashlog.h"
#include "tpk_heartbeat.h"
#include "tpk_profiler.h"
#include "tpk_sdlog.h"

static const char TAG[] = "ottd";

// The engine was written for a PC's stack. The pathfinders and the map
// generator are the deepest it goes.
#define GAME_STACK   (256 * 1024)
#define QUIT_TIMEOUT 10000000

static TaskHandle_t  game_task;
static ottd_fatal_fn show_fatal;
static uint32_t      ticks, tick_us, draw_us;
static char          engine_error[400];

// ---- What the engine asks of the app (ottd_host.h) ----

const char* ottd_host_dir(void) {
    return OTTD_GAME_DIR;
}

const char* ottd_host_data_dir(void) {
    static int there = -1;
    if (there < 0) {
        there = ottd_data_in(OTTD_STORE_DIR);
    }
    return there ? OTTD_STORE_DIR : NULL;
}

void ottd_host_log(const char* line) {
    ESP_LOGI("openttd", "%s", line);
}

void ottd_host_error(const char* text) {
    snprintf(engine_error, sizeof(engine_error), "%s", text);
}

int64_t ottd_host_time_us(void) {
    return esp_timer_get_time();
}

void ottd_host_sleep_ms(unsigned ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void ottd_host_alive(void) {
    tpk_crashlog_progress();
}

int* ottd_host_errno(void) {
    return &errno;
}

void ottd_host_memory(unsigned* psram_free, unsigned* psram_block, unsigned* internal_free) {
    *psram_free    = (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    *psram_block   = (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
    *internal_free = (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
}

void ottd_host_frame_stats(unsigned n, unsigned t_us, unsigned d_us) {
    ticks   += n;
    tick_us += t_us;
    draw_us += d_us;
}

// ---- Sound ----

static void (*audio_fill)(int16_t* samples, int frames);
static volatile bool audio_on;
static uint32_t      audio_frames;
static volatile int  audio_peak;

// The volume: the volume keys change it in steps of 5 (the input task), and
// volume.txt in the game's folder keeps it for the next start.
#define VOLUME_FILE    OTTD_GAME_DIR "/volume.txt"
#define VOLUME_DEFAULT 50
static int         volume = -1;
static atomic_bool volume_changed;

static int volume_now(void) {
    if (volume < 0) {
        volume  = VOLUME_DEFAULT;
        FILE* f = fopen(VOLUME_FILE, "r");
        if (f != NULL) {
            int v;
            if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 100) {
                volume = v;
            }
            fclose(f);
        }
    }
    return volume;
}

void ottd_volume_step(int step) {
    const int v = volume_now() + step;
    volume      = v < 0 ? 0 : v > 100 ? 100 : v;
    if (audio_on) {
        tpk_audio_set_volume(volume);
    }
    atomic_store(&volume_changed, true);
    ESP_LOGI(TAG, "Volume %d", volume);
}

// Not on the input task: the card may make it wait.
static void volume_save(void) {
    if (!atomic_exchange(&volume_changed, false)) {
        return;
    }
    FILE* f = fopen(VOLUME_FILE, "w");
    if (f != NULL) {
        fprintf(f, "%d\n", volume);
        fclose(f);
    }
}

#ifndef OTTD_RELEASE
// A test tone over the game's sound (the script's "tone <Hz>", 0: off): a
// microphone finds one frequency in a room in which it does not find a beep.
static volatile int tone_hz;

void ottd_host_test_tone(int hz) {
    tone_hz = hz;
}
#else
void ottd_host_test_tone(int hz) {
    (void)hz;
}
#endif

static void audio_cb(int16_t* samples, int frames) {
    if (audio_on) {
        audio_fill(samples, frames);
#ifndef OTTD_RELEASE
        if (tone_hz > 0) {
            static uint32_t phase;
            const uint32_t  step = (uint32_t)(((uint64_t)tone_hz << 32) / TPK_AUDIO_SAMPLE_RATE);
            for (int i = 0; i < frames; i++) {
                // A triangle wave: its harmonics are weak, and it needs no sine table.
                const uint32_t p = phase >> 16;
                const int      v = (p < 32768 ? (int)p - 16384 : 49152 - (int)p) / 2;
                for (int c = 0; c < 2; c++) {
                    const int sum      = samples[2 * i + c] + v;
                    samples[2 * i + c] = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
                }
                phase += step;
            }
        }
#endif
        ottd_music_mix(samples, frames);
        audio_frames += (uint32_t)frames;
        // The loudest sample, for the heartbeat: tells a silent mixer from a silent speaker.
        int peak = audio_peak;
        for (int i = 0; i < frames * 2; i += 8) {
            const int v = samples[i] < 0 ? -samples[i] : samples[i];
            peak        = v > peak ? v : peak;
        }
        audio_peak = peak;
    } else {
        memset(samples, 0, (size_t)frames * 4);
    }
}

unsigned ottd_host_audio_rate(void) {
    return TPK_AUDIO_SAMPLE_RATE;
}

bool ottd_host_audio_start(void (*fill)(int16_t* samples, int frames)) {
    audio_fill = fill;
    if (!ottd_music_init(TPK_AUDIO_SAMPLE_RATE)) {
        ESP_LOGW(TAG, "No memory for the music");
    }
    audio_on = true;
    if (tpk_audio_start(audio_cb) != ESP_OK) {
        audio_on = false;
        ESP_LOGW(TAG, "The sound did not start");
        return false;
    }
    tpk_audio_set_volume(volume_now());
    ESP_LOGI(TAG, "Sound at %d Hz, volume %d", TPK_AUDIO_SAMPLE_RATE, tpk_audio_get_volume());
    return true;
}

void ottd_host_audio_stop(void) {
    volume_save();
    if (audio_on) {
        audio_on = false;
        tpk_audio_stop();
    }
}

// ---- The time limit of a run that nobody watches (debug builds) ----

#ifndef OTTD_RELEASE
#define DEFAULT_LIMIT_S 300

static esp_timer_handle_t guard, limit;
static volatile bool      person;

static void restart(void* arg) {
    (void)arg;
    bsp_device_restart_to_launcher();
}

static void end_task(void* arg) {
    (void)arg;
    ESP_LOGI(TAG, "The time limit: leaving");
    ottd_tanmatsu_quit();
}

static void limit_reached(void* arg) {
    (void)arg;
    if (!person) {
        xTaskCreatePinnedToCore(end_task, "ottd-end", 8192, NULL, 7, NULL, 1);
    }
}

// Before anything else can hang: a hard restart well after the limit.
void ottd_autotest_guard(void) {
    const esp_timer_create_args_t args = {.callback = restart, .name = "ottd-guard"};
    if (esp_timer_create(&args, &guard) == ESP_OK) {
        esp_timer_start_once(guard, (uint64_t)(DEFAULT_LIMIT_S + 60) * 1000000);
    }
}

void ottd_autotest_load(void) {
    unsigned seconds = DEFAULT_LIMIT_S;
    FILE*    f       = fopen(OTTD_GAME_DIR "/autotest.txt", "r");
    if (f != NULL) {
        char line[32] = "";
        if (fgets(line, sizeof(line), f) != NULL && atoi(line) > 0) {
            seconds = (unsigned)atoi(line);
        }
        fclose(f);
        remove(OTTD_GAME_DIR "/autotest.txt");
    }
    ESP_LOGI(TAG, "Time limit %u s; a key ends it", seconds);
    if (guard != NULL) {
        esp_timer_stop(guard);
        esp_timer_start_once(guard, (uint64_t)(seconds + 60) * 1000000);
    }
    const esp_timer_create_args_t args = {.callback = limit_reached, .name = "ottd-limit"};
    if (esp_timer_create(&args, &limit) == ESP_OK) {
        esp_timer_start_once(limit, (uint64_t)seconds * 1000000);
    }
}

void ottd_autotest_person(void) {
    if (person) {
        return;
    }
    person = true;
    if (guard != NULL) {
        esp_timer_stop(guard);
    }
    ESP_LOGI(TAG, "A person plays: no time limit");
}
#else
void ottd_autotest_person(void) {
}
#endif

// ---- The app ----

static void alloc_failed(size_t size, uint32_t caps, const char* function) {
    static int64_t window_us;
    static int     lines;
    const int64_t  now = esp_timer_get_time();
    if (now - window_us > 1000000) {
        window_us = now;
        lines     = 0;
    }
    if (++lines > 5) {
        return;
    }
    ESP_LOGW(TAG, "Allocation of %u bytes (caps 0x%x) failed in %s; internal %u free, PSRAM %u free (block %u)",
             (unsigned)size, (unsigned)caps, function ? function : "?", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
}

static void fatal(const char* text) {
    tpk_crashlog_pause(true);
    tpk_sdlog_flush();
    ottd_input_stop();
    show_fatal(text);
    ottd_tanmatsu_quit();
}

static bool exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

// The app's part of the heartbeat line.
static void heartbeat_extra(char* text, size_t size) {
    ottd_video_stats_t v;
    ottd_video_take_stats(&v);
    const uint32_t n = ticks ? ticks : 1, p = v.pictures ? v.pictures : 1;
    snprintf(text, size, "%u ticks, game %u us and drawing %u us a tick; %u pictures of %u pixels (%u with new colours), to the panel's colours %u us, wait %u us",
             (unsigned)ticks, (unsigned)(tick_us / n), (unsigned)(draw_us / n), (unsigned)v.pictures, (unsigned)(v.pixels / p),
             (unsigned)v.recolours,
             (unsigned)(v.convert_us / p), (unsigned)(v.wait_us / p));
    if (audio_on) {
        const size_t used = strlen(text);
        snprintf(text + used, size - used, "; %u sound frames, loudest %d, music %u", (unsigned)audio_frames, audio_peak,
                 ottd_music_peak());
        audio_frames = 0;
        audio_peak   = 0;
    }
    ticks = tick_us = draw_us = 0;
    volume_save();
    tpk_sdlog_sync();
}

static void game_main(void* arg) {
    (void)arg;
    game_task = xTaskGetCurrentTaskHandle();
    tpk_heartbeat_watch_stack(game_task);
    if (ottd_host_data_dir() == NULL && !ottd_data_in(OTTD_GAME_DIR)) {
        fatal("The game's files are missing.\n\nInstall OpenTTD again from the app repository, or unpack openttd-card.zip of the "
              "release on the SD card: it makes the folder openttd.");
    }
    if (!ottd_first_run(OTTD_GAME_DIR)) {
        fatal("The folder openttd on the SD card cannot be written.\n\nThe game keeps its settings and saved games there.");
    }
    ESP_LOGI(TAG, "The game's data: %s", ottd_host_data_dir() != NULL ? ottd_host_data_dir() : OTTD_GAME_DIR);
    ESP_LOGI(TAG, "Loading the engine: PSRAM %u free (block %u), internal %u free",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    tpk_sdlog_flush();
    static char error[400];
    // The engine that came with the app from the app repository, or else
    // the one in the game's folder (a build from source, a copy by hand). A
    // file of another build is refused by its head; then the other is tried.
    bool loaded = exists(OTTD_PLUGIN_STORE) && ottd_plugin_load(OTTD_PLUGIN_STORE, error, sizeof(error));
    if (!loaded && (exists(OTTD_PLUGIN) || error[0] == '\0')) {
        loaded = ottd_plugin_load(OTTD_PLUGIN, error, sizeof(error));
    }
    if (!loaded) {
        fatal(error);
    }
    ottd_screen_show("Starting...", "Power button: leave the game");
#ifndef OTTD_RELEASE
    tpk_profiler_start(game_task, 0);  // the last minute, for port-kit/tools/profile_report.py
#endif
    ESP_LOGI(TAG, "Starting the engine");
    tpk_sdlog_flush();
    const int64_t t0     = esp_timer_get_time();
    const int     result = ottd_plugin_run();
    ESP_LOGI(TAG, "The engine ended with %d after %u s", result, (unsigned)((esp_timer_get_time() - t0) / 1000000));
    if (result != 0) {
        fatal(engine_error[0] != '\0' ? engine_error : "The game stopped on an error.");
    }
    ottd_tanmatsu_quit();
}

static void leave_main(void* arg) {
    (void)arg;
    ottd_tanmatsu_quit();
}

void ottd_leave_now(void) {
    ESP_LOGW(TAG, "Leaving without the game");
    if (xTaskCreatePinnedToCore(leave_main, "ottd-leave", 8192, NULL, 7, NULL, 1) != pdPASS) {
        bsp_device_restart_to_launcher();
    }
}

void ottd_tanmatsu_start(ottd_fatal_fn fatal_message) {
    show_fatal = fatal_message;
    heap_caps_register_failed_alloc_callback(alloc_failed);
    ottd_input_start();
#ifndef OTTD_RELEASE
    tpk_heartbeat_set_extra(heartbeat_extra);
    tpk_heartbeat_start(10);
#endif
    tpk_crashlog_watch();
    if (xTaskCreatePinnedToCoreWithCaps(game_main, "ottd-game", GAME_STACK, NULL, 5, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) !=
        pdPASS) {
        tpk_crashlog_pause(true);
        ottd_input_stop();
        show_fatal("Not enough memory to start the game.");
    }
}

static void restart_now(void* arg) {
    (void)arg;
    bsp_device_restart_to_launcher();
}

void ottd_tanmatsu_quit(void) {
    static atomic_flag quitting = ATOMIC_FLAG_INIT;
    if (atomic_flag_test_and_set(&quitting)) {
        for (;;) {
            vTaskDelay(portMAX_DELAY);
        }
    }
    tpk_crashlog_pause(true);
    ESP_LOGI(TAG, "Quitting to the launcher");
    // When a step below hangs, the badge still goes back.
    const esp_timer_create_args_t args  = {.callback = restart_now, .name = "ottd-quit"};
    esp_timer_handle_t            timer = NULL;
    if (esp_timer_create(&args, &timer) == ESP_OK) {
        esp_timer_start_once(timer, QUIT_TIMEOUT);
    }
    tpk_heartbeat_quit();
    tpk_sdlog_flush();
#ifndef OTTD_RELEASE
    tpk_profiler_stop(OTTD_GAME_DIR "/ottd-profile.bin");
#endif
    // The game's task must not draw or read the card while the rest stops.
    if (game_task != NULL && game_task != xTaskGetCurrentTaskHandle()) {
        vTaskSuspend(game_task);
    }
    // A restart while I2S plays can leave the badge on a light-blue screen.
    ottd_host_audio_stop();
    ottd_video_stop();
    ottd_input_stop();
    if (badge_hid_deinit() == ESP_OK) {
        bsp_power_set_usb_host_boost_enabled(false);
    }
    tpk_sdlog_flush();
    tpk_sdlog_stop();
    bsp_device_restart_to_launcher();
    for (;;) {
        vTaskDelay(portMAX_DELAY);
    }
}

// The engine's exit(): after usererror() with 1, at the game's end with 0.
void __wrap_exit(int status) {
    ESP_LOGI(TAG, "exit(%d)", status);
    if (status != 0 && engine_error[0] != '\0' && show_fatal != NULL) {
        fatal(engine_error);
    }
    ottd_tanmatsu_quit();
    for (;;) {
    }
}
