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

#undef fopen
/* Every fopen() and fclose() of the engine comes here (the linker's --wrap; a
 * macro does not do it, because stdafx.h has its own "#define fopen"). The C
 * library gives a file a buffer of 128 bytes, which is not at a multiple of
 * 64: the card's driver then reads each sector by itself into a buffer of its
 * own (sdmmc_read_sectors). A file that is read gets one of these, 4 KB at a
 * multiple of 64: one command for 8 sectors, straight into it. Larger does not
 * pay: a seek drops the buffer, and a sprite that is loaded during the game
 * is a seek and a short read. */
static const int FILE_BUFFERS = 6;
static const size_t FILE_BUFFER_SIZE = 4096;
static char _file_buffer[FILE_BUFFERS][FILE_BUFFER_SIZE] __attribute__((aligned(64)));
static FILE *_file_buffer_user[FILE_BUFFERS];

extern "C" FILE *__real_fopen(const char *path, const char *mode);
extern "C" int __real_fclose(FILE *f);

extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
	FILE *f = __real_fopen(path, mode);
	if (f == NULL || mode[0] != 'r' || strchr(mode, '+') != NULL) return f;
	for (int i = 0; i < FILE_BUFFERS; i++) {
		if (_file_buffer_user[i] == NULL) {
			if (setvbuf(f, _file_buffer[i], _IOFBF, FILE_BUFFER_SIZE) == 0) _file_buffer_user[i] = f;
			break;
		}
	}
	return f;
}

extern "C" int __wrap_fclose(FILE *f)
{
	int res = __real_fclose(f);
	for (int i = 0; i < FILE_BUFFERS; i++) {
		if (_file_buffer_user[i] == f) _file_buffer_user[i] = NULL;
	}
	return res;
}

/* The engine makes two of its search paths with getcwd() and chdir(): the
 * working directory, which is "/" here (and so is not searched), and the
 * directory of the program, to which it changes for a moment. The program's
 * name is given as a file in the folder of the data that came with the app
 * (ottd_engine_main), so that folder is searched, and before the game's own
 * folder (GLOBAL_DATA_DIR). */
static char _cwd[MAX_PATH] = "/";

extern "C" char *ottd_getcwd(char *buffer, size_t size)
{
	if (size < strlen(_cwd) + 1) return NULL;
	strcpy(buffer, _cwd);
	return buffer;
}

extern "C" int ottd_chdir(const char *path)
{
	snprintf(_cwd, sizeof(_cwd), "%s", path[0] != '\0' ? path : "/");
	return 0;
}

/* ini.cpp writes the settings to openttd.cfg.new and renames that over
 * openttd.cfg. On the card (FAT) a rename over an existing file fails, so the
 * settings were never kept: the plugin's rename() is this one (--wrap), which
 * removes the old file first. */
extern "C" int __real_rename(const char *from, const char *to);

extern "C" int __wrap_rename(const char *from, const char *to)
{
	if (__real_rename(from, to) == 0) return 0;
	struct stat sb;
	if (stat(from, &sb) != 0) return -1;
	unlink(to);
	return __real_rename(from, to);
}

/* A file of the game's data: in the folder that came with the app, or else in
 * the game's folder. */
static bool DataFile(const char *name)
{
	char path[MAX_PATH];
	struct stat sb;
	const char *data = ottd_host_data_dir();
	if (data != NULL) {
		snprintf(path, sizeof(path), "%s/%s", data, name);
		if (stat(path, &sb) == 0) return true;
	}
	snprintf(path, sizeof(path), "%s/%s", ottd_host_dir(), name);
	return stat(path, &sb) == 0;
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
	const char *data = ottd_host_data_dir();
	snprintf(exe, sizeof(exe), "%s/openttd", data != NULL ? data : "");

	/* Sound only with a set of sounds on the card: without one the amplifier
	 * would be on for nothing. Music only with sound, and with the songs. */
	bool sound = DataFile("data/opensfx/opensfx.cat") && ottd_host_audio_rate() != 0;
	bool music = sound && DataFile("gm/openmsx/openmsx.obm");

	static char a_c[] = "-c", a_v[] = "-v", a_tan[] = "tanmatsu", a_s[] = "-s", a_m[] = "-m", a_null[] = "null",
		a_b[] = "-b", a_8bpp[] = "8bpp-optimized", a_d[] = "-d", a_level[] = "misc=1,grf=1,driver=1,sl=1";
	/* The sounds set by name: of two sets without a missing file the engine
	 * takes the first that it finds, and NoSound has no file to miss. */
	static char a_S[] = "-S", a_sfx[] = "OpenSFX", a_nosound[] = "NoSound";
	static char a_M[] = "-M", a_msx[] = "OpenMSX", a_nomusic[] = "NoMusic";
	char *argv[] = { exe, a_c, config, a_v, a_tan, a_s, sound ? a_tan : a_null, a_S, sound ? a_sfx : a_nosound,
			a_m, music ? a_tan : a_null, a_M, music ? a_msx : a_nomusic, a_b, a_8bpp, a_d, a_level, NULL };

	SetRandomSeed((uint32)time(NULL) ^ (uint32)ottd_host_time_us());
	return ttd_main(lengthof(argv) - 1, argv);
}
