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
 * Private function. Prints and returns I2C flags.
 *
 * @param dev Pointer to I2C driver device structure.
 * @param msr MSR register content.
 *
 * @return Execution status.
 */
i2c_status_t lpi2c_flags2status(const lpi2c_dev_t *const dev, const uint32_t msr)
{
    i2c_status_t status = I2C_STATUS_DONE;

    /* Internal error , pin low timeout */
    if (msr & LPI2C_MSR_PLTF_MASK) {
        status = I2C_STATUS_ERROR;
        _i2c_error("lpi2c status PLTF - pin low timeout.");
    }
    /* This is mostly internal error, FIFO error */
    if (msr & LPI2C_MSR_FEF_MASK) {
        status = I2C_STATUS_ERROR;
        _i2c_error("lpi2c status FEF - FIFO error.");
    }
    /* NACK overwrites previous errors, because
     * this error is known for I2C library */
    if (msr & LPI2C_MSR_NDF_MASK) {
        status = I2C_STATUS_NACK;
        _i2c_error("lpi2c status NDF - NACK detected!");
    }
    /* Arbitration lost overwrites previous internal errors, because
     * this error is known for I2C library */
    if (msr & LPI2C_MSR_ALF_MASK) {
        status = I2C_STATUS_ARBL;
        _i2c_error("lpi2c status ALF - Arbitration lost!");
    }

    return status;
}

/**
 * Private function. Clears I2C status flags.
 * Used by polling mode only.
 *
 * @param dev Pointer to I2C driver device structure.
 *
 * @return Execution status.
 */
i2c_status_t lpi2c_clear_flags(lpi2c_dev_t *dev)
{
    i2c_status_t status = I2C_STATUS_DONE;
    const uint32_t msr = dev->regbase->msr;

    if (msr & (LPI2C_MSR_FEF_MASK | LPI2C_MSR_NDF_MASK | LPI2C_MSR_ALF_MASK |
                             LPI2C_MSR_PLTF_MASK)) {

        status = lpi2c_flags2status(dev, msr);
        /* Reset FIFOs */
        dev->regbase->mcr |= (LPI2C_MCR_RRF_MASK | LPI2C_MCR_RTF_MASK);
        /* If NACK detected check STOP */
        if (msr & LPI2C_MSR_NDF_MASK) {
            /* Force STOP if not sent automatically */
            lpi2c_force_stop(dev);
        }
        /* Clear all flags */
        dev->regbase->msr = msr;
    }
    if (msr & LPI2C_MSR_SDF_MASK) {
        /* Clear stop detect W1C */
        dev->regbase->msr = LPI2C_MSR_SDF_MASK;
    }
    if (msr & LPI2C_MSR_EPF_MASK) {
        /* Clear end of packet W1C */
        dev->regbase->msr = LPI2C_MSR_EPF_MASK;
    }
    return status;
}
/**
 * Private function. Resets I2C peripheral.
 *
 * @param dev Pointer to I2C driver device structure.
 */
void lpi2c_reset(lpi2c_dev_t *dev)
{
    dev->regbase->mcr = (LPI2C_MCR_RST_MASK | LPI2C_MCR_RRF_MASK | LPI2C_MCR_RTF_MASK);
    nanospin_ns(100);
    dev->regbase->mcr = 0;
}

/**
 * Private function. Waits while I2C line is busy.
 *
 * @param dev Pointer to I2C driver device structure.
 *
 * @return Execution status.
 * @retval I2C_STATUS_BUSY Busy timeout.
 * @retval I2C_STATUS_DONE Success.
 */
inline i2c_status_t lpi2c_wait_busy(const lpi2c_dev_t *const dev)
{
    unsigned timeout = (unsigned)(dev->timeout / 10000);
    /* Check bus busy and master busy flags */
    while ((dev->regbase->msr & (LPI2C_MSR_BBF_MASK | LPI2C_MSR_MBF_MASK)) && timeout) {
        nanospin_ns(10000);
        timeout--;
    }
    if (timeout == 0) {
        _i2c_error("lpi2c busy timedout (%x %x)", dev->regbase->msr, dev->regbase->mfsr);
        return (I2C_STATUS_BUSY);
    }
    return (I2C_STATUS_DONE);
}

/**
 * Private function. Waits while I2C TX FIFO is full.
 * Used by polling mode only.
 *
 * @param dev Pointer to I2C driver device structure.
 *
 * @return Execution status.
 * @retval I2C_STATUS_ERROR Busy timeout.
 * @retval I2C_STATUS_DONE Success.
 */
i2c_status_t lpi2c_wait_tx_fifo(lpi2c_dev_t *const dev)
{
    i2c_status_t status;
    unsigned count = (unsigned)(dev->timeout / 10000);
    while (!lpi2c_get_txfifo_avail(dev) && count) {
        nanospin_ns(10000);
        count--;
    }
    /* Check timeout */
    if (count == 0) {
        _i2c_error("lpi2c wait fifo error");
        status = lpi2c_clear_flags(dev);
        return ((status != I2C_STATUS_DONE) ? status : I2C_STATUS_ERROR);
    }
    return I2C_STATUS_DONE;
}

/**
 * Private function. Writes one byte to TX FIFO.
 *
 * @param dev  Pointer to I2C driver device structure.
 * @param data Byte to send.
 * @param cmd  I2C command.
 */
inline void lpi2c_write_byte(lpi2c_dev_t *dev, const uint8_t data, const lpi2c_cmd_t cmd)
{
    /* Send data to FIFO */
    dev->regbase->mtdr = (uint32_t)(cmd | data);
}

/**
 * Private function. Sends one byte on I2C bus.
 *
 * @param dev  Pointer to I2C driver device structure.
 * @param data Byte to send.
 * @param cmd  I2C command.
 *
 * @return Execution status.
 * @retval I2C_STATUS_ERROR I2C error.
 * @retval I2C_STATUS_DONE  Success.
 */
i2c_status_t lpi2c_send_byte(lpi2c_dev_t *const dev, const uint8_t data, const lpi2c_cmd_t cmd)
{
    i2c_status_t status;
    /* Clear flags */
    status = lpi2c_clear_flags(dev);
    if (status != I2C_STATUS_DONE) {
        return status;
    }
    /* Wait for ready */
    status = lpi2c_wait_tx_fifo(dev);
    if (status != I2C_STATUS_DONE) {
        return status;
    }
    /* Send data to FIFO */
    lpi2c_write_byte(dev, data, cmd);
    return I2C_STATUS_DONE;
}

/**
 * Private function. Sends slave address on I2C bus.
 *
 * @param dev     Pointer to I2C driver device structure.
 * @param addr    Slave device address.
 * @param fmt     Slave device address format.
 * @param dir     Determines read (LPI2C_ADDR_RD) or write (LPI2C_ADDR_WR) on I2C bus.
 *
 * @return Execution status.
 * @retval I2C_STATUS_ERROR I2C error.
 * @retval I2C_STATUS_DONE  Success.
 */
i2c_status_t lpi2c_send_addr(lpi2c_dev_t *dev, const unsigned addr, const i2c_addrfmt_t fmt,  const lpi2c_addr_dir_t dir)
{
    const lpi2c_cmd_t cmd = LPI2C_CMD_START;
    i2c_status_t status = I2C_STATUS_DONE;

    if (dev->int_mode) {
        if (fmt == I2C_ADDRFMT_7BIT) {
            /* Send whole address in one byte */
            lpi2c_write_byte(dev, (uint8_t)((addr << 1) | dir), cmd);
        } else {
            /* Extract address into 2 bytes and send according to I2C bus specification */
            lpi2c_write_byte(dev, (uint8_t)LPI2C_XADDR1(addr), cmd);
            lpi2c_write_byte(dev, (uint8_t)LPI2C_XADDR2(addr), LPI2C_CMD_TX_DATA);
            /* For RD bit set we need re-send first part of address according to I2C bus spec. */
            if (dir == LPI2C_ADDR_RX) {
                lpi2c_write_byte(dev, (uint8_t)(LPI2C_XADDR1(addr) | dir), cmd);
            }
        }
    } else {
        if (dev->stopped) {
            status = lpi2c_wait_busy(dev);
            if (status != I2C_STATUS_DONE) {
                return status;
            }
            dev->stopped = 0;
        }
        if (fmt == I2C_ADDRFMT_7BIT) {
            /* Send whole address in one byte */
            status = lpi2c_send_byte(dev, (uint8_t)((addr << 1) | dir), cmd);
        } else {
            /* Extract address into 2 bytes and send according to I2C bus specification */
            status = lpi2c_send_byte(dev, (uint8_t)LPI2C_XADDR1(addr), cmd);
            status |= lpi2c_send_byte(dev, (uint8_t)LPI2C_XADDR2(addr), LPI2C_CMD_TX_DATA);
            /* For RD bit set we need re-send first part of address according to I2C bus spec. */
            if (dir == LPI2C_ADDR_RX) {
                status |= lpi2c_send_byte(dev, (uint8_t)(LPI2C_XADDR1(addr) | dir), cmd);
            }
        }
    }
    dev->state = LPI2C_STATE_START;
    return status;
}

/**
 * Private function. Sends STOP command on I2C bus.
 * Used by polling mode only.
 *
 * @param dev     Pointer to I2C driver device structure.
 *
 * @return Execution status.
 * @retval I2C_STATUS_ERROR I2C error.
 * @retval I2C_STATUS_DONE  Success.
 */
i2c_status_t lpi2c_stop(lpi2c_dev_t *dev)
{
    i2c_status_t status;

    dev->stopped = 1;
    /* Send stop command */
    if (!(dev->regbase->msr & LPI2C_MSR_SDF_MASK)) {
        /* We can write directly without FIFO check as we keep space for STOP in FIFO everytime */
        lpi2c_write_byte(dev, 0, LPI2C_CMD_STOP);

        unsigned count = (unsigned)(dev->timeout / 10000);
        while ((dev->regbase->mfsr & LPI2C_MFSR_TXCOUNT_MASK) || (count)) {
            /* Check STOP detect and errors except the NDF (NACK) otherwise we dont wait for STOP detect. */
            if (dev->regbase->msr & (LPI2C_MSR_SDF_MASK |
                 LPI2C_MSR_ALF_MASK | LPI2C_MSR_FEF_MASK)) {
                break;
            }
            nanospin_ns(10000);
            count--;
        }
        /* Check timout */
        if (!(dev->regbase->msr & LPI2C_MSR_SDF_MASK)) {
            status = lpi2c_clear_flags(dev);
            return ((status != I2C_STATUS_DONE) ? status : I2C_STATUS_ERROR);
        }
    }
    /* Clear I2C flags */
    status = lpi2c_clear_flags(dev);
    return status;
}

/**
 * Get number of available entries in TX FIFO
 *
 * @param dev Pointer to I2C driver device structure.
 *
 * @return    Number of free entries in TX FIFO.
 */
uint32_t lpi2c_get_txfifo_avail(lpi2c_dev_t *const dev)
{
    /* Get number of free bytes in the FIFO, keep at least 1 byte free */
    const uint32_t avail = dev->txfifo - ((dev->txfifo < 8u) ? 1u : 4u) - (dev->regbase->mfsr & LPI2C_MFSR_TXCOUNT_MASK);
    return ((avail > dev->txfifo) ? 0 : avail);
}

/**
 * Forces STOP command during an error detected on BUS.
 *
 * @param dev Pointer to I2C driver device structure.
 *
 */
void lpi2c_force_stop(lpi2c_dev_t *dev)
{
    uint32_t retry = 3;
    /* Wait up to 3 bytes to check whether STOP flag will be set by peripheral */
    while (!(dev->regbase->msr & LPI2C_MSR_SDF_MASK) && retry) {
        lpi2c_wait_byte(dev);
        retry--;
    }
    /* If not set then force it */
    if (!(dev->regbase->msr & LPI2C_MSR_SDF_MASK)) {
        /* Force stop to abort the transfer to recover SCL line (might be low) */
        lpi2c_write_byte(dev, 0, LPI2C_CMD_STOP);
        /* Wait for the stop */
        retry = 3;
        while (!(dev->regbase->msr & LPI2C_MSR_SDF_MASK) && retry) {
            lpi2c_wait_byte(dev);
            retry--;
        }
        /* Clear STOP as we forced it */
        if (dev->regbase->msr & LPI2C_MSR_SDF_MASK) {
            dev->regbase->msr = LPI2C_MSR_SDF_MASK;
        }
    }
}

/**
 * Waits for a delay equal to time needed to send a byte.
 * @param dev Pointer to I2C driver device structure.
 */
inline void lpi2c_wait_byte(lpi2c_dev_t *const dev)
{
    nanospin_ns(10000000UL/(dev->speed/1000));
}

#ifdef I2C_DRAIN_FIFO
#warning I2C_DRAIN_FIFO feature is enabled
/**
 * Used when STOP is not wanted on bus and Repeated start is expected.
 * Function waits until TX FIFO is completely drained and then checks whether NACK was detected.
 * When clock stretching occurs on last written byte (so FIFO is already empty) it may miss the NACK
 * as the NACK is delayed by clock stretching. Then next call of send or recv will cath this NACK.
 * Due to this limitation this FIFO draining is disabled by default as the next call must be able to detect NACK
 * without issuing any new write to BUS.
 *
 * @param dev Pointer to I2C driver device structure.
 * @return Execution status.
 */
i2c_status_t lpi2c_drain_tx(lpi2c_dev_t *dev)
{
    uint32_t msr;
    uint32_t count = dev->timeout / 10000;
    i2c_status_t status = I2C_STATUS_DONE;

    /* Wait to drain TX FIFO - takes care to slave clock stretching */
    while((dev->regbase->mfsr & LPI2C_MFSR_TXCOUNT_MASK) && (--count) &&
        !(dev->regbase->msr & (LPI2C_MSR_NDF_MASK | LPI2C_MSR_ALF_MASK))) {
        nanospin_ns(10000);
    }
    /* Wait to completely send last byte otherwise we may not catch errors like NACK. */
    if (!(dev->regbase->msr & (LPI2C_MSR_NDF_MASK | LPI2C_MSR_ALF_MASK))) {
        lpi2c_wait_byte(dev);
    }
    /* Check for slave errors */
    msr = dev->regbase->msr;
    if (msr & LPI2C_MSR_NDF_MASK) {
        /* Clear errors and reset peripheral FIFOs */
        dev->regbase->mcr |= (LPI2C_MCR_RRF_MASK | LPI2C_MCR_RTF_MASK);
        /* Force stop to recover */
        lpi2c_force_stop(dev);
        /* Report error */
        status = lpi2c_flags2status(dev, msr | dev->regbase->msr);
        /* Clear status reg W1C */
        dev->regbase->msr = dev->regbase->msr;
    }
    return status;
}
#endif /* I2C_DRAIN_FIFO */

/**
 * LPI2C IRQ handler
 *
 * @param dev Pointer to I2C driver device structure.
 * @return
 */
void process_interrupts(lpi2c_dev_t *const dev)
{
    uint32_t msr;
    uint32_t rd;
    uint32_t max_retries = 10;
    uint32_t count;

    if (dev) {
        /* Check interrupt flags only for enabled interrupts */
        msr = dev->regbase->msr;
        if (msr & dev->regbase->mier) {
            /* Check errors */
            if (msr & (LPI2C_MSR_NDF_MASK | LPI2C_MSR_ALF_MASK | LPI2C_MSR_FEF_MASK)) {
                /* Reported errors are ORed to this variable */
                dev->msr |= msr;
                /* Disable interrupts */
                dev->regbase->mier = 0;
                dev->state = LPI2C_STATE_ERROR;
                /* In case of error do not clear flags otherwise it unblocks bus for sending. Just return to wake up thread. */
                return;
            /* Check stop detect */
            } else if (msr & LPI2C_MSR_SDF_MASK) {
                /* Stop detect flag */
                dev->state = LPI2C_STATE_DONE;
                /* Disable interrupts */
                dev->regbase->mier = 0;
                /* Reset FIFOs */
                dev->regbase->mcr |= (LPI2C_MCR_RRF_MASK | LPI2C_MCR_RTF_MASK);

            /* Check receive flag */
            } else if (msr & LPI2C_MSR_RDF_MASK & dev->regbase->mier) {
                /* Check command buffer and fill the TX FIFO from the buffer
                 * or disable TX interrupt.
                 */
                if (dev->cmdbuf && dev->cmdlen && (dev->cmd_ix < dev->cmdlen)) {
                    count = lpi2c_get_txfifo_avail(dev);
                    while (count-- && (dev->cmd_ix < dev->cmdlen)) {
                        lpi2c_write_byte(dev, dev->cmdbuf[dev->cmd_ix++], LPI2C_CMD_RX_DATA);
                    }
                }
                /* Clear flag by reading RX FIFO, flag is cleared when FIFO is empty.
                 * Loop is limited by max_retries because it can be dangerous to execute infinite loop
                 * in the IRQ handler even if I2C transfers are slow enough.
                 * */
                while ((dev->regbase->msr & LPI2C_MSR_RDF_MASK) && max_retries) {
                    /* Get number of bytes in the FIFO */
                    count = dev->regbase->mfsr >> LPI2C_MFSR_RXCOUNT_SHIFT;
                    /* Receive all data from the FIFO */
                    while (count-- && (dev->rxbytes_read < dev->rxlen)) {
                        /* Read the FIFO */
                        rd = dev->regbase->mrdr;
                        /* Check FIFO empty flag */
                        if (!(rd & LPI2C_MRDR_RXEMPTY_MASK) && dev->rxbuf) {
                            /* Store data into the buffer */
                            *(dev->rxbuf) = (uint8_t)rd;
                            dev->rxbytes_read++;
                            dev->rxbuf++;
                        }
                    }
                    if (dev->rxbytes_read == dev->rxlen) {
                        /* We are done */
                        if (dev->rxstop) {
                            /* Enable stop detect and keep errors enabled */
                            dev->regbase->mier = LPI2C_MIER_SDIE_MASK | LPI2C_MIER_FEIE_MASK | LPI2C_MIER_ALIE_MASK |
                                                 LPI2C_MIER_NDIE_MASK;
                            lpi2c_write_byte(dev, 0, LPI2C_CMD_STOP);
                            dev->state = LPI2C_STATE_STOP_SENT;
                        } else {
                            /* Disable interrupts */
                            dev->regbase->mier = 0;
                            dev->state = LPI2C_STATE_DONE;
                        }
                        /* Break the loop and finish */
                        break;
                    } else {
                        /* We are not done so reconfigure RX FIFO watermark */
                        /* Use rd as temporary var */
                        rd = dev->rxlen - dev->rxbytes_read;
                        if (rd > dev->rxfifo) {
                            /* To FIFO / 2 */
                            dev->regbase->mfcr = (dev->regbase->mfcr & LPI2C_MFCR_TXWATER_MASK) | ((dev->rxfifo / 2 - 1) <<
                                                 LPI2C_MFCR_RXWATER_SHIFT);
                        } else {
                            dev->regbase->mfcr = (dev->regbase->mfcr & LPI2C_MFCR_TXWATER_MASK) | ((rd - 1) <<
                                                 LPI2C_MFCR_RXWATER_SHIFT);
                        }
                    }
                    max_retries--;
                }
                if (dev->state != LPI2C_STATE_DONE) {
                    /* We are not done */
                    dev->regbase->msr = msr;
                    return;
                }

            /* Check TX side */
            } else if (msr & LPI2C_MSR_TDF_MASK & dev->regbase->mier) {
                if ((dev->state  == LPI2C_STATE_WAIT_TX_DONE) || (dev->txbuf == NULL)) {
                    /* Transaction finished */
                    dev->regbase->mier = 0;
                    dev->state = LPI2C_STATE_DONE;
                } else {
                    /* Write task */
                    /* Clear flag by writing data to the TX FIFO.
                     * Loop is limited by max_retries because it can be dangerous to execute infinite loop
                     * in the IRQ handler even if I2C transfers are slow enough.
                     * */
                    while ((dev->regbase->msr & LPI2C_MSR_TDF_MASK) && max_retries) {
                        count = lpi2c_get_txfifo_avail(dev);
                        /* Write data to the FIFO */
                        while (count-- && (dev->txbytes_read < dev->txlen)) {
                            /* Write the FIFO */
                            lpi2c_write_byte(dev, *dev->txbuf, LPI2C_CMD_TX_DATA);
                            dev->txbuf++;
                            dev->txbytes_read++;
                        }
                        if (dev->txbytes_read == dev->txlen) {
                            /* We are done, check whether lpi2c_send() wants STOP to be sent */
                            if (dev->txstop) {
                                /* Enable STOP interrupt and disable TX interrupt. Error interrupts keep enabled */
                                dev->regbase->mier = LPI2C_MIER_SDIE_MASK | LPI2C_MIER_FEIE_MASK | LPI2C_MIER_ALIE_MASK |
                                                     LPI2C_MIER_NDIE_MASK;
                                lpi2c_write_byte(dev, 0, LPI2C_CMD_STOP);
                                dev->state = LPI2C_STATE_STOP_SENT;
                            } else {
                                /* We need to wait to transfer complete otherwise we may lost NACKs sent by slave (if any) */
                                dev->state = LPI2C_STATE_WAIT_TX_DONE;
                            }
                            /* Break the loop and finish */
                            break;
                        }
                        max_retries--;
                    }
                    if (dev->state != LPI2C_STATE_DONE) {
                        /* We are not done */
                        dev->regbase->msr = msr;
                        return;
                    }
                }
            } else {
                /* no operation */
            }
            /* Clear flags and finish */
            dev->regbase->msr = msr;
            return;
        }
    }
    return;
}
