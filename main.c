//              ---- main.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "sys/os.h"
#include "stdlib.h"
#include "extra/diag.h"
#include "devmgr/devmgr.h"

#include "video.h"

// Any of the packets that devmgr sends
union packet {
	devmgr_packet header;
	devmgr_driver_find_device device;
	devmgr_device_get_info info;
	devmgr_driver_engine_connect engine;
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

// An engine has us now
static void engine_connected(const devmgr_driver_engine_connect *ddec){
	printf("VIDEO: an engine has claimed us, cap = 0x%x\n", (unsigned)ddec->cap.id);
	if(have_screen){
		screen_puts(0, 2, "| Yay an engine has claimed us, we now totally belong, we might wanna be nice  |");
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
		union packet p;
		cap_id from = devmgr_get_cap();
		size_t s = ipc_recv(&from, &p, sizeof(p), NULL, 0, true);
		if(s >= sizeof(p.header)){
			handle_message(&p, s);
		}
	}
}
