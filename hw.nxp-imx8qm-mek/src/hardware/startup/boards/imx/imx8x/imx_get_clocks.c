/*
 * Copyright (c) 2016, 2023, 2025, BlackBerry Limited.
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

/**
 * Return Cortex-A53/72 clock frequency.
 *
 * @param ipc      IPC handle.
 * @param resource CPU core index.
 *
 * @return         Cortex-A53/72 clock frequency (in herz).
 */
uint32_t imx_get_cpu_clk(sc_ipc_t ipc, sc_rsrc_t resource)
{
    sc_pm_clock_rate_t rate;

    (void)sc_pm_get_clock_rate(ipc, resource, SC_PM_CLK_CPU, &rate);

    return (uint32_t)rate;
}

/**
 * Print chip information and input clock module speed.
 *
 * @param startup_data  Pointer to the startup data.
 */
void imx_dump_clocks(imx_startup_data_t * startup_data)
{
    sc_pm_clock_rate_t rate;
    sc_pm_power_mode_t mode;

#if defined (AARCH64_CPU_FLAG_IMX8QM_TLB_ERRATA)
    {
        /* Symptoms:
         * In some cases an MMU invalidate fails to take effect
         * on the other cluster from the initiator (e.g. A53 to A72)
         *
         * Note:
         * - Applicable only if Board Rev < 2.0(B0)
         * - Temporary resolution since board Rev < 2.0 would not be shipped to the production
         * - Remove once hardware fix will be carried out on B0 silicon
         * - JI:2212415
         */
        struct cpuinfo_entry    *cpu;

        if ((startup_data->chip_rev == IMX_CHIP_REV_A) || (startup_data->chip_rev == IMX_CHIP_REV_B)) {
            cpu = &lsp.cpuinfo.p[0];
            cpu->flags |= AARCH64_CPU_FLAG_IMX8QM_TLB_ERRATA;
        }
    }
#endif
    if (debug_flag) {
        kprintf("\n");
        print_chip_info(startup_data->ipc);
        kprintf("\n");
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_A53, SC_PM_CLK_CPU, &rate);
        kprintf("Cortex-A53    : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_A72, SC_PM_CLK_CPU, &rate);
        kprintf("Cortex-A72    : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_DRC_0, SC_PM_CLK_MISC0, &rate);
        kprintf("DDR speed     : %dkHz\n", SAFE_DIVIDE((rate * 2), ONE_KHZ));
        kprintf("UART0 clock   : %dkHz\n", SAFE_DIVIDE(startup_data->imx_uart_clock[0], ONE_KHZ));
        kprintf("UART1 clock   : %dkHz\n", SAFE_DIVIDE(startup_data->imx_uart_clock[1], ONE_KHZ));
        kprintf("UART2 clock   : %dkHz\n", SAFE_DIVIDE(startup_data->imx_uart_clock[2], ONE_KHZ));
        kprintf("UART3 clock   : %dkHz\n", SAFE_DIVIDE(startup_data->imx_uart_clock[3], ONE_KHZ));
#ifdef VARIANT_qm
        kprintf("UART4 clock   : %dkHz\n", SAFE_DIVIDE(startup_data->imx_uart_clock[4], ONE_KHZ));
#endif
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_GPT_0, SC_PM_CLK_PER, &rate);
        kprintf("GPT1 clock    : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_FSPI_0 , SC_PM_CLK_PER, &rate);
        kprintf("FlexSPI0 clock: %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_SDHC_0, SC_PM_CLK_PER, &rate);
        (void)sc_pm_get_resource_power_mode(startup_data->ipc, SC_R_SDHC_0, &mode);
        kprintf("USDHC0 clock  : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        kprintf("USDHC0 power  : %d\n", mode);
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_SDHC_1, SC_PM_CLK_PER, &rate);
        (void)sc_pm_get_resource_power_mode(startup_data->ipc, SC_R_SDHC_1, &mode);
        kprintf("USDHC1 clock  : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        kprintf("USDHC1 power  : %d\n", mode);
        (void)sc_pm_get_clock_rate(startup_data->ipc, SC_R_SDHC_2, SC_PM_CLK_PER, &rate);
        (void)sc_pm_get_resource_power_mode(startup_data->ipc, SC_R_SDHC_2, &mode);
        kprintf("USDHC2 clock  : %dkHz\n", SAFE_DIVIDE(rate, ONE_KHZ));
        kprintf("USDHC2 power  : %d\n", mode);
        kprintf("LPSPI0 clock  : %dkHz\n", SAFE_DIVIDE(startup_data->imx_spi_clk[0], ONE_KHZ));
        kprintf("LPSPI1 clock  : %dkHz\n", SAFE_DIVIDE(startup_data->imx_spi_clk[1], ONE_KHZ));
        kprintf("LPSPI2 clock  : %dkHz\n", SAFE_DIVIDE(startup_data->imx_spi_clk[2], ONE_KHZ));
        kprintf("LPSPI3 clock  : %dkHz\n", SAFE_DIVIDE(startup_data->imx_spi_clk[3], ONE_KHZ));
        /* Call board-level clocks function to print any specific clocks */
	imx_dump_board_specific_clocks(startup_data);
    }
}

