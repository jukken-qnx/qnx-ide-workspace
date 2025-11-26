/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2020, 2025 NXP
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

#ifndef BOARD_H_
#define BOARD_H_

#include <soc/nxp/imx8/qm/mx8m.h>
#include <soc/nxp/imx8/common/imx_lpuart.h>
#include <soc/nxp/imx8/common/imx_irqsteer.h>
#ifndef __ASM__
    #include <soc/nxp/imx8/common/sci/svc/pm/api.h>
    #include <soc/nxp/imx8/common/sci/sci_types.h>
    #include <soc/nxp/imx8/qm/imx8_acm.h>
#endif

/* Enable initialization of peripheral clocks and pads */
#define IMX_ENET_INIT_ENABLED              1
#define IMX_I2C_INIT_ENABLED               1
#define IMX_DC_INIT_ENABLED                1
#define IMX_AUDIO_INIT_ENABLED             1
#define IMX_USB_INIT_ENABLED               1
#define IMX_FLEXCAN_INIT_ENABLED           1
#define IMX_LPUART_INIT_ENABLED            1
#define IMX_ISI_CSI_INIT_ENABLED           1
#define IMX_GPIO_INIT_ENABLED              1
#define IMX_PCIE_INIT_ENABLED              1
#define IMX_MIPI_CSI_INIT_ENABLED          1
#define IMX_GPU_INIT_ENABLED               1
#define IMX_ENET_GET_MAC_ENABLED           1
#define IMX_USDHC_INIT_ENABLED             1
#define IMX_LPSPI_INIT_ENABLED             1
#define IMX_FLEXSPI_INIT_ENABLED           1
#define IMX_SATA_INIT_ENABLED              1
#define IMX_PCA6416_INIT_ENABLED           1
#define IMX_DMA_INIT_ENABLED               1
#define IMX_VPU_INIT_ENABLED               1
#define IMX_DSP_INIT_ENABLED               1
#define IMX_CAAM_INIT_ENABLED              1
#define IMX_SECO_MU_INIT_ENABLED           1

/*######################################################################################################*/
/* NOTE: Please follow the steps below to enable ARM Trusted Firmware                                   */
/*######################################################################################################*/
/*  In IPL:                                                                                             */
/*  1. In file src/hardware/ipl/boards/imx/imx8x/qm/cpu-mek/aarch64/le/extra.mk,                        */
/*     set IMX_ARM_TRUSTED_FW to 1.                                                                     */
/*------------------------------------------------------------------------------------------------------*/
/*  In Startup:                                                                                         */
/*  1. In file src/hardware/startup/boards/imx/imx8x/qm/cpu-mek/board.h,                                */
/*     Set IMX_ARM_TRUSTED_FIRMWARE_ENABLED to 1.                                                       */
/*------------------------------------------------------------------------------------------------------*/
/*  In images/Makefile file:                                                                            */
/*  1. In file images/imx8qm-cpu-mek/Makefile,                                                          */
/*     please comment line with the 'SCFW_FLAGS' variable                                               */
/*     (SCFW going to move all resources to secure partition).                                          */
/*######################################################################################################*/
/* Enables ARM Trusted Firmware support */
#define IMX_ARM_TRUSTED_FIRMWARE_ENABLED   1

/* Message Unit used for SCFW IPC calls */
#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
    #define IMX_SCU_IPC_MU                 (IMX_MU1_BASE)
#else
    #define IMX_SCU_IPC_MU                 (IMX_MU0_BASE)
#endif

/* i.MX8 MCU cores number */
#define IMX_QM_MCU_CORES_NUMBER            6
/* i.MX8QP MCU cores number */
#define IMX_QP_MCU_CORES_NUMBER            5

/* SDRAM memory configuration */
/* SDRAM0 base address */
#define IMX_SDRAM0_BASE                    0x80000000U
/* SDRAM0 size in MB */
#define IMX_SDRAM0_SIZE                    MEG(2048U)
/* SDRAM1 base address */
#define IMX_SDRAM1_BASE                    0x880000000UL
/* SDRAM1 size in MB */
/* Comment out the line below to disable memory above 4GB memory space */
#define IMX_SDRAM1_SIZE                    MEG(4096U)

/* Startup MMU configuration */
#define STARTUP_SDRAM_BASE                 (IMX_SDRAM0_BASE)
#define STARTUP_SDRAM_SIZE                 (IMX_SDRAM0_SIZE)

/* Base address for GPT driver */
#define IMX_GPT_DRV_BASE                   (IMX_GPT1_BASE)
/* GPT imx timer information (in MHz) */
#define IMX_GPT_CLOCK_FREQ                 24000000UL

/* Core counter input clock (in MHz) */
#define IMX_CNTV_CLOCK_FREQ                8000000UL

/**
 * Board information:
 * -n = board name.
 */
#define IMX_BOARD_INFO                     "-n cpu"

/* I2C expander information */
#define PORT_EXP_RST_GPIO                  (IMX_GPIO1_BASE)
#define PORT_EXP_RST_PIN                   1

#define EXP_CAN_ADDR                       0x20

/* PCA6416 registers */
#define EXP_INPUT_PORT_0_REGISTER               0x00U
#define EXP_INPUT_PORT_1_REGISTER               0x01U
#define EXP_OUTPUT_PORT_0_REGISTER              0x02U
#define EXP_OUTPUT_PORT_1_REGISTER              0x03U
#define EXP_POLARITY_INVERSION_PORT_0_REGISTER  0x04U
#define EXP_POLARITY_INVERSION_PORT_1_REGISTER  0x05U
#define EXP_CONFIGURATION_PORT_0_REGISTER       0x06U
#define EXP_CONFIGURATION_PORT_1_REGISTER       0x07U

/* IO CAN Expander output pins - port0 - Base Board */
#define BB_CAN_EXP_MLB_PWDN                     (uint8_t)0x80
#define BB_CAN_EXP_CAN2_STB_B                   (uint8_t)0x40
#define BB_CAN_EXP_CAN01_STB_B                  (uint8_t)0x20
#define BB_CAN_EXP_CAN2_EN                      (uint8_t)0x10
#define BB_CAN_EXP_CAN01_EN                     (uint8_t)0x08
#define BB_CAN_EXP_CAN2_WAKE_3V3_B              (uint8_t)0x04
#define BB_CAN_EXP_CAN1_WAKE_3V3_B              (uint8_t)0x02
#define BB_CAN_EXP_CAN0_WAKE_3V3_B              (uint8_t)0x01

/* IO CAN Expander output pins - port1 - Base Board */
#define BB_CAN_EXP_QM_MERC_EN                   0x80U
#define BB_CAN_EXP_AUD_SW1_SEL                  0x40U
#define BB_CAN_EXP_CAN2_INH3V3                  0x20U
#define BB_CAN_EXP_CAN1_INH3V3                  0x10U
#define BB_CAN_EXP_CAN0_INH3V3                  0x08U
#define BB_CAN_EXP_CAN2_ERR_B                   0x04U
#define BB_CAN_EXP_CAN1_ERR_B                   0x02U
#define BB_CAN_EXP_CAN0_ERR_B                   0x01U

/* OTP fuses */
#define IMX_SC_OCOTP_MAC0 452U
#define IMX_SC_OCOTP_MAC1 453U
#define IMX_SC_OCOTP_MAC2 454U
#define IMX_SC_OCOTP_MAC3 455U

#endif

