//              ---- main.c ----
// this source code (making up part of the video driver)
// is copyright 2006-2007 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "sys/os.h"
#include "extra/diag.h"
#include "devmgr/devmgr.h"

int main(void){
	if(!devmgr_driv_init("VIDEO", "VIDEO", "UI")){
		printf("VIDEO: FAILED TO INIT DevMgr\n");
		return 1;
	}
	printf("VIDEO: I'm bored\n");
	while(1){ // (loader and devmgr have caps for it, so it can't end)
		devmgr_packet p;
		cap_id from = devmgr_get_cap();
		if(ipc_recv(&from, &p, sizeof(p), NULL, 0, true) != 0){
			printf("VIDEO: not handling 0x%x atm\n", p.type);
		}
	}
}
