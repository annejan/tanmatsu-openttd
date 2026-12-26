// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// What the app (in flash) gives the engine (a plugin in PSRAM). The engine
// includes no ESP-IDF header: everything of the badge is behind these calls.
// host/pc has the same calls for a PC, to test the engine's side there.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    OTTD_IN_SCANCODE,  // code: the BSP's scancode (PC set 1), with its release bit 0x80
    OTTD_IN_SPACE_L,   // code: 1 is down. The three keys below the space bar
    OTTD_IN_SPACE_M,
    OTTD_IN_SPACE_R,
    OTTD_IN_POWER,
    OTTD_IN_MOUSE,  // dx, dy, wheel, buttons (1 left, 2 right, 4 middle), changed
};

typedef struct {
    int64_t  t;  // microseconds since start
    uint32_t code;
    int16_t  dx, dy;
    int8_t   wheel;
    uint8_t  buttons, changed;
    uint8_t  kind;
} ottd_input_t;

// The next input event; false when there is none.
bool ottd_host_input(ottd_input_t* out);
// For the test script: one event of the badge (a key, a space-bar key, the
// volume keys, a report of the USB mouse), which then takes the same way as a
// real one. The lines are in port/app/ottd_input_map.h. False: not known, or
// a release build.
bool ottd_host_test_input(const char* line);
// Music: a MIDI file of the music set through the app's synthesizer. False
// when the file cannot be played. The volume is the engine's, 0 to 127.
bool ottd_host_music_play(const char* path);
void ottd_host_music_stop(void);
bool ottd_host_music_playing(void);
void ottd_host_music_volume(int volume);
// For the test script: a tone of this frequency over the game's sound; 0 ends it.
void ottd_host_test_tone(int hz);

// The game's folder, without a slash at its end: "/sd/openttd" on the badge.
const char* ottd_host_dir(void);
// The folder with the game's data that came with the app, or NULL when there
// is none: "/sd/apps/com.annejan.openttd" on the badge, where the app
// repository puts it. The engine looks there first and then in the game's
// folder; it writes only in the game's folder.
const char* ottd_host_data_dir(void);
// One line to the log.
void    ottd_host_log(const char* line);
// A message for the player, shown when the engine stops on an error.
void    ottd_host_error(const char* text);
int64_t ottd_host_time_us(void);
void    ottd_host_sleep_ms(unsigned ms);
// "Still at work": holds off the stall record during long steps.
void    ottd_host_alive(void);
int*    ottd_host_errno(void);
// Free memory: all of it, the largest block, and the internal RAM.
void    ottd_host_memory(unsigned* psram_free, unsigned* psram_block, unsigned* internal_free);

// The picture: 8 bits a pixel with a palette of 256 colours. A second call
// changes the size. False: this size is not possible.
bool ottd_host_video_start(int width, int height);
// count colours from `first`: red, green, blue and one unused byte each.
void ottd_host_palette(const uint8_t* rgbx, int first, int count);
// The changed pixels of one row: from `left` up to `right`. left >= right: none.
typedef struct {
    int16_t left, right;
} ottd_span_t;
// Shows the picture. `spans` has one entry for each row of the picture; only
// the rows from `first_row` up to `end_row` have changed pixels since the last
// call (none when they are equal: only colours changed). After
// ottd_host_palette() the app gives the pixels of the changed colours their
// new colour in every row.
void ottd_host_present(const uint8_t* bits, int pitch, int first_row, int end_row, const ottd_span_t* spans);
// Writes the picture that was shown last to <dir>/shots/<name> (.raw on the
// badge, .ppm on a PC).
bool ottd_host_shot(const char* name);
// Counts for the heartbeat line: game ticks, their time and the drawing time
// since the last call.
void ottd_host_frame_stats(unsigned ticks, unsigned tick_us, unsigned draw_us);

// Sound: the rate in Hz of the samples that the app asks for, 0 without
// sound. `fill` makes `frames` stereo frames of 16 bits; the app calls it
// from its audio task until ottd_host_audio_stop().
unsigned ottd_host_audio_rate(void);
bool     ottd_host_audio_start(void (*fill)(int16_t* samples, int frames));
void     ottd_host_audio_stop(void);

// The engine's entry (port/plugin/tanmatsu_os.cpp), named in the plugin's head.
int ottd_engine_main(void);

#ifdef __cplusplus
}
#endif
