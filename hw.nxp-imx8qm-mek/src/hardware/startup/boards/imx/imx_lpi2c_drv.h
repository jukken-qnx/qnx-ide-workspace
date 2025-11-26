/*
 * Copyright (c) 2024-2025, BlackBerry Limited.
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
 */

#ifndef IMX_LPI2C_DRV_H_
#define IMX_LPI2C_DRV_H_

#include <stdint.h>
#include <soc/nxp/imx8/common/imx_lpi2c.h>
#include "board.h"
#include "imx_startup.h"

typedef enum {
    IMX_LPI2C_ADDR_7BIT,
    IMX_LPI2C_ADDR_10BIT
} imx_lpi2c_addr_fmt_t;

#define IMX_I2C_SCL_MAX_ERR 100

int imx_lpi2c_set_bus_speed(imx_base_t base, unsigned int input_clk, unsigned int speed, unsigned int *ospeed);
int imx_lpi2c_recv(imx_base_t base, uint16_t slave_addr, imx_lpi2c_addr_fmt_t slave_addr_fmt, uint8_t *buf,
                   unsigned int len, unsigned int stop);
int imx_lpi2c_send(const imx_base_t base, const uint16_t slave_addr, const imx_lpi2c_addr_fmt_t slave_addr_fmt, const uint8_t *buf,
                   unsigned int len, const unsigned int stop);
int imx_lpi2c_init(imx_base_t base, uint32_t source_clock, uint32_t speed, uint32_t * real_speed);

#endif /* IMX_LPI2C_DRV_H_ */
