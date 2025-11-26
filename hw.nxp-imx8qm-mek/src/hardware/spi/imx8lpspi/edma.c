/*
 * Copyright (c) 2017, 2022-2024, BlackBerry Limited.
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

#include <fcntl.h>
#include <sys/mman.h>
#include <soc/nxp/imx8/common/imx_edma.h>
#include <soc/nxp/imx8/common/imx_edma_requests.h>
#include "mx8lpspi.h"
#include "smmu.h"

/**
 * @file       imx8lpsi/edma.c
 * @addtogroup spi
 * @{
 */

typedef struct {
    uint32_t        tx_req;
    uint32_t        rx_req;
} mx8_dma_reqs_t;

static volatile uint8_t smmu_init_cnts;

/**
 *  @brief             Set up DMA TX and RX transfer.
 *  @param  spi        SPI driver handle.
 *  @param  addr       DMA address pointer.
 *
 *  @return            EOK --success otherwise fail.
 */
static int mx8lpspi_setup_dma(mx8_spi_t* const spi, const dma_addr_t* const addr)
{
    dma_transfer_t   tinfo = { 0 };
    int              status;
    mx8_dma_t* const dma = &spi->dma;
    dma_addr_t       saddr, daddr;

    /* Setup Rx DMA */
    tinfo.src_fragments  = 1;                   /* No buffer fragmentation used */
    tinfo.dst_fragments  = 1;                   /* No buffer fragmentation used */
    tinfo.xfer_unit_size = spi->word_len << 3;  /* data width in bits! */
    tinfo.xfer_bytes     = spi->word_len;           /* SPI word per DMA minor transfer */
    tinfo.src_addrs      = &saddr;
    tinfo.dst_addrs      = &daddr;
    tinfo.src_flags      = DMA_ADDR_FLAG_NO_INCREMENT | DMA_ADDR_FLAG_DEVICE;
    tinfo.dst_flags      = DMA_ADDR_FLAG_MEMORY;

    saddr.paddr          = (off64_t)spi->pbase + IMX_LPSPI_RDR;
    saddr.len            = spi->xlen;           /* Overall buffer size */
    daddr.paddr          = addr->paddr;
    daddr.len            = spi->xlen;           /* Overall buffer size */

    status = dma->dma_funcs.setup_xfer(dma->rx_ch_handle, &tinfo);
    if (status == -1) {
        spi_slogf(_SLOG_ERROR, "%s: DMA RX setup_xfer failed!(%d)", __func__, status);
        return errno;
    }

    status = dma->dma_funcs.xfer_start(dma->rx_ch_handle);
    if (status == -1) {
        spi_slogf(_SLOG_ERROR, "%s: DMA RX start_xfer failed!(%d)", __func__, status);
        return errno;
    }

    /* Setup Tx DMA */
    tinfo.src_fragments  = 1;                       /* No buffer fragmentation used */
    tinfo.dst_fragments  = 1;                       /* No buffer fragmentation used */
    tinfo.xfer_unit_size = spi->word_len << 3;      /* data width in bits! */
    tinfo.xfer_bytes     = spi->word_len;           /* SPI word per DMA minor transfer */
    tinfo.src_addrs      = &saddr;
    tinfo.dst_addrs      = &daddr;
    tinfo.src_flags      = DMA_ADDR_FLAG_MEMORY;
    tinfo.dst_flags      = DMA_ADDR_FLAG_NO_INCREMENT | DMA_ADDR_FLAG_DEVICE;

    saddr.paddr          = addr->paddr;
    saddr.len            = spi->xlen;               /* Overall buffer size */
    daddr.paddr          = (off64_t)spi->pbase + IMX_LPSPI_TDR;
    daddr.len            = spi->xlen;               /* Overall buffer size */

    status = dma->dma_funcs.setup_xfer(dma->tx_ch_handle, &tinfo);
    if (status == -1) {
        dma->dma_funcs.xfer_abort(dma->rx_ch_handle);
        spi_slogf(_SLOG_ERROR, "%s: DMA TX setup_xfer failed!(%d)", __func__, status);
        return errno;
    }

    status = dma->dma_funcs.xfer_start(dma->tx_ch_handle);
    if (status == -1) {
        dma->dma_funcs.xfer_abort(dma->rx_ch_handle);
        spi_slogf(_SLOG_ERROR, "%s: DMA TX start_xfer failed!(%d)", __func__, status);
        return errno;
    }

    return EOK;
}

/**
 *  @brief             DMA channel release and cleanup.
 *  @param  spi        SPI driver handle.
 *
 *  @return            Void.
 */
void mx8lpspi_fini_dma(mx8_spi_t *spi)
{
    mx8_dma_t *const dma = &spi->dma;

    if (dma->rx_ch_handle != NULL) {
        dma->dma_funcs.xfer_abort(dma->rx_ch_handle);
        dma->dma_funcs.channel_release(dma->rx_ch_handle);
    }

    if (dma->tx_ch_handle != NULL) {
        dma->dma_funcs.xfer_abort(dma->tx_ch_handle);
        dma->dma_funcs.channel_release(dma->tx_ch_handle);
    }

    if (dma->dma_funcs.fini != NULL) {
        dma->dma_funcs.fini();
    }

    if (spi->flags & MX8SPI_FLAGS_SMMU) {
        if (dma->smmu_obj != NULL) {
            smmu_obj_destroy(dma->smmu_obj);
        }
        smmu_init_cnts--;
        if (!smmu_init_cnts) {
            smmu_fini();
        }
    }

    if (dma->tx_coid != -1) {
        ConnectDetach(dma->tx_coid);
    }

    if (dma->rx_coid != -1) {
        ConnectDetach(dma->rx_coid);
    }

    if (dma->chid != -1) {
        ChannelDestroy(dma->chid);
    }
}

/**
 *  @brief             DMA initialization and channel attach.
 *  @param  spi        SPI driver handle.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_init_dma(mx8_spi_t *spi)
{
    static const mx8_dma_reqs_t mx8lpspi_dma_requests[IMX_SPI_NUM_OF_BUSES] = {
        {.tx_req = IMX_DMA_REQ_LPSPI0_TX, .rx_req = IMX_DMA_REQ_LPSPI0_RX},
        {.tx_req = IMX_DMA_REQ_LPSPI1_TX, .rx_req = IMX_DMA_REQ_LPSPI1_RX},
        {.tx_req = IMX_DMA_REQ_LPSPI2_TX, .rx_req = IMX_DMA_REQ_LPSPI2_RX},
        {.tx_req = IMX_DMA_REQ_LPSPI3_TX, .rx_req = IMX_DMA_REQ_LPSPI3_RX},
        {.tx_req = 0, .rx_req = 0},
        {.tx_req = 0, .rx_req = 0},
        {.tx_req = 0, .rx_req = 0},
        {.tx_req = 0, .rx_req = 0},
    };
    spi_bus_t *const bus = spi->bus_node;
    mx8_dma_t   *dma = &spi->dma;
    dma_driver_info_t edma_info;
    int status = EOK;
    uint32_t rx_dma_request;
    uint32_t tx_dma_request;
    struct sigevent rx_event, tx_event;


    /* Set defaults */
    dma->dma_flags    = DMA_ATTACH_EVENT_ON_COMPLETE;
    dma->rx_ch_handle = NULL;
    dma->tx_ch_handle = NULL;
    dma->rx_coid      = -1;
    dma->tx_coid      = -1;
    dma->chid         = -1;
    dma->smmu_obj     = NULL;

    dma->chid = ChannelCreate(_NTO_CHF_PRIVATE);

    if (dma->chid == -1) {
        spi_slogf(_SLOG_ERROR, "%s: ChannelCreate error (%s)", __func__, strerror(errno));
        return errno;
    }

    /* RX EDMA pulse initialization */
    dma->rx_coid = ConnectAttach(0, 0, dma->chid, _NTO_SIDE_CHANNEL, 0);
    if (dma->rx_coid == -1) {
        spi_slogf(_SLOG_ERROR, "%s: ConnectAttach(rx ch) error(%s)\n", __func__, strerror(errno));
        status = errno;
        goto fail;
    }
    SIGEV_PULSE_INIT(&rx_event, dma->rx_coid, IMX_SPI_PRIORITY, IMX_SPI_RX_DMA_EVENT, NULL);

    /* TX EDMA pulse initialization */
    dma->tx_coid = ConnectAttach(0, 0, dma->chid, _NTO_SIDE_CHANNEL, 0);
    if (dma->tx_coid == -1) {
        spi_slogf(_SLOG_ERROR, "%s: ConnectAttach(tx ch) error(%s)\n", __func__, strerror(errno));
        status = errno;
        goto fail;
    }
    SIGEV_PULSE_INIT(&tx_event, dma->tx_coid, IMX_SPI_PRIORITY, IMX_SPI_TX_DMA_EVENT, NULL);

    /* Get DMA functions */
    get_dmafuncs(&dma->dma_funcs, (int)sizeof(dma_functions_t));

    dma->dma_funcs.driver_info(&edma_info);

    /* Init DMA */
    if (dma->dma_funcs.init(NULL) == -1) {
        status = errno;
        spi_slogf(_SLOG_ERROR, "%s: DMA init failed!(%s)", __func__, strerror(errno));
        goto fail;
    }

    if (spi->dma.rx_dreq == IMX_DMA_REQ_NONE) {
        rx_dma_request = mx8lpspi_dma_requests[spi->bus_node->busno].rx_req;
    } else {
        rx_dma_request = spi->dma.rx_dreq;
    }

    if (spi->dma.tx_dreq == IMX_DMA_REQ_NONE) {
        tx_dma_request = mx8lpspi_dma_requests[spi->bus_node->busno].tx_req;
    } else {
        tx_dma_request = spi->dma.tx_dreq;
    }


    if (spi->flags & MX8SPI_FLAGS_SMMU) {
        /* Create connection to SMMU and add mappings */
        if (!smmu_init_cnts) {
            if (smmu_init(0) == -1) {
                status = errno;
                spi_slogf(_SLOG_ERROR, "%s: Failed to init SMMU(%s)", __func__, strerror(errno));
                goto fail;
            }
        }
        smmu_init_cnts++;

        dma->smmu_obj = smmu_obj_create(SOCF_NONE);
        if (dma->smmu_obj == NULL) {
            status = errno;
            spi_slogf(_SLOG_ERROR, "%s: Failed to create SMMU object(%s)", __func__, strerror(errno));
            goto fail;
        }

        /* RX EDMA Channel attach */
        dma->rx_ch_handle = dma->dma_funcs.channel_attach_smmu(bus->dma_attach_opts,
                                                              &rx_event,
                                                              &rx_dma_request,
                                                              edma_info.max_priority,
                                                              dma->dma_flags,
                                                              dma->smmu_obj);
        if ( dma->rx_ch_handle == NULL) {
            status = errno;
            spi_slogf(_SLOG_ERROR, "%s: Failed to attach rx dma channel!(%s)", __func__, strerror(errno));
            goto fail;
        }

        /* Tx EDMA Channel attach */
        dma->tx_ch_handle = dma->dma_funcs.channel_attach_smmu(bus->dma_attach_opts,
                                                              &tx_event,
                                                              &tx_dma_request,
                                                              edma_info.max_priority,
                                                              dma->dma_flags,
                                                              dma->smmu_obj);
        if (dma->tx_ch_handle == NULL) {
            status = errno;
            spi_slogf(_SLOG_ERROR, "%s: Failed to attach tx dma channel!(%s)", __func__, strerror(errno));
            goto fail;
        }

    } else {
        /* Attach DMA RX channel */
        dma->rx_ch_handle = dma->dma_funcs.channel_attach(bus->dma_attach_opts,
                                                          &rx_event,
                                                          &rx_dma_request,
                                                          edma_info.max_priority,
                                                          dma->dma_flags);
        if (dma->rx_ch_handle == NULL) {
            status = errno;
            spi_slogf(_SLOG_ERROR, "%s: Failed to attach rx dma channel!(%s)",
                                                        __func__, strerror(errno));
            goto fail;
        }

        /* Attach DMA TX channel */
        dma->tx_ch_handle = dma->dma_funcs.channel_attach(bus->dma_attach_opts,
                                                          &tx_event,
                                                          &tx_dma_request,
                                                          edma_info.max_priority,
                                                          dma->dma_flags);
        if (dma->tx_ch_handle == NULL) {
            status = errno;
            spi_slogf(_SLOG_ERROR, "%s: Failed to attach tx dma channel!(%s)",
                                                        __func__, strerror(errno));
            goto fail;
        }
    }

    return EOK;

fail:
    mx8lpspi_fini_dma(spi);
    errno = status;
    return errno;
}

/**
 *  @brief             Allocate DMA buffer.
 *  @param  hdl        SPI driver handle.
 *  @param  addr       DMA address pointer.
 *  @param  len        DMA buffer size.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_dma_allocbuf(void* const hdl, dma_addr_t *const addr, const uint32_t len)
{
    const mx8_spi_t* const spi = hdl;
    const mx8_dma_t* const dma = &spi->dma;

    if (len <= 0) {
        spi_slogf(_SLOG_ERROR, "%s: invalid length: %d", __func__, len);
        return EINVAL;
    }

    /* Allocate DMA buffer */
    const int status = dma->dma_funcs.alloc_buffer(dma->rx_ch_handle, addr, len, DMA_BUF_FLAG_NOCACHE);
    if (status == -1) {
        spi_slogf(_SLOG_ERROR, "%s: DMA alloc_buffer failed!", __func__);
        return errno;
    }

    return EOK;
}

/**
 *  @brief             Free DMA buffer.
 *  @param  hdl        SPI driver handle.
 *  @param  addr       DMA address pointer.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_dma_freebuf(void *const hdl, dma_addr_t *const addr)
{
    mx8_spi_t *spi = hdl;
    mx8_dma_t *const dma = &spi->dma;

    if (dma->rx_ch_handle == NULL) {
        return EINVAL;
    }

    dma->dma_funcs.xfer_abort(dma->rx_ch_handle);
    dma->dma_funcs.xfer_abort(dma->tx_ch_handle);
    dma->dma_funcs.free_buffer(dma->rx_ch_handle, addr);

    return EOK;
}

/**
 * @brief              Wait for DMA exchange to finish.
 * @param spi          SPI driver handle.
 *
 * @return             EOK --success otherwise fail.
 */
static int mx8lpspi_dma_wait(const mx8_spi_t *const spi)
{
    const mx8_dma_t *const dma = &spi->dma;
    const uintptr_t        base = spi->vbase;
    struct _pulse          pulse;
    uint64_t               to;
    int                    status = EOK;
    bool                   received_rx_event = false;
    bool                   received_tx_event = false;

    to = spi->dtime * 50ull;   /* timeout in ns. 50 times for time out */

    while (1) {
        TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, NULL, &to, NULL);

        if (MsgReceivePulse(dma->chid, &pulse, sizeof(pulse), NULL) == -1) {
            spi_slogf(_SLOG_ERROR, "%s: error(%s)",
                                        __func__,strerror(errno));
            status = errno;
            dma->dma_funcs.xfer_abort(dma->rx_ch_handle);
            dma->dma_funcs.xfer_abort(dma->tx_ch_handle);
            /* Disable DMA request */
            out32(base + IMX_LPSPI_DER, 0);
            spi_slogf(_SLOG_ERROR, "%s: DMA XFER failed!!! Disable DMA Request(%s)", __func__, strerror(status));
            return status;
        }
        if (pulse.code == IMX_SPI_TX_DMA_EVENT) {
            /* Check DMA transfer status */
            if (dma->dma_funcs.xfer_complete(dma->tx_ch_handle) == -1) {
                spi_slogf(_SLOG_ERROR, "%s: DMA Tx Transfer failed!!!(%s)", __func__, strerror(status));
                return errno;
            }
            uint32_t tcr, der;
            /* Disable TX DMA request */
            der = in32(base + IMX_LPSPI_DER);
            der &= ~IMX_LPSPI_DER_TDDE_MASK;
            out32(base + IMX_LPSPI_DER, der);
            /* Toggle the CS line if all data is sent. */
            tcr = in32(base + IMX_LPSPI_TCR);
            tcr &= ~(IMX_LPSPI_TCR_CONTC_MASK | IMX_LPSPI_TCR_CONT_MASK);
            out32(base + IMX_LPSPI_TCR, tcr);
            received_tx_event = true;
        }
        if (pulse.code == IMX_SPI_RX_DMA_EVENT) {
            /* Check DMA transfer status */
            if (dma->dma_funcs.xfer_complete(dma->rx_ch_handle) == -1) {
                spi_slogf(_SLOG_ERROR, "%s: DMA Rx Transfer failed!!!(%s)", __func__, strerror(status));
                return errno;
            }
            received_rx_event = true;
        }

        /* The Tx and Rx DMA events occur very closely together and it has been observed
         * that sometimes the Rx event is received before the Tx event */
        if (received_rx_event && received_tx_event) {
            /* Disable DMA request */
            out32(base + IMX_LPSPI_DER, 0);
            return EOK;
        }
    }
    return EOK;
}

/**
 *  @brief             SPI DMA transfer function.
 *  @param hdl         SPI driver handle.
 *  @param spi_dev     SPI device structure pointer.
 *  @param addr        DMA address pointer.
 *  @param tnbytes     The number of transmit bytes.
 *  @param rnbytes     The number of receive bytes.
 *
 *  @return            EOK --success otherwise fail.
 */
int mx8lpspi_dmaxfer(void *const hdl, spi_dev_t *const spi_dev,
                dma_addr_t *const addr, const uint32_t tnbytes, const uint32_t rnbytes)
{
    mx8_spi_t *spi = hdl;
    const spi_cfg_t *const cfg = &spi_dev->devinfo.cfg;
    const uint32_t    ssid = spi_dev->devinfo.devno;
    const uint32_t    busid = spi->bus_node->busno;
    const uintptr_t   base = spi->vbase;
    int      status = EOK;

    /* Device associated with slave select (ss0, ss1, ss2) */
    if ((ssid > IMX_MAX_SSID) || (busid > IMX_MAX_BUSID)) {
        spi_slogf(_SLOG_ERROR, "%s: busid(%u) or ssid(%u) is not supported",
                                        __func__, busid, ssid);
        return EINVAL;
    }

    spi->xlen = max(tnbytes, rnbytes);
    spi->word_len = ((cfg->mode & SPI_MODE_WORD_WIDTH_MASK) >> 3);
    spi->tlen = 0;
    spi->rlen = 0;

    if (spi->xlen % spi->word_len) {
        spi_slogf(_SLOG_ERROR, "%s: Unaligned transfer length(%u, %u)",
                                        __func__, spi->xlen, spi->word_len);
        return EINVAL;
    }

    /* Module busy */
    if (in32(base + IMX_LPSPI_SR) & IMX_LPSPI_SR_MBF_MASK) {
        spi_slogf(_SLOG_ERROR, "%s: Controller is busy", __func__);
        return EBUSY;
    }

    /* Estimate transfer time in ns... The calculated dtime is only used for
     * the timeout, so it doesn't have to be that accurate.  At higher clock
     * rates, a calculated dtime of 0 would mess-up the timeout calculation, so
     * round up to 1 ns
     */
    spi->dtime = (spi->xlen * spi->word_len * (8 + spi->dbt * 2) * 1000000000ull) / (uint64_t)cfg->clock_rate;
    if (spi->dtime == 0) {
        spi->dtime = 1;
    }

    /* Configure SPI communication parameters */
    mx8lpspi_setup_master(spi, ssid, IMX_SPI_EDMA_FIFO_WATERMARK);

    status = mx8lpspi_setup_dma(spi, addr);
    if (status != EOK) {
        return errno;
    }

    /* Enable RX, TX DMA requests */
    out32(base + IMX_LPSPI_DER, IMX_LPSPI_DER_RDDE_MASK | IMX_LPSPI_DER_TDDE_MASK);

    status = mx8lpspi_dma_wait(spi);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: DMA XFER failed!!!(%s)", __func__, strerror(status));
        mx8lpspi_reset(spi);
    }

    return status;
}

/** @} */
