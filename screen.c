//              ---- screen.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "sys/os.h"

#include "video.h"

#define SCREEN 0xB8000
#define SCREEN_SIZE 0x1000 // (a page: 80 * 25 * 2 of it are used)
#define WIDTH 80
#define HEIGHT 25
#define COLOUR 0x1F // (white on blue)

static volatile u8 *screen;

void screen_putc(int x, int y, char c){
	screen[(y * WIDTH + x) * 2] = c;
	screen[(y * WIDTH + x) * 2 + 1] = COLOUR;
}

void screen_cls(void){
	for(int i = 0; i < WIDTH * HEIGHT; i++){
		screen_putc(i % WIDTH, i / WIDTH, ' ');
	}
}

void screen_puts(int x, int y, const char *s){
	for(; *s != '\0' && x < WIDTH; s++, x++){
		screen_putc(x, y, *s);
	}
}

bool screen_init(void){
	screen = palloc(SCREEN, SCREEN_SIZE);
	if(screen == NULL){
		return false;
	}
	screen_cls();
	screen_puts(0, 0, "=============================== Welcome to BFOS ================================");
	screen_puts(0, 1, "|   This is the video driver, just waiting for the console engine to connect   |");
	return true;
}
