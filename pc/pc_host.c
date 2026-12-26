// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The app's side (ottd_host.h) on a PC, to test the engine's side of the
// port without a badge: no window, no input. The test script (script.txt in
// the folder that OTTD_DIR names) drives the game and saves pictures as PPM
// files in <folder>/shots.

#define _GNU_SOURCE
#include "ottd_first_run.h"
#include "ottd_host.h"
#include "ottd_input_map.h"
#include "ottd_music.h"

#include <errno.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static uint8_t  palette[256][3];
static uint8_t* picture;
static int      width, height;
static unsigned presents, pixels;

// Input: only what the test script feeds (the script's "bsp" lines). The
// events are the badge's own (bsp/input.h) and pass the app's own map
// (port/app/ottd_input_map.c); only the task and the queue of ottd_input.c
// are not here.
#define PLACES 256
static ottd_input_t     places[PLACES];
static unsigned         first, count;
static ottd_mouse_sum_t mouse_sum;
static uint8_t          mouse_buttons;
static int              volume = 50;

bool ottd_host_input(ottd_input_t* out) {
    if (count == 0) {
        return false;
    }
    *out  = places[first];
    first = (first + 1) % PLACES;
    count--;
    return true;
}

static void put(const ottd_input_t* event) {
    if (count < PLACES) {
        places[(first + count++) % PLACES] = *event;
    }
}

bool ottd_host_test_input(const char* line) {
    bsp_input_event_t event;
    ottd_input_t      out = {0};
    int               dx, dy, wheel, buttons, step = 0;
    switch (ottd_input_parse_test(line, &event, &dx, &dy, &wheel, &buttons)) {
        case 1:
            if (ottd_input_from_bsp(&event, &out, &step)) {
                put(&out);
            }
            if (step != 0) {
                volume += step;
                volume  = volume < 0 ? 0 : volume > 100 ? 100 : volume;
                fprintf(stderr, "pc: volume %d\n", volume);
            }
            return true;
        case 2:
            if (ottd_input_from_mouse(&mouse_sum, dx, dy, wheel, (uint8_t)buttons, (uint8_t)(buttons ^ mouse_buttons),
                                      count < PLACES / 2, &out)) {
                put(&out);
            }
            mouse_buttons = (uint8_t)buttons;
            return true;
        default: return false;
    }
}

void ottd_host_test_tone(int hz) {
    (void)hz;
}

const char* ottd_host_dir(void) {
    const char* dir = getenv("OTTD_DIR");
    return dir != NULL ? dir : ".";
}

// OTTD_DATA_DIR: the folder of the data that came with the app, as the app
// repository installs it on the badge.
const char* ottd_host_data_dir(void) {
    const char* dir = getenv("OTTD_DATA_DIR");
    return dir != NULL && ottd_data_in(dir) ? dir : NULL;
}

static void (*audio_fill)(int16_t* samples, int frames);
static int  audio_peak;
static long audio_loud, audio_total;

void ottd_host_log(const char* line) {
    fprintf(stderr, "%s\n", line);
    if (audio_total > 0 && strstr(line, "script") != NULL) {
        fprintf(stderr, "pc: sound since the last line: loudest %d, %ld of %ld samples above 256, music %u%s\n",
                audio_peak, audio_loud, audio_total, ottd_music_peak(), ottd_host_music_playing() ? " (a song plays)" : "");
        audio_peak = 0;
        audio_loud = audio_total = 0;
    }
}

void ottd_host_error(const char* text) {
    fprintf(stderr, "ERROR: %s\n", text);
}

int64_t ottd_host_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

// The sound: no sound card is opened. The mixer is asked for the samples of
// the time that the engine sleeps, and the loudest of each part of the script
// is printed, to tell sound from silence.

void ottd_host_sleep_ms(unsigned ms) {
    usleep(ms * 1000);
    if (audio_fill != NULL && ms > 0 && ms <= 100) {
        static int16_t samples[4410 * 2];
        const int      frames = (int)ms * 44;
        audio_fill(samples, frames);
        ottd_music_mix(samples, frames);
        for (int i = 0; i < frames * 2; i++) {
            const int v = samples[i] < 0 ? -samples[i] : samples[i];
            audio_peak  = v > audio_peak ? v : audio_peak;
            audio_loud += v > 256;
        }
        audio_total += frames * 2;
    }
}

void ottd_host_alive(void) {
}

int* ottd_host_errno(void) {
    return &errno;
}

void ottd_host_memory(unsigned* psram_free, unsigned* psram_block, unsigned* internal_free) {
    // On a PC: the heap in use, as a negative of "free".
    struct mallinfo2 mi = mallinfo2();
    *psram_free         = (unsigned)mi.uordblks;
    *psram_block        = (unsigned)mi.hblkhd;
    *internal_free      = 0;
}

bool ottd_host_video_start(int w, int h) {
    free(picture);
    picture = calloc((size_t)w, (size_t)h);
    width   = w;
    height  = h;
    return picture != NULL;
}

void ottd_host_palette(const uint8_t* rgbx, int first, int count) {
    for (int i = 0; i < count && first + i < 256; i++) {
        memcpy(palette[first + i], rgbx + i * 4, 3);
    }
}

void ottd_host_present(const uint8_t* bits, int pitch, int first_row, int end_row, const ottd_span_t* spans) {
    // Only the pixels that the engine says changed: a picture from the script
    // shows it when the engine's account of them is wrong.
    for (int y = first_row; y < end_row && y < height; y++) {
        const int left = spans[y].left < 0 ? 0 : spans[y].left, right = spans[y].right > width ? width : spans[y].right;
        if (left < right) {
            memcpy(picture + (size_t)y * width + left, bits + (size_t)y * pitch + left, (size_t)(right - left));
            pixels += (unsigned)(right - left);
        }
    }
    presents++;
}

bool ottd_host_shot(const char* name) {
    char path[512];
    snprintf(path, sizeof(path), "%s/shots", ottd_host_dir());
    mkdir(path, 0777);
    snprintf(path, sizeof(path), "%s/shots/%s.ppm", ottd_host_dir(), name);
    FILE* f = fopen(path, "wb");
    if (f == NULL) {
        return false;
    }
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (int i = 0; i < width * height; i++) {
        fwrite(palette[picture[i]], 1, 3, f);
    }
    fprintf(stderr, "pc: %u presents, %u pixels on average\n", presents, presents ? pixels / presents : 0);
    presents = pixels = 0;
    return fclose(f) == 0;
}

void ottd_host_frame_stats(unsigned ticks, unsigned tick_us, unsigned draw_us) {
    (void)ticks;
    (void)tick_us;
    (void)draw_us;
}

unsigned ottd_host_audio_rate(void) {
    return 44100;
}

bool ottd_host_audio_start(void (*fill)(int16_t* samples, int frames)) {
    audio_fill = fill;
    ottd_music_init(44100);
    return true;
}

void ottd_host_audio_stop(void) {
}

int main(void) {
    // As the app does before it starts the engine.
    if (ottd_host_data_dir() == NULL && !ottd_data_in(ottd_host_dir())) {
        fprintf(stderr, "pc: The game's files are missing.\n");
        return 2;
    }
    if (!ottd_first_run(ottd_host_dir())) {
        fprintf(stderr, "pc: The game's folder cannot be written.\n");
        return 2;
    }
    return ottd_engine_main();
}
