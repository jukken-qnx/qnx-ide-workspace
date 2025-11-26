/*
 * Copyright 2018, 2020, 2023, BlackBerry Limited.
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
 * Avnet AXI interrupt controller callouts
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
 */

#include <aarch64/callout.ah>
#include <soc/xilinx/mpsoc.h>

/*
 * NOTE: The enable register (IER) is really the opposite of the Mask register.
 *       IER enables the interrupt output for the corresponding interrupt detected in ISR,
 *       which means the corresponding interrupt bit is UNMASKED!
 *       i.e.    mask = disable = IER bit clear
 *             unmask = enable  = IER bit set
 */
#define AXI_INTC_ISR_OFFSET  0x00  // Int Status Reg    (R/W)  Int input detection
#define AXI_INTC_IPR_OFFSET  0x04  // Int Pending Reg   (R/W)  = ISR AND IER
#define AXI_INTC_IER_OFFSET  0x08  // Int Enable Reg    (R/W)  Opposite of the mask register
#define AXI_INTC_IAR_OFFSET  0x0C  // Int Ack Reg       (R/W)  Write to clear int status
#define AXI_INTC_SIE_OFFSET  0x10  // Set Int Enable    (R/W)  Atomic set IER
#define AXI_INTC_CIE_OFFSET  0x14  // Clear Int Enable  (R/W)  Atomic clear IER
#define AXI_INTC_IVR_OFFSET  0x18  // Int Vector Reg    ( R )  Ordinal priority value
#define AXI_INTC_MER_OFFSET  0x1C  // Master Enable Reg (R/W)  HW int enable, output enable
#define AXI_INTC_IMR_OFFSET  0x20  // Int Mode Reg      (R/W)  Enable fast int mode
#define AXI_INTC_ILR_OFFSET  0x24  // Int Level Reg     (R/W)  Block int gen by priority

#define MPSOC_AXI_INTC_SIZE  0x1000 // Defined by HW designer


/*
 * -----------------------------------------------------------------------
 * Patch callout code (for AXI interrupt controller)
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

interrupt_patch_axi_intc:

	sub		sp, sp, #16
	stp		x19, x30, [sp]

	add		x19, x0, x2		// x19 = address of callout routine

	/*
	 * Load the physical address from patch data
	 */
	ldr		x1, [x4]

	/*
	 * Check if we have already mapped this set of registers
	 */
	adr		x6, Lpaddr
	ldr		x0, [x6]
	cmp		x0, x1
	beq		patch_vaddr

	/*
	* Map registers
	*/
	str		x1, [x6]    /* Store the physical address at Lpaddr */
	mov		x0, #MPSOC_AXI_INTC_SIZE    /* Size of interrupt registers */
	bl		callout_io_map

	/*
	 * Store the virtual address at Lvaddr
	 */
	adr		x6, Lvaddr
	str		x0, [x6]

patch_vaddr:
	/*
	 * Make sure the virtual address is loaded into x0
	 */
	adr		x6, Lvaddr
	ldr		x0, [x6]

	/*
	* Patch callout with mapped virtual address in x0
	*/
	CALLOUT_PATCH	x19, w6, w7

	ldp		x19, x30, [sp]
	add		sp, sp, #16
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
CALLOUT_START(interrupt_id_axi_intc, 0, interrupt_patch_axi_intc)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk		x7, #0x0000, lsl #16
	movk		x7, #0x0000, lsl #32
	movk		x7, #0x0000, lsl #48

	/* Initialize x19 to -1 */
	mov		x19, #-1

	/*
	 * Read the Interrupt Vector Register (IVR)
	 * NOTE: IVR contains exactly what we need by HW
	 *       IVR contains ordinal value of the highest
	 *       priority, enabled, and active interrup
	 */
	ldr		w1, [x7, #AXI_INTC_IVR_OFFSET]

	/*
	 * If no interrupt is present, IVR contains 0xFFFFFFFF
	 */
	cmn		w1, #1
	beq		id_done

	/*
	 * Record the identified interrupt
	 */
	mov		w3, #1
	lsl		w3, w3, w1  // w3 contains the id

	/*
	 * Mask the interrupt
	 * NOTE: CIE register on AXI intc does the job
	 */
	str		w3, [x7, #AXI_INTC_CIE_OFFSET]

	/*
	 * Clear status
	 * NOTE: IAR register on AXI intc does the job
	 */
	str		w3, [x7, #AXI_INTC_IAR_OFFSET]

	/*
	 * Store the return value (id) in x19
	 * NOTE: id is the relative bit position
	 */
	mov		w19, w1

id_done:
CALLOUT_END(interrupt_id_axi_intc)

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
CALLOUT_START(interrupt_eoi_axi_intc, 0, interrupt_patch_axi_intc)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk		x7, #0x0000, lsl #16
	movk		x7, #0x0000, lsl #32
	movk		x7, #0x0000, lsl #48

	/*
	 * Only unmask interrupt if mask count is zero
	 */
	cbnz		x22, eoi_done

	/*
	 * Unmask the interrupt
	 * NOTE: The SIE register in AXI intc does the job
	 */
	mov		w3, #1
	lsl		w3, w3, w19
	str		w3, [x7, #AXI_INTC_SIE_OFFSET]

eoi_done:
CALLOUT_END(interrupt_eoi_axi_intc)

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
CALLOUT_START(interrupt_mask_axi_intc, 0, interrupt_patch_axi_intc)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk		x7, #0x0000, lsl #16
	movk		x7, #0x0000, lsl #32
	movk		x7, #0x0000, lsl #48

	/*
	 * Mask the interrupt
	 * NOTE: CIE register on AXI intc does the job
	 */
	mov		w3, #1
	lsl		w3, w3, w1
	str		w3, [x7, #AXI_INTC_CIE_OFFSET]

	/*
	 * Set return value to be 0 (SUCCESS)
	 */
	mov		x0, #0
	ret

CALLOUT_END(interrupt_mask_axi_intc)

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
CALLOUT_START(interrupt_unmask_axi_intc, 0, interrupt_patch_axi_intc)
	/*
	 * Get the base address (patched)
	 */
	mov		x7, #0x0000
	movk		x7, #0x0000, lsl #16
	movk		x7, #0x0000, lsl #32
	movk		x7, #0x0000, lsl #48

	/*
	 * Unmask the interrupt
	 * NOTE: SIE register on AXI intc does the job
	 */
	mov		w3, #1
	lsl		w3, w3, w1
	str		w3, [x7, #AXI_INTC_SIE_OFFSET]

	/*
	 * Set return value to be 0 (SUCCESS)
	 */
	mov		x0, #0
	ret

CALLOUT_END(interrupt_unmask_axi_intc)

.data
.align 3
Lvaddr: .dword 0
Lpaddr: .dword 0
