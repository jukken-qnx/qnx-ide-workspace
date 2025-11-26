/*
 * Copyright 2018, 2023 BlackBerry Limited.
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

#include "proto.h"

/* open() ... */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#ifdef VARIANT_versal
#include <hw/versal_clk.h>
#else
#include <hw/xzynq_clk.h>
#endif


void xzynq_reset(xzynq_dev_t* dev) {
    uint16_t ctrl_reg;

    /* Disable IRQs */
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_IDR_OFFSET, XZYNQ_XIICPS_IXR_ALL_INTR_MASK);

    /* Set max timeout */
    XZYNQ_I2C_OUT8(dev->regbase + XZYNQ_XIICPS_TIME_OUT_OFFSET, 0xFF);

    /*
     * Reset the controller:
     *     - Clear the FIFO
     *     - Clear the HOLD bit to don't hold the bus busy
     */
    ctrl_reg = in16(dev->regbase + XZYNQ_XIICPS_CR_OFFSET);
    ctrl_reg &= ~XZYNQ_XIICPS_CR_HOLD_MASK;
    ctrl_reg |= XZYNQ_XIICPS_CR_CLR_FIFO_MASK;
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_CR_OFFSET, ctrl_reg);

    /* Clear Interrupt register */
    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_ISR_OFFSET, 0xFFFF);
}

static int xzynq_configure_clock(int fd, xzynq_dev_t *dev) {
    int err;
    clk_freq_t clk_freq;

    switch(dev->physbase) {
#ifdef VARIANT_versal
        case VERSAL_PS_LPD_I2C0_BASE_ADDR:
            clk_freq.id = VERSAL_LPD_I2C0_REF_CTRL;
            break;
        case VERSAL_PS_LPD_I2C1_BASE_ADDR:
            clk_freq.id = VERSAL_LPD_I2C1_REF_CTRL;
            break;
#else
        case MPSOC_XIICPS1_BASE_ADDR:
            clk_freq.id = XZYNQ_I2C0_CTRL;
            break;
        case MPSOC_XIICPS2_BASE_ADDR:
            clk_freq.id = XZYNQ_I2C1_CTRL;
            break;
#endif
        default:
            i2c_slogf(dev->verbose, _SLOG_ERROR,
                "%s: Failed to detect which I2Cx_REF_CLK to configure based on the physbase value (0x%x)",
                __FUNCTION__, dev->physbase);
            return -1;
            break;
    }

#ifdef VARIANT_versal
    /*
     * Check if the input clock is enabled. This DCMD is currently only
     * supported by the Versal variant of the clock driver.
     */
    clk_status_t clk_status;
    clk_status.id = clk_freq.id;
    err = devctl(fd, DCMD_CLOCK_GET_STATUS, &clk_status, sizeof(clk_status), NULL);
    if (err) {
        i2c_slogf(dev->verbose, _SLOG_ERROR,
            "%s: DCMD_CLOCK_GET_STATUS failed (%s)", __FUNCTION__, strerror(errno));
        return -1;
    }

    if (clk_status.active != VERSAL_CLK_ENABLED) {
        i2c_slogf(dev->verbose, _SLOG_ERROR,
            "%s: I2Cx_REF_CLK is disabled. The clock must be enabled by the FSBL to use this driver.",
            __FUNCTION__);
        return -1;
    }
#endif

    /* Only set the reference clock if the user has specified the '-c' option. */
    if (dev->ref_clk) {
        if (dev->verbose) {
            i2c_slogf(dev->verbose, _SLOG_INFO,
            "%s: Setting the I2Cx_REF_CLK frequency to %u Hz",
            __FUNCTION__, dev->ref_clk);
        }

        clk_freq.freq = dev->ref_clk;
        err = devctl(fd, (int)DCMD_CLOCK_SET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
        if (err) {
            i2c_slogf(dev->verbose, _SLOG_ERROR,
                "%s: Failed to set the I2Cx_REF_CLK frequency",
                __FUNCTION__);
            return -1;
        }
    }

    /* Read back the actual frequency. */
    err = devctl(fd, (int)DCMD_CLOCK_GET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
    if (err) {
        i2c_slogf(dev->verbose, _SLOG_ERROR,
            "%s: Failed to read back the I2Cx_REF_CLK frequency",
            __FUNCTION__);
        return -1;
    }

    if ((dev->ref_clk) && (dev->ref_clk != clk_freq.freq)) {
        i2c_slogf(dev->verbose, _SLOG_WARNING,
            "%s: Requested I2Cx_REF_CLK frequency was %u Hz but actual frequency is %lu Hz.",
            __FUNCTION__, dev->ref_clk, clk_freq.freq);
    } else {
        if (dev->verbose) {
            i2c_slogf(dev->verbose, _SLOG_INFO,
                "%s: Detected I2Cx_REF_CLK frequency of %lu Hz",
                __FUNCTION__, clk_freq.freq);
        }
    }

    /* Store the real frequency */
    dev->ref_clk = (unsigned int)clk_freq.freq;

    return 0;
}

void * xzynq_init(int argc, char *argv[]) {
    xzynq_dev_t *dev;
    int rc;

    if (ThreadCtl( _NTO_TCTL_IO_LEVEL, (void*)_NTO_IO_LEVEL_1) == -1) {
        perror("ThreadCtl");
        return NULL;
    }

    dev = malloc(sizeof(xzynq_dev_t));
    if (dev == NULL) {
        return NULL;
    }

    if (xzynq_options(dev, argc, argv) == -1) {
        goto fail;
    }

    dev->regbase = (uintptr_t)mmap(NULL, dev->reglen, PROT_READ | PROT_WRITE | PROT_NOCACHE,
                                    MAP_PHYS | MAP_SHARED, NOFD, (off_t)dev->physbase);
    if (dev->regbase == (uintptr_t)MAP_FAILED) {
        perror("mmap");
        goto fail;
    }
    /* Don't access the board clock driver if the user has specified the '-C' option. */
    if (!dev->ignore_clock_driver) {
        int fd = open("/dev/clock", O_RDWR);
        if (fd == -1) {
            i2c_slogf(dev->verbose, _SLOG_ERROR,
                "%s: Cannot access device /dev/clock. Please ensure that the clock-xzynq or clock-versal driver is running.",
                __FUNCTION__);
            goto fail_int_attach;
        } else {
            rc = xzynq_configure_clock(fd, dev);
            close(fd);

            if (rc != 0) {
                i2c_slogf(dev->verbose, _SLOG_WARNING,
                    "%s: Failed to configure the I2Cx_REF_CLK", __FUNCTION__);
                goto fail_int_attach;
            }
        }
    } else {
        if (dev->verbose) {
            i2c_slogf(dev->verbose, _SLOG_INFO,
                "%s: Using user-specified I2Cx_REF_CLK frequency of %u Hz",
                __FUNCTION__, dev->ref_clk);
        }
    }

    /* Initialize interrupt handler */
    SIGEV_INTR_INIT(&dev->intrevent);
    dev->iid = InterruptAttachEvent(dev->intr, &dev->intrevent, 0);
    if (dev->iid == -1) {
        perror("InterruptAttachEvent");
        goto fail_int_attach;
    }

    /* Reset the i2c controller */
    xzynq_reset(dev);

    return dev;

fail_int_attach:
    munmap((void *)dev->regbase, dev->reglen);
fail:
    free(dev);
    return NULL;
}
