/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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

#include "proto.h"


/**
 * Sends data over I2C bus in interrupt mode.
 *
 * @param hdl  Pointer to I2C driver device structure.
 * @param buf  Pointer to data buffer.
 * @param len  Data buffer length in bytes.
 * @param stop Determines whether STOP condition is sent after data transfer.
 *
 * @return Execution status.
 * @retval I2C_STATUS_DONE  Success.
 * @retval I2C_STATUS_ERROR I2C error.
 * @retval I2C_STATUS_ARBL  I2C arbitration lost error.
 * @retval I2C_STATUS_NACK  Slave no-acknowledge.
 */
static i2c_status_t lpi2c_send_int(void *const hdl, void *const buf, const unsigned int len, const unsigned int stop)
{
    lpi2c_dev_t *dev = hdl;
    i2c_status_t status;
    uint64_t ntime;
    int interr;

    status = lpi2c_clear_flags(dev);
    if (status != I2C_STATUS_DONE) {
        _i2c_error("lpi2c Unexpected flags(0x%x) before address send", status);
        return status;
    }

    /* Send slave address */
    status = lpi2c_send_addr(dev, dev->slave_addr, dev->slave_addr_fmt, LPI2C_ADDR_TX);
    if (status != I2C_STATUS_DONE) {
        _i2c_error("lpi2c send address error");
        return status;
    }

    dev->txlen = len;
    dev->txbuf = buf;
    dev->txstop = (uint8_t)stop;
    dev->txbytes_read = 0;
    dev->msr = 0;

    /* Handle by interrupt */
    dev->regbase->mier |= LPI2C_MIER_TDIE_MASK | LPI2C_MIER_FEIE_MASK | LPI2C_MIER_ALIE_MASK |
               LPI2C_MIER_NDIE_MASK;
    do {
        ntime = dev->timeout;
        interr = EOK;
        /* Set timeout for InterruptWait */
        TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_INTR, NULL, &ntime, NULL);
        /* Wait for TX interrupt */
        interr = InterruptWait_r(0, NULL);
        if (interr != ETIMEDOUT) {
            process_interrupts(dev);
            InterruptUnmask(dev->intr, dev->iid);
        }
    } while ((dev->state != LPI2C_STATE_DONE) && (dev->state != LPI2C_STATE_ERROR) && (interr == EOK));

    if ((dev->state == LPI2C_STATE_ERROR) || (interr != EOK)) {
        dev->regbase->mier = 0;
        _i2c_slogf("lpi2c send interrupt error %u, msr 0x%x, state %u, bytes_read %u, reg_msr 0x%x", interr, dev->msr,
                       dev->state, dev->txbytes_read, dev->regbase->msr);
        /* Reset FIFOs */
        dev->regbase->mcr |= (LPI2C_MCR_RRF_MASK | LPI2C_MCR_RTF_MASK);
        /* Get status */
        status = lpi2c_flags2status(dev, dev->msr);
        /* For NDF (NACK) STOP is needed */
        if (dev->msr & LPI2C_MSR_NDF_MASK) {
            /* Check and force stop to recover */
            lpi2c_force_stop(dev);
        }
        /* Clear status reg W1C. The ORred 1 is to suppress Coverity warnings */
        dev->regbase->msr = dev->regbase->msr | 1;
        dev->msr = 0;
        /* Handle common error */
        status = (status == I2C_STATUS_DONE) ? I2C_STATUS_ERROR : status;
    }
#ifdef I2C_DRAIN_FIFO
     else {
        /* When STOP is not wanted we need to check if all bytes are sent with slave acknowledge */
        if (!stop) {
            status = lpi2c_drain_tx(dev);
        }
    }
#endif /* I2C_DRAIN_FIFO */
    dev->txbuf = NULL;
    return status;
}

/**
 * Sends data over I2C bus in polling mode.
 *
 * @param hdl  Pointer to I2C driver device structure.
 * @param buf  Pointer to data buffer.
 * @param len  Data buffer length in bytes.
 * @param stop Determines whether STOP condition is sent after data transfer.
 *
 * @return Execution status.
 * @retval I2C_STATUS_DONE  Success.
 * @retval I2C_STATUS_ERROR I2C error.
 * @retval I2C_STATUS_ARBL  I2C arbitration lost error.
 * @retval I2C_STATUS_NACK  Slave no-acknowledge.
 */
static i2c_status_t lpi2c_send_noint(void *const hdl, const void *buf, unsigned int len, const unsigned int stop)
{
    lpi2c_dev_t *const dev = hdl;
    i2c_status_t status;

    if (len <= 0) {
        return I2C_STATUS_DONE;
    }
    status = lpi2c_clear_flags(dev);
    if (status != I2C_STATUS_DONE) {
        _i2c_error("lpi2c Unexpected flags(0x%x) before address send", status);
        return status;
    }
    /* Send slave address */
    status = lpi2c_send_addr(dev, dev->slave_addr, dev->slave_addr_fmt, LPI2C_ADDR_TX);

    if (status != I2C_STATUS_DONE) {
        _i2c_error("lpi2c send address error");
        return status;
    }
    /* Send data to slave */
    while (len > 0) {
        /* Send byte by blocking transfer */
        status = lpi2c_send_byte(dev, *(uint8_t *) buf, LPI2C_CMD_TX_DATA);
        if (status != I2C_STATUS_DONE) {
            _i2c_error("lpi2c send byte error");
            return status;
        }
        ++buf;
        --len;
    }
    /* Send stop */
    if (stop) {
        status = lpi2c_stop(dev);
    }
#ifdef I2C_DRAIN_FIFO
    else {
        status = lpi2c_drain_tx(dev);
    }
#endif /* I2C_DRAIN_FIFO */
    return status;
}

/**
 * Sends data over I2C bus.
 *
 * @param hdl  Pointer to I2C driver device structure.
 * @param buf  Pointer to data buffer.
 * @param len  Data buffer length in bytes.
 * @param stop Determines whether STOP condition is sent after data transfer.
 *
 * @return Execution status.
 * @retval I2C_STATUS_DONE  Success.
 * @retval I2C_STATUS_ERROR I2C error.
 * @retval I2C_STATUS_ARBL  I2C arbitration lost error.
 * @retval I2C_STATUS_NACK  Slave no-acknowledge.
 */
i2c_status_t lpi2c_send(void *const hdl, void *const buf, const unsigned int len, const unsigned int stop)
{
    const lpi2c_dev_t *const dev = hdl;
    i2c_status_t status;
    uint8_t max_retries = dev->max_retries;

    if (!len || !buf) {
        return I2C_STATUS_ERROR;
    }
    do {
        /* Determine interrupt mode or polling mode */
        if (dev->int_mode) {
            status = lpi2c_send_int(hdl, buf, len, stop);
        } else {
            status = lpi2c_send_noint(hdl, buf, len, stop);
        }
        if ((status == I2C_STATUS_DONE) || (status & I2C_STATUS_ARBL)) {
            /* Exit immediately if done or arbitration is lost */
            break;
        }
        if (max_retries != 0) {
            /* Wait some time then repeat */
            delay(10);
        }
        /* Repeat transfer if max_retries is non zero value. Usable if NACK is expected during a communication. */
    } while (max_retries--);
    return status;
}
