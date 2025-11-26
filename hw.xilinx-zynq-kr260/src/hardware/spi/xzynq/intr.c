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

/*
 * We use the same buffer for transmit and receive
 * For exchange, that's exactly what we wanted
 * For Read, it doesn't matter what we write to SPI, so we are OK.
 * For transmit, the receive data is put at the buffer we just transmitted, we are still OK.
 */

int process_interrupts(xzynq_spi_t *dev)
{
    uint32_t reg_value = 0;
    uint32_t data = 0;
    const uintptr_t base = dev->vbase;

    reg_value = in32(base + XZYNQ_SPI_ISR_OFFSET);

    /* Clear the interrupts */
    out32(base + XZYNQ_SPI_ISR_OFFSET, reg_value);

    /* Disable all interrupts */
    out32(base + XZYNQ_SPI_IDR_OFFSET, XZYNQ_SPI_IXR_ALL);

    /*
     * If a fault happened return message as requested bytes count
     * will not be 0
     */
    if (reg_value & XZYNQ_SPI_IXR_MODF) {
        spi_slogf(_SLOG_ERROR, "%s: MODE_FAIL", __func__);
        return -1;
    }

    if (reg_value & (XZYNQ_SPI_IXR_TXOW | XZYNQ_SPI_IXR_RXNEMPTY)) {
        while (dev->rlen < dev->xlen) {
            /* Errata AR#47575, read status twice */
            in32(dev->vbase + XZYNQ_SPI_ISR_OFFSET);
            if (!(in32(dev->vbase + XZYNQ_SPI_ISR_OFFSET) & XZYNQ_SPI_IXR_RXNEMPTY)) {
                break;
            }

            data = in32(dev->vbase + XZYNQ_SPI_RXD_OFFSET);
            spi_slogf(_SLOG_DEBUG1, "%x", data);
            switch (dev->dwidth) {
            case 1:
                dev->pbuf[dev->rlen] = (uint8_t)data;
                dev->rlen++;
                break;
            case 2:
                *(uint16_t*)(&dev->pbuf[dev->rlen]) = (uint16_t)data;
                dev->rlen += 2;
                break;
            case 3:
            case 4:
                *(uint32_t*)(&dev->pbuf[dev->rlen]) = data;
                dev->rlen += 4;
                break;
            default:
                spi_slogf(_SLOG_ERROR, "%s: Invalid word_width: %u", __func__, dev->dwidth);
                return -1;
            }
        }

        /* If some data still needs to be sent */
        if (dev->tlen < dev->xlen) {
            while ((dev->tlen < dev->xlen) && !(in32(dev->vbase +
                    XZYNQ_SPI_ISR_OFFSET)&XZYNQ_SPI_IXR_TXFULL)) {
                switch (dev->dwidth) {
                case 1:
                    out32(base + XZYNQ_SPI_TXD_OFFSET, dev->pbuf[dev->tlen]);
                    dev->tlen++;
                    break;
                case 2:
                    out32(base + XZYNQ_SPI_TXD_OFFSET, *(uint16_t*)(&dev->pbuf[dev->tlen]));
                    dev->tlen += 2;
                    break;
                case 3:
                case 4:
                    out32(base + XZYNQ_SPI_TXD_OFFSET, *(uint32_t*)(&dev->pbuf[dev->tlen]));
                    dev->tlen += 4;
                    break;
                default:
                    spi_slogf(_SLOG_ERROR, "%s: Invalid word_width: %u", __func__, dev->dwidth);
                    return -1;
                }
            }
            out32(dev->vbase + XZYNQ_SPI_IER_OFFSET, XZYNQ_SPI_IXR_TXOW | XZYNQ_SPI_IXR_MODF);
            xzynq_spi_start_exchange(dev);
        }

        /* Is the transfer complete? */
        if (dev->rlen < dev->xlen) {
            out32(dev->vbase + XZYNQ_SPI_IER_OFFSET, XZYNQ_SPI_IXR_RXNEMPTY | XZYNQ_SPI_IXR_MODF);
            return -1;
        } else {
            spi_slogf(_SLOG_INFO, "%s: SPI transfer completed", __func__);
        }
    }
    return 0;
}

int xzynq_attach_intr(xzynq_spi_t *dev)
{
    const spi_bus_t *const bus = dev->bus_node;

    /*
     * Attach SPI interrupt
     */
    dev->iid = InterruptAttachEvent(dev->irq, &bus->evt, _NTO_INTR_FLAGS_TRK_MSK);
    if (dev->iid == -1) {
        spi_slogf(_SLOG_ERROR, "%s: InterruptAttachEvent failed: %s", __func__, strerror(errno));
        return errno;
    } else {
        spi_slogf(_SLOG_DEBUG1, "%s: InterruptAttachEvent succeeded: irq %d", __func__, dev->irq);
    }

    return EOK;
}
