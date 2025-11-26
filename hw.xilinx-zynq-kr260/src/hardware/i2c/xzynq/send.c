/*
 * Copyright 2018, 2023 BlackBerry Limited.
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

#include "proto.h"

i2c_status_t xzynq_send(void *hdl, void *buf, unsigned int len, unsigned int stop) {
    uint32_t available, bytes_to_send;
    xzynq_dev_t *dev = hdl;

    if (len <= 0) {
        return I2C_STATUS_DONE;
    }
    dev->size_to_send = len;
    dev->direction = 1;
    dev->buf = buf;
    dev->stop = (int)stop;

    /* Setup the master to send data */
    setup_master(dev, XZYNQ_ROLE_MASTER_SEND, len, stop);

    /* Write nb of bytes to be send */
    if (len > XZYNQ_XIICPS_FIFO_DEPTH) {
        XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_TRANS_SIZE_OFFSET,
                XZYNQ_XIICPS_FIFO_DEPTH + 1);
    } else {
        XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_TRANS_SIZE_OFFSET, (unsigned short int)len);
    }

    /* Clear the interrupts */
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_ISR_OFFSET, in16(dev->regbase
            + XZYNQ_XIICPS_ISR_OFFSET));

    /* Calculate the size of the FIFO and fill it */
    available = (uint32_t)(XZYNQ_XIICPS_FIFO_DEPTH - in16(dev->regbase
            + XZYNQ_XIICPS_TRANS_SIZE_OFFSET));
    if (dev->size_to_send > available) {
        bytes_to_send = available;
    } else {
        bytes_to_send = dev->size_to_send;
    }

    while (bytes_to_send--) {
        XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_DATA_OFFSET, *(uint8_t*) (dev->buf)++);
        dev->size_to_send--;
    }

    /* Start transfer by writing the address */
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_ADDR_OFFSET, (unsigned short int)dev->slave_addr);

    /* Enable IRQs */
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_IER_OFFSET, XZYNQ_XIICPS_IXR_COMP_MASK
            | XZYNQ_XIICPS_IXR_NACK_MASK | XZYNQ_XIICPS_IXR_TO_MASK
            | XZYNQ_XIICPS_IXR_TX_OVR_MASK | XZYNQ_XIICPS_IXR_ARB_LOST_MASK);

    /* Wait for the total transfer */
    xzynq_wait_status(dev);

    /* Disable IRQs */
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_IDR_OFFSET, XZYNQ_XIICPS_IXR_ALL_INTR_MASK);

    if (dev->status != I2C_STATUS_DONE) {
        xzynq_reset(dev);
    }

    return dev->status;
}
