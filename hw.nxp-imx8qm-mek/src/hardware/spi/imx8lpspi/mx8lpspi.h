/*
 * Copyright (c) 2010, 2022-2024, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2017, 2024 NXP.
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

#ifndef MX8LPSPI_H_
#define MX8LPSPI_H_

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
#include <hw/dma.h>
#include <sys/slogcodes.h>
#include <hw/io-spi.h>
#include <soc/nxp/imx8/common/imx_lpspi.h>
#include <smmu.h>


#ifndef IMX_LPSPI_SIZE
#define IMX_LPSPI_SIZE                0x10000
#endif

#ifndef IMX_LPSPI0_BASE
#define IMX_LPSPI0_BASE               0x5A000000
#endif

#ifndef IMX_LPSPI0_IRQ
#define IMX_LPSPI0_IRQ                248
#endif

#define IMX_LPSPI0_CLK                66500000

#define ARRAY_SIZE(array) (sizeof(array)/sizeof((array)[0]))

/* Number of bus ports */
#define IMX_SPI_NUM_OF_BUSES          8
/* Number of CS devices */
#define IMX_SPI_NUM_OF_DEVS           4
#define IMX_MAX_SSID                  (IMX_SPI_NUM_OF_DEVS - 1)
#define IMX_MAX_BUSID                 (IMX_SPI_NUM_OF_BUSES - 1)
/* Pulse priority */
#define IMX_SPI_PRIORITY              21
/* SPI interrupt */
#define IMX_SPI_EVENT                 1
/* SPI RX DMA */
#define IMX_SPI_RX_DMA_EVENT          2
/* SPI TX DMA */
#define IMX_SPI_TX_DMA_EVENT          3
/* DMA internal buffer size */
#define IMX_SPI_DRV_DMA_BUF_SIZE      4

/* SPI word length */
#define NBYTES_1                      1
#define NBYTES_2                      2
#define NBYTES_4                      4

/* SPI EDMA water-mark value (TX is +1)*/
#define IMX_SPI_EDMA_FIFO_WATERMARK   0
/* SPI SLAVE water-mark values */
#define IMX_SPI_SLAVE_RX_FIFO_WTMK    0
#define IMX_SPI_SLAVE_TX_FIFO_WTMK    60
/* SPI slave, number of DMA buffer fragments */
#define IMX_SPI_SLAVE_DMA_BUF_FRGS    8

typedef struct {
    dma_functions_t dma_funcs;
    struct smmu_object *smmu_obj;
    uint32_t        rx_dreq;        /* RX DMA DREQ number */
    uint32_t        tx_dreq;        /* TX DMA DREQ number */
    int             rx_coid;
    int             tx_coid;
    int             chid;
    unsigned        dma_flags;
    void            *rx_ch_handle;
    void            *tx_ch_handle;
} mx8_dma_t;

/* device specific parameters */
typedef struct {
    uint32_t        ccr;            /* Clock configuration register */
    uint32_t        cfgr0;          /* Configuration register0 */
    uint32_t        cfgr1;          /* Configuration register1 */
    uint32_t        tcr;            /* Transmit command register */
} mx8_dev_params_t;

/* EDMA vector structure - for details see: arm/imx/imx_edma_requests.h file */
typedef struct {
    uint32_t        edmanum;            /**< EDMA number */
    uint32_t        channelnum;         /**< EDMA channel number */
    uint32_t        irqnum;             /**< EDMA IRQ number */
} imx_edma_vect_t;

/* SPI Low level driver structure */
typedef struct {
    mx8_dma_t        dma;                       /* DMA structure */
    uint64_t         pbase;                     /* Peripheral physical address */
    uintptr_t        vbase;                     /* Peripheral virtual address */
    int              irq;                       /* SPI interrupt HW number */
    int              iid;
    uint64_t         input_clk;                 /* SPI source clock frequency */
    uint32_t         fifo_size;                 /* FIFO size (In size of SPI words) */
    uint32_t         word_len;                  /* SPI word length in bytes */
    uint32_t         dbt;                       /* Delay between transfers defined by user */
    uint32_t         pcssck;                    /* Delay from the PCS assertion to the first SCK edge */
    uint32_t         sckpcs;                    /* Delay from the last SCK edge to the PCS negation */
    uint32_t         pincfg;                    /* Pin configuration */
    uint8_t          sample;                    /* Setting of delayed SCK edge 0=SCK edge, 1=Delayed SCK edge */
    uint32_t         xlen;                      /* Transfer length */
    uint32_t         tlen;                      /* Transmit counter */
    uint32_t         rlen;                      /* Receive counter */
    uint64_t         dtime;                     /* nsec per data, for time out use */
    uint8_t          *pbuf;                     /* Pointer to data in interrupt mode */
    spi_ctrl_t       *spi_ctrl;                 /* The address of spi_ctrl structure */
    spi_bus_t        *bus_node;                 /* The address of bus structure which is passed in by spi_init() */
    uint32_t         flags;
    #define MX8SPI_FLAGS_DMA    (1u << 0)
    #define MX8SPI_FLAGS_SMMU   (1u << 1)
    struct sigevent  spievent;                  /* SPI Interrupt event */
    imx_edma_vect_t  rxedma_vect;               /* Manual RX DMA request vector */
    imx_edma_vect_t  txedma_vect;               /* Manual TX DMA request vector */
} mx8_spi_t;

int spi_init(spi_bus_t *bus);
void mx8lpspi_devinfo(const void *const hdl, const spi_dev_t *const spi_dev, spi_devinfo_t *const info);
void mx8lpspi_drvinfo(const void *const hdl, spi_drvinfo_t *info);
int mx8lpspi_cfg(const mx8_spi_t *const spi, spi_dev_t *spi_dev);
int mx8lpspi_setcfg(const void *const hdl, spi_dev_t *spi_dev, const spi_cfg_t *const cfg);
int mx8lpspi_attach_intr(mx8_spi_t *spi);
void mx8lpspi_reset(const mx8_spi_t *const spi);
void mx8lpspi_fini(void *const hdl);
void mx8lpspi_reg_dump(const uintptr_t base, const char *const func, const int line);
void mx8lpspi_setup_master(const mx8_spi_t *const spi, const uint32_t sid, const uint32_t watermark);
int mx8lpspi_xfer(void *const hdl, spi_dev_t *const spi_dev, uint8_t *const buf, const uint32_t tnbytes, const uint32_t rnbytes);
int mx8lpspi_wait(mx8_spi_t *const spi);
const mx8_dev_params_t *const get_dev_params(const uint32_t busid, const uint32_t ssid);
int mx8lpspi_init_dma(mx8_spi_t *spi);
void mx8lpspi_fini_dma(mx8_spi_t *spi);
int mx8lpspi_dma_allocbuf(void* const hdl, dma_addr_t *const addr, const uint32_t len);
int mx8lpspi_dma_freebuf(void *const hdl, dma_addr_t *const addr);
int mx8lpspi_dmaxfer(void *const hdl, spi_dev_t* const spi_dev, dma_addr_t * const addr, const uint32_t tnbytes, const uint32_t rnbytes);

#endif /* MX8LPSPI_H_ */
