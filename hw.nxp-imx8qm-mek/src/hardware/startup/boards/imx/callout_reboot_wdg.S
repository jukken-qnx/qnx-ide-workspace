/*
 * Copyright (c) 2024, BlackBerry Limited.
 * Copyright 2019, 2024 NXP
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
 * Freescale i.MX system reboot
 */

#include <aarch64/callout.ah>
#include <soc/nxp/imx8/common/imx_wdog.h>
#include "board.h"

#if defined(IMX_WDOG_BASE)
/*
 * -----------------------------------------------------------------------
 * Routine to patch callout code
 *
 * On entry:
 *  x0 - physical address of syspage
 *  x1 - virtual  address of syspage
 *  x2 - offset from start of syspage to start of the callout routine
 *  x3 - offset from start of syspage to read/write data used by callout
 * -----------------------------------------------------------------------
 */

patch_reboot:
    sub         sp, sp, #16
    stp         x19, x30, [sp]

    add         x19, x0, x2             /* x19 = address of callout routine */

    /*
     * Map reset control registers
     */
    mov         x0, #0x100
    adr         x1, Lpaddr
    bl          callout_io_map_indirect

    /*
     * Patch the callout routine
     */
    CALLOUT_PATCH   x19, w4, w5

    ldp         x19, x30, [sp]
    add         sp, sp, #16
    ret

    .align 3
Lpaddr: .quad   IMX_WDOG_BASE


CALLOUT_START(reboot_wdg_imx, 0, patch_reboot)
    /* Get the MU base address (patched) */
    mov         x5, #0xabcd
    movk        x5, #0xabcd, lsl #16
    movk        x5, #0xabcd, lsl #32
    movk        x5, #0xabcd, lsl #48

    /* Clear SRS bit to assert ~wdog_rst signal */
    mov         w1, #0x04
    strh        w1, [x5, #IMX_WDOG_WCR]
    /* Errata TKT039676 - SRS bit must be written twice */
    strh        w1, [x5, #IMX_WDOG_WCR]

0:
    b      0b

CALLOUT_END(reboot_wdg_imx)
#endif
