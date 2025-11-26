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
#include <arm/armboth_startup.h>
#include <soc/xilinx/mpsoc.h>

unsigned
board_smp_num_cpu(void)
{
    return 4;
}

void
board_smp_init(struct smp_entry *smp, unsigned num_cpus)
{
    smp->send_ipi = (void *)&sendipi_gic_v2;
}

int
board_smp_start(unsigned cpu, void (*start)(void))
{
    if (debug_flag > 1)
    {
        kprintf("board_smp_start: cpu%d -> %x\n", cpu, start);
    }
    board_mmu_disable();
    psci_smp_start(cpu, start);

    return 1;
}

unsigned
board_smp_adjust_num(unsigned cpu)
{
    return cpu;
}
