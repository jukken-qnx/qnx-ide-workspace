/*
 * Copyright (c) 2010, 2022-2023 BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2017-2018 NXP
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

/**
 *  @brief             SPI transfer function.
 *  @param hdl         SPI driver handle.
 *  @param spi_dev     SPI device structure pointer.
 *  @param buf         The buffer which stores the transfer data.
 *  @param tnbytes     The number of transmit bytes.
 *  @param rnbytes     The number of receive bytes.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_xfer(void *const hdl, spi_dev_t *const spi_dev, uint8_t *const buf, const uint32_t tnbytes, const uint32_t rnbytes)
{
    mx8_spi_t   *const spi = hdl;
    const spi_cfg_t *const cfg = &spi_dev->devinfo.cfg;
    const uint32_t    ssid = spi_dev->devinfo.devno;
    const uint32_t    busid = spi->bus_node->busno;
    const uintptr_t   base = spi->vbase;
    uint32_t watermark = 0;
    int      status = EOK;

    /* Device associated with slave select (ss0, ss1, ss2) */
    if ((ssid > IMX_MAX_SSID) || (busid > IMX_MAX_BUSID)) {
        spi_slogf(_SLOG_ERROR, "%s: busid(%u) or ssid(%u) is not supported",
                                        __func__, busid, ssid);
        return EINVAL;
    }

    spi->xlen = max(tnbytes, rnbytes);
    spi->word_len = ((cfg->mode & SPI_MODE_WORD_WIDTH_MASK) >> 3);
    spi->tlen = 0;
    spi->rlen = 0;
    spi->pbuf = buf;

    if (spi->xlen % spi->word_len) {
        spi_slogf(_SLOG_ERROR, "%s: Unaligned transfer length(%u, %u)",
                                                    __func__, spi->xlen, spi->word_len);
        return EINVAL;
    }

    /* Module busy */
    if (in32(base + IMX_LPSPI_SR) & IMX_LPSPI_SR_MBF_MASK) {
        spi_slogf(_SLOG_ERROR, "%s: Controller is busy", __func__);
        return EBUSY;
    }

    /* Estimate transfer time in ns... The calculated dtime is only used for
     * the timeout, so it doesn't have to be that accurate.  At higher clock
     * rates, a calculated dtime of 0 would mess-up the timeout calculation, so
     * round up to 1 ns
     */
    spi->dtime = (spi->xlen * spi->word_len * (8 + spi->dbt * 2) * 1000000000ull) / (uint64_t)cfg->clock_rate;
    if (spi->dtime == 0) {
        spi->dtime = 1;
    }

    /* Compute water-mark value
     * -1 is for water-mark logic, RX flags is set when more data than water-mark is in RX FIFO.
     * -1 is for CONT mode - without CS toggle, controller does not recognize last data.
     */
    watermark = min((spi->xlen - spi->tlen) / spi->word_len, spi->fifo_size);
    if (watermark > 1) {
        watermark -= 2;
    } else if (watermark == 1) {
        watermark -= 1;
    } else {
        return EINVAL;
    }

    /* Configure SPI communication parameters */
    mx8lpspi_setup_master(spi, ssid, watermark);

    /* Enable receive interrupt */
    out32(base + IMX_LPSPI_IER, IMX_LPSPI_IER_RDIE_MASK);

    /* Prefill Tx FIFOs */
    while ((spi->xlen > spi->tlen) && ((spi->tlen / spi->word_len) < spi->fifo_size)) {
        uint32_t data = 0;
        switch (spi->word_len) {
            case NBYTES_1:
                data = buf[spi->tlen];
                break;
            case NBYTES_2:
                data = *(uint16_t *)(&buf[spi->tlen]);
                break;
            case NBYTES_4:
                data = *(uint32_t *)(&buf[spi->tlen]);
                break;
            default:
                spi_slogf(_SLOG_ERROR, "%s: Unsupported word length(%u)",
                                                        __func__, __LINE__, spi->word_len);
                return EINVAL;
        }
        out32(base + IMX_LPSPI_TDR, data);
        spi->tlen += spi->word_len;
    }

    /* In case all data are already sent, toggle the CS */
    if (spi->tlen >= spi->xlen) {
        uint32_t tcr = in32(base + IMX_LPSPI_TCR);
        tcr &= ~IMX_LPSPI_TCR_CONT_MASK;
        out32(base + IMX_LPSPI_TCR, tcr);
    }

    /* Wait for exchange to finish */
    status = mx8lpspi_wait(spi);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: XFER failed!!!(%s)", __func__, strerror(status));
        mx8lpspi_reset(spi);
        return status;
    }

    return EOK;
}
