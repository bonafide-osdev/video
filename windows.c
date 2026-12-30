//              ---- windows.c ----
// this source code (making up part of the video driver)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

// What the graphics engine draws. It's in memory that we share with it, and it says which parts to show

#include "sys/os.h"
#include "extra/diag.h"
#include "draw/draw.h"
#include "graphics/engine.h"

#include "video.h"
#include "local.h"

#define STRIPS 32 // (enough for 4096 by 4096)

static cap_id engine = { 0 };
static struct {
	cap_id cap; // (0: it isn't here yet)
	draw_colour *pixels;
} strips[STRIPS];
static bool showing = false;

static void forget_strip(u32 i){
	if(strips[i].cap.id != 0){
		cap_destroy(strips[i].cap);
		strips[i].cap.id = 0;
	}
}

void windows_engine_gone(void){
	if(engine.id == 0){
		return;
	}
	for(u32 i = 0; i < STRIPS; i++){
		forget_strip(i);
	}
	cap_destroy(engine);
	engine.id = 0;
}

void windows_lend(cap_id cap){
	windows_engine_gone();
	engine = cap;
}

bool windows_is_engine(cap_id from){
	return engine.id != 0 && from.id == engine.id;
}

static void show(const graphics_rect *r){
	u32 width, height;
	if(!graphics_size(&width, &height)){
		return;
	}
	const u32 rows = GRAPHICS_STRIP_ROWS(width);
	const u32 end = r->y + r->height;
	for(u32 i = r->y / rows; i < STRIPS && i * rows < end; i++){
		const draw_picture strip = { strips[i].pixels, width, rows, width };
		const u32 top = i * rows, from = (r->y > top) ? r->y - top : 0;
		if(strips[i].cap.id != 0){
			graphics_show(r->x, top + from, &strip, r->x, from, r->width, end - top - from);
		}
	}
}

static void show_all(void){
	graphics_rect all = { 0 };
	u32 width, height;
	if(graphics_size(&width, &height)){
		all.width = width;
		all.height = height;
		show(&all);
	}
}

void windows_enter(bool on){
	showing = on;
	if(on){
		show_all();
	}
}

static void got_strip(const graphics_strip *gs){
	pointer address;
	size_t size;
	bool endian;
	if(gs->strip >= STRIPS || !ipmm_details(gs->cap, &address, &size, &endian)){
		printf("VIDEO: the graphics engine's memory isn't right\n");
		return;
	}
	forget_strip(gs->strip);
	if(size < GRAPHICS_STRIP_SIZE){
		cap_destroy(gs->cap);
		return;
	}
	strips[gs->strip].cap = gs->cap;
	strips[gs->strip].pixels = (draw_colour *)address;
}

void windows_message(const void *message, size_t size){
	const graphics_packet *header = message;
	if(size == sizeof(graphics_strip) && header->type == GRAPHICS_STRIP){
		got_strip(message);
	}else if(size == sizeof(graphics_show_packet) && header->type == GRAPHICS_SHOW){
		graphics_show_packet answer = *(const graphics_show_packet *)message;
		for(u32 i = 0; showing && i < answer.count && i < GRAPHICS_RECTS; i++){
			show(&answer.rect[i]);
		}
		ipc_reply(engine, &answer, sizeof(answer), NULL, 0); // (if it's gone, we'll hear)
	}else{
		printf("VIDEO: not sure about the graphics engine's 0x%x\n", (unsigned)header->type);
	}
}
