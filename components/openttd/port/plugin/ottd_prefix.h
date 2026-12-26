// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// In front of every file of the engine (-include).
#pragma once

// Headers that the compilers of 2010 included by themselves.
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif
// errno is a thread-local variable of the app's tasks, and the plugin has no
// thread-local storage of its own: it asks the app.
int* ottd_host_errno(void);
// The badge has no working directory: fileio.cpp gets "/" and keeps to the
// full paths that it makes from GLOBAL_DATA_DIR (tanmatsu_os.cpp).
char* ottd_getcwd(char* buffer, size_t size);
int   ottd_chdir(const char* path);
#ifdef __cplusplus
}
#endif
#undef errno
#define errno  (*ottd_host_errno())
#define getcwd ottd_getcwd
#define chdir  ottd_chdir
// The C library of the badge has no fdatasync(); ini.cpp saves the settings
// with it.
#define fdatasync(fd) fsync(fd)
