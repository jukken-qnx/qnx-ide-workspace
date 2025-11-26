/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2019 NXP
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
 *
 */

#include <sys/srcversion.h>
#include <hw/inout.h>
#include <soc/nxp/imx8/common/sci/sci.h>
#include <aarch64/cci400.h>
#include "ipl.h"
#include "imx_ipl.h"

/**
 * i.MX IPL source file.
 *
 * @file       ipl/boards/imx8x/init.c
 * @addtogroup ipl
 * @{
 */

#if (IMX_ARM_TRUSTED_FW == 0) && defined(VARIANT_qm)
/* Code performed if SCI error occurs */
static void sci_error_occurred(void) {
    /* coverity[no_escape] - Suppress coverity INFINITE_LOOP error */
    while (1) {
    }
}
#endif

/**
 * Print error information about unsuccessful power up.
 *
 * @param resource   Resource number to print.
 * @param sc_status  SC status information to print.
 */
static void imx_print_power_up_fail(const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s power up failed SC status: %s\n",
            sc_rsrc2str(resource), sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful clock setup.
 *
 * @param resource  Resource number to print.
 * @param freq      Frequency in Hz to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_set_clock_fail(const sc_rsrc_t resource, const uint32_t freq, const sc_err_t sc_status)
{
    kprintf("%s set clock root to %d Hz failed. SC status: %s\n",
            sc_rsrc2str(resource), freq, sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful clock enable.
 *
 * @param resource  Resource number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_clock_enable_fail(const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s enable of clock root failed. SC status: %s\n",
            sc_rsrc2str(resource), sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful clock disable.
 *
 * @param resource  Resource number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_clock_disable_fail(const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s disable of clock root failed. SC status: %s\n",
            sc_rsrc2str(resource), sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful setup of mux.
 *
 * @param pad       Pad number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_set_mux_fail(const sc_pad_t pad, const sc_err_t sc_status)
{
    kprintf("sc_pad_set_mux failed for pad %d. SC status: %s\n",
            pad, sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful setup of electric features.
 *
 * @param pad       Pad number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_set_gp_fail(const sc_pad_t pad, const sc_err_t sc_status)
{
    kprintf("sc_pad_set_gp_28fdsoi failed for pad failed for pad %d. SC status: %s\n",
            pad, sc_status2str(sc_status));
}

#if (IMX_ARM_TRUSTED_FW == 0)
/**
 * Print error information about unsuccessful CPU start.
 *
 * @param resource   Resource number to print.
 * @param sc_status  SC status information to print.
 */
static void imx_print_cpu_start_fail(const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s cpu start failed. SC status: %s\n",
            sc_rsrc2str(resource), sc_status2str(sc_status));
}
#endif

/**
 * configure pinmux
 *
 * @param ipc           IPC handle.
 * @param pads          pointer to pads configuration data.
 */
void config_pinmux(const sc_ipc_t ipc, const imx_pad_t *const pads)
{
    sc_err_t sci_err;
    const imx_pad_t *ppads = pads;

    while (ppads->pad != 0){
        sci_err = sc_pad_set_mux(ipc, ppads->pad, ppads->mux, ppads->config, SC_PAD_ISO_OFF);
        if (sci_err != SC_ERR_NONE) {
            imx_print_set_mux_fail(ppads->pad, sci_err);
        }
        sci_err = sc_pad_set_gp_28fdsoi(ipc, ppads->pad, ppads->dse, ppads->ps);
        if (sci_err != SC_ERR_NONE) {
            imx_print_set_gp_fail(ppads->pad, sci_err);
        }
        ppads++;
    }
}

/**
 * configure pinmux
 *
 * @param ipc            IPC handle.
 * @param pads_size      pointer to clock configuration data.
 */
void config_clock(const sc_ipc_t ipc, const imx_clk_t *const clk)
{
    sc_err_t sci_err;
    const imx_clk_t *pclk = clk;
    sc_pm_clock_rate_t rate;

    while (pclk->rsrc != 0){
        /* Power up */
        sci_err = sc_pm_set_resource_power_mode(ipc, pclk->rsrc, SC_PM_PW_MODE_ON);
        if (sci_err != SC_ERR_NONE) {
            imx_print_power_up_fail(pclk->rsrc, sci_err);
        }

        if (pclk->enable == true) {
            /* Disable peripheral clock */
            sci_err = sc_pm_clock_enable(ipc, pclk->rsrc, pclk->clk, false, false);
            if (sci_err != SC_ERR_NONE) {
                imx_print_clock_disable_fail(pclk->rsrc, sci_err);
            }
            /* Set clock rate */
            rate = pclk->rate;
            sci_err = sc_pm_set_clock_rate(ipc, pclk->rsrc, pclk->clk, &rate);
            if (sci_err != SC_ERR_NONE) {
                imx_print_set_clock_fail(pclk->rsrc, rate, sci_err);
            }
            /* Enable peripheral clock */
            sci_err = sc_pm_clock_enable(ipc, pclk->rsrc, pclk->clk, true, pclk->autog);
            if (sci_err != SC_ERR_NONE) {
                imx_print_clock_enable_fail(pclk->rsrc, sci_err);
            }
        } else {
            sci_err = sc_pm_clock_enable(ipc, pclk->rsrc, pclk->clk, false, false);
            if (sci_err != SC_ERR_NONE) {
                imx_print_clock_disable_fail(pclk->rsrc, sci_err);
            }
        }
        pclk++;
    }
}

/**
 * Enable clock gate and configure clock path for devices used by IPL.
 *
 * @param ipc IPC handle.
 */
void imx_init_clocks(const sc_ipc_t ipc)
{

    uint32_t num_devs = 0;
    const imx_board_config_t *const config = imx_get_board_config(&num_devs);

    if (config != NULL) {
        for (uint32_t i = 0 ; i < num_devs; i++) {
            config_clock(ipc, config[i].clks);
        }
    }
    /* Variant/board specific clock configuration*/
    imx_init_variant_clocks(ipc);
}

/**
 * Initialize peripheral controller's PINs routing and electric PIN properties.
 *
 * @param ipc IPC handle.
 */
void imx_init_pinmux(const sc_ipc_t ipc)
{
    uint32_t num_devs = 0;
    const imx_board_config_t *const config = imx_get_board_config(&num_devs);

    if (config != NULL) {
        for (uint32_t i = 0 ; i < num_devs; i++) {
            config_pinmux(ipc, config[i].pads);
        }
    }
    /* Variant/board specific pinmux configuration*/
    imx_init_variant_pinmux(ipc);
}

#if (IMX_ARM_TRUSTED_FW == 0)
#ifdef VARIANT_qm
/**
 * Initialize a53 and a72 secondary cores.
 *
 * @param ipc              IPC handle.
 * @param imx_chip_info    Pointer to imx8_chip_info_t.
 *
 */
static void init_a53_a72_cores(const sc_ipc_t ipc, const imx8_chip_info_t *const imx_chip_info)
{
    sc_rsrc_t cpu, cpu_count;
    sc_err_t sci_err;

    /* Enable Non-secure access to CCI-400 registers */
    out32((IMX_CCI400_BASE + ARM_CCI400_SECURE_ACCESS), ARM_CCI400_SECURE_ACCESS_NS_ACCESS_EN_MASK);

    /* Power up cluster 0 */
    sci_err = sc_pm_set_resource_power_mode(ipc, SC_R_A53, SC_PM_PW_MODE_ON);
    if (sci_err != SC_ERR_NONE) {
        imx_print_power_up_fail(SC_R_A53, sci_err);
    }
    /* Start Cortex-A53 cores 1 - 4 */
    for (cpu = SC_R_A53_1; cpu <= SC_R_A53_3; cpu++) {
        /* IPC to power up and boot other cores */
        sci_err = sc_pm_set_resource_power_mode(ipc, cpu, SC_PM_PW_MODE_ON);
        if (sci_err != SC_ERR_NONE) {
            imx_print_power_up_fail(cpu, sci_err);
        }
        sci_err = sc_pm_cpu_start(ipc, cpu, true, 0x80000000);
        if (sci_err != SC_ERR_NONE) {
            imx_print_cpu_start_fail(cpu, sci_err);
        }
    }
    /* Enable issuing of DVM message & snoop requests from slave interface 3 */
    out32((IMX_CCI400_BASE + ARM_CCI400_SI3_SNOOP_CONTROL),
        (ARM_CCI400_SI3_SNOOP_CONTROL_DVM_MSG_EN_MASK |
        ARM_CCI400_SI3_SNOOP_CONTROL_ISSUING_OF_SNOOP_EN_MASK));
    while ((in32(IMX_CCI400_BASE + ARM_CCI400_STATUS) & ARM_CCI400_STATUS_CHANGE_PENDING_MASK) != 0) {
    }

    /* Power up cluster 1 */
    if (sc_pm_set_resource_power_mode(ipc, SC_R_A72, SC_PM_PW_MODE_ON) != SC_ERR_NONE) {
        sci_error_occurred();
    }
    /* Start Cortex-A72 core */
    cpu_count = (imx_chip_info->variant == IMX8_CHIP_VARIANT_QP) ? (sc_rsrc_t)SC_R_A72_0 : (sc_rsrc_t)SC_R_A72_1;
    for (cpu = SC_R_A72_0; cpu <= cpu_count; cpu++) {
        /* IPC to power up and boot other cores */
        sci_err = sc_pm_set_resource_power_mode(ipc, cpu, SC_PM_PW_MODE_ON);
        if (sci_err != SC_ERR_NONE) {
            imx_print_power_up_fail(cpu, sci_err);
        }
        sci_err = sc_pm_cpu_start(ipc, cpu, true, 0x80000000);
        if (sci_err != SC_ERR_NONE) {
            imx_print_cpu_start_fail(cpu, sci_err);
        }
    }
    /* Enable issuing of DVM message & snoop requests from slave interface 4 */
    out32((IMX_CCI400_BASE + ARM_CCI400_SI4_SNOOP_CONTROL),
        (ARM_CCI400_SI4_SNOOP_CONTROL_DVM_MSG_EN_MASK |
        ARM_CCI400_SI4_SNOOP_CONTROL_ISSUING_OF_SNOOP_EN_MASK));
    while ((in32(IMX_CCI400_BASE + ARM_CCI400_STATUS) & ARM_CCI400_STATUS_CHANGE_PENDING_MASK) != 0) {
    }

    return;
}
#else
/**
 * Initialize a35 secondary cores.
 *
 * @param ipc              IPC handle.
 * @param imx_chip_info    Pointer to imx8_chip_info_t.
 *
 */
static void init_a35_cores(const sc_ipc_t ipc, const imx8_chip_info_t *const imx_chip_info)
{
    sc_rsrc_t cpu, cpu_count;
    sc_err_t sci_err;

    /* Start Cortex-A35 cores 1 - 2 || 4 for non-qm variants */
    cpu_count = (imx_chip_info->type == IMX8_CHIP_TYPE_QXP) ? (sc_rsrc_t)SC_R_A35_3 : (sc_rsrc_t)SC_R_A35_1;
    for (cpu = SC_R_A35_1; cpu <= cpu_count; cpu++) {
        /* IPC to power up and boot other cores */
        sci_err = sc_pm_set_resource_power_mode(ipc, cpu, SC_PM_PW_MODE_ON);
        if (sci_err != SC_ERR_NONE) {
            imx_print_power_up_fail(cpu, sci_err);
        }
        sci_err = sc_pm_cpu_start(ipc, cpu, false, 0x80000000);
        if (sci_err != SC_ERR_NONE) {
            imx_print_cpu_start_fail(cpu, sci_err);
        }
        sci_err = sc_pm_cpu_start(ipc, cpu, true, 0x80000000);
        if (sci_err != SC_ERR_NONE) {
            imx_print_cpu_start_fail(cpu, sci_err);
        }
    }
}
#endif
/**
 * Initialize secondary cores.
 *
 * @param ipc IPC handle.
 */
void imx_init_cores(const sc_ipc_t ipc)
{
	const imx8_chip_info_t *const imx_chip_info = imx_get_chip_info();
#ifdef VARIANT_qm	
        init_a53_a72_cores(ipc, imx_chip_info);
#else
        init_a35_cores(ipc, imx_chip_info);
#endif
}
#endif

/** @} */ /* End of ipl */

