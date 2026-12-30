//              ---- main.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

#include "sys/os.h"
#include "stdlib.h"
#include "extra/diag.h"
#include "devmgr/devmgr.h"
#include "console/console.h"
#include "graphics/engine.h"

#include "video.h"
#include "local.h"

// Any of the packets that devmgr or the console sends
union packet {
	devmgr_packet header;
	devmgr_driver_find_device device;
	devmgr_device_get_info info;
	devmgr_driver_engine_connect engine;
	console_draw_instruct draw;
	console_ident ident;
	console_append_mesg append;
	console_mode_switch mode;
	console_screen_lend lend;
	graphics_strip strip;
	graphics_show_packet show;
	char data[4096];
};

struct video_details {
	u32 id; // our id for it, from devmgr
};

static struct video_details *vidcards;
static size_t video_count = 0;

// devmgr has found us a video card
static void device_found(const devmgr_driver_find_device *ddfd){
	struct video_details *t = realloc(vidcards, sizeof(struct video_details) * (video_count + 1));
	if(t == NULL){
		printf("VIDEO: no memory\n");
		return;
	}
	vidcards = t;
	vidcards[video_count++] = (struct video_details){ .id = ddfd->Did };
	printf("VIDEO: Added a new video card (%u)\n", ddfd->Did);
}

static bool have_screen = false;
static cap_id engine_cap = { 0 }; // the console's

// An engine has us now
static void engine_connected(const devmgr_driver_engine_connect *ddec){
	printf("VIDEO: an engine has claimed us, cap = 0x%x\n", (unsigned)ddec->cap.id);
	engine_cap = ddec->cap;
	if(have_screen){ // tell it about that
		console_ident ci = {
			.header = { CONSOLE_IDENT_OUTPUT, sizeof(ci) - sizeof(console_packet) },
			.drivid = 1,
		};
		if(!ipc_reply(engine_cap, &ci, sizeof(ci), NULL, 0)){
			printf("VIDEO: couldn't talk to the console\n");
		}
	}
}

static u32 mode = console_draw; // (a console_mode)

static void set_mode(u32 to){
	const u32 before = mode;
	u32 width, height;
	if(to == console_windows && (!have_screen || !graphics_size(&width, &height))){
		printf("VIDEO: the screen can't have windows\n");
		return;
	}
	mode = to;
	windows_enter(to == console_windows);
	if(have_screen && to != console_windows){ // (white on black)
		(before == console_windows ? screen_restore : screen_cls)(0xF);
	}
}

// The console knows about the screen: tell it if there can be more than text on it
static void got_ident(const console_ident *ci){
	console_screen_size css = {
		.header = { CONSOLE_SCREEN_SIZE, sizeof(css) - sizeof(console_packet) },
		.id = ci->conid,
	};
	printf("VIDEO: the console's id for the screen is %u\n", (unsigned)ci->conid);
	if(graphics_size(&css.width, &css.height) && !ipc_reply(engine_cap, &css, sizeof(css), NULL, 0)){
		printf("VIDEO: couldn't talk to the console\n");
	}
}

// The console has something for us to do
static void handle_engine_message(const union packet *p, size_t size){
	if(size >= sizeof(p->draw) && p->draw.header.type == CONSOLE_DRAW && p->draw.len <= size - sizeof(p->draw)){
		if(have_screen && mode != console_windows){
			screen_draw(&p->draw);
		}
	}else if(size == sizeof(p->ident) && p->header.type == CONSOLE_IDENT_OUTPUT){
		got_ident(&p->ident);
	}else if(size == sizeof(p->lend) && p->header.type == CONSOLE_SCREEN_LEND){
		windows_lend(p->lend.cap);
	}else if(p->header.type == CONSOLE_APPEND){
		if(have_screen && mode == console_append){
			screen_append(p->append.data, size - sizeof(p->append));
		}
	}else if(size == sizeof(p->mode) && p->header.type == CONSOLE_MODE && p->mode.to >= console_draw && p->mode.to <= console_windows){
		set_mode(p->mode.to);
	}else{
		printf("VIDEO: not sure about 0x%x\n", (unsigned)p->header.type);
	}
}

static void handle_message(const union packet *p, size_t size){
	if(size == sizeof(p->device) && p->header.type == DEVMGR_DRIVER_FIND_DEVICE){
		device_found(&p->device);
	}else if(size == sizeof(p->engine) && p->header.type == DEVMGR_DRIVER_ENGINE_CONNECT){
		engine_connected(&p->engine);
	}else{
		printf("VIDEO: not handling 0x%x atm\n", (unsigned)p->header.type);
	}
}

int main(void){
	if(!devmgr_driv_init("VIDEO", "VIDEO", "UI")){
		printf("VIDEO: FAILED TO INIT DevMgr\n");
		return 1;
	}
	have_screen = screen_init();
	if(!have_screen){
		printf("VIDEO: can't have the screen\n");
	}else if(devmgr_dev_add_nonPnP(1) == 0){
		printf("VIDEO: FAILURE telling devmgr about the screen\n");
	}
	printf("VIDEO: I'm bored\n");
	while(1){ // (loader and devmgr have caps for it, so it can't end)
		static union packet p;
		cap_id from = { CAP_ALL };
		size_t s = ipc_recv(&from, &p, sizeof(p), NULL, 0, true);
		if(s == 0 && from.id != CAP_ALL && windows_is_engine(from)){
			windows_engine_gone();
		}
		if(s < sizeof(p.header)){
			continue;
		}
		if(from.id == devmgr_get_cap().id){
			handle_message(&p, s);
		}else if(from.id == engine_cap.id){
			handle_engine_message(&p, s);
		}else if(windows_is_engine(from)){
			windows_message(&p, s);
		}
	}
}
