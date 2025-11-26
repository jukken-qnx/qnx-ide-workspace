/*
 * Copyright (c) 2017, 2025, BlackBerry Limited.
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
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 * $
 */

#include <startup.h>
#include "board.h"
#include "imx_startup.h"
#include <soc/nxp/imx8/common/sci/sci.h>
#include <soc/nxp/imx8/qm/imx8_hsio.h>

/**
 * PHYX1 and PHYX2 reset function. This function must be executed prior to SATA PHY configuration.
 */
void imx_phyx1_phyx2_reset(void)
{
    uint32_t val;

    /* Reset PHYX2 */
    val = in32(IMX_HSIO_CRR_PCIEX2_BASE + IMX_HSIO_PCIEX2_CTRL2);
    val |= IMX_HSIO_PCIEX2_CTRL2_BUTTON_RST_N_MASK |
           IMX_HSIO_PCIEX2_CTRL2_PERST_N_MASK |
           IMX_HSIO_PCIEX2_CTRL2_POWER_UP_RST_N_MASK;
    out32(IMX_HSIO_CRR_PCIEX2_BASE + IMX_HSIO_PCIEX2_CTRL2, val);
    /* Reset PHYX1 */
    val = in32(IMX_HSIO_CRR_PCIEX1_BASE + IMX_HSIO_PCIEX1_CTRL2);
    val |= IMX_HSIO_PCIEX1_CTRL2_BUTTON_RST_N_MASK |
           IMX_HSIO_PCIEX1_CTRL2_PERST_N_MASK |
           IMX_HSIO_PCIEX1_CTRL2_POWER_UP_RST_N_MASK;
    out32(IMX_HSIO_CRR_PCIEX1_BASE + IMX_HSIO_PCIEX1_CTRL2, val);
}

/**
 * SATA PHY initialization.
 *
 * @retval 0  Initialization was successful.
 * @retval -1 Initialization was not successful.
 */
int32_t imx_init_sata_phy(void)
{
    uint32_t val, i = 0;

    if (debug_flag) {
        kprintf("SATA PHYX1 initialization start. \n");
    }

    /* Enable related clock gates*/
    out32(IMX_HSIO_LPCG_PHYX2_BASE, 0x22222222);
    out32(IMX_HSIO_LPCG_PHYX1_BASE, 0x22222222);

    /* Set PHY_MODE to SATA 100 MHz reference clock */
    val = in32(IMX_HSIO_CRR_PHYX1_BASE + IMX_HSIO_PHYX1_CTRL0);
    val |= 0x80000;
    out32(IMX_HSIO_CRR_PHYX1_BASE + IMX_HSIO_PHYX1_CTRL0, val);

    /* Set IOB_RXENA, PHY_X1_EPCS */
    val = in32(IMX_HSIO_CRR_MISC_BASE + IMX_HSIO_MISC_CTRL0);
    val |= IMX_HSIO_MISC_CTRL0_IOB_RXENA_MASK |
           IMX_HSIO_MISC_CTRL0_PHY_X1_EPCS_SEL_MASK;
    out32(IMX_HSIO_CRR_MISC_BASE + IMX_HSIO_MISC_CTRL0, val);

    /* Clear PHY_RESET */
    val = in32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0);
    val &= ~IMX_HSIO_SATA_CTRL0_PHY_RESET_MASK;
    out32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0, val);
    /* Set PHY_RESET, RESET*/
    val = in32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0);
    val |= IMX_HSIO_SATA_CTRL0_RESET_MASK | IMX_HSIO_SATA_CTRL0_PHY_RESET_MASK;
    out32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0, val);

    /* Wait for reset logic */
    imx_usleep(1);

    /* Clear RESET */
    val = in32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0);
    val &= ~IMX_HSIO_SATA_CTRL0_RESET_MASK;
    out32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0, val);
    /* Set RESET */
    val = in32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0);
    val |= IMX_HSIO_SATA_CTRL0_RESET_MASK;
    out32(IMX_HSIO_CRR_SATA0_BASE + IMX_HSIO_SATA_CTRL0, val);

    /* Set APB_RSTN */
    val = in32(IMX_HSIO_CRR_PHYX1_BASE + IMX_HSIO_PHYX1_CTRL0);
    val |= IMX_HSIO_PHYX1_CTRL0_APB_RSTN_MASK;
    out32(IMX_HSIO_CRR_PHYX1_BASE + IMX_HSIO_PHYX1_CTRL0, val);

    /* Wait for PHY lock  */
    for (i = 0; i < 100; i++) {
        val = in32(IMX_HSIO_CRR_PHYX1_BASE + IMX_HSIO_PHYX1_STTS0);
        val &= IMX_HSIO_PHYX1_STTS0_LANE0_TX_PLL_LOCK_MASK;
        if (val == IMX_HSIO_PHYX1_STTS0_LANE0_TX_PLL_LOCK_MASK) {
            break;
        }
        imx_usleep(1);
    }
    if (val != IMX_HSIO_PHYX1_STTS0_LANE0_TX_PLL_LOCK_MASK) {
        if (debug_flag) {
            kprintf("SATA PHYX1 TX PLL is not locked. \n");
        }
        return -1;
    }

    return 0;
}

