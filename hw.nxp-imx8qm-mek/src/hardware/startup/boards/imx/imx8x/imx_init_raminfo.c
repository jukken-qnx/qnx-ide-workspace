/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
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
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 * $
 */

/*
 * init_raminfo.c
 * Tell syspage about our RAM configuration
 */

#include <startup.h>
#include "board.h"
#include "imx_startup.h"

enum mem_layout_elems{
    START_ADDR = 0,
    END_ADDR,
    POPULATE
};

/* Memory layout table above 4G
* Warning: two SYSRAM regions must not be neighbors if
* Start addr and End addr are not specified.
* Last region must have end of ram specified ever.
*/
#if defined(IMX_SDRAM1_SIZE)
static const uint64_t mem_layout_above4G[][3] =
{
/*  { Start addr, End addr, populate } */
    { IMX_SDRAM1_BASE, IMX_SDRAM1_BASE + IMX_SDRAM1_SIZE - 1, 1}  /* SYSRAM */
};
#endif /* IMX_SDRAM1_SIZE */

/**
 * Add sysram memory regions based on memory layout table.
 *
 * @param mem_layout  Memory layout table
 * @param layout_size sizeof Memory layout table
 */
static void add_ram_regions(const uint64_t mem_layout[][3], const size_t layout_size){

    int region;
    const int regions = (int)(layout_size / 3 / sizeof(uint64_t));
    uint64_t curr_addr = mem_layout[0][START_ADDR];
    uint64_t size;

    /* For each memory region */
    for (region = 0; region < regions; region++) {
        if (((mem_layout[region][END_ADDR]) - mem_layout[region][START_ADDR]) == 0) {
            /* We don't know size of region! => Calculate size from start address of next element. */
            size = mem_layout[region + 1][START_ADDR] - curr_addr;
        } else {
            /* We know region size from mem_layout table */
            /* Use region size from mem_layout table */
            size = (mem_layout[region][END_ADDR] + 1) - curr_addr;
        }

        /* Populate memory region */
        if ((mem_layout[region][POPULATE]) && (size != 0)) {
            add_ram(curr_addr, size);
        }
        /* Update next region start address */
        curr_addr += size;
    }
}

/**
 * Add RAM area information to the system page.
 */
void imx_init_raminfo(const imx_startup_data_t *const startup_data, const uint64_t mem_layout[][3], const size_t layout_size)
{
    add_ram_regions(mem_layout, layout_size);

#if defined(IMX_SDRAM1_SIZE)
    #ifndef VARIANT_qm
    if (!startup_data->imx8dual_type)
    #else
    (void)startup_data;
    #endif
    {
        add_ram_regions(mem_layout_above4G, sizeof(mem_layout_above4G));
        as_add((uint64_t)IMX_SDRAM1_BASE, (uint64_t)IMX_SDRAM1_BASE + IMX_SDRAM1_SIZE - 1, AS_ATTR_RAM, "above4G", as_find(AS_NULL_OFF, "memory", NULL));
    }
#endif
}

