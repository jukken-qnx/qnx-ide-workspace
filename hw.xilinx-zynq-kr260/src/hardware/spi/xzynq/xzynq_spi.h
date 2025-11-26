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

#ifndef __XZYNQ_SPI_H_INCLUDED
#define __XZYNQ_SPI_H_INCLUDED

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/neutrino.h>
#include <hw/inout.h>
#include <hw/io-spi.h>
#include <sys/slog.h>
#include <sys/slogcodes.h>

#define XZYNQ_SPI_MAX_BUS                 3
#define XZYNQ_SPI_MAX_DEV                 3
#define XZYNQ_SPI_MAX_BUSID               (XZYNQ_SPI_MAX_BUS - 1)
#define XZYNQ_SPI_MAX_SSID                (XZYNQ_SPI_MAX_DEV - 1)
#define XZYNQ_SPI_CS_DISABLE              0xFF

#define XZYNQ_SPI_REGLEN           0x1000
#define XZYNQ_SPI_RESET_REGLEN     4

// Registers offset
#define XZYNQ_SPI_CR_OFFSET        0x00
#define XZYNQ_SPI_ISR_OFFSET       0x04
#define XZYNQ_SPI_IER_OFFSET       0x08
#define XZYNQ_SPI_IDR_OFFSET       0x0C
#define XZYNQ_SPI_IMR_OFFSET       0x10
#define XZYNQ_SPI_EN_OFFSET        0x14
#define XZYNQ_SPI_DLY_OFFSET       0x18
#define XZYNQ_SPI_TXD_OFFSET       0x1C
#define XZYNQ_SPI_RXD_OFFSET       0x20
#define XZYNQ_SPI_SICR_OFFSET      0x24
#define XZYNQ_SPI_TXWR_OFFSET      0x28
#define XZYNQ_SPI_RXWR_OFFSET      0x2C
#define XZYNQ_SPI_MOD_ID_OFFSET    0xFC

// Configuration register masks
#define XZYNQ_SPI_CR_MODE_SEL      0x00000001
#define XZYNQ_SPI_CR_CLK_POL       0x00000002
#define XZYNQ_SPI_CR_CLK_PH        0x00000004
#define XZYNQ_SPI_CR_BAUD_DIV      0x00000038
#define XZYNQ_SPI_CR_REF_CLK       0x00000100
#define XZYNQ_SPI_CR_PERI_SEL      0x00000200
#define XZYNQ_SPI_CR_CS            0x00003c00
#define XZYNQ_SPI_CR_MAN_CS        0x00004000
#define XZYNQ_SPI_CR_MANSTRT_EN    0x00008000
#define XZYNQ_SPI_CR_MANSTRT       0x00010000
#define XZYNQ_SPI_CR_MFAIL_EN      0x00020000
// Configuration register offsets
#define XZYNQ_SPI_CR_BAUD_DIV_OFFSET      3
#define XZYNQ_SPI_CR_CS_OFFSET            10

// Interrupts register
#define XZYNQ_SPI_IXR_RXOVR        0x01
#define XZYNQ_SPI_IXR_MODF         0x02
#define XZYNQ_SPI_IXR_TXOW         0x04
#define XZYNQ_SPI_IXR_TXFULL       0x08
#define XZYNQ_SPI_IXR_RXNEMPTY     0x10
#define XZYNQ_SPI_IXR_RXFULL       0x20
#define XZYNQ_SPI_IXR_TXUF         0x40
#define XZYNQ_SPI_IXR_ALL          0x7F

// SPI enable register
#define XZYNQ_SPI_ENABLE           0x1

// Delay register
#define XZYNQ_SPI_DLY_INIT_OFFSET    0
#define XZYNQ_SPI_DLY_INIT_MASK      (0xFF << XZYNQ_SPI_DLY_INIT_OFFSET)
#define XZYNQ_SPI_DLY_AFTER_OFFSET   8
#define XZYNQ_SPI_DLY_AFTER_MASK     (0xFF << XZYNQ_SPI_DLY_AFTER_OFFSET)
#define XZYNQ_SPI_DLY_BTWN_OFFSET    16
#define XZYNQ_SPI_DLY_BTWN_MASK      (0xFF << XZYNQ_SPI_DLY_BTWN_OFFSET)
#define XZYNQ_SPI_DLY_D_NSS_OFFSET   24
#define XZYNQ_SPI_DLY_D_NSS_MASK     (0xFF << XZYNQ_SPI_DLY_D_NSS_OFFSET)

typedef struct {
    uint64_t         pbase;                     /* Peripheral physical address */
    uintptr_t        vbase;                     /* Peripheral virtual address */
    int              irq;                       /* SPI interrupt HW number */
    int              iid;                       /* SPI Interrupt ID */
    uint64_t         input_clk;                 /* SPI source clock frequency */
    uint32_t         xlen;                      /* Transfer length */
    uint32_t         tlen;                      /* Transmit counter */
    uint32_t         rlen;                      /* Receive counter */
    uint32_t         dwidth;                    /* Data width in bytes */
    uint32_t         tnbytes;                   /* Full transmit length requested by client */
    uint32_t         rnbytes;                   /* Full receive length requested by client */
    uint64_t         dtime;                     /* nsec per data, for time out use */
    uint8_t          *pbuf;                     /* Pointer to data in interrupt mode */
    spi_ctrl_t       *spi_ctrl;                 /* The address of spi_ctrl structure */
    spi_bus_t        *bus_node;                 /* The address of bus structure which is passed in by spi_init() */
    int              fcs;                       /* Force chip select */
    uint32_t         delay;                     /* Delay in SPI REF clock */
    uint32_t         d_nss;                     /* Delay register[31:24] */
    uint32_t         d_btwn;                    /* Delay register[23:16] */
    uint32_t         d_after;                   /* Delay register[15:08] */
    uint32_t         d_int;                     /* Delay register[07:00] */
    uintptr_t        rst_paddr;                 /* SPI reset register physical address */
    uint32_t         rst_mask;                  /* SPI reset register mask */
} xzynq_spi_t;

/* Function proto */
int xzynq_cfg(const void *const hdl, spi_dev_t *spi_dev);
int xzynq_attach_intr(xzynq_spi_t *dev);
int xzynq_wait(xzynq_spi_t *spi, const uint32_t len);
int process_interrupts(xzynq_spi_t *dev);
int devno_to_ssid(int devno);
void xzynq_spi_start_exchange(xzynq_spi_t *const dev);
void xzynq_spi_reset(xzynq_spi_t const* const dev);

/* Function interface for io-spi */
int spi_init(spi_bus_t *bus);
void xzynq_fini(void *const hdl);
void xzynq_drvinfo(const void *const hdl, spi_drvinfo_t *info);
void xzynq_devinfo(const void *const hdl, const spi_dev_t *const spi_dev, spi_devinfo_t *const info);
int xzynq_setcfg(const void *const hdl, spi_dev_t *spi_dev, const spi_cfg_t *const cfg);
int xzynq_xfer(void *const hdl, spi_dev_t *const spi_dev, uint8_t *const buf, const uint32_t tnbytes, const uint32_t rnbytes);

#endif /* __XZYNQ_SPI_H_INCLUDED */
