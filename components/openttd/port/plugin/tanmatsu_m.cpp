// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The music driver of OpenTTD for the Tanmatsu: the engine names a MIDI file
// of the music set, the app plays it (port/app/ottd_music.c).

#include "stdafx.h"
#include "music/music_driver.hpp"
#include "ottd_host.h"

class MusicDriver_Tanmatsu : public MusicDriver {
public:
	/* virtual */ const char *Start(const char * const *param) { return NULL; }
	/* virtual */ void Stop() { ottd_host_music_stop(); }
	/* virtual */ void PlaySong(const char *filename) { ottd_host_music_play(filename); }
	/* virtual */ void StopSong() { ottd_host_music_stop(); }
	/* virtual */ bool IsSongPlaying() { return ottd_host_music_playing(); }
	/* virtual */ void SetVolume(byte vol) { ottd_host_music_volume(vol); }
	/* virtual */ const char *GetName() const { return "tanmatsu"; }
};

class FMusicDriver_Tanmatsu : public MusicDriverFactory<FMusicDriver_Tanmatsu> {
public:
	static const int priority = 1;
	/* virtual */ const char *GetName() { return "tanmatsu"; }
	/* virtual */ const char *GetDescription() { return "Tanmatsu Music Driver"; }
	/* virtual */ Driver *CreateInstance() { return new MusicDriver_Tanmatsu(); }
};

static FMusicDriver_Tanmatsu iFMusicDriver_Tanmatsu;
