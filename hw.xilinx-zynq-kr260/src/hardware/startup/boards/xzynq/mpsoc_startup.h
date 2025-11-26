/*
 * Copyright 2018, 2023, BlackBerry Limited.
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


#ifndef __MPSOC_STARTUP_H
#define __MPSOC_STARTUP_H

extern struct callout_rtn reboot_mpsoc;

extern struct callout_rtn display_char_xzynq;
extern struct callout_rtn poll_key_xzynq;
extern struct callout_rtn break_detect_xzynq;

extern struct callout_rtn interrupt_id_mpsoc_intpin;
extern struct callout_rtn interrupt_eoi_mpsoc_intpin;
extern struct callout_rtn interrupt_mask_mpsoc_intpin;
extern struct callout_rtn interrupt_unmask_mpsoc_intpin;

extern struct callout_rtn interrupt_id_mpsoc_msi;
extern struct callout_rtn interrupt_eoi_mpsoc_msi;
extern struct callout_rtn interrupt_mask_mpsoc_msi;
extern struct callout_rtn interrupt_unmask_mpsoc_msi;

extern struct callout_rtn interrupt_id_mpsoc_pcie_misc;
extern struct callout_rtn interrupt_eoi_mpsoc_pcie_misc;
extern struct callout_rtn interrupt_mask_mpsoc_pcie_misc;
extern struct callout_rtn interrupt_unmask_mpsoc_pcie_misc;

extern struct callout_rtn interrupt_id_mpsoc_gpio;
extern struct callout_rtn interrupt_eoi_mpsoc_gpio;
extern struct callout_rtn interrupt_mask_mpsoc_gpio;
extern struct callout_rtn interrupt_unmask_mpsoc_gpio;

extern struct callout_rtn interrupt_id_axi_intc;
extern struct callout_rtn interrupt_eoi_axi_intc;
extern struct callout_rtn interrupt_mask_axi_intc;
extern struct callout_rtn interrupt_unmask_axi_intc;

uint32_t mpsoc_get_cpu_clk(void);
void mpsoc_timestamp_clk_init(void);
void mpsoc_init_raminfo(unsigned ram_size_mb);
void mpsoc_init_qtime(void);
void mpsoc_init_usb(void);

void hwi_mpsoc(void);

extern void init_xzynq(unsigned channel, const char *init, const char *defaults);
extern void put_xzynq(int character);

/* AXI INTC Support */
#define AXI_INTC_MAX_CONTROLLERS 4
void init_axi_intrinfo(const unsigned num_axi_intc, const paddr_t* const axi_intc_base_addrs, const uint32_t* const axi_intc_cascade_vectors);
void configure_axi_intc(const unsigned num_axi_intc, const paddr_t* const axi_intc_base_addrs, const uint32_t* const axi_intc_cascade_vectors, const int* const axi_intc_trig_modes);

#endif
