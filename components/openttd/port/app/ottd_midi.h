// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// A MIDI file player on one emulated OPL3 chip: 18 voices of two operators,
// General MIDI instruments from a GENMIDI bank. No lock and no thread of its
// own: the caller keeps play, stop and render apart (ottd_music.c on the
// badge; one thread on the PC).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Make the chip, at this rate. False without memory.
bool ottd_midi_init(unsigned chip_rate);
/// Start a song (a standard MIDI file of type 0 or 1). `data` stays the
/// caller's and must stay as it is while the song plays.
bool ottd_midi_play(const uint8_t* data, size_t size);
void ottd_midi_stop(void);
/// False after the song's last event, and after ottd_midi_stop().
bool ottd_midi_playing(void);
/// `frames` stereo frames at the chip's rate. Silence, at no cost, when no
/// song plays and the last notes have ended.
void ottd_midi_render(int16_t* out, unsigned frames);
/// Notes started since the start, and notes ended early for a new one.
void ottd_midi_counts(uint32_t* played, uint32_t* stolen);

#ifdef __cplusplus
}
#endif
