// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The player's folder and the first settings. See ottd_first_run.h.

#include "ottd_first_run.h"
#include <stdio.h>
#include <sys/stat.h>

// What differs from the game's own defaults: the panel's size, the set by
// name, a sprite cache that fits, no autosave (a save stops the game for 2 to
// 3 seconds), no computer players and a 256x256 map.
static const char first_settings[] =
    "[misc]\n"
    "resolution = 800,480\n"
    "graphicsset = OpenGFX\n"
    "sprite_cache_size = 4\n"
    "\n"
    "[gui]\n"
    "autosave = off\n"
    "\n"
    "[difficulty]\n"
    "max_no_competitors = 0\n"
    "\n"
    "[game_creation]\n"
    "map_x = 8\n"
    "map_y = 8\n";

bool ottd_first_run(const char* game_dir) {
    char path[300];
    mkdir(game_dir, 0777);
    snprintf(path, sizeof(path), "%s/openttd.cfg", game_dir);
    struct stat st;
    if (stat(path, &st) == 0) {
        return true;  // the player's own: never replaced
    }
    FILE* f = fopen(path, "w");
    if (f == NULL) {
        return false;
    }
    const bool ok = fputs(first_settings, f) >= 0;
    return fclose(f) == 0 && ok;
}

bool ottd_data_in(const char* dir) {
    char path[300];
    struct stat st;
    snprintf(path, sizeof(path), "%s/data/openttdd.grf", dir);
    return stat(path, &st) == 0;
}
