/*
 * Copyright 2018, 2023, BlackBerry Limited.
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

#include "externs.h"

static inline int tx_interrupt(DEV_XZYNQ *dev)
{
    int         status = 0;
    uintptr_t   base = dev->base;
    uint32_t    ctrl_reg;

    ctrl_reg = in32(base + XZYNQ_XUARTPS_IER_REG);
    out32(base + XZYNQ_XUARTPS_IER_REG, ctrl_reg & ~XZYNQ_XUARTPS_IXR_TXEMPTY);

    dev->tty.un.s.tx_tmr = 0;

    /* Send event to io-char, tto() will be processed at thread time */
    atomic_set(&dev->tty.flags, EVENT_TTO);
    status |= 1;

    return (status);
}

static inline int rx_interrupt(DEV_XZYNQ *dev)
{
    int            status = 0;
    unsigned       key, rxdata;
    uintptr_t      base = dev->base;

    while (!(in32(base + XZYNQ_XUARTPS_SR_REG) & XZYNQ_XUARTPS_SR_RXEMPTY)) {
        /*
         * Read next character from FIFO
         */
        rxdata = in32(base + XZYNQ_XUARTPS_FIFO_REG);
        key = rxdata & 0xFF;
        status |= tti(&dev->tty, key);
    }
    return status;
}

static inline int do_interrupt(DEV_XZYNQ *dev, int id)
{
    int sts = 0;

    sts = rx_interrupt(dev);
    if (in32(dev->base + XZYNQ_XUARTPS_SR_REG) & XZYNQ_XUARTPS_SR_TXEMPTY) {
        sts |= tx_interrupt(dev);
    }

    /* Clear interrupts */
    out32(dev->base + XZYNQ_XUARTPS_ISR_REG, 0xFFFFFFFF);

    return sts;
}

static int
interrupt_event_handler(message_context_t * msgctp, int code, unsigned flags, void *handle)
{
    int status;
    DEV_XZYNQ *dev = (DEV_XZYNQ *)handle;

    status = do_interrupt(dev, dev->iid);

    if (status) {
        iochar_send_event(&dev->tty);
    }

    InterruptUnmask((int)dev->intr, dev->iid);
    return (EOK);
}

void
ser_attach_intr(DEV_XZYNQ *dev)
{
    struct sigevent event;

    /* Associate a pulse which will call the event handler. */
    event.sigev_code = (short)pulse_attach(ttyctrl.dpp, MSG_FLAG_ALLOC_PULSE, 0, &interrupt_event_handler, dev);
    if (event.sigev_code == -1) {
        DEVC_SLOG_ERROR("Unable to attach event pulse: %s", strerror(errno));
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

    dev->iid = InterruptAttachEvent((int)dev->intr, &event, 0);
    if (dev->iid == -1) {
        DEVC_SLOG_ERROR("Unable to attach InterruptEvent: %s", strerror(errno));
    }
}
