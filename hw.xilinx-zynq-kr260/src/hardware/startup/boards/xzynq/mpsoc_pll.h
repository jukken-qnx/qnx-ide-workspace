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

#ifndef __MPSOC_PLL_H__
#define __MPSOC_PLL_H__

#define CRL_APB_BASE                    0xFF5E0000
#define CFR_APB_BASE                    0xFD1A0000

#define MPSOC_ACPU_CTRL                 0x00000060
#define MPSOC_APLL_CFG                  0x00000024
#define MPSOC_PLL_STAT                  0x00000044
#define MPSOC_DDR_CTRL                  0x00000080
#define MPSOC_APLL_CTRL                 0x00000020
#define MPSOC_DPLL_CTRL                 0x0000002C
#define MPSOC_VPLL_CTRL                 0x00000038

/* ACPU control register fields */
#define ACPU_CLKACT_HALF_MASK           (0x1<<25)
#define ACPU_CLKACT_FULL_MASK           (0x1<<24)
#define ACPU_DIVISOR0_MASK              (0x3F<<8)
    #define GET_ACPU_DIVISOR0(v)            (((v) >> 8) & 0x3F)
#define ACPU_SRCSEL_MASK                (0x7)
    #define GET_ACPU_SRCSEL(v)              ((v) & 0x7)
    #define ACPU_SRCSEL_APLL                0
    #define ACPU_SRCSEL_DPLL                1
    #define ACPU_SRCSEL_VPLL                3

/* DDR clock control register fields */
#define DDR_DIVISOR0_MASK               (0x3F<<8)
    #define GET_DDR_DIVISOR0(v)            (((v) >> 8) & 0x3F)
#define DDR_SRCSEL_MASK                 (0x7)
    #define GET_DDR_SRCSEL(v)              ((v) & 0x7)
    #define DDR_SRCSEL_DPLL                0
    #define DDR_SRCSEL_VPLL                1

/* APLL clock control register fields */
#define POST_SRC_MASK                (0x7<<24)
    #define POST_SRC(v)                  ((v)<<24)
#define PRE_SRC_MASK                 (0x7<<20)
    #define PRE_SRC(v)                   ((v)<<20)
#define CLKOUTDIV_MASK               (1<<17)
#define DIV2_MASK                    (1<<16)
    #define GET_PLL_DIVIDER(v)           (((v) >> 16) & 0x1)
#define FBDIV_MASK                   (0x7F<<8)
    #define FBDIV(v)                     ((v)<<8)
    #define GET_FBDIV(val)               (((val)>>8) & 0x7F)
#define BYPASS_MASK                  (1<<3)
#define RESET_MASK                   1

/* APLL config register fields */
#define LOCK_DLY_MASK                (0x7F<<25)
    #define LOCK_DLY(v)                  ((v)<<25)
    #define GET_LOCK_DLY(reg)            (((reg) >> 25) & 0x7F)
#define LOCK_CNT_MASK                (0x3FF<<13)
    #define LOCK_CNT(v)                  ((v)<<13)
    #define GET_LOCK_CNT(reg)            (((reg) >>13) & 0x3FF)
#define LFHF_MASK                    (0x3<<10)
    #define LFHF(v)                      ((v)<<10)
    #define GET_LFHF(reg)                (((reg) >> 10) & 0x3)
#define CP_MASK                      (0xF<<5)
    #define CP(v)                        ((v)<<5)
    #define GET_CP(v)                    (((v)>>5) & 0xF)
#define RES_MASK                     (0x7)
    #define RES(v)                       (v)
    #define GET_RES(reg)                 ((reg) & 0x7)

#define TIMESTAMP_REF_CTRL_OFFSET       0x00000128
#define TIMESTAMP_SRC_SEL_PSS_REF_CLK   0x4
#define CTRL_REF_DIV0_MASK              (0x3F << 8)
#define CTRL_REF_SET_DIV0(div)          (((div) & 0x3F) << 8)
#define CTRL_REF_SRC_SEL_MASK           0x7
#define CTRL_REF_SET_SRC_SEL(sel)       ((sel) & CTRL_REF_SRC_SEL_MASK)

#endif //__MPSOC_PLL_H__
