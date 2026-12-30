//              ---- graphics.c ----
// this source code (making up part of the video driver)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

// A graphics mode, if the boot loader set one: we draw the characters

#include "stdlib.h"
#include "string.h"
#include "sys/os.h"
#include "extra/diag.h"
#include "draw/draw.h"
#include "video/screen.h"

#include "local.h"

#define PAGE 4096
#define CURSOR_HEIGHT(FONT) ((FONT)->height / 8) // (lines at the bottom)

// The colours that text mode has
static const draw_colour colours[16] = {
	0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
	0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF,
};

static struct screen_info info;
static volatile void *memory;
static const draw_font *font;
static draw_picture one; // a character
static int across;
static struct screen_cell *shown; // (so that the cursor can be taken off again)
static int cursor_x = -1, cursor_y; // (-1: there isn't one yet)

static void draw(int x, int y, struct screen_cell cell){
	const draw_colour colour = colours[cell.colour & 0xF], behind = colours[cell.colour >> 4];
	shown[y * across + x] = cell;
	draw_text(&one, font, 0, 0, &cell.c, 1, colour, behind);
	if(x == cursor_x && y == cursor_y){
		const int height = CURSOR_HEIGHT(font);
		draw_fill(&one, 0, font->height - height, font->width, height, colour);
	}
	draw_show(&info, memory, x * font->width, y * font->height, &one, 0, 0, font->width, font->height);
}

static void cursor(int x, int y){
	const int old_x = cursor_x, old_y = cursor_y;
	if(x == old_x && y == old_y){
		return;
	}
	cursor_x = x;
	cursor_y = y;
	if(old_x >= 0){
		draw(old_x, old_y, shown[old_y * across + old_x]);
	}
	draw(x, y, shown[y * across + x]);
}

// (there can be a bit left over, that no character's in)
static void clear(void){
	draw_colour *row = calloc(info.width, sizeof(draw_colour));
	if(row == NULL){
		return;
	}
	const draw_picture black = { row, info.width, 1, info.width };
	for(u32 y = 0; y < info.height; y++){
		draw_show(&info, memory, 0, y, &black, 0, 0, info.width, 1);
	}
	free(row);
}

bool graphics_size(u32 *width, u32 *height){
	*width = info.width;
	*height = info.height;
	return memory != NULL;
}

void graphics_show(int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height){
	draw_show(&info, memory, x, y, from, from_x, from_y, width, height);
}

// Find the module that says what the mode is. false: there isn't one, so it's text
static bool find_mode(void){
	char name[32];
	size_t size;
	for(u32 i = 0; get_module_name(i, name, sizeof(name), &size); i++){
		if(strcmp(name, SCREEN_MODULE) != 0 || size < sizeof(info)){
			continue;
		}
		void *page = balloc(PAGE);
		if(page == NULL || !map_module(i, page, size)){
			return false;
		}
		memcpy(&info, page, sizeof(info));
		bunalloc((pointer)page, PAGE);
		return true;
	}
	return false;
}

const struct screen_type *graphics_init(int *columns, int *rows){
	static const struct screen_type type = { draw, cursor, clear };
	if(!find_mode()){
		return NULL;
	}
	printf("VIDEO: the screen is %u by %u, with %u bits a pixel\n", (unsigned)info.width, (unsigned)info.height, (unsigned)info.bits);
	const u64 address = ((u64)info.address_high << 32) | info.address_low;
	if(!draw_can_show(&info) || address != (pointer)address){
		printf("VIDEO: not sure how to use that: 0x%x, %u bytes a row, red %u+%u, green %u+%u, blue %u+%u\n", (unsigned)info.address_low,
			(unsigned)info.pitch, info.red_at, info.red_bits, info.green_at, info.green_bits, info.blue_at, info.blue_bits);
		return NULL;
	}
	font = draw_font_for(info.width);
	across = info.width / font->width;
	const int down = info.height / font->height;
	one = (draw_picture){ malloc(font->width * font->height * sizeof(draw_colour)), font->width, font->height, font->width };
	shown = calloc(across * down, sizeof(struct screen_cell));
	const size_t into = address % PAGE, size = (into + info.pitch * info.height + PAGE - 1) / PAGE * PAGE;
	char *start = palloc_combining(address - into, size);
	if(one.pixels == NULL || shown == NULL || start == NULL || across == 0 || down == 0){
		printf("VIDEO: can't have the screen's memory\n");
		return NULL;
	}
	memory = start + into;
	clear();
	*columns = across;
	*rows = down;
	return &type;
}
