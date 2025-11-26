/*
 * Copyright (c) 2016, 2023-2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017 NXP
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

#ifndef PROTO_H_
#define PROTO_H_

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <malloc.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <termios.h>
#include <devctl.h>
#include <sys/dcmd_chr.h>
#include <sys/iomsg.h>
#include <atomic.h>
#include <hw/inout.h>
#include <soc/nxp/imx8/common/imx_lpuart.h>
#include <sys/io-char.h>
#include <sys/hwinfo.h>
#include <drvr/hwinfo.h>
#include <pthread.h>
#include <sys/rsrcdbmgr.h>
#include <sys/dispatch.h>
#include <sys/slog.h>
#include <sys/slogcodes.h>

#include "externs.h"
#include <hw/dma.h>
#include <smmu.h>

/**
 * @file       src/hardware/devc/sermx8/proto.h
 * @addtogroup devc
 * @{
 */


#ifndef TRUE
    #define TRUE 1
#endif
#ifndef FALSE
    #define FALSE 0
#endif

#define FIFO_SIZE       64
#define MAX_FIFO_SIZE   256
#define RX_FIFO_MASK    0x000001FF
#define RX_FIFO_SHIFT   0
#define TX_FIFO_MASK    0x01FF0000
#define TX_FIFO_SHIFT   16
#define RX_FIFO_WM_DEF  1
#define TX_FIFO_WM_DEF  32
#define DMA_XFER_SIZE   512
#define MAX_DL_BUF_SIZE 256U

/* LPUART error mask */
#define DEVC_LPUART_ERROR_MASK (IMX_LPUART_STAT_OR_MASK | IMX_LPUART_STAT_NF_MASK | IMX_LPUART_STAT_FE_MASK | IMX_LPUART_STAT_PF_MASK)

typedef struct mx8_dma {
    uint32_t        xfer_size;
    uint32_t        bytes_read;
    int             buffer0;
    int             status;
    unsigned char   *buf;
    void            *pulse;
    void            *dma_chn;
    off64_t         phys_addr;
    dma_addr_t      dma_addr;
    unsigned        key;
    struct sigevent sdma_event;
} mx8_dma_t;

typedef struct dev_uart {
    TTYDEV          tty;
    int             intr;
    int             iid;
    unsigned        clk;
    unsigned        div;
    unsigned        fifo;
    uintptr_t       base;            /**< Virtual base address of LPUART registers */
    uintptr_t       phys_base;       /**< Physical base address of LPUART registers */
    unsigned        fcr;
    unsigned        ctrl;
    unsigned        global;
    unsigned        baud;
    unsigned        modir;
    unsigned        bir;
    unsigned        usedma;
    /* EDMA */
    mx8_dma_t       rx_dma;
    mx8_dma_t       tx_dma;
    pthread_mutex_t mutex;            /**< Tx DMA mutex */
    int             rx_dma_evt;
    int             tx_dma_evt;
    int             rx_idle_cnt;     /**< Number of IDLE character - EOP detection when DMA is used */
    unsigned        usesmmu;
    struct          smmu_object *smmu_obj;
    dma_functions_t     *edmafuncs;
    volatile unsigned   tx_xfer_active;
    char            dl_path[MAX_DL_BUF_SIZE];
} DEV_UART;

typedef struct ttyinit_uart {
    TTYINIT     tty;
    unsigned    usedma;
    int         rx_dma_evt;
    int         tx_dma_evt;
    int         rx_idle_cnt;
    unsigned    usesmmu;
    char        dl_path[MAX_DL_BUF_SIZE];
} TTYINIT_UART;

void        create_device(TTYINIT_UART *dip, uint8_t *const smmu_ports_created);
void        ser_stty(DEV_UART *dev);
void        ser_ctrl(DEV_UART *dev, unsigned flags);
void        ser_attach_intr(DEV_UART *dev);
void        ser_detach_intr(DEV_UART *dev);
unsigned    ser_options(int argc, char *argv[], uint8_t *smmu_ports_created);

/* pulse.c */
int my_attach_pulse(void **pulse , struct sigevent *const event , void (*handler)(DEV_UART * dev , struct sigevent *event),
                    DEV_UART *const dev);
int my_detach_pulse(void *const*const pulse);
void lpuart_rx_pulse_hdlr(DEV_UART *dev, struct sigevent *const event);
void lpuart_tx_pulse_hdlr(DEV_UART *dev, struct sigevent *const event);

/**
 * This function prepares information for RX DMA transfer.
 *
 * @param dev         Device info structure.
 * @src_dma_addr_info Structure containing a source address information.
 * @dst_dma_addr_info Structure containing a destination address information.
 * @dst_dma_addr      Destination address for RX DMA transfer.
 *
 */
inline void lpuart_prep_rx_dma_transfer(
    const DEV_UART *const dev,
    dma_transfer_t *tinfo,
    dma_addr_t *const src_dma_addr_info,
    dma_addr_t *const dst_dma_addr_info,
    const off64_t dst_dma_addr)
{
    /* Schedule an RX DMA transfer (upto MAX DMA SIZE) */
    memset(tinfo, 0, sizeof(dma_transfer_t));
    tinfo->xfer_bytes = ((dev->fifo & RX_FIFO_MASK) >> RX_FIFO_SHIFT) + 1;
    tinfo->xfer_unit_size = 8;
    /* DMA RX source address */
    src_dma_addr_info->len = dev->rx_dma.xfer_size;
    src_dma_addr_info->paddr = (off64_t)(dev->phys_base + IMX_LPUART_DATA);
    src_dma_addr_info->vaddr = (void *)(dev->base + IMX_LPUART_DATA);
    tinfo->src_addrs = src_dma_addr_info;
    tinfo->src_fragments = 1;
    tinfo->src_flags = DMA_ADDR_FLAG_NO_INCREMENT | DMA_ADDR_FLAG_DEVICE;
    /* DMA RX destination address */
    dst_dma_addr_info->len = dev->rx_dma.xfer_size;
    dst_dma_addr_info->paddr = dst_dma_addr;
    dst_dma_addr_info->vaddr = dev->rx_dma.buf + (dst_dma_addr_info->paddr - dev->rx_dma.phys_addr);
    tinfo->dst_addrs = dst_dma_addr_info;
    tinfo->dst_fragments = 1;
}

/**
 * This function prepares information for TX DMA transfer.
 *
 * @param dev         Device info structure.
 * @src_dma_addr_info Structure containing a source address information.
 * @dst_dma_addr_info Structure containing a destination address information.
 *
 */
inline void lpuart_prep_tx_dma_transfer(
    const DEV_UART *const dev,
    dma_transfer_t *tinfo,
    dma_addr_t *const src_dma_addr_info,
    dma_addr_t *const dst_dma_addr_info,
    const uint32_t data_num)
{
    /* Schedule a TX DMA transfer */
    memset(tinfo, 0, sizeof(dma_transfer_t));
    tinfo->xfer_bytes = 1;
    tinfo->xfer_unit_size = 8;
    /* DMA TX source address */
    src_dma_addr_info->len = data_num;
    src_dma_addr_info->paddr = dev->tx_dma.phys_addr;
    src_dma_addr_info->vaddr = dev->tx_dma.buf;
    tinfo->src_addrs = src_dma_addr_info;
    tinfo->src_fragments = 1;
    /* DMA TX destination address */
    dst_dma_addr_info->len = data_num;
    dst_dma_addr_info->paddr = (off64_t)(dev->phys_base + IMX_LPUART_DATA);
    dst_dma_addr_info->vaddr = (void *)(dev->base + IMX_LPUART_DATA);
    tinfo->dst_addrs = dst_dma_addr_info;
    tinfo->dst_flags = DMA_ADDR_FLAG_NO_INCREMENT | DMA_ADDR_FLAG_DEVICE;
    tinfo->dst_fragments = 1;
}

/** @} */ /* end of devc */

#endif /* PROTO_H_ */
