/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025, Ivaylo Ivanov <ivo.ivanov.ivanov1@gmail.com>
 */
#include "asmdefs.h"

#ifdef CONFIG_LINUX_KRNL_HEADER_IMG
#include "linux-kernel-image-header.h"
#endif

.extern _reloc_size
.extern _start

ENTRY_ALIAS(_head)
#ifdef CONFIG_LINUX_KRNL_HEADER_IMG
	linux_image_header _reloc_entry
#else
	adr	x1, _relocated_uni
	b	 _reloc_entry
#endif

ENTRY_ALIAS(_rel_stack_base)
	.quad _start

ENTRY_ALIAS(_rel_stack_size)
	.quad _reloc_size

	.macro dbgc_reset_put c0, c1, c2
	movz	x9, #0xf000
	movk	x9, #0xaec0, lsl #16
	movz	w10, #0x4244
	movk	w10, #0x4347, lsl #16
	str	w10, [x9]
	str	wzr, [x9, #4]
	mov	w10, #\c0
	strb	w10, [x9, #12]
	mov	w10, #\c1
	strb	w10, [x9, #13]
	mov	w10, #\c2
	strb	w10, [x9, #14]
	mov	w10, #3
	str	w10, [x9, #8]
	dsb	sy
	.endm

	.macro dbgc_append3 c0, c1, c2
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

ENTRY_ALIAS( _reloc_entry)
	dbgc_reset_put 'R', '0', '\n'
	adr	x4, _start
	ldr	x5, _rel_stack_base
	cmp	x4, x5
	beq	_entry
	ldr	x6,  _rel_stack_size

_copy:
	ldp	x2, x3, [x4], #16
	stp	x2, x3, [x5], #16
	subs	x6, x6, #16
	b.ne	_copy
	ldr	x5, _rel_stack_base

_entry:
	dbgc_append3 'R', '1', '\n'
	dsb	sy
	ic	iallu
	dsb	sy
	isb
	br	x5

_dead: /* we should never get here */
	b	_dead

ENTRY_ALIAS(_relocated_uni)
