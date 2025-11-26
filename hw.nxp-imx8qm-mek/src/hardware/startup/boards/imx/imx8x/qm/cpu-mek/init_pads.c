/*
 * Copyright (c) 2016, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2019, 2023-2025 NXP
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
#include <soc/nxp/imx8/common/imx_gpio.h>
#include <soc/nxp/imx8/common/sci/sci.h>
#include <soc/nxp/imx8/qm/imx8qm_pads.h>
#include "board.h"
#include "imx_startup.h"

/* Definition of PADS alternate functions */
#define IMX_PAD_ALT_0   0   /* PAD alternate function 0 */
#define IMX_PAD_ALT_1   1   /* PAD alternate function 1 */
#define IMX_PAD_ALT_2   2   /* PAD alternate function 2 */
#define IMX_PAD_ALT_3   3   /* PAD alternate function 3 */

/* Structure encapsulating all pad configuration */
typedef struct {
    sc_pad_t                pad;    /* PAD name */
    uint8_t                 mux;    /* PAD mux (pad alternate function) */
    sc_pad_config_t         cfg;    /* PAD configuration - Normal, Open drain, ... */
    sc_pad_iso_t            iso;    /* PAD isolation */
    sc_pad_28fdsoi_dse_t    dse;    /* PAD drive strength */
    sc_pad_28fdsoi_ps_t     ps;     /* PAD pull selection */
} imx_pad_t;

#ifdef IMX8_DEBUG
/**
 * Software delay loop function.
 *
 * @param   timeout - number of NOP instructions to be executed.
 */
static void imx_delay(uint32_t timeout)
{
    while (timeout--) {
        __asm__ __volatile__("nop");
    }
}
#endif

/**
 * Print error information about unsuccessful setup of mux.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param pad       Pad number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_set_mux_fail(const char *const func_name, const sc_pad_t pad, const sc_err_t sc_status)
{
    kprintf("%s: sc_pad_set_mux failed for pad %u. SC status: %s\n", func_name, pad, sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful setup of electric features.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param pad       Pad number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_set_gp_fail(const char *const func_name, const sc_pad_t pad, const sc_err_t sc_status)
{
    kprintf("%s: sc_pad_set_gp_28fdsoi failed for pad %u. SC status: %s\n", func_name, pad, sc_status2str(sc_status));
}

/**
 * PAD configuration routine.
 *
 * @param ipc  IPC handle.
 * @param pads Pointer to PAD configuration array.
 * @param size Number of pads for configuration.
 *
 * @retval 0  PAD configuration OK.
 * @retval -1 Error in PAD configuration.
 */
static int set_28fdsoi_pad(const sc_ipc_t ipc, imx_pad_t *const pads, const uint32_t size)
{
    uint32_t i;
    sc_err_t err;

    for (i = 0; i < size; i++) {
        err = sc_pad_set_mux(ipc, pads[i].pad, pads[i].mux, pads[i].cfg, pads[i].iso);
        if (err != SC_ERR_NONE) {
            imx_print_set_mux_fail(__func__, pads[i].pad, err);
            return -1;
        }
        err = sc_pad_set_gp_28fdsoi(ipc, pads[i].pad, pads[i].dse, pads[i].ps);
        if (err != SC_ERR_NONE) {
            imx_print_set_gp_fail(__func__, pads[i].pad, err);
            return -1;
        }
    }
    return 0;
}

/**
 * Routes and configures electrical properties of PADs for uSDHCx device(s).
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_usdhc0_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        {.pad = SC_P_EMMC0_CLK,      .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* CLK */
        {.pad = SC_P_EMMC0_CMD,      .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* CMD */
        {.pad = SC_P_EMMC0_DATA0,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA0 */
        {.pad = SC_P_EMMC0_DATA1,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA1 */
        {.pad = SC_P_EMMC0_DATA2,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA2 */
        {.pad = SC_P_EMMC0_DATA3,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA3 */
        {.pad = SC_P_EMMC0_DATA4,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA4 */
        {.pad = SC_P_EMMC0_DATA5,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA5 */
        {.pad = SC_P_EMMC0_DATA6,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA6 */
        {.pad = SC_P_EMMC0_DATA7,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},  /* DATA7 */
        {.pad = SC_P_EMMC0_STROBE,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PD},  /* STROBE */
        {.pad = SC_P_EMMC0_RESET_B,  .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE} /* RESET_B */
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Routes and configures electrical properties of PADs for uSDHCx device(s).
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_usdhc1_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        {.pad = SC_P_USDHC1_CLK,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* CLK */
        {.pad = SC_P_USDHC1_CMD,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* CMD */
        {.pad = SC_P_USDHC1_DATA0,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA0 */
        {.pad = SC_P_USDHC1_DATA1,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA1 */
        {.pad = SC_P_USDHC1_DATA2,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA2 */
        {.pad = SC_P_USDHC1_DATA3,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA3 */
        {.pad = SC_P_USDHC1_DATA6,   .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* WP */
        {.pad = SC_P_USDHC1_DATA7,   .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* CD_B - route as GPIO */
        {.pad = SC_P_USDHC1_RESET_B, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PU},   /* RESET_B */
        {.pad = SC_P_USDHC1_VSELECT, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PD},   /* VSELECT */
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Routes and configures electrical properties of PADs for uSDHCx device(s).
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_usdhc2_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        {.pad = SC_P_USDHC2_CLK,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* CLK */
        {.pad = SC_P_USDHC2_CMD,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* CMD */
        {.pad = SC_P_USDHC2_DATA0,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA0 */
        {.pad = SC_P_USDHC2_DATA1,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA1 */
        {.pad = SC_P_USDHC2_DATA2,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA2 */
        {.pad = SC_P_USDHC2_DATA3,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* DATA3 */
        {.pad = SC_P_USDHC2_CD_B,    .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PU},   /* CD_B - route as GPIO */
        {.pad = SC_P_USDHC2_VSELECT, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PD},   /* VSELECT */
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * LPSPI mux and electrical properties.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_lpspi_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        /* SPI0 - BB_SPI0 - AUDIO SLOT 1 */
        {.pad = SC_P_SPI0_SCK, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI0_SDI, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI0_SDO, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI0_CS0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        /* SPI1 - ENET_SPI */
        {.pad = SC_P_ADC_IN3, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SCK */
        {.pad = SC_P_ADC_IN4, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SD0*/
        {.pad = SC_P_ADC_IN5, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SDI */
        {.pad = SC_P_ADC_IN6, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* CS0 */
        {.pad = SC_P_ADC_IN7, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* CS1 */
         /* SPI2  - ARD_SPI */
        {.pad = SC_P_SPI2_SCK, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI2_SDI, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI2_SDO, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI2_CS0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        /* SPI3 - AUD_SPI AUDIO SLOT 1 */
        {.pad = SC_P_SPI3_SCK, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OUT_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI3_SDI, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI3_SDO, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI3_CS0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_SPI3_CS1, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * FLEXSPI mux and electrical properties.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_flexspi_pads(imx_startup_data_t *const startup_data)
{   
    if (startup_data->flexspi0_en == SC_TRUE) {
        imx_pad_t pads[] = {
            /* QSPI0A */
            {.pad = SC_P_QSPI0A_DATA0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DATA1, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DATA2, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DATA3, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_DQS,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_SS0_B, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0A_SCLK,  .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            /* QSPI0B */
            {.pad = SC_P_QSPI0B_DATA0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA1, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA2, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
            {.pad = SC_P_QSPI0B_DATA3, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        };
        return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
    }
    return 0;
}

/**
 * Route and configure electrical properties of pads for USB devices.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_usb_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        /* OUTPUT - BB_USB_OTG1_PWR_ON */
        {.pad = SC_P_USB_SS3_TC0,  .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_12MA, .ps = SC_PAD_28FDSOI_PS_PU},
        /* INPUT - PTN51_DBG_ACC */
        {.pad = SC_P_USB_SS3_TC1,  .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,   .ps = SC_PAD_28FDSOI_PS_PU},
        /* INPUT - BT_WAKE - (not for USB purposes) */
        {.pad = SC_P_USB_SS3_TC2,  .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,   .ps = SC_PAD_28FDSOI_PS_PU},
        /* OUTPUT - USB_TYPEC_CROSS OUTPUT */
        {.pad = SC_P_USB_SS3_TC3,  .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_12MA, .ps = SC_PAD_28FDSOI_PS_PD},

        /* INPUT - NX20P_ACK */
        {.pad = SC_P_QSPI1A_SCLK,  .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_OD_IN,  .iso =SC_PAD_ISO_OFF,  .dse = SC_PAD_28FDSOI_DSE_DV_LOW,   .ps = SC_PAD_28FDSOI_PS_PU},
        /* INPUT - NX20P_ACK */
        {.pad = SC_P_QSPI1A_DATA0, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_OD_IN,  .iso =SC_PAD_ISO_OFF,  .dse = SC_PAD_28FDSOI_DSE_DV_LOW,   .ps = SC_PAD_28FDSOI_PS_PU},
        /* OUTPUT - CBTL_EN (crossbar enable) */
        {.pad = SC_P_QSPI1A_SS0_B, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_12MA, .ps = SC_PAD_28FDSOI_PS_PD},

    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Route and configure electrical properties of pads for I2C devices.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_i2c_pads(imx_startup_data_t *const startup_data)
{

    imx_pad_t pads[] = {
        {.pad = SC_P_HDMI_TX0_TS_SCL,    .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PU}, /* DMA.I2C0.SCL (I2C0_3V3_SCL from schematic) */
        {.pad = SC_P_HDMI_TX0_TS_SDA,    .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_33V_4MA, .ps = SC_PAD_28FDSOI_PS_PU}, /* DMA.I2C0.SDA (I2C0_3V3_SDA from schematic) */
        {.pad = SC_P_GPT0_CLK,           .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* DMA.I2C1.SCL (I2C1_1V8_SCL from schematic) */
        {.pad = SC_P_GPT0_CAPTURE,       .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* DMA.I2C1.SDA (I2C1_1V8_SDA from schematic) */
        {.pad = SC_P_ENET1_MDC,          .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* DMA.I2C4.SCL (I2C4_3V3_SCL from schematic) */
        {.pad = SC_P_ENET1_MDIO,         .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* DMA.I2C4.SDA (I2C4_3V3_SDA from schematic) */

        {.pad = SC_P_MIPI_CSI1_I2C0_SCL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_CSI1.I2C0.SCL */
        {.pad = SC_P_MIPI_CSI1_I2C0_SDA, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_CSI1.I2C0.SDA */
        {.pad = SC_P_MIPI_CSI0_I2C0_SCL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_CSI0.I2C0.SCL */
        {.pad = SC_P_MIPI_CSI0_I2C0_SDA, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_CSI0.I2C0.SDA */
        {.pad = SC_P_MIPI_DSI0_I2C0_SCL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_DSI0.I2C0.SCL */
        {.pad = SC_P_MIPI_DSI0_I2C0_SDA, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_DSI0.I2C0.SDA */
        {.pad = SC_P_MIPI_DSI1_I2C0_SCL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_DSI1.I2C0.SCL */
        {.pad = SC_P_MIPI_DSI1_I2C0_SDA, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* MIPI_DSI1.I2C0.SDA */
        {.pad = SC_P_LVDS0_I2C1_SCL,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* LVDS0.I2C1.SCL */
        {.pad = SC_P_LVDS0_I2C1_SDA,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* LVDS0.I2C1.SDA */
        {.pad = SC_P_LVDS1_I2C1_SCL,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU}, /* LVDS1.I2C1.SCL */
        {.pad = SC_P_LVDS1_I2C1_SDA,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU} /* LVDS1.I2C1.SDA */
    };
    imx_pad_t m40_pads[] = { 
        {.pad = SC_P_M41_I2C0_SCL,       .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU} /* M41.I2C0.SCL */
    };
    imx_pad_t m41_pads[] = { 
        {.pad = SC_P_M41_I2C0_SDA,       .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU} /* M41.I2C0.SDA */
    };

    if (set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t))) != 0) {
        return -1;
    }
    if (startup_data->m40_i2c_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &m40_pads[0], (uint32_t)(sizeof(m40_pads) / sizeof(imx_pad_t))) != 0) {
            return -1;
        }
    }
    if (startup_data->m41_i2c_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &m41_pads[0], (uint32_t)(sizeof(m41_pads) / sizeof(imx_pad_t))) != 0) {
            return -1;
        }
    }
    return 0;
}

/**
 * Route and configure electrical properties of PADs for audio devices.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_audio_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        {.pad = SC_P_SAI1_RXC,      .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI0_TXD for WiFi/BT */
        {.pad = SC_P_SAI1_RXFS,     .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI0_RXD for WiFi/BT */
        {.pad = SC_P_SPI0_CS1,      .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI0_TXC for WiFi/BT */
        {.pad = SC_P_SPI2_CS1,      .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI0_TXFS for WiFi/BT */

        {.pad = SC_P_SAI1_TXD,      .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI1_TXD for WM8960 */
        {.pad = SC_P_SAI1_RXD,      .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI1_RXD for WM8960 */
        {.pad = SC_P_SAI1_TXC,      .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI1_TXC for WM8960 */
        {.pad = SC_P_SAI1_TXFS,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}, /* SAI1_TXFS for WM8960 */

        {.pad = SC_P_ESAI0_FSR,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_FST,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_SCKR,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_SCKT,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_TX0,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_TX1,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_TX2_RX3, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_TX3_RX2, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_TX4_RX1, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI0_TX5_RX0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},

        {.pad = SC_P_ESAI1_FSR,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_FST,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_SCKR,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_SCKT,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_TX0,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_TX1,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_TX2_RX3, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_TX3_RX2, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_TX4_RX1, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ESAI1_TX5_RX0, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},

        {.pad = SC_P_MCLK_OUT0,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},    /* MCLK for WM8960 and ESAI0 */
        {.pad = SC_P_SPDIF0_TX,     .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},    /* MCLK for ESAI1 */
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Function performs configuration of the ENET0 pads.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_enet0_pads(imx_startup_data_t *const startup_data)
{
    sc_err_t status;
    uint8_t compen, rasrcp, rasrcn;
    sc_bool_t nasrc_sel, fastfrz, compok, nasrc, psw_ovr;

    imx_pad_t pads[] = {
        {.pad = SC_P_ENET0_RGMII_RX_CTL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_RGMII_RXD0,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_RGMII_RXD1,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_RGMII_RXD2,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_RGMII_RXD3,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_RGMII_RXC,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_RGMII_TX_CTL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET0_RGMII_TXD0,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET0_RGMII_TXD1,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET0_RGMII_TXD2,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET0_RGMII_TXD3,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET0_RGMII_TXC,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET0_MDC,          .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET0_MDIO,         .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
    };
    if (startup_data->chip_rev != IMX_CHIP_REV_A) {
        status = sc_pad_get_gp_28fdsoi_comp(startup_data->ipc, SC_P_COMP_CTL_GPIO_1V8_3V3_ENET_ENETB, &compen, &fastfrz, &rasrcp, &rasrcn,
                &nasrc_sel, &compok, &nasrc, &psw_ovr);
        if (status != SC_ERR_NONE) {
            kprintf("sc_pad_get_gp_28fdsoi_comp returned error %i\n", status);
        }

        psw_ovr = 0;
        status = sc_pad_set_gp_28fdsoi_comp(startup_data->ipc, SC_P_COMP_CTL_GPIO_1V8_3V3_ENET_ENETB, compen, fastfrz, rasrcp, rasrcn,
                nasrc_sel, psw_ovr);
        if (status != SC_ERR_NONE) {
            kprintf("sc_pad_set_gp_28fdsoi_comp returned error %i\n", status);
        }
    }
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Function performs configuration of the ENET1 pads.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
int imx_init_enet1_pads(imx_startup_data_t *const startup_data)
{
    sc_err_t status;
    uint8_t compen, rasrcp, rasrcn;
    sc_bool_t fastfrz, nasrc_sel, compok, nasrc, psw_ovr;

    imx_pad_t pads[] = {
        {.pad = SC_P_ENET1_RGMII_RX_CTL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET1_RGMII_RXD0,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET1_RGMII_RXD1,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET1_RGMII_RXD2,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET1_RGMII_RXD3,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET1_RGMII_RXC,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_OD_IN,  .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_ENET1_RGMII_TX_CTL, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET1_RGMII_TXD0,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET1_RGMII_TXD1,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET1_RGMII_TXD2,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET1_RGMII_TXD3,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
        {.pad = SC_P_ENET1_RGMII_TXC,    .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE},
    };
    if (startup_data->chip_rev != IMX_CHIP_REV_A) {
        status = sc_pad_get_gp_28fdsoi_comp(startup_data->ipc, SC_P_COMP_CTL_GPIO_1V8_3V3_ENET_ENETA, &compen, &fastfrz, &rasrcp, &rasrcn,
                &nasrc_sel, &compok, &nasrc, &psw_ovr);
        if (status != SC_ERR_NONE) {
            kprintf("sc_pad_get_gp_28fdsoi_comp returned error %i\n", status);
        }

        psw_ovr = 0;
        status = sc_pad_set_gp_28fdsoi_comp(startup_data->ipc, SC_P_COMP_CTL_GPIO_1V8_3V3_ENET_ENETA, compen, fastfrz, rasrcp, rasrcn,
                nasrc_sel, psw_ovr);
        if (status != SC_ERR_NONE) {
            kprintf("sc_pad_set_gp_28fdsoi_comp returned error %i\n", status);
        }
    }
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Routes and configures electrical properties of PADs for FlexCAN devices.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_flexcan_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t flexcan0_pads[] = {
        {.pad = SC_P_FLEXCAN0_RX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_FLEXCAN0_TX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU}
    };
    imx_pad_t flexcan1_pads[] = {
        {.pad = SC_P_FLEXCAN1_RX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_FLEXCAN1_TX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
    };
    imx_pad_t flexcan2_pads[] = {
        {.pad = SC_P_FLEXCAN2_RX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
        {.pad = SC_P_FLEXCAN2_TX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},
    };

    if (startup_data->flexcan0_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &flexcan0_pads[0], (uint32_t)(sizeof(flexcan0_pads) / sizeof(imx_pad_t))) != 0) {
            return -1;
        }
    }
    if (startup_data->flexcan1_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &flexcan1_pads[0], (uint32_t)(sizeof(flexcan1_pads) / sizeof(imx_pad_t))) != 0) {
            return -1;
        }
    }
    if (startup_data->flexcan2_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &flexcan2_pads[0], (uint32_t)(sizeof(flexcan2_pads) / sizeof(imx_pad_t))) != 0) {
            return -1;
        }
    }
    return 0;
}

/**
 * Routes and configures electrical properties of PADs for LPUART devices.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_lpuart_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        /* UART0 */
        {.pad = SC_P_UART0_RX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART0_RX */
        {.pad = SC_P_UART0_TX, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE}, /* UART0_TX */
        /* Remove following #if 0 to enable UART0 RTS/CTS pads routing */
#if 0
        {SC_P_UART0_RTS_B, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART0_RTS_B */
        {SC_P_UART0_CTS_B, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART0_CTS_B */
#endif
        /* UART1 */
        {.pad = SC_P_UART1_RX,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* UART1_RX */
        {.pad = SC_P_UART1_TX,     .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE}, /* UART1_TX */
        {.pad = SC_P_UART1_RTS_B,  .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* UART1_RTS_B */
        {.pad = SC_P_UART1_CTS_B,  .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* UART1_CTS_B */
#if 0
        /* UART3 not owned by Cortex-A partition */
        {.pad = SC_P_M41_GPIO0_00, .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART3_RX shared with M41_GPIO0_00 */
        {.pad = SC_P_M41_GPIO0_01, .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE}, /* UART3_TX shared with M41_GPIO0_01 */
#endif
        /* Remove following #if 0 to enable UART3 RTS/CTS pads routing */
#if 0
        {.pad = SC_P_ENET1_RGMII_TXD3, .mux =IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART3_RTS_B shared with ENET1_RGMII_TXD3 */
        {.pad = SC_P_ENET1_RGMII_RXC,  .mux =IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART3_CTS_B shared with ENET1_RGMII_RXC */
#endif
    };
    imx_pad_t uart2_pads[] = {
        {.pad = SC_P_UART0_RTS_B,  .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_PU},   /* UART2_RX shared with UART0_RTS_B */
        {.pad = SC_P_UART0_CTS_B,  .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_HIGH, .ps = SC_PAD_28FDSOI_PS_NONE}, /* UART2_TX shared with UART0_CTS_B */
    };
    imx_pad_t uart4_pads[] = {
        {.pad = SC_P_M40_GPIO0_00, .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART4_RX shared with M40_GPIO0_00 */
        {.pad = SC_P_M40_GPIO0_01, .mux = IMX_PAD_ALT_2, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE}, /* UART4_TX shared with M40_GPIO0_01 */
        /* Remove following #if 0 to enable UART4 RTS/CTS pads routing */
#if 0
        {.pad = SC_P_USDHC2_DATA3, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART4_RTS_B shared with SC_P_USDHC2_DATA3 */
        {.pad = SC_P_USDHC2_DATA2, .mux = IMX_PAD_ALT_1, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_PU},   /* UART4_CTS_B shared with C_P_USDHC2_DATA2 */
#endif
    };

    if (set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t))) != 0) {
        return -1;
    }
    if (startup_data->uart2_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &uart2_pads[0], (uint32_t)(sizeof(uart2_pads) / sizeof(imx_pad_t))) != 0) {
            return -1;
        }
    }
    if (startup_data->uart4_en == SC_TRUE) {
        if (set_28fdsoi_pad(startup_data->ipc, &uart4_pads[0], (uint32_t)(sizeof(uart4_pads) / sizeof(imx_pad_t))) != 0) {
            /* Continue. May fail with Linux M4 demo. */
        }
    }
    return 0;
}

/**
 * Routes and configures electrical properties of PADs for GPIO.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_gpio_pads(const imx_startup_data_t *const startup_data)
{
    int err;
    uint32_t i;
    struct gpio_init {
        uint32_t gpio_base;
        uint32_t pin;
        uint32_t level;
    };

    imx_pad_t pads[] = {
        {.pad = SC_P_QSPI1A_DATA1,   .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO4.IO25 BB_AUD_IN_RST_B */
        {.pad = SC_P_QSPI1A_DATA2,   .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO4.IO24 BB_GPIO_3V3(QSPI1A_DATA2) */
        {.pad = SC_P_QSPI1A_DATA3,   .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO4.IO23 BB_GPIO_3V3(QSPI1A_DATA3) */
        {.pad = SC_P_QSPI1A_SS1_B,   .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO4.IO20 BB_GPIO_3V3(QSPI1A_SS1_B) */
        {.pad = SC_P_LVDS0_I2C0_SCL, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* LSIO.GPIO1.IO06 LVDS_EN */
        {.pad = SC_P_LVDS0_I2C0_SDA, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* LSIO.GPIO1.IO07 MIPI_DSI0_1_EN */
        /* GPIO pins used to control CSI1 camera (J5 port) */
        {.pad = SC_P_MIPI_CSI1_GPIO0_00, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO1.IO30 */
        {.pad = SC_P_MIPI_CSI1_GPIO0_01, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO1.IO31 */
        /* GPIO pins used to control CSI0 camera (J10 port) */
        {.pad = SC_P_MIPI_CSI0_GPIO0_00, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO1.IO27 */
        {.pad = SC_P_MIPI_CSI0_GPIO0_01, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /*  LSIO.GPIO1.IO28 */
        /* LVDS backlight pins */
        {.pad = SC_P_LVDS0_GPIO00, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE}, /* LSIO.GPIO1.IO04 LVDS0.PWM0.OUT */
        {.pad = SC_P_LVDS1_GPIO00, .mux = IMX_PAD_ALT_3, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW,  .ps = SC_PAD_28FDSOI_PS_NONE}, /* LSIO.GPIO1.IO10 LVDS1.PWM0.OUT */
    };
    struct gpio_init gpio[] = {
        {.gpio_base = IMX_GPIO4_BASE, .pin = 25, .level = 1},
        {.gpio_base = IMX_GPIO4_BASE, .pin = 24, .level = 1},
        {.gpio_base = IMX_GPIO4_BASE, .pin = 23, .level = 1},
        {.gpio_base = IMX_GPIO4_BASE, .pin = 20, .level = 0},  /* AUD_SW2_SEL = 0 : ESAI1 is routed to Audio slot 2 */
        {.gpio_base = IMX_GPIO1_BASE, .pin = 6,  .level = 1},
        {.gpio_base = IMX_GPIO1_BASE, .pin = 7,  .level = 1},
        {.gpio_base = IMX_GPIO1_BASE, .pin = 27, .level = 1},  /* MIPI CSI0 RST */
        {.gpio_base = IMX_GPIO1_BASE, .pin = 28, .level = 0},  /* MIPI CSI0 power down */
        {.gpio_base = IMX_GPIO1_BASE, .pin = 30, .level = 1},  /* MIPI CSI1 RST */
        {.gpio_base = IMX_GPIO1_BASE, .pin = 31, .level = 0},  /* MIPI CSI1 power down */
        {.gpio_base = IMX_GPIO1_BASE, .pin = 4,  .level = 1},
        {.gpio_base = IMX_GPIO1_BASE, .pin = 10, .level = 1},
    };

    err = set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
    /* Configure GPIO pins */
    for (i = 0; i < (sizeof(gpio) / sizeof(struct gpio_init)); i++) {
        /* Set pin level */
        if (gpio[i].level) {
            out32(gpio[i].gpio_base + IMX_GPIO_DR, (in32(gpio[i].gpio_base + IMX_GPIO_DR) | (0x01 << gpio[i].pin)));
        } else {
            out32(gpio[i].gpio_base + IMX_GPIO_DR, (in32(gpio[i].gpio_base + IMX_GPIO_DR) & ~(0x01 << gpio[i].pin)));
        }
        /* Set direction to output */
        out32(gpio[i].gpio_base + IMX_GPIO_GDIR, (in32(gpio[i].gpio_base + IMX_GPIO_GDIR) |
                                                 (0x01 << gpio[i].pin)));
    }
    /* Sleep 5ms, hold PCIe0 WIFI_DISABLE_B (PDn) signal in low level */
    imx_usleep(5000);
    /**
     * Set PCIe0 WIFI_DISABLE_B (PDn) signal to high level, 88Q9098 boot ROM will sample WIFI_WAKE_B signal in 10ms.
     * WIFI_WAKE_B WIFI signal must be hold in high for valid reference clock frequency configuration.
     */
    out32(IMX_GPIO1_BASE + IMX_GPIO_DR, (in32(IMX_GPIO1_BASE + IMX_GPIO_DR) | (0x01U << 13)));
    return err;
}

/**
 * Routes and configures electrical properties of PADs for PCIe.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_pcie_pads(imx_startup_data_t *const startup_data)
{
    imx_pad_t pads[] = {
        {.pad = SC_P_PCIE_CTRL0_CLKREQ_B, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* HSIO.PCIE0.CLKREQ_B for PCIE_CLKREQ_N */
        {.pad = SC_P_PCIE_CTRL0_WAKE_B,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* HSIO.PCIE0.WAKE_B for PCIE_WAKE_N */
        {.pad = SC_P_PCIE_CTRL0_PERST_B,  .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* HSIO.PCIE0.PERST_B for PCIE_RST_N */
        {.pad = SC_P_PCIE_CTRL1_CLKREQ_B, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* HSIO.PCIE1.CLKREQ_B for PCIE_CLKREQ_N */
        {.pad = SC_P_PCIE_CTRL1_WAKE_B,   .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* HSIO.PCIE1.WAKE_B for PCIE_WAKE_N */
        {.pad = SC_P_PCIE_CTRL1_PERST_B,  .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_DV_LOW, .ps = SC_PAD_28FDSOI_PS_NONE}, /* HSIO.PCIE1.PERST_B for PCIE_RST_N */
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Routes and configures electrical properties of PADs for MIPI CSI.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int imx_init_mipi_csi_pads(imx_startup_data_t *const startup_data)
{

    imx_pad_t pads[] = {
        /* Route SC_P_MIPI_CSI0_MCLK_OUT, SC_P_MIPI_CSI1_MCLK_OUT to provide 24MHz reference clock for OV5640 camera */
        {.pad = SC_P_MIPI_CSI0_MCLK_OUT, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_18V_2MA, .ps = SC_PAD_28FDSOI_PS_NONE}, /* MIPI_CSI0.ACM.MCLK_OUT */
        {.pad = SC_P_MIPI_CSI1_MCLK_OUT, .mux = IMX_PAD_ALT_0, .cfg = SC_PAD_CONFIG_NORMAL, .iso = SC_PAD_ISO_OFF, .dse = SC_PAD_28FDSOI_DSE_18V_2MA, .ps = SC_PAD_28FDSOI_PS_NONE}, /* MIPI_CSI1.ACM.MCLK_OUT */
    };
    return set_28fdsoi_pad(startup_data->ipc, &pads[0], (uint32_t)(sizeof(pads) / sizeof(imx_pad_t)));
}

/**
 * Initialize peripheral pads.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
int imx_init_pads(imx_startup_data_t *const startup_data)
{
    do {
#if defined (IMX_ENET_INIT_ENABLED) && (IMX_ENET_INIT_ENABLED ==1)
        /* Configure ENET0 pads */
        if (imx_init_enet0_pads(startup_data) != 0) {
            break;
        }
        /* Configure ENET1 pads */
        if (imx_init_enet1_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_I2C_INIT_ENABLED) && (IMX_I2C_INIT_ENABLED == 1)
        /* Configure I2C pads */
        if (imx_init_i2c_pads(startup_data) != 0) {
            break;
        }
#endif
/* MUST be enabled for fix of I2C1 conflict */
#if defined (IMX_USB_INIT_ENABLED) && (IMX_USB_INIT_ENABLED == 1)
        /* Configure USB pads */
        if (imx_init_usb_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_USDHC_INIT_ENABLED) && (IMX_USDHC_INIT_ENABLED == 1)
        /* Configure EMMC pads */
        if (imx_init_usdhc0_pads(startup_data) != 0) {
            break;
        }
        /* Configure SD1 pads */
        if (imx_init_usdhc1_pads(startup_data) != 0) {
            break;
        }
        /* Configure SD2 - NXP BB pads */
        if (imx_init_usdhc2_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_LPSPI_INIT_ENABLED) && (IMX_LPSPI_INIT_ENABLED == 1)
        /* Configure LPSPI pads */
        if (imx_init_lpspi_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_FLEXSPI_INIT_ENABLED) && (IMX_FLEXSPI_INIT_ENABLED == 1)
        /* Configure FLEXSPI pads */
        if (imx_init_flexspi_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_FLEXCAN_INIT_ENABLED) && (IMX_FLEXCAN_INIT_ENABLED == 1)
        /* Configure FlexCAN pads */
        if (imx_init_flexcan_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_LPUART_INIT_ENABLED) && (IMX_LPUART_INIT_ENABLED == 1)
        /* Configure LPUART pads */
        if (imx_init_lpuart_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_AUDIO_INIT_ENABLED) && (IMX_AUDIO_INIT_ENABLED == 1)
        /* Configure Audio pads */
        if (imx_init_audio_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_GPIO_INIT_ENABLED) && (IMX_GPIO_INIT_ENABLED == 1)
        /* Configure GPIO pads */
        if (imx_init_gpio_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_PCIE_INIT_ENABLED) && (IMX_PCIE_INIT_ENABLED == 1)
        /* Configure PCIe pads */
        if (imx_init_pcie_pads(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_MIPI_CSI_INIT_ENABLED) && (IMX_MIPI_CSI_INIT_ENABLED == 1)
        /* Configure MIPI_CSI pads */
        if (imx_init_mipi_csi_pads(startup_data) != 0) {
            break;
        }
#endif
        return 0;
    } while (0);
    return -1;
}

