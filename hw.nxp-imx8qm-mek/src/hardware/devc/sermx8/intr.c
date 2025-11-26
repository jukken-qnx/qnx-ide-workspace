/*
 * Copyright (c) 2016, 2024-2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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

#include "proto.h"

/**
 * @file       src/hardware/devc/sermx8/intr.c
 * @addtogroup devc
 * @{
 */

#define IMX_RXERR (IMX_UART_URXD_ERR | IMX_UART_URXD_OVERRUN | IMX_UART_URXD_FRMERR | IMX_UART_URXD_BRK | IMX_UART_URXD_PRERR)

/*
 * TX Pulse Handler - Gets notified once TX DMA is done
 */
void lpuart_tx_pulse_hdlr(DEV_UART *dev, __attribute__((unused)) struct sigevent *const event)
{
    dev->edmafuncs->xfer_complete(dev->tx_dma.dma_chn);
    pthread_mutex_lock(&dev->mutex);
    dev->tx_xfer_active = FALSE;
    dev->tty.un.s.tx_tmr = 0;
    pthread_mutex_unlock(&dev->mutex);
    /* Send event to io-char */
    atomic_set(&dev->tty.flags, EVENT_TTO);
    iochar_send_event (&dev->tty);
}

/*
 * RX Pulse Handler - Get notified once RX DMA is complete
 */
void lpuart_rx_pulse_hdlr(DEV_UART *dev, __attribute__((unused)) struct sigevent *const event)
{
    const uintptr_t base = dev->base;
    int error = 0;
    uint32_t stat_reg;
    dma_transfer_t tinfo;
    dma_addr_t src_dma_addr, dst_dma_addr;

    dev->rx_dma.bytes_read = dev->edmafuncs->bytes_left(dev->rx_dma.dma_chn);
    /* In case of DMA error we get EIO from xfer_complete(). */
    error = dev->edmafuncs->xfer_complete(dev->rx_dma.dma_chn);
    dev->rx_dma.key = 0;
    dev->rx_dma.status = 0;

    /* Trap a eDMA error or a clearly invalid pulse_value */
    if ((error != 0) || (dev->rx_dma.bytes_read > dev->rx_dma.xfer_size)) {
        /* DMA error or LPUART error detected */
        atomic_set(&dev->tty.flags, OBAND_DATA);
        dev->rx_dma.key |= TTI_OVERRUN;
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: eDMA error (%s) or invalid bytes_left() return value of %d", __FUNCTION__, strerror(errno), dev->rx_dma.bytes_read);
        dev->edmafuncs->xfer_abort(dev->rx_dma.dma_chn);
    }

    /* Read status register */
    stat_reg = in32(base + IMX_LPUART_STAT);

    if ((stat_reg & DEVC_LPUART_ERROR_MASK) != 0) {
        /* DMA error or LPUART error detected */
        atomic_set(&dev->tty.flags, OBAND_DATA);
        /* Check LPUART errors */
        if ((stat_reg & IMX_LPUART_STAT_FE_MASK) && (stat_reg & IMX_LPUART_STAT_RDRF_MASK)) {
            /* Break detected */
            dev->rx_dma.key |= TTI_BREAK;
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Break detected", __FUNCTION__);
        }
        if (stat_reg & IMX_LPUART_STAT_FE_MASK) {
            /* Framing error detected */
            dev->rx_dma.key |= TTI_FRAME;
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Framing error detected", __FUNCTION__);
        }
        if (stat_reg & IMX_LPUART_STAT_PF_MASK) {
            /* Parity error detected */
            dev->rx_dma.key |= TTI_PARITY;
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Parity error detected", __FUNCTION__);
        }
        if (stat_reg & IMX_LPUART_STAT_OR_MASK) {
            /* Overrun error detected */
            dev->rx_dma.key |= TTI_OVERRUN;
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Overrun error detected", __FUNCTION__);
        }
        /* Clear error status masks in the status register */
        out32(base + IMX_LPUART_STAT, (stat_reg | DEVC_LPUART_ERROR_MASK));
    }

    if ((dev->tty.c_cflag & OHFLOW) && ((dev->tty.ibuf.size - dev->tty.ibuf.cnt) < dev->rx_dma.bytes_read)) {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "rx no buf\n");
        /* RTS flow control enabled and there is not enough space in io-char buffer */
        /* No enough space in ibuf. Return!
         * This is okay because RTS/CTS is enabled and another transfer will
         * get scheduled once we receive the signal in tto.c
         */

        /* Set IHW_PAGED otherwise io-char flow control code will not call tto */
        atomic_set (&dev->tty.flags, IHW_PAGED);

        /* Force READ to make more room in io-char buffer */
        atomic_set (&dev->tty.flags, EVENT_READ);
        iochar_send_event (&dev->tty);

        return;
    }

    if (dev->rx_dma.buffer0) {
        /* Prepare RX DMA info structure using RX DMA buffer 1 */
        lpuart_prep_rx_dma_transfer(dev, &tinfo, &src_dma_addr, &dst_dma_addr, dev->rx_dma.phys_addr + (off64_t)dev->rx_dma.xfer_size + 1);
        /* Set up DMA RX transfer */
        dev->edmafuncs->setup_xfer(dev->rx_dma.dma_chn, &tinfo);
        /* Start DMA RX transfer using RX DMA buffer 1 */
        dev->edmafuncs->xfer_start(dev->rx_dma.dma_chn);

        if ((dev->tty.ibuf.size - dev->tty.ibuf.cnt) >= dev->rx_dma.bytes_read) {    /* Enough space in io-char buffer? */
            /* Transfer data from RX DMA buffer 0 to RX software fifo in case there is enough space for data */
            dev->rx_dma.status |= tti2(&dev->tty, dev->rx_dma.buf, dev->rx_dma.bytes_read, (uint16_t)dev->rx_dma.key);
        } else {
            /* When there is not enough space in the io-char buffer, and RTS flow control is disabled, received data is lost */
        }
    } else {
        /* Prepare RX DMA info structure using RX DMA buffer 0 */
        lpuart_prep_rx_dma_transfer(dev, &tinfo, &src_dma_addr, &dst_dma_addr, dev->rx_dma.phys_addr);
        /* Set up DMA RX transfer */
        dev->edmafuncs->setup_xfer(dev->rx_dma.dma_chn, &tinfo);
        /* Start DMA RX transfer using RX DMA buffer 0 */
        dev->edmafuncs->xfer_start(dev->rx_dma.dma_chn);

        if ((dev->tty.ibuf.size - dev->tty.ibuf.cnt) >= dev->rx_dma.bytes_read) {    /* Enough space in io-char buffer? */
            /* Transfer data from RX DMA buffer 1 to RX software FIFO in case there is enough space data */
            dev->rx_dma.status |= tti2(&dev->tty, dev->rx_dma.buf + dev->rx_dma.xfer_size + 1, dev->rx_dma.bytes_read, (uint16_t)dev->rx_dma.key);
        } else {
            /* When there is not enough space in the io-char buffer, and RTS flow control is disabled, received data is lost and new DMA transfer is initiated */
        }
    }
    dev->rx_dma.buffer0 ^= 1;

    if (dev->rx_dma.status) {
        iochar_send_event (&dev->tty);
    }
}

static inline int tx_interrupt(DEV_UART *dev)
{
    int              status = 0;
    const uintptr_t  base = dev->base;
    uint32_t         ctrl_reg;

    /* Disable interrupt */
    ctrl_reg = in32(base + IMX_LPUART_CTRL);
    out32(base + IMX_LPUART_CTRL, (ctrl_reg & ~(IMX_LPUART_CTRL_TIE_MASK)));
    dev->tty.un.s.tx_tmr = 0;
    /* Send event to io-char, tto() will be processed at thread time */
    atomic_set(&dev->tty.flags, EVENT_TTO);
    status |= 1;

    return (status);
}

static inline int rx_interrupt(DEV_UART *dev)
{
    int       status = 0;
    int       byte_count = 0;
    unsigned  key, rxdata;
    const uintptr_t base = dev->base;
    uint32_t  stat_reg;

    /* Limit loop iterations by FIFO size to prevent ISR from running too long */
    while (!(in32(base + IMX_LPUART_FIFO) & IMX_LPUART_FIFO_RXEMPT_MASK) && (byte_count < FIFO_SIZE)) {
        /* Read next character from FIFO */
        rxdata = in32(base + IMX_LPUART_DATA) & IMX_LPUART_DATA_RT_MASK;
        switch(dev->tty.c_cflag & CSIZE) {
            case CS7:
                key = rxdata & 0x7F;
                break;
            case CS8:
            default:
                key = rxdata & 0xFF;
                break;
        }
        /* Read status register and check LPUART errors */
        stat_reg = in32(base + IMX_LPUART_STAT);
        if ((stat_reg & DEVC_LPUART_ERROR_MASK) !=0 ) {
            /*
             * Save error as out-of-band data which can be read via devctl()
             */
            dev->tty.oband_data |= key;
            atomic_set(&dev->tty.flags, OBAND_DATA);
            /* Check LPUART errors */
            if ((stat_reg & IMX_LPUART_STAT_FE_MASK) && (stat_reg & IMX_LPUART_STAT_RDRF_MASK)) {
                /* Break detected */
                key |= TTI_BREAK;
            }
            if (stat_reg & IMX_LPUART_STAT_FE_MASK) {
                /* Framing error detected */
                key |= TTI_FRAME;
            }
            if (stat_reg & IMX_LPUART_STAT_PF_MASK) {
                /* Parity error detected */
                key |= TTI_PARITY;
            }
            if (stat_reg & IMX_LPUART_STAT_OR_MASK) {
                /* Overrun error detected */
                key |= TTI_OVERRUN;
            }
            /* Clear error status masks in the status register */
            out32(base + IMX_LPUART_STAT, (stat_reg | DEVC_LPUART_ERROR_MASK));
        }

        status |= tti(&dev->tty, key);
        byte_count++;
    }

    return status;
}

static inline int do_interrupt(DEV_UART *const dev, __attribute__((unused)) const int id)
{
    int      sts = 0;
    uint32_t stat_reg, ctrl_reg;

    if (!dev->usedma) {  /* Do not need to process tx and rx_interrupt in DMA mode */
        /*
         * If the interrupt was caused by the RX FIFO fill level
         * being reached or the aging timer interrupt fired process the RX interrupt
         */
        stat_reg = in32(dev->base + IMX_LPUART_STAT);    /* Read status register */
        ctrl_reg = in32(dev->base + IMX_LPUART_CTRL);    /* Read control register */
        if ((stat_reg & IMX_LPUART_STAT_RDRF_MASK) && (ctrl_reg & IMX_LPUART_CTRL_RIE_MASK)) {
            sts = rx_interrupt(dev);
        }

        if ((stat_reg & IMX_LPUART_STAT_TDRE_MASK) && (ctrl_reg & IMX_LPUART_CTRL_TIE_MASK)) {
            sts |= tx_interrupt(dev);
        }
    }

    return sts;
}

static int interrupt_event_handler (__attribute__((unused)) message_context_t *const msgctp, __attribute__((unused)) const int code,
            __attribute__((unused)) const unsigned flags, void *const handle)
{
    int status;
    DEV_UART *dev = handle;

    status = do_interrupt (dev, dev->iid);

    if (status) {
        iochar_send_event (&dev->tty);
    }

    InterruptUnmask (dev->intr, dev->iid);
    return (EOK);
}

void ser_attach_intr(DEV_UART *dev)
{
    struct sigevent event;

    /* Associate a pulse which will call the event handler. */
    event.sigev_code =
            (short)pulse_attach (ttyctrl.dpp, MSG_FLAG_ALLOC_PULSE, 0, &interrupt_event_handler,
                dev);
    if (event.sigev_code == -1) {
        fprintf (stderr, "Unable to attach event pulse.%s\n", strerror(errno));
        return;
    }

    /* Init the pulse for interrupt event */
    event.sigev_notify = SIGEV_PULSE;
    event.sigev_coid = ttyctrl.coid;

    /*
     * If the interrupt is being handled by an event, then set the event priority
     * to the io-char event priority+1. The io-char event priority can be configured
     * by the "-o priority=X" parameter.
     */
    event.sigev_priority = (short)(ttyctrl.event.sigev_priority + 1);
    event.sigev_value.sival_int = 0;

    dev->iid = InterruptAttachEvent (dev->intr, &event, _NTO_INTR_FLAGS_TRK_MSK);
    if (dev->iid == -1) {
        fprintf (stderr, "Unable to attach InterruptEvent. %s\n", strerror(errno));
    }

    /* Enable Receive Ready DMA Interrupt Enable, Transmitter Ready DMA Enable */
    if (dev->usedma) {
        out32(dev->base + IMX_LPUART_BAUD, in32(dev->base + IMX_LPUART_BAUD) | IMX_LPUART_BAUD_RDMAE_MASK | IMX_LPUART_BAUD_TDMAE_MASK);
    } else {
        /* Ensure that DMA interrupts are all disabled */
        out32(dev->base + IMX_LPUART_BAUD, in32(dev->base + IMX_LPUART_BAUD) & ~(IMX_LPUART_BAUD_RDMAE_MASK | IMX_LPUART_BAUD_TDMAE_MASK));
    }
}

void ser_detach_intr(DEV_UART *dev)
{
    /* Set a device to a default POR state */
    out32(dev->base + IMX_LPUART_GLOBAL, IMX_LPUART_GLOBAL_RST_MASK);
    while ((in32(dev->base + IMX_LPUART_GLOBAL) & IMX_LPUART_GLOBAL_RST_MASK) == 0) {
        ;
    }
    out32(dev->base + IMX_LPUART_GLOBAL, 0x00);
    while ((in32(dev->base + IMX_LPUART_GLOBAL) & IMX_LPUART_GLOBAL_RST_MASK) != 0) {
        ;
    }

    InterruptDetach(dev->iid);
    dev->intr = -1;
}

/** @} */ /* end of devc */
