/*
 * Copyright (c) 2018, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017, 2020 NXP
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
 *
 */
#include <string.h>
#include "ipl.h"
#include "imx_ipl.h"


static imx8_chip_info_t imx_chip_info = {.type    = IMX8_CHIP_TYPE_QM,
                                         .rev     = IMX8_CHIP_REV_A,
                                         .variant = IMX8_CHIP_VARIANT_NONE,
                                        };

/**
 * initialize chip information about chip i.MX8 (chip type, chip revision).
 *
 * @param ipc          IPC handle.
 * @param chip_info    Pointer to imx_chip_info_t structure variable.
 *
 * @return             0 --success and -1 --failure.
 */
int imx_init_chip_info(const sc_ipc_t ipc)
{
    uint32_t cinfo = 0U, val;
    sc_err_t sc_status;
    imx8_chip_t chip_type;

    /* Get i.MX8 chip information */
    sc_status = sc_misc_get_control(ipc, SC_R_SYSTEM, SC_C_ID, &cinfo);
    if (sc_status != SC_ERR_NONE) {
        kprintf("Get chip information failed.\n");
        return (-1);
    }

    chip_type = (imx8_chip_t)(cinfo & 0x1FU);

    /* Get i.MX8 chip variant */
    sc_status = sc_misc_otp_fuse_read(ipc, 0x06u, &val);
    if (sc_status != SC_ERR_NONE) {
        kprintf("Read chip variant information failed.\n");
        return (-1);
    }

    if (chip_type == IMX8_CHIP_TYPE_QXP) {
        if ((val & 0x0CU) == 0x0CU) {
            imx_chip_info.variant = IMX8_CHIP_VARIANT_DUAL;
        }
    } else if (chip_type == IMX8_CHIP_TYPE_QM) {
        if ((val & 0x20U) != 0U) {
            imx_chip_info.variant = IMX8_CHIP_VARIANT_QP;
        }
    } else {
        /* no operation */
    }
    imx_chip_info.type = chip_type;
    imx_chip_info.rev = (imx8_chip_rev_t)((cinfo >> 5) & 0x0FU);
    return 0;
}

/**
 * Get imx_chip_info pointer
 *
 * @return      pointer to imx_chip_info
 */

const imx8_chip_info_t *const imx_get_chip_info(void)
{
    return &imx_chip_info;
}

/**
 * Get information about chip i.MX8 (chip type, chip revision).
 *
 * @param chip_type_str  Pointer to chip type string.
 * @param chip_rev_str   Pointer to chip revision sring.
 * @param cpu_type_str   Pointer to cpu type sring.
 *
 * @return               None.
 */
void imx_get_chip_info_str(char *const chip_type_str, char *const chip_rev_str, char *const cpu_type_str)
{
    if ((chip_type_str == NULL) || (chip_rev_str == NULL) || (cpu_type_str == NULL)) return;

    switch (imx_chip_info.type) {
        case IMX8_CHIP_TYPE_QM:
            if (imx_chip_info.variant == IMX8_CHIP_VARIANT_QP) {
                strcpy(chip_type_str, "QP");
            } else {
                strcpy(chip_type_str, "QM");
            }
            strcpy(cpu_type_str, "ARM Cortex-A53/A72");
            break;
        case IMX8_CHIP_TYPE_QXP:
            strcpy(chip_type_str, "QXP");
            strcpy(cpu_type_str, "ARM Cortex-A35");
            break;
        case IMX8_CHIP_TYPE_DXP:
            strcpy(chip_type_str, "DXP");
            strcpy(cpu_type_str, "ARM Cortex-A35");
            break;
        case IMX8_CHIP_TYPE_DXL:
            strcpy(chip_type_str, "DXL");
            strcpy(cpu_type_str, "ARM Cortex-A35");
            break;
        default:
            strcpy(chip_type_str, "Unknown Variant");
            strcpy(cpu_type_str, "Unknown ARM core");
            break;
    }

    switch (imx_chip_info.rev) {
        case IMX8_CHIP_REV_A:
            strcpy(chip_rev_str, "Rev A");
            break;
        case IMX8_CHIP_REV_B:
            strcpy(chip_rev_str, "Rev B");
            break;
        case IMX8_CHIP_REV_C:
            strcpy(chip_rev_str, "Rev C");
            break;
        default:
            strcpy(chip_rev_str, "Unknown Revision");
            break;
    }
}

