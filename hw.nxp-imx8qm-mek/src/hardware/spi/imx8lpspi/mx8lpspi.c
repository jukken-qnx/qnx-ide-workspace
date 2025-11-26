/*
 * Copyright (c) 2010, 2022-2024, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2017-2018, 2024 NXP.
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

#include <devctl.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <atomic.h>
#include "mx8lpspi.h"
#include <soc/nxp/imx8/common/imx_edma.h>
#include "imx8lpspi_edma.h"

enum opt_index { DMA, DBT, PCSSCK, SCKPCS, PINCFG, SMMU, SAMPLE, TXDMA, RXDMA, END };

/**
 *  @brief             Process board specific options which is set in SPI config file.
 *  @param  spi        SPI driver handle.
 *  @param  options    Board specific options.
 *
 *  @return            EOK --success otherwise fail.
 */
static int process_args(mx8_spi_t *spi, char *options)
{
    char       *value;
    char       *cp;
    int        opt = 0;
    const char *c;
    uint32_t   val;

    char *mx8spi_opts[] = {
        [DMA]    = "dma",          /* DMA Mode */
        [DBT]    = "dbt",          /* Delay between transfers. In terms of half SPI shift clock.*/
        [PCSSCK] = "pcssck",       /* Delay from the PCS assertion to the first SCK edge. In terms of half SPI shift clock.*/
        [SCKPCS] = "sckpcs",       /* Delay from the last SCK edge to the PCS negation */
        [PINCFG] = "pincfg",       /* Pin configuration */
        [SMMU]   = "smmu",         /* Enable SMMU with DMA transfer. Default(disabled) */
        [SAMPLE] = "sample",       /* Sample bit setting - 0=SCK edge, 1=Delayed SCK edge*/
        [TXDMA]  = "tx_dma",       /* Tx Channel Cfg  */
        [RXDMA]  = "rx_dma",       /* Rx Channel Cfg  */
        [END]    = NULL
    };

    if (options == NULL) {
        spi_slogf(_SLOG_INFO, "%s: No bs args passed in", __func__);
        return EOK;
    }

    while ((options != NULL) && (*options != '\0')) {
        c = options;
        opt = getsubopt(&options, mx8spi_opts, &value);
        if (opt == -1) {
            spi_slogf(_SLOG_ERROR, "%s: Unsupported SPI device driver args: %s", __func__, c);
            return EINVAL;
        }

        switch (opt) {
            case DMA:
                spi->flags |= MX8SPI_FLAGS_DMA;
                break;
            case DBT:
                spi->dbt = (uint32_t)strtoul(value, NULL, 0);
                break;
            case PCSSCK:
                spi->pcssck = (uint32_t)strtoul(value, NULL, 0);
                break;
            case SCKPCS:
                spi->sckpcs = (uint32_t)strtoul(value, NULL, 0);
                break;
            case PINCFG:
                 val = (uint32_t)strtoul(value, NULL, 0);
                 if (val > 3) {
                    spi_slogf(_SLOG_ERROR, "%s: Invalid pincfg value %d (0~3)", __func__, val);
                    return EINVAL;
                 }
                 spi->pincfg = val;
                break;
            case SMMU:
                if ((strncmp(value, "on", 2) == 0) ||
                    (strncmp(value, "1", 1) == 0)) {
                    spi->flags |= MX8SPI_FLAGS_SMMU;
                } else if ((strncmp(value, "off", 3) == 0) ||
                           (strncmp(value, "0", 1) == 0)) {
                    spi->flags &= ~MX8SPI_FLAGS_SMMU;
                } else {
                    /* no operation */
                }
                break;
            case SAMPLE:
                if (strcmp(value, "0") == 0) {
                    spi->sample = 0;
                } else if (strcmp(value, "1") == 0) {
                    spi->sample = 1;
                } else {
                    spi_slogf(_SLOG_ERROR, "%s: Invalid sample option %s (0 or 1)", __func__, value);
                    return EINVAL;
                }
                break;
            case TXDMA:
                cp = strsep(&value, ":");
                spi->txedma_vect.edmanum = (uint32_t)strtoul(cp, NULL, 0);
                cp = strsep(&value, ":");
                spi->txedma_vect.channelnum = (uint32_t)strtoul(cp, NULL, 0);
                cp = strsep(&value, ":");
                spi->txedma_vect.irqnum = (uint32_t)strtoul(cp, NULL, 0);
                spi->dma.tx_dreq = imx8lpspi_edma_define_request(spi->txedma_vect.edmanum, spi->txedma_vect.channelnum, spi->txedma_vect.irqnum);
                break;
            case RXDMA:
                cp = strsep(&value, ":");
                spi->rxedma_vect.edmanum = (uint32_t)strtoul(cp, NULL, 0);
                cp = strsep(&value, ":");
                spi->rxedma_vect.channelnum = (uint32_t)strtoul(cp, NULL, 0);
                cp = strsep(&value, ":");
                spi->rxedma_vect.irqnum = (uint32_t)strtoul(cp, NULL, 0);
                spi->dma.rx_dreq = imx8lpspi_edma_define_request(spi->rxedma_vect.edmanum, spi->rxedma_vect.channelnum, spi->rxedma_vect.irqnum);
                break;
            default:
                return EINVAL;
        }
    }

    if (spi->flags & MX8SPI_FLAGS_DMA) {
         if (spi->flags & MX8SPI_FLAGS_SMMU) {
            spi_slogf(_SLOG_INFO, "%s: DMA is enabled. SMMU ON", __func__);
         } else {
            spi_slogf(_SLOG_INFO, "%s: DMA is enabled. SMMU OFF", __func__);
         }
    } else {
        if (spi->flags & MX8SPI_FLAGS_SMMU) {
            spi_slogf(_SLOG_ERROR, "%s: SMMU is not supported in non-DMA mode, continuing in non-SMMU mode.", __func__);
            spi->flags &= ~MX8SPI_FLAGS_SMMU;
        }
    }
    return EOK;
}

/**
 * @brief       Reset and disable spi device.
 * @param spi   SPI driver handle.
 *
 * return       void.
 */
void mx8lpspi_reset(const mx8_spi_t *const spi)
{
    uint32_t cr = 0;

    /* Reset all internal logic and registers, except the Control Register. Remains set until cleared by software.*/
    cr = in32(spi->vbase + IMX_LPSPI_CR);
    cr |= IMX_LPSPI_CR_RST_MASK;
    out32(spi->vbase + IMX_LPSPI_CR, cr);

    /* Software reset doesn't reset the CR, so manual reset the FIFOs */
    cr = in32(spi->vbase + IMX_LPSPI_CR);
    cr |= (IMX_LPSPI_CR_RRF_MASK | IMX_LPSPI_CR_RTF_MASK);
    out32(spi->vbase + IMX_LPSPI_CR, cr);

    /* Master logic is not reset and module is disabled.*/
    out32(spi->vbase + IMX_LPSPI_CR, 0);
}

/**
 * Register dump. For debug purposes only.
 *
 * @param   base Register bases address.
 * @param   func Pointer to the function.
 * @param   line Line of the code.
 *
 * return   void
 */
void mx8lpspi_reg_dump(const uintptr_t base, const char *const func, const int line)
{
    spi_slogf(_SLOG_INFO, "SPI reg. dump start - %s: line %d", func, line);
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_VERID: 0x%X", in32(base + IMX_LPSPI_VERID));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_PARAM: 0x%X", in32(base + IMX_LPSPI_PARAM));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_CR: 0x%X", in32(base + IMX_LPSPI_CR));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_SR: 0x%X", in32(base + IMX_LPSPI_SR));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_IER: 0x%X", in32(base + IMX_LPSPI_IER));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_DER: 0x%X", in32(base + IMX_LPSPI_DER));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_CFGR0: 0x%X", in32(base + IMX_LPSPI_CFGR0));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_CFGR1: 0x%X", in32(base + IMX_LPSPI_CFGR1));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_DMR0: 0x%X", in32(base + IMX_LPSPI_DMR0));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_DMR1: 0x%X", in32(base + IMX_LPSPI_DMR1));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_CCR: 0x%X", in32(base + IMX_LPSPI_CCR));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_FCR: 0x%X", in32(base + IMX_LPSPI_FCR));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_FSR: 0x%X", in32(base + IMX_LPSPI_FSR));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_TCR: 0x%X", in32(base + IMX_LPSPI_TCR));
    spi_slogf(_SLOG_INFO, "IMX_LPSPI_RSR: 0x%X", in32(base + IMX_LPSPI_RSR));
    spi_slogf(_SLOG_INFO, "SPI reg. dump end - %s: line %d", func, line);
}

/**
 * @brief             Configure SPI communication parameters
 * @param  spi        SPI driver handle.
 * @param  sid        Slave device idex.
 * @param  watermark  Watermark level to be used
 * @return            void.
 */
void mx8lpspi_setup_master(const mx8_spi_t *const spi, const  uint32_t sid, const uint32_t watermark)
{
    uint32_t  cr;  /* CR register */
    uint32_t  sample_bit;           /* SAMPLE bit in CFGR1 setting */
    const uintptr_t base = spi->vbase;    /* Peripheral Base address */
    const spi_ctrl_t *const spi_ctrl = spi->spi_ctrl;
    const mx8_dev_params_t *const dev_params = get_dev_params((uint32_t)spi->bus_node->busno, sid);

    /* Disable all interrupts */
    out32(base + IMX_LPSPI_IER, 0x0);

    /* Reset FIFOs */
    cr = in32(base + IMX_LPSPI_CR);
    cr |= (IMX_LPSPI_CR_RRF_MASK | IMX_LPSPI_CR_RTF_MASK);
    out32(base + IMX_LPSPI_CR, cr);

    /* Setup SPI clock, DBT, PCSSCK, SCKPCS */
    out32(base + IMX_LPSPI_CCR, dev_params->ccr);

    /* Setup HREQ */
    out32(base + IMX_LPSPI_CFGR0, dev_params->cfgr0);

    /* Setup FIFO watermarks */
    out32(base + IMX_LPSPI_FCR, ((watermark + 1) | (watermark << IMX_LPSPI_FCR_RXWATER_SHIFT)));

    /* CSPOL, Master, PINCFG, SAMPLE - (Sampling on delayed edge.
     * Without SAMPLE bit set sampling on higher frequencies is not OK.
     * For lower frequencies it works too. So enabled always.) */
    if (spi->sample == 0) {
        sample_bit = 0x0U;
    } else {
        sample_bit = IMX_LPSPI_CFGR1_SAMPLE_MASK;
    }
    out32(base + IMX_LPSPI_CFGR1, dev_params->cfgr1 | IMX_LPSPI_CFGR1_MASTER_MASK | sample_bit |
                                  (spi->pincfg << IMX_LPSPI_CFGR1_PINCFG_SHIFT));

    /* Enable SPI module */
    out32(base + IMX_LPSPI_CR, IMX_LPSPI_CR_MEN_MASK);

    /* Setup CPOL, CPHA, MSB/LSB, PCS, FRAMESZ */
    out32(base + IMX_LPSPI_TCR, dev_params->tcr | IMX_LPSPI_TCR_CONT_MASK);

    if (spi_ctrl->global.verbosity > 3) {
        mx8lpspi_reg_dump(base, __func__, __LINE__);
    }

    /* TCR is also part of the FIFO, so wait for TCR write */
    while ((in32(base + IMX_LPSPI_FSR) & IMX_LPSPI_FSR_TXCOUNT_MASK) != 0);

    /* Clean up the RXFIFO */
    while ((in32(base + IMX_LPSPI_FSR) & IMX_LPSPI_FSR_RXCOUNT_MASK)) {
        in32(base + IMX_LPSPI_RDR);
    }
}

/**
 *  @brief             Initialize SPI controller and devices.
 *  @param  spi        SPI driver handle.
 *
 *  @return            EOK --success otherwise fail.
 */
static int init_device(mx8_spi_t *spi)
{
    int       status = EOK;
    uintptr_t base;
    uint32_t  rxfifo = 0, txfifo = 0;
    spi_bus_t *const bus = spi->bus_node;
    spi_dev_t *spi_dev = bus->devlist;

    /* Map in SPI registers */
    base = mmap_device_io(IMX_LPSPI_SIZE, spi->pbase);
    if (base == (uintptr_t)MAP_FAILED) {
        spi_slogf(_SLOG_ERROR, "%s: Failed to map SPI registers(%s)", __func__, strerror(errno));
        return errno;
    }
    spi->vbase = base;

    /* Get SPI FIFO size */
    rxfifo = 1u << ((in32(base + IMX_LPSPI_PARAM) & IMX_LPSPI_PARAM_RXFIFO_MASK) >> IMX_LPSPI_PARAM_RXFIFO_SHIFT);
    txfifo = 1u << ((in32(base + IMX_LPSPI_PARAM) & IMX_LPSPI_PARAM_TXFIFO_MASK) >> IMX_LPSPI_PARAM_TXFIFO_SHIFT);
    spi->fifo_size = min(rxfifo, txfifo);

    /* Reset SPI */
    mx8lpspi_reset(spi);

    /*
     * Initial device configuration with defaults from config file
     */
    while (spi_dev != NULL) {
        status = mx8lpspi_cfg(spi, spi_dev);
        if (status != EOK) {
            spi_slogf(_SLOG_ERROR, "%s: mx8lpspi_cfg failed", __func__);
            return status;
        }
        spi_dev = spi_dev->next;
    }

    /* Attach SPI interrupt */
    status = mx8lpspi_attach_intr(spi);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: mx8spi_attach_intr failed", __func__);
        goto fail0;
    }

    /* DMA mode enabled */
    if (spi->flags & MX8SPI_FLAGS_DMA) {
        status = mx8lpspi_init_dma(spi);
        if (status != EOK) {
            goto fail1;
        }
        bus->funcs->dma_xfer = mx8lpspi_dmaxfer;
        bus->funcs->dma_allocbuf = mx8lpspi_dma_allocbuf;
        bus->funcs->dma_freebuf = mx8lpspi_dma_freebuf;
    }
    return EOK;

fail1:
    InterruptDetach(spi->iid);

fail0:
    munmap_device_io(spi->vbase, IMX_LPSPI_SIZE);
    return status;
}

/**
 *  @brief             SPI initialization.
 *  @param  bus        The SPI bus structure.
 *
 *  @return            EOK --success otherwise fail.
 */
int spi_init(spi_bus_t *bus)
{
    mx8_spi_t *spi = NULL;
    int       status = EOK;

    spi = calloc(1, sizeof(mx8_spi_t));
    if (spi == NULL) {
        spi_slogf(_SLOG_ERROR, "%s: Failed to alloc mem for mx8_spi_t spi", __func__);
        return ENOMEM;
    }

    /* Save spi_ctrl to driver structure */
    spi->spi_ctrl = bus->spi_ctrl;
    spi->bus_node = bus;

    /* Get other SPI driver functions */
    bus->funcs->spi_fini = mx8lpspi_fini;
    bus->funcs->drvinfo  = mx8lpspi_drvinfo;
    bus->funcs->devinfo = mx8lpspi_devinfo;
    bus->funcs->setcfg = mx8lpspi_setcfg;
    bus->funcs->xfer  = mx8lpspi_xfer;

    /* Get controller parameters */
    spi->pbase = bus->pbase;
    spi->irq = bus->irq;
    spi->input_clk = bus->input_clk;

    spi->iid = -1;
    spi->dma.tx_dreq = IMX_DMA_REQ_NONE;
    spi->dma.rx_dreq = IMX_DMA_REQ_NONE;

    /* Process args, override the defaults */
    if (bus->bs) {
        status = process_args(spi, bus->bs);
        if (status != EOK) {
            spi_slogf(_SLOG_ERROR, "%s: process_args failed", __func__);
            goto fail0;
        }
    }

    /* Init SPI device */
    status = init_device(spi);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: init_device failed: %s",
                                        __func__, strerror(status));
        goto fail0;
    }

    /*
     * Create SPI chip select devices
     */
    status = spi_create_devs(bus->devlist);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: spi_create_devs for %s failed",
                                            __func__, bus->devlist->devinfo.name);
        goto fail1;
    }

    /* Save driver structure to drvhdl */
    bus->drvhdl = spi;

    return EOK;

fail1:
    if (spi->flags & MX8SPI_FLAGS_DMA) {
        mx8lpspi_fini_dma(spi);
    }

    munmap_device_io(spi->vbase, IMX_LPSPI_SIZE);
    if (spi->iid != -1) {
        InterruptDetach(spi->iid);
    }
fail0:
    free(spi);

    return status;
}
