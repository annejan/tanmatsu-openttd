// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The game's music (ottd_music.c). The engine's side is in ottd_host.h:
// ottd_host_music_play(), _stop(), _playing() and _volume().
#pragma once
#include <stdbool.h>
#include <stdint.h>

/// Make the synthesizer for sound of this rate. False without memory.
bool ottd_music_init(unsigned output_rate);
/// Add the music to `frames` stereo frames. For the audio task.
void ottd_music_mix(int16_t* samples, int frames);
/// The loudest music sample since the last call.
unsigned ottd_music_peak(void);
