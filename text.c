//              ---- text.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// Text mode: the card draws the characters

#include "sys/os.h"
#include "extra/io.h"

#include "local.h"

#define SCREEN 0xB8000
#define SCREEN_SIZE 0x1000 // (a page: 80 * 25 * 2 of it are used)
#define WIDTH 80
#define HEIGHT 25

// The screen's own cursor: one of these is which register, and the other's what's in it
#define CRTC_INDEX 0x3D4
#define CRTC_DATA 0x3D5
#define CURSOR_START 0x0A // (which of a character's lines it starts at. Bit 5: there isn't one)
#define CURSOR_END 0x0B
#define CURSOR_HIGH 0x0E // (and where it is, counted from the top left)
#define CURSOR_LOW 0x0F

static volatile u8 *screen;

static void set_register(u8 which, u8 value){
	outportb(CRTC_INDEX, which);
	outportb(CRTC_DATA, value);
}

static void cursor(int x, int y){
	const int place = y * WIDTH + x;
	set_register(CURSOR_HIGH, place >> 8);
	set_register(CURSOR_LOW, place & 0xFF);
}

static void draw(int x, int y, struct screen_cell cell){
	screen[(y * WIDTH + x) * 2] = cell.c;
	screen[(y * WIDTH + x) * 2 + 1] = cell.colour;
}

const struct screen_type *text_init(int *columns, int *rows){
	static const struct screen_type type = { draw, cursor };
	screen = palloc(SCREEN, SCREEN_SIZE);
	if(screen == NULL){
		return NULL;
	}
	set_register(CURSOR_START, 13); // (a line at the bottom)
	set_register(CURSOR_END, 14);
	*columns = WIDTH;
	*rows = HEIGHT;
	return &type;
}
