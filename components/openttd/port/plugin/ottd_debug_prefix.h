// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// In front of src/debug.cpp only (-include): its lines for stderr go to the
// app's log (tanmatsu_os.cpp).
#pragma once
#include <cstdio>
extern "C" int ottd_debug_fprintf(FILE* f, const char* format, ...);
#define fprintf ottd_debug_fprintf
