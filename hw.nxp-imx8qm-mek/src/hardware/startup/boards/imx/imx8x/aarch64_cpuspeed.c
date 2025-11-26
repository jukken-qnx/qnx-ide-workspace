/*
 * Copyright (c) 2018 BlackBerry Limited.
 * Copyright 2018 NXP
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

#include <startup.h>
#include <soc/nxp/imx8/common/sci/sci.h>
#include "imx_startup.h"

/*
 * Calculate the core frequency (in MHz).
 *
* @return Core frequency (in MHz)
 */
uint32_t aarch64_cpuspeed(void)
{
    uint64_t            part_num;
    sc_pm_clock_rate_t  rate;

    /* Get core part number information */
    part_num = (uint64_t)((aa64_sr_rd64(midr_el1) & 0xFFF0LL) >> 4) ;

    /* Get core frequency */
    switch (part_num) {
    case 0x0D04:
        /* Cortex-A35 */
        (void)sc_pm_get_clock_rate(imx8_startup_data.ipc, SC_R_A35, SC_PM_CLK_CPU, &rate);
        break;
    case 0x0D03:
        /* Cortex-A53 */
        (void)sc_pm_get_clock_rate(imx8_startup_data.ipc, SC_R_A53, SC_PM_CLK_CPU, &rate);
        break;
    case 0x0D08:
        /* Cortex-A72 */
        (void)sc_pm_get_clock_rate(imx8_startup_data.ipc, SC_R_A72, SC_PM_CLK_CPU, &rate);
        break;
    default:
        rate = 0;
        break;
    }

    return (uint32_t)(rate / 1000000);
}

