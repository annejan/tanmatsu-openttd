// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// A test with nobody at the badge: the lines of <game folder>/script.txt,
// done one after the other by the video driver's loop (tanmatsu_script.cpp).
#ifndef TANMATSU_SCRIPT_H
#define TANMATSU_SCRIPT_H

void TanmatsuScriptLoad();
/** Once in every turn of the driver's loop. */
void TanmatsuScriptStep();
/** After every game tick, with the time of the game and of the drawing in microseconds. */
void TanmatsuScriptTick(uint tick_us, uint draw_us);
/** True while the script asks for fast forward. */
bool TanmatsuScriptFast();

/* The driver's side (tanmatsu_v.cpp). */
void TanmatsuPresentAll();
void TanmatsuPointerTo(int x, int y);
void TanmatsuButton(int button, bool down);
void TanmatsuScancode(uint32 scancode);

#endif /* TANMATSU_SCRIPT_H */
