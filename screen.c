//              ---- screen.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "sys/os.h"
#include "string.h"
#include "extra/diag.h"

#include "video.h"

#define SCREEN 0xB8000
#define SCREEN_SIZE 0x1000 // (a page: 80 * 25 * 2 of it are used)
#define WIDTH 80
#define HEIGHT 25
#define WELCOME_COLOUR 0x1F // (white on blue)

static volatile u8 *screen;
static int curr_x = 0, curr_y = 0; // where screen_append is
static u8 curr_colour = 0xF;

void screen_putc(int x, int y, char c, u8 colour){
	if(x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT){
		return;
	}
	screen[(y * WIDTH + x) * 2] = c;
	screen[(y * WIDTH + x) * 2 + 1] = colour;
}

void screen_cls(u8 colour){
	for(int i = 0; i < WIDTH * HEIGHT; i++){
		screen_putc(i % WIDTH, i / WIDTH, ' ', colour);
	}
	curr_x = curr_y = 0;
	curr_colour = colour;
}

void screen_puts(int x, int y, const char *s, size_t len, u8 colour){
	for(size_t i = 0; i < len && i < WIDTH; i++){
		screen_putc(x + i, y, s[i], colour);
	}
}

static void scroll_up(void){
	for(int i = 0; i < WIDTH * (HEIGHT - 1) * 2; i++){
		screen[i] = screen[i + WIDTH * 2];
	}
	for(int x = 0; x < WIDTH; x++){
		screen_putc(x, HEIGHT - 1, ' ', curr_colour);
	}
}

static void next_line(void){
	curr_x = 0;
	if(++curr_y == HEIGHT){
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
		if(curr_x >= WIDTH){
			next_line();
		}
		screen_putc(curr_x++, curr_y, c, curr_colour);
	}
}

void screen_append(const char *data, size_t len){
	for(size_t i = 0; i < len; i++){
		appendc(data[i]);
	}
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
	screen = palloc(SCREEN, SCREEN_SIZE);
	if(screen == NULL){
		return false;
	}
	screen_cls(WELCOME_COLOUR);
	welcome(0, "=============================== Welcome to BFOS ================================");
	welcome(1, "|   This is the video driver, just waiting for the console engine to connect   |");
	return true;
}
