// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The player's folder (settings, saved games) is apart from the game's data,
// which an update of the app replaces. Shared by the badge and the PC build.
#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Make the player's folder, and its openttd.cfg when there is none. An
/// existing openttd.cfg is not touched. False when the file cannot be made.
bool ottd_first_run(const char* game_dir);
/// True when this folder has the game's data (data/openttdd.grf).
bool ottd_data_in(const char* dir);

#ifdef __cplusplus
}
#endif
