/*
 * Copyright (c) 2024, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017, 2024 NXP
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
 * i.MX LPUART specific polled serial I/O
 */

#include <aarch64/callout.ah>
#include <soc/nxp/imx8/common/imx_lpuart.h>
#include "board.h"

/*
 * Patch interrupt callouts to access rw data.
 * The first call will also map the uart.
 *
 * Patcher routine takes the following arguments:
 *    x0 - syspage paddr
 *    x1 - vaddr of callout
 *    x2 - offset from start of syspage to start of callout routine
 *    x3 - offset from start of syspage to rw storage
 *    x4 - patch data
 *    x5 - callout_rtn
 */

patch_debug:
    sub        sp, sp, #16
    stp        x19, x30, [sp]

    add        x19, x0, x2        // x19 = address of callout routine

    /* Map UART using patch_data parameter. All UART registers are in the first page. */
    mov        x0, 0x1000
    ldr        x1, [x4]
    bl         callout_io_map

    /* Patch callout with mapped virtual address in x0 */
    CALLOUT_PATCH    x19, w6, w7

    ldp        x19, x30, [sp]
    add        sp, sp, #16
    ret

/*
 * -----------------------------------------------------------------------
 * void    imx_lpuart_display_char(struct sypage_entry *, char)
 *
 * x0: syspage pointer
 * x1: character
 * -----------------------------------------------------------------------
 */
CALLOUT_START(imx_lpuart_display_char, 0, patch_debug)
    mov        x7, #0xabcd                // UART base address (patched)
    movk       x7, #0xabcd, lsl #16
    movk       x7, #0xabcd, lsl #32
    movk       x7, #0xabcd, lsl #48

0:
    ldr        w2, [x7, #IMX_LPUART_STAT]
    tst        w2, #IMX_LPUART_STAT_TDRE_MASK
    beq        0b
    and        w0, w1, #0xff
    str        w0, [x7, #IMX_LPUART_DATA]
    ret
CALLOUT_END(imx_lpuart_display_char)


/*
 * -----------------------------------------------------------------------
 * char    imx_lpuart_poll_key(struct sypage_entry *)
 *
 * x0: syspage pointer
 * -----------------------------------------------------------------------
 */
CALLOUT_START(imx_lpuart_poll_key, 0, patch_debug)
    mov     x7, #0xabcd                // UART base address (patched)
    movk    x7, #0xabcd, lsl #16
    movk    x7, #0xabcd, lsl #32
    movk    x7, #0xabcd, lsl #48


    ldr     w1, [x7, #IMX_LPUART_STAT]
    tst     w1, #IMX_LPUART_STAT_RDRF_MASK
    beq     0f
    ldr     w0, [x7, #IMX_LPUART_DATA]
    and     w0, w0, #IMX_LPUART_DATA_RT_MASK
    ret
0:
    mov     w0, #-1
    ret
CALLOUT_END(imx_lpuart_poll_key)


/*
 * -----------------------------------------------------------------------
 * int break_detect(struct syspage_entry *)
 *
 * x0: syspage pointer
 *
 * Return 1 if break detected, 0 otherwise
 * -----------------------------------------------------------------------
 */
CALLOUT_START(imx_lpuart_break_detect, 0, patch_debug)
    mov     x7, #0xabcd                // UART base address (patched)
    movk    x7, #0xabcd, lsl #16
    movk    x7, #0xabcd, lsl #32
    movk    x7, #0xabcd, lsl #48

    /*
     * need to implement
     */
     /*
    ldr        r0, [ip, #IMX_UART_USR2]
    ands       r0, r0, #IMX_UART_USR2_BRCD
    beq        0f
    str        r0, [ip, #IMX_UART_USR2]
    ldr        r0, [ip, #IMX_UART_URXD]
    mov        r0, #1
    */

    mov        w0, #0
0:
    ret
CALLOUT_END(imx_lpuart_break_detect)
