// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022, Ivaylo Ivanov <ivo.ivanov.ivanov1@gmail.com>
 * Copyright (c) 2026, Igor Belwon <igor.belwon@mentallysanemainliners.org>
 */

#include <lib/console.h>
#include <lib/debug.h>
#include <main/boot.h>
#include <main/boot-fdt.h>
#ifdef CONFIG_LIBFDT
#include <lib/libfdt/libfdt.h>
#endif
#include <string.h>

#define DBGC_ADDR 0xaec0f000UL
#define DBGC_MAGIC 0x43474244U
#define DBGC_CAP 4084U

static volatile unsigned int *dbgc_hdr(void)
{
	return (volatile unsigned int *)DBGC_ADDR;
}

void dbgc_reset(void)
{
	volatile unsigned int *p = dbgc_hdr();
	p[0] = DBGC_MAGIC;
	p[1] = 0;
	p[2] = 0;
	dcache_clean_poc(DBGC_ADDR, 64UL);
}

void dbgc_log(const char *s)
{
	volatile unsigned int *p = dbgc_hdr();
	volatile char *buf = (volatile char *)&p[3];
	unsigned int off;

	if (p[0] != DBGC_MAGIC || p[1] != 0 || p[2] > DBGC_CAP) {
		p[0] = DBGC_MAGIC;
		p[1] = 0;
		p[2] = 0;
	}
	off = p[2];
	while (*s && off < DBGC_CAP)
		buf[off++] = *s++;
	p[2] = off;
}

static void dbgc_console_write(int level, const char *prefix, const char *msg)
{
	(void)level;
	dbgc_log(prefix);
	dbgc_log(msg);
	dcache_clean_poc(DBGC_ADDR, 4096UL);
}

static const struct console dbgc_console = {
	.write = dbgc_console_write,
};

void dbgc_console_register(void)
{
	console_register(&dbgc_console);
}

void dbgc_log_hex(const char *label, unsigned long v)
{
	static const char hex[] = "0123456789abcdef";
	char tmp[24];
	int i = 0;
	int started = 0;
	int shift;

	dbgc_log(label);
	tmp[i++] = '0';
	tmp[i++] = 'x';
	for (shift = (int)(sizeof(v) * 8U - 4U); shift >= 0; shift -= 4) {
		unsigned int d = (unsigned int)((v >> shift) & 0xfUL);
		if (d || started || shift == 0) {
			tmp[i++] = hex[d];
			started = 1;
		}
	}
	tmp[i] = '\0';
	dbgc_log(tmp);
}

void boot_kernel(void* dt, void* kernel, void* ramdisk)
{
	dbgc_log_hex("UNIL: dt_in=", (unsigned long)dt);
	dbgc_log_hex(" k_in=", (unsigned long)kernel);
	dbgc_log_hex(" rd_in=", (unsigned long)ramdisk);
	dbgc_log("\n");

#ifdef CONFIG_LIBFDT
#if CONFIG_FDT_BUF_ADDR
	dcache_clean_inval_poc((unsigned long)CONFIG_FDT_BUF_ADDR,
			       (unsigned long)CONFIG_FDT_BUF_SIZE);
#endif
	patch_dtb(&dt);
	{
		int mlen = 0;
		const char *model = fdt_getprop(dt, 0, "model", &mlen);

		dbgc_log("UNIL: model=");
		dbgc_log(model ? model : "(null)");
		dbgc_log("\n");
	}
#endif

	dbgc_log_hex("UNIL: dt_out=", (unsigned long)dt);
	dbgc_log("\n");
	printk(KERN_INFO, "Booting kernel...\n");
	arch_load_kernel(kernel, dt, ramdisk);
}
