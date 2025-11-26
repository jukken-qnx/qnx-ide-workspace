/*
 * Copyright (c) 2016, 2023-2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017, 2024 NXP
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 * $
 */

#include "proto.h"
#include <dlfcn.h>
#include <sys/mman.h>
#include <string.h>
#include <soc/nxp/imx8/common/imx_edma.h>
#include <sys/siginfo.h>
#include <smmu.h>

/**
 * @file       src/hardware/devc/sermx8/init.c
 * @addtogroup devc
 * @{
 */

void create_device(TTYINIT_UART *dip, uint8_t *const smmu_ports_created)
{
    DEV_UART *dev;          /* Device info structure */
    uint32_t reg32;
    uint32_t rx_fifo_wm, tx_fifo_wm;
    uint32_t rx_fifo_size, tx_fifo_size;
    dma_transfer_t tinfo;
    dma_addr_t src_dma_addr, dst_dma_addr;
    int status = EOK;
    void* dma_dl;

    /*
     * Get a device entry and the input/output buffers for it.
     */
    dev = calloc(1, sizeof(*dev));

    if (dev == NULL) {
        perror("UART: Unable to allocate device entry\n");
        exit(1);
    }

    if (dev->usedma && (dip->tty.isize < (DMA_XFER_SIZE * 2))) {
        perror("UART: Invalid input buffer size\n");
        dip->tty.isize = DMA_XFER_SIZE * 2;
    }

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

    if (dip->usedma) {
        dev->tty.highwater = dev->tty.ibuf.size + 1;    // when DMA is enabled never reach the RX FIFO highwater mark.
    } else {
        dev->tty.highwater = dev->tty.ibuf.size - ((dev->tty.ibuf.size < 128) ? (dev->tty.ibuf.size / 4) : 100);
    }

    strlcpy(dev->tty.name, dip->tty.name, sizeof(dev->tty.name));

    dev->tty.baud    = dip->tty.baud;

    /*
     * The i.MX SOCs don't technically require the LOSES_TX_INTR flag,
     * but the timer mechanism acts as a fail safe in case we ever miss a TX interrupt.
     */
    dev->tty.flags   = EDIT_INSERT | LOSES_TX_INTR;
    dev->tty.c_cflag = dip->tty.c_cflag;
    dev->tty.c_iflag = dip->tty.c_iflag;
    dev->tty.c_lflag = dip->tty.c_lflag;
    dev->tty.c_oflag = dip->tty.c_oflag;
    dev->tty.verbose = dip->tty.verbose;
    dev->tty.fifo    = (unsigned char)dip->tty.fifo;

    dev->fifo        = dip->tty.fifo;
    dev->intr        = (int)dip->tty.intr;
    dev->clk         = dip->tty.clk;
    dev->div         = dip->tty.div;
    dev->phys_base   = dip->tty.port;

    dev->usedma      = dip->usedma;
    strlcpy(dev->dl_path, dip->dl_path, MAX_DL_BUF_SIZE);

    if (dev->usedma) {
        dev->rx_dma_evt  = dip->rx_dma_evt;
        dev->tx_dma_evt  = dip->tx_dma_evt;
        dev->rx_idle_cnt = dip->rx_idle_cnt;
        dev->rx_dma.buffer0 = 1;
        dev->rx_dma.status = 0;
        dev->rx_dma.bytes_read = 0;
        dev->rx_dma.key = 0;
        dev->usesmmu      = dip->usesmmu;
        /*
        * Currently io-char has a limitation that the TX timeout is hard coded to 150ms.
        * At low baud rates the timer could potentially expire before the DMA transfer
        * naturally completes. So when DMA is enabled we disable the LOSES_TX_INTR flag
        * and let the driver specify the timeout value in tto().
        */
        dev->tty.flags &= ~LOSES_TX_INTR;
    }

    /* Map device registers */
    dev->base = mmap_device_io(IMX_LPUART_SIZE, dip->tty.port);
    if (dev->base == (uintptr_t)MAP_FAILED) {
        perror("UART: MAP_FAILED\n");
        goto fail1;
    }

    if (dev->usedma) {
        if (pthread_mutex_init(&dev->mutex, NULL) != 0) {
            goto fail1;
        }

        if (my_attach_pulse(&dev->rx_dma.pulse, &dev->rx_dma.sdma_event, lpuart_rx_pulse_hdlr, dev) != 0) {
            perror("LPUART: Failed to attach pulse for lpuart_rx_pulse_hdlr\n");
            goto fail2;
        }

        if (my_attach_pulse(&dev->tx_dma.pulse, &dev->tx_dma.sdma_event, lpuart_tx_pulse_hdlr, dev) != 0) {
            perror("LPUART: Failed to attach pulse for lpuart_tx_pulse_hdlr\n");
            goto fail3;
        }

        dma_dl = dlopen(dev->dl_path, RTLD_GLOBAL | RTLD_WORLD | RTLD_GROUP);
        if (dma_dl == NULL) {
            fprintf(stderr, "Failed to open %s(%s)\n", dev->dl_path, dlerror());
            goto fail4;
        }

        dev->edmafuncs = dlsym(dma_dl, "dma_funcs");
        if (dev->edmafuncs == NULL) {
            perror("UART: Failed to find symbols\n");
            goto fail5;
        }

        if (dev->edmafuncs->init(NULL) == -1) {
            perror("UART: DMA init failed\n");
            goto fail5;
        }

        /* SMMU Mappings Enabled */
        if (dip->usesmmu) {
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "UART SMMU Mappings Enabled for port %p", (void*)dip->tty.port);

            /* Track how many ports are being opened in this process */
            (*smmu_ports_created)++;

            dev->smmu_obj = smmu_obj_create(SOCF_NONE);
            if (dev->smmu_obj == NULL) {
                perror("UART: Failed to create SMMU object\n");
                goto fail7;
            }

            /* Attach RX DMA channel w/ SMMU */
            dev->rx_dma.dma_chn = dev->edmafuncs->channel_attach_smmu("eeop=1", &dev->rx_dma.sdma_event, (unsigned *) &dev->rx_dma_evt,
                                                                        DMA_ATTACH_PRIORITY_HIGHEST, DMA_ATTACH_EVENT_ON_COMPLETE, dev->smmu_obj);
            if (dev->rx_dma.dma_chn == NULL) {
                perror("UART: Unable to create rx dma channel\n");
                goto fail8;
            }

            /* Attach TX DMA channel w/ SMMU */
            dev->tx_dma.dma_chn = dev->edmafuncs->channel_attach_smmu(NULL, &dev->tx_dma.sdma_event, (unsigned *) &dev->tx_dma_evt,
                                                                        DMA_ATTACH_PRIORITY_HIGHEST, DMA_ATTACH_EVENT_ON_COMPLETE, dev->smmu_obj);
            if (dev->tx_dma.dma_chn == NULL) {
                perror("UART: Unable to create tx dma channel\n");
                goto fail9;
            }

        } else {
            /* Attach RX DMA channel */
            dev->rx_dma.dma_chn = dev->edmafuncs->channel_attach("eeop=1", &dev->rx_dma.sdma_event, (unsigned *) &dev->rx_dma_evt,
                                                                        DMA_ATTACH_PRIORITY_HIGHEST, DMA_ATTACH_EVENT_ON_COMPLETE);
            if (dev->rx_dma.dma_chn == NULL) {
                perror("UART: Unable to create rx dma channel\n");
                goto fail6;
            }

            /* Attach TX DMA channel */
            dev->tx_dma.dma_chn = dev->edmafuncs->channel_attach(NULL, &dev->tx_dma.sdma_event, (unsigned *) &dev->tx_dma_evt,
                                                                        DMA_ATTACH_PRIORITY_HIGHEST, DMA_ATTACH_EVENT_ON_COMPLETE);
            if ((dev->tx_dma.dma_chn) == NULL) {
                perror("UART: Unable to create tx dma channel\n");
                goto fail9;
            }
        }

        /* Allocation of TX DMA buffer */
        status = dev->edmafuncs->alloc_buffer(dev->tx_dma.dma_chn, &dev->tx_dma.dma_addr, DMA_XFER_SIZE, DMA_BUF_FLAG_NOCACHE);
        if (status != EOK) {
            perror("error Unable to allocate TX DMA buffer\n");
            goto fail10;
        }
        dev->tx_dma.buf = dev->tx_dma.dma_addr.vaddr;
        dev->tx_dma.xfer_size = dev->tx_dma.dma_addr.len;
        dev->tx_dma.phys_addr = dev->tx_dma.dma_addr.paddr;

        /* Allocation of RX DMA buffer
         * Allocate 2x the transfer size for ping-pong buffer. Additional two bytes are required by
         * the DMA engine. DMA engine stores 0xFF byte after each transfer when the end of packet detection is used.
         */
        status = dev->edmafuncs->alloc_buffer(dev->rx_dma.dma_chn, &dev->rx_dma.dma_addr, (DMA_XFER_SIZE + 1) * 2, DMA_BUF_FLAG_NOCACHE);
        if (status != EOK) {
            perror("error Unable to allocate RX dma buffer\n");
            goto fail11;
        }
        dev->rx_dma.buf = dev->rx_dma.dma_addr.vaddr;
        dev->rx_dma.xfer_size = dev->rx_dma.dma_addr.len;
        dev->rx_dma.phys_addr = dev->rx_dma.dma_addr.paddr;

        dev->tx_xfer_active = FALSE;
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

    /* Wait for UART to finish transmitting */
    while (!(in32(dev->base + IMX_LPUART_STAT) & IMX_LPUART_STAT_TDRE_MASK)) {
        ;
    }

    /* Disable LPUART receiver & transmitter */
    reg32 = in32(dev->base + IMX_LPUART_CTRL) & (~(IMX_LPUART_CTRL_RE_MASK | IMX_LPUART_CTRL_TE_MASK));
    out32(dev->base + IMX_LPUART_CTRL, reg32);

    /* Set a device to a default POR state */
    out32(dev->base + IMX_LPUART_GLOBAL, IMX_LPUART_GLOBAL_RST_MASK);
    while ((in32(dev->base + IMX_LPUART_GLOBAL) & IMX_LPUART_GLOBAL_RST_MASK) == 0) {
        ;
    }
    out32(dev->base + IMX_LPUART_GLOBAL, 0x00);
    while ((in32(dev->base + IMX_LPUART_GLOBAL) & IMX_LPUART_GLOBAL_RST_MASK) != 0) {
        ;
    }

   /* Clear status flags */
    reg32 = in32(dev->base + IMX_LPUART_STAT) |
            (IMX_LPUART_STAT_LBKDIF_MASK |
             IMX_LPUART_STAT_RXEDGIF_MASK |
             IMX_LPUART_STAT_IDLE_MASK |
             IMX_LPUART_STAT_OR_MASK |
             IMX_LPUART_STAT_NF_MASK |
             IMX_LPUART_STAT_FE_MASK |
             IMX_LPUART_STAT_PF_MASK |
             IMX_LPUART_STAT_MA1F_MASK |
             IMX_LPUART_STAT_MA2F_MASK);
   out32(dev->base + IMX_LPUART_STAT, reg32);

    /*
    * Only setup IRQ handler for non-pcmcia devices.
    * Pcmcia devices will have this done later when card is inserted.
    */
    if ((dip->tty.port != 0) && (dev->intr != -1)) {
        ser_stty(dev);
        if (!dev->usedma) {
            ser_attach_intr(dev);
        }
    }

    if (dev->usedma) {
        /* FIFO configuration */
        /* Disable Receiver Idle Empty bit - similar functionality is enabled by setting RIDMAE, enable FIFO */
        reg32 = in32(dev->base + IMX_LPUART_FIFO);
        reg32 &= ~IMX_LPUART_FIFO_RXIDEN_MASK;
        reg32 |= IMX_LPUART_FIFO_RXFE_MASK |
                       IMX_LPUART_FIFO_TXFE_MASK;
    } else {
        /* Set the "timeout" to 2 characters, enable FIFO */
        reg32 = in32(dev->base + IMX_LPUART_FIFO);
        reg32 &= ~IMX_LPUART_FIFO_RXIDEN_MASK;
        reg32 |= (2 << IMX_LPUART_FIFO_RXIDEN_SHIFT) |
                    IMX_LPUART_FIFO_RXFE_MASK |
                    IMX_LPUART_FIFO_TXFE_MASK;
    }

    out32(dev->base + IMX_LPUART_FIFO, reg32);
    /* RX FIFO water mark */
    rx_fifo_size = (uint32_t)(2 << ((reg32 & IMX_LPUART_FIFO_RXFIFOSIZE_MASK) >> IMX_LPUART_FIFO_RXFIFOSIZE_SHIFT));
    tx_fifo_size = (uint32_t)(2 << ((reg32 & IMX_LPUART_FIFO_TXFIFOSIZE_MASK) >> IMX_LPUART_FIFO_TXFIFOSIZE_SHIFT));
    rx_fifo_wm = (dev->fifo & RX_FIFO_MASK) >> RX_FIFO_SHIFT;
    tx_fifo_wm = (dev->fifo & TX_FIFO_MASK) >> TX_FIFO_SHIFT;
    if (rx_fifo_wm >= rx_fifo_size) {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: Rx FIFO water mark must less than Rx FIFO size %d.\n", rx_fifo_size);
        rx_fifo_wm = rx_fifo_size >> 1;
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: Set Rx FIFO water mark to half of Rx FIFO size (%d).\n", rx_fifo_wm);
    }
    if (tx_fifo_wm >= tx_fifo_size) {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: Tx FIFO water mark must less than Tx FIFO size %d.\n", tx_fifo_size);
        tx_fifo_wm = tx_fifo_size >> 1;
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: Set Tx FIFO water mark to half of Tx FIFO size (%d).\n", tx_fifo_wm);
    }
    out32(dev->base + IMX_LPUART_WATER, ((rx_fifo_wm << IMX_LPUART_WATER_RXWATER_SHIFT) | (tx_fifo_wm << IMX_LPUART_WATER_TXWATER_SHIFT)));
    slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "Rx water %d, Tx water %d", rx_fifo_wm, tx_fifo_wm);

    /* Set RTS water mark to a half of the RX FIFO size */
    reg32 = in32(dev->base + IMX_LPUART_MODIR) & ~IMX_LPUART_MODIR_RTSWATER_MASK;
    reg32 |= (rx_fifo_size >> 1) << IMX_LPUART_MODIR_RTSWATER_SHIFT;
    out32(dev->base + IMX_LPUART_MODIR, reg32);

    if (dev->usedma) {
        /* Enable RX DMA, TX DMA and RX IDLE DMA */
        reg32 = in32(dev->base + IMX_LPUART_BAUD);
        reg32 |= (IMX_LPUART_BAUD_RDMAE_MASK | IMX_LPUART_BAUD_TDMAE_MASK | IMX_LPUART_BAUD_RIDMAE_MASK);
        out32(dev->base + IMX_LPUART_BAUD, reg32);
        /* Set number of IDLE characters */
        reg32 = (in32(dev->base + IMX_LPUART_CTRL) & ~IMX_LPUART_CTRL_IDLECFG_MASK) | (dev->rx_idle_cnt << IMX_LPUART_CTRL_IDLECFG_SHIFT);

        out32(dev->base + IMX_LPUART_CTRL, reg32);
    }

    /* Enable Transmitter and Receiver */
    out32(dev->base + IMX_LPUART_CTRL,
          in32(dev->base + IMX_LPUART_CTRL) | (IMX_LPUART_CTRL_RE_MASK | IMX_LPUART_CTRL_TE_MASK));

    /* Attach the resource manager */
    ttc(TTC_INIT_ATTACH, &dev->tty, 0);

    if (dev->usedma) {
        /* Prepare RX DMA info structure */
        lpuart_prep_rx_dma_transfer(dev, &tinfo, &src_dma_addr, &dst_dma_addr, dev->rx_dma.phys_addr);
        /* Set up DMA RX transfer */
        dev->edmafuncs->setup_xfer(dev->rx_dma.dma_chn, &tinfo);
        /* Start DMA RX transfer */
        dev->edmafuncs->xfer_start(dev->rx_dma.dma_chn);

        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: DMA is enabled for device %s", dev->tty.name);
    } else {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: DMA is disabled for device %s", dev->tty.name);
    }

    return;

fail11:
    dev->edmafuncs->free_buffer(dev->tx_dma.dma_chn, &dev->tx_dma.dma_addr);
fail10:
    dev->edmafuncs->channel_release(dev->tx_dma.dma_chn);
fail9:
    dev->edmafuncs->channel_release(dev->rx_dma.dma_chn);
fail8:
    if(dip->usesmmu) {
        smmu_obj_destroy(dev->smmu_obj);
    }
fail7:
    if (dip->usesmmu) {
        (*smmu_ports_created)--;
        if (*smmu_ports_created == 0) {
            smmu_fini();
        }
    }
fail6:
    dev->edmafuncs->fini();
fail5:
    dlclose(dma_dl);
fail4:
    my_detach_pulse(&dev->tx_dma.pulse);
fail3:
    my_detach_pulse(&dev->rx_dma.pulse);
fail2:
    munmap_device_io(dev->base, IMX_LPUART_SIZE);
    pthread_mutex_destroy(&dev->mutex);
fail1:
    free(dev->tty.obuf.buff);
    free(dev->tty.ibuf.buff);
    free(dev->tty.cbuf.buff);
    free (dev);
    exit(1);

}

/** @} */ /* end of devc */
