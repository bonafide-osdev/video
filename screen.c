//              ---- screen.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

// What's on the screen, as rows of characters. How they get there is text.c's or graphics.c's

#include "stdlib.h"
#include "string.h"
#include "extra/diag.h"

#include "video.h"
#include "local.h"

#define WELCOME_COLOUR 0x1F // (white on blue)

static const struct screen_type *type;
static int columns, rows;
static struct screen_cell *cells; // (reading them from the screen can be very slow)
static int curr_x = 0, curr_y = 0; // where screen_append is
static u8 curr_colour = 0xF;

// Show where screen_append is
static void move_cursor(void){
	type->cursor((curr_x < columns) ? curr_x : columns - 1, curr_y); // (a row can be full)
}

static void set_cell(int x, int y, struct screen_cell cell){
	struct screen_cell *c = &cells[y * columns + x];
	if(c->c != cell.c || c->colour != cell.colour){
		*c = cell;
		type->draw(x, y, cell);
	}
}

void screen_putc(int x, int y, char c, u8 colour){
	if(x < 0 || x >= columns || y < 0 || y >= rows){
		return;
	}
	set_cell(x, y, (struct screen_cell){ c, colour });
}

void screen_cls(u8 colour){
	for(int i = 0; i < columns * rows; i++){
		screen_putc(i % columns, i / columns, ' ', colour);
	}
	curr_x = curr_y = 0;
	curr_colour = colour;
	move_cursor();
}

void screen_restore(u8 colour){
	if(type->clear != NULL){
		type->clear();
	}
	for(int i = 0; i < columns * rows; i++){
		cells[i] = (struct screen_cell){ ' ', colour };
		type->draw(i % columns, i / columns, cells[i]);
	}
	screen_cls(colour);
}

void screen_puts(int x, int y, const char *s, size_t len, u8 colour){
	for(size_t i = 0; i < len && i < (size_t)columns; i++){
		screen_putc(x + i, y, s[i], colour);
	}
}

static void scroll_up(void){
	for(int i = 0; i < columns * (rows - 1); i++){
		set_cell(i % columns, i / columns, cells[i + columns]);
	}
	for(int x = 0; x < columns; x++){
		screen_putc(x, rows - 1, ' ', curr_colour);
	}
}

static void next_line(void){
	curr_x = 0;
	if(++curr_y == rows){
		scroll_up();
		curr_y--;
	}
}

static void appendc(char c){
	if(c == '\n'){
		next_line();
	}else if(c == '\t'){
		curr_x += 8 - curr_x % 8;
	}else if(c == '\b'){
		if(curr_x > 0){
			screen_putc(--curr_x, curr_y, ' ', curr_colour);
		}
	}else{
		if(curr_x >= columns){
			next_line();
		}
		screen_putc(curr_x++, curr_y, c, curr_colour);
	}
}

void screen_append(const char *data, size_t len){
	for(size_t i = 0; i < len; i++){
		appendc(data[i]);
	}
	move_cursor();
}

void screen_draw(const console_draw_instruct *cdi){
	u8 colour = (cdi->bgcolor << 4) | (cdi->fgcolor & 0xF);
	switch(cdi->cdt){
		case console_text:
			screen_puts(cdi->x, cdi->y, cdi->data, cdi->len, colour);
			break;
		case console_cls:
			screen_cls(colour);
			break;
		default:
			printf("VIDEO: not sure how to draw %u\n", (unsigned)cdi->cdt);
			break;
	}
}

static void welcome(int y, const char *s){
	screen_puts(0, y, s, strlen(s), WELCOME_COLOUR);
}

bool screen_init(void){
	type = graphics_init(&columns, &rows);
	if(type == NULL){
		type = text_init(&columns, &rows);
	}
	cells = (type == NULL) ? NULL : calloc(columns * rows, sizeof(struct screen_cell));
	if(cells == NULL){
		return false;
	}
	screen_cls(WELCOME_COLOUR);
	welcome(0, "=============================== Welcome to BFOS ================================");
	welcome(1, "|   This is the video driver, just waiting for the console engine to connect   |");
	return true;
}
