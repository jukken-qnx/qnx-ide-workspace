/*
 * Copyright (c) 2024, BlackBerry Limited.
 * Copyright 2022, 2024 NXP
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
#include <soc/nxp/imx8/common/imx_lpwdog.h>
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


CALLOUT_START(reboot_lpwdg_imx, 0, patch_reboot)
    /* Get the LPWDOG base address (patched) */
    mov         x5, #0xabcd
    movk        x5, #0xabcd, lsl #16
    movk        x5, #0xabcd, lsl #32
    movk        x5, #0xabcd, lsl #48

    ldr         w1, [x5, #IMX_LPWDOG_CS]
    and         w0, w1, #IMX_LPWDOG_CS_CMD32EN_MASK
    tbz         w1, #IMX_LPWDOG_CS_CMD32EN_SHIFT, 1f

    /* Unlock LPWDOG */
    mov         w2, #0xC520
    movk        w2, #0xD928, lsl #16
    mov         w0, #IMX_LPWDOG_CS_CMD32EN_MASK
    str         w2, [x5, #IMX_LPWDOG_CNT]
    b           2f
1:
    mov         w2, #0xC520
    str         w2, [x5, #IMX_LPWDOG_CNT]
    mov         w2, #0xD928
    str         w2, [x5, #IMX_LPWDOG_CNT]
2:
    /* Wait for LPWDOG unlock */
    ldr         w2, [x5, #IMX_LPWDOG_CS]
    tbz         w2, #IMX_LPWDOG_CS_ULK_SHIFT, 2b

    /* Set LPWDOG timeout to 40ms */
    mov         w2, #0x05
    str         w2, [x5, #IMX_LPWDOG_TOVAL]

    str         wzr, [x5, #IMX_LPWDOG_WIN]

    /* Enable LPWDOG counter running */
#if defined(VARIANT_95) || defined(VARIANT_93)
    mov         w2, #(IMX_LPWDOG_CS_PRES_MASK | IMX_LPWDOG_CS_CLK_MASK | IMX_LPWDOG_CS_EN_MASK | IMX_LPWDOG_CS_INT_MASK)
#else
    mov         w2, #(IMX_LPWDOG_CS_PRES_MASK | IMX_LPWDOG_CS_CLK_MASK | IMX_LPWDOG_CS_EN_MASK)
#endif
    orr         w2, w0, w2
    str         w2, [x5, #IMX_LPWDOG_CS]

    /* Wait for LPWDOG reconfiguration */
1:
    ldr         w1, [x5, #IMX_LPWDOG_CS]
    tbz         w1, #IMX_LPWDOG_CS_RCS_SHIFT, 1b

0:
    b      0b
CALLOUT_END(reboot_lpwdg_imx)
#endif
