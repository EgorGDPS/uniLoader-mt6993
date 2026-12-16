/* SPDX-License-Identifier: GPL-2.0 */
#include <board.h>
#include <util.h>
#include <drivers/framework.h>
#include <lib/console.h>
#include <lib/debug.h>
#include <lib/simplefb.h>
#include <main/boot.h>

static struct video_info pd2502_fb = {
	.format = FB_FORMAT_ABGR8888,
	.width = 1260,
	.height = 2800,
	.stride = 4,
	.pitch = 5120,
	.scale = 2,
	.address = (void *)0xfd470000
};

static const struct device pd2502_devices[] = {
	{ "simplefb", &pd2502_fb, "fb" },
	{ "mediatek,wdt", (void *)0x1c010000, "watchdog" },
};

void early_console_init(void)
{
	earlycon_register();
	dbgc_console_register();
	printk(KERN_INFO, "pd2502: dbgc early console active\n");
}

static int pd2502_late_init(void)
{
	dcache_clean_poc((unsigned long)pd2502_fb.address,
			 (unsigned long)pd2502_fb.pitch * (unsigned long)pd2502_fb.height);
	return 0;
}

struct board_data board_ops = {
	.name = "vivo-pd2502",
	.ops = {
		.late_init = pd2502_late_init,
	},
	.devices = pd2502_devices,
	.num_devices = ARRAY_SIZE(pd2502_devices),
	.quirks = 0
};
