#include "io.h"
#include "diag.h"
#include "os.h"
#include "locks.h"



/*
 * Entry point
 */
void entry(void) {

	set_ipc_name("video");

	print("\nVideo layer started\n");

	do {

		i_give_up();
	
	} while(1);
}
