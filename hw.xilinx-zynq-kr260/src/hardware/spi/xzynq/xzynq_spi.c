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

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "xzynq_spi.h"
#include "variant.h"
enum opt_index {D_NSS, D_BTWN, D_AFTER, D_INT, FCS, RST_ADD, RST_MASK, END};

static int process_args(xzynq_spi_t *spi, char *options)
{
    char       *value;
    int        opt = 0;
    const char *c;
    char *xzynq_opts[] = {
        [D_NSS]       = "d_nss",    /* Delay in spi_ref_clk for the length that the master mode chip select outputs are de-asserted between words when Config_reg0 [CLK_PHA], cpha = 0 */
        [D_BTWN]      = "d_btwn",   /* Delay in spi_ref_clk between one chip select de-assertion and the assertion of the next chip select */
        [D_AFTER]     = "d_after",  /* Delay in spi_ref_clk between last bit of current word and the first bit of the next word */
        [D_INT]       = "d_int",    /* Added delay in spi_ref_clk cycles between n_ss_out going low and first bit transfer */
        [FCS]         = "fcs",      /* Force chip select */
        [RST_ADD]     = "rst_paddr",/* Reset register physical address */
        [RST_MASK]    = "rst_mask", /* Reset register mask */
        [END] = NULL
    };

    if (options == NULL) {
        spi_slogf(_SLOG_INFO, "%s: No bs args passed in", __func__);
        return EOK;
    }

    while ((options != NULL) && (*options != '\0')) {
        c = options;
        opt = getsubopt(&options, xzynq_opts, &value);
        if (opt == -1) {
            spi_slogf(_SLOG_ERROR, "%s: Unsupported SPI device driver args: %s", __func__, c);
            return EINVAL;
        }

        switch (opt) {
            case D_NSS:
                spi->d_nss = (uint32_t)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: d_nss = %d", __func__, spi->d_nss);
                break;
            case D_BTWN:
                spi->d_btwn = (uint32_t)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: d_btwn = %d", __func__, spi->d_btwn);
                break;
            case D_AFTER:
                spi->d_after = (uint32_t)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: d_after = %d", __func__, spi->d_after);
                break;
            case D_INT:
                spi->d_int = (uint32_t)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: d_int = %d", __func__, spi->d_int);
                break;
            case FCS:
                spi->fcs = (int)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: fcs = %d", __func__, spi->fcs);
                break;
            case RST_ADD:
                spi->rst_paddr = (uint64_t)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: rst_paddr = 0x%x", __func__, spi->rst_paddr);
                break;
            case RST_MASK:
                spi->rst_mask = (uint32_t)strtoul(value, NULL, 0);
                spi_slogf(_SLOG_INFO, "%s: rst_mask = %lu", __func__, spi->rst_mask);
                break;
            default:
                return EINVAL;
                break;
        }
    }
    return EOK;
}

static int xzynq_configure_clocks(const int fd , xzynq_spi_t *dev)
{
    clk_freq_t clk_freq, lsbus_clk_freq;
    int err;

    switch (dev->bus_node->busno) {
        case 0:
            clk_freq.id = SPI0_REF_CTRL;
            break;
        case 1:
            clk_freq.id = SPI1_REF_CTRL;
            break;
        default:
            spi_slogf(_SLOG_ERROR, "%s: Failed to detect which SPIx_REF_CLK to configure based on the busno (0x%x)",
                                    __func__, dev->bus_node->busno);
            return EINVAL;
    }

    /* If the user specified a clock frequency, try to set it via DCMD_CLOCK_SET_FREQ. */
    if (dev->input_clk) {
        clk_freq.freq = (unsigned int)dev->input_clk;
        spi_slogf(_SLOG_INFO, "%s: Attempting to set SPI_REF_CLK to %u Hz", __func__, clk_freq.freq);
        err = devctl(fd, DCMD_CLOCK_SET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
        if (err) {
            spi_slogf(_SLOG_ERROR, "%s: set clock frequency failed!", __func__);
            return EIO;
        }
    }
    err = devctl(fd, DCMD_CLOCK_GET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
    if (err) {
        spi_slogf(_SLOG_ERROR, "%s: get clock frequency failed!", __func__);
        return EIO;
    }

    /* Enable the clock*/
    err = devctl(fd, DCMD_CLOCK_ENABLE, &clk_freq.id, sizeof(clk_freq.id), NULL);
    if (err) {
        spi_slogf(_SLOG_ERROR, "%s: can't enable the clock", __func__);
        return EIO;
    }

    if ((dev->input_clk) && (dev->input_clk != clk_freq.freq)) {
        spi_slogf(_SLOG_WARNING, "%s: Requested SPI_REF_CLK frequency was %u Hz but actual frequency is %u Hz.",
                                __func__, dev->input_clk, clk_freq.freq);
    } else {
        spi_slogf(_SLOG_INFO, "%s: Detected SPI_REF_CLK frequency of %u Hz", __func__,
                                clk_freq.freq);
    }

    /* Update dev->clock to match the actual frequency. */
    dev->input_clk = clk_freq.freq;

    /*
     * Print an error if the SPI_REF_CLK value is less than the frequency of LPD_LSBUS_CLK.
     * The frequency of SPI_REF_CLK must be greater than LPD_LSBUS_CLK for SPI to work properly.
     *
     * Source: https://forums.xilinx.com/t5/Processor-System-Design-and-AXI/Zynq-Ultrascale-PS-SPI-Minimum-Reference-Clock/td-p/1048501
     */
    lsbus_clk_freq.id = LPD_BUS_CTRL;

    err = devctl(fd, DCMD_CLOCK_GET_FREQ, &lsbus_clk_freq, sizeof(clk_freq_t), NULL);
    if (err) {
        spi_slogf(_SLOG_ERROR, "%s: Failed to check the SPI_REF_CLK frequency against the LPD_LSBUS_CLK frequency."
                                , __func__);
    } else {
        if (dev->input_clk < lsbus_clk_freq.freq) {
            spi_slogf(_SLOG_ERROR, "%s: SPI_REF_CLK (%u Hz) must be greater than LPD_LSBUS_CLK (%u Hz) for SPI to work properly.",
                                    __func__, dev->input_clk, lsbus_clk_freq.freq);
            spi_slogf(_SLOG_ERROR, "%s: SPI will likely not work as expected!", __func__);
        }
    }

    return EOK;
}

static int init_device(xzynq_spi_t *spi)
{
    uintptr_t base;
    int       status = EOK;
    int       fd;
    unsigned int reg;
    spi_bus_t *const bus = spi->bus_node;
    spi_dev_t *spi_dev = bus->devlist;

    /*
     * Map in SPI registers
     */
    base = (uintptr_t)mmap(NULL, XZYNQ_SPI_REGLEN, PROT_READ | PROT_WRITE | PROT_NOCACHE,
                            MAP_PHYS | MAP_SHARED, NOFD, (off_t)spi->pbase);
    if (base == (uintptr_t)MAP_FAILED) {
        spi_slogf(_SLOG_ERROR, "%s: Failed to map SPI registers(%s)", __func__, strerror(errno));
        return errno;
    }
    spi->vbase = base;

    /*
     * Open clock driver
     */
    fd = open("/dev/clock", O_RDWR);
    if (fd == -1) {
        spi_slogf(_SLOG_ERROR, "%s: Can't attach to /dev/clock manager. Make sure clock-xzynq is running.", __func__);
        return ENOENT;
    } else {
        status = xzynq_configure_clocks(fd, spi);
        close(fd);
        if (status != EOK) {
            spi_slogf(_SLOG_ERROR, "%s: Error configuring input clock", __func__);
            return status;
        }
    }

    xzynq_spi_reset(spi);

    /* Disable controller */
    out32(base + XZYNQ_SPI_EN_OFFSET, 0);

    /* SPI clock delay settings */
    spi->delay = ((spi->d_nss << 24) & XZYNQ_SPI_DLY_D_NSS_MASK) | ((spi->d_btwn << 16) & XZYNQ_SPI_DLY_BTWN_MASK) | \
                 ((spi->d_after << 8) & XZYNQ_SPI_DLY_AFTER_MASK) | (spi->d_int & XZYNQ_SPI_DLY_INIT_MASK);

    /*
     * Initial device configuration with defaults from config file
     */
    while (spi_dev != NULL) {
        status = xzynq_cfg(spi, spi_dev);
        if (status != EOK) {
            spi_slogf(_SLOG_ERROR, "%s: xzynq_cfg failed", __func__);
            return status;
        }
        spi_dev = spi_dev->next;
    }

    /* Clear the appropriate Interrupts if any */
    reg = in32(base + XZYNQ_SPI_ISR_OFFSET);
    out32((base + XZYNQ_SPI_ISR_OFFSET), reg);

    /* Set transfer levels */
    out32(base + XZYNQ_SPI_TXWR_OFFSET, 1);
    out32(base + XZYNQ_SPI_RXWR_OFFSET, 1);

    /* Enable controller */
    out32(base + XZYNQ_SPI_EN_OFFSET, 1);

    /* Disable interrupts */
    out32(base + XZYNQ_SPI_IDR_OFFSET, XZYNQ_SPI_IXR_ALL);

    /* Attach SPI interrupt */
    status = xzynq_attach_intr(spi);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: xzynq_attach_intr failed", __func__);
    }
    return status;
}

int spi_init(spi_bus_t *bus)
{
    xzynq_spi_t *spi = NULL;
    int status = EOK;

    if (bus == NULL) {
        spi_slogf(_SLOG_ERROR, "%s: SPI bus structure is NULL!", __func__);
        return EINVAL;
    }
    spi = calloc(1, sizeof(xzynq_spi_t));
    if (spi == NULL) {
        spi_slogf(_SLOG_ERROR, "%s: Failed to alloc memory for xzynq_spi_t", __func__);
        return ENOMEM;
    }

    /* Save spi_ctrl to driver structure */
    spi->spi_ctrl = bus->spi_ctrl;
    spi->bus_node = bus;

    /* Get other SPI driver functions */
    bus->funcs->spi_fini = xzynq_fini;
    bus->funcs->drvinfo  = xzynq_drvinfo;
    bus->funcs->devinfo  = xzynq_devinfo;
    bus->funcs->setcfg   = xzynq_setcfg;
    bus->funcs->xfer     = xzynq_xfer;

    spi->pbase = bus->pbase;
    spi->irq = bus->irq;
    spi->input_clk = bus->input_clk;

    /* Set defaults */
    spi->iid = -1;
    spi->d_nss = 0;
    spi->d_btwn = 0;
    spi->d_after = 0;
    spi->d_int = 0;
    spi->fcs = 0;
    spi->vbase = (uintptr_t)MAP_FAILED;
    spi->rst_paddr = 0;
    spi->rst_mask = 0;

    /* Process args, override the defaults */
    if (bus->bs != NULL) {
        status = process_args(spi, bus->bs);
        if (status != EOK) {
            spi_slogf(_SLOG_ERROR, "%s: process_args failed", __func__);
            xzynq_fini(spi);
            return status;
        }
    }

    /* Init SPI device */
    status = init_device(spi);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: init_device failed: %s", __func__, strerror(status));
        xzynq_fini(spi);
        return status;
    }

    /*
     * Create SPI chip select devices
     */
    status = spi_create_devs(bus->devlist);
    if (status != EOK) {
        spi_slogf(_SLOG_ERROR, "%s: spi_create_devs for %s failed", __func__, bus->devlist->devinfo.name);
        xzynq_fini(spi);
        return status;
    }

    /* Save driver structure to drvhdl */
    bus->drvhdl = spi;

    return status;
}

void xzynq_spi_reset(xzynq_spi_t const* const dev)
{
    uintptr_t rst_paddr, rst_vaddr;
    uint32_t rst_reg_val, rst_mask;

    rst_paddr = dev->rst_paddr;
    rst_mask = dev->rst_mask;
    if ((rst_paddr == 0) || (rst_mask == 0)) {
        spi_slogf(_SLOG_ERROR, "%s: Invalid Reset register address or mask. Set it in 'bs' argument", __func__, rst_paddr);
        return;
    }

    rst_vaddr = (uintptr_t)mmap(NULL, XZYNQ_SPI_RESET_REGLEN, PROT_READ | PROT_WRITE | PROT_NOCACHE,
                                MAP_PHYS | MAP_SHARED, NOFD, (off_t)rst_paddr);
    if (rst_vaddr != (uintptr_t) MAP_FAILED) {
        rst_reg_val = in32(rst_vaddr);
        rst_reg_val |= rst_mask;
        out32(rst_vaddr, rst_reg_val);

        rst_reg_val = in32(rst_vaddr);
        rst_reg_val &= ~(rst_mask);
        out32(rst_vaddr, rst_reg_val);

        munmap((void *)rst_vaddr, XZYNQ_SPI_RESET_REGLEN);
    } else {
        spi_slogf(_SLOG_ERROR, "%s: Failed to map the module reset address (0x%lx)", __func__, rst_paddr);
        return;
    }
}
