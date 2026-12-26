// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The operating system's side of OpenTTD on the Tanmatsu, in place of
// src/os/unix/unix.cpp and crashlog_unix.cpp, after those files: the engine's
// entry, the folder on the card, sleep, and the messages, which go to the
// app's log.

#include "stdafx.h"
#include "openttd.h"
#include "crashlog.h"
#include "functions.h"
#include "core/random_func.hpp"
#include "fios.h"
#include "ottd_host.h"

#include <dirent.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <time.h>

bool FiosIsRoot(const char *path)
{
	return path[1] == '\0';
}

void FiosGetDrives()
{
}

bool FiosGetDiskFreeSpace(const char *path, uint64 *tot)
{
	/* Asking a FAT card for its free space reads the whole table. */
	return false;
}

bool FiosIsValidFile(const char *path, const struct dirent *ent, struct stat *sb)
{
	char filename[MAX_PATH];
	int res = snprintf(filename, lengthof(filename), "%s%s", path, ent->d_name);

	/* Could we fully concatenate the path and filename? */
	if (res >= (int)lengthof(filename) || res < 0) return false;

	return stat(filename, sb) == 0;
}

bool FiosIsHiddenFile(const struct dirent *ent)
{
	return ent->d_name[0] == '.';
}

const char *FS2OTTD(const char *name) { return name; }
const char *OTTD2FS(const char *name) { return name; }

void ShowInfo(const char *str)
{
	ottd_host_log(str);
}

void ShowOSErrorBox(const char *buf, bool system)
{
	ottd_host_log(buf);
	ottd_host_error(buf);
}

bool GetClipboardContents(char *buffer, size_t buff_len)
{
	return false;
}

void CSleep(int milliseconds)
{
	ottd_host_sleep_ms(milliseconds);
}

/* The crash record is the app's (tpk_crashlog). */
/* static */ void CrashLog::InitialiseCrashLog()
{
}

extern "C" char *ottd_getcwd(char *buffer, size_t size)
{
	if (size < 2) return NULL;
	buffer[0] = '/';
	buffer[1] = '\0';
	return buffer;
}

extern "C" int ottd_chdir(const char *path)
{
	return 0;
}

/* debug.cpp writes its lines to stderr with fprintf(): its fprintf is this
 * one (CMakeLists.txt), and the lines go to the app's log. */
extern "C" int ottd_debug_fprintf(FILE *f, const char *format, ...)
{
	va_list va;
	va_start(va, format);
	int n;
	if (f == stderr) {
		char line[1100];
		n = vsnprintf(line, sizeof(line), format, va);
		size_t len = strlen(line);
		if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
		ottd_host_log(line);
	} else {
		n = vfprintf(f, format, va);
	}
	va_end(va);
	return n;
}

extern "C" int ottd_engine_main(void)
{
	static char dir[MAX_PATH], config[MAX_PATH], exe[MAX_PATH];
	snprintf(dir, sizeof(dir), "%s", ottd_host_dir());
	snprintf(config, sizeof(config), "%s/openttd.cfg", dir);
	snprintf(exe, sizeof(exe), "%s/openttd", dir);

	/* Sound only with a set of sounds on the card: without one the amplifier
	 * would be on for nothing. */
	static char sfx[MAX_PATH];
	struct stat sb;
	snprintf(sfx, sizeof(sfx), "%s/data/opensfx/opensfx.cat", dir);
	bool sound = stat(sfx, &sb) == 0 && ottd_host_audio_rate() != 0;

	static char a_c[] = "-c", a_v[] = "-v", a_tan[] = "tanmatsu", a_s[] = "-s", a_m[] = "-m", a_null[] = "null",
		a_b[] = "-b", a_8bpp[] = "8bpp-optimized", a_d[] = "-d", a_level[] = "misc=1,grf=1,driver=1,sl=1";
	char *argv[] = { exe, a_c, config, a_v, a_tan, a_s, sound ? a_tan : a_null, a_m, a_null, a_b, a_8bpp, a_d, a_level, NULL };

	SetRandomSeed((uint32)time(NULL) ^ (uint32)ottd_host_time_us());
	return ttd_main(lengthof(argv) - 1, argv);
}
