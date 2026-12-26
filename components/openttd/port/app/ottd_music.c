// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The game's music: the engine names a MIDI file (ottd_host_music_play(), on
// the game's task), the audio task plays it (ottd_music_mix(), core 1 on the
// badge) through ottd_midi.c and adds it to the game's sound. The chip runs
// at half the output rate and every frame goes out twice: half the cost, and
// FM music has little above 11 kHz.
//
// Also built for the PC test build, where one thread does both.

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "ottd_host.h"
#include "ottd_midi.h"
#include "ottd_music.h"

#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
// The lock keeps play and stop apart from the audio task. That task never
// waits for it: while a song changes it plays one block without music.
static SemaphoreHandle_t lock;
#define LOCK()     xSemaphoreTake(lock, portMAX_DELAY)
#define TRY_LOCK() (lock != NULL && xSemaphoreTake(lock, 0) == pdTRUE)
#define UNLOCK()   xSemaphoreGive(lock)
#define SONG_ALLOC(size) heap_caps_malloc(size, MALLOC_CAP_SPIRAM)
#else
#define LOCK()
#define TRY_LOCK() true
#define UNLOCK()
#define SONG_ALLOC(size) malloc(size)
#endif

// The largest song of OpenMSX 0.4.2 is 53 KB.
#define SONG_MAX (512 * 1024)

static bool        ready;
static uint8_t*    song;
static atomic_bool playing;
static atomic_int  volume = 127;
static atomic_uint music_peak;

bool ottd_music_init(unsigned output_rate) {
    if (!ready) {
#ifdef ESP_PLATFORM
        lock = xSemaphoreCreateMutex();
        if (lock == NULL) {
            return false;
        }
#endif
        ready = ottd_midi_init(output_rate / 2);
    }
    return ready;
}

bool ottd_host_music_play(const char* path) {
    if (!ready) {
        return false;
    }
    uint8_t* data = NULL;
    long     size = 0;
    FILE*    f    = fopen(path, "rb");
    if (f != NULL) {
        if (fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) > 0 && size <= SONG_MAX) {
            rewind(f);
            data = SONG_ALLOC((size_t)size);
            if (data != NULL && fread(data, 1, (size_t)size, f) != (size_t)size) {
                free(data);
                data = NULL;
            }
        }
        fclose(f);
    }
    LOCK();
    ottd_midi_stop();
    uint8_t* old = song;
    song         = data;
    const bool ok = data != NULL && ottd_midi_play(data, (size_t)size);
    atomic_store(&playing, ok);
    UNLOCK();
    free(old);
    return ok;
}

void ottd_host_music_stop(void) {
    if (ready) {
        LOCK();
        ottd_midi_stop();
        atomic_store(&playing, false);
        UNLOCK();
    }
}

bool ottd_host_music_playing(void) {
    return atomic_load(&playing);
}

void ottd_host_music_volume(int v) {
    atomic_store(&volume, v < 0 ? 0 : v > 127 ? 127 : v);
}

unsigned ottd_music_peak(void) {
    return atomic_exchange(&music_peak, 0);
}

void ottd_music_mix(int16_t* samples, int frames) {
    if (!ready || !TRY_LOCK()) {
        return;
    }
    static int16_t half[256 * 2];
    // 3/4 of the chip's level at the loudest setting: the loudest song of
    // OpenMSX then stays under half of the range, with room for the effects.
    const int gain = atomic_load(&volume) * 3;  // of 127 * 4
    unsigned  peak = 0;
    while (frames > 0) {
        const int n = frames > 512 ? 256 : (frames + 1) / 2;
        ottd_midi_render(half, (unsigned)n);
        for (int i = 0; i < n; i++) {
            for (int c = 0; c < 2; c++) {
                const int music = half[2 * i + c] * gain / (127 * 4);
                const unsigned level = (unsigned)(music < 0 ? -music : music);
                peak = level > peak ? level : peak;
                for (int twice = 0; twice < 2 && 2 * i + twice < frames; twice++) {
                    int16_t*  out = &samples[(2 * i + twice) * 2 + c];
                    const int sum = *out + music;
                    *out          = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
                }
            }
        }
        samples += n * 4;
        frames  -= n * 2;
    }
    if (!ottd_midi_playing()) {
        atomic_store(&playing, false);
    }
    UNLOCK();
    if (peak > atomic_load(&music_peak)) {
        atomic_store(&music_peak, peak);
    }
}
