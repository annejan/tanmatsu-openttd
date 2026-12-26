// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// A MIDI file player on one emulated OPL3 chip (components/dbopl), for the
// songs of OpenMSX. See ottd_midi.h.
//
// The instruments are a GENMIDI bank, the format of the Doom engine's sound
// library: a header of 8 bytes ("#OPL_II#") and 175 instruments of 36 bytes,
// 128 of General MIDI and then the drums of notes 35 to 81. An instrument:
//   0  flags (16 bits): 1 a fixed note, 4 two voices (the second is not used here)
//   2  fine tuning, 3 the fixed note
//   4  two voices of 16 bytes: the modulator's six register values (0x20,
//      0x60, 0x80, 0xE0, the key scale bits of 0x40, the level bits of 0x40),
//      the feedback register (0xC0), the carrier's six, one unused byte and
//      the note offset (16 bits, signed).
// The bank here is Freedoom's (genmidi_freedoom.h, BSD-3-Clause).

#include "ottd_midi.h"
#include <math.h>
#include <string.h>
#include "dbopl_c.h"
#include "genmidi_freedoom.h"

#define VOICES   18
#define CHANNELS 16
#define TRACKS   32
#define DRUMS    9  // the MIDI channel of the drums
// A song that ended: the chip still runs for this many seconds (the release
// of the last notes), then render() gives silence and costs nothing.
#define TAIL_SECONDS 2

typedef struct {
    const uint8_t* at;
    const uint8_t* end;
    uint32_t       tick;  // of its next event
    uint8_t        status;
    bool           done;
} track_t;

typedef struct {
    uint8_t program, volume, expression, pan;
    int16_t bend;  // in 1/64 of a semitone
    bool    pedal;
} channel_t;

typedef struct {
    const uint8_t* instrument;  // NULL: never used
    uint8_t        channel, key, velocity;
    bool           on, held;  // held: the key is up and the pedal keeps it
    uint8_t        b0;        // what register 0xB0 has without the key bit
    uint32_t       age;
} voice_t;

static dbopl_t*  chip;
static unsigned  rate;
static track_t   tracks[TRACKS];
static int       track_count;
static unsigned  division;
static uint32_t  tempo;  // us for a quarter note
static uint32_t  tick;
static uint64_t  part;  // of a frame, in units of 1 / (division * 1000000)
static uint32_t  wait;  // frames to the next event
static bool      playing;
static uint32_t  tail;
static channel_t channels[CHANNELS];
static voice_t   voices[VOICES];
static uint32_t  age;
static uint16_t  fnum[12 * 64];
static uint8_t   quieter[128];  // steps of 0.75 dB for a MIDI volume
static uint32_t  notes_played, notes_stolen;

static const uint8_t operator_of[9] = {0, 1, 2, 8, 9, 10, 16, 17, 18};

static void reg(int voice, unsigned r, unsigned value) {
    dbopl_write(chip, (voice >= 9 ? 0x100u : 0u) + r, value);
}

// A register of an operator: `second` is the carrier.
static void op_reg(int voice, bool second, unsigned r, unsigned value) {
    reg(voice, r + operator_of[voice % 9] + (second ? 3 : 0), value);
}

static void chip_reset(void) {
    for (unsigned r = 0x20; r < 0xF6; r++) {
        // Levels at the quietest, the rest 0.
        const unsigned value = r >= 0x40 && r < 0x56 ? 0x3F : 0;
        dbopl_write(chip, r, value);
        dbopl_write(chip, 0x100 + r, value);
    }
    dbopl_write(chip, 0x105, 0x01);  // OPL3: 18 voices and stereo
    dbopl_write(chip, 0x104, 0x00);  // no voices of four operators
    dbopl_write(chip, 0x01, 0x20);   // the operators' waveforms can be chosen
    dbopl_write(chip, 0x08, 0x40);
    dbopl_write(chip, 0xBD, 0x00);   // no rhythm mode: the drums are instruments
    memset(voices, 0, sizeof(voices));
}

static void channels_reset(void) {
    for (int c = 0; c < CHANNELS; c++) {
        channels[c] = (channel_t){.program = 0, .volume = 100, .expression = 127, .pan = 64, .bend = 0, .pedal = false};
    }
}

bool ottd_midi_init(unsigned chip_rate) {
    if (chip == NULL) {
        chip = dbopl_new(chip_rate);
        if (chip == NULL) {
            return false;
        }
        rate = chip_rate;
        // The F-numbers of one octave (the notes 60 to 71 in block 4), in
        // steps of 1/64 of a semitone: frequency * 2^(20 - block) / 49716.
        for (int i = 0; i < 12 * 64; i++) {
            fnum[i] = (uint16_t)lrint(440.0 * pow(2.0, (i / 64.0 - 9.0) / 12.0) * 65536.0 / 49716.0);
        }
        // A MIDI volume as steps of the chip's level register (0.75 dB each).
        quieter[0] = 63;
        for (int v = 1; v < 128; v++) {
            const long steps = lrint(-40.0 * log10(v / 127.0) / 0.75);
            quieter[v]       = (uint8_t)(steps > 63 ? 63 : steps);
        }
        chip_reset();
    }
    return true;
}

// ---- The voices -------------------------------------------------------------

static void voice_level(int v) {
    const voice_t*   voice   = &voices[v];
    const channel_t* channel = &channels[voice->channel];
    const uint8_t*   data    = voice->instrument + 4;
    // The velocity counts for half of what the channel's volume counts for:
    // an FM instrument also gets duller when it gets quieter.
    const unsigned less = quieter[voice->velocity] / 2 + quieter[channel->volume * channel->expression / 127];
    unsigned       level = (data[12] & 0x3Fu) + less;
    op_reg(v, true, 0x40, (data[11] & 0xC0u) | (level > 63 ? 63 : level));
    if (data[6] & 1) {
        // Both operators are heard (no modulation): both get quieter.
        level = (data[5] & 0x3Fu) + less;
        op_reg(v, false, 0x40, (data[4] & 0xC0u) | (level > 63 ? 63 : level));
    }
}

static void voice_pitch(int v) {
    voice_t*       voice = &voices[v];
    const uint8_t* ins   = voice->instrument;
    int            note  = voice->key;
    if (ins[0] & 1) {
        note = ins[3];
    } else {
        if (voice->channel == DRUMS) {
            note = 60;
        }
        note += (int16_t)(ins[18] | ins[19] << 8);
    }
    // The bank counts its notes an octave below MIDI: the player it was made
    // for (DMX, and Chocolate Doom's i_oplmusic.c after it) sounds note 0 at
    // 16.35 Hz, which is MIDI note 12. That holds for the fixed notes too.
    note += 12;
    int pitch = note * 64 + (voice->channel == DRUMS ? 0 : channels[voice->channel].bend);
    pitch     = pitch < 0 ? 0 : pitch > 127 * 64 ? 127 * 64 : pitch;
    int      block = pitch / (12 * 64) - 1;
    unsigned f     = fnum[pitch % (12 * 64)];
    if (block < 0) {
        f >>= -block;
        block = 0;
    } else if (block > 7) {
        f <<= block - 7;
        f     = f > 1023 ? 1023 : f;
        block = 7;
    }
    reg(v, 0xA0 + v % 9, f & 0xFF);
    voice->b0 = (uint8_t)(block << 2 | f >> 8);
    reg(v, 0xB0 + v % 9, voice->b0 | (voice->on ? 0x20 : 0));
}

static void voice_pan(int v) {
    const uint8_t pan  = channels[voices[v].channel].pan;
    const uint8_t side = pan < 40 ? 0x10 : pan > 88 ? 0x20 : 0x30;  // left, right, both
    reg(v, 0xC0 + v % 9, (voices[v].instrument[4 + 6] & 0x0Fu) | side);
}

static void voice_off(int v) {
    if (voices[v].on) {
        voices[v].on   = false;
        voices[v].held = false;
        voices[v].age  = ++age;
        reg(v, 0xB0 + v % 9, voices[v].b0);
    }
}

static void note_off(int channel, int key) {
    for (int v = 0; v < VOICES; v++) {
        if (voices[v].on && !voices[v].held && voices[v].channel == channel && voices[v].key == key) {
            if (channels[channel].pedal) {
                voices[v].held = true;
            } else {
                voice_off(v);
            }
        }
    }
}

static void note_on(int channel, int key, int velocity) {
    const uint8_t* ins;
    if (channel == DRUMS) {
        if (key < 35 || key > 81) {
            return;
        }
        ins = genmidi_freedoom + 8 + (128 + key - 35) * 36;
    } else {
        ins = genmidi_freedoom + 8 + channels[channel].program * 36;
    }
    // A voice that is silent for the longest time; without one, the note that
    // sounds for the longest time ends.
    int best = 0;
    for (int v = 1; v < VOICES; v++) {
        if (voices[v].on != voices[best].on ? !voices[v].on : voices[v].age < voices[best].age) {
            best = v;
        }
    }
    if (voices[best].on) {
        voice_off(best);
        notes_stolen++;
    }
    voice_t* voice = &voices[best];
    if (voice->instrument != ins) {
        const uint8_t* data = ins + 4;
        voice->instrument   = ins;
        for (int o = 0; o < 2; o++) {
            const uint8_t* op = data + o * 7;
            op_reg(best, o, 0x40, 0x3F);  // quiet while the others change
            op_reg(best, o, 0x20, op[0]);
            op_reg(best, o, 0x60, op[1]);
            op_reg(best, o, 0x80, op[2]);
            op_reg(best, o, 0xE0, op[3]);
        }
        // The modulator's level is the instrument's own, unless it is heard itself.
        op_reg(best, false, 0x40, (data[4] & 0xC0u) | (data[5] & 0x3Fu));
    }
    voice->channel  = (uint8_t)channel;
    voice->key      = (uint8_t)key;
    voice->velocity = (uint8_t)velocity;
    voice->held     = false;
    voice->on       = true;
    voice->age      = ++age;
    voice_pan(best);
    voice_level(best);
    voice_pitch(best);
    notes_played++;
}

static void all_off(void) {
    for (int v = 0; v < VOICES; v++) {
        voice_off(v);
    }
}

static void control(int channel, int number, int value) {
    channel_t* c = &channels[channel];
    switch (number) {
        case 7:  c->volume = (uint8_t)value; break;
        case 11: c->expression = (uint8_t)value; break;
        case 10: c->pan = (uint8_t)value; break;
        case 64:
            c->pedal = value >= 64;
            if (!c->pedal) {
                for (int v = 0; v < VOICES; v++) {
                    if (voices[v].held && voices[v].channel == channel) {
                        voice_off(v);
                    }
                }
            }
            return;
        case 120:
        case 123:
            for (int v = 0; v < VOICES; v++) {
                if (voices[v].channel == channel) {
                    voice_off(v);
                }
            }
            return;
        case 121:
            c->expression = 127;
            c->bend       = 0;
            c->pedal      = false;
            break;
        default: return;
    }
    for (int v = 0; v < VOICES; v++) {
        if (voices[v].on && voices[v].channel == channel) {
            if (number == 10) {
                voice_pan(v);
            } else {
                voice_level(v);
                voice_pitch(v);
            }
        }
    }
}

// ---- The file ---------------------------------------------------------------

static uint32_t number(track_t* t) {
    uint32_t value = 0;
    while (t->at < t->end) {
        const uint8_t b = *t->at++;
        value           = value << 7 | (b & 0x7Fu);
        if (!(b & 0x80)) {
            break;
        }
    }
    return value;
}

// The next event of a track; then the tick of the one after it.
static void event(track_t* t) {
    if (t->at >= t->end) {
        t->done = true;
        return;
    }
    uint8_t status = *t->at;
    if (status & 0x80) {
        t->at++;
    } else {
        status = t->status;  // the same kind as the last one
    }
    if (status == 0xFF) {
        const uint8_t  kind   = t->at < t->end ? *t->at++ : 0x2F;
        const uint32_t length = number(t);
        if (length > (uint32_t)(t->end - t->at)) {
            t->done = true;
            return;
        }
        if (kind == 0x51 && length == 3) {
            tempo = (uint32_t)t->at[0] << 16 | (uint32_t)t->at[1] << 8 | t->at[2];
        }
        t->at += length;
        if (kind == 0x2F) {
            t->done = true;
            return;
        }
    } else if (status == 0xF0 || status == 0xF7) {
        const uint32_t length = number(t);
        t->at                 = length > (uint32_t)(t->end - t->at) ? t->end : t->at + length;
    } else if (status < 0x80) {
        t->done = true;  // not a MIDI track
        return;
    } else {
        const int kind    = status & 0xF0;
        const int channel = status & 0x0F;
        const int count   = kind == 0xC0 || kind == 0xD0 ? 1 : 2;
        if (t->end - t->at < count) {
            t->done = true;
            return;
        }
        const int a = t->at[0] & 0x7F;
        const int b = count == 2 ? t->at[1] & 0x7F : 0;
        t->at      += count;
        t->status   = status;
        switch (kind) {
            case 0x80: note_off(channel, a); break;
            case 0x90:
                note_off(channel, a);
                if (b != 0) {
                    note_on(channel, a, b);
                }
                break;
            case 0xB0: control(channel, a, b); break;
            case 0xC0: channels[channel].program = (uint8_t)a; break;
            case 0xE0:
                // Two semitones up and down, the range a file has without asking for another.
                channels[channel].bend = (int16_t)(((b << 7 | a) - 8192) * 128 / 8192);
                for (int v = 0; v < VOICES; v++) {
                    if (voices[v].on && voices[v].channel == channel) {
                        voice_pitch(v);
                    }
                }
                break;
            default: break;
        }
    }
    if (t->at >= t->end) {
        t->done = true;
    } else {
        t->tick += number(t);
    }
}

static uint32_t be(const uint8_t* p, int bytes) {
    uint32_t value = 0;
    for (int i = 0; i < bytes; i++) {
        value = value << 8 | p[i];
    }
    return value;
}

bool ottd_midi_play(const uint8_t* data, size_t size) {
    ottd_midi_stop();
    if (chip == NULL || size < 14 || memcmp(data, "MThd", 4) != 0) {
        return false;
    }
    const uint32_t header = be(data + 4, 4);
    const unsigned count  = be(data + 10, 2);
    division              = be(data + 12, 2);
    if (header < 6 || header > size - 8 || division == 0 || (division & 0x8000)) {
        return false;  // a file timed in film frames: not seen in a game's music
    }
    const uint8_t* at  = data + 8 + header;
    const uint8_t* end = data + size;
    track_count        = 0;
    while (end - at >= 8 && track_count < TRACKS && (unsigned)track_count < count) {
        const uint32_t length = be(at + 4, 4);
        if (length > (uint32_t)(end - at - 8)) {
            break;
        }
        if (memcmp(at, "MTrk", 4) == 0) {
            track_t* t = &tracks[track_count++];
            *t         = (track_t){.at = at + 8, .end = at + 8 + length};
            t->tick    = number(t);
        }
        at += 8 + length;
    }
    if (track_count == 0) {
        return false;
    }
    chip_reset();
    channels_reset();
    tempo   = 500000;
    tick    = 0;
    part    = 0;
    wait    = 0;
    playing = true;
    return true;
}

void ottd_midi_stop(void) {
    if (playing) {
        playing = false;
        all_off();
        tail = rate * TAIL_SECONDS;
    }
}

bool ottd_midi_playing(void) {
    return playing;
}

void ottd_midi_counts(uint32_t* played, uint32_t* stolen) {
    *played = notes_played;
    *stolen = notes_stolen;
}

// All events that are due; then the frames to the next one.
static void advance(void) {
    for (;;) {
        uint32_t next = UINT32_MAX;
        for (int i = 0; i < track_count; i++) {
            track_t* t = &tracks[i];
            while (!t->done && t->tick <= tick) {
                event(t);
            }
            if (!t->done && t->tick < next) {
                next = t->tick;
            }
        }
        if (next == UINT32_MAX) {
            ottd_midi_stop();
            return;
        }
        // The ticks to the next event as frames, with the rest kept.
        const uint64_t unit = (uint64_t)division * 1000000u;
        part               += (uint64_t)(next - tick) * tempo * rate;
        tick                = next;
        wait                = (uint32_t)(part / unit);
        part               %= unit;
        if (wait > 0) {
            return;
        }
    }
}

void ottd_midi_render(int16_t* out, unsigned frames) {
    while (frames > 0) {
        if (playing && wait == 0) {
            advance();
        }
        unsigned n = frames;
        if (playing) {
            n     = wait < n ? wait : n;
            wait -= n;
        } else if (tail == 0) {
            memset(out, 0, (size_t)frames * 2 * sizeof(int16_t));
            return;
        } else {
            n     = tail < n ? tail : n;
            tail -= n;
        }
        dbopl_generate(chip, out, n);
        out    += n * 2;
        frames -= n;
    }
}
