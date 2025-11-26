/*
 * Copyright 2023-2024, BlackBerry Limited.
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

/*
 * Xilinx Zynq MPSoC board with Cortex-A53
 */

#include "startup.h"
#include <time.h>
#include "board.h"

/* Note: Change this to "_mpsoc" to use the watchdog-based reboot callout. */
static const struct callout_slot callouts[] = {
    { .offset = offsetof(struct callout_entry, reboot),
      .callout = &reboot_psci_smc
    },
};

static const struct debug_device debug_devices[] = {
    {   .name = "xzynq",
        /* Debug on UART 1 */
        .defaults[0] = "0xFF010000^0.115200.100000000.16",
        .init = init_xzynq,
        .put = put_xzynq,
        .callouts[0] = &display_char_xzynq,
        .callouts[1] = &poll_key_xzynq,
        .callouts[2] = &break_detect_xzynq,
    },
};

/*
 * main()
 *    Startup program executing out of RAM
 *
 * 1. It gathers information about the system and places it in a structure
 *    called the system page. The kernel references this structure to
 *    determine everything it needs to know about the system. This structure
 *    is also available to user programs (read only if protection is on)
 *    via _syspage->.
 *
 * 2. It (optionally) turns on the MMU and starts the next program
 *    in the image file system.
 */

int
main(int argc, char **argv, char **envv)
{
    int    opt;
    char   *p;
    unsigned num_axi_intc = 0;
    paddr_t axi_intc_base_addr, axi_intc_base_addrs[AXI_INTC_MAX_CONTROLLERS];
    uint32_t axi_intc_cascade_vectors[AXI_INTC_MAX_CONTROLLERS];
    int axi_intc_trig_modes[AXI_INTC_MAX_CONTROLLERS];

    add_callout_array(callouts, sizeof(callouts));

    // common options that should be avoided are:
    // "AD:F:f:I:i:K:M:N:o:P:R:S:Tvr:j:Z"
    while ((opt = getopt(argc, argv, COMMON_OPTIONS_STRING "a:")) != -1) {
        switch (opt) {
            case 'a':
                if ((num_axi_intc + 1) <= AXI_INTC_MAX_CONTROLLERS) {
                    axi_intc_base_addr = getsize(optarg, &p);
                    if(*p == ',') {
                        axi_intc_cascade_vectors[num_axi_intc] = (uint32_t)getsize(p + 1, &p);
                        if (*p == ',') {
                            axi_intc_trig_modes[num_axi_intc] = (int)getsize(p + 1, &p);
                        } else {
                            /* Default to level-triggered GIC interrupt if not specified. */
                            axi_intc_trig_modes[num_axi_intc] = 0;
                        }
                        axi_intc_base_addrs[num_axi_intc] = axi_intc_base_addr;
                        num_axi_intc++;
                    } else {
                        kprintf("Must specify a cascade vector for the '-a' option.\n");
                    }
                } else {
                    kprintf("Too many AXI INTC controllers specified (max %d)\n", AXI_INTC_MAX_CONTROLLERS);
                }
                break;
            default:
                handle_common_option(opt);
                break;
        }
    }

    /*
     * Initialize debugging output using handle_common_option values
     */
    select_debug(debug_devices, sizeof(debug_devices));

    kprintf("Xilinx KR260 starter kit  board startup\n");

    /*
     * Collect information on all free RAM in the system
     */
    mpsoc_init_raminfo(K26SOM_SDRAM_SIZE);

    /*
     * Get CPU frequency
     */
    if (cpu_freq == 0) {
        cpu_freq = mpsoc_get_cpu_clk();
    }

    /*
     * Remove RAM used by modules in the image
     */
    alloc_ram(shdr->ram_paddr, shdr->ram_size, 1);

    /*
     * Enable Hypervisor
     */
    hypervisor_init(0);

    /*
     * Initialize SMP
     */
    init_smp();

    /*
     * Initialize MMU
     */
    if (shdr->flags1 & STARTUP_HDR_FLAGS1_VIRTUAL) {
        init_mmu();
        board_mmu_enable();
    }

    /* Initialize the Interrupts related Information */
    init_intrinfo();

    /* Initialize the AXI INTC controllers if present */
    if (num_axi_intc) {
        init_axi_intrinfo(num_axi_intc, axi_intc_base_addrs, axi_intc_cascade_vectors);
        configure_axi_intc(num_axi_intc, axi_intc_base_addrs, axi_intc_cascade_vectors, axi_intc_trig_modes);
    }

    /* Initialize timestamp timer */
    mpsoc_timestamp_clk_init();

    /* Initialize the Timer related information */
    init_qtime();


    /* Init L2 Cache Controller */
    init_cacheattr();

    /* Initialize the CPU related information */
    init_cpuinfo();

    /* Initialize the Hwinfo section of the Syspage */
    init_hwinfo();

    add_typed_string(_CS_MACHINE, "Xilinx MPSoC KR260 starter board");

    /*
     * Load bootstrap executables in the image file system and Initialise
     * various syspage pointers. This must be the _last_ initialisation done
     * before transferring control to the next program.
     */
    init_system_private();

    board_mmu_disable();
    /*
     * This is handy for debugging a new version of the startup program.
     * Commenting this line out will save a great deal of code.
     */
    print_syspage();

    return 0;
}
