/*
 * Copyright (c) 2022, 2024 BlackBerry Limited.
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

static void xzynq_spi_slave_select(spi_dev_t *spi, const int on)
{
    uint32_t ctrl = spi->devctrl;
    const int ssid = devno_to_ssid(spi->devinfo.devno);

    if (on) {
        ctrl &= ~(XZYNQ_SPI_CR_CS);
        ctrl |= ((ssid << XZYNQ_SPI_CR_CS_OFFSET) & XZYNQ_SPI_CR_CS);
    } else {
        ctrl |= XZYNQ_SPI_CR_CS;
    }

    /* Slave select value will be written along the start condition */
    spi->devctrl = ctrl;
}

static void xzynq_setup(xzynq_spi_t *const spi, spi_dev_t *const dev)
{
    const uintptr_t base = spi->vbase;

    if(spi->fcs) {
        out32(base + XZYNQ_SPI_CR_OFFSET, dev->devctrl | XZYNQ_SPI_CR_MAN_CS);
    } else {
        out32(base + XZYNQ_SPI_CR_OFFSET, dev->devctrl);
    }
    out32(base + XZYNQ_SPI_DLY_OFFSET, spi->delay);
}

void xzynq_spi_start_exchange(xzynq_spi_t *const dev)
{

    volatile const uint32_t ctrl = in32(dev->vbase + XZYNQ_SPI_CR_OFFSET);

    /* Manual start command */
    if (ctrl & XZYNQ_SPI_CR_MANSTRT_EN) {
        out32(dev->vbase + XZYNQ_SPI_CR_OFFSET, ctrl | XZYNQ_SPI_CR_MANSTRT);
    }

    /* Enable controller */
    out32(dev->vbase + XZYNQ_SPI_EN_OFFSET, XZYNQ_SPI_ENABLE);
}

static void xzynq_spi_end_exchange(xzynq_spi_t *const dev)
{
    /* Disable SPI */
    out32(dev->vbase + XZYNQ_SPI_EN_OFFSET, (unsigned int)~XZYNQ_SPI_ENABLE);
}

/**
 *  @brief             SPI transfer function.
 *  @param hdl         SPI driver handler.
 *  @param spi_dev     SPI device structure pointer.
 *  @param buf         The buffer which stores the transfer data.
 *  @param tnbytes     The number of transmit bytes.
 *  @param rnbytes     The number of receive bytes.
 *
 *  @return            EOK --success otherwise fail.
 */
int xzynq_xfer(void *const hdl, spi_dev_t *const spi_dev, uint8_t *const buf, const uint32_t tnbytes, const uint32_t rnbytes)
{
    xzynq_spi_t *const dev = hdl;
    const uintptr_t base = dev->vbase;
    const spi_cfg_t *const cfg = &spi_dev->devinfo.cfg;
    int status = EOK;
    uint8_t reset = 0;

    /* Decide the transaction type */
    if (tnbytes == 0) {
        /* Read only */
        dev->tnbytes = rnbytes;
        dev->rnbytes = rnbytes;
    } else if (rnbytes == 0) {
        /* Write only */
        dev->tnbytes = tnbytes;
        dev->rnbytes = tnbytes;
    } else {
        /* Bidirectional transaction */
        dev->tnbytes = tnbytes;
        dev->rnbytes = rnbytes;
    }

    /* Capture max transaction length requested by client */
    dev->xlen = max(dev->tnbytes, dev->rnbytes);

    /* Capture word width in bytes */
    dev->dwidth = ((cfg->mode & SPI_MODE_WORD_WIDTH_MASK) >> 3);

    /* Estimate transfer time in us... The calculated dtime is only used for
     * the timeout, so it doesn't have to be that accurate.  At higher clock
     * rates, a calculated dtime of 0 would mess-up the timeout calculation, so
     * round up to 1 us
     */
    dev->dtime = (dev->dwidth * 1000 * 1000) / cfg->clock_rate;
    if (dev->dtime == 0) {
        dev->dtime = 1;
    }

    /* Empty RX FIFO */
    while (in32(dev->vbase + XZYNQ_SPI_ISR_OFFSET) & XZYNQ_SPI_IXR_RXNEMPTY) {
        in32(dev->vbase + XZYNQ_SPI_RXD_OFFSET);
    }

    xzynq_spi_slave_select(spi_dev, 1);

    /* Setup controller for that device */
    xzynq_setup(dev, spi_dev);

    dev->rlen = 0;
    dev->tlen = 0;
    dev->pbuf = buf;

    while (dev->tlen < dev->xlen) {
        if (!(in32(dev->vbase + XZYNQ_SPI_ISR_OFFSET) & XZYNQ_SPI_IXR_TXFULL)) {
            switch (dev->dwidth) {
            case 1:
                out32(base + XZYNQ_SPI_TXD_OFFSET, dev->pbuf[dev->tlen]);
                dev->tlen++;
                break;
            case 2:
                out32(base + XZYNQ_SPI_TXD_OFFSET, *(uint16_t*) (&dev->pbuf[dev->tlen]));
                dev->tlen += 2;
                break;
            case 3:
            case 4:
                out32(base + XZYNQ_SPI_TXD_OFFSET, *(uint32_t*) (&dev->pbuf[dev->tlen]));
                dev->tlen += 4;
                break;
            default:
                spi_slogf(_SLOG_ERROR, "%s: Invalid word_width: %u", __func__, dev->dwidth);
                return EINVAL;
            }
        } else {
            break;
        }
    }

    /* Enable Interrupts */
    out32(base + XZYNQ_SPI_IER_OFFSET, XZYNQ_SPI_IXR_RXFULL | XZYNQ_SPI_IXR_RXNEMPTY |
                                       XZYNQ_SPI_IXR_TXOW | XZYNQ_SPI_IXR_MODF);

    xzynq_spi_start_exchange(dev);

    /* Wait for exchange to finish */
    status = xzynq_wait(dev, dev->xlen);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: XFER failed!", __func__);
        reset = 1;
    }

    if(!dev->fcs) {
        xzynq_spi_slave_select(spi_dev, 0);
    }

    xzynq_spi_end_exchange(dev);

    if (reset) {
        xzynq_spi_reset(dev);
    }

    return status;
}
