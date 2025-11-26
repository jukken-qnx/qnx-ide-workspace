/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018, 2020 NXP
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
 */

#include <startup.h>
#include "imx_startup.h"

#define CHIP_STRING_SIZE 30

/**
 * Get chip revision code.
 *
 * @param ipc IPC handle.
 *
 * @return  Chip revision code.
 */
uint32_t imx_get_chip_rev(const sc_ipc_t ipc)
{
    uint32_t chip_rev = 0;
    sc_err_t sc_status;

    sc_status = sc_misc_get_control(ipc, SC_R_SYSTEM, SC_C_ID, &chip_rev); /* Get chip revision */
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s: Get chip revision failed.\n", __func__);
    }
    return ((chip_rev >> 5) & 0x0F);
}

/**
 * Get chip type code.
 *
 * @param ipc IPC handle.
 *
 * @return  Chip type code.
 */
uint32_t imx_get_chip_type(const sc_ipc_t ipc)
{
    uint32_t chip_type = 0;
    sc_err_t sc_status;

    sc_status = sc_misc_get_control(ipc, SC_R_SYSTEM, SC_C_ID, &chip_type); /* Get chip type */
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s: Get chip type failed.\n", __func__);
    }
    return (chip_type & 0x1F);
}

/**
 * Print chip information: Type, revision.
 *
 * @param ipc IPC handle.
 */
void print_chip_info(const sc_ipc_t ipc)
{
    const uint32_t chip_type = imx_get_chip_type(ipc);
    const uint32_t chip_rev = imx_get_chip_rev(ipc);

    char chip_type_str[CHIP_STRING_SIZE];
    char chip_rev_str[CHIP_STRING_SIZE];

    switch (chip_type) {
        case IMX_CHIP_TYPE_QUAD_MAX:
            strcpy(chip_type_str, "QuadMax");
            break;
        case IMX_CHIP_TYPE_QUAD_X_PLUS:
            strcpy(chip_type_str, "QuadXPlus");
            break;
        case IMX_CHIP_TYPE_DUAL_X_PLUS:
            strcpy(chip_type_str, "DualXPlus");
            break;
        case IMX_CHIP_TYPE_DUAL_X_LITE:
            strcpy(chip_type_str, "DualXLite");
            break;
        default:
            strcpy(chip_type_str, "Unknown Variant");
            break;
    }
    switch (chip_rev) {
        case IMX_CHIP_REV_A:
            strcpy(chip_rev_str, "A");
            break;
        case IMX_CHIP_REV_B:
            strcpy(chip_rev_str, "B");
            break;
        case IMX_CHIP_REV_C:
            strcpy(chip_rev_str, "C");
            break;
        default:
            strcpy(chip_rev_str, "Unknown Revision");
            break;
    }
    kprintf("Detected i.MX8%s, revision %s\n", chip_type_str, chip_rev_str);
}

bool imx_is_compat(imx_startup_data_t *const startup_data)
{
    bool result;

    switch (startup_data->chip_type) {
        case IMX_CHIP_TYPE_QUAD_MAX:
            result = TRUE;
            break;
        case IMX_CHIP_TYPE_QUAD_X_PLUS:
            result = TRUE;
            break;
        default:
            result = FALSE;
            kprintf("%s: unsupported i.MX8 chip type!\n", __func__);
    }

    return result;
}

