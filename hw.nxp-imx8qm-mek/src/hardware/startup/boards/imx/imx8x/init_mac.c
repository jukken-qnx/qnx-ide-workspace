/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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
#include <soc/nxp/imx8/common/sci/sci.h>
#include "imx_startup.h"
#include "board.h"

/* Offsets of the ENETs MAC address registers */
#define IMX_ENET_PALR 0xE4
#define IMX_ENET_PAUR 0xE8

/**
 * Function reads Ethernet MAC addresses from OCOTP fuses.
 * Obtained addresses are then written into ENETs peripherals.
 * For boards which do not have MAC address burned in fuses, do nothing and let iosock driver handle MAC
 * @param ipc       IPC handle.
 */
void imx_init_enet_mac_addr(const sc_ipc_t ipc)
{
    sc_err_t      sc_status;
    uint32_t  mac_low, mac_high;
    unsigned char enet0_mac_addr[6];
    unsigned char enet1_mac_addr[6];
    uint32_t  fuse_MAC0 = 0U;
    uint32_t  fuse_MAC1 = 0U;
    uint32_t  fuse_MAC2 = 0U;
    uint32_t  fuse_MAC3 = 0U;

    /* Read OTP fuses using SCFW API */
    sc_status = sc_misc_otp_fuse_read(ipc, IMX_SC_OCOTP_MAC0, &fuse_MAC0);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s: Can't load MAC0 otp fuse. SC status: %s\n", __func__, sc_status2str(sc_status));
    }

    sc_status = sc_misc_otp_fuse_read(ipc, IMX_SC_OCOTP_MAC1, &fuse_MAC1);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s: Can't load MAC1 otp fuse. SC status: %s\n", __func__, sc_status2str(sc_status));
    }

    sc_status = sc_misc_otp_fuse_read(ipc, IMX_SC_OCOTP_MAC2, &fuse_MAC2);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s: Can't load MAC2 otp fuse. SC status: %s\n", __func__, sc_status2str(sc_status));
    }
    sc_status = sc_misc_otp_fuse_read(ipc, IMX_SC_OCOTP_MAC3, &fuse_MAC3);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s: Can't load MAC3 otp fuse. SC status: %s\n", __func__, sc_status2str(sc_status));
    }

    if (debug_flag) {
        kprintf("Fuse MAC0: 0x%x\n", fuse_MAC0);
        kprintf("Fuse MAC1: 0x%x\n", fuse_MAC1);
        kprintf("Fuse MAC2: 0x%x\n", fuse_MAC2);
        kprintf("Fuse MAC3: 0x%x\n", fuse_MAC3);
    }

    if (fuse_MAC0) {
        /*
         * ENET0 MAC Address settings
         */
        enet0_mac_addr[0] = (unsigned char)(fuse_MAC0 & 0xFF);
        enet0_mac_addr[1] = (unsigned char)((fuse_MAC0 >> 8) & 0xFF);
        enet0_mac_addr[2] = (unsigned char)((fuse_MAC0 >> 16) & 0xFF);
        enet0_mac_addr[3] = (unsigned char)((fuse_MAC0 >> 24) & 0xFF);

        enet0_mac_addr[4] = (unsigned char)(fuse_MAC1 & 0xFF);
        enet0_mac_addr[5] = (unsigned char)((fuse_MAC1 >> 8) & 0xFF);

        /* Set MAC address into ENET0 registers  */
        mac_low = ((uint32_t)(enet0_mac_addr[0] << 24) + (uint32_t)(enet0_mac_addr[1] << 16) +
                   (uint32_t)(enet0_mac_addr[2] << 8) + (uint32_t)enet0_mac_addr[3]);
        out32(IMX_ENET0_BASE + IMX_ENET_PALR, mac_low);

        mac_high = ((uint32_t)(enet0_mac_addr[4] << 24) + (uint32_t)(enet0_mac_addr[5] << 16));
        out32(IMX_ENET0_BASE + IMX_ENET_PAUR, mac_high);

        if (debug_flag) {
            kprintf("ENET0 MAC: %b:%b:%b:%b:%b:%b\n", enet0_mac_addr[0], enet0_mac_addr[1], enet0_mac_addr[2],
                                                      enet0_mac_addr[3], enet0_mac_addr[4], enet0_mac_addr[5]);
        }
    } else {
        if (debug_flag > 1) {
            mac_low = in32(IMX_ENET0_BASE + IMX_ENET_PALR);
            mac_high = in32(IMX_ENET0_BASE + IMX_ENET_PAUR);
            kprintf("ENET0 MAC: 0x%x:0x%x\n", mac_low, mac_high);
        }
    }

    if (fuse_MAC2) {
        /*
         * ENET1 MAC Address settings
         */
        enet1_mac_addr[0] = (unsigned char)(fuse_MAC2 & 0xFF);
        enet1_mac_addr[1] = (unsigned char)((fuse_MAC2 >> 8) & 0xFF);
        enet1_mac_addr[2] = (unsigned char)((fuse_MAC2 >> 16) & 0xFF);
        enet1_mac_addr[3] = (unsigned char)((fuse_MAC2 >> 24) & 0xFF);

        enet1_mac_addr[4] = (unsigned char)(fuse_MAC3 & 0xFF);
        enet1_mac_addr[5] = (unsigned char)((fuse_MAC3 >> 8) & 0xFF);

        /* Set MAC address into related ENET1 registers  */
        mac_low = ((uint32_t)(enet1_mac_addr[0] << 24) + (uint32_t)(enet1_mac_addr[1] << 16) +
                   (uint32_t)(enet1_mac_addr[2] << 8) + (uint32_t)enet1_mac_addr[3]);
        out32(IMX_ENET1_BASE + IMX_ENET_PALR, mac_low);

        mac_high = ((uint32_t)(enet1_mac_addr[4] << 24) + (uint32_t)(enet1_mac_addr[5] << 16));
        out32(IMX_ENET1_BASE + IMX_ENET_PAUR, mac_high);

        if (debug_flag) {
            kprintf("ENET1 MAC: %b:%b:%b:%b:%b:%b\n", enet1_mac_addr[0], enet1_mac_addr[1], enet1_mac_addr[2],
                                                      enet1_mac_addr[3], enet1_mac_addr[4], enet1_mac_addr[5]);
        }
    } else {
        if (debug_flag > 1) {
            mac_low = in32(IMX_ENET1_BASE + IMX_ENET_PALR);
            mac_high = in32(IMX_ENET1_BASE + IMX_ENET_PAUR);
            kprintf("ENET1 MAC: 0x%x:0x%x\n", mac_low, mac_high);
        }
    }
}

