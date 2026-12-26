// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The head of the plugin (ottd_plugin_head.h). plugin.ld puts it first.

#include "ottd_plugin_head.h"

extern char __plugin_area[];
extern char __plugin_file_end[];
extern char __plugin_end[];
extern char __plugin_eh_frame[];
extern const ottd_plugin_func_t __plugin_ctors[];
extern const ottd_plugin_func_t __plugin_ctors_end[];

int ottd_engine_main(void);

__attribute__((section(".ottd_plugin_head"), used)) const ottd_plugin_head_t ottd_plugin_head = {
    .magic      = OTTD_PLUGIN_MAGIC,
    .version    = OTTD_PLUGIN_VERSION,
    .app_sha256 = OTTD_PLUGIN_SHA_MARK,
    .address    = (uint32_t)__plugin_area,
    .file_end   = (uint32_t)__plugin_file_end,
    .end        = (uint32_t)__plugin_end,
    .ctors      = __plugin_ctors,
    .ctors_end  = __plugin_ctors_end,
    .eh_frame   = __plugin_eh_frame,
    .entry      = ottd_engine_main,
};
