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
#include <sys/mman.h>
#include <string.h>

void
create_device(TTYINIT_XZYNQ *dip)
{
    DEV_XZYNQ        *dev;

    /*
     * Get a device entry and the input/output buffers for it.
     */
    dev = calloc(1, sizeof(*dev));

    if(dev == NULL) {
        DEVC_SLOG_ERROR("Unable to allocate device entry: %s", strerror(errno));
        goto fail;
    }

    devptr = dev;

    /*
     * Get buffers.
     */
    dev->tty.ibuf.size = dip->tty.isize;
    dev->tty.ibuf.buff = malloc((size_t )dev->tty.ibuf.size);
    if (dev->tty.ibuf.buff == NULL) {
        perror("error failed to allocate input buffer\n");
        goto fail1;
    }
    dev->tty.ibuf.head = dev->tty.ibuf.buff;
    dev->tty.ibuf.tail = dev->tty.ibuf.buff;

    dev->tty.obuf.size = dip->tty.osize;
    dev->tty.obuf.buff = malloc((size_t)dev->tty.obuf.size);
    if (dev->tty.obuf.buff == NULL) {
        perror("error failed to allocate output buffer\n");
        goto fail1;
    }
    dev->tty.obuf.head = dev->tty.obuf.buff;
    dev->tty.obuf.tail = dev->tty.obuf.buff;

    dev->tty.cbuf.size = dip->tty.csize;
    dev->tty.cbuf.buff = malloc((size_t)dev->tty.cbuf.size);
    if (dev->tty.cbuf.buff == NULL) {
        perror("error failed to allocate canonical buffer\n");
        goto fail1;
    }
    dev->tty.cbuf.head = dev->tty.cbuf.buff;
    dev->tty.cbuf.tail = dev->tty.cbuf.buff;

    dev->tty.highwater = dev->tty.ibuf.size - ((dev->tty.ibuf.size < 128) ? (dev->tty.ibuf.size / 4) : 100);

    strcpy(dev->tty.name, dip->tty.name);

    dev->tty.baud    = dip->tty.baud;
    dev->tty.flags   = EDIT_INSERT | LOSES_TX_INTR;
    dev->tty.c_cflag = dip->tty.c_cflag;
    dev->tty.c_iflag = dip->tty.c_iflag;
    dev->tty.c_lflag = dip->tty.c_lflag;
    dev->tty.c_oflag = dip->tty.c_oflag;
    dev->tty.verbose = dip->tty.verbose;
    dev->tty.fifo    = (unsigned char)dip->tty.fifo;

    dev->fifo        = (unsigned)dip->tty.fifo;
    dev->intr        = dip->tty.intr;
    dev->clk         = (unsigned)dip->tty.clk;
    dev->div         = (unsigned)dip->tty.div;
    dev->flow_delay  = dip->flow_delay;

    /*
     * Map device registers
     */
    dev->base = mmap_device_io(XZYNQ_XUARTPS_UART_SIZE, dip->tty.port);
    if (dev->base == (uintptr_t)MAP_FAILED) {
        DEVC_SLOG_ERROR("mmap_device_io failed: %s", strerror(errno));
        goto fail1;
    }

    /*
    * Initialize termios cc codes to an ANSI terminal.
    */
    ttc(TTC_INIT_CC, &dev->tty, 0);

    /*
    * Initialize the device's name.
    * Assume that the basename is set in device name.  This will attach
    * to the path assigned by the unit number/minor number combination
    */
    ttc(TTC_INIT_TTYNAME, &dev->tty, (int)(SET_NAME_NUMBER(dip->tty.unit) | NUMBER_DEV_FROM_USER));

    /* Setup Interrupt Attach Event */
    if ((dip->tty.port != 0) && ((int)dev->intr != -1)) {
        ser_stty(dev, SER_INIT);
        ser_attach_intr(dev);
    }

    /*
    * Attach the resource manager
    */
    ttc(TTC_INIT_ATTACH, &dev->tty, 0);

    return;

fail1:
    free(dev->tty.obuf.buff);
    free(dev->tty.ibuf.buff);
    free(dev->tty.cbuf.buff);
    free (dev);
fail:
    exit(1);

}
