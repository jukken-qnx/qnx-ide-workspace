/*
 * Copyright (c) 2023, BlackBerry Limited.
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

#include "ipl.h"
#include "imx_ipl.h"
#include "board_config.h"

/**
 *  Print board specific message
 */
void imx_print_board_mesage(void)
{
    char chip_type_str[CHIP_STRING_SIZE];
    char chip_rev_str[CHIP_STRING_SIZE];
    char cpu_type_str[CHIP_STRING_SIZE];

    imx_get_chip_info_str(chip_type_str, chip_rev_str, cpu_type_str);
    kprintf("\nWelcome to QNX Initial Program Loader for NXP i.MX8%s(%s) MEK Board (%s)\n",
            chip_type_str, chip_rev_str, cpu_type_str);
}

/**
 *  Get board specific configuration
 *
 * @param num_devs   pointer to number of devices.
 *
 * @return           board configuration data pointer --success otherwise NULL --failure
 */
const imx_board_config_t *const imx_get_board_config(uint32_t *const num_devs)
{
    if (num_devs == NULL) return NULL;

    *num_devs = NUM_ELTS(qm_mek_config);
    return qm_mek_config;
}

/**
 * Initialize serial console.
 *
 * @param ipc IPC handle.
 */
void imx_init_console(const sc_ipc_t ipc)
{
    static const imx_pad_t uart_pads[] = {
        {.pad = SC_P_UART0_RX, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_PU}, /* UART0_RX: DMA.UART0.RX, LSIO.GPIO0.IO20 = mux 0 */
        {.pad = SC_P_UART0_TX, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_PU}, /* UART0_TX: DMA.UART0.TX, LSIO.GPIO0.IO21 = mux 0 */
        {0}
    };

    static const imx_clk_t uart_clk[] = {
            {.rsrc = SC_R_UART_0, .clk = SC_PM_CLK_PER, .rate = 80000000U, .enable = true, .autog = false},
            {0}
    };

    /* Configure UART clock */
    config_clock(ipc, uart_clk);

    /* Configure UART pads */
    config_pinmux(ipc, uart_pads);

    /* Initialize serial interface, oversampling ratio = 7 */
    imx_init_lpuart((unsigned long)IMX_CONSOLE_UART_BASE, IMX_CONSOLE_UART_BAUD_RATE, uart_clk[0].rate, 7U);
}


