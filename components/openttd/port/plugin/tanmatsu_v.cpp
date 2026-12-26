// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-only
//
// The video driver of OpenTTD for the Tanmatsu, after src/video/sdl_v.cpp:
// one picture of 8 bits a pixel that the app shows (ottd_host.h), the
// palette, and the events of the badge's keyboard and a USB mouse.
//
// Keys: the keyboard is a PC's. Fn with an arrow moves the pointer, and the
// three keys below the space bar are the left, middle and right mouse
// button. Fn with F1 to F6 is F7 to F12. Tab held: fast forward. The power
// button asks to leave the game.

#include "stdafx.h"
#include "openttd.h"
#include "debug.h"
#include "gfx_func.h"
#include "functions.h"
#include "variables.h"
#include "genworld.h"
#include "driver.h"
#include "blitter/factory.hpp"
#include "core/random_func.hpp"
#include "core/math_func.hpp"
#include "network/network.h"
#include "video/video_driver.hpp"
#include "settings_type.h"
#include "ottd_host.h"
#include "tanmatsu_script.h"

class VideoDriver_Tanmatsu : public VideoDriver {
public:
	/* virtual */ const char *Start(const char * const *param);
	/* virtual */ void Stop();
	/* virtual */ void MakeDirty(int left, int top, int width, int height);
	/* virtual */ void MainLoop();
	/* virtual */ bool ChangeResolution(int w, int h);
	/* virtual */ bool ToggleFullscreen(bool fullscreen);
	/* virtual */ const char *GetName() const { return "tanmatsu"; }
};

class FVideoDriver_Tanmatsu : public VideoDriverFactory<FVideoDriver_Tanmatsu> {
public:
	static const int priority = 10;
	/* virtual */ const char *GetName() { return "tanmatsu"; }
	/* virtual */ const char *GetDescription() { return "Tanmatsu Video Driver"; }
	/* virtual */ Driver *CreateInstance() { return new VideoDriver_Tanmatsu(); }
};

static FVideoDriver_Tanmatsu iFVideoDriver_Tanmatsu;

/* The panel is 800x480. Half of it, shown doubled, is the other size. */
static const Dimension _sizes[] = { {800, 480}, {400, 240} };

static uint8 *_bits;          ///< The picture: 800x480 bytes, whatever the size in use
static int _dirty_top;        ///< First changed row since the last present
static int _dirty_bottom;     ///< One past the last changed row; 0: nothing changed

/* ---- The picture ---- */

/* The changed pixels of each row. The rows between two changed places far
 * apart (the status bar and a vehicle) are not changed, and a narrow change
 * (a vehicle) is not a whole row: the conversion to the panel's colours is
 * the largest cost of a picture, 10 ms for all of it. */
static ottd_span_t _span[480];
static const ottd_span_t _no_span = { 32767, 0 };

void VideoDriver_Tanmatsu::MakeDirty(int left, int top, int width, int height)
{
	int right = min(left + width, _screen.width);
	int bottom = min(top + height, min(_screen.height, (int)lengthof(_span)));
	left = max(left, 0);
	top = max(top, 0);
	if (left >= right || top >= bottom) return;
	if (top < _dirty_top) _dirty_top = top;
	if (bottom > _dirty_bottom) _dirty_bottom = bottom;
	for (int y = top; y < bottom; y++) {
		if (left < _span[y].left) _span[y].left = left;
		if (right > _span[y].right) _span[y].right = right;
	}
}

static bool _palette_changed; ///< Colours changed since the last present

static void WholePictureDirty()
{
	_dirty_top = 0;
	_dirty_bottom = min(_screen.height, (int)lengthof(_span));
	for (int y = 0; y < _dirty_bottom; y++) {
		_span[y].left = 0;
		_span[y].right = _screen.width;
	}
}

static void UpdatePalette(int first, int count)
{
	static uint8 rgbx[256 * 4];
	for (int i = 0; i < count; i++) {
		rgbx[i * 4 + 0] = _cur_palette[first + i].r;
		rgbx[i * 4 + 1] = _cur_palette[first + i].g;
		rgbx[i * 4 + 2] = _cur_palette[first + i].b;
		rgbx[i * 4 + 3] = 0;
	}
	ottd_host_palette(rgbx, first, count);
	/* The app gives the pixels of these colours their new colour at the next
	 * present, which must come also when no row changed. */
	_palette_changed = true;
}

static void CheckPaletteAnim()
{
	if (_pal_count_dirty == 0) return;

	Blitter *blitter = BlitterFactoryBase::GetCurrentBlitter();
	switch (blitter->UsePaletteAnimation()) {
		case Blitter::PALETTE_ANIMATION_VIDEO_BACKEND:
			UpdatePalette(_pal_first_dirty, _pal_count_dirty);
			break;

		case Blitter::PALETTE_ANIMATION_BLITTER:
			blitter->PaletteAnimate(_pal_first_dirty, _pal_count_dirty);
			break;

		default:
			break;
	}
	_pal_count_dirty = 0;
}

static void Present()
{
	if (_dirty_bottom <= _dirty_top && !_palette_changed) return;
	int top = Clamp(_dirty_top, 0, _screen.height);
	int bottom = Clamp(_dirty_bottom, 0, _screen.height);
	if (bottom < top) bottom = top;
	_dirty_top = _screen.height;
	_dirty_bottom = 0;
	_palette_changed = false;
	ottd_host_present(_bits, _screen.pitch, top, bottom, _span);
	for (int y = top; y < bottom; y++) _span[y] = _no_span;
}

/** Shows what changed now; for the test script, before a picture is saved.
 * Not the whole picture: a picture from the script then also shows a pixel
 * that the changed rows missed. */
void TanmatsuPresentAll()
{
	UpdateWindows();
	CheckPaletteAnim();
	Present();
}

static bool SetSize(int w, int h)
{
	uint i;
	for (i = 0; i < lengthof(_sizes); i++) {
		if ((int)_sizes[i].width == w && (int)_sizes[i].height == h) break;
	}
	if (i == lengthof(_sizes)) return false;
	if (BlitterFactoryBase::GetCurrentBlitter()->GetScreenDepth() != 8) {
		usererror("The Tanmatsu's video driver needs an 8bpp blitter");
	}
	if (!ottd_host_video_start(w, h)) return false;

	DEBUG(driver, 1, "Tanmatsu: picture of %dx%d", w, h);
	_screen.width = w;
	_screen.height = h;
	_screen.pitch = w;
	_screen.dst_ptr = _bits;
	_cur_resolution.width = w;
	_cur_resolution.height = h;
	memset(_bits, 0, (size_t)w * h);
	WholePictureDirty();

	BlitterFactoryBase::GetCurrentBlitter()->PostResize();
	UpdatePalette(0, 256);
	GameSizeChanged();
	return true;
}

const char *VideoDriver_Tanmatsu::Start(const char * const *parm)
{
	_bits = MallocT<uint8>(_sizes[0].width * _sizes[0].height);
	for (uint y = 0; y < lengthof(_span); y++) _span[y] = _no_span;
	for (uint i = 0; i < lengthof(_sizes); i++) _resolutions[i] = _sizes[i];
	_num_resolutions = lengthof(_sizes);
	_fullscreen = true;

	int w = _cur_resolution.width, h = _cur_resolution.height;
	if (!SetSize(w, h) && !SetSize(_sizes[0].width, _sizes[0].height)) return "The picture could not start";
	_cursor.in_window = true;
	_cursor.pos.x = _screen.width / 2;
	_cursor.pos.y = _screen.height / 2;
	MarkWholeScreenDirty();
	return NULL;
}

void VideoDriver_Tanmatsu::Stop()
{
}

bool VideoDriver_Tanmatsu::ChangeResolution(int w, int h)
{
	if (!SetSize(w, h)) return false;
	_cursor.pos.x = Clamp(_cursor.pos.x, 0, w - 1);
	_cursor.pos.y = Clamp(_cursor.pos.y, 0, h - 1);
	return true;
}

bool VideoDriver_Tanmatsu::ToggleFullscreen(bool fullscreen)
{
	return false;
}

/* ---- Keyboard and mouse ---- */

struct KeyMap {
	uint16 key;    ///< OpenTTD's code
	char plain;    ///< The character without shift, 0: none
	char shifted;  ///< The character with shift
};

/* PC scancodes of set 1, 0x00 to 0x58. */
static const KeyMap _set1[0x59] = {
	/* 00 */ {0, 0, 0}, {WKC_ESC, 0, 0}, {'1', '1', '!'}, {'2', '2', '@'}, {'3', '3', '#'}, {'4', '4', '$'}, {'5', '5', '%'}, {'6', '6', '^'},
	/* 08 */ {'7', '7', '&'}, {'8', '8', '*'}, {'9', '9', '('}, {'0', '0', ')'}, {WKC_MINUS, '-', '_'}, {WKC_EQUALS, '=', '+'}, {WKC_BACKSPACE, 0, 0}, {WKC_TAB, 0, 0},
	/* 10 */ {'Q', 'q', 'Q'}, {'W', 'w', 'W'}, {'E', 'e', 'E'}, {'R', 'r', 'R'}, {'T', 't', 'T'}, {'Y', 'y', 'Y'}, {'U', 'u', 'U'}, {'I', 'i', 'I'},
	/* 18 */ {'O', 'o', 'O'}, {'P', 'p', 'P'}, {WKC_L_BRACKET, '[', '{'}, {WKC_R_BRACKET, ']', '}'}, {WKC_RETURN, 0, 0}, {0, 0, 0}, {'A', 'a', 'A'}, {'S', 's', 'S'},
	/* 20 */ {'D', 'd', 'D'}, {'F', 'f', 'F'}, {'G', 'g', 'G'}, {'H', 'h', 'H'}, {'J', 'j', 'J'}, {'K', 'k', 'K'}, {'L', 'l', 'L'}, {WKC_SEMICOLON, ';', ':'},
	/* 28 */ {WKC_SINGLEQUOTE, '\'', '"'}, {WKC_BACKQUOTE, '`', '~'}, {0, 0, 0}, {WKC_BACKSLASH, '\\', '|'}, {'Z', 'z', 'Z'}, {'X', 'x', 'X'}, {'C', 'c', 'C'}, {'V', 'v', 'V'},
	/* 30 */ {'B', 'b', 'B'}, {'N', 'n', 'N'}, {'M', 'm', 'M'}, {WKC_COMMA, ',', '<'}, {WKC_PERIOD, '.', '>'}, {WKC_SLASH, '/', '?'}, {0, 0, 0}, {WKC_NUM_MUL, '*', '*'},
	/* 38 */ {0, 0, 0}, {WKC_SPACE, ' ', ' '}, {0, 0, 0}, {WKC_F1, 0, 0}, {WKC_F2, 0, 0}, {WKC_F3, 0, 0}, {WKC_F4, 0, 0}, {WKC_F5, 0, 0},
	/* 40 */ {WKC_F6, 0, 0}, {WKC_F7, 0, 0}, {WKC_F8, 0, 0}, {WKC_F9, 0, 0}, {WKC_F10, 0, 0}, {0, 0, 0}, {0, 0, 0}, {WKC_HOME, 0, 0},
	/* 48 */ {WKC_UP, 0, 0}, {WKC_PAGEUP, 0, 0}, {WKC_NUM_MINUS, '-', '-'}, {WKC_LEFT, 0, 0}, {0, 0, 0}, {WKC_RIGHT, 0, 0}, {WKC_NUM_PLUS, '+', '+'}, {WKC_END, 0, 0},
	/* 50 */ {WKC_DOWN, 0, 0}, {WKC_PAGEDOWN, 0, 0}, {WKC_INSERT, 0, 0}, {WKC_DELETE, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {WKC_F11, 0, 0},
	/* 58 */ {WKC_F12, 0, 0},
};

enum {
	SC_LCTRL = 0x1D, SC_LSHIFT = 0x2A, SC_RSHIFT = 0x36, SC_LALT = 0x38, SC_TAB = 0x0F, SC_FN = 0x55,
	SC_F1 = 0x3B, SC_F6 = 0x40, SC_SPACE = 0x39, SC_BACKSPACE = 0x0E, SC_DELETE = 0x53,
	SC_UP = 0x48, SC_LEFT = 0x4B, SC_RIGHT = 0x4D, SC_DOWN = 0x50,
	SC_RELEASE = 0x80,
};

static bool _shift_l, _shift_r, _ctrl_l, _ctrl_r, _alt_l, _alt_r, _fn, _tab;
static bool _arrow[4];          ///< left, up, right, down: held without Fn (scrolls the map)
static bool _pointer_arrow[4];  ///< left, up, right, down: held with Fn (moves the pointer)
static int64 _pointer_at;       ///< When the pointer last moved by the arrows
static float _pointer_speed, _pointer_rest_x, _pointer_rest_y;

/* The badge's keyboard does not repeat a held key. Backspace, Delete and the
 * arrows repeat here: after 400 ms, then every 100 ms, one at a time. */
static uint32 _repeat_code;     ///< The scancode that is held; 0: none
static uint32 _repeat_key;      ///< What HandleKeypress() got for it
static int64 _repeat_at;        ///< When it is sent again

static void MovePointer(int dx, int dy)
{
	if (dx == 0 && dy == 0) return;
	if (_cursor.fix_at) {
		/* The map is dragged: the pointer stays. */
		_cursor.delta.x = dx;
		_cursor.delta.y = dy;
	} else {
		int x = Clamp(_cursor.pos.x + dx, 0, _screen.width - 1);
		int y = Clamp(_cursor.pos.y + dy, 0, _screen.height - 1);
		_cursor.delta.x = x - _cursor.pos.x;
		_cursor.delta.y = y - _cursor.pos.y;
		_cursor.pos.x = x;
		_cursor.pos.y = y;
		_cursor.dirty = true;
	}
	HandleMouseEvents();
}

void TanmatsuPointerTo(int x, int y)
{
	MovePointer(x - _cursor.pos.x, y - _cursor.pos.y);
}

void TanmatsuButton(int button, bool down)
{
	if (button == 0) {
		_left_button_down = down;
		if (!down) _left_button_clicked = false;
	} else if (button == 1) {
		_right_button_down = down;
		if (down) _right_button_clicked = true;
	}
	HandleMouseEvents();
}

static int ArrowOf(uint32 code)
{
	switch (code) {
		case SC_LEFT:  return 0;
		case SC_UP:    return 1;
		case SC_RIGHT: return 2;
		case SC_DOWN:  return 3;
		default:       return -1;
	}
}

static void Scancode(uint32 scancode)
{
	bool down = true;
	uint32 code = scancode;
	bool escaped = (code & 0xFF00) == 0xE000;
	if (escaped) code &= 0xFF;
	if (code & SC_RELEASE) {
		down = false;
		code &= ~SC_RELEASE;
	}
	if (escaped) {
		switch (code) {
			case 0x1C: break;                         // keypad Enter
			case 0x1D: _ctrl_r = down; return;
			case 0x38: _alt_r = down; return;
			case 0x35: code = 0x35; break;            // keypad slash
			case 0x47: case 0x48: case 0x49: case 0x4B: case 0x4D: case 0x4F: case 0x50: case 0x51: case 0x52: case 0x53:
				break;                                // the grey keys: as those of the keypad
			default: return;                          // fake shifts, the media keys
		}
	} else {
		switch (code) {
			case SC_LSHIFT: _shift_l = down; return;
			case SC_RSHIFT: _shift_r = down; return;
			case SC_LCTRL:  _ctrl_l = down; return;
			case SC_LALT:   _alt_l = down; return;
			case SC_FN:
				_fn = down;
				if (!down) memset(_pointer_arrow, 0, sizeof(_pointer_arrow));
				return;
			case SC_TAB: _tab = down; break;
		}
	}

	/* The three keys of the badge's space bar share this scancode, and each
	 * has an event of its own: left and right are the mouse buttons, the middle
	 * one is the space bar. A USB keyboard's space bar sends the middle one's
	 * event too (tpk_badge_hid). So the scancode itself is nothing. */
	if (!escaped && code == SC_SPACE) return;
	/* Fn with Backspace is Delete, which the badge does not have. */
	if (_fn && !escaped && code == SC_BACKSPACE) code = SC_DELETE;

	int arrow = ArrowOf(code);
	if (arrow >= 0) {
		if (down && _fn) {
			if (!_pointer_arrow[0] && !_pointer_arrow[1] && !_pointer_arrow[2] && !_pointer_arrow[3]) {
				_pointer_at = ottd_host_time_us();
				_pointer_speed = 60.0f;
			}
			_pointer_arrow[arrow] = true;
			return;
		}
		if (!down && _pointer_arrow[arrow]) {
			_pointer_arrow[arrow] = false;
			return;
		}
		_arrow[arrow] = down;
	}
	if (!down && code == _repeat_code) _repeat_code = 0;
	if (!down || code >= lengthof(_set1)) return;

	if (_fn && code >= SC_F1 && code <= SC_F6) {
		static const uint8 fn_keys[6] = { 0x41, 0x42, 0x43, 0x44, 0x57, 0x58 };  // F7 to F12
		code = fn_keys[code - SC_F1];
	}
	KeyMap map = _set1[code];
	if (map.key == 0) return;

	bool shift = _shift_l || _shift_r, ctrl = _ctrl_l || _ctrl_r, alt = _alt_l || _alt_r;
	uint32 key = map.key;
	if (shift) key |= WKC_SHIFT;
	if (ctrl)  key |= WKC_CTRL;
	if (alt)   key |= WKC_ALT;
	uint32 character = (ctrl || alt) ? 0 : (uint8)(shift ? map.shifted : map.plain);
	if (arrow >= 0 || map.key == WKC_BACKSPACE || map.key == WKC_DELETE) {
		_repeat_code = code;
		_repeat_key = (key << 16) + character;
		_repeat_at = ottd_host_time_us() + 400000;
	} else {
		_repeat_code = 0;
	}
	HandleKeypress((key << 16) + character);
}

static void RepeatKey()
{
	if (_repeat_code == 0) return;
	int64 now = ottd_host_time_us();
	if (now < _repeat_at) return;
	_repeat_at = now + 100000;
	HandleKeypress(_repeat_key);
}

void TanmatsuScancode(uint32 scancode)
{
	Scancode(scancode);
}

/* Fn with arrows: the pointer starts slow and gets faster. */
static void PointerByKeys()
{
	if (!_pointer_arrow[0] && !_pointer_arrow[1] && !_pointer_arrow[2] && !_pointer_arrow[3]) return;

	int64 now = ottd_host_time_us();
	float seconds = (float)(now - _pointer_at) / 1e6f;
	if (seconds <= 0.0f) return;
	_pointer_at = now;
	float step = _pointer_speed * seconds;
	_pointer_speed = min(_pointer_speed + 500.0f * seconds, 600.0f);
	_pointer_rest_x += step * (float)(_pointer_arrow[2] - _pointer_arrow[0]);
	_pointer_rest_y += step * (float)(_pointer_arrow[3] - _pointer_arrow[1]);
	int dx = (int)_pointer_rest_x, dy = (int)_pointer_rest_y;
	_pointer_rest_x -= (float)dx;
	_pointer_rest_y -= (float)dy;
	MovePointer(dx, dy);
}

static void PollEvents()
{
	ottd_input_t in;
	while (ottd_host_input(&in)) {
		switch (in.kind) {
			case OTTD_IN_SCANCODE: Scancode(in.code); break;
			case OTTD_IN_SPACE_L:  TanmatsuButton(0, in.code != 0); break;
			case OTTD_IN_SPACE_R:  TanmatsuButton(1, in.code != 0); break;
			case OTTD_IN_SPACE_M:
				if (in.code != 0) {
					uint32 key = WKC_SPACE | (_shift_l || _shift_r ? WKC_SHIFT : 0) | (_ctrl_l || _ctrl_r ? WKC_CTRL : 0);
					HandleKeypress((key << 16) + ' ');
				}
				break;
			case OTTD_IN_POWER:    HandleExitGameRequest(); break;
			case OTTD_IN_MOUSE:
				MovePointer(in.dx, in.dy);
				if (in.changed & 1) TanmatsuButton(0, (in.buttons & 1) != 0);
				if (in.changed & 2) TanmatsuButton(1, (in.buttons & 2) != 0);
				if (in.wheel != 0) {
					_cursor.wheel -= in.wheel;
					HandleMouseEvents();
				}
				break;
		}
	}
	PointerByKeys();
	RepeatKey();
}

/* ---- The loop ---- */

/* At most this many computer players: with more the game is under its speed
 * on this machine (NOTES.md: seven in a busy game, 36 to 82 ms a tick). The
 * difficulty window still offers more; what it sets becomes this. */
static const byte MAX_COMPETITORS = 2;

static void LimitCompetitors()
{
	if (_settings_newgame.difficulty.max_no_competitors > MAX_COMPETITORS) {
		_settings_newgame.difficulty.max_no_competitors = MAX_COMPETITORS;
	}
	if (_game_mode != GM_MENU && _settings_game.difficulty.max_no_competitors > MAX_COMPETITORS) {
		_settings_game.difficulty.max_no_competitors = MAX_COMPETITORS;
	}
}

/* Ticks without a picture, for the script's stats. */
uint _not_drawn;

void VideoDriver_Tanmatsu::MainLoop()
{
	uint32 cur_ticks = (uint32)(ottd_host_time_us() / 1000);
	uint32 last_cur_ticks = cur_ticks;
	uint32 next_tick = cur_ticks + 30;
	uint32 pal_tick = 0;

	TanmatsuScriptLoad();

	uint32 last_shown = 0;
	uint skipped = 0;
	bool show = true;
	for (;;) {
		uint32 prev_cur_ticks = cur_ticks; // to check for wrapping
		InteractiveRandom(); // randomness

		PollEvents();
		TanmatsuScriptStep();
		if (_exit_game) break;

		if (_tab || TanmatsuScriptFast()) {
			if (!_networking && _game_mode != GM_MENU) _fast_forward |= 2;
		} else if (_fast_forward & 2) {
			_fast_forward = 0;
		}

		cur_ticks = (uint32)(ottd_host_time_us() / 1000);
		if (cur_ticks >= next_tick || (_fast_forward && !_pause_mode) || cur_ticks < prev_cur_ticks) {
			_realtime_tick += cur_ticks - last_cur_ticks;
			last_cur_ticks = cur_ticks;
			/* The next tick is due 30 ms after this one was due, not after it
			 * began: a tick that took longer is made up for. A tick that
			 * begins a whole tick late is not drawn (at most two in a row),
			 * so the game keeps its speed while the view scrolls and the
			 * pictures become fewer. More than three ticks behind (a slow
			 * card, computer players): no catching up. */
			bool fast = _fast_forward && !_pause_mode;
			bool late = !fast && cur_ticks >= prev_cur_ticks && cur_ticks - next_tick >= 30;
			next_tick += 30;
			if (fast || cur_ticks < prev_cur_ticks || cur_ticks - next_tick >= 90) next_tick = cur_ticks + 30;

			bool old_ctrl_pressed = _ctrl_pressed;
			_ctrl_pressed  = _ctrl_l || _ctrl_r;
			_shift_pressed = _shift_l || _shift_r;
			_dirkeys = (_arrow[0] ? 1 : 0) | (_arrow[1] ? 2 : 0) | (_arrow[2] ? 4 : 0) | (_arrow[3] ? 8 : 0);
			if (old_ctrl_pressed != _ctrl_pressed) HandleCtrlChanged();

			/* In fast forward a tick is shorter than a picture: the game is
			 * drawn and shown at the normal pace, not after every tick. */
			show = fast ? cur_ticks - last_shown >= 30 : !(late && skipped < 2);
			skipped = show ? 0 : skipped + 1;
			if (!show) _not_drawn++;

			LimitCompetitors();

			int64 t0 = ottd_host_time_us();
			GameLoop();
			int64 t1 = ottd_host_time_us();
			if (show) {
				last_shown = cur_ticks;
				UpdateWindows();
				if (++pal_tick > 4) {
					CheckPaletteAnim();
					pal_tick = 1;
				}
			}
			int64 t2 = ottd_host_time_us();
			TanmatsuScriptTick((uint)(t1 - t0), (uint)(t2 - t1));
			ottd_host_frame_stats(1, (unsigned)(t1 - t0), (unsigned)(t2 - t1));
			ottd_host_alive();
		} else {
			CSleep(1);
			DrawMouseCursor();
			show = true;
		}
		if (show) Present();
	}
}
