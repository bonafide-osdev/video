//              ---- local.h ----
// this source code (making up part of the video driver)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef local_h
#define local_h

#include "sys/types.h"

struct screen_cell {
	char c;
	u8 colour; // the background's * 16, and the text's
};

// How to put characters on the screen
struct screen_type {
	void (*draw)(int x, int y, struct screen_cell cell);
	void (*cursor)(int x, int y); // it's here now
};

// Take the screen, and say how many characters fit on it. NULL: it isn't in that sort of mode, or we can't have it
const struct screen_type *text_init(int *columns, int *rows);
const struct screen_type *graphics_init(int *columns, int *rows);

#endif
