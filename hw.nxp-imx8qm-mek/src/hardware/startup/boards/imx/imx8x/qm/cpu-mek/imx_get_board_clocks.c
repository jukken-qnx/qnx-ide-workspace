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
 */
#include <startup.h>
#include "imx_startup.h"
#include <soc/nxp/imx8/common/sci/sci.h>

void imx_dump_board_specific_clocks(imx_startup_data_t *const startup_data)
{
        sc_pm_clock_rate_t rate;
        sc_pm_power_mode_t mode;

        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_CAN_0, SC_PM_CLK_PER, &rate);
        kprintf("FLEXCAN0 clock : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_CAN_1, SC_PM_CLK_PER, &rate);
        kprintf("FLEXCAN1 clock : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_CAN_2, SC_PM_CLK_PER, &rate);
        kprintf("FLEXCAN2 clock : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        kprintf("\n");
         /* GPU 0 */
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_CLK_PER, &rate);
        kprintf("GPU0-Core clock  : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_CLK_MISC, &rate);
        kprintf("GPU0-Shader clock: %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_resource_power_mode(startup_data->ipc, SC_R_GPU_0_PID0, &mode);
        kprintf("GPU0 power mode  : %d\n", mode);
        /* GPU 1 */
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_CLK_PER, &rate);
        kprintf("GPU1-Core clock  : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_CLK_MISC, &rate);
        kprintf("GPU1-Shader clock: %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_resource_power_mode(startup_data->ipc, SC_R_GPU_1_PID0, &mode);
        kprintf("GPU1 power mode  : %d\n", mode);
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_NAND, SC_PM_CLK_PER, &rate);
        kprintf("BCH clock  : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_NAND, SC_PM_CLK_MST_BUS, &rate);
        kprintf("GPMI clock: %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_resource_power_mode(startup_data->ipc, SC_R_NAND, &mode);
        kprintf("NAND power mode  : %d\n", mode);
}

