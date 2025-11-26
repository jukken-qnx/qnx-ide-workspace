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
 * Xilinx Zynq system reboot
 */

#include <aarch64/callout.ah>
#include <soc/xilinx/mpsoc.h>
#include <soc/xilinx/xzynq.h>

/*
 * -----------------------------------------------------------------------
 * Routine to patch callout code
 *
 * On entry:
 *    r0 - physical address of syspage
 *    r1 - virtual  address of syspage
 *    r2 - offset from start of syspage to start of the callout routine
 *    r3 - offset from start of syspage to read/write data used by callout
 * -----------------------------------------------------------------------
 */
patch_reboot:

    sub     sp, sp, #16
    stp     x19, x30, [sp]  // Store registers

    add     x19, x0, x2     // x19 = address of callout routine

    /*
     * Map reset control registers
     */
    mov     x0, #XZYNQ_WDT_SIZE
    adr     x1, Lpaddr
    bl      callout_io_map_indirect

    /*
     * Patch the callout routine
     */
    CALLOUT_PATCH   x19, w4, w5

    ldp     x19, x30, [sp]
    add     sp, sp, #16
    ret

            .align 3
Lpaddr:     .quad    XZYNQ_FPD_WDT_BASEADDR

CALLOUT_START(reboot_mpsoc, 0, patch_reboot)
    /* Get the Watchdog Timer base address (patched) */
    mov     x7, #0xabcd
    movk    x7, #0xabcd, lsl #16
    movk    x7, #0xabcd, lsl #32
    movk    x7, #0xabcd, lsl #48

    /* Disable counter befor setting new reset value */
    mov     w2, #0xC000
    movk    w2, #0x00AB, lsl #16
    str     w2, [x7, #XZYNQ_WDT_ZMR_OFFSET]

    /* Set counter to low value to reboot fast */
    mov     w2, #0x3F
    lsl     w2, w2, #XZYNQ_WDT_CCR_CRV_SHIFT
    mov     w6, #XZYNQ_WDT_CCR_CKEY
    lsl     w6, w6, #XZYNQ_WDT_CCR_CKEY_SHIFT
    orr     w2, w2, w6
    str     w2, [x7, #XZYNQ_WDT_CCR_OFFSET]

    /* Restart the counter */
    mov     w0, #XZYNQ_WDT_RESTART_KEY_VAL
    str     w0, [x7, #XZYNQ_WDT_RESTART_OFFSET]

    /* Enable the WDT with reboot option */
    mov     w6, #XZYNQ_WDT_ZMR_ZKEY
    lsl     w6, w6, #XZYNQ_WDT_ZMR_ZKEY_SHIFT
    orr     w6, w6, #XZYNQ_WDT_ZMR_WDEN_MASK
    orr     w6, w6, #XZYNQ_WDT_ZMR_RSTEN_MASK
    ldr     w2, [x7, #XZYNQ_WDT_ZMR_OFFSET]
    orr     w2, w2, w6
    str     w2, [x7, #XZYNQ_WDT_ZMR_OFFSET]

0:
    b    0b
CALLOUT_END(reboot_mpsoc)
