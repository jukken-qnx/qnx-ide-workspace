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


#ifndef BOARD_CONFIG_H_
#define BOARD_CONFIG_H_

#include "imx_ipl.h"

const imx_board_config_t qm_mek_config [] = {
#if (IMX_QSPI_BOOT == 1)
    /* FSPI */
    {
        .clks = (imx_clk_t[])
        {
            {.rsrc = SC_R_FSPI_0, .clk = SC_PM_CLK_PER, .rate = 166000000U, .enable = true, .autog = false},
            {0}
        },
        .pads = (imx_pad_t[])
        {
            {.pad = SC_P_QSPI0A_DATA0, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DATA1, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DATA2, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DATA3, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DQS,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_SS0_B, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_SCLK,  .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_SCLK,  .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA0, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA1, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA2, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA3, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {0}
        }
    },
#endif
    /* USDHC0 */
    {
        .clks = (imx_clk_t[])
        {
            {.rsrc = SC_R_SDHC_0, .clk = SC_PM_CLK_PER, .rate = 400000000U, .enable = true, .autog = true},
            {0}
        },
        .pads = (imx_pad_t[])
        {
            /* Pad configuration: pad, mux, config, dse, ps */
            {.pad = SC_P_EMMC0_CLK,     .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* CLK */
            {.pad = SC_P_EMMC0_CMD,     .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* CMD */
            {.pad = SC_P_EMMC0_DATA0,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA0 */
            {.pad = SC_P_EMMC0_DATA1,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA1 */
            {.pad = SC_P_EMMC0_DATA2,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA2 */
            {.pad = SC_P_EMMC0_DATA3,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA3 */
            {.pad = SC_P_EMMC0_DATA4,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA4 */
            {.pad = SC_P_EMMC0_DATA5,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA5 */
            {.pad = SC_P_EMMC0_DATA6,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA6 */
            {.pad = SC_P_EMMC0_DATA7,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA7 */
            {.pad = SC_P_EMMC0_STROBE,  .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PD},  /* STROBE */
            {.pad = SC_P_EMMC0_RESET_B, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE}, /* RESET_B */
            {0}
        }
    },
    /* USDHC1 */
    {
        .clks = (imx_clk_t[])
        {
            {.rsrc = SC_R_SDHC_1, .clk = SC_PM_CLK_PER, .rate = 198000000U, .enable = true, .autog = false},
            {0}
        },
        .pads = (imx_pad_t[])
        {
            /* Pad configuration: pad, mux, config, dse, ps */
            {.pad = SC_P_USDHC1_CLK,     .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* CLK */
            {.pad = SC_P_USDHC1_CMD,     .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* CMD */
            {.pad = SC_P_USDHC1_DATA0,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* DATA0 */
            {.pad = SC_P_USDHC1_DATA1,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* DATA1 */
            {.pad = SC_P_USDHC1_DATA2,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* DATA2 */
            {.pad = SC_P_USDHC1_DATA3,   .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_OUT_IN, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* DATA3 */
            {.pad = SC_P_USDHC1_DATA6,   .mux = IMX_PAD_ALT_2, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* WP */
            {.pad = SC_P_USDHC1_DATA7,   .mux = IMX_PAD_ALT_2, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* CD_B */
            {.pad = SC_P_USDHC1_RESET_B, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PU}, /* RESET_B */
            {.pad = SC_P_USDHC1_VSELECT, .mux = IMX_PAD_ALT_0, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PU}, /* VSELECT */
            {.pad = SC_P_USDHC1_STROBE,  .mux = IMX_PAD_ALT_3, .config = SC_PAD_CONFIG_NORMAL, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* Route as GPIO and enable pull-up */
            {0}
        }
    },
};

#endif /* BOARD_CONFIG_H_ */

