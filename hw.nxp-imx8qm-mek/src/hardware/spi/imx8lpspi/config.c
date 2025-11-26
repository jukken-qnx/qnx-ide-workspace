/*
 * Copyright (c) 2010, 2022-2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2017, 2024 NXP.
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
 * $
 */

#include "mx8lpspi.h"

static mx8_dev_params_t  devs_params[IMX_SPI_NUM_OF_BUSES][IMX_SPI_NUM_OF_DEVS];   /* Device specific parameters */

const mx8_dev_params_t *const get_dev_params(const uint32_t busid, const uint32_t ssid)
{
    return &devs_params[busid][ssid];
}

/**
 *  @brief             SPI configuration function.
 *  @param  hdl        SPI driver handler.
 *  @param  spi_dev    SPI device structure.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_cfg(const mx8_spi_t *const spi, spi_dev_t *spi_dev)
{
#define MAX_DIVIDER 256  /* Possible max divider is 257 but odd values does not produce 1:1 ratio clock */
#define MIN_DIVIDER 2

    if ((spi_dev == NULL) || (spi == NULL)) {
        return EINVAL;
    }

    spi_cfg_t *const cfg = &spi_dev->devinfo.cfg;
    const uint32_t   ssid = spi_dev->devinfo.devno;
    const uint32_t   busid = spi->bus_node->busno;

    if (cfg == NULL) {
        return EINVAL;
    }

    if ((ssid > IMX_MAX_SSID) || (busid > IMX_MAX_BUSID)) {
        spi_slogf(_SLOG_ERROR, "%s: busid(%u) or ssid(%u) is not supported",
                                __func__, busid, ssid);
        return EINVAL;
    }

    mx8_dev_params_t *const ctrl_params = &devs_params[busid][ssid];
    const uint32_t word_width = cfg->mode & SPI_MODE_WORD_WIDTH_MASK;
    if ((word_width != SPI_MODE_WORD_WIDTH_32) &&
        (word_width != SPI_MODE_WORD_WIDTH_16) &&
        (word_width != SPI_MODE_WORD_WIDTH_8)) {
        spi_slogf(_SLOG_ERROR, "%s: %d-bit word width is not supported by this controller",
                                __func__, cfg->mode & SPI_MODE_WORD_WIDTH_MASK);
        return EINVAL;
    }

    if (cfg->clock_rate > (spi->input_clk / 2)) {
        spi_slogf(_SLOG_ERROR, "%s: input clock(%u), should be at least two times of transfer rate(%u)",
                            __func__, spi->input_clk, cfg->clock_rate);
        return EINVAL;
    }

    /* Set SPI_CLK only when it is different than current clock rate */
    if (spi_dev->devinfo.current_clkrate != cfg->clock_rate) {
        /* Baud rate = Input clock / (PRESCALE * (SCKDIV + 2)) */
        uint32_t divisor = (uint32_t)(spi->input_clk / cfg->clock_rate);
        if ((divisor <= MIN_DIVIDER)) {
            divisor = MIN_DIVIDER;
            spi_slogf(_SLOG_WARNING, "Not possible to set requested clock rate (MIN): Current value: %uHz",
                                                                            spi->input_clk / divisor);
        } else if (divisor >= MAX_DIVIDER) {
            divisor = MAX_DIVIDER;
            spi_slogf(_SLOG_WARNING, "Not possible to set requested clock rate (MAX). Current value: %d Hz",
                                                                            spi->input_clk / divisor);
        } else {
            if (divisor % 2) {
                divisor++;
            }
        }

        cfg->clock_rate = (uint32_t)(spi->input_clk / divisor);
        spi_slogf(_SLOG_INFO, "Clock rate: %dHz, input_clk=%u, divisor=%u", cfg->clock_rate, spi->input_clk, divisor);

        /* Update current clock rate */
        spi_dev->devinfo.current_clkrate = cfg->clock_rate;

        uint32_t ccr = (divisor - 2) << IMX_LPSPI_CCR_SCKDIV_SHIFT;

        /* Save delay between transfers value */
        if (spi->dbt) {
            ccr |= (((spi->dbt * divisor / 2) -1) << IMX_LPSPI_CCR_DBT_SHIFT) &
                    IMX_LPSPI_CCR_DBT_MASK;
        }
        /* Save delay from the PCS assertion to the first SCK edge value */
        if (spi->pcssck) {
            ccr |= (((spi->pcssck * divisor / 2) - 1) << IMX_LPSPI_CCR_PCSSCK_SHIFT) &
                    IMX_LPSPI_CCR_PCSSCK_MASK;
        }
        /* Save delay from the last SCK edge to the PCS negation */
        if (spi->sckpcs) {
            ccr |= (((spi->sckpcs * divisor / 2) - 1) << IMX_LPSPI_CCR_SCKPCS_SHIFT) &
                    IMX_LPSPI_CCR_SCKPCS_MASK;
        }
        ctrl_params->ccr = ccr;
    }

    /* TCR */
    /* CPOL */
    if (cfg->mode & SPI_MODE_CPOL_1) {
        /* The inactive state value of SCK is high */
        ctrl_params->tcr |= (0x1 << IMX_LPSPI_TCR_CPOL_SHIFT);
    } else {
        /* The inactive state value of SCK is low */
        ctrl_params->tcr &= ~(0x1 << IMX_LPSPI_TCR_CPOL_SHIFT);
    }

    /* CPHA */
    if (cfg->mode & SPI_MODE_CPHA_1) {
        /* Data is changed on the leading edge of SCK and captured on the following edge of SCK */
        ctrl_params->tcr |= (0x1 << (IMX_LPSPI_TCR_CPHA_SHIFT));
    } else {
        /* Data is captured on the leading edge of SCK and changed on the following edge of SCK */
        ctrl_params->tcr &= ~(0x1 << (IMX_LPSPI_TCR_CPHA_SHIFT));
    }

    /* MSB/LSB */
    if (cfg->mode & SPI_MODE_BODER_MSB) {
        /* Data is transferred MSB first */
        ctrl_params->tcr &= ~(0x1 << IMX_LPSPI_TCR_LSBF_SHIFT);
    } else {
        /* Data is transferred LSB first */
        ctrl_params->tcr |= (0x1 << IMX_LPSPI_TCR_LSBF_SHIFT);
    }

    /* FRAMESZ */
    ctrl_params->tcr &= ~IMX_LPSPI_TCR_FRAMESZ_MASK;
    ctrl_params->tcr |= (word_width - 1) & IMX_LPSPI_TCR_FRAMESZ_MASK;

    /* PCS */
    ctrl_params->tcr &= ~IMX_LPSPI_TCR_PCS_MASK;
    ctrl_params->tcr |= (ssid << IMX_LPSPI_TCR_PCS_SHIFT) & IMX_LPSPI_TCR_PCS_MASK;

    /* PRESCALE */
    ctrl_params->tcr &= ~IMX_LPSPI_TCR_PRESCALE_MASK;

    /* CFGR1 */
    /* CS POL */
    if (cfg->mode & SPI_MODE_CSPOL_HIGH) {
        /* The Peripheral Chip Select pin PCSx is active high */
        ctrl_params->cfgr1 |= (0x1 << (ssid + IMX_LPSPI_CFGR1_PCSPOL_SHIFT));
    } else {
        /* The Peripheral Chip Select pin PCSx is active low */
        ctrl_params->cfgr1 &= ~(0x1 << (ssid + IMX_LPSPI_CFGR1_PCSPOL_SHIFT));
    }

    /* CFGR0 */
    /* HREQ */
    if (cfg->mode & SPI_MODE_RDY_MASK) {
        ctrl_params->cfgr0 |= (0x1 << (IMX_LPSPI_CFGR0_HREN_SHIFT));
        /* SPI_MODE_RDY_LEVEL is used for active high, SPI_MODE_RDY_EDGE is used for active low */
        if ((cfg->mode & SPI_MODE_RDY_MASK) == SPI_MODE_RDY_LEVEL) {
            /* Active high */
            ctrl_params->cfgr0 |= (0x1 << (IMX_LPSPI_CFGR0_HRPOL_SHIFT));
        } else {
            /* Active low */
            ctrl_params->cfgr0 &= ~(0x1 << (IMX_LPSPI_CFGR0_HRPOL_SHIFT));
        }
    } else {
        ctrl_params->cfgr0 &= ~(0x1 << (IMX_LPSPI_CFGR0_HREN_SHIFT));
    }

    return EOK;
}

/** @} */
