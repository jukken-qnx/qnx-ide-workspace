/*
 * Copyright (c) 2016, 2024, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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
 * arm_board_ttb.S
 *
 */
#include "board.h"

#if !defined(IMX_SPL_BOOT)
    .data
    .globl  aarch64_arm_board_ttb

    .align  16
aarch64_arm_board_ttb:
    /* Uncacheable */
    .set    XCount, ((1 << 0) | (1 << 10))
    .rept   (IMX_SDRAM_BASE >> 29)
    .dword  XCount
    .set    XCount, XCount + 0x20000000
    .endr

    /* SDRAM, cacheable and bufferable */
    .set    XCount, (XCount | (4 << 2))
    .rept   (IMX_SDRAM_SIZE >> 29)
    .dword  XCount
    .set    XCount, XCount + 0x20000000
    .endr

    /* Uncacheable */
    .set    XCount, (XCount & ~(4 << 2))
    .rept   (0x2000 - ((IMX_SDRAM_BASE + IMX_SDRAM_SIZE) >> 29))
    .dword  XCount
    .set    XCount, XCount + 0x20000000
    .endr
#endif
