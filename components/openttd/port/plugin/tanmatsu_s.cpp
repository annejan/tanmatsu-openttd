// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The sound driver of OpenTTD for the Tanmatsu, after src/sound/sdl_s.cpp:
// the app's audio task asks for samples, the engine's mixer makes them.

#include "stdafx.h"
#include "mixer.h"
#include "sound/sound_driver.hpp"
#include "ottd_host.h"

class SoundDriver_Tanmatsu : public SoundDriver {
public:
	/* virtual */ const char *Start(const char * const *param);
	/* virtual */ void Stop();
	/* virtual */ const char *GetName() const { return "tanmatsu"; }
};

class FSoundDriver_Tanmatsu : public SoundDriverFactory<FSoundDriver_Tanmatsu> {
public:
	static const int priority = 1;
	/* virtual */ const char *GetName() { return "tanmatsu"; }
	/* virtual */ const char *GetDescription() { return "Tanmatsu Sound Driver"; }
	/* virtual */ Driver *CreateInstance() { return new SoundDriver_Tanmatsu(); }
};

static FSoundDriver_Tanmatsu iFSoundDriver_Tanmatsu;

/* On the app's audio task, as SDL's callback is on SDL's thread. */
static void FillSoundBuffer(int16_t *samples, int frames)
{
	MxMixSamples(samples, frames);
}

const char *SoundDriver_Tanmatsu::Start(const char * const *parm)
{
	unsigned rate = ottd_host_audio_rate();
	if (rate == 0) return "No sound on this machine";
	MxInitialize(rate);
	if (!ottd_host_audio_start(FillSoundBuffer)) return "The sound did not start";
	return NULL;
}

void SoundDriver_Tanmatsu::Stop()
{
	ottd_host_audio_stop();
}
