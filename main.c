#include "io.h"
#include "diag.h"
#include "os.h"
#include "locks.h"

static u8 *mem_ptr;
static thread_num sender = { INVALID_PID, INVALID_TID };
static char screenbuffer[160 * 25 * 2];

static void v_clear(void)
{
	int idx;
	for (idx = 0; idx < 80 * 25; idx++)
	{
		mem_ptr[idx * 2] = ' ';
		mem_ptr[idx * 2 + 1] = 0x0F;
	}
}

static void v_clearbuffer(char *s)
{
	int idx;
	for (idx = 0; idx < 80 * 25; idx++)
	{
		s[idx] = ' ';
	}
}

static void v_print(const void *s)
{
	int idx;
	for (idx = 0; idx < 80 * 25; idx++)
	{
		mem_ptr[idx * 2] = ((const u8*)s)[idx];
		mem_ptr[idx * 2 + 1] = 0x0F;
	}
}

/*
 * Entry point
 */
void entry(void)
{
	u32 code;

	mem_ptr = grab_physical(0xB8000, 160 * 25);
	if (mem_ptr == NULL)
	{
		dprintf("video: can't map the screen\n");
		return;
	}

	v_clear();
	v_clearbuffer(screenbuffer);
	memcpy(screenbuffer, "video up", 8);
	v_print(screenbuffer);

	set_ipc_name("video");
	do
	{
		receive_ipc(&sender, &code, screenbuffer, 80 * 25 * 2, NULL, 0);
		switch (code)
		{
			case 0x01:	// redraw
			{
				memcpy(mem_ptr, screenbuffer, 80 * 25 * 2);
				break;
			}
			default:
			{
				break;
			}
		}
		i_give_up();
	} while(1);
}
