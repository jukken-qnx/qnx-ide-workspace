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

#define AXI_INTC_VECTOR_BASE       0x2000
#define AXI_INTC_NUM_VECTORS       0x20

/*
 * Store the base address in a global array so the patcher can
 * retrieve them later.
 */
static paddr_t mpsoc_axi_intc_base_addrs[AXI_INTC_MAX_CONTROLLERS];

static struct startup_intrinfo axi_intc_intr[] =
{
	{
		/*
		 * intrinfo template for an AXI INTC interrupt controller
		 * vector_base, cascade_vector, patch_data to be overriden by init_axi_intrinfo().
		 */
		.vector_base = 0,
		.num_vectors = AXI_INTC_NUM_VECTORS,
		.cascade_vector = 0,
		.cpu_intr_base = 0,
		.cpu_intr_stride = 0,
		.flags = 0,
		.id = {.genflags = 0, .size = 0, .rtn = &interrupt_id_axi_intc},
		.eoi = {.genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_axi_intc},
		.mask = &interrupt_mask_axi_intc,
		.unmask = &interrupt_unmask_axi_intc,
		.config = NULL,
		.patch_data = NULL,
	},
};

void init_axi_intrinfo(const unsigned num_axi_intc, const paddr_t* const axi_intc_base_addrs, const uint32_t* const axi_intc_cascade_vectors)
{
	unsigned i = 0;

	/* Validate arguments */
	ASSERT(num_axi_intc <= AXI_INTC_MAX_CONTROLLERS);
	ASSERT(axi_intc_base_addrs != NULL);
	ASSERT(axi_intc_cascade_vectors != NULL);

	for (i = 0; i < num_axi_intc; i++) {
		axi_intc_intr->vector_base = AXI_INTC_VECTOR_BASE + (AXI_INTC_NUM_VECTORS * i);
		axi_intc_intr->cascade_vector = axi_intc_cascade_vectors[i];

		/*
		 * Need to store the base address in a global array so the patcher can
		 * retrieve it later.
		 */
		mpsoc_axi_intc_base_addrs[i] = axi_intc_base_addrs[i];
		axi_intc_intr->patch_data = &mpsoc_axi_intc_base_addrs[i];

		/* Validate intrinfo values */
		ASSERT(axi_intc_intr->vector_base >= AXI_INTC_VECTOR_BASE);
		ASSERT(axi_intc_intr->cascade_vector != 0);
		ASSERT(axi_intc_intr->patch_data != NULL);

		/* Add AXI INTC controller interrupt callouts */
		add_interrupt_array(axi_intc_intr, sizeof(axi_intc_intr));
	}
}
