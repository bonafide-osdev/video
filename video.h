//              ---- video.h ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

#ifndef video_h
#define video_h

#include "sys/types.h"
#include "sys/cap.h"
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
// Something else was on it, so clear all of it
void screen_restore(u8 colour);

// ---- windows.c: what the graphics engine draws. It's in memory that we share with it ----
// It can draw for us, with this cap. (One that did before is forgotten)
void windows_lend(cap_id cap);
bool windows_is_engine(cap_id from);
void windows_message(const void *message, size_t size);
void windows_engine_gone(void);
// Is that what the screen shows now ? (If so, it's all shown)
void windows_enter(bool on);

#endif
