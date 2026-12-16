// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022, Ivaylo Ivanov <ivo.ivanov.ivanov1@gmail.com>
 * Copyright (c) 2026, Igor Belwon <igor.belwon@mentallysanemainliners.org>
 */

#ifndef BOOT_H_
#define BOOT_H_

extern unsigned long kernel_size;
extern unsigned long ramdisk_size;

#ifdef __aarch64__
extern void load_kernel_and_jump(void* dtb, void* x1, void* x2, void* x3,
                                 void* kernel);
#elif __arm__
extern void load_kernel_and_jump(unsigned int r0, unsigned int r1,
                                 void* dtb_addr, void* kernel_entry);
#endif

// From arch/<arch>/load-kernel.c
void arch_load_kernel(void* kernel, void* dt, void* ramdisk);

void boot_kernel(void* dt, void* kernel, void* ramdisk);

void dbgc_reset(void);
void dbgc_console_register(void);
void dbgc_log(const char *s);
void dbgc_log_hex(const char *label, unsigned long v);
#ifdef __aarch64__
void dcache_clean_poc(unsigned long start, unsigned long size);
void dcache_clean_inval_poc(unsigned long start, unsigned long size);
#else
static inline void dcache_clean_poc(unsigned long start, unsigned long size) {}
static inline void dcache_clean_inval_poc(unsigned long start, unsigned long size) {}
#endif

#endif // BOOT_H_
