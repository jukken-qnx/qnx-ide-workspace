/*
 * Copyright (c) 2021, 2023, BlackBerry Limited.
 * Copyright 2025 NXP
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
#include "board.h"
#include "imx_ipl.h"
#include <sdmmc/sdmmc.h>
#include <aarch64/imx8_sdhc.h>
#include <soc/nxp/imx8/common/imx_flexspi.h>
#include <soc/nxp/imx_soc_type.h>

/**
 * @brief Enable clock gate and configure clock path for devices used by IPL.
 *
 * @param ipc IPC handle.
 */
void imx_init_variant_clocks(const sc_ipc_t ipc)
{
    return;
}

/**
 * @brief Initialize PINs routing and electric PIN properties.
 *
 * @param ipc IPC handle.
 */
void imx_init_variant_pinmux(const sc_ipc_t ipc)
{
    return;
}

/**
 * @brief Adjust the SD/eMMC interface properties
 *
 * @param sdmmc_ptr    Pointer to the SDMMC interface.
 * @param card_type    Interface type.
 *
 * @return          0 --success and -1 --failure.
 */
int imx_init_variant_sdmmc(void *const sdmmc_ptr, const uint32_t card_type)
{
    sdmmc_t *const sdmmc = sdmmc_ptr;
    sdmmc_ext_t ext = {0};
    const imx8_chip_info_t *const imx_chip_info = imx_get_chip_info();

    uint32_t chip_type = (uint32_t)imx_chip_info->type;
    uint32_t chip_rev =  (uint32_t)imx_chip_info->rev;
    ext.tuning_flags = IMX_USDHC_TUNING_STANDARD;

    if (card_type == (uint32_t)eSDC) {
        ext.dev_flags = HC_FLAG_DEV_SD;
        imx8_init_hc(sdmmc, IMX_DEFAULT_SD_BASE, IMX_DEFAULT_SD_CLK_RATE, SDMMC_VERBOSE_LVL_0, &ext);
        if (sdmmc_init_sd(sdmmc) != SDMMC_OK) {
            kprintf("Error init SD card\n");
            return (-1);
        }
    } else if (card_type == (uint32_t)eMMC) {
        ext.dev_flags = HC_FLAG_DEV_MMC;
        ext.drv_type = IMX_DEFAULT_EMMC_DRV_TYPE;
        if (chip_type == IMX_IMX8QM_MCU_TYPE) {
            if (chip_rev == IMX_CHIP_REV_A) {
                /* TKT357500  - In enhance HS400 mode, usdhc can not
                 * report cmd timeout when emmc does not send response. */
                ext.limitations = IMX_USDHC_ERR_HS400ES;
            }
        }
        imx8_init_hc(sdmmc, IMX_DEFAULT_EMMC_BASE, IMX_DEFAULT_EMMC_CLK_RATE, SDMMC_VERBOSE_LVL_0, &ext);
        if (sdmmc_init_mmc(sdmmc) != SDMMC_OK) {
            kprintf("Error init eMMC chip\n");
            return (-1);
        }
    } else {
        kprintf("Unknown card type\n");
        return (-1);
    }
    return 0;
}

#if (IMX_QSPI_BOOT == 1)
/**
 * @brief Adjust flexspi controller properties
 */
void imx_init_variant_flexspi(void)
{
    imx_flexspi_init(IMX_FLEXSPI0_BASE, 1, IMX_FLEXSPI_MCR0_RXCLKSRC_BV_FLSH_DQS, NULL);
    return;
}
#endif /* IMX_QSPI_BOOT */

