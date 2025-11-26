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

#include "startup.h"
#include "mpsoc_pll.h"
#include "board.h"
#include <soc/xilinx/mpsoc.h>

void mpsoc_timestamp_clk_init(void)
{
    uint32_t timestamp_ctrl_reg = in32(CRL_APB_BASE + TIMESTAMP_REF_CTRL_OFFSET);

    timestamp_ctrl_reg &= ~(CTRL_REF_SRC_SEL_MASK | CTRL_REF_DIV0_MASK);
    timestamp_ctrl_reg |= CTRL_REF_SET_SRC_SEL(TIMESTAMP_SRC_SEL_PSS_REF_CLK);
    timestamp_ctrl_reg |= CTRL_REF_SET_DIV0(1);

    out32(CRL_APB_BASE + TIMESTAMP_REF_CTRL_OFFSET , timestamp_ctrl_reg);
    for (int i=0; i< 100; i++) {
        __asm__ __volatile__("nop");
    }

    out32(CRL_APB_BASE + TIMESTAMP_REF_CTRL_OFFSET , timestamp_ctrl_reg);
    if (!timer_freq) {
        timer_freq = PSS_REF_CLK_FREQ;
    }
}

uint32_t mpsoc_get_cpu_clk(void)
{
    uint32_t arm_clock;
    uintptr_t base = CFR_APB_BASE;
    uint32_t acpu_ctrl_reg = in32(base + MPSOC_ACPU_CTRL);
    unsigned int pll_offset = 0;
    uint32_t pll_reg;

    switch (GET_ACPU_SRCSEL(acpu_ctrl_reg))
    {
        case ACPU_SRCSEL_APLL:
            pll_offset = MPSOC_APLL_CTRL;
            break;
        case ACPU_SRCSEL_DPLL:
            pll_offset = MPSOC_DPLL_CTRL;
            break;
        case ACPU_SRCSEL_VPLL:
            pll_offset = MPSOC_VPLL_CTRL;
            break;
        default:
            kprintf("Warning ACPU clock module using uncknown clock source");
            return 0;
    }

    pll_reg = in32(base + pll_offset);

    /* Formula:
     * CLOCK = PSS_BASE_CLOCK * FB_DIV/DIV_2
     */
    arm_clock = PSS_REF_CLK_FREQ * (GET_FBDIV(pll_reg) >> GET_PLL_DIVIDER(pll_reg));
    return arm_clock;
}
