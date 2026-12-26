// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The first bytes of openttd.plg, and of the plugin area once it is loaded.
// The plugin is a raw image, linked to run at the address of the app's
// plugin area (plugin.ld) and against the app's own symbols: loading it is a
// copy, with no relocation and no symbol table. The app checks this head
// before it loads the rest. The method is tanmatsu-scummvm's and
// tanmatsu-rct's; this file is written for this port.
#pragma once

#include <stdint.h>

#define OTTD_PLUGIN_MAGIC   0x4454544Fu  // "OTTD"
#define OTTD_PLUGIN_VERSION 1u
// link_plugin.py writes the SHA-256 of the app's ELF file over this text.
#define OTTD_PLUGIN_SHA_MARK "ottd-plugin-sha-mark-0123456789abcdef0123456789abcdef0123456789a"

typedef void (*ottd_plugin_func_t)(void);

typedef struct {
    uint32_t magic;
    uint32_t version;
    // The app's ELF SHA-256 in hex, as esp_app_get_elf_sha256() gives it. The
    // plugin calls the app's functions at fixed addresses: with any other
    // build of the app it would crash.
    char     app_sha256[68];
    uint32_t address;   // where the image must be: the plugin area
    uint32_t file_end;  // address + the size of the file
    uint32_t end;       // file_end + .bss
    const ottd_plugin_func_t* ctors;
    const ottd_plugin_func_t* ctors_end;
    // The unwind tables of the plugin's code, closed by a zero word: the app
    // gives them to __register_frame_info(), or no exception gets through a
    // function of the plugin.
    const void* eh_frame;
    int (*entry)(void);
} ottd_plugin_head_t;
