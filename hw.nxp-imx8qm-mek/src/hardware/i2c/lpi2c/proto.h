/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018, 2025 NXP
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

#ifndef __PROTO_H_INCLUDED
#define __PROTO_H_INCLUDED

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <atomic.h>
#include <sys/neutrino.h>
#include <sys/mman.h>
#include <hw/inout.h>
#include <hw/i2c.h>
#include <sys/hwinfo.h>
#include <drvr/hwinfo.h>
#include <sys/slog.h>
#include <sys/slogcodes.h>
#include <hw/lpi2c_cmd.h>
#include "lpi2c.h"

#define _i2c_slogf(msg, ...)    \
        (i2c_slogf(dev->verbose, _SLOG_INFO, (msg), ##__VA_ARGS__))
#define _i2c_error(msg, ...)    \
        (i2c_slogf(dev->verbose, _SLOG_ERROR, (msg), ##__VA_ARGS__))
/* Defines permissible error between required and calculated I2C SCL frequency in Hz */
#define LPI2C_SCL_MAX_ERR     1000
/* Defines default input clock frequency in Hz */
#define LPI2C_INPUT_CLOCK     24000000

/** I2C states */
typedef enum _lpi2c_state {
    LPI2C_STATE_STOP_SENT,            /**< LPI2C_STATE_STOP_SENT */
    LPI2C_STATE_ERROR_ON_STOP,        /**< LPI2C_STATE_ERROR_ON_STOP */
    LPI2C_STATE_RECV,                 /**< LPI2C_STATE_RECV */
    LPI2C_STATE_SEND,                 /**< LPI2C_STATE_SEND */
    LPI2C_STATE_START,                /**< LPI2C_STATE_START */
    LPI2C_STATE_DONE,                 /**< LPI2C_STATE_DONE */
    LPI2C_STATE_WAIT_TX_DONE,         /**< LPI2C_STATE_WAIT_TX_DONE */
    LPI2C_STATE_ERROR,                /**< LPI2C_STATE_ERROR */
} lpi2c_state_t;

/** I2C data direction */
typedef enum _lpi2c_addr_dir {
    LPI2C_ADDR_TX = 0,                /**< LPI2C_ADDR_TX */
    LPI2C_ADDR_RX = 1,                /**< LPI2C_ADDR_RX */
} lpi2c_addr_dir_t;

/** I2C driver device structure. */
typedef struct _lpi2c_dev {
    lpi2c_t *regbase;                 /**< Virtual address of I2C peripheral registers mapped by mmap_device_memory() */
    paddr_t physbase;                 /**< Base address of I2C peripheral registers */
    int intr;                         /**< I2C interrupt event number from reference manual */
    int iid;                          /**< Interrupt event ID returned by InterruptAttachEvent() */
    struct sigevent intrevent;        /**< sigevent structure which is delivered when I2C interrupt occurs */
    unsigned slave_addr;              /**< Slave device address */
    i2c_addrfmt_t slave_addr_fmt;     /**< Determines slave address format 7-bit or 10-bit */
    unsigned input_clk;               /**< I2C peripheral input clock frequency in Hz */
    unsigned speed;                   /**< I2C bus speed in Hz */
    unsigned verbose;                 /**< Driver verbose mode */
    int int_mode;                     /**< Driver uses interrupts */
    uint32_t nack;                    /**< Determines if ACK from slave is required or not */
    int stopped;                      /**< Determines if I2C device is in idle state and shall not be busy */
    uint64_t timeout;                 /**< Transaction timeout in ns */
    volatile lpi2c_state_t state;     /**< LPI2C state used by IRQ handler */
    volatile uint32_t msr;            /**< Holds errors reported during last transfer. It is copy of MSR register */
    volatile uint8_t *txbuf;          /**< Pointer to TX buffer used by IRQ handler */
    uint32_t txlen;                   /**< TX buffer len used by IRQ handler */
    uint8_t txstop;                   /**< TX stop flag. Used by IRQ handler. If set IRQ handler will generate stop on end of packet */
    volatile uint32_t txbytes_read;   /**< TX bytes read from buffer. Used by IRQ handler */
    uint8_t txfifo;                   /**< TX FIFO size. */
    volatile uint8_t *rxbuf;          /**< Pointer to RX buffer used by IRQ handler */
    uint32_t rxlen;                   /**< RX buffer len used by IRQ handler */
    uint8_t rxstop;                   /**< RX stop flag. Used by IRQ handler. If set IRQ handler will generate stop on end of packet */
    volatile uint32_t rxbytes_read;   /**< RX bytes read from RX FIFO. Used by IRQ handler */
    uint8_t rxfifo;                   /**< RX FIFO size. */
    uint8_t max_retries;              /**< Max retry count when NACK is detected. */
    volatile uint8_t *cmdbuf;         /**< Command buffer for receive interrupt */
    volatile uint32_t cmdlen;         /**< Command buffer len */
    volatile uint32_t cmd_ix;         /**< Command buffer index */
} lpi2c_dev_t;

#define LPI2C_REVMAJOR(rev)      (((rev) >> 8) & 0xff)
#define LPI2C_REVMINOR(rev)      ((rev) & 0xff)

void *lpi2c_init(const int argc, char *argv[]);
void lpi2c_fini(void *const hdl);
int lpi2c_options(lpi2c_dev_t *dev, const int argc, char *argv[]);
int lpi2c_set_slave_addr(void *const hdl, unsigned int addr, const i2c_addrfmt_t fmt);
int lpi2c_set_bus_speed(void *hdl, const unsigned int speed, unsigned int *ospeed);
int lpi2c_version_info(i2c_libversion_t *version);
int lpi2c_driver_info(void *const hdl, i2c_driver_info_t *info);
i2c_status_t lpi2c_recv(void *hdl, void *buf, unsigned int len, unsigned int stop);
i2c_status_t lpi2c_send(void *const hdl, void *const buf, const unsigned int len, const unsigned int stop);
i2c_status_t lpi2c_send_addr(lpi2c_dev_t *dev, const unsigned addr, const i2c_addrfmt_t fmt, const lpi2c_addr_dir_t dir);
i2c_status_t lpi2c_send_byte(lpi2c_dev_t *const dev, const uint8_t data, const lpi2c_cmd_t cmd);
void lpi2c_reset(lpi2c_dev_t *dev);
i2c_status_t lpi2c_wait_busy(const lpi2c_dev_t *const dev);
i2c_status_t lpi2c_wait_tx_fifo(lpi2c_dev_t *const dev);
i2c_status_t lpi2c_stop(lpi2c_dev_t *dev);
i2c_status_t lpi2c_clear_flags(lpi2c_dev_t *dev);
int lpi2c_ctl(void *hdl, int cmd, void *msg, int msglen, int *nbytes, int *info);
i2c_status_t lpi2c_flags2status(const lpi2c_dev_t *const dev, const uint32_t msr);
void lpi2c_write_byte(lpi2c_dev_t *dev, const uint8_t data, const lpi2c_cmd_t cmd);
uint32_t lpi2c_get_txfifo_avail(lpi2c_dev_t *const dev);
void lpi2c_force_stop(lpi2c_dev_t *dev);
void lpi2c_wait_byte(lpi2c_dev_t *const dev);
void process_interrupts(lpi2c_dev_t *const dev);
#ifdef I2C_DRAIN_FIFO
    i2c_status_t lpi2c_drain_tx(lpi2c_dev_t *dev);
#endif /* I2C_DRAIN_FIFO */
#endif
