// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022, Ivaylo Ivanov <ivo.ivanov.ivanov1@gmail.com>
 * Copyright (c) 2026, Igor Belwon <igor.belwon@mentallysanemainliners.org>
 */

#include <main/boot.h>
#include <string.h>

void dcache_clean_poc(unsigned long start, unsigned long size)
{
	unsigned long ctr, dline, addr, end;

	if (!size)
		return;

	asm volatile("mrs %0, ctr_el0" : "=r"(ctr));
	dline = 4UL << ((ctr >> 16) & 0xfUL);
	addr = start & ~(dline - 1);
	end = start + size;
	for (; addr < end; addr += dline)
		asm volatile("dc cvac, %0" : : "r"(addr) : "memory");
	asm volatile("dsb sy" : : : "memory");
}

void dcache_clean_inval_poc(unsigned long start, unsigned long size)
{
	unsigned long ctr, dline, addr, end;

	if (!size)
		return;

	asm volatile("mrs %0, ctr_el0" : "=r"(ctr));
	dline = 4UL << ((ctr >> 16) & 0xfUL);
	addr = start & ~(dline - 1);
	end = start + size;
	for (; addr < end; addr += dline)
		asm volatile("dc civac, %0" : : "r"(addr) : "memory");
	asm volatile("dsb sy" : : : "memory");
}

static unsigned long fdt_clean_size(const void *dt)
{
	const volatile unsigned char *b = (const volatile unsigned char *)dt;

	if (!dt)
		return 0;
	if (b[0] == 0xd0 && b[1] == 0x0d && b[2] == 0xfe && b[3] == 0xed) {
		unsigned long sz = ((unsigned long)b[4] << 24) |
				   ((unsigned long)b[5] << 16) |
				   ((unsigned long)b[6] << 8) |
				   (unsigned long)b[7];
		if (sz >= 64UL && sz <= (4UL << 20))
			return sz;
	}
	return 65536UL;
}

static unsigned long verify_copy_pages(const void *dst, const void *src,
				       unsigned long size,
				       unsigned long *first_bad)
{
	const volatile unsigned long *d = (const volatile unsigned long *)dst;
	const volatile unsigned long *s = (const volatile unsigned long *)src;
	unsigned long step = 4096UL / sizeof(unsigned long);
	unsigned long words = size / sizeof(unsigned long);
	unsigned long errs = 0;

	for (unsigned long i = 0; i < words; i += step) {
		if (d[i] != s[i]) {
			if (!errs && first_bad)
				*first_bad = i * sizeof(unsigned long);
			errs++;
		}
	}
	return errs;
}

static unsigned long decode_arm64_entry_off(const void *img, unsigned int *insn_out)
{
	unsigned int insn0 = *(const volatile unsigned int *)img;
	unsigned int imm26 = insn0 & 0x03ffffffU;
	long simm;

	if (insn_out)
		*insn_out = insn0;

	/* Direct B <imm26> opcode at Image+0: bits [31:26] == 0b000101 (0x14..0x17) */
	if ((insn0 & 0xfc000000U) == 0x14000000U) {
		simm = (imm26 & 0x02000000U) ? (long)(imm26 | ~0x03ffffffUL) : (long)imm26;
		return (unsigned long)(simm << 2);
	}
	/* Second word if header+0 is ccmp (0xfa405a4d = "MZ...") followed by B at +4 */
	insn0 = ((const volatile unsigned int *)img)[1];
	if (insn_out)
		*insn_out = insn0;
	if ((insn0 & 0xfc000000U) == 0x14000000U) {
		imm26 = insn0 & 0x03ffffffU;
		simm = (imm26 & 0x02000000U) ? (long)(imm26 | ~0x03ffffffUL) : (long)imm26;
		return 4UL + (unsigned long)(simm << 2);
	}
	return 0;
}

void arch_load_kernel(void* kernel, void* dt, void* ramdisk)
{
	unsigned long el, sctlr1, sctlr2 = 0, hcr2 = 0;
	unsigned long ksz = (unsigned long)&kernel_size;
	unsigned long fdt_sz = fdt_clean_size(dt);
	unsigned long bad_off = 0, errs;
	unsigned long entry_off, target;
	unsigned int insn_b = 0, insn_t = 0;

	/*
	 * Flush/invalidate any stale cache lines left by LK when caches were on,
	 * then copy with D-cache off and clean+invalidate to PoC before Linux
	 * enables SCTLR_EL1.M/C.
	 */
	dcache_clean_inval_poc((unsigned long)CONFIG_PAYLOAD_ENTRY, ksz);
#ifndef CONFIG_RAMDISK_NO_COPY
	dcache_clean_inval_poc((unsigned long)CONFIG_RAMDISK_ENTRY, (unsigned long)&ramdisk_size);
#endif

	memcpy((void*)CONFIG_PAYLOAD_ENTRY, kernel, ksz);
#ifndef CONFIG_RAMDISK_NO_COPY
	__optimized_memcpy((void*)CONFIG_RAMDISK_ENTRY, ramdisk, (unsigned long) &ramdisk_size);
#endif

	dcache_clean_inval_poc((unsigned long)CONFIG_PAYLOAD_ENTRY, ksz);
	dcache_clean_inval_poc((unsigned long)dt, fdt_sz);
#ifndef CONFIG_RAMDISK_NO_COPY
	dcache_clean_inval_poc((unsigned long)CONFIG_RAMDISK_ENTRY, (unsigned long)&ramdisk_size);
#endif

	errs = verify_copy_pages((const void *)CONFIG_PAYLOAD_ENTRY, kernel, ksz, &bad_off);
	entry_off = decode_arm64_entry_off((const void *)CONFIG_PAYLOAD_ENTRY, &insn_b);
	target = (unsigned long)CONFIG_PAYLOAD_ENTRY + entry_off;
	if (entry_off < ksz)
		insn_t = *(const volatile unsigned int *)target;

	asm volatile("mrs %0, CurrentEL" : "=r"(el));
	el = (el >> 2) & 3UL;
	asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr1));
	if (el == 2) {
		asm volatile("mrs %0, sctlr_el2" : "=r"(sctlr2));
		asm volatile("mrs %0, hcr_el2" : "=r"(hcr2));
	}

	dbgc_log_hex("UNIL: ksz=", ksz);
	dbgc_log_hex(" fdt_sz=", fdt_sz);
#ifndef CONFIG_RAMDISK_NO_COPY
	dbgc_log_hex(" rdsz=", (unsigned long)&ramdisk_size);
#endif
	dbgc_log_hex(" cmp_err=", errs);
	if (errs)
		dbgc_log_hex(" bad=", bad_off);
	dbgc_log_hex(" boff=", entry_off);
	dbgc_log_hex(" binsn=", insn_b);
	dbgc_log_hex(" t0=", insn_t);
	dbgc_log("\n");

	dbgc_log_hex("UNIL: el=", el);
	dbgc_log_hex(" sctlr1=", sctlr1);
	if (el == 2) {
		dbgc_log_hex(" sctlr2=", sctlr2);
		dbgc_log_hex(" hcr2=", hcr2);
	}
	dbgc_log_hex(" entry=", (unsigned long)CONFIG_PAYLOAD_ENTRY);
	dbgc_log_hex(" dt=", (unsigned long)dt);
#ifndef CONFIG_RAMDISK_NO_COPY
	dbgc_log_hex(" rd=", (unsigned long)CONFIG_RAMDISK_ENTRY);
#endif
	dbgc_log("\n");
	dcache_clean_poc(0xaec0f000UL, 4096UL);

	load_kernel_and_jump(dt, 0, 0, 0, (void*)CONFIG_PAYLOAD_ENTRY);
}
