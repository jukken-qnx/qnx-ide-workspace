/*
 * Copyright 2020, 2023, BlackBerry Limited.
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
#include "board.h"

/* AXI INTC register definitions */
#define AXI_INTC_MER_OFFSET        0x1C
#define AXI_INTC_MER_ME_BIT        0x01        // Master Enable
#define AXI_INTC_MER_HIE_BIT       0x02        // Hardware Interrupt Enable

void configure_axi_intc(const unsigned num_axi_intc, const paddr_t* const axi_intc_base_addrs,
    const uint32_t* const axi_intc_cascade_vectors, const int* const axi_intc_trig_modes)
{
    unsigned int i = 0;

    /* Validate arguments */
    ASSERT(num_axi_intc <= AXI_INTC_MAX_CONTROLLERS);
    ASSERT(axi_intc_base_addrs != NULL);
    ASSERT(axi_intc_cascade_vectors != NULL);
    ASSERT(axi_intc_trig_modes != NULL);

    for (i = 0; i < num_axi_intc; i++) {
        /* Set the GIC IRQ trigger mode as desired. */
        gic_v2_set_intr_trig_mode((int)axi_intc_cascade_vectors[i], axi_intc_trig_modes[i]);

        /*
         * AXI interrupt controller has a Master enable register. It needs to be
         * set for the block to work.
         */
        out32((axi_intc_base_addrs[i] + AXI_INTC_MER_OFFSET),
            (AXI_INTC_MER_HIE_BIT | AXI_INTC_MER_ME_BIT));
    }
}
