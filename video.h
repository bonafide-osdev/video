//              ---- video.h ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef video_h
#define video_h

#include "sys/types.h"
#include "console/console.h"

// Take the screen, whichever mode it is in (text is 80 by 25)
bool screen_init(void);
// (a colour is the background's * 16, and the text's)
void screen_cls(u8 colour);
void screen_putc(int x, int y, char c, u8 colour);
void screen_puts(int x, int y, const char *s, size_t len, u8 colour);
// Do what the console says. (There are cdi->len chars of text)
void screen_draw(const console_draw_instruct *cdi);
// Print this after what's already there
void screen_append(const char *data, size_t len);

#endif
