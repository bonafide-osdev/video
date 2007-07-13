//              ---- video.h ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef video_h
#define video_h

#include "sys/types.h"

// Take the screen (text mode, 80 by 25)
bool screen_init(void);
void screen_cls(void);
void screen_putc(int x, int y, char c);
void screen_puts(int x, int y, const char *s);

#endif
