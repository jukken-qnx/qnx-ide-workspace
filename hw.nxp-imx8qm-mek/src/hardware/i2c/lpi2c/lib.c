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
 * Used by higher-level code to access the hardware-specific functions.
 *
 * @param funcs   The function table to fill in.
 * @param tabsize The size of the structure that funcs points to, in bytes.
 *
 * @return Execution status.
 * @retval 0 Success.
 */
int i2c_master_getfuncs(i2c_master_funcs_t *funcs, const int tabsize)
{
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, init, lpi2c_init, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, fini, lpi2c_fini, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, send, lpi2c_send, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, recv, lpi2c_recv, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, set_slave_addr, lpi2c_set_slave_addr, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, set_bus_speed, lpi2c_set_bus_speed, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, version_info, lpi2c_version_info, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, driver_info, lpi2c_driver_info, tabsize);
    I2C_ADD_FUNC(i2c_master_funcs_t, funcs, ctl, lpi2c_ctl, tabsize);
    return 0;
}
