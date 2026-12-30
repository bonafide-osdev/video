//              ---- local.h ----
// this source code (making up part of the video driver)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

#ifndef local_h
#define local_h

#include "sys/types.h"
#include "draw/draw.h"

struct screen_cell {
	char c;
	u8 colour; // the background's * 16, and the text's
};

// How to put characters on the screen
struct screen_type {
	void (*draw)(int x, int y, struct screen_cell cell);
	void (*cursor)(int x, int y); // it's here now
	void (*clear)(void); // something else was on it: make all of it black. (NULL: nothing else can be)
};

// Take the screen, and say how many characters fit on it. NULL: it isn't in that sort of mode, or we can't have it
const struct screen_type *text_init(int *columns, int *rows);
const struct screen_type *graphics_init(int *columns, int *rows);

// The screen's pixels, if it's in a graphics mode. false: it isn't
bool graphics_size(u32 *width, u32 *height);
void graphics_show(int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height);

#endif
