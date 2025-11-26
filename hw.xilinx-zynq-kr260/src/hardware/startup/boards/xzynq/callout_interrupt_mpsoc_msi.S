/*
 * Copyright 2017, 2023, BlackBerry Limited.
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
 * Xilinx UltraScale MPSoC specific MSI interrupt callouts
 */

#include <aarch64/callout.ah>
#include <soc/xilinx/mpsoc.h>

/*
 * NOTE:
 * The mask register is actually an enable register. That is a value of 0b1
 * unmasks (enables) the interrupt and a value of 0b0 masks (disables) the
 * interrupt
*/
#define MSI_STATUS	0x0
#define MSI_MASK	0x8

/*
 * -----------------------------------------------------------------------
 * Patch callout code (for PCIe MSI's)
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

interrupt_patch_msi:

	sub		sp, sp, #32
	stp		x19, x30, [sp]
	stp		x17, x18, [sp, #16]

	add		x19, x0, x2		// x19 = address of callout routine

	/*
	 * Load physical address
	 */
	ldr		x17, [x4]
	/*
	 * Check if we have already mapped registers
	*/
	adr		x6, .Lvaddr
	ldr		x0, [x6]
	cbnz	x0, 0f

	/*
	 * Map using patch_data parameter
	*/
	mov		x0, #16
	mov		x1, x17
	bl		callout_io_map

	adr		x6, .Lvaddr
	str		x0, [x6]

0:
	/*
	 * Patch lower part of mapped virtual address with passed physical
	 * address in order to differentiate which block of MSI's
	 */
	and		x17, x17, #0xF
	orr		x0, x0, x17

	CALLOUT_PATCH	x19, w6, w7

	ldp		x19, x30, [sp]
	ldp		x17, x18, [sp, #16]
	add		sp, sp, #32
	ret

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
CALLOUT_START(interrupt_id_mpsoc_msi, 0, interrupt_patch_msi)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk	x7, #0x0000, lsl #16
	movk	x7, #0x0000, lsl #32
	movk	x7, #0x0000, lsl #48

	mov		x19, #-1
	/*
	 * Read status and mask registers clearing any masked interrupts
	 */
	ldr		w0, [x7, #MSI_STATUS]
	ldr		w1, [x7, #MSI_MASK]
	ands		w2, w1, w0
	beq		done
	/*
	 * Scan for first set bit
	 * Priority is bit 0 thru 31
	 */
	rbit    w2, w2
	clz     w19, w2
	mov     w3, #1
	lsl     w3, w3, w19

	/*
	 * Mask the interrupt
	 */
	bic		w1, w1, w3
	str		w1, [x7, #MSI_MASK]

	/*
	 * Clear status
	 */
	str		w3, [x7, #MSI_STATUS]
done:

CALLOUT_END(interrupt_id_mpsoc_msi)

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
CALLOUT_START(interrupt_eoi_mpsoc_msi, 0, interrupt_patch_msi)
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

	/*
	 * Unmask the interrupt
	 */
	mov		w3, #1
	ldr		w0, [x7, #MSI_MASK]
	lsl		w3, w3, w19
	orr		w0, w0, w3
	str		w0, [x7, #MSI_MASK]
0:

CALLOUT_END(interrupt_eoi_mpsoc_msi)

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
CALLOUT_START(interrupt_mask_mpsoc_msi, 0, interrupt_patch_msi)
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
	mov		w3, #1
	ldr		w0, [x7, #MSI_MASK]

	lsl		w3, w3, w1
	bic		w0, w0, w3
	str		w0, [x7, #MSI_MASK]

	mov		x0, #0

	ret

CALLOUT_END(interrupt_mask_mpsoc_msi)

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
CALLOUT_START(interrupt_unmask_mpsoc_msi, 0, interrupt_patch_msi)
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
	mov		w3, #1
	ldr		w0, [x7, #MSI_MASK]

	lsl		w3, w3, w1
	orr		w0, w0, w3
	str		w0, [x7, #MSI_MASK]

	mov		x0, #0

	ret

CALLOUT_END(interrupt_unmask_mpsoc_msi)


.data
.align 3
.Lvaddr: .dword 0
