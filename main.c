#include "io.h"
#include "diag.h"
#include "os.h"
#include "locks.h"

static u8 *mem_ptr;
static thread_num sender = { INVALID_PID, INVALID_TID };
static char screenbuffer[160 * 25 * 2];
static thread_num console_thread = { INVALID_PID, INVALID_TID };

static void v_grabbuffer(char *s)
{
	int idx;
	for (idx = 0; idx < 80 * 25; idx++)
	{
		s[idx] = mem_ptr[idx * 2];
	}
}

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

	u16 x, y = 0;
	u8 c;

	mem_ptr = grab_physical(0xB8000, 160 * 25);
	if (mem_ptr == NULL)
	{
		dprintf("video: can't map the screen\n");
		return;
	}

	v_clearbuffer(screenbuffer);
	v_grabbuffer(screenbuffer);
	v_clear();
	memcpy(&screenbuffer[80], "Video up", 8);
	v_print(screenbuffer);

	set_ipc_name("video");

	do
	{
		console_thread = find_ipc_name("console");
		i_give_up();
	} while (console_thread.pid == INVALID_PID);

	do
	{
		mem_ptr[320] = 'W';
		receive_ipc(&sender, &code, screenbuffer, 80 * 25 * 2, NULL, 0);
		mem_ptr[322] = 'R';
		switch (code)
		{
			case 0x01:	// redraw
			{
				//memcpy(mem_ptr, screenbuffer, 80 * 25 * 2);
				v_print(screenbuffer);
				break;
			}
			case 0x02:	// draw single char
			{
				x = ((u8)screenbuffer[0] << 8) + (u8)screenbuffer[1];
				y = ((u8)screenbuffer[2] << 8) + (u8)screenbuffer[3];
				c = screenbuffer[4];
				(void)x; (void)y; (void)c;	// not drawn yet
				//mem_ptr[y * 80 + x] = c;
				mem_ptr[324] = 'D';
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
