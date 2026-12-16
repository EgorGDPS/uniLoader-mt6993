/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Generic MediaTek MT6993 (Dimensity 9500) board profile for uniLoader.
 *
 * Unlike device-specific profiles (e.g. vivo X300 Pro / PD2502), this profile
 * intentionally omits hardcoded OEM framebuffer addresses and dimensions so it
 * can safely boot Linux on arbitrary MT6993 devices without risking writes to
 * unmapped or mismatched framebuffer memory. Early boot diagnostics are still
 * recorded to the DBGC RAM ring buffer (and earlycon if enabled).
 */
#include <board.h>
#include <util.h>
#include <drivers/framework.h>
#include <lib/console.h>
#include <lib/debug.h>
#include <main/boot.h>

static const struct device mt6993_generic_devices[] = {
	{ "mediatek,wdt", (void *)0x1c010000, "watchdog" },
};

void early_console_init(void)
{
	earlycon_register();
	dbgc_console_register();
	printk(KERN_INFO, "mt6993-generic: dbgc early console active\n");
}

struct board_data board_ops = {
	.name = "mediatek-mt6993-generic",
	.devices = mt6993_generic_devices,
	.num_devices = ARRAY_SIZE(mt6993_generic_devices),
	.quirks = 0
};
