#include "io.h"
#include "diag.h"
#include "os.h"
#include "locks.h"



/*
 * Entry point
 */
void entry(void) {

	set_ipc_name("video");
	grab_console();
	print("Video layer started\n");
	release_console();
	do {

		i_give_up();
	
	} while(1);
}
