/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2022, Ivaylo Ivanov <ivo.ivanov.ivanov1@gmail.com>
 */
#include "asmdefs.h"

#ifdef CONFIG_LINUX_KRNL_HEADER_IMG
#include "linux-kernel-image-header.h"
#endif

.section .text

#if defined(CONFIG_LINUX_KRNL_HEADER_IMG) && !defined(CONFIG_POSITION_INDEPENDENT)
_head:
	linux_image_header _start

_stack_base:
	.quad 0x0

_stack_size:
	.quad _stack_end

.align 4
#endif
	.macro start_dbgc_append3 c0, c1, c2
	movz	x9, #0xf000
	movk	x9, #0xaec0, lsl #16
	ldr	w10, [x9, #8]
	add	x11, x9, #12
	add	x11, x11, x10
	mov	w12, #\c0
	strb	w12, [x11, #0]
	mov	w12, #\c1
	strb	w12, [x11, #1]
	mov	w12, #\c2
	strb	w12, [x11, #2]
	add	w10, w10, #3
	str	w10, [x9, #8]
	dsb	sy
	.endm

ENTRY(_start)
	/* Preserve bootloader DTB pointer (x0) */
	mov     x19, x0
	start_dbgc_append3 'R', '2', '\n'

	/* Set up the base address for the stack */
	adrp    x0, _stack_end      /* Load page of the _stack_end symbol */
	add     x0, x0, #:lo12:_stack_end  /* Add the offset within the page */

	/* Set up the stack pointer (SP) */
	mov sp, x0

	/* Zero BSS section */
	adrp    x0, __bss_start
	add     x0, x0, #:lo12:__bss_start
	adrp    x1, __bss_end
	add     x1, x1, #:lo12:__bss_end
1:
	cmp     x0, x1
	b.ge    2f
	str     xzr, [x0], #8
	b       1b
2:

	/* Enable FPU */
	mrs x0, cpacr_el1
	orr x0, x0, #(3 << 20)
	msr cpacr_el1, x0
	isb

	/* Fall through */
#ifdef CONFIG_RAMDISK_NO_COPY
	mov     x0, x19             /* Pass bootloader DTB */
#else
	adrp    x0, dtb             /* Load page of dtb */
	add     x0, x0, #:lo12:dtb  /* Add offset within the page */
#endif
	adrp    x1, kernel          /* Load page of kernel */
	add     x1, x1, #:lo12:kernel /* Add offset within the page */
#ifndef CONFIG_RAMDISK_NO_COPY
	adrp    x2, ramdisk          /* Load page of kernel */
	add     x2, x2, #:lo12:ramdisk /* Add offset within the page */
#endif

	start_dbgc_append3 'R', '3', '\n'
	bl main
END(_start)

ENTRY(load_kernel_and_jump)
	ic	iallu
	dsb	sy
	isb
	br	x4
END(load_kernel_and_jump)

