/*
 * Copyright (c) 2010, 2022-2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2017, NXP.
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
 * Get number of words in TXFIFO.
 *
 * @param base Peripheral base address.
 *
 * @return Number of words in Tx FIFO.
 */
static inline uint32_t imxspi_get_tx_fifo_count(const uintptr_t base)
{
    return ((in32(base + IMX_LPSPI_FSR) & IMX_LPSPI_FSR_TXCOUNT_MASK) >> IMX_LPSPI_FSR_TXCOUNT_SHIFT);
}

/**
 * Get number of words in RXFIFO.
 *
 * @param base Peripheral base address.
 *
 * @return Number of received words.
 */
static inline uint32_t imxspi_get_rx_fifo_count(const uintptr_t base)
{
    return ((in32(base + IMX_LPSPI_FSR) & IMX_LPSPI_FSR_RXCOUNT_MASK) >> IMX_LPSPI_FSR_RXCOUNT_SHIFT);
}

/**
 *  @brief             Process SPI interrupts.
 *  @param  bus        The SPI bus structure
 *
 *  @return            0: Transfer is completed; -1: Transfer is not completed
 */
static int process_interrupts(mx8_spi_t *const spi)
{
    uint32_t data;
    uint32_t sr;
    const uintptr_t base = spi->vbase;

    /* Save communication status */
    sr = in32(base + IMX_LPSPI_SR);
    /* Clear flags */
    out32(base + IMX_LPSPI_SR, sr);

    if ((sr & IMX_LPSPI_SR_RDF_MASK) &&
        (spi->pbuf != NULL) &&
        (in32(spi->vbase + IMX_LPSPI_IER) & IMX_LPSPI_IER_RDIE_MASK)) {

        if (spi->rlen < spi->xlen) {
            /* Read out available data */
            while ((imxspi_get_rx_fifo_count(base)) && (spi->rlen < spi->xlen)) {
                data = in32(base + IMX_LPSPI_RDR);
                switch (spi->word_len) {
                    case NBYTES_1:
                        spi->pbuf[spi->rlen] = (uint8_t)data;
                        break;
                    case NBYTES_2:
                        *(uint16_t *)(&spi->pbuf[spi->rlen]) = (uint16_t)data;
                        break;
                    case NBYTES_4:
                        *(uint32_t *)(&spi->pbuf[spi->rlen]) = data;
                        break;
                    default:
                        break;
                }
                spi->rlen += spi->word_len;
                /* Are there still some data to send? */
                if (spi->tlen < spi->xlen) {
                    /* If Rx data retrieved there is available room in TX, so fill it. */
                    switch (spi->word_len) {
                        case NBYTES_1:
                            data = spi->pbuf[spi->tlen];
                            break;
                        case NBYTES_2:
                            data = *(uint16_t *)(&spi->pbuf[spi->tlen]);
                            break;
                        case NBYTES_4:
                            data = *(uint32_t *)(&spi->pbuf[spi->tlen]);
                            break;
                        default:
                            data = 0;
                            break;
                    }
                    out32(base + IMX_LPSPI_TDR, data);
                    spi->tlen += spi->word_len;
                }
            }
        }
        /* Handle Rx watermark value. Otherwise there is no Rx interrupt
         * because the Rx count is not greater than rxWatermark.
         */
        if (spi->rlen < spi->xlen) {
            uint32_t watermark = min((spi->xlen - spi->tlen) / spi->word_len, spi->fifo_size);
            if (watermark > 1) {
                watermark -= 2;
            } else if (watermark == 1) {
                watermark -= 1;
            } else {
                /* no action */
            }
            out32(base + IMX_LPSPI_FCR, (watermark | (watermark << IMX_LPSPI_FCR_RXWATER_SHIFT)));
        }
        /* Quit continuous mode */
        if (spi->tlen >= spi->xlen) {
            uint32_t tcr = in32(base + IMX_LPSPI_TCR);
            tcr &= ~(IMX_LPSPI_TCR_CONTC_MASK | IMX_LPSPI_TCR_CONT_MASK);
            out32(base + IMX_LPSPI_TCR, tcr);
        }
        /* Transfer done */
        if (spi->rlen >= spi->xlen) {
            /* Disable interrupts */
            out32(base + IMX_LPSPI_IER, 0);
            return 0;
        }
    }
    return -1;
}

/**
 *  @brief             Wait for SPI transfer complete.
 *  @param  spi        SPI driver handler.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_wait(mx8_spi_t *const spi)
{
    struct timespec timeout;
    const uint64_t  ns_timeout = spi->dtime * 50ull;   /* timeout in ns. 50 times for time out */
    const spi_bus_t *const bus = spi->bus_node;
    int status = 0;

    clock_gettime(CLOCK_MONOTONIC, &timeout);
    nsec2timespec(&timeout, timespec2nsec(&timeout) + ns_timeout);

    while (1) {
        status = sem_timedwait_monotonic(bus->sem, &timeout);
        if (status == -1) {
            spi_slogf(_SLOG_ERROR, "%s: sem_timedwait_monotonic failed: %s",
                                                            __func__, strerror(errno));
            status = errno;
            break;
        }

        /* Process SPI interrrupts */
        status = process_interrupts(spi);
        InterruptUnmask(spi->irq, spi->iid);
        if (status != 0) {
            spi_slogf(_SLOG_DEBUG2, "%s: Transfer is not completed yet", __func__);
        } else {
            spi_slogf(_SLOG_DEBUG2, "%s: Transfer is completed.", __func__);
            status = EOK;
            break;
        }
    }

    return status;
}

/**
 *  @brief             Attach SPI interrupts.
 *  @param  spi        The SPI driver handle.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_attach_intr(mx8_spi_t *spi)
{
    const spi_bus_t *const bus = spi->bus_node;

    /*
     * Attach SPI interrupt
     */
    spi->iid = InterruptAttachEvent(spi->irq, &bus->evt, _NTO_INTR_FLAGS_TRK_MSK);
    if (spi->iid == -1) {
        spi_slogf(_SLOG_ERROR, "%s: InterruptAttachEvent failed: %s", __func__, strerror(errno));
        return errno;
    }

    return EOK;
}
