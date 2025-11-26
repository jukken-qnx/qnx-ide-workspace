/*
 * Copyright (c) 2016, 2023, 2025, BlackBerry Limited.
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

#include "proto.h"


/**
 * Initializes I2C driver.
 *
 * @param argc Command-line arguments count.
 * @param argv Array of command-line arguments.
 *
 * @return Pointer to I2C driver device structure or NULL when fails.
 */
void *lpi2c_init(int argc, char *argv[])
{
    lpi2c_dev_t *dev;
    /* Set thread privileges */
    if (-1 == ThreadCtl(_NTO_TCTL_IO_PRIV, NULL)) {
        return NULL;
    }
    /* Allocates device structure */
    dev = calloc(sizeof(*dev), 1);
    if (!dev) {
        return NULL;
    }
    /* Parse command line options */
    if (-1 == lpi2c_options(dev, argc, argv)) {
        free(dev);
        return NULL;
    }
    if (dev->physbase == 0) {
        _i2c_error("lpi2c error : Invalid  I2C controller physical base address.");
        free(dev);
        return NULL;
    }
    /* Map peripheral registers */
    dev->regbase = mmap_device_memory(NULL, sizeof(lpi2c_t),  PROT_READ | PROT_WRITE | PROT_NOCACHE, 0, dev->physbase);
    if ((uintptr_t) dev->regbase == (uintptr_t) MAP_FAILED) {
        _i2c_error("lpi2c error : mmap_device_memory error - %s", strerror(errno));
        free(dev);
        return NULL;
    }

    /* Reset peripheral */
    lpi2c_reset(dev);
    /* Initialize peripheral */
    dev->regbase->mcfgr0 = 0;
    dev->regbase->mcfgr1 = LPI2C_MCFGR1_PINCFG(0);
    dev->regbase->mcfgr2 = 0;
    dev->regbase->mcfgr3 = 0;
    /* Watermark level 1 */
    dev->regbase->mfcr   = 1;
    /* Get TX and RX FIFO size */
    dev->txfifo = (uint8_t)(1 << (dev->regbase->param & 0xF));
    dev->rxfifo = (uint8_t)(1 << (dev->regbase->param >> LPI2C_PARAM_MRXFIFO_SHIFT));

    if (dev->int_mode) {
        /* Initialize interrupt handler */
        SIGEV_INTR_INIT(&dev->intrevent);
        dev->iid = InterruptAttachEvent(dev->intr, &dev->intrevent, _NTO_INTR_FLAGS_TRK_MSK);
        if (dev->iid == -1) {
            _i2c_error("lpi2c InterruptAttachEvent failed: %s", strerror(errno));
            munmap_device_memory(dev->regbase, sizeof(lpi2c_t));
            free(dev);
            return NULL;
        }
    }
    /* Disable all interrupts */
    dev->regbase->mier = 0;
    /* Enable I2C master mode */
    dev->regbase->mcr |= LPI2C_MCR_MEN_MASK | LPI2C_MCR_DBGEN_MASK;
    _i2c_slogf("Starting lpi2c base 0x%lx in %s mode", dev->physbase, dev->int_mode ? "interrupt" : "polling (DEPRECATED)");
#ifdef I2C_DRAIN_FIFO
    _i2c_slogf("Drain FIFO feature enabled");
#endif /* I2C_DRAIN_FIFO */
    return dev;
}
