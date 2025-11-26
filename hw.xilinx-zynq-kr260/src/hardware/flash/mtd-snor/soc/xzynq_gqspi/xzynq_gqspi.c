/*
 * Copyright (c) 2022, 2024 BlackBerry Limited.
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

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <atomic.h>
#include <string.h>
#include <hw/inout.h>
#include <sys/mman.h>
#include <sys/neutrino.h>
#include <sys/slogcodes.h>

#include <hw/versal_clk.h>
#include "xzynq_gqspi.h"

#define QSPI_MAX_CMDLEN     6   /* one byte commands, maximum 4 bytes address, one byte dummy */

static int xqspi_cfg_bus(snor_ctrl_t * const snor, snor_cfg_t * const cfg);

static int xqspi_options(xqspi_dev_t *dev)
{
    int     ret = EOK;
    char    *value, *freeptr, *options;
    int     opt;
    static char *xqspi_opts[] = {
        "bus_speed",
#define OPT_BUS_SPEED   0
        "input_clk",
#define OPT_INPUT_CLK   1
        "ignore_clkdrvr",
#define OPT_NO_CLKDRVR  2
        "disable_dma",
#define OPT_NO_DMA      3
        "irq",
#define OPT_IRQ         4
        "base_addr",
#define OPT_CFG_ADDR    5
        "delay_addr",
#define OPT_DLY_ADDR    6
        "rst_addr",
#define OPT_RST_ADDR    7
        "clk_id",
#define OPT_CLK_ID      8
        NULL
    };

    freeptr = dev->ctrl.soc_opts;
    if (freeptr == NULL) {
        return ret;
    }

    options = freeptr;

    while ((options) && (*options != '\0') && (ret == EOK)) {
        opt = snor_soc_getsubopt(&options, xqspi_opts, &value);
        switch (opt) {
            case OPT_BUS_SPEED:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->bus_clock = (uint32_t)strtoul(value, NULL, 0);
                }
                break;
            case OPT_INPUT_CLK:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->input_clk = (uint32_t)strtoul(value, NULL, 0);
                }
                break;
            case OPT_NO_CLKDRVR:
                ret = snor_options_arg_novalue(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->ignore_clk_drvr = 1;
                }
                break;
            case OPT_NO_DMA:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->disable_dma = 1;
                }
                break;
            case OPT_IRQ:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->irq = (int)strtol(value, NULL, 0);
                }
                break;
            case OPT_CFG_ADDR:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->pbase = strtoul(value, NULL, 0);
                }
                break;
            case OPT_DLY_ADDR:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->pdelay = strtoul(value, NULL, 0);
                }
                break;
            case OPT_RST_ADDR:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->prst = strtoul(value, NULL, 0);
                }
                break;
            case OPT_CLK_ID:
                ret = snor_options_arg_value(__func__, xqspi_opts[opt], value);
                if (ret == EOK) {
                    dev->clk_id = (int)strtol(value, NULL, 0);
                }
                break;
            default:
                snor_slogf(_SLOG_ERROR, 0, 0, "(devf  t%d::%s:%d) unknown option %s",
                    pthread_self(), __func__, __LINE__, options);
                ret = EINVAL;
                break;
        }

        if (ret != EOK) break;
    }

    if (dev->input_clk == 0) {
        snor_slogf(_SLOG_ERROR, 0, 0,
            "(devf  t%d::%s:%d) Must specify 'input_clk' option.",
            pthread_self(), __func__, __LINE__);
        ret = EINVAL;
    }
    if ((dev->pbase == 0) || (dev->pdelay == 0) || (dev->prst == 0)) {
        snor_slogf(_SLOG_ERROR, 0, 0,
            "(devf  t%d::%s:%d) Must specify 'base_addr', 'delay_addr' and 'rst_addr' options",
            pthread_self(), __func__, __LINE__);
        ret = EINVAL;
    }
    if ((dev->irq == 0) || (dev->clk_id == 0)) {
        snor_slogf(_SLOG_ERROR, 0, 0,
            "(devf  t%d::%s:%d) Must specify 'irq' and 'clk_id' options",
            pthread_self(), __func__, __LINE__);
        ret = EINVAL;
    }

    free(freeptr);
    dev->ctrl.soc_opts = NULL;

    return (ret);
}

/* Function: reset GQSPI controller
 *
 * Parameters:
 *              dev - device descriptor
 * Return:
 *              NONE
 */
static void gqspi_reset(xqspi_dev_t *dev)
{
    uintptr_t   rst_lpd_iou2_vbase;
    uint32_t    rst_lpd_iou2_val;

    /* Map the RST_LPD_IOU2 register. */
    rst_lpd_iou2_vbase = (uintptr_t)mmap(NULL, sizeof(uint32_t), PROT_READ | PROT_WRITE | PROT_NOCACHE,
                            MAP_PHYS | MAP_SHARED, NOFD, (off_t)(dev->prst));
    if (rst_lpd_iou2_vbase == (uintptr_t)MAP_FAILED) {
        snor_slogf(_SLOG_ERROR, 0, 0, "(devf  t%d::%s:%d) Failed to map QSPI reset module",
                    pthread_self(), __func__, __LINE__);
        return;
    }

    /* Toggle the QSPI reset bit high then low. */
    rst_lpd_iou2_val = in32(rst_lpd_iou2_vbase);
    out32(rst_lpd_iou2_vbase, rst_lpd_iou2_val | XZYNQ_RST_LPD_IOU2_QSPI);

    /*
     * Leave reset bit high for 1ms. The TRM doesn't specify a minimum hold time
     * so wait just to be safe.
     */
    delay(1);

    rst_lpd_iou2_val = in32(rst_lpd_iou2_vbase);
    out32(rst_lpd_iou2_vbase, rst_lpd_iou2_val & ~XZYNQ_RST_LPD_IOU2_QSPI);

    /* Wait to make sure the module has finished resetting. */
    delay(1);

    munmap((void *)rst_lpd_iou2_vbase, sizeof(uint32_t));
}

/* Function: configure GQSPI input clock via clock device driver
 * Parameters:
 *              clkfd - clock file descriptor
 *              dev - device descriptor
 * Return:
 *              EOK for success, errno for failure
 */
static int xzynq_reconfig_input_clk(int clkfd, xqspi_dev_t *dev)
{
    int         error;
    clk_freq_t  clock_desc;

    clock_desc.id   = dev->clk_id;
    clock_desc.freq = dev->input_clk;
    error = devctl(clkfd, DCMD_CLOCK_SET_FREQ, &clock_desc, sizeof(clock_desc), NULL);
    if (error != EOK) {
        snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s) %s", pthread_self(), __func__, strerror(error));
        return (EIO);
    }

    return (EOK);
}

/* Function: read GQSPI input clock via clock device driver
 * Parameters:
 *              clkfd - clock file descriptor
 *              dev - device descriptor
 * Return:
 *              input clock frequency, or 0 for failure
 */
static uint32_t xzynq_read_input_clk(int clkfd, xqspi_dev_t *dev)
{
    int         error;
    clk_freq_t  clock_desc;

    clock_desc.id = dev->clk_id;
    error = devctl(clkfd, DCMD_CLOCK_GET_FREQ, &clock_desc, sizeof(clock_desc), NULL);
    if (error != EOK) {
        snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s) %s", pthread_self(), __func__, strerror(error));
        return (0);
    }

    return (clock_desc.freq);
}

/* Function: apply "flags" field to general fifo command.
 *             Field flag support settings defined in macroses TRANSFER_FLAG*
 * Parameters:
 *                 gfifocmd - template of command
 *                 flags - variable with TRANSFER_FLAG* settings
 *                 is_cmd - 1 if is command phase(include address), 0 if is data transfer phase
 * Return:
 *                 general fifo command
 */
static uint32_t gqspi_apply_flags(uint32_t gfifocmd, uint32_t flags, int is_cmd)
{
    if (flags & TRANSFER_FLAG_DB_MASK) {
        gfifocmd &= ~XZYNQ_GQSPI_FIFO_DBSEL_MASK;
        if (flags & TRANSFER_FLAG_LOW_DB) {
            gfifocmd |= XZYNQ_GQSPI_FIFO_DBSEL(XZYNQ_GQSPI_FIFO_DBMODE_LOWER);
        }
        if (flags & TRANSFER_FLAG_UP_DB) {
            gfifocmd |= XZYNQ_GQSPI_FIFO_DBSEL(XZYNQ_GQSPI_FIFO_DBMODE_UPPER);
        }
    }

    if (flags & TRANSFER_FLAG_CS_MASK) {
        gfifocmd &= ~(XZYNQ_GQSPI_FIFO_CSLOWER | XZYNQ_GQSPI_FIFO_CSUPPER);

        if (flags & TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_LOW)) {
            gfifocmd |= XZYNQ_GQSPI_FIFO_CSLOWER;
        }
        if (flags & TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_UP)) {
            gfifocmd |= XZYNQ_GQSPI_FIFO_CSUPPER;
        }
    }

    if (!is_cmd && (flags & TRANSFER_FLAG_STRIPE)) {
        gfifocmd |= XZYNQ_GQSPI_FIFO_STRIPE;
    }

    if (!is_cmd && (flags & TRANSFER_FLAG_MODE_MASK)) {
        gfifocmd &= ~XZYNQ_GQSPI_FIFO_SPIMODE_MASK;
        switch ((flags & TRANSFER_FLAG_MODE_MASK) >> TRANSFER_FLAG_MODE_SHIFT) {
            case TRANSFER_FLAG_MODE_DSPI:
                gfifocmd |= XZYNQ_GQSPI_FIFO_SPIMODE(XZYNQ_GQSPI_FIFO_SPIMODE_DSPI);
                break;
            case TRANSFER_FLAG_MODE_QSPI:
                gfifocmd |= XZYNQ_GQSPI_FIFO_SPIMODE(XZYNQ_GQSPI_FIFO_SPIMODE_QSPI);
                break;
            case TRANSFER_FLAG_MODE_SPI:
                gfifocmd |= XZYNQ_GQSPI_FIFO_SPIMODE(XZYNQ_GQSPI_FIFO_SPIMODE_SPI);
                break;
            default:
                break;
        }
    }

    return (gfifocmd);
}

/* Function: Set default parameters to fifo command
 * Parameters: dev - device descriptor
 * Return: generated FIFO command
 */
static uint32_t gqspi_mkgfifo_defaultcmd(xqspi_dev_t *dev)
{
    uint32_t parameter = XZYNQ_GQSPI_FIFO_SPIMODE(XZYNQ_GQSPI_DEFAULT_SPI_MODE);

    if (dev->xflags & TRANSFER_FLAG_STRIPE) {
        parameter |= XZYNQ_GQSPI_FIFO_DBSEL(XZYNQ_GQSPI_FIFO_DBMODE_BOTH) |
                     XZYNQ_GQSPI_FIFO_CSUPPER | XZYNQ_GQSPI_FIFO_CSLOWER;
    } else if (dev->xflags & TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_LOW)) {
        parameter |= XZYNQ_GQSPI_FIFO_DBSEL(XZYNQ_GQSPI_FIFO_DBMODE_LOWER) |
                     XZYNQ_GQSPI_FIFO_CSLOWER;
    } else if (dev->xflags & TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_UP)) {
        parameter |= XZYNQ_GQSPI_FIFO_DBSEL(XZYNQ_GQSPI_FIFO_DBMODE_UPPER) |
                     XZYNQ_GQSPI_FIFO_CSUPPER;
    } else {
        snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s) Failed to set default cmd", pthread_self(), __func__);
    }

    return (parameter);
}


/* Function: allocate memory for passed QSPI buffer and fill required fields
 * Parameters:
 *              dev  - GQSPI controller handle
 *              buf  - pointer to buffer descriptor with filled field 'len'
 * Return:
 *              EOK for success, errno for failure
 */
static int xqspi_buf_alloc(xqspi_dev_t *dev, qspi_buf *buf)
{
    int mapf = (dev->tpmfd == NOFD) ? (MAP_ANON | MAP_PRIVATE | MAP_PHYS) : MAP_SHARED;

    buf->offset = mmap(NULL, buf->len, PROT_READ | PROT_WRITE | PROT_NOCACHE, mapf, dev->tpmfd, 0);

    if (buf->offset == MAP_FAILED) return (errno);

    if (mem_offset64(buf->offset, NOFD, buf->len, &buf->phys_base, NULL) < 0) return (errno);

    return (EOK);
}

/* Function: free DMA buffer memory
 * Parameters:
 *              buf  - pointer to buffer descriptor with filled field
 * Return:
 *              munmap result
 */
static int xqspi_buf_free(qspi_buf *buf)
{
    return (munmap(buf->offset, buf->len));
}

/* Function: reading from RX fifo to passed array.
 * Parameters:
 *              dev - GQSPI controller handle
 *              buf - pointer to qspi buffer, which will store received data
 * Return:
 *              NONE
 */
static void gqspi_readrx(xqspi_dev_t *dev, qspi_buf *buf)
{
    uint32_t    data;
    size_t      rsize;

    while ((in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_RXEMPTY_MASK) == 0) {
        data = in32(dev->vbase + XZYNQ_GQSPI_RXD_OFFSET);
        if (buf->len == 0) continue;

        rsize = (buf->len > sizeof(uint32_t)) ? sizeof(uint32_t) : buf->len;
        memcpy(buf->offset, (void *)&data, rsize);

        buf->len    -= rsize;
        buf->offset += rsize;
    }
}

/* Function: write passed array to TX device FIFO.
 *
 * Parameters:
 *              dev - GQSPI controller handler
 *              buf - pointer to qspi buffer with data to write
 * Return:
 *              written byte count
 */
static int gqspi_writetx(xqspi_dev_t *dev, qspi_buf *buf)
{
    uint32_t data;
    uint32_t s_size = buf->len;
    size_t   wsize;

    if (((uintptr_t)buf->offset & 3ul) == 0) {
        while ((buf->len >= sizeof(uint32_t))
                && ((in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_TXFULL_MASK) == 0)) {
            data = *(uint32_t *)buf->offset;
            out32(dev->vbase + XZYNQ_GQSPI_TXD_00_OFFSET, data);
            buf->offset += sizeof(uint32_t);
            buf->len    -= sizeof(uint32_t);
        }
    }

    while ((buf->len > 0)
            && ((in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_TXFULL_MASK) == 0)) {
        wsize = (buf->len > sizeof(uint32_t)) ? sizeof(uint32_t) : buf->len;
        if (wsize < sizeof(uint32_t)) {
            data = 0xffffffff;
        }
        memcpy(&data, buf->offset, wsize);
        out32(dev->vbase + XZYNQ_GQSPI_TXD_00_OFFSET, data);
        buf->offset += wsize;
        buf->len    -= wsize;
    }

    return (s_size - buf->len);
}

/* Function: fill generic FIFO hardware buffer
 * Parameters:
 *              dev         - GQSPI controller handle
 *              writed_data - array of commands to fill hw generic fifo
 *              size        - size if array
 * Return:
 *              count of written commands
 */
static int gqspi_writegfifocmd(xqspi_dev_t *dev, uint32_t *writed_data, int size)
{

    int     s_size = size;

    while ((size != 0) && ((in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_GFIFOFULL_MASK) == 0)) {
        out32(dev->vbase + XZYNQ_GQSPI_FIFO_OFFSET, *writed_data);
        writed_data++;
        size--;
    }

    out32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET,
            in32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET) | XZYNQ_GQSPI_CR_START_GFIFO_MASK);

    return (s_size - size);
}

/* Function: processing interrupt. Reading/writing buffers, command queue and other
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              EIO       - DMA interrupt error
 *              ETIMEDOUT - timeout error
 *              EAGAIN    - more interrupts expected
 *              EOK       - processing end successfully
 */
static int gqspi_process_interrupt(xqspi_dev_t *dev)
{
    int      pncmd = 0;
    uint32_t reg = 0;
    uint32_t dma_reg = 0;

    /* If it is DMA interrupt */
    if (dev->mode == XZYNQ_GQSPI_DMA_MODE) {
        /* Check DMA interrupt status */
        dma_reg = in32(dev->vbase + XZYNQ_GQSPIDMA_ISR_OFFSET) & ~in32(dev->vbase + XZYNQ_GQSPIDMA_IMR_OFFSET);

        if (dma_reg & XZYNQ_GQSPI_DMA_IXR_DONE) {
            /* We need to copy data from internal DMA buffer to target buffer */
            memcpy(dev->recv_buf.offset, dev->dma_buf.offset, dev->recv_buf.len);
            dev->recv_buf.len = 0;
        }

        /* Mark these interrupts as serviced. */
        out32(dev->vbase + XZYNQ_GQSPIDMA_ISR_OFFSET, XZYNQ_GQSPI_DMA_IXR_ALL_MASK);

        /* Check for any DMA error interrupts */
        if ((dma_reg & ~XZYNQ_GQSPI_DMA_IXR_DONE)) {
            snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s) DMA Interrupt Error: %#X", pthread_self(), __func__, dma_reg);
            out32(dev->vbase + XZYNQ_GQSPIDMA_IDR_OFFSET, XZYNQ_GQSPI_DMA_IXR_ALL_MASK);
            out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET, XZYNQ_GQSPI_ISR_ALL_MASK);

            InterruptUnmask(dev->irq, dev->iid);

            return (EIO);
        }

        /* Disable DMA interrupts if we don't have any more data to receive. */
       if (dev->recv_buf.len == 0) {
           out32(dev->vbase + XZYNQ_GQSPIDMA_IDR_OFFSET, XZYNQ_GQSPI_DMA_IXR_ALL_MASK);
       }
    }

    /* Check interrupt status */
    reg = in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & ~in32(dev->vbase + XZYNQ_GQSPI_IMR_OFFSET);

    /* Handle "Poll Time Out" interrupt */
    if (reg & XZYNQ_GQSPI_IXR_PTO_MASK) {
//        xqspi_log(_SLOG_ERROR, "(xgqspi  t%d::%s) HW poll timeout", pthread_self(), __func__);

        out32(dev->vbase + XZYNQ_GQSPI_PTIMEOUT_OFFSET, 1000000);

        /* Disable this interrupt and mark it as serviced. */
        out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET, XZYNQ_GQSPI_IXR_PTO_MASK);
        out32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET, XZYNQ_GQSPI_IXR_PTO_MASK);

        InterruptUnmask(dev->irq, dev->iid);

        return (ETIMEDOUT);     /* Error */
    }

    /* Read data manually only if transfer is in IO mode */
    if (dev->mode == XZYNQ_GQSPI_IO_MODE) {
        /*
         * Drain the receive FIFO for either an RX interrupt
         * or if we're expecting more bytes (will be a GFIFO interrupt)
         */
        if ((dev->recv_buf.len > 0) || (reg & (XZYNQ_GQSPI_IXR_RXNEMPTY_MASK | XZYNQ_GQSPI_IXR_RXFULL_MASK))) {
            gqspi_readrx(dev, &(dev->recv_buf));
        }

        /* Handle RX interrupts */
        if (reg & (XZYNQ_GQSPI_IXR_RXNEMPTY_MASK | XZYNQ_GQSPI_IXR_RXFULL_MASK)) {
            /* Mark these interrupts as serviced. */
            out32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET,
                XZYNQ_GQSPI_IXR_RXNEMPTY_MASK | XZYNQ_GQSPI_IXR_RXFULL_MASK);

            /* Disable RX interrupts if we don't have any more data to receive. */
            if (dev->recv_buf.len <= 0) {
                out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET,
                    XZYNQ_GQSPI_IXR_RXNEMPTY_MASK | XZYNQ_GQSPI_IXR_RXFULL_MASK);
            }
        }
    }

    /* Handle TX interrupts */
    if (reg & (XZYNQ_GQSPI_IXR_TXNFULL_MASK | XZYNQ_GQSPI_IXR_TXEMPTY_MASK)) {
        /* Write data from send buffer to TX fifo */
        gqspi_writetx(dev, &(dev->send_buf));

        /* Mark these interrupts as serviced. */
        out32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET,
            XZYNQ_GQSPI_IXR_TXNFULL_MASK | XZYNQ_GQSPI_IXR_TXEMPTY_MASK);

        /* Disable TX interrupts if we don't have any more data to send. */
        if (dev->send_buf.len <= 0) {
            if ((in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_TXEMPTY_MASK) == 0) {
                out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET, XZYNQ_GQSPI_IXR_TXNFULL_MASK);
                /* still need to wait for TXEMPTY */
            } else {
                out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET,
                    XZYNQ_GQSPI_IXR_TXNFULL_MASK | XZYNQ_GQSPI_IXR_TXEMPTY_MASK);
            }
        }
    }

    if (reg & (XZYNQ_GQSPI_IXR_GFIFONFULL_MASK | XZYNQ_GQSPI_IXR_GFIFOEMPTY_MASK)) {
        /* Sending commands to GFIFO. We cant change cmd_buf pointer, use cmd_idx instead */
        pncmd = gqspi_writegfifocmd(dev, &dev->cmd_buf[dev->cmd_idx], dev->remaining_cmds);

        /* Mark these interrupts as serviced. */
        out32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET,
            XZYNQ_GQSPI_IXR_GFIFONFULL_MASK | XZYNQ_GQSPI_IXR_GFIFOEMPTY_MASK);

        /* Update cmd counters */
        dev->remaining_cmds -= pncmd;
        dev->cmd_idx        += pncmd;

        /* Disable GFIFO interrupts if we don't have any more commands to run. */
        if (dev->remaining_cmds <= 0) {
            if ((in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_GFIFOEMPTY_MASK) == 0) {
                out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET, XZYNQ_GQSPI_IXR_GFIFONFULL_MASK);
                /* still need to wait for GFIFOEMPTY */
            } else {
                out32(dev->vbase + XZYNQ_GQSPI_IDR_OFFSET,
                    XZYNQ_GQSPI_IXR_GFIFONFULL_MASK | XZYNQ_GQSPI_IXR_GFIFOEMPTY_MASK);
            }
        }
    }

    InterruptUnmask(dev->irq, dev->iid);

    /*
     * If all data received/transmited (including TX/GFIFO empty) then exit from ISR.
     * We check that the TXEMPTY and GFIFOEMPTY interrupts are masked to determine
     * if we are no longer waiting for those interrupts and therefore the FIFOs are empty.
     */
    if ((dev->recv_buf.len == 0) && (dev->send_buf.len == 0) && (dev->remaining_cmds == 0) &&
            (~in32(dev->vbase + XZYNQ_GQSPI_IMR_OFFSET) & (XZYNQ_GQSPI_IXR_TXEMPTY_MASK|XZYNQ_GQSPI_IXR_GFIFOEMPTY_MASK)) == 0) {
        return (EOK);       /* all done */
    }

    return (EAGAIN);
}

/* Function: wait for command execution to complete
 * Parameters:
 *              dev - GQSPI controller handle
 *              len - transfer data length
 * Return:
 *              EOK for success, errno for failure
 */
static int gqspi_wait(xqspi_dev_t *dev, uint32_t len)
{
    int result;

    struct timespec ts;
    uint64_t        timestamp;
    len += 1;

    do {
        clock_gettime(CLOCK_MONOTONIC, &ts);
        timestamp = timespec2nsec(&ts);
        timestamp += (uint64_t)len * (uint64_t)1000000;     /* 1ms per byte */
        nsec2timespec(&ts, timestamp);
        if (sem_timedwait_monotonic(dev->sem, &ts) == -1) {
            snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s:%d) %s(%d)", pthread_self(), __func__, __LINE__, strerror(errno), errno);
            if (errno == EINTR) continue;

            snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s:%d) xfer (%d bytes) timeout", pthread_self(), __func__, __LINE__, len);
            snor_slogf(_SLOG_ERROR, 0, 0, "\t Interrupt status reg: 0x%X DMA interrupt status reg: 0x%X  Control reg: 0x%X  Pto: 0x%X", in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET), in32(dev->vbase + XZYNQ_GQSPIDMA_ISR_OFFSET),in32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET), in32(dev->vbase + XZYNQ_GQSPI_PTIMEOUT_OFFSET));

            return (errno);
        }
    } while ((result = gqspi_process_interrupt(dev)) == EAGAIN);

    if (result != EOK) {
        return (errno = result);
    }
    return (EOK);
}

/* Function: calculate baud rate div for passed speed
 * Parameters:
 *              input_clk - input clock
 *              speed - required speed
 * Return:
 *              baud rate divisor
 */
static uint32_t xqspi_get_brdiv(uint32_t input_clk, uint32_t speed)
{
    uint32_t val = 0;

    /* The best we can do is 1/2 of input clock since the lowest divisor value is 2. */
    if (speed > (input_clk / 2)) {
        speed = input_clk / 2;
    }

    do {
        if ((input_clk / (0x2u << val)) <= speed) break;
    } while (val++ < XZYNQ_GQSPI_CR_BRDIV_MAXIMUM);

    return (val);
}

/* Function: configure bus clock
 * Parameters:
 *              dev    - GQSPI controller handle
 *              busclk - bus clock
 * Return:
 *              EOK for success, errno for failure
 */
static int xqspi_cfg_busclk(xqspi_dev_t *dev, uint32_t busclk)
{
    uint32_t    cr;
    uint32_t    tap_delay_val = 0, lpbkdly_adj = 0, datadly_adj = 0;
    uint32_t    brdiv = 0;
    float       actual_freq;
    uintptr_t   tap_delay_vaddr;

    if (busclk == dev->bus_speed) return (EOK);

    /* Set clock divisor */
    brdiv = xqspi_get_brdiv(dev->input_clk, busclk);
    actual_freq = ((float)dev->input_clk / (float)(2 << brdiv));

    /* Map the IOU_TAPDLY_BYPASS register. */
    tap_delay_vaddr = (uintptr_t)mmap(NULL, XZYNQ_GQSPI_TAPDLY_REG_SIZE, PROT_READ | PROT_WRITE | PROT_NOCACHE,
                            MAP_PHYS | MAP_SHARED, NOFD, (off_t)dev->pdelay);
    if (tap_delay_vaddr == (uintptr_t)MAP_FAILED) {
        snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s:%d) mmap error %s", pthread_self(), __func__, __LINE__, strerror(errno));
        return (errno);
    }

    if (dev->pbase == XZYNQ_GQSPI_REG_ADDRESS) {
        tap_delay_val = in32(tap_delay_vaddr);

        if (actual_freq <= XZYNQ_GQSPI_40_MHZ_DRATE) { /* 0-40MHz */
            /* UG1085 Table 24-12 */
            /* Bypass clock tap delay */
            tap_delay_val |= XZYNQ_GQSPI_TAPDLY_BYPASS_ON;
        } else if (actual_freq <= XZYNQ_GQSPI_100_MHZ_DRATE) { /* 41-100MHz */
            /* UG1085 Table 24-13 */
            /* Bypass clock tap delay */
            tap_delay_val |= XZYNQ_GQSPI_TAPDLY_BYPASS_ON;
            /* Enable clock loopback with DLY1 = 0, DLY0 = 0 */
            lpbkdly_adj |= XZYNQ_GQSPI_LBKDADJ_EN;
            /* Enable data delay with DATA_DLY_ADJ = 2 */
            datadly_adj |= (XZYNQ_GQSPI_DATADLYADJ_EN | XZYNQ_GQSPI_DATADLYADJ_DLY(2));
        } else if (actual_freq <= XZYNQ_GQSPI_150_MHZ_DRATE) { /* 101-150MHz */
            /* UG1085 Table 24-14 */
            /* Enable clock tap delay */
            tap_delay_val &= ~XZYNQ_GQSPI_TAPDLY_BYPASS_ON;
            /* Enable clock loopback with DLY1 = 0, DLY0 = 0 */
            lpbkdly_adj |= XZYNQ_GQSPI_LBKDADJ_EN;
        } else {
            snor_slogf(_SLOG_INFO, ((snor_ctrl_t *)dev)->verbosity, 3,
                "Maximum bus speed is 150MHz,  actual_freq = %f.  Slay & restart with lower bus speed value.\n", actual_freq);
            munmap((void *)tap_delay_vaddr, XZYNQ_GQSPI_TAPDLY_REG_SIZE);
            return (EINVAL);
        }
    } else if (dev->pbase == VERSAL_GQSPI_REG_ADDRESS) {
        /* Reset register values to 0. */
        tap_delay_val = 0;

        /* Following the recommendations of the Versal ACAP TRM (AM011, December 20, 2019). */
        if (actual_freq <= XZYNQ_GQSPI_37_5_MHZ_DRATE) {
            /* Bypass the tap delay */
            tap_delay_val |= XZYNQ_GQSPI_TAPDLY_BYPASS_ON;
        } else if (actual_freq <= XZYNQ_GQSPI_100_MHZ_DRATE) {
            /* Bypass the tap delay */
            tap_delay_val |= XZYNQ_GQSPI_TAPDLY_BYPASS_ON;
            /* Enable clock loopback with DLY1 = 0, DLY0 = 0. */
            lpbkdly_adj |= XZYNQ_GQSPI_LBKDADJ_EN;
            /* Enable data delay with DATA_DLY_ADJ = 0. */
            datadly_adj |= XZYNQ_GQSPI_DATADLYADJ_EN;
        } else if (actual_freq <= XZYNQ_GQSPI_150_MHZ_DRATE) {
            /* Enable clock loopback with DLY1 = 1, DLY0 = 0. */
            lpbkdly_adj |= XZYNQ_GQSPI_LBKDADJ_EN | XZYNQ_GQSPI_LBKDADJ_DLY1(1);
        } else {
            snor_slogf(_SLOG_INFO, ((snor_ctrl_t *)dev)->verbosity, 3,
                "Maximum bus speed is 150MHz,  actual_freq = %f.  Slay & restart with lower bus speed value.\n", actual_freq);
            munmap((void *)tap_delay_vaddr, XZYNQ_GQSPI_TAPDLY_REG_SIZE);
            return (EINVAL);
        }
    } else {
        snor_slogf(_SLOG_ERROR, 0, 0, "(xgqspi  t%d::%s:%d) Invalid SOC", pthread_self(), __func__, __LINE__);
        munmap((void *)tap_delay_vaddr, XZYNQ_GQSPI_TAPDLY_REG_SIZE);
        return (EINVAL);
    }

    /*
     * The internal loopback clock delay feature is only active if the baud rate
     * divisor is 2 (i.e., BAUD_RATE_DIV is set to 0b000)
     */
    if (((lpbkdly_adj & XZYNQ_GQSPI_LBKDADJ_EN) != 0) && (brdiv != 0b000)) {
        snor_slogf(_SLOG_ERROR, 0, 0,
            "(xgqspi  t%d::%s) Loopback clock delay can only be enabled when baud rate divisor is 2, the current divisor is %d",
            pthread_self(), __func__, brdiv);
        munmap((void *)tap_delay_vaddr, XZYNQ_GQSPI_TAPDLY_REG_SIZE);
        return (EINVAL);
    }

    out32(tap_delay_vaddr, tap_delay_val);
    munmap((void *)tap_delay_vaddr, XZYNQ_GQSPI_TAPDLY_REG_SIZE);

    snor_slogf(_SLOG_INFO, ((snor_ctrl_t *)dev)->verbosity, 3,
        "(xgqspi  t%d::%s:%d) input clock %.2fMHz, bus clock %.2fMHz, actual clock %.2fMHz\n",
            pthread_self(), __func__, __LINE__, (float)dev->input_clk / 1000000.0, (float)busclk / 1000000.0, actual_freq / 1000000.0);

    out32(dev->vbase + XZYNQ_GQSPI_LBKDADJ_OFFSET, lpbkdly_adj);
    out32(dev->vbase + XZYNQ_GQSPI_DATADLYADJ_OFFSET, datadly_adj);

    cr = in32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET) & ~XZYNQ_GQSPI_CR_BRDIV_MASK;
    cr |= XZYNQ_GQSPI_CR_BRDIV(brdiv);
    out32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET, cr);

    dev->bus_speed = busclk;

    /*
     * Default CS delay to half busclk period (in refclks) rounded up.
     * (2 << brdiv) is the number of refclks per busclk period.
     */
    dev->cs_delay_rclks = (1 << brdiv);
    if (dev->cs_delay_rclks < 3) {
        dev->cs_delay_rclks = 3;
    }

    return (EOK);
}

/* Function: configure GQSPI controller, called once from open function
 *
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              EOK for success or EIO for failure
 */
static int xgqspi_setcfg(xqspi_dev_t *dev)
{
    uint32_t     cr = XZYNQ_GQSPI_CR_BRDIV_MAXIMUM << XZYNQ_GQSPI_CR_BRDIV_SHIFT;

    if (!(dev->ignore_clk_drvr)) {
        const int clkfd = open(XZYNQ_CLK_DEV, O_RDWR);
        if (clkfd < 0) {
            snor_slogf(_SLOG_ERROR, 0, 0,
                "(xgqspi  t%d::%s) Cannot access device %s.", pthread_self(), __func__, XZYNQ_CLK_DEV);
            snor_slogf(_SLOG_ERROR, 0, 0,
                "(xgqspi  t%d::%s) Please ensure that the clock-xzynq driver is running and then slay and restart this driver.",
                pthread_self(), __func__);
            return (EIO);
        } else {
            if (dev->pbase == VERSAL_GQSPI_REG_ADDRESS) {
                /*
                * Check if the input clock is enabled. This DCMD is currently only
                * supported by the Versal variant of the clock driver.
                */
                clk_status_t clk_status;
                clk_status.id = dev->clk_id;
                if (devctl(clkfd, DCMD_CLOCK_GET_STATUS, &clk_status, sizeof(clk_status), NULL) != EOK) {
                    snor_slogf(_SLOG_ERROR, 0, 0,
                        "(xgqspi  t%d::%s) DCMD_CLOCK_GET_STATUS call to the clock driver failed");
                    return (EIO);
                }

                if (clk_status.active != VERSAL_CLK_ENABLED) {
                    snor_slogf(_SLOG_ERROR, 0, 0,
                        "(xgqspi  t%d::%s) The QSPI input clock is disabled. The QSPI input clock must be enabled by the FSBL to use this driver.\n");
                    return (EIO);
                }
            }

            /* If input_clk was specified, try to set this value in HW. */
            if (dev->input_clk > 0) {
                if (xzynq_reconfig_input_clk(clkfd, dev) != EOK) {
                    snor_slogf(_SLOG_ERROR, 0, 0,
                        "(xgqspi  t%d::%s) xzynq_reconfig_input_clk failed."
                        "Input clock may not have been set properly.", pthread_self(), __func__);
                }
            }
            dev->input_clk = xzynq_read_input_clk(clkfd, dev);
            if (dev->input_clk == 0) {
                snor_slogf(_SLOG_ERROR, 0, 0,
                    "(xgqspi  t%d::%s) input_clk is zero.", pthread_self(), __func__);
                return (EIO);
            }
            close(clkfd);
        }
    }

    /* Enable generic instead legacy */
    out32(dev->vbase + XZYNQ_GQSPI_SEL_OFFSET, XZYNQ_GQSPI_SEL_GEN);

    /* Set default flags */
    cr |= XZYNQ_GQSPI_CR_WPHOLD_MASK | XZYNQ_GQSPI_CR_GFIFO_START_MODE_MASK;
    cr |= XZYNQ_GQSPI_CR_CPHA_MASK | XZYNQ_GQSPI_CR_CPOL_MASK;

    /* Set thresholds */
    out32(dev->vbase + XZYNQ_GQSPI_TXWR_OFFSET, dev->tx_threshold);       // Tx FIFO not full
    out32(dev->vbase + XZYNQ_GQSPI_RXWR_OFFSET, dev->rx_threshold);       // RX FIFO not empty
    out32(dev->vbase + XZYNQ_GQSPI_GTHRESH_OFFSET, dev->gfifo_threshold); // Generic FIFO not full

    /* Apply changes to configuration register */
    out32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET, cr);

    return (EOK);
}

/* Function: add command to GFIFO program queue
 * Parameters:
 *              dev      - GQSPI controller handle
 *              fifo_cmd - command to add
 * Return:
 *              none
 */
static void gqspi_add_gfifo_cmd(xqspi_dev_t *dev, uint32_t fifo_cmd)
{
    if (dev->remaining_cmds >= XZYNQ_GQSPI_DEFAULT_CMD_BUF_SIZE) {
        snor_slogf(_SLOG_ERROR, 0, 0,
                "(xgqspi  t%d::%s) command buffer overflow", pthread_self(), __func__);
    } else {
        dev->cmd_buf[dev->remaining_cmds] = fifo_cmd;
        dev->remaining_cmds++;
    }
}

/* Function: return exponent for passed size:
 * Parameters:  size    - passed size.
 *              min_exp - start value of exponent
 * Return:
 *              exponent
 */
static int gqspi_get_exp(uint32_t size, int min_exp)
{
    int     i = min_exp;

    while ((((size >> i) & 0x1) == 0) && (i >= 0)) {
        i--;
    }

    return (i);
}

/* Function: configurate HW for DMA receive.
 *
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              0 if success
 *              < 0 for errors
 */
static int gqspi_dma_config(xqspi_dev_t *dev)
{
    uint32_t    cr;
    qspi_buf    *dma_buf  = &(dev->dma_buf);
    qspi_buf    *recv_buf = &(dev->recv_buf);
    qspi_buf    *send_buf = &(dev->send_buf);
    uint32_t    receive_length = recv_buf->len;

    /* DMA only works for Rx */
    if ((send_buf->len != 0) || (receive_length < XZYNQ_GQSPI_MIN_DMA_SIZE)) return (-1);

    if ((receive_length & 0x3) != 0) {
        receive_length = (receive_length & ~0x3u) + 4;
    }

    if (receive_length > dma_buf->len) {
        if (dma_buf->len > 0) {
            if (xqspi_buf_free(dma_buf) != 0){
                snor_slogf(_SLOG_ERROR, 0, 0, "%s: Freeing dma buffer error", __func__);
                return (-1);
            }
        }

        dma_buf->len = (receive_length + XZYNQ_GQSPI_MAX_DMA_SIZE - 1) & ~(XZYNQ_GQSPI_MAX_DMA_SIZE - 1);
        if (xqspi_buf_alloc(dev, dma_buf) != EOK) {
            dma_buf->len = 0;
            return (-1);
        }
    }

    dev->mode = XZYNQ_GQSPI_DMA_MODE;

    cr = in32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET);
    cr &= ~XZYNQ_GQSPI_CR_MODE_MASK;
    cr |= XZYNQ_GQSPI_CR_MODE(XZYNQ_GQSPI_DMA_MODE);
    out32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET, cr);

    out32(dev->vbase + XZYNQ_GQSPIDMA_ADDR_OFFSET, (uint32_t)dma_buf->phys_base & 0xFFFFFFFFu);
    out32(dev->vbase + XZYNQ_GQSPIDMA_ADDR_MSB_OFFSET, (uint32_t)(dma_buf->phys_base >> 32) & 0xFFFu);

    out32(dev->vbase + XZYNQ_GQSPIDMA_SIZE_OFFSET, receive_length);

    return (0);
}

/* Function: configurate HW for IO receive
 *
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              None
 */
static void gqspi_io_config(xqspi_dev_t *dev)
{
    uint32_t cr;

    if (dev->mode == XZYNQ_GQSPI_IO_MODE) return;

    dev->mode = XZYNQ_GQSPI_IO_MODE;

    cr  = in32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET);
    cr &= ~XZYNQ_GQSPI_CR_MODE_MASK;
    cr |= XZYNQ_GQSPI_CR_MODE(XZYNQ_GQSPI_IO_MODE);
    out32(dev->vbase + XZYNQ_GQSPI_CR_OFFSET, cr);
}

/* Function: generate FIFO command for transmit required buffer,
 * and add it to General FIFO command queue.
 *
 * Parameters:
 *              dev   - GQSPI controller handle
 * Return:
 *              None
 */
static void gqspi_make_transmit_cmd(xqspi_dev_t *dev)
{
    uint32_t    fifocmd;
    uint32_t    send_bytes = dev->send_buf.len;
    int         exp_count;

    if (dev->send_buf.len == 0) return;

    fifocmd = gqspi_mkgfifo_defaultcmd(dev);
    // fifocmd = XZYNQ_GQSPI_FIFO_SPIMODE(XZYNQ_GQSPI_DEFAULT_SPI_MODE);
    fifocmd |= XZYNQ_GQSPI_FIFO_TRANSMIT | XZYNQ_GQSPI_FIFO_DATAXFER;
    fifocmd = gqspi_apply_flags(fifocmd, dev->xflags, 0);

    exp_count = 31;
    while ((exp_count = gqspi_get_exp(send_bytes, exp_count)) > XZYNQ_GQSPI_MIN_EXP) {
        fifocmd &= ~XZYNQ_GQSPI_FIFO_IMMDATA_MASK;
        fifocmd |= exp_count | XZYNQ_GQSPI_FIFO_EXPONENT;
        gqspi_add_gfifo_cmd(dev, fifocmd);
        exp_count--;
    }

    if ((send_bytes & XZYNQ_GQSPI_FIFO_IMMDATA_MASK) != 0) {
        fifocmd &= ~(XZYNQ_GQSPI_FIFO_IMMDATA_MASK |  XZYNQ_GQSPI_FIFO_EXPONENT);
        fifocmd |= send_bytes & XZYNQ_GQSPI_FIFO_IMMDATA_MASK;
        gqspi_add_gfifo_cmd(dev, fifocmd);
    }
}

/* Function: generate FIFO command for receive required buffer,
 * and add it to General FIFO command queue.
 *
 * Parameters:
 *              dev   - GQSPI controller handle
 * Return:
 *              None
 */
static void gqspi_make_receive_cmd(xqspi_dev_t *dev)
{
    uint32_t    fifocmd;
    uint32_t    requested_bytes = dev->recv_buf.len;
    int         exp_count;

    if (requested_bytes == 0) return;

    fifocmd = gqspi_mkgfifo_defaultcmd(dev);
    fifocmd |= XZYNQ_GQSPI_FIFO_RECEIVE | XZYNQ_GQSPI_FIFO_DATAXFER;
    fifocmd = gqspi_apply_flags(fifocmd, dev->xflags, 0);

    /* Calculate size with exp */
    exp_count = 31;
    while ((exp_count = gqspi_get_exp(requested_bytes, exp_count)) > XZYNQ_GQSPI_MIN_EXP) {
        fifocmd &= ~XZYNQ_GQSPI_FIFO_IMMDATA_MASK;
        fifocmd |= exp_count | XZYNQ_GQSPI_FIFO_EXPONENT;
        gqspi_add_gfifo_cmd(dev, fifocmd);
        exp_count--;
    }

    /* remaining bytes send as not-exp values */
    if ((requested_bytes & XZYNQ_GQSPI_FIFO_IMMDATA_MASK) != 0) {
        fifocmd &= ~(XZYNQ_GQSPI_FIFO_IMMDATA_MASK | XZYNQ_GQSPI_FIFO_EXPONENT);
        fifocmd |= requested_bytes & XZYNQ_GQSPI_FIFO_IMMDATA_MASK;
        gqspi_add_gfifo_cmd(dev, fifocmd);
    }
}

/* Function: clear RX FIFO
 *
 * Parameters:
 *              dev  - GQSPI controller handle
 * Return:
 *              NONE
 */
static void gqspi_clear_rx(xqspi_dev_t *dev)
{
    while (in32(dev->vbase + XZYNQ_GQSPI_ISR_OFFSET) & XZYNQ_GQSPI_IXR_RXNEMPTY_MASK) {
        in32(dev->vbase + XZYNQ_GQSPI_RXD_OFFSET);
    }
}

/* Function: add select chip cmd
 *
 * Parameters:
 *              dev   - GQSPI controller handle
 * Return:
 *              NONE
 */
static void xqspi_chip_select(xqspi_dev_t *dev)
{
    uint32_t gfifocmd = gqspi_mkgfifo_defaultcmd(dev);

    gfifocmd = gqspi_apply_flags(gfifocmd, dev->xflags, 1);

    /* CS setup time, ref clock cycles */
    gfifocmd |= dev->cs_delay_rclks;

    gqspi_add_gfifo_cmd(dev, gfifocmd);
}

/* Function: deselect chip
 *
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              NONE
 */
static void gqspi_chip_deselect(xqspi_dev_t *dev)
{
    uint32_t gfifocmd = gqspi_mkgfifo_defaultcmd(dev);

    gfifocmd = gqspi_apply_flags(gfifocmd, dev->xflags, 1);

    gfifocmd &= ~(XZYNQ_GQSPI_FIFO_CSLOWER | XZYNQ_GQSPI_FIFO_CSUPPER);

    /* CS hold time, ref clock cycles - 1 */
    gfifocmd |= dev->cs_delay_rclks + 1;

    gqspi_add_gfifo_cmd(dev, gfifocmd);
}

/* Function: implement send and receive data from/to flash
 *
 * Parameters:
 *              hdl         - flash device handle
 *              cfg         - bus configuration
 *              send_buf    - pointer to buffer with values to send(or NULL if nothing to send)
 *              recv_buf    - pointer to buffer with values to receive(or NULL if nothing)
 *              cmd_buf     - pointer to buffer with 1-byte flash commands(or NULL if nothing)
 * Return:
 *              count of readed/writed bytes
 */
static int xqspi_transfer(void *hdl, snor_cfg_t *cfg, qspi_buf *send_buf, qspi_buf *recv_buf, qspi_buf *cmd_buf)
{
    xqspi_dev_t *dev = (xqspi_dev_t *)hdl;
    int         ret = -1;
    uint32_t    i;
    uint32_t    fifocmd;
    uint32_t    ier = 0;
    uint32_t    dma_ier = 0;
    uint32_t    sum_len;

#ifdef XQSPI_NEED_MUTEX
    if (dev->ctrl.ncs > 1 && !(dev->ctrl.flags & SNOR_FLG_STRIPE)) {
        pthread_mutex_lock(&dev->mutex);
    }
#endif

    if (cfg != NULL) {
        xqspi_cfg_bus(hdl, cfg);
    }

    if (recv_buf != NULL) {
        dev->recv_buf = *recv_buf;
    } else {
        memset(&(dev->recv_buf), 0, sizeof(qspi_buf));
    }

    if (send_buf != NULL) {
        dev->send_buf = *send_buf;
    } else {
        memset(&(dev->send_buf), 0, sizeof(qspi_buf));
    }

    dev->remaining_cmds = 0;
    dev->cmd_idx = 0;

    sum_len = dev->send_buf.len + dev->recv_buf.len;

    /* Enable QSPI */
    out32(dev->vbase + XZYNQ_GQSPI_ER_OFFSET, XZYNQ_GQSPI_ER_ENABLE_MASK);

    /* Queue chip select command */
    xqspi_chip_select(dev);

    /* Instruction case */
    if (cmd_buf != NULL) {
        /* Generate and send instructions over Generic FIFO */
        fifocmd = gqspi_mkgfifo_defaultcmd(dev);
        fifocmd = gqspi_apply_flags(fifocmd, dev->xflags, 1);

        /* Send remaining commands to program GFIFO queue */
        for (i = 0; i < cmd_buf->len; i++) {
            fifocmd &= ~(XZYNQ_GQSPI_FIFO_IMMDATA_MASK);
            fifocmd |= XZYNQ_GQSPI_FIFO_TRANSMIT;
            fifocmd |= cmd_buf->offset[i];
            gqspi_add_gfifo_cmd(dev, fifocmd);
        }

        // Auto status polling was enabled
        if (dev->xflags & TRANSFER_FLAG_WAIT_WP_BIT) {
            fifocmd = gqspi_mkgfifo_defaultcmd(dev);
            fifocmd = gqspi_apply_flags(fifocmd, dev->xflags, 1);

            gqspi_add_gfifo_cmd(dev, fifocmd | XZYNQ_GQSPI_FIFO_POLL | XZYNQ_GQSPI_FIFO_RECEIVE | 0);

            out32(dev->vbase + XZYNQ_GQSPI_POLLCFG_OFFSET, ((dev->xflags & TRANSFER_FLAG_UP_DB) ?
                 (XZYNQ_GQSPI_POLLCFG_UPPER_MASK) : (XZYNQ_GQSPI_POLLCFG_LOWER_MASK)) | XZYNQ_GQSPI_POLLCFG_MASK_EN(2));
            out32(dev->vbase + XZYNQ_GQSPI_PTIMEOUT_OFFSET, 1000000);

            ier |= XZYNQ_GQSPI_IXR_PTO_MASK;
        }
    }

    /* Generate receive and transmit commands and put it into command queue */
    gqspi_make_receive_cmd(dev);
    gqspi_make_transmit_cmd(dev);

    /* Queue chip deselect command */
    gqspi_chip_deselect(dev);

    /* Use IO mode if DMA is disabled. */
    if (dev->disable_dma) {
        gqspi_io_config(dev);
    /* Try to configure transfer data over DMA, else fallback to IO mode. */
    } else {
        if (gqspi_dma_config(dev)) {
            gqspi_io_config(dev);
        }
    }

    /* Select interrupts to enable */
    if (dev->recv_buf.len) {
        if (dev->mode == XZYNQ_GQSPI_DMA_MODE) {
            dma_ier |= XZYNQ_GQSPI_DMA_IXR_DONE | XZYNQ_GQSPI_DMA_IXR_AXI_BRESP_ERR | XZYNQ_GQSPI_DMA_IXR_INVALID_APB | XZYNQ_GQSPI_DMA_IXR_FIFO_OVERFLOW;
        } else {
            ier |= XZYNQ_GQSPI_IXR_RXNEMPTY_MASK;
            ier |= XZYNQ_GQSPI_IXR_RXFULL_MASK;
        }
    }

    if (dev->send_buf.len) {
        ier |= XZYNQ_GQSPI_IXR_TXEMPTY_MASK;
    }

    /* Write transmit buffer into HW tx FIFO */
    gqspi_writetx(dev, &(dev->send_buf));

    if (dev->send_buf.len) {
        ier |= XZYNQ_GQSPI_IXR_TXNFULL_MASK;
    }

    if (dev->remaining_cmds) {
        ier |= XZYNQ_GQSPI_IXR_GFIFOEMPTY_MASK;
    }

    /* Write commands from queue into generic FIFO */
    dev->cmd_idx = gqspi_writegfifocmd(dev, dev->cmd_buf, dev->remaining_cmds);
    dev->remaining_cmds -= dev->cmd_idx;

    if (dev->remaining_cmds) {
        ier |= XZYNQ_GQSPI_IXR_GFIFONFULL_MASK;
    }

    /* Enable interrupts */
    out32(dev->vbase + XZYNQ_GQSPI_IER_OFFSET, ier);
    out32(dev->vbase + XZYNQ_GQSPIDMA_IER_OFFSET, dma_ier);

    /* Wait for completion */
    if (gqspi_wait(dev, sum_len) == EOK) {
        ret = (int)(sum_len - dev->recv_buf.len + dev->send_buf.len);
    }

    out32(dev->vbase + XZYNQ_GQSPI_ER_OFFSET, ~(uint32_t)XZYNQ_GQSPI_ER_ENABLE_MASK);

#ifdef XQSPI_NEED_MUTEX
    if (dev->ctrl.ncs > 1 && !(dev->ctrl.flags & SNOR_FLG_STRIPE)) {
        pthread_mutex_unlock(&dev->mutex);
    }
#endif

    return (ret);
}

/* Function: flush GQSPI controller DMA buffer
 *
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              NONE
 */
static void xqspi_dma_flush(xqspi_dev_t *dev)
{
    const uintptr_t base = dev->vbase;
    uint32_t        dma_unreaded_size = (in32(base + XZYNQ_GQSPIDMA_STS_OFFSET) >> 3) & 0xFF;

    out32(base + XZYNQ_GQSPI_CR_OFFSET, in32(base + XZYNQ_GQSPI_CR_OFFSET) & ~XZYNQ_GQSPI_CR_MODE_MASK);
    out32(base + XZYNQ_GQSPIDMA_SIZE_OFFSET, dma_unreaded_size);
    delay(5);
    out32(base + XZYNQ_GQSPIDMA_ISR_OFFSET, in32(base + XZYNQ_GQSPIDMA_ISR_OFFSET));
}

static const snor_func_t xqspi_func;
/* Function: open GQSPI device
 *
 * Parameters:
 *              dev - GQSPI controller handle
 * Return:
 *              EOK for success or ENODEV for failure
 */
static int xqspi_init(xqspi_dev_t *dev)
{
    uintptr_t           base;

    dev->pbase           = 0;
    dev->pdelay          = 0;
    dev->prst            = 0;
    dev->irq             = 0;
    dev->clk_id          = 0;
    dev->input_clk       = 0;
    dev->bus_speed       = 0;
    dev->bus_clock       = XZYNQ_GQSPI_MAX_DRATE;
    dev->tx_threshold    = XZYNQ_GQSPI_TX_THRESHOLD;
    dev->rx_threshold    = XZYNQ_GQSPI_RX_THRESHOLD;
    dev->gfifo_threshold = XZYNQ_GQSPI_GFIFO_THRESHOLD;
    dev->mode            = -1;
    dev->ignore_clk_drvr = 0;
    dev->disable_dma     = 0;
    dev->tpmfd           = NOFD;
    dev->dma_buf.len     = 0;

    /* check command line options */
    if (xqspi_options(dev) != EOK) goto fail1;

    base = (uintptr_t)mmap(NULL, XZYNQ_GQSPI_REG_SIZE, PROT_READ | PROT_WRITE | PROT_NOCACHE,
                            MAP_PHYS | MAP_SHARED, NOFD, (off_t)dev->pbase);
    if (base == (uintptr_t)MAP_FAILED) {
        snor_slogf(_SLOG_ERROR, 0, 0, "%s: mmap error %s", __func__, strerror (errno));
        goto fail1;
    }
    dev->vbase = base;

    /* Reset the QSPI module so we're in a known state. */
    gqspi_reset(dev);

    /* Select GQSPI */
    out32(base + XZYNQ_GQSPI_SEL_OFFSET, XZYNQ_GQSPI_SEL_GEN);

    /* Clear and disable all interrupts */
    out32(base + XZYNQ_GQSPI_ISR_OFFSET, XZYNQ_GQSPI_ISR_ALL_MASK);
    out32(base + XZYNQ_GQSPI_IDR_OFFSET, XZYNQ_GQSPI_ISR_ALL_MASK);

    /* Reset all FIFO */
    out32(base + XZYNQ_GQSPI_GCTRL_OFFSET,
                    XZYNQ_GQSPI_GCTRL_RST_GFIFO | XZYNQ_GQSPI_GCTRL_RST_RXFIFO | XZYNQ_GQSPI_GCTRL_RST_TXFIFO);

    /* Reset control register */
    out32(base + XZYNQ_GQSPI_CR_OFFSET, XZYNQ_GQSPI_CR_RESET_STATE);
    gqspi_clear_rx(dev);

    /* Disable GQSPI */
    out32(base + XZYNQ_GQSPI_ER_OFFSET, ~(uint32_t)XZYNQ_GQSPI_ER_ENABLE_MASK);

    /* Initialize DMA controller */
    out32(base + XZYNQ_GQSPIDMA_ISR_OFFSET, in32(base + XZYNQ_GQSPIDMA_ISR_OFFSET));
    out32(base + XZYNQ_GQSPIDMA_STS_OFFSET, in32(base + XZYNQ_GQSPIDMA_STS_OFFSET) |
                                XZYNQ_GQSPIDMA_STS_DONE_CNT_MASK);
    out32(base + XZYNQ_GQSPIDMA_CTRL_OFFSET, XZYNQ_GQSPI_DMA_CTRL_RESET_STATE);
    out32(base + XZYNQ_GQSPIDMA_CTRL2_OFFSET, XZYNQ_GQSPI_DMA_CTRL2_RESET_STATE);
    out32(base + XZYNQ_GQSPIDMA_IDR_OFFSET, XZYNQ_GQSPI_DMA_IXR_ALL_MASK);

    out32(base + XZYNQ_GQSPI_ER_OFFSET, XZYNQ_GQSPI_ER_ENABLE_MASK);
    xqspi_dma_flush(dev);
    out32(base + XZYNQ_GQSPI_ER_OFFSET, ~(uint32_t)XZYNQ_GQSPI_ER_ENABLE_MASK);

    if (xgqspi_setcfg(dev) != EOK) {
        goto fail2;
    }

    struct sigevent event;

    dev->sem = sem_open(SEM_ANON, 0, 0, 0);
    if (dev->sem == SEM_FAILED) {
        snor_slogf(_SLOG_ERROR, 0, 0, "%s: sem-open failed %s", __func__, strerror (errno));
        goto fail2;
    }
    SIGEV_SEM_INIT(&event, dev->sem);

    /* Attach interrupt */
    dev->iid = InterruptAttachEvent_r(dev->irq, &event, _NTO_INTR_FLAGS_TRK_MSK);

    if (dev->iid < 0) {
        snor_slogf(_SLOG_ERROR, 0, 0, "%s: InterruptAttachEvent failed (%d)", __func__, dev->iid);
        goto fail3;
    }

    memcpy(&dev->ctrl.funcs, &xqspi_func, sizeof(snor_func_t));

    dev->ctrl.hcaps |= SNOR_HCAPS_RD_1_1_1 | 
                       SNOR_HCAPS_RD_1_1_1_FAST |
                       SNOR_HCAPS_RD_1_1_2 |
                       SNOR_HCAPS_RD_1_1_4 |
                       SNOR_HCAPS_PP_1_1_1 |
                       SNOR_HCAPS_PP_1_1_2 |
                       SNOR_HCAPS_PP_1_1_4;

#ifndef XQSPI_NEED_MUTEX
    return (EOK);
#else
    /* Initialize mutex */
    if (dev->ctrl.ncs > 1 && !(dev->ctrl.flags & SNOR_FLG_STRIPE)) {
        if (pthread_mutex_init(&dev->mutex, NULL) == -1) {
            snor_slogf(_SLOG_ERROR, 0, 0,
                "(xgqspi  t%d::%s) pthread_mutex_init failed(%s)", pthread_self(), __func__, strerror(errno));
            goto fail4;
        }
    }

fail4:
    InterruptDetach(dev->iid);
#endif
fail3:
    sem_close(dev->sem);
fail2:
    munmap((void *)base, XZYNQ_GQSPI_REG_SIZE);
fail1:
    free(dev);

    return (ENODEV);
}

/* Function: open GQSPI device
 *
 * Parameters:
 *              socket - f3s socket
 *              flags
 * Return:
 *              EOK if success, or errno for failure
 */

int32_t f3s_xzynq_qspi_open(f3s_socket_t *socket, uint32_t flags)
{
    xqspi_dev_t *dev;

    if (socket->memory) return (EOK);

    /* Allocate driver handle */
    dev = (xqspi_dev_t *)snor_alloc_handle(socket, sizeof(xqspi_dev_t));
    if (dev == NULL) return (ENOMEM);

    socket->name = (unsigned char *)"XZYNQ QSPI";

    /* Only supports up to two chip select */
    if (dev->ctrl.ncs > 2) {
        snor_slogf(_SLOG_ERROR, 0, 0, "chip select number %d exceeds maximum chip select count[2]", dev->ctrl.ncs);
        free(dev);
        return (EINVAL);
    }

    /* Initialize QSPI controller */
    return (xqspi_init(dev));
}

/* Function: close GQSPI device
 *
 * Parameters:
 *              hdl - controller device handle
 * Return:
 *              EOK    if success
 *              ENODEV if device handle is NULL
 */
static int xqspi_close(void *hdl)
{
    if (hdl == NULL) return (ENODEV);

    xqspi_dev_t *dev = (xqspi_dev_t *)hdl;
    uintptr_t   base = dev->vbase;

    out32(base + XZYNQ_GQSPI_ER_OFFSET, 0);
    out32(base + XZYNQ_GQSPIDMA_IDR_OFFSET, 0xFFFFFFFF);
    out32(base + XZYNQ_GQSPI_IDR_OFFSET, 0xFFFFFFFF);
    InterruptDetach(dev->iid);
    sem_close(dev->sem);
    if (dev->dma_buf.len > 0) {
        xqspi_buf_free(&(dev->dma_buf));
    }
    munmap((void *)base, XZYNQ_GQSPI_REG_SIZE);
#ifdef XQSPI_NEED_MUTEX
    if (dev->ctrl.ncs > 1 && !(dev->ctrl.flags & SNOR_FLG_STRIPE)) {
        pthread_mutex_destroy(&dev->mutex);
    }
#endif
    free(dev);

    return (EOK);
}

/* Function: configure bus clock
 *
 * Parameters:
 *              snor - flash device handle
 *              cfg  - flash config struct
 * Return:
 *              EOK    if success, errno for failure
 */
static int xqspi_cfg_bus(snor_ctrl_t * const snor, snor_cfg_t * const cfg)
{
    xqspi_dev_t *dev = (xqspi_dev_t *)snor;
    uint32_t    xflags;

    if (cfg->clk == 0) {
        if (dev->bus_speed == 0) {
            cfg->clk = dev->bus_clock;
        } else {
            cfg->clk = dev->bus_speed;
        }
    }

    if ((cfg->clk > 0) && (cfg->clk != dev->bus_speed)) {
        if (xqspi_cfg_busclk(dev, cfg->clk) != EOK) return (EIO);
    }

    if (cfg->ncs > 1) {
        xflags = TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_BOTH);
        xflags |= TRANSFER_FLAG_LOW_DB | TRANSFER_FLAG_UP_DB;
        xflags |= TRANSFER_FLAG_STRIPE;
    } else if (cfg->cs == 0) {
        xflags = TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_LOW);
        xflags |= TRANSFER_FLAG_LOW_DB;
    } else {
        xflags = TRANSFER_FLAG_CS(TRANSFER_FLAG_CS_UP);
        xflags |= TRANSFER_FLAG_UP_DB;
    }

    switch (cfg->bus_proto) {
        case SNOR_BUSPROTO_1_1_1:
            xflags |= TRANSFER_FLAG_MODE(TRANSFER_FLAG_MODE_SPI);
            break;
        case SNOR_BUSPROTO_1_1_2:
            xflags |= TRANSFER_FLAG_MODE(TRANSFER_FLAG_MODE_DSPI);
            break;
        case SNOR_BUSPROTO_1_1_4:
            xflags |= TRANSFER_FLAG_MODE(TRANSFER_FLAG_MODE_QSPI);
            break;
        default:
            snor_slogf(_SLOG_ERROR, 0, 0,
                "(xgqspi  t%d::%s:%d) unsupported bus protocol[%x]",
                    pthread_self(), __func__, __LINE__, cfg->bus_proto);
            return (ENOTSUP);
    }

    dev->xflags = xflags;

    return (EOK);
}

static int xqspi_post_ident(struct _snor_ctrl_t *snor, int cs)
{
    return (EOK);
}

/* Function: fill command buffer (opcode + address)
 *
 * Parameters:
 *              buf    - command buffer pointer
 *              opcode - OP code
 *              addr   - address
 *              len    - address length
 * Return:
 *              NONE
 */
static void gqspi_set_cmdbuf(uint8_t *buf, uint8_t opcode, const uint32_t addr, uint8_t len)
{
    *buf++ = opcode;

    for (uint8_t i= 0; i < len; i++) {
        buf[len-i-1] = (uint8_t)((addr >> (8 * i)) & 0xFF);
    }
}

/* Function: Flash write wrapper
 *
 * Parameters:
 *              snor- flash device handle
 *              cmd - pointer to write command structure
 *              buf - write buffer pointer
 *              len - write buffer length
 * Return:
 *              count of bytes been programmed
 */
static int xqspi_write(struct _snor_ctrl_t* const snor,
                const snor_cmd_t* const cmd, uint8_t*const buf, const uint32_t len)
{
    xqspi_dev_t *dev = (xqspi_dev_t *)snor;
    int         ret;
    qspi_buf    cbuf;
    qspi_buf    sbuf;
    uint8_t     cmdb[QSPI_MAX_CMDLEN];

    gqspi_set_cmdbuf(cmdb, cmd->op->opcode, cmd->addr, cmd->op->adrlen);

    cbuf.offset = cmdb;
    cbuf.len    = cmd->op->adrlen + 1u;

    sbuf.offset = buf;
    sbuf.len    = len;

    ret = xqspi_transfer(dev, cmd->cfg, &sbuf, NULL, &cbuf);
    if (ret < 0) {
        snor_slogf(_SLOG_ERROR, 0, 0,
            "(xgqspi  t%d::%s:%d) failed to write(%x:%x)",
                pthread_self(), __func__, __LINE__, cmd->op->opcode, cmd->addr);
    }

    return (ret);
}

/* Function: Flash read wrapper
 *
 * Parameters:
 *              snor   - flash device handle
 *              cmd    - pointer to read command structure
 *              buf    - read buffer pointer
 *              len    - read buffer length
 * Return:
 *              count of bytes been read
 */
static int xqspi_read(struct _snor_ctrl_t* const snor,
                const snor_cmd_t* const cmd, uint8_t*const buf, const uint32_t len)
{
    xqspi_dev_t *dev = (xqspi_dev_t *)snor;
    int         ret;
    qspi_buf    cbuf;
    qspi_buf    rbuf;
    uint8_t     cmdb[QSPI_MAX_CMDLEN];

    gqspi_set_cmdbuf(cmdb, cmd->op->opcode, cmd->addr, cmd->op->adrlen);

    cbuf.offset = cmdb;
    cbuf.len    = cmd->op->adrlen + (cmd->op->dcycle / 8u) + 1;

    rbuf.offset = buf;
    rbuf.len    = len;

    ret = xqspi_transfer(dev, cmd->cfg, NULL, &rbuf, &cbuf);

    if (ret < 0) {
        snor_slogf(_SLOG_ERROR, 0, 0,
            "(xgqspi  t%d::%s:%d) failed to read(%x:%x)",
                pthread_self(), __func__, __LINE__, cmd->op->opcode, cmd->addr);
    }

    return (ret);
}

static const snor_func_t xqspi_func = {
    .dinit      = xqspi_close,
    .cfg_bus    = xqspi_cfg_bus,
    .post_ident = xqspi_post_ident,
    .dstripe    = NULL,   /* no de-stripe */
    .read_reg   = NULL,   /* no register specific read function */
    .write_reg  = NULL,   /* no regsiter specific write function */
    .read       = xqspi_read,
    .write      = xqspi_write
};
