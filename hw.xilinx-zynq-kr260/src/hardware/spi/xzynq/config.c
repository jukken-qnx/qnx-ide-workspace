/*
 * Copyright 2018, 2024 BlackBerry Limited.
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

#include "xzynq_spi.h"

int devno_to_ssid(int devno)
{
    if (devno == 2) {
        /* The CS bits in the Config register have slave 2 mapped to 0b11. */
        devno = 3;
    }
    return devno;
}

int xzynq_cfg(const void *const hdl, spi_dev_t *spi_dev)
{
    const xzynq_spi_t *const spi = hdl;
    spi_cfg_t *const cfg = &spi_dev->devinfo.cfg;
    const uint32_t busid = spi->bus_node->busno;
    const uint32_t ssid = devno_to_ssid(spi_dev->devinfo.devno);

    uint32_t config;
    uint64_t calculated_speed;
    int diff_cur, diff_min = INT_MAX, clk_div = 0, i = 0;

    if (cfg == NULL) {
        return EINVAL;
    }
    if ((ssid == XZYNQ_SPI_CS_DISABLE) || (busid > XZYNQ_SPI_MAX_BUSID)) {
        spi_slogf(_SLOG_ERROR, "%s: busid(%u) or ssid(%u) is not supported", __func__, busid, ssid);
        return EINVAL;
    }

    const uint32_t word_width = cfg->mode & SPI_MODE_WORD_WIDTH_MASK;
    if ((word_width != SPI_MODE_WORD_WIDTH_32) &&
        (word_width != SPI_MODE_WORD_WIDTH_16) &&
        (word_width != SPI_MODE_WORD_WIDTH_8)) {
        spi_slogf(_SLOG_ERROR, "%s: %d-bit word width is not supported by this controller",
                                __func__, word_width);
        return EINVAL;
    }

    config = 0;

    /* Select CS control */
    config |= (ssid << XZYNQ_SPI_CR_CS_OFFSET);

    /* Calculate the SPI target operational speed */
    for (i = 1; i <= 7; i++) {
        calculated_speed = (spi->input_clk) >> (1 + i);
        diff_cur = abs((int)(calculated_speed - cfg->clock_rate));
        if (diff_cur > diff_min) {
            break;
        }
        diff_min = diff_cur;
        clk_div = i;
    }

    config |= (clk_div << XZYNQ_SPI_CR_BAUD_DIV_OFFSET) & XZYNQ_SPI_CR_BAUD_DIV;

    /* SPI clock is quiescent high */
    if (cfg->mode & SPI_MODE_CPOL_1) {
        config |= XZYNQ_SPI_CR_CLK_POL;
    }

    /* SPI clock active outside the word */
    if (cfg->mode & SPI_MODE_CPHA_1) {
        config |= XZYNQ_SPI_CR_CLK_PH;
    }

    /* Set mode as Master */
    config |= XZYNQ_SPI_CR_MODE_SEL;

    /* Set manual start */
    config |= XZYNQ_SPI_CR_MANSTRT_EN;

    /* Enable ModeFail generation */
    config |= XZYNQ_SPI_CR_MFAIL_EN;

    spi_dev->devctrl = config;

    /* Write to config register */
    out32(spi->vbase + XZYNQ_SPI_CR_OFFSET, config);

    return EOK;
}
