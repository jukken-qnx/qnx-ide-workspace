/*
 * Copyright 2018, 2023, BlackBerry Limited.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"). You
 * may not reproduce, modify or distribute this software except in
 * compliance with the License. You may obtain a copy of the License
 * at: http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTIES OF ANY KIND, either express or implied.
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 */


/*
 * Xilinx UltraScale MPSoC specific gpio interrupt callouts
 *
 * The INTR_GENFLAG_* bits in the intrinfo_entry defines which of the
 * following values can be loaded on entry to these code fragments:
 *
 *      x19 - holds the syspageptr				(INTR_GENFLAG_SYSPAGE  set)
 *      x20 - holds the intrinfo_entry pointer	(INTR_GENFLAG_INTRINFO set)
 *      x22 - holds the interrupt mask count	(INTR_GENFLAG_INTRMASK set)
 *
 * The interrupt_id_* routine returns the (controller-relative) level in x19
 *
 * NOTE: The mask register is really a mask register and not an enable. That is
 * a value of 1 masks and 0 unmasks
 */

#include <aarch64/callout.ah>
#include <soc/xilinx/mpsoc.h>

/*
 * -----------------------------------------------------------------------
 * Patch callout code (for GPIO)
 *
 * Patcher routine takes the following arguments:
 *
 *	x0 - syspage paddr
 *	x1 - vaddr of callout
 *	x2 - offset from start of syspage to start of callout routine
 *	x3 - offset from start of syspage to rw storage
 *	x4 - patch data
 *	x5 - callout_rtn
 * -----------------------------------------------------------------------
 */
.text
.align 4

interrupt_patch_gpio:

	sub		sp, sp, #16
	stp		x19, x30, [sp]

	add		x19, x0, x2		// x19 = address of callout routine

	/*
	* Check if we have already mapped registers
	*/
	ldr		x0, Lvaddr
	cmp		x0, #-1
	bne		1f

	/*
	* Map registers
	*/
	mov		x0, #MPSOC_GPIO_SIZE	/* Size of interrupt registers */
	ldr		x1, [x4]				/* x4: patch data = &xzynq_gpio_base */
	bl		callout_io_map
	ldr		x1, =Lvaddr
	str		x0, [x1]

1:
	/*
	* Patch callout with mapped virtual address in x0
	*/
	CALLOUT_PATCH	x19, w6, w7

	ldp		x19, x30, [sp]
	add		sp, sp, #16
	ret

.data
.align 3
Lvaddr:  .quad   -1

/*
 * -----------------------------------------------------------------------
 * Identify interrupt source
 *
 * On entry
 * - syspage pointer in x20
 *
 * On exit
 * - interrupt id returned in x19
 * -----------------------------------------------------------------------
 */
CALLOUT_START(interrupt_id_mpsoc_gpio, 0, interrupt_patch_gpio)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk	x7, #0x0000, lsl #16
	movk	x7, #0x0000, lsl #32
	movk	x7, #0x0000, lsl #48

	/*
	* Scan for first set bit in each bank
	*/
	mov		w4, #6 /* 6 banks */

	/* Each banks */
0:	subs	w4, w4, #1
	/* set x19 to -1 and return if no bits are set */
	csetm	x19, lt
	blt		2f

	/*
	* Read Interrupt Mask and Status of the first bank
	*/
	lsl		w1, w4, #6 /* bank n * 0x40 = offset bank n */

	add		w3, w1, #XZYNQ_GPIOPS_INTDIS_OFFSET
	add		w0, w1, #XZYNQ_GPIOPS_INTMASK_OFFSET
	ldr		w0, [x7, x0]

	add		w2, w1, #XZYNQ_GPIOPS_INTSTS_OFFSET
	ldr		w1, [x7, x2]

	bic		w1, w1, w0

	/* Any bits set? */
	clz		w0, w1
	cmp		w0, #32
	beq		0b

	/* Get the set bit offset */
	mov		w1, #31
	sub		w1, w1, w0

	mov		w0, #1
	lsl		w0, w0, w1/* IT bit (1 << w1) */
	str		w0, [x7, x3] /* Mask the interrupt source */
	str		w0, [x7, x2] /* Clear interrupt status */

	/*
	* Calculate the IRQ number with the bank
	* irq_num = (32 * bank_num) + pin_num
	*/
	lsl		w19, w4, #5
	add		w19, w19, w1
2:

CALLOUT_END(interrupt_id_mpsoc_gpio)

/*
 * -----------------------------------------------------------------------
 * Acknowledge specified interrupt
 *
 * On entry
 * - x19 - contains interrupt id
 * - x20 - contains syspage pointer (INTR_GENFLAG_LOAD_SYSPAGE was used)
 * - x22 - contains the interrupt mask count (INTR_GENFLAG_LOAD_INTRMASK was used)
 * -----------------------------------------------------------------------
 */
CALLOUT_START(interrupt_eoi_mpsoc_gpio, 0, interrupt_patch_gpio)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk	x7, #0x0000, lsl #16
	movk	x7, #0x0000, lsl #32
	movk	x7, #0x0000, lsl #48

	/*
	 * Only unmask interrupt if mask count is zero
	 */
	cbnz	x22, 0f

	lsr		w0, w19, #5
	lsl		w0, w0, #6 /* w0 = bank n * 0x40 */
	add		w0, w0, #XZYNQ_GPIOPS_INTEN_OFFSET	 /* w0 = offset bank n */

	and		w1, w19, #0x1F /* IT num mod 32 */

	mov		w2, #1
	lsl		w2, w2, w1 /* IT bit (1 << w1) */
	str		w2, [x7, x0] /* Enable the irq */
0:

CALLOUT_END(interrupt_eoi_mpsoc_gpio)

/*
 * -----------------------------------------------------------------------
 * Mask specified interrupt
 *
 * On entry:
 * - x0 - _syspage_ptr
 * - x1 - vector number (relative to controller)
 *
 * Returns:
 * - x0 - error status
 * -----------------------------------------------------------------------
 */
CALLOUT_START(interrupt_mask_mpsoc_gpio, 0, interrupt_patch_gpio)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk	x7, #0x0000, lsl #16
	movk	x7, #0x0000, lsl #32
	movk	x7, #0x0000, lsl #48

	/*
	 * Mask the interrupt
	 */
	lsr		w3, w1, #5 /* r3 = num of the bank */
	lsl		w3, w3, #6  /* r3 = bank n * 0x40 */
	add		w3, w3, #XZYNQ_GPIOPS_INTDIS_OFFSET

	and		w1, w1, #0x1F /* IT num mod 32 */

	mov		w2, #1
	lsl		w2, w2, w1	/* IT bit (1 << w1) */
	str		w2, [x7, x3] /* Mask the irq */

	mov		x0, #0

	ret
CALLOUT_END(interrupt_mask_mpsoc_gpio)

/*
 * -----------------------------------------------------------------------
 * Unmask specified interrupt
 *
 * On entry:
 * - x0 - _syspage_ptr
 * - x1 - vector number (relative to controller)
 *
 * Returns:
 * - x0 - error status
 * -----------------------------------------------------------------------
 */
CALLOUT_START(interrupt_unmask_mpsoc_gpio, 0, interrupt_patch_gpio)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk	x7, #0x0000, lsl #16
	movk	x7, #0x0000, lsl #32
	movk	x7, #0x0000, lsl #48

	/*
	 * Unmask the interrupt
	 */
	lsr		w3, w1, #5 /* w3 = num of the bank */
	lsl		w3, w3, #6 /* w3 = bank n * 0x40 */
	add		w3, w3, #XZYNQ_GPIOPS_INTEN_OFFSET

	and		w1, w1, #0x1F /* IT num mod 32 */

	mov		w2, #1
	lsl		w2, w2, w1	/* IT bit (1 << w1) */
	str		w2, [x7, x3] /* Unmask the irq */

	mov		w0, #0

	ret
CALLOUT_END(interrupt_unmask_mpsoc_gpio)
