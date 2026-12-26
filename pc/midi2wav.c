// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The badge's music on the PC: play MIDI files through port/app/ottd_midi.c
// and write what the badge would play as a WAV file, with the numbers of each
// song (length, notes, loudest sample, time to make it).
//
//   pc/build-midi2wav.sh && host/pc/midi2wav <rate> <out.wav or -> <song.mid>...
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ottd_midi.h"

static void le(FILE* f, unsigned value, int bytes) {
    for (int i = 0; i < bytes; i++) {
        fputc((int)(value >> (8 * i) & 0xFF), f);
    }
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s <rate> <out.wav or -> <song.mid>...\n", argv[0]);
        return 2;
    }
    const unsigned rate = (unsigned)atoi(argv[1]);
    FILE*          out  = strcmp(argv[2], "-") == 0 ? NULL : fopen(argv[2], "wb");
    if (!ottd_midi_init(rate)) {
        return 1;
    }
    if (out != NULL) {
        fseek(out, 44, SEEK_SET);
    }
    unsigned long total = 0;
    for (int i = 3; i < argc; i++) {
        FILE* f = fopen(argv[i], "rb");
        if (f == NULL) {
            perror(argv[i]);
            return 1;
        }
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        rewind(f);
        unsigned char* data = malloc((size_t)size);
        if (fread(data, 1, (size_t)size, f) != (size_t)size) {
            return 1;
        }
        fclose(f);
        uint32_t played0, stolen0, played, stolen;
        ottd_midi_counts(&played0, &stolen0);
        if (!ottd_midi_play(data, (size_t)size)) {
            printf("%-40s NOT PLAYED\n", argv[i]);
            free(data);
            continue;
        }
        static int16_t block[256 * 2];
        unsigned long  frames = 0;
        int            peak   = 0;
        const clock_t  start  = clock();
        // To the song's end, and 1 s more for the last notes.
        unsigned       after  = rate / 256;
        while ((ottd_midi_playing() || after-- > 0) && frames < rate * 1200ul) {
            ottd_midi_render(block, 256);
            for (int s = 0; s < 512; s++) {
                peak = abs(block[s]) > peak ? abs(block[s]) : peak;
            }
            if (out != NULL) {
                fwrite(block, 4, 256, out);
            }
            frames += 256;
        }
        const double ms = (clock() - start) * 1000.0 / CLOCKS_PER_SEC;
        ottd_midi_counts(&played, &stolen);
        printf("%-40s %6ld bytes %5.1f s %5u notes %4u ended early, loudest %5d, %5.1f ms for a minute\n",
               strrchr(argv[i], '/') ? strrchr(argv[i], '/') + 1 : argv[i], size, (double)frames / rate,
               (unsigned)(played - played0), (unsigned)(stolen - stolen0), peak, ms * 60.0 * rate / frames);
        total += frames;
        ottd_midi_stop();
        free(data);
    }
    if (out != NULL) {
        rewind(out);
        fwrite("RIFF", 1, 4, out);
        le(out, 36 + (unsigned)total * 4, 4);
        fwrite("WAVEfmt ", 1, 8, out);
        le(out, 16, 4);
        le(out, 1, 2);
        le(out, 2, 2);
        le(out, rate, 4);
        le(out, rate * 4, 4);
        le(out, 4, 2);
        le(out, 16, 2);
        fwrite("data", 1, 4, out);
        le(out, (unsigned)total * 4, 4);
        fclose(out);
    }
    return 0;
}
