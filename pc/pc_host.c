// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The app's side (ottd_host.h) on a PC, to test the engine's side of the
// port without a badge: no window, no input. The test script (script.txt in
// the folder that OTTD_DIR names) drives the game and saves pictures as PPM
// files in <folder>/shots.

#define _GNU_SOURCE
#include "ottd_host.h"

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
static unsigned presents, rows;

bool ottd_host_input(ottd_input_t* out) {
    (void)out;
    return false;
}

const char* ottd_host_dir(void) {
    const char* dir = getenv("OTTD_DIR");
    return dir != NULL ? dir : ".";
}

void ottd_host_log(const char* line) {
    fprintf(stderr, "%s\n", line);
}

void ottd_host_error(const char* text) {
    fprintf(stderr, "ERROR: %s\n", text);
}

int64_t ottd_host_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

void ottd_host_sleep_ms(unsigned ms) {
    usleep(ms * 1000);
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

void ottd_host_present(const uint8_t* bits, int pitch, int first_row, int end_row) {
    for (int y = first_row; y < end_row && y < height; y++) {
        memcpy(picture + (size_t)y * width, bits + (size_t)y * pitch, (size_t)width);
    }
    presents++;
    rows += (unsigned)(end_row - first_row);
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
    fprintf(stderr, "pc: %u presents, %u rows on average\n", presents, presents ? rows / presents : 0);
    presents = rows = 0;
    return fclose(f) == 0;
}

void ottd_host_frame_stats(unsigned ticks, unsigned tick_us, unsigned draw_us) {
    (void)ticks;
    (void)tick_us;
    (void)draw_us;
}

unsigned ottd_host_audio_rate(void) {
    return 0;
}

bool ottd_host_audio_start(void (*fill)(int16_t* samples, int frames)) {
    (void)fill;
    return false;
}

void ottd_host_audio_stop(void) {
}

int main(void) {
    return ottd_engine_main();
}
