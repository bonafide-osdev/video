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

static void v_addline(char *s, int x, int y, const char *msg, int len)
{
	int idx;
	for (idx = 0; idx < len; idx++)
	{
		s[y * 80 + x + idx] = msg[idx];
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
	console_device_register_t registration;
	console_device_control_t control __attribute__((unused));	// for the console choice, commented out

	// Shared memory has to be page aligned: virt_alloc, not malloc
	struct vcon_list *vc_list = virt_alloc(sizeof(struct vcon_list) * 20);
	int count __attribute__((unused)) = 0;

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
	v_addline(screenbuffer, 0, 1, "Video up", 8);
	v_print(screenbuffer);

	set_ipc_name("video");

	do
	{
		console_thread = find_ipc_name("console");
		i_give_up();
	} while (console_thread.pid == INVALID_PID);

	registration.id = 0;	// is there a good way to get this? Like, get_unused_device_id()
	registration.max_size.x = 80;
	registration.max_size.y = 25;

	send_ipc(console_thread, CODE_console_device_register, &registration, sizeof(console_device_register_t), NULL, 0);
	v_addline(screenbuffer, 0, 2, "Registered", 10);
	v_print(screenbuffer);

	control.function = console_control_list;
	control.id = 0;
	control.value = -1;

	/*send_ipc(console_thread, CODE_console_device_control, &control, sizeof(console_device_control_t), NULL, 0);

	if (vc_list != NULL)
		receive_ipc_from(console_thread, &code, &count, sizeof(count), vc_list, sizeof(struct vcon_list) * 20);

	if (count > 0)
	{
		control.function = console_control_change;
		control.id = 0;
		control.value = vc_list[0].id;

		send_ipc(console_thread, CODE_console_device_control, &control, sizeof(console_device_control_t), NULL, 0);
		v_addline(screenbuffer, 0, 3, "Found console", 13);
	}
	else
	{
		v_addline(screenbuffer, 0, 3, "No console", 10);
	}
	v_print(screenbuffer);*/
	if (vc_list != NULL)
		virt_free(vc_list, sizeof(struct vcon_list) * 20);

	do
	{
		v_addline(screenbuffer, 0, 5, "Waiting...", 10);
		v_print(screenbuffer);
		receive_ipc(&sender, &code, screenbuffer, 80 * 25 * 2, NULL, 0);
		v_addline(screenbuffer, 0, 6, "Received...", 11);
		v_print(screenbuffer);
		switch (code)
		{
			case 0x01:	// redraw
			{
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
				v_addline(screenbuffer, 0, 7, "Displayed...", 13);
				v_print(screenbuffer);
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
