/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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
 * Handles a driver-specific devctl().
 *
 * @param hdl Driver handle.
 * @param cmd Device command.
 * @param msg Message buffer.
 * @param msglen Length of message buffer in bytes.
 * @param nbytes Bytes to return (<= msglen).
 * @param info Extra status information returned by devctl.
 *
 * @return EOK when success.
 */
int lpi2c_ctl(void *const hdl, const int cmd, void *const msg, __attribute__((unused)) const int msglen,
                __attribute__((unused)) int *const nbytes, __attribute__((unused)) int *const info)
{
    lpi2c_dev_t *dev = hdl;
    lpi2c_pincfg_t cfg;

    switch (cmd) {
        /* IGNACK is required for ultra fast mode */
        case DCMD_I2C_SET_IGNACK:
            if (msg) {
                dev->nack = *(uint32_t *)msg;
                if (dev->nack) {
                    dev->regbase->mcfgr1 |= LPI2C_MCFGR1_IGNACK_MASK;
                } else {
                    dev->regbase->mcfgr1 &= ~LPI2C_MCFGR1_IGNACK_MASK;
                }
            }
            break;
        /* Reconfigures I2C pins */
        case DCMD_I2C_SET_PINCFG:
            if (msg) {
                cfg = (*(lpi2c_pincfg_t *)msg);
                dev->regbase->mcfgr1 = (dev->regbase->mcfgr1 & (~LPI2C_MCFGR1_PINCFG_MASK)) |
                                       (LPI2C_MCFGR1_PINCFG(cfg) & LPI2C_MCFGR1_PINCFG_MASK);
            }
            break;
        default:
            _i2c_error("lpi2c ctl unknown command %u", cmd);
            break;
    }
    return EOK;
}
