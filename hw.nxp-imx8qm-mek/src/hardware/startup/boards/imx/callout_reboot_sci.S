/*
 * Copyright (c) 2024, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017, 2019, 2024 NXP
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */


/*
 * NXP i.MX system reboot
 */

#include <aarch64/callout.ah>
#include "board.h"

#if defined(VARIANT_imx8x)
/*
 * -----------------------------------------------------------------------
 * Routine to patch callout code
 *
 * On entry:
 *	x0 - physical address of syspage
 *	x1 - virtual  address of syspage
 *	x2 - offset from start of syspage to start of the callout routine
 *	x3 - offset from start of syspage to read/write data used by callout
 * -----------------------------------------------------------------------
 */

patch_reboot:
    sub     sp, sp, #16
    stp     x19, x30, [sp]

    add     x19, x0, x2             /* x19 = address of callout routine */

    /*
     * Map reset control registers
     */
    mov     x0, #0x100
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
Lpaddr: .quad IMX_MU0_BASE          /* Address of SC_IPC_AP_CH0 */


CALLOUT_START(reboot_sci_imx, 0, patch_reboot)
    /* Get the MU base address (patched) */
    mov     x5, #0xabcd
    movk    x5, #0xabcd, lsl #16
    movk    x5, #0xabcd, lsl #32
    movk    x5, #0xabcd, lsl #48

    tbz     w1, #0, do_reboot                   /* w1 == abnormal reboot flag */
    ldurh   w2, [x0, #SYSPAGE_SYSTEM_PRIVATE]   /* offset to system_private */
    add     x0, x0, x2                          /* system_private address */
    ldr     x2, [x0, #SP_PRIVATE_FLAGS]
    tst     x2, #SYSTEM_PRIVATE_FLAG_ABNORMAL_REBOOT
    beq     0f                                  /* spin if ABNORMAL_REBOOT is NOT set */

do_reboot:
#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
    adr     x0, psci_id_addr
    ldr     x0, [x0]
    adr     x1, psci_type_addr
    ldr     x1, [x1]
    smc     #0
0:
    b      0b
psci_id_addr:   .quad 0x00000000C4000012  /* IMX_PSCI_SYSTEM_RESET2_AARCH64 command */
psci_type_addr: .quad 0x0000000080000002  /* IMX_PSCI_RESET2_SYSTEM_BOARD_RESET type */

#else
    /* Call sc_pm_reset(ipc, SC_PM_RESET_TYPE_BOARD) function */
sc_pm_reboot_function:
1:
    ldr     w0, [x5, #0x20]         /* SR */
    tst     w0, #0xF00000           /* Is not empty some Tx buffer register so wait... */
    beq     1b

    /* Send "func, svc, size, version" to MU */
    mov     w0, #(13 << 24)         /* func */
    orr     w0, w0, #(0x02 << 16)   /* svc */
    orr     w0, w0, #(0x02 << 8)    /* size */
    orr     w0, w0, #(0x01 << 0)    /* version */
    str     w0, [x5, #0x00]         /* TR[0] */

2:
    ldr     w0, [x5, #0x20]         /* SR */
    tst     w0, #0x400000
    beq     2b

    /* Send "reset type" to MU */
    mov     w0, #0x02               /* SC_PM_RESET_TYPE_COLD = 0, SC_PM_RESET_TYPE_WARM = 1, SC_PM_RESET_TYPE_BOARD = 2 */
    str     w0, [x5, #0x04]         /* TR[1] */
0:
    b      0b
#endif

CALLOUT_END(reboot_sci_imx)
#endif
