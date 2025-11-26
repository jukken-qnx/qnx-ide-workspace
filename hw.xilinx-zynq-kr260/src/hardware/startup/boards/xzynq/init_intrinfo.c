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

#include <startup.h>
#include <soc/xilinx/mpsoc.h>
#include "mpsoc_startup.h"

#define MPSOC_AXIPCIE_BASE         0xFD0E0000
#define MPSOC_AXIPCIE_SIZE         0x10

#define MPSOC_MISC_STATUS          0x400
#define MPSOC_MISC_MASK            0x404
#define MPSOC_INTPIN_STATUS        0x420
#define MPSOC_INTPIN_MASK          0x424
#define MPSOC_MSI_STATUS_LO        0x440
#define MPSOC_MSI_STATUS_HI        0x444
#define MPSOC_MSI_MASK_LO          0x448
#define MPSOC_MSI_MASK_HI          0x44C

#define GIC_PADDR                  (MPSOC_GIC_BASE)
#define GICD_PADDR                 (GIC_PADDR)
#define GICC_PADDR                 (GIC_PADDR+MPSOC_GICC_OFFSET)

static paddr_t mpsoc_pcie_misc_base = (MPSOC_AXIPCIE_BASE + MPSOC_MISC_STATUS);
static paddr_t mpsoc_intpin_base = (MPSOC_AXIPCIE_BASE + MPSOC_INTPIN_STATUS);
static paddr_t mpsoc_msi_base_low = (MPSOC_AXIPCIE_BASE + MPSOC_MSI_STATUS_LO);
static paddr_t mpsoc_msi_base_high = (MPSOC_AXIPCIE_BASE + MPSOC_MSI_STATUS_HI);
static paddr_t mpsoc_gpio_base = MPSOC_GPIO_BASE;

void init_intrinfo(void)
{
	static const struct startup_intrinfo intr[] =
	{
		{
			/* GPIO All banks shares the same interrupt */
			.vector_base  = 200,
			.num_vectors = 6*32,
			.cascade_vector = 48,
			.cpu_intr_base = 0,
			.cpu_intr_stride = 0,
			.flags = 0,
			.id = {.genflags = 0, .size = 0, .rtn = &interrupt_id_mpsoc_gpio},
			.eoi = {.genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_mpsoc_gpio},
			.mask = &interrupt_mask_mpsoc_gpio,
			.unmask = &interrupt_unmask_mpsoc_gpio,
			.config = NULL,
			.patch_data  = &mpsoc_gpio_base,
		},
		{
			/* First group of 32 MSI interrupts */
			.vector_base = 0x1000,
			.num_vectors = 32,
			.cascade_vector = 146,
			.cpu_intr_base = 0,
			.cpu_intr_stride = 0,
			.flags = INTR_FLAG_MSI,
			.id = {.genflags = INTR_GENFLAG_NOGLITCH, .size = 0, .rtn = &interrupt_id_mpsoc_msi},
			.eoi = {.genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_mpsoc_msi},
			.mask = &interrupt_mask_mpsoc_msi,
			.unmask = &interrupt_unmask_mpsoc_msi,
			.config = NULL,
			.patch_data = &mpsoc_msi_base_low,
		},
		{
			/* Second group of 32 MSI interrupts */
			.vector_base = 0x1020,
			.num_vectors = 32,
			.cascade_vector = 147,
			.cpu_intr_base = 32,
			.cpu_intr_stride = 0,
			.flags = INTR_FLAG_MSI,
			.id = {.genflags = INTR_GENFLAG_NOGLITCH, .size = 0, .rtn = &interrupt_id_mpsoc_msi},
			.eoi = {.genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_mpsoc_msi},
			.mask = &interrupt_mask_mpsoc_msi,
			.unmask = &interrupt_unmask_mpsoc_msi,
			.config = NULL,
			.patch_data = &mpsoc_msi_base_high,
		},
		{
			/* all 4 INTPIN's are multiplexed onto the same GIC vector */
			.vector_base = 0x1040,
			.num_vectors = 4,
			.cascade_vector = 148,
			.cpu_intr_base = 0,
			.cpu_intr_stride = 0,
			.flags = 0,
			.id = {.genflags = 0, .size = 0, .rtn = &interrupt_id_mpsoc_intpin},
			.eoi = {.genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_mpsoc_intpin},
			.mask = &interrupt_mask_mpsoc_intpin,
			.unmask = &interrupt_unmask_mpsoc_intpin,
			.config = NULL,
			.patch_data = &mpsoc_intpin_base,
		},
		{
			/*
			 * miscellaneous interrupts are multiplexed onto the same GIC vector
			 * The sources of these interrupts are related to PCIe defined status
			 * register changes (example link state) however the XZYNQ PCIe controller
			 * does not generate an interrupt via PCIe defined means (MSI/MSI-X) and
			 * instead provides this sideband interrupt. We currently treat the
			 * entire group as a single interrupt to mimic the defined PCIe behaviour
			 * so that the existing event handling of the PCI server can be used.
			 * The callouts manage the mask/unmask operations so that our common ISR's
			 * do not need to have these HW specifics in them. It will also allow us
			 * to separate the events in the future should that be desired/required
			 */
			.vector_base = 0x1044,
			.num_vectors = 1,
			.cascade_vector = 150,
			.cpu_intr_base = 0,
			.cpu_intr_stride = 0,
			.flags = 0,
			.id = {.genflags = 0, .size = 0, .rtn = &interrupt_id_mpsoc_pcie_misc},
			.eoi = {.genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_mpsoc_pcie_misc},
			.mask = &interrupt_mask_mpsoc_pcie_misc,
			.unmask = &interrupt_unmask_mpsoc_pcie_misc,
			.config = NULL,
			.patch_data = &mpsoc_pcie_misc_base,
		},
	};
	/* Initialise GIC */
	gic_v2_init(GICD_PADDR, GICC_PADDR);

	/* Add PCIe controller interrupt callouts */
	add_interrupt_array(intr, sizeof(intr));

}
