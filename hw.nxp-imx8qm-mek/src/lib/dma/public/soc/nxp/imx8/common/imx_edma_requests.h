 /*
 * Copyright 2016, 2023-2025, BlackBerry Limited.
 * Copyright 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2020, 2023, 2025 NXP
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

#ifndef IMX_EDMA_REQUESTS_H_
#define IMX_EDMA_REQUESTS_H_

/**
 * @file        src/lib/dma/public/arm/imx/imx_edma_requests.h
 * @addtogroup  edma
 * @{
 */

#include <soc/nxp/imx8/common/imx_edma.h>


#define IMX_DMA0_CH_NUM                          32
#define IMX_DMA1_CH_NUM                          32
#define IMX_DMA2_CH_NUM                          32
#define IMX_DMA3_CH_NUM                          32

/** eDMA1 channel count on i.MX8QXP. */
#define IMX8XP_DMA1_CH_NUM                       16
/** eDMA3 channel count on i.MX8QXP. */
#define IMX8XP_DMA3_CH_NUM                       16
/** eDMA2 channel count on i.MX8DXL. */
#define IMX8DXL_DMA2_CH_NUM                      16
/** eDMA1 (v3) channel count on i.MX91. */
#define IMX91_DMA1_CH_NUM                        31
/** eDMA2 (v4) channel count on i.MX91. */
#define IMX91_DMA2_CH_NUM                        64
/** eDMA1 (v3) channel count on i.MX93. */
#define IMX93_DMA1_CH_NUM                        31
/** eDMA2 (v4) channel count on i.MX93. */
#define IMX93_DMA2_CH_NUM                        64
/** eDMA1 (v3) channel count on i.MX95. */
#define IMX95_DMA1_CH_NUM                        31

#define IMX_DMA_NO_ERRATA                        0
#define IMX_DMA0_ERRATA                          0
#define IMX_DMA1_ERRATA                          0
#define IMX_DMA2_ERRATA                          0
#define IMX_DMA3_ERRATA                          0

/* i.MX8 Common */
/* IMX_DMA0 */
#define IMX_DMA_REQ_LPSPI0_RX                    (imx_edma_define_request(0, 0, 448))
#define IMX_DMA_REQ_LPSPI0_TX                    (imx_edma_define_request(0, 1, 449))
#define IMX_DMA_REQ_LPSPI1_RX                    (imx_edma_define_request(0, 2, 450))
#define IMX_DMA_REQ_LPSPI1_TX                    (imx_edma_define_request(0, 3, 451))
#define IMX_DMA_REQ_LPSPI2_RX                    (imx_edma_define_request(0, 4, 452))
#define IMX_DMA_REQ_LPSPI2_TX                    (imx_edma_define_request(0, 5, 453))
#define IMX_DMA_REQ_LPSPI3_RX                    (imx_edma_define_request(0, 6, 454))
#define IMX_DMA_REQ_LPSPI3_TX                    (imx_edma_define_request(0, 7, 455))
#define IMX_DMA_REQ_EDMA_EXT_INT_0               (imx_edma_define_request(0, 30, 274))
#define IMX_DMA_REQ_EDMA_EXT_INT_1               (imx_edma_define_request(0, 31, 275))
/* IMX_DMA1 */
#define IMX_DMA_REQ_LPI2C0_RX                    (imx_edma_define_request(1, 0, 456))
#define IMX_DMA_REQ_LPI2C0_TX                    (imx_edma_define_request(1, 1, 457))
#define IMX_DMA_REQ_LPI2C1_RX                    (imx_edma_define_request(1, 2, 458))
#define IMX_DMA_REQ_LPI2C1_TX                    (imx_edma_define_request(1, 3, 459))
#define IMX_DMA_REQ_LPI2C2_RX                    (imx_edma_define_request(1, 4, 460))
#define IMX_DMA_REQ_LPI2C2_TX                    (imx_edma_define_request(1, 5, 461))
#define IMX_DMA_REQ_LPI2C3_RX                    (imx_edma_define_request(1, 6, 462))
#define IMX_DMA_REQ_LPI2C3_TX                    (imx_edma_define_request(1, 7, 463))
/* IMX_DMA2 */
#define IMX_DMA_REQ_ASRC0_PAIR_A_INPUT           (imx_edma_define_request(2, 0, 406))
#define IMX_DMA_REQ_ASRC0_PAIR_B_INPUT           (imx_edma_define_request(2, 1, 407))
#define IMX_DMA_REQ_ASRC0_PAIR_C_INPUT           (imx_edma_define_request(2, 2, 408))
#define IMX_DMA_REQ_ASRC0_PAIR_A_OUTPUT          (imx_edma_define_request(2, 3, 409))
#define IMX_DMA_REQ_ASRC0_PAIR_B_OUTPUT          (imx_edma_define_request(2, 4, 410))
#define IMX_DMA_REQ_ASRC0_PAIR_C_OUTPUT          (imx_edma_define_request(2, 5, 411))
#define IMX_DMA_REQ_ESAI0_RX                     (imx_edma_define_request(2, 6, 442))
#define IMX_DMA_REQ_ESAI0_TX                     (imx_edma_define_request(2, 7, 442))
#define IMX_DMA_REQ_SPDIF0_RX                    (imx_edma_define_request(2, 8, 489))
#define IMX_DMA_REQ_SPDIF0_TX                    (imx_edma_define_request(2, 9, 491))
#define IMX_DMA_REQ_SAI0_RX                      (imx_edma_define_request(2, 12, 347))
#define IMX_DMA_REQ_SAI0_TX                      (imx_edma_define_request(2, 13, 347))
#define IMX_DMA_REQ_SAI1_RX                      (imx_edma_define_request(2, 14, 349))
#define IMX_DMA_REQ_SAI1_TX                      (imx_edma_define_request(2, 15, 349))
#define IMX_DMA_REQ_SAI2_RX                      (imx_edma_define_request(2, 16, 351))
#define IMX_DMA_REQ_SAI3_RX                      (imx_edma_define_request(2, 17, 356))
#define IMX_DMA_REQ_GPT0_EC                      (imx_edma_define_request(2, 21, 423))
#define IMX_DMA_REQ_GPT1_EC                      (imx_edma_define_request(2, 22, 424))
#define IMX_DMA_REQ_GPT2_EC                      (imx_edma_define_request(2, 23, 425))
#define IMX_DMA_REQ_GPT3_EC                      (imx_edma_define_request(2, 24, 426))
#define IMX_DMA_REQ_GPT4_EC                      (imx_edma_define_request(2, 25, 427))
#define IMX_DMA_REQ_GPT5_EC                      (imx_edma_define_request(2, 26, 428))
/* IMX_DMA3 */
#define IMX_DMA_REQ_ASRC1_PAIR_A_INPUT           (imx_edma_define_request(3, 0, 414))
#define IMX_DMA_REQ_ASRC1_PAIR_B_INPUT           (imx_edma_define_request(3, 1, 415))
#define IMX_DMA_REQ_ASRC1_PAIR_C_INPUT           (imx_edma_define_request(3, 2, 416))
#define IMX_DMA_REQ_ASRC1_PAIR_A_OUTPUT          (imx_edma_define_request(3, 3, 417))
#define IMX_DMA_REQ_ASRC1_PAIR_B_OUTPUT          (imx_edma_define_request(3, 4, 418))
#define IMX_DMA_REQ_ASRC1_PAIR_C_OUTPUT          (imx_edma_define_request(3, 5, 419))

/* i.MX8M Specific */
#define IMX_DMA_REQ_RESERVED1_MX8M               (imx_edma_define_request(0, 8, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED2_MX8M               (imx_edma_define_request(0, 9, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED3_MX8M               (imx_edma_define_request(0, 10, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED4_MX8M               (imx_edma_define_request(0, 11, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_LPUART0_RX_MX8M              (imx_edma_define_request(0, 12, 466))
#define IMX_DMA_REQ_LPUART0_TX_MX8M              (imx_edma_define_request(0, 13, 467))
#define IMX_DMA_REQ_LPUART1_RX_MX8M              (imx_edma_define_request(0, 14, 468))
#define IMX_DMA_REQ_LPUART1_TX_MX8M              (imx_edma_define_request(0, 15, 469))
#define IMX_DMA_REQ_LPUART2_RX_MX8M              (imx_edma_define_request(0, 16, 470))
#define IMX_DMA_REQ_LPUART2_TX_MX8M              (imx_edma_define_request(0, 17, 471))
#define IMX_DMA_REQ_LPUART3_RX_MX8M              (imx_edma_define_request(0, 18, 472))
#define IMX_DMA_REQ_LPUART3_TX_MX8M              (imx_edma_define_request(0, 19, 473))
#define IMX_DMA_REQ_LPUART4_RX_MX8M              (imx_edma_define_request(0, 20, 474))
#define IMX_DMA_REQ_LPUART4_TX_MX8M              (imx_edma_define_request(0, 21, 475))
#define IMX_DMA_REQ_RESERVED5_MX8M               (imx_edma_define_request(0, 22, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED6_MX8M               (imx_edma_define_request(0, 23, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED7_MX8M               (imx_edma_define_request(0, 24, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED8_MX8M               (imx_edma_define_request(0, 25, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_EMVSIM0_RX_MX8M              (imx_edma_define_request(0, 26, 476))
#define IMX_DMA_REQ_EMVSIM0_TX_MX8M              (imx_edma_define_request(0, 27, 477))
#define IMX_DMA_REQ_EMVSIM1_RX_MX8M              (imx_edma_define_request(0, 28, 478))
#define IMX_DMA_REQ_EMVSIM1_TX_MX8M              (imx_edma_define_request(0, 29, 479))
#define IMX_DMA_REQ_LPI2C4_RX_MX8M               (imx_edma_define_request(1, 8, 464))
#define IMX_DMA_REQ_LPI2C4_TX_MX8M               (imx_edma_define_request(1, 9, 465))
#define IMX_DMA_REQ_RESERVED9_MX8M               (imx_edma_define_request(1, 10, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED10_MX8M              (imx_edma_define_request(1, 11, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FLEXSPI0_RX_MX8M             (imx_edma_define_request(1, 12, 276))
#define IMX_DMA_REQ_FLEXSPI1_RX_MX8M             (imx_edma_define_request(1, 13, 277))
#define IMX_DMA_REQ_FLEXSPI0_TX_MX8M             (imx_edma_define_request(1, 14, 278))
#define IMX_DMA_REQ_FLEXSPI1_TX_MX8M             (imx_edma_define_request(1, 15, 279))
#define IMX_DMA_REQ_ADC0_MX8M                    (imx_edma_define_request(1, 16, 396))
#define IMX_DMA_REQ_RESERVED11_MX8M              (imx_edma_define_request(1, 17, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_ADC1_MX8M                    (imx_edma_define_request(1, 18, 397))
#define IMX_DMA_REQ_RESERVED12_MX8M              (imx_edma_define_request(1, 19, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FTM0_MX8M                    (imx_edma_define_request(1, 20, 394))
#define IMX_DMA_REQ_RESERVED13_MX8M              (imx_edma_define_request(1, 21, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FTM1_MX8M                    (imx_edma_define_request(1, 22, 395))
#define IMX_DMA_REQ_RESERVED14_MX8M              (imx_edma_define_request(1, 23, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED15_MX8M              (imx_edma_define_request(1, 24, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED16_MX8M              (imx_edma_define_request(1, 25, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FLEXCAN0_MX8M                (imx_edma_define_request(1, 26, 391))
#define IMX_DMA_REQ_RESERVED17_MX8M              (imx_edma_define_request(1, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FLEXCAN1_MX8M                (imx_edma_define_request(1, 28, 392))
#define IMX_DMA_REQ_RESERVED18_MX8M              (imx_edma_define_request(1, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FLEXCAN2_MX8M                (imx_edma_define_request(1, 30, 393))
#define IMX_DMA_REQ_RESERVED19_MX8M              (imx_edma_define_request(1, 31, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_SPDIF1_RX_MX8M               (imx_edma_define_request(2, 10, 493))
#define IMX_DMA_REQ_SPDIF1_TX_MX8M               (imx_edma_define_request(2, 11, 495))
#define IMX_DMA_REQ_HDMI_RX_SAI0_RX_MX8M         (imx_edma_define_request(2, 18, 358))
#define IMX_DMA_REQ_HDMI_TX_SAI0_TX_MX8M         (imx_edma_define_request(2, 19, 360))
#define IMX_DMA_REQ_RESERVED20_MX8M              (imx_edma_define_request(2, 20, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED21_MX8M              (imx_edma_define_request(2, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED22_MX8M              (imx_edma_define_request(2, 28, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED23_MX8M              (imx_edma_define_request(2, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED24_MX8M              (imx_edma_define_request(2, 30, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED25_MX8M              (imx_edma_define_request(2, 31, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_ESAI1_RX_MX8M                (imx_edma_define_request(3, 6, 444))
#define IMX_DMA_REQ_ESAI1_TX_MX8M                (imx_edma_define_request(3, 7, 444))
#define IMX_DMA_REQ_SAI6_RX_MX8M                 (imx_edma_define_request(3, 8, 362))
#define IMX_DMA_REQ_SAI6_TX_MX8M                 (imx_edma_define_request(3, 9, 362))
#define IMX_DMA_REQ_SAI7_TX_MX8M                 (imx_edma_define_request(3, 10, 364))
#define IMX_DMA_REQ_RESERVED26_MX8M              (imx_edma_define_request(3, 11, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED27_MX8M              (imx_edma_define_request(3, 12, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED28_MX8M              (imx_edma_define_request(3, 13, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED29_MX8M              (imx_edma_define_request(3, 14, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED30_MX8M              (imx_edma_define_request(3, 15, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED31_MX8M              (imx_edma_define_request(3, 16, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED32_MX8M              (imx_edma_define_request(3, 17, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED33_MX8M              (imx_edma_define_request(3, 18, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED34_MX8M              (imx_edma_define_request(3, 19, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED35_MX8M              (imx_edma_define_request(3, 20, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED36_MX8M              (imx_edma_define_request(3, 21, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED37_MX8M              (imx_edma_define_request(3, 22, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED38_MX8M              (imx_edma_define_request(3, 23, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED39_MX8M              (imx_edma_define_request(3, 24, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED40_MX8M              (imx_edma_define_request(3, 25, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED41_MX8M              (imx_edma_define_request(3, 26, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED42_MX8M              (imx_edma_define_request(3, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED43_MX8M              (imx_edma_define_request(3, 28, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED44_MX8M              (imx_edma_define_request(3, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED45_MX8M              (imx_edma_define_request(3, 30, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED46_MX8M              (imx_edma_define_request(3, 31, IMX_DMA_COMMON_IRQ))

/* i.MX8XP Specific */
#define IMX_DMA_REQ_LPUART0_RX_MX8XP             (imx_edma_define_request(0, 8, 466))
#define IMX_DMA_REQ_LPUART0_TX_MX8XP             (imx_edma_define_request(0, 9, 467))
#define IMX_DMA_REQ_LPUART1_RX_MX8XP             (imx_edma_define_request(0, 10, 468))
#define IMX_DMA_REQ_LPUART1_TX_MX8XP             (imx_edma_define_request(0, 11, 469))
#define IMX_DMA_REQ_LPUART2_RX_MX8XP             (imx_edma_define_request(0, 12, 470))
#define IMX_DMA_REQ_LPUART2_TX_MX8XP             (imx_edma_define_request(0, 13, 471))
#define IMX_DMA_REQ_LPUART3_RX_MX8XP             (imx_edma_define_request(0, 14, 472))
#define IMX_DMA_REQ_LPUART3_TX_MX8XP             (imx_edma_define_request(0, 15, 473))
#define IMX_DMA_REQ_EDMA_EXT_INT2_MX8XP          (imx_edma_define_request(0, 16, 276))
#define IMX_DMA_REQ_EDMA_EXT_INT3_MX8XP          (imx_edma_define_request(0, 17, 277))
#define IMX_DMA_REQ_EDMA_EXT_INT4_MX8XP          (imx_edma_define_request(0, 18, 278))
#define IMX_DMA_REQ_EDMA_EXT_INT5_MX8XP          (imx_edma_define_request(0, 19, 279))
#define IMX_DMA_REQ_RESERVED0_MX8XP              (imx_edma_define_request(0, 20, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED1_MX8XP              (imx_edma_define_request(0, 21, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED2_MX8XP              (imx_edma_define_request(0, 22, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED3_MX8XP              (imx_edma_define_request(0, 23, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED4_MX8XP              (imx_edma_define_request(0, 24, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED5_MX8XP              (imx_edma_define_request(0, 25, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED6_MX8XP              (imx_edma_define_request(0, 26, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED7_MX8XP              (imx_edma_define_request(0, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED8_MX8XP              (imx_edma_define_request(0, 28, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED9_MX8XP              (imx_edma_define_request(0, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_ADC0_MX8XP                   (imx_edma_define_request(1, 8, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED10_MX8XP             (imx_edma_define_request(1, 9, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FTM0_MX8XP                   (imx_edma_define_request(1, 10, 394))
#define IMX_DMA_REQ_FTM1_MX8XP                   (imx_edma_define_request(1, 11, 395))
#define IMX_DMA_REQ_FLEXCAN0_MX8XP               (imx_edma_define_request(1, 12, 391))
#define IMX_DMA_REQ_FLEXCAN1_MX8XP               (imx_edma_define_request(1, 13, 392))
#define IMX_DMA_REQ_FLEXCAN2_MX8XP               (imx_edma_define_request(1, 14, 393))
#define IMX_DMA_REQ_RESERVED11_MX8XP             (imx_edma_define_request(1, 15, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED12_MX8XP             (imx_edma_define_request(2, 10, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED13_MX8XP             (imx_edma_define_request(2, 11, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED14_MX8XP             (imx_edma_define_request(2, 18, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED15_MX8XP             (imx_edma_define_request(2, 19, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED16_MX8XP             (imx_edma_define_request(2, 20, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED17_MX8XP             (imx_edma_define_request(2, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED18_MX8XP             (imx_edma_define_request(2, 28, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED19_MX8XP             (imx_edma_define_request(2, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED20_MX8XP             (imx_edma_define_request(2, 30, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED21_MX8XP             (imx_edma_define_request(2, 31, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED22_MX8XP             (imx_edma_define_request(3, 6, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED23_MX8XP             (imx_edma_define_request(3, 7, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_SAI4_RX_MX8XP                (imx_edma_define_request(3, 8, 362))
#define IMX_DMA_REQ_SAI4_TX_MX8XP                (imx_edma_define_request(3, 9, 362))
#define IMX_DMA_REQ_SAI5_TX_MX8XP                (imx_edma_define_request(3, 10, 364))
#define IMX_DMA_REQ_RESERVED24_MX8XP             (imx_edma_define_request(3, 11, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED25_MX8XP             (imx_edma_define_request(3, 12, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED26_MX8XP             (imx_edma_define_request(3, 13, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED27_MX8XP             (imx_edma_define_request(3, 14, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED28_MX8XP             (imx_edma_define_request(3, 15, IMX_DMA_COMMON_IRQ))

static const unsigned imx8m_edma0_requests[IMX_DMA0_CH_NUM] = {
    IMX_DMA_REQ_LPSPI0_RX      ,
    IMX_DMA_REQ_LPSPI0_TX      ,
    IMX_DMA_REQ_LPSPI1_RX      ,
    IMX_DMA_REQ_LPSPI1_TX      ,
    IMX_DMA_REQ_LPSPI2_RX      ,
    IMX_DMA_REQ_LPSPI2_TX      ,
    IMX_DMA_REQ_LPSPI3_RX      ,
    IMX_DMA_REQ_LPSPI3_TX      ,
    IMX_DMA_REQ_RESERVED1_MX8M ,
    IMX_DMA_REQ_RESERVED2_MX8M ,
    IMX_DMA_REQ_RESERVED3_MX8M ,
    IMX_DMA_REQ_RESERVED4_MX8M ,
    IMX_DMA_REQ_LPUART0_RX_MX8M,
    IMX_DMA_REQ_LPUART0_TX_MX8M,
    IMX_DMA_REQ_LPUART1_RX_MX8M,
    IMX_DMA_REQ_LPUART1_TX_MX8M,
    IMX_DMA_REQ_LPUART2_RX_MX8M,
    IMX_DMA_REQ_LPUART2_TX_MX8M,
    IMX_DMA_REQ_LPUART3_RX_MX8M,
    IMX_DMA_REQ_LPUART3_TX_MX8M,
    IMX_DMA_REQ_LPUART4_RX_MX8M,
    IMX_DMA_REQ_LPUART4_TX_MX8M,
    IMX_DMA_REQ_RESERVED5_MX8M ,
    IMX_DMA_REQ_RESERVED6_MX8M ,
    IMX_DMA_REQ_RESERVED7_MX8M ,
    IMX_DMA_REQ_RESERVED8_MX8M ,
    IMX_DMA_REQ_EMVSIM0_RX_MX8M,
    IMX_DMA_REQ_EMVSIM0_TX_MX8M,
    IMX_DMA_REQ_EMVSIM1_RX_MX8M,
    IMX_DMA_REQ_EMVSIM1_TX_MX8M,
    IMX_DMA_REQ_EDMA_EXT_INT_0,
    IMX_DMA_REQ_EDMA_EXT_INT_1,
};

static const unsigned imx8m_edma1_requests[IMX_DMA1_CH_NUM] = {
    IMX_DMA_REQ_LPI2C0_RX       ,
    IMX_DMA_REQ_LPI2C0_TX       ,
    IMX_DMA_REQ_LPI2C1_RX       ,
    IMX_DMA_REQ_LPI2C1_TX       ,
    IMX_DMA_REQ_LPI2C2_RX       ,
    IMX_DMA_REQ_LPI2C2_TX       ,
    IMX_DMA_REQ_LPI2C3_RX       ,
    IMX_DMA_REQ_LPI2C3_TX       ,
    IMX_DMA_REQ_LPI2C4_RX_MX8M  ,
    IMX_DMA_REQ_LPI2C4_TX_MX8M  ,
    IMX_DMA_REQ_RESERVED9_MX8M  ,
    IMX_DMA_REQ_RESERVED10_MX8M ,
    IMX_DMA_REQ_FLEXSPI0_RX_MX8M,
    IMX_DMA_REQ_FLEXSPI1_RX_MX8M,
    IMX_DMA_REQ_FLEXSPI0_TX_MX8M,
    IMX_DMA_REQ_FLEXSPI1_TX_MX8M,
    IMX_DMA_REQ_ADC0_MX8M       ,
    IMX_DMA_REQ_RESERVED11_MX8M ,
    IMX_DMA_REQ_ADC1_MX8M       ,
    IMX_DMA_REQ_RESERVED12_MX8M ,
    IMX_DMA_REQ_FTM0_MX8M       ,
    IMX_DMA_REQ_RESERVED13_MX8M ,
    IMX_DMA_REQ_FTM1_MX8M       ,
    IMX_DMA_REQ_RESERVED14_MX8M ,
    IMX_DMA_REQ_RESERVED15_MX8M ,
    IMX_DMA_REQ_RESERVED16_MX8M ,
    IMX_DMA_REQ_FLEXCAN0_MX8M   ,
    IMX_DMA_REQ_RESERVED17_MX8M ,
    IMX_DMA_REQ_FLEXCAN1_MX8M   ,
    IMX_DMA_REQ_RESERVED18_MX8M ,
    IMX_DMA_REQ_FLEXCAN2_MX8M   ,
    IMX_DMA_REQ_RESERVED19_MX8M ,
};

static const unsigned imx8m_edma2_requests[IMX_DMA2_CH_NUM] = {
    IMX_DMA_REQ_ASRC0_PAIR_A_INPUT  ,
    IMX_DMA_REQ_ASRC0_PAIR_B_INPUT  ,
    IMX_DMA_REQ_ASRC0_PAIR_C_INPUT  ,
    IMX_DMA_REQ_ASRC0_PAIR_A_OUTPUT ,
    IMX_DMA_REQ_ASRC0_PAIR_B_OUTPUT ,
    IMX_DMA_REQ_ASRC0_PAIR_C_OUTPUT ,
    IMX_DMA_REQ_ESAI0_RX            ,
    IMX_DMA_REQ_ESAI0_TX            ,
    IMX_DMA_REQ_SPDIF0_RX           ,
    IMX_DMA_REQ_SPDIF0_TX           ,
    IMX_DMA_REQ_SPDIF1_RX_MX8M      ,
    IMX_DMA_REQ_SPDIF1_TX_MX8M      ,
    IMX_DMA_REQ_SAI0_RX             ,
    IMX_DMA_REQ_SAI0_TX             ,
    IMX_DMA_REQ_SAI1_RX             ,
    IMX_DMA_REQ_SAI1_TX             ,
    IMX_DMA_REQ_SAI2_RX             ,
    IMX_DMA_REQ_SAI3_RX             ,
    IMX_DMA_REQ_HDMI_RX_SAI0_RX_MX8M,
    IMX_DMA_REQ_HDMI_TX_SAI0_TX_MX8M,
    IMX_DMA_REQ_RESERVED20_MX8M     ,
    IMX_DMA_REQ_GPT0_EC             ,
    IMX_DMA_REQ_GPT1_EC             ,
    IMX_DMA_REQ_GPT2_EC             ,
    IMX_DMA_REQ_GPT3_EC             ,
    IMX_DMA_REQ_GPT4_EC             ,
    IMX_DMA_REQ_GPT5_EC             ,
    IMX_DMA_REQ_RESERVED21_MX8M     ,
    IMX_DMA_REQ_RESERVED22_MX8M     ,
    IMX_DMA_REQ_RESERVED23_MX8M     ,
    IMX_DMA_REQ_RESERVED24_MX8M     ,
    IMX_DMA_REQ_RESERVED25_MX8M     ,
};

static const unsigned imx8m_edma3_requests[IMX_DMA3_CH_NUM] = {
    IMX_DMA_REQ_ASRC1_PAIR_A_INPUT ,
    IMX_DMA_REQ_ASRC1_PAIR_B_INPUT ,
    IMX_DMA_REQ_ASRC1_PAIR_C_INPUT ,
    IMX_DMA_REQ_ASRC1_PAIR_A_OUTPUT,
    IMX_DMA_REQ_ASRC1_PAIR_B_OUTPUT,
    IMX_DMA_REQ_ASRC1_PAIR_C_OUTPUT,
    IMX_DMA_REQ_ESAI1_RX_MX8M      ,
    IMX_DMA_REQ_ESAI1_TX_MX8M      ,
    IMX_DMA_REQ_SAI6_RX_MX8M       ,
    IMX_DMA_REQ_SAI6_TX_MX8M       ,
    IMX_DMA_REQ_SAI7_TX_MX8M       ,
    IMX_DMA_REQ_RESERVED26_MX8M    ,
    IMX_DMA_REQ_RESERVED27_MX8M    ,
    IMX_DMA_REQ_RESERVED28_MX8M    ,
    IMX_DMA_REQ_RESERVED29_MX8M    ,
    IMX_DMA_REQ_RESERVED30_MX8M    ,
    IMX_DMA_REQ_RESERVED31_MX8M    ,
    IMX_DMA_REQ_RESERVED32_MX8M    ,
    IMX_DMA_REQ_RESERVED33_MX8M    ,
    IMX_DMA_REQ_RESERVED34_MX8M    ,
    IMX_DMA_REQ_RESERVED35_MX8M    ,
    IMX_DMA_REQ_RESERVED36_MX8M    ,
    IMX_DMA_REQ_RESERVED37_MX8M    ,
    IMX_DMA_REQ_RESERVED38_MX8M    ,
    IMX_DMA_REQ_RESERVED39_MX8M    ,
    IMX_DMA_REQ_RESERVED40_MX8M    ,
    IMX_DMA_REQ_RESERVED41_MX8M    ,
    IMX_DMA_REQ_RESERVED42_MX8M    ,
    IMX_DMA_REQ_RESERVED43_MX8M    ,
    IMX_DMA_REQ_RESERVED44_MX8M    ,
    IMX_DMA_REQ_RESERVED45_MX8M    ,
    IMX_DMA_REQ_RESERVED46_MX8M    ,
};

static const unsigned imx8xp_edma0_requests[IMX_DMA0_CH_NUM] = {
    IMX_DMA_REQ_LPSPI0_RX           ,
    IMX_DMA_REQ_LPSPI0_TX           ,
    IMX_DMA_REQ_LPSPI1_RX           ,
    IMX_DMA_REQ_LPSPI1_TX           ,
    IMX_DMA_REQ_LPSPI2_RX           ,
    IMX_DMA_REQ_LPSPI2_TX           ,
    IMX_DMA_REQ_LPSPI3_RX           ,
    IMX_DMA_REQ_LPSPI3_TX           ,
    IMX_DMA_REQ_LPUART0_RX_MX8XP    ,
    IMX_DMA_REQ_LPUART0_TX_MX8XP    ,
    IMX_DMA_REQ_LPUART1_RX_MX8XP    ,
    IMX_DMA_REQ_LPUART1_TX_MX8XP    ,
    IMX_DMA_REQ_LPUART2_RX_MX8XP    ,
    IMX_DMA_REQ_LPUART2_TX_MX8XP    ,
    IMX_DMA_REQ_LPUART3_RX_MX8XP    ,
    IMX_DMA_REQ_LPUART3_TX_MX8XP    ,
    IMX_DMA_REQ_EDMA_EXT_INT2_MX8XP ,
    IMX_DMA_REQ_EDMA_EXT_INT3_MX8XP ,
    IMX_DMA_REQ_EDMA_EXT_INT4_MX8XP ,
    IMX_DMA_REQ_EDMA_EXT_INT5_MX8XP ,
    IMX_DMA_REQ_RESERVED0_MX8XP     ,
    IMX_DMA_REQ_RESERVED1_MX8XP     ,
    IMX_DMA_REQ_RESERVED2_MX8XP     ,
    IMX_DMA_REQ_RESERVED3_MX8XP     ,
    IMX_DMA_REQ_RESERVED4_MX8XP     ,
    IMX_DMA_REQ_RESERVED5_MX8XP     ,
    IMX_DMA_REQ_RESERVED6_MX8XP     ,
    IMX_DMA_REQ_RESERVED7_MX8XP     ,
    IMX_DMA_REQ_RESERVED8_MX8XP     ,
    IMX_DMA_REQ_RESERVED9_MX8XP     ,
    IMX_DMA_REQ_EDMA_EXT_INT_0      ,
    IMX_DMA_REQ_EDMA_EXT_INT_1      ,
};
static const unsigned imx8xp_edma1_requests[IMX8XP_DMA1_CH_NUM] = {
    IMX_DMA_REQ_LPI2C0_RX       ,
    IMX_DMA_REQ_LPI2C0_TX       ,
    IMX_DMA_REQ_LPI2C1_RX       ,
    IMX_DMA_REQ_LPI2C1_TX       ,
    IMX_DMA_REQ_LPI2C2_RX       ,
    IMX_DMA_REQ_LPI2C2_TX       ,
    IMX_DMA_REQ_LPI2C3_RX       ,
    IMX_DMA_REQ_LPI2C3_TX       ,
    IMX_DMA_REQ_ADC0_MX8XP      ,
    IMX_DMA_REQ_RESERVED10_MX8XP,
    IMX_DMA_REQ_FTM0_MX8XP      ,
    IMX_DMA_REQ_FTM1_MX8XP      ,
    IMX_DMA_REQ_FLEXCAN0_MX8XP  ,
    IMX_DMA_REQ_FLEXCAN1_MX8XP  ,
    IMX_DMA_REQ_FLEXCAN2_MX8XP  ,
    IMX_DMA_REQ_RESERVED11_MX8XP,
};
static const unsigned imx8xp_edma2_requests[IMX_DMA2_CH_NUM] = {
    IMX_DMA_REQ_ASRC0_PAIR_A_INPUT  ,
    IMX_DMA_REQ_ASRC0_PAIR_B_INPUT  ,
    IMX_DMA_REQ_ASRC0_PAIR_C_INPUT  ,
    IMX_DMA_REQ_ASRC0_PAIR_A_OUTPUT ,
    IMX_DMA_REQ_ASRC0_PAIR_B_OUTPUT ,
    IMX_DMA_REQ_ASRC0_PAIR_C_OUTPUT ,
    IMX_DMA_REQ_ESAI0_RX            ,
    IMX_DMA_REQ_ESAI0_TX            ,
    IMX_DMA_REQ_SPDIF0_RX           ,
    IMX_DMA_REQ_SPDIF0_TX           ,
    IMX_DMA_REQ_RESERVED12_MX8XP    ,
    IMX_DMA_REQ_RESERVED13_MX8XP    ,
    IMX_DMA_REQ_SAI0_RX             ,
    IMX_DMA_REQ_SAI0_TX             ,
    IMX_DMA_REQ_SAI1_RX             ,
    IMX_DMA_REQ_SAI1_TX             ,
    IMX_DMA_REQ_SAI2_RX             ,
    IMX_DMA_REQ_SAI3_RX             ,
    IMX_DMA_REQ_RESERVED14_MX8XP    ,
    IMX_DMA_REQ_RESERVED15_MX8XP    ,
    IMX_DMA_REQ_RESERVED16_MX8XP    ,
    IMX_DMA_REQ_GPT0_EC             ,
    IMX_DMA_REQ_GPT1_EC             ,
    IMX_DMA_REQ_GPT2_EC             ,
    IMX_DMA_REQ_GPT3_EC             ,
    IMX_DMA_REQ_GPT4_EC             ,
    IMX_DMA_REQ_GPT5_EC             ,
    IMX_DMA_REQ_RESERVED17_MX8XP    ,
    IMX_DMA_REQ_RESERVED18_MX8XP    ,
    IMX_DMA_REQ_RESERVED19_MX8XP    ,
    IMX_DMA_REQ_RESERVED20_MX8XP    ,
    IMX_DMA_REQ_RESERVED21_MX8XP    ,
};
static const unsigned imx8xp_edma3_requests[IMX8XP_DMA3_CH_NUM] = {
    IMX_DMA_REQ_ASRC1_PAIR_A_INPUT  ,
    IMX_DMA_REQ_ASRC1_PAIR_B_INPUT  ,
    IMX_DMA_REQ_ASRC1_PAIR_C_INPUT  ,
    IMX_DMA_REQ_ASRC1_PAIR_A_OUTPUT ,
    IMX_DMA_REQ_ASRC1_PAIR_B_OUTPUT ,
    IMX_DMA_REQ_ASRC1_PAIR_C_OUTPUT ,
    IMX_DMA_REQ_RESERVED22_MX8XP    ,
    IMX_DMA_REQ_RESERVED23_MX8XP    ,
    IMX_DMA_REQ_SAI4_RX_MX8XP       ,
    IMX_DMA_REQ_SAI4_TX_MX8XP       ,
    IMX_DMA_REQ_SAI5_TX_MX8XP       ,
    IMX_DMA_REQ_RESERVED24_MX8XP    ,
    IMX_DMA_REQ_RESERVED25_MX8XP    ,
    IMX_DMA_REQ_RESERVED26_MX8XP    ,
    IMX_DMA_REQ_RESERVED27_MX8XP    ,
    IMX_DMA_REQ_RESERVED28_MX8XP    ,
};

/* i.MX8DXL Specific */
/* IMX DMA0 */
#define IMX_DMA_REQ_ASRC0_PAIR_A_INPUT_MX8DXL     (imx_edma_define_request(0,  0, 294))
#define IMX_DMA_REQ_ASRC0_PAIR_B_INPUT_MX8DXL     (imx_edma_define_request(0,  1, 295))
#define IMX_DMA_REQ_ASRC0_PAIR_C_INPUT_MX8DXL     (imx_edma_define_request(0,  2, 296))
#define IMX_DMA_REQ_ASRC0_PAIR_A_OUTPUT_MX8DXL    (imx_edma_define_request(0,  3, 297))
#define IMX_DMA_REQ_ASRC0_PAIR_B_OUTPUT_MX8DXL    (imx_edma_define_request(0,  4, 298))
#define IMX_DMA_REQ_ASRC0_PAIR_C_OUTPUT_MX8DXL    (imx_edma_define_request(0,  5, 299))
#define IMX_DMA_REQ_RESERVED0_MX8DXL              (imx_edma_define_request(0,  6, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED1_MX8DXL              (imx_edma_define_request(0,  7, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_SPDIF0_RX_MX8DXL              (imx_edma_define_request(0,  8, 310))
#define IMX_DMA_REQ_SPDIF0_TX_MX8DXL              (imx_edma_define_request(0,  9, 311))
#define IMX_DMA_REQ_RESERVED2_MX8DXL              (imx_edma_define_request(0, 10, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED3_MX8DXL              (imx_edma_define_request(0, 11, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_SAI0_RX_MX8DXL                (imx_edma_define_request(0, 12, 221))
#define IMX_DMA_REQ_SAI0_TX_MX8DXL                (imx_edma_define_request(0, 13, 221))
#define IMX_DMA_REQ_SAI1_RX_MX8DXL                (imx_edma_define_request(0, 14, 223))
#define IMX_DMA_REQ_SAI1_TX_MX8DXL                (imx_edma_define_request(0, 15, 223))
#define IMX_DMA_REQ_SAI2_RX_MX8DXL                (imx_edma_define_request(0, 16, 225))
#define IMX_DMA_REQ_SAI3_RX_MX8DXL                (imx_edma_define_request(0, 17, 231))
#define IMX_DMA_REQ_RESERVED4_MX8DXL              (imx_edma_define_request(0, 18, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED5_MX8DXL              (imx_edma_define_request(0, 19, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED6_MX8DXL              (imx_edma_define_request(0, 20, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_GPT0_EC_MX8DXL                (imx_edma_define_request(0, 21, 300))
#define IMX_DMA_REQ_GPT1_EC_MX8DXL                (imx_edma_define_request(0, 22, 301))
#define IMX_DMA_REQ_GPT2_EC_MX8DXL                (imx_edma_define_request(0, 23, 302))
#define IMX_DMA_REQ_GPT3_EC_MX8DXL                (imx_edma_define_request(0, 24, 303))
#define IMX_DMA_REQ_RESERVED7_MX8DXL              (imx_edma_define_request(0, 25, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED8_MX8DXL              (imx_edma_define_request(0, 26, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED9_MX8DXL              (imx_edma_define_request(0, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED10_MX8DXL             (imx_edma_define_request(0, 28, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED11_MX8DXL             (imx_edma_define_request(0, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED12_MX8DXL             (imx_edma_define_request(0, 30, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED13_MX8DXL             (imx_edma_define_request(0, 31, IMX_DMA_COMMON_IRQ))

/* IMX DMA1 */
#define IMX_DMA_REQ_LPSPI0_RX_MX8DXL             (imx_edma_define_request(1,  0, 150))
#define IMX_DMA_REQ_LPSPI0_TX_MX8DXL             (imx_edma_define_request(1,  1, 150))
#define IMX_DMA_REQ_LPSPI1_RX_MX8DXL             (imx_edma_define_request(1,  2, 151))
#define IMX_DMA_REQ_LPSPI1_TX_MX8DXL             (imx_edma_define_request(1,  3, 151))
#define IMX_DMA_REQ_LPSPI2_RX_MX8DXL             (imx_edma_define_request(1,  4, 152))
#define IMX_DMA_REQ_LPSPI2_TX_MX8DXL             (imx_edma_define_request(1,  5, 152))
#define IMX_DMA_REQ_LPSPI3_RX_MX8DXL             (imx_edma_define_request(1,  6, 153))
#define IMX_DMA_REQ_LPSPI3_TX_MX8DXL             (imx_edma_define_request(1,  7, 153))
#define IMX_DMA_REQ_LPUART0_RX_MX8DXL            (imx_edma_define_request(1,  8, 158))
#define IMX_DMA_REQ_LPUART0_TX_MX8DXL            (imx_edma_define_request(1,  9, 158))
#define IMX_DMA_REQ_LPUART1_RX_MX8DXL            (imx_edma_define_request(1, 10, 159))
#define IMX_DMA_REQ_LPUART1_TX_MX8DXL            (imx_edma_define_request(1, 11, 159))
#define IMX_DMA_REQ_LPUART2_RX_MX8DXL            (imx_edma_define_request(1, 12, 160))
#define IMX_DMA_REQ_LPUART2_TX_MX8DXL            (imx_edma_define_request(1, 13, 160))
#define IMX_DMA_REQ_LPUART3_RX_MX8DXL            (imx_edma_define_request(1, 14, 161))
#define IMX_DMA_REQ_LPUART3_TX_MX8DXL            (imx_edma_define_request(1, 15, 161))
#define IMX_DMA_REQ_FLEXSPI0_RX_MX8DXL           (imx_edma_define_request(1, 16, 182))
#define IMX_DMA_REQ_FLEXSPI1_RX_MX8DXL           (imx_edma_define_request(1, 17, 183))
#define IMX_DMA_REQ_FLEXSPI0_TX_MX8DXL           (imx_edma_define_request(1, 18, 184))
#define IMX_DMA_REQ_FLEXSPI1_TX_MX8DXL           (imx_edma_define_request(1, 19, 185))
#define IMX_DMA_REQ_RESERVED25_MX8DXL            (imx_edma_define_request(1, 20, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED14_MX8DXL            (imx_edma_define_request(1, 21, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED15_MX8DXL            (imx_edma_define_request(1, 22, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED16_MX8DXL            (imx_edma_define_request(1, 23, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED17_MX8DXL            (imx_edma_define_request(1, 24, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED18_MX8DXL            (imx_edma_define_request(1, 25, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED19_MX8DXL            (imx_edma_define_request(1, 26, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED20_MX8DXL            (imx_edma_define_request(1, 27, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED21_MX8DXL            (imx_edma_define_request(1, 28, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_RESERVED22_MX8DXL            (imx_edma_define_request(1, 29, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_EXTERNAL0_MX8DXL             (imx_edma_define_request(1, 30, 180))
#define IMX_DMA_REQ_EXTERNAL1_MX8DXL             (imx_edma_define_request(1, 31, 181))

/* IMX DMA2 */
#define IMX_DMA_REQ_LPI2C0_RX_MX8DXL             (imx_edma_define_request(2,  0, 154))
#define IMX_DMA_REQ_LPI2C0_TX_MX8DXL             (imx_edma_define_request(2,  1, 154))
#define IMX_DMA_REQ_LPI2C1_RX_MX8DXL             (imx_edma_define_request(2,  2, 155))
#define IMX_DMA_REQ_LPI2C1_TX_MX8DXL             (imx_edma_define_request(2,  3, 155))
#define IMX_DMA_REQ_LPI2C2_RX_MX8DXL             (imx_edma_define_request(2,  4, 156))
#define IMX_DMA_REQ_LPI2C2_TX_MX8DXL             (imx_edma_define_request(2,  5, 156))
#define IMX_DMA_REQ_LPI2C3_RX_MX8DXL             (imx_edma_define_request(2,  6, 157))
#define IMX_DMA_REQ_LPI2C3_TX_MX8DXL             (imx_edma_define_request(2,  7, 157))
#define IMX_DMA_REQ_ADC0_MX8DXL                  (imx_edma_define_request(2,  8, 178))
#define IMX_DMA_REQ_RESERVED23_MX8DXL            (imx_edma_define_request(2,  9, IMX_DMA_COMMON_IRQ))
#define IMX_DMA_REQ_FTM0_MX8DXL                  (imx_edma_define_request(2, 10, 176))
#define IMX_DMA_REQ_FTM1_MX8DXL                  (imx_edma_define_request(2, 11, 177))
#define IMX_DMA_REQ_FLEXCAN0_MX8DXL              (imx_edma_define_request(2, 12, 173))
#define IMX_DMA_REQ_FLEXCAN1_MX8DXL              (imx_edma_define_request(2, 13, 174))
#define IMX_DMA_REQ_FLEXCAN2_MX8DXL              (imx_edma_define_request(2, 14, 175))
#define IMX_DMA_REQ_RESERVED24_MX8DXL            (imx_edma_define_request(2, 15, IMX_DMA_COMMON_IRQ))

/* IMX8MP DMA1 */
#define IMX_DMA_REQ_RESERVED0_MX8MP              (imx_edma_define_request(0, 0, (132 + 32)))
#define IMX_DMA_REQ_RESERVED1_MX8MP              (imx_edma_define_request(0, 1, (132 + 32)))
#define IMX_DMA_REQ_RESERVED2_MX8MP              (imx_edma_define_request(0, 2, (132 + 32)))
#define IMX_DMA_REQ_RESERVED3_MX8MP              (imx_edma_define_request(0, 3, (132 + 32)))
#define IMX_DMA_REQ_RESERVED4_MX8MP              (imx_edma_define_request(0, 4, (132 + 32)))
#define IMX_DMA_REQ_RESERVED5_MX8MP              (imx_edma_define_request(0, 5, (132 + 32)))
#define IMX_DMA_REQ_RESERVED6_MX8MP              (imx_edma_define_request(0, 6, (132 + 32)))
#define IMX_DMA_REQ_RESERVED7_MX8MP              (imx_edma_define_request(0, 7, (132 + 32)))
#define IMX_DMA_REQ_RESERVED8_MX8MP              (imx_edma_define_request(0, 8, (132 + 32)))
#define IMX_DMA_REQ_RESERVED9_MX8MP              (imx_edma_define_request(0, 9, (132 + 32)))
#define IMX_DMA_REQ_RESERVED10_MX8MP             (imx_edma_define_request(0, 10, (132 + 32)))
#define IMX_DMA_REQ_RESERVED11_MX8MP             (imx_edma_define_request(0, 11, (132 + 32)))
#define IMX_DMA_REQ_RESERVED12_MX8MP             (imx_edma_define_request(0, 12, (132 + 32)))
#define IMX_DMA_REQ_RESERVED13_MX8MP             (imx_edma_define_request(0, 13, (132 + 32)))
#define IMX_DMA_REQ_RESERVED14_MX8MP             (imx_edma_define_request(0, 14, (132 + 32)))
#define IMX_DMA_REQ_RESERVED15_MX8MP             (imx_edma_define_request(0, 15, (132 + 32)))

#define IMX_DMA_REQ_RESERVED16_MX8MP             (imx_edma_define_request(0, 16, (133 + 32)))
#define IMX_DMA_REQ_RESERVED17_MX8MP             (imx_edma_define_request(0, 17, (133 + 32)))
#define IMX_DMA_REQ_RESERVED18_MX8MP             (imx_edma_define_request(0, 18, (133 + 32)))
#define IMX_DMA_REQ_RESERVED19_MX8MP             (imx_edma_define_request(0, 19, (133 + 32)))
#define IMX_DMA_REQ_RESERVED20_MX8MP             (imx_edma_define_request(0, 20, (133 + 32)))
#define IMX_DMA_REQ_RESERVED21_MX8MP             (imx_edma_define_request(0, 21, (133 + 32)))
#define IMX_DMA_REQ_RESERVED22_MX8MP             (imx_edma_define_request(0, 22, (133 + 32)))
#define IMX_DMA_REQ_RESERVED23_MX8MP             (imx_edma_define_request(0, 23, (133 + 32)))
#define IMX_DMA_REQ_RESERVED24_MX8MP             (imx_edma_define_request(0, 24, (133 + 32)))
#define IMX_DMA_REQ_RESERVED25_MX8MP             (imx_edma_define_request(0, 25, (133 + 32)))
#define IMX_DMA_REQ_RESERVED26_MX8MP             (imx_edma_define_request(0, 26, (133 + 32)))
#define IMX_DMA_REQ_RESERVED27_MX8MP             (imx_edma_define_request(0, 27, (133 + 32)))
#define IMX_DMA_REQ_RESERVED28_MX8MP             (imx_edma_define_request(0, 28, (133 + 32)))
#define IMX_DMA_REQ_RESERVED29_MX8MP             (imx_edma_define_request(0, 29, (133 + 32)))
#define IMX_DMA_REQ_RESERVED30_MX8MP             (imx_edma_define_request(0, 30, (133 + 32)))
#define IMX_DMA_REQ_RESERVED31_MX8MP             (imx_edma_define_request(0, 31, (133 + 32)))

static const unsigned imx8dxl_edma0_requests[IMX_DMA0_CH_NUM] = {
    IMX_DMA_REQ_ASRC0_PAIR_A_INPUT_MX8DXL  ,
    IMX_DMA_REQ_ASRC0_PAIR_B_INPUT_MX8DXL  ,
    IMX_DMA_REQ_ASRC0_PAIR_C_INPUT_MX8DXL  ,
    IMX_DMA_REQ_ASRC0_PAIR_A_OUTPUT_MX8DXL ,
    IMX_DMA_REQ_ASRC0_PAIR_B_OUTPUT_MX8DXL ,
    IMX_DMA_REQ_ASRC0_PAIR_C_OUTPUT_MX8DXL ,
    IMX_DMA_REQ_RESERVED0_MX8DXL           ,
    IMX_DMA_REQ_RESERVED1_MX8DXL           ,
    IMX_DMA_REQ_SPDIF0_RX_MX8DXL           ,
    IMX_DMA_REQ_SPDIF0_TX_MX8DXL           ,
    IMX_DMA_REQ_RESERVED2_MX8DXL           ,
    IMX_DMA_REQ_RESERVED3_MX8DXL           ,
    IMX_DMA_REQ_SAI0_RX_MX8DXL             ,
    IMX_DMA_REQ_SAI0_TX_MX8DXL             ,
    IMX_DMA_REQ_SAI1_RX_MX8DXL             ,
    IMX_DMA_REQ_SAI1_TX_MX8DXL             ,
    IMX_DMA_REQ_SAI2_RX_MX8DXL             ,
    IMX_DMA_REQ_SAI3_RX_MX8DXL             ,
    IMX_DMA_REQ_RESERVED4_MX8DXL           ,
    IMX_DMA_REQ_RESERVED5_MX8DXL           ,
    IMX_DMA_REQ_RESERVED6_MX8DXL           ,
    IMX_DMA_REQ_GPT0_EC_MX8DXL             ,
    IMX_DMA_REQ_GPT1_EC_MX8DXL             ,
    IMX_DMA_REQ_GPT2_EC_MX8DXL             ,
    IMX_DMA_REQ_GPT3_EC_MX8DXL             ,
    IMX_DMA_REQ_RESERVED7_MX8DXL           ,
    IMX_DMA_REQ_RESERVED8_MX8DXL           ,
    IMX_DMA_REQ_RESERVED9_MX8DXL           ,
    IMX_DMA_REQ_RESERVED10_MX8DXL          ,
    IMX_DMA_REQ_RESERVED11_MX8DXL          ,
    IMX_DMA_REQ_RESERVED12_MX8DXL          ,
    IMX_DMA_REQ_RESERVED13_MX8DXL
};

static const unsigned imx8dxl_edma1_requests[IMX_DMA1_CH_NUM] = {
    IMX_DMA_REQ_LPSPI0_RX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI0_TX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI1_RX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI1_TX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI2_RX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI2_TX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI3_RX_MX8DXL   ,
    IMX_DMA_REQ_LPSPI3_TX_MX8DXL   ,
    IMX_DMA_REQ_LPUART0_RX_MX8DXL  ,
    IMX_DMA_REQ_LPUART0_TX_MX8DXL  ,
    IMX_DMA_REQ_LPUART1_RX_MX8DXL  ,
    IMX_DMA_REQ_LPUART1_TX_MX8DXL  ,
    IMX_DMA_REQ_LPUART2_RX_MX8DXL  ,
    IMX_DMA_REQ_LPUART2_TX_MX8DXL  ,
    IMX_DMA_REQ_LPUART3_RX_MX8DXL  ,
    IMX_DMA_REQ_LPUART3_TX_MX8DXL  ,
    IMX_DMA_REQ_FLEXSPI0_RX_MX8DXL ,
    IMX_DMA_REQ_FLEXSPI1_RX_MX8DXL ,
    IMX_DMA_REQ_FLEXSPI0_TX_MX8DXL ,
    IMX_DMA_REQ_FLEXSPI1_TX_MX8DXL ,
    IMX_DMA_REQ_RESERVED25_MX8DXL  ,
    IMX_DMA_REQ_RESERVED14_MX8DXL  ,
    IMX_DMA_REQ_RESERVED15_MX8DXL  ,
    IMX_DMA_REQ_RESERVED16_MX8DXL  ,
    IMX_DMA_REQ_RESERVED17_MX8DXL  ,
    IMX_DMA_REQ_RESERVED18_MX8DXL  ,
    IMX_DMA_REQ_RESERVED19_MX8DXL  ,
    IMX_DMA_REQ_RESERVED20_MX8DXL  ,
    IMX_DMA_REQ_RESERVED21_MX8DXL  ,
    IMX_DMA_REQ_RESERVED22_MX8DXL  ,
    IMX_DMA_REQ_EXTERNAL0_MX8DXL   ,
    IMX_DMA_REQ_EXTERNAL1_MX8DXL
};

static const unsigned imx8dxl_edma2_requests[IMX8DXL_DMA2_CH_NUM] = {
    IMX_DMA_REQ_LPI2C0_RX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C0_TX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C1_RX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C1_TX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C2_RX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C2_TX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C3_RX_MX8DXL  ,
    IMX_DMA_REQ_LPI2C3_TX_MX8DXL  ,
    IMX_DMA_REQ_ADC0_MX8DXL       ,
    IMX_DMA_REQ_RESERVED23_MX8DXL ,
    IMX_DMA_REQ_FTM0_MX8DXL       ,
    IMX_DMA_REQ_FTM1_MX8DXL       ,
    IMX_DMA_REQ_FLEXCAN0_MX8DXL   ,
    IMX_DMA_REQ_FLEXCAN1_MX8DXL   ,
    IMX_DMA_REQ_FLEXCAN2_MX8DXL   ,
    IMX_DMA_REQ_RESERVED24_MX8DXL
};

static const unsigned imx8mp_edma1_requests[IMX_DMA1_CH_NUM] = {
    IMX_DMA_REQ_RESERVED0_MX8MP   ,
    IMX_DMA_REQ_RESERVED1_MX8MP   ,
    IMX_DMA_REQ_RESERVED2_MX8MP   ,
    IMX_DMA_REQ_RESERVED3_MX8MP   ,
    IMX_DMA_REQ_RESERVED4_MX8MP   ,
    IMX_DMA_REQ_RESERVED5_MX8MP   ,
    IMX_DMA_REQ_RESERVED6_MX8MP   ,
    IMX_DMA_REQ_RESERVED7_MX8MP   ,
    IMX_DMA_REQ_RESERVED8_MX8MP   ,
    IMX_DMA_REQ_RESERVED9_MX8MP   ,
    IMX_DMA_REQ_RESERVED10_MX8MP   ,
    IMX_DMA_REQ_RESERVED11_MX8MP   ,
    IMX_DMA_REQ_RESERVED12_MX8MP   ,
    IMX_DMA_REQ_RESERVED13_MX8MP   ,
    IMX_DMA_REQ_RESERVED14_MX8MP   ,
    IMX_DMA_REQ_RESERVED15_MX8MP   ,
    IMX_DMA_REQ_RESERVED16_MX8MP   ,
    IMX_DMA_REQ_RESERVED17_MX8MP   ,
    IMX_DMA_REQ_RESERVED18_MX8MP   ,
    IMX_DMA_REQ_RESERVED19_MX8MP   ,
    IMX_DMA_REQ_RESERVED20_MX8MP   ,
    IMX_DMA_REQ_RESERVED21_MX8MP   ,
    IMX_DMA_REQ_RESERVED22_MX8MP   ,
    IMX_DMA_REQ_RESERVED23_MX8MP   ,
    IMX_DMA_REQ_RESERVED24_MX8MP   ,
    IMX_DMA_REQ_RESERVED25_MX8MP   ,
    IMX_DMA_REQ_RESERVED26_MX8MP   ,
    IMX_DMA_REQ_RESERVED27_MX8MP   ,
    IMX_DMA_REQ_RESERVED28_MX8MP   ,
    IMX_DMA_REQ_RESERVED29_MX8MP   ,
    IMX_DMA_REQ_RESERVED30_MX8MP   ,
    IMX_DMA_REQ_RESERVED31_MX8MP   ,
};

/* i.MX91 Specific */
/* IMX91 eDMA1 (v3) */
#define IMX_DMA1_REQ_RESERVED0_MX91             (imx_edma_define_request(0, 0, (95 + 0 + 32)))
#define IMX_DMA1_REQ_CAN1_MX91                  (imx_edma_define_request(0, 1, (95 + 1 + 32)))
#define IMX_DMA1_REQ_RESERVED2_MX91             (imx_edma_define_request(0, 2, (95 + 2 + 32)))
#define IMX_DMA1_REQ_GPIO1_CH0_MX91             (imx_edma_define_request(0, 3, (95 + 3 + 32)))
#define IMX_DMA1_REQ_GPIO1_CH1_MX91             (imx_edma_define_request(0, 4, (95 + 4 + 32)))
#define IMX_DMA1_REQ_I3C1_TO_MX91               (imx_edma_define_request(0, 5, (95 + 5 + 32)))
#define IMX_DMA1_REQ_I3C1_FROM_MX91             (imx_edma_define_request(0, 6, (95 + 6 + 32)))
#define IMX_DMA1_REQ_LPI2C1_TX_MX91             (imx_edma_define_request(0, 7, (95 + 7 + 32)))
#define IMX_DMA1_REQ_LPI2C1_RX_MX91             (imx_edma_define_request(0, 8, (95 + 8 + 32)))
#define IMX_DMA1_REQ_LPI2C2_TX_MX91             (imx_edma_define_request(0, 9, (95 + 9 + 32)))
#define IMX_DMA1_REQ_LPI2C2_RX_MX91             (imx_edma_define_request(0, 10, (95 + 10 + 32)))
#define IMX_DMA1_REQ_LPSPI1_TX_MX91             (imx_edma_define_request(0, 11, (95 + 11 + 32)))
#define IMX_DMA1_REQ_LPSPI1_RX_MX91             (imx_edma_define_request(0, 12, (95 + 12 + 32)))
#define IMX_DMA1_REQ_LPSPI2_TX_MX91             (imx_edma_define_request(0, 13, (95 + 13 + 32)))
#define IMX_DMA1_REQ_LPSPI2_RX_MX91             (imx_edma_define_request(0, 14, (95 + 14 + 32)))
#define IMX_DMA1_REQ_LPTMR1_MX91                (imx_edma_define_request(0, 15, (95 + 15 + 32)))
#define IMX_DMA1_REQ_LPUART1_TX_MX91            (imx_edma_define_request(0, 16, (95 + 16 + 32)))
#define IMX_DMA1_REQ_LPUART1_RX_MX91            (imx_edma_define_request(0, 17, (95 + 17 + 32)))
#define IMX_DMA1_REQ_LPUART2_TX_MX91            (imx_edma_define_request(0, 18, (95 + 18 + 32)))
#define IMX_DMA1_REQ_LPUART2_RX_MX91            (imx_edma_define_request(0, 19, (95 + 19 + 32)))
#define IMX_DMA1_REQ_EDGELOCK_MX91              (imx_edma_define_request(0, 20, (95 + 20 + 32)))
#define IMX_DMA1_REQ_SAI1_TX_MX91               (imx_edma_define_request(0, 21, (95 + 21 + 32)))
#define IMX_DMA1_REQ_SAI1_RX_MX91               (imx_edma_define_request(0, 22, (95 + 22 + 32)))
#define IMX_DMA1_REQ_TPM1_CH0_CH2_MX91          (imx_edma_define_request(0, 23, (95 + 23 + 32)))
#define IMX_DMA1_REQ_TPM1_CH1_CH3_MX91          (imx_edma_define_request(0, 24, (95 + 24 + 32)))
#define IMX_DMA1_REQ_TPM1_OVERFLOW_MX91         (imx_edma_define_request(0, 25, (95 + 25 + 32)))
#define IMX_DMA1_REQ_TPM2_CH0_CH2_MX91          (imx_edma_define_request(0, 26, (95 + 26 + 32)))
#define IMX_DMA1_REQ_TPM2_CH1_CH3_MX91          (imx_edma_define_request(0, 27, (95 + 27 + 32)))
#define IMX_DMA1_REQ_TPM2_OVERFLOW_MX91         (imx_edma_define_request(0, 28, (95 + 28 + 32)))
#define IMX_DMA1_REQ_PDM_MX91                   (imx_edma_define_request(0, 29, (95 + 29 + 32)))
#define IMX_DMA1_REQ_ADC1_MX91                  (imx_edma_define_request(0, 30, (95 + 30 + 32)))

/* IMX91 eDMA2 (v4) */
#define IMX_DMA2_REQ_RESERVED0_MX91             (imx_edma_define_request(1, 0, (128 + 0 + 32)))
#define IMX_DMA2_REQ_CAN2_MX91                  (imx_edma_define_request(1, 1, (128 + 1 + 32)))
#define IMX_DMA2_REQ_GPIO2_CH0_MX91             (imx_edma_define_request(1, 2, (128 + 2 + 32)))
#define IMX_DMA2_REQ_GPIO2_CH1_MX91             (imx_edma_define_request(1, 3, (128 + 3 + 32)))
#define IMX_DMA2_REQ_GPIO3_CH0_MX91             (imx_edma_define_request(1, 4, (128 + 4 + 32)))
#define IMX_DMA2_REQ_GPIO3_CH1_MX91             (imx_edma_define_request(1, 5, (128 + 5 + 32)))
#define IMX_DMA2_REQ_I3C2_TX_MX91               (imx_edma_define_request(1, 6, (128 + 6 + 32)))
#define IMX_DMA2_REQ_I3C2_RX_MX91               (imx_edma_define_request(1, 7, (128 + 7 + 32)))
#define IMX_DMA2_REQ_LPI2C3_TX_MX91             (imx_edma_define_request(1, 8, (128 + 8 + 32)))
#define IMX_DMA2_REQ_LPI2C3_RX_MX91             (imx_edma_define_request(1, 9, (128 + 9 + 32)))
#define IMX_DMA2_REQ_LPI2C4_TX_MX91             (imx_edma_define_request(1, 10, (128 + 10 + 32)))
#define IMX_DMA2_REQ_LPI2C4_RX_MX91             (imx_edma_define_request(1, 11, (128 + 11 + 32)))
#define IMX_DMA2_REQ_LPSPI3_TX_MX91             (imx_edma_define_request(1, 12, (128 + 12 + 32)))
#define IMX_DMA2_REQ_LPSPI3_RX_MX91             (imx_edma_define_request(1, 13, (128 + 13 + 32)))
#define IMX_DMA2_REQ_LPSPI4_TX_MX91             (imx_edma_define_request(1, 14, (128 + 14 + 32)))
#define IMX_DMA2_REQ_LPSPI4_RX_MX91             (imx_edma_define_request(1, 15, (128 + 15 + 32)))
#define IMX_DMA2_REQ_LPTMR2_MX91                (imx_edma_define_request(1, 16, (128 + 16 + 32)))
#define IMX_DMA2_REQ_LPUART3_TX_MX91            (imx_edma_define_request(1, 17, (128 + 17 + 32)))
#define IMX_DMA2_REQ_LPUART3_RX_MX91            (imx_edma_define_request(1, 18, (128 + 18 + 32)))
#define IMX_DMA2_REQ_LPUART4_TX_MX91            (imx_edma_define_request(1, 19, (128 + 19 + 32)))
#define IMX_DMA2_REQ_LPUART4_RX_MX91            (imx_edma_define_request(1, 20, (128 + 20 + 32)))
#define IMX_DMA2_REQ_LPUART5_TX_MX91            (imx_edma_define_request(1, 21, (128 + 21 + 32)))
#define IMX_DMA2_REQ_LPUART5_RX_MX91            (imx_edma_define_request(1, 22, (128 + 22 + 32)))
#define IMX_DMA2_REQ_LPUART6_TX_MX91            (imx_edma_define_request(1, 23, (128 + 23 + 32)))
#define IMX_DMA2_REQ_LPUART6_RX_MX91            (imx_edma_define_request(1, 24, (128 + 24 + 32)))
#define IMX_DMA2_REQ_LPTPM3_CH0_CH2_MX91        (imx_edma_define_request(1, 25, (128 + 25 + 32)))
#define IMX_DMA2_REQ_LPTPM3_CH1_CH3_MX91        (imx_edma_define_request(1, 26, (128 + 26 + 32)))
#define IMX_DMA2_REQ_LPTPM3_OVERFLOW_MX91       (imx_edma_define_request(1, 27, (128 + 27 + 32)))
#define IMX_DMA2_REQ_LPTPM4_CH0_CH2_MX91        (imx_edma_define_request(1, 28, (128 + 28 + 32)))
#define IMX_DMA2_REQ_LPTPM4_CH1_CH3_MX91        (imx_edma_define_request(1, 29, (128 + 29 + 32)))
#define IMX_DMA2_REQ_LPTPM4_OVERFLOW_MX91       (imx_edma_define_request(1, 30, (128 + 30 + 32)))
#define IMX_DMA2_REQ_LPTPM5_CH0_CH2_MX91        (imx_edma_define_request(1, 31, (128 + 31 + 32)))
#define IMX_DMA2_REQ_LPTPM5_CH1_CH3_MX91        (imx_edma_define_request(1, 32, (128 + 32 + 32)))
#define IMX_DMA2_REQ_LPTPM5_OVERFLOW_MX91       (imx_edma_define_request(1, 33, (128 + 33 + 32)))
#define IMX_DMA2_REQ_LPTPM6_CH0_CH2_MX91        (imx_edma_define_request(1, 34, (128 + 34 + 32)))
#define IMX_DMA2_REQ_LPTPM6_CH1_CH3_MX91        (imx_edma_define_request(1, 35, (128 + 35 + 32)))
#define IMX_DMA2_REQ_LPTPM6_OVERFLOW_MX91       (imx_edma_define_request(1, 36, (128 + 36 + 32)))
#define IMX_DMA2_REQ_RESERVED37_MX91            (imx_edma_define_request(1, 37, (128 + 37 + 32)))
#define IMX_DMA2_REQ_RESERVED38_MX91            (imx_edma_define_request(1, 38, (128 + 38 + 32)))
#define IMX_DMA2_REQ_RESERVED39_MX91            (imx_edma_define_request(1, 39, (128 + 39 + 32)))
#define IMX_DMA2_REQ_RESERVED40_MX91            (imx_edma_define_request(1, 40, (128 + 40 + 32)))
#define IMX_DMA2_REQ_RESERVED41_MX91            (imx_edma_define_request(1, 41, (128 + 41 + 32)))
#define IMX_DMA2_REQ_RESERVED42_MX91            (imx_edma_define_request(1, 42, (128 + 42 + 32)))
#define IMX_DMA2_REQ_RESERVED43_MX91            (imx_edma_define_request(1, 43, (128 + 43 + 32)))
#define IMX_DMA2_REQ_RESERVED44_MX91            (imx_edma_define_request(1, 44, (128 + 44 + 32)))
#define IMX_DMA2_REQ_RESERVED45_MX91            (imx_edma_define_request(1, 45, (128 + 45 + 32)))
#define IMX_DMA2_REQ_RESERVED46_MX91            (imx_edma_define_request(1, 46, (128 + 46 + 32)))
#define IMX_DMA2_REQ_RESERVED47_MX91            (imx_edma_define_request(1, 47, (128 + 47 + 32)))
#define IMX_DMA2_REQ_RESERVED48_MX91            (imx_edma_define_request(1, 48, (128 + 48 + 32)))
#define IMX_DMA2_REQ_RESERVED49_MX91            (imx_edma_define_request(1, 49, (128 + 49 + 32)))
#define IMX_DMA2_REQ_RESERVED50_MX91            (imx_edma_define_request(1, 50, (128 + 50 + 32)))
#define IMX_DMA2_REQ_RESERVED51_MX91            (imx_edma_define_request(1, 51, (128 + 51 + 32)))
#define IMX_DMA2_REQ_RESERVED52_MX91            (imx_edma_define_request(1, 52, (128 + 52 + 32)))
#define IMX_DMA2_REQ_FLEXSPI1_TX_MX91           (imx_edma_define_request(1, 53, (128 + 53 + 32)))
#define IMX_DMA2_REQ_FLEXSPI1_RX_MX91           (imx_edma_define_request(1, 54, (128 + 54 + 32)))
#define IMX_DMA2_REQ_RESERVED55_MX91            (imx_edma_define_request(1, 55, (128 + 55 + 32)))
#define IMX_DMA2_REQ_RESERVED56_MX91            (imx_edma_define_request(1, 56, (128 + 56 + 32)))
#define IMX_DMA2_REQ_RESERVED57_MX91            (imx_edma_define_request(1, 57, (128 + 57 + 32)))
#define IMX_DMA2_REQ_SAI2_TX_MX91               (imx_edma_define_request(1, 58, (128 + 58 + 32)))
#define IMX_DMA2_REQ_SAI2_RX_MX91               (imx_edma_define_request(1, 59, (128 + 59 + 32)))
#define IMX_DMA2_REQ_SAI3_TX_MX91               (imx_edma_define_request(1, 60, (128 + 60 + 32)))
#define IMX_DMA2_REQ_SAI3_RX_MX91               (imx_edma_define_request(1, 61, (128 + 61 + 32)))
#define IMX_DMA2_REQ_GPIO4_CH0_MX91             (imx_edma_define_request(1, 62, (128 + 62 + 32)))
#define IMX_DMA2_REQ_GPIO4_CH1_MX91             (imx_edma_define_request(1, 63, (128 + 63 + 32)))
#define IMX_DMA2_REQ_RESERVED64_MX91            (imx_edma_define_request(1, 64, (128 + 64 + 32)))
#define IMX_DMA2_REQ_SPDIF_REQ0_MX91            (imx_edma_define_request(1, 65, (128 + 65 + 32)))
#define IMX_DMA2_REQ_SPDIF_REQ1_MX91            (imx_edma_define_request(1, 66, (128 + 66 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ0_MX91            (imx_edma_define_request(1, 67, (128 + 67 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ1_MX91            (imx_edma_define_request(1, 68, (128 + 68 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ2_MX91            (imx_edma_define_request(1, 69, (128 + 69 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ3_MX91            (imx_edma_define_request(1, 70, (128 + 70 + 32)))
#define IMX_DMA2_REQ_LPI2C5_TX_MX91             (imx_edma_define_request(1, 71, (128 + 71 + 32)))
#define IMX_DMA2_REQ_LPI2C5_RX_MX91             (imx_edma_define_request(1, 72, (128 + 72 + 32)))
#define IMX_DMA2_REQ_LPI2C6_TX_MX91             (imx_edma_define_request(1, 73, (128 + 73 + 32)))
#define IMX_DMA2_REQ_LPI2C6_RX_MX91             (imx_edma_define_request(1, 74, (128 + 74 + 32)))
#define IMX_DMA2_REQ_LPI2C7_TX_MX91             (imx_edma_define_request(1, 75, (128 + 75 + 32)))
#define IMX_DMA2_REQ_LPI2C7_RX_MX91             (imx_edma_define_request(1, 76, (128 + 76 + 32)))
#define IMX_DMA2_REQ_LPI2C8_TX_MX91             (imx_edma_define_request(1, 77, (128 + 77 + 32)))
#define IMX_DMA2_REQ_LPI2C8_RX_MX91             (imx_edma_define_request(1, 78, (128 + 78 + 32)))
#define IMX_DMA2_REQ_LPSPI5_TX_MX91             (imx_edma_define_request(1, 79, (128 + 79 + 32)))
#define IMX_DMA2_REQ_LPSPI5_RX_MX91             (imx_edma_define_request(1, 80, (128 + 80 + 32)))
#define IMX_DMA2_REQ_LPSPI6_TX_MX91             (imx_edma_define_request(1, 81, (128 + 81 + 32)))
#define IMX_DMA2_REQ_LPSPI6_RX_MX91             (imx_edma_define_request(1, 82, (128 + 82 + 32)))
#define IMX_DMA2_REQ_LPSPI7_TX_MX91             (imx_edma_define_request(1, 83, (128 + 83 + 32)))
#define IMX_DMA2_REQ_LPSPI7_RX_MX91             (imx_edma_define_request(1, 84, (128 + 84 + 32)))
#define IMX_DMA2_REQ_LPSPI8_TX_MX91             (imx_edma_define_request(1, 85, (128 + 85 + 32)))
#define IMX_DMA2_REQ_LPSPI8_RX_MX91             (imx_edma_define_request(1, 86, (128 + 86 + 32)))
#define IMX_DMA2_REQ_LPUART7_TX_MX91            (imx_edma_define_request(1, 87, (128 + 87 + 32)))
#define IMX_DMA2_REQ_LPUART7_RX_MX91            (imx_edma_define_request(1, 88, (128 + 88 + 32)))
#define IMX_DMA2_REQ_LPUART8_TX_MX91            (imx_edma_define_request(1, 89, (128 + 89 + 32)))
#define IMX_DMA2_REQ_LPUART8_RX_MX91            (imx_edma_define_request(1, 90, (128 + 90 + 32)))
#define IMX_DMA2_REQ_ENET_QOS_MX91              (imx_edma_define_request(1, 91, (128 + 91 + 32)))
#define IMX_DMA2_REQ_RESERVED92_MX91            (imx_edma_define_request(1, 92, (128 + 92 + 32)))
#define IMX_DMA2_REQ_RESERVED93_MX91            (imx_edma_define_request(1, 93, (128 + 93 + 32)))
#define IMX_DMA2_REQ_RESERVED94_MX91            (imx_edma_define_request(1, 94, (128 + 94 + 32)))

static const unsigned imx91_edma1_requests[IMX91_DMA1_CH_NUM] = {
    IMX_DMA1_REQ_RESERVED0_MX91,
    IMX_DMA1_REQ_CAN1_MX91,
    IMX_DMA1_REQ_RESERVED2_MX91,
    IMX_DMA1_REQ_GPIO1_CH0_MX91,
    IMX_DMA1_REQ_GPIO1_CH1_MX91,
    IMX_DMA1_REQ_I3C1_TO_MX91,
    IMX_DMA1_REQ_I3C1_FROM_MX91,
    IMX_DMA1_REQ_LPI2C1_TX_MX91,
    IMX_DMA1_REQ_LPI2C1_RX_MX91,
    IMX_DMA1_REQ_LPI2C2_TX_MX91,
    IMX_DMA1_REQ_LPI2C2_RX_MX91,
    IMX_DMA1_REQ_LPSPI1_TX_MX91,
    IMX_DMA1_REQ_LPSPI1_RX_MX91,
    IMX_DMA1_REQ_LPSPI2_TX_MX91,
    IMX_DMA1_REQ_LPSPI2_RX_MX91,
    IMX_DMA1_REQ_LPTMR1_MX91,
    IMX_DMA1_REQ_LPUART1_TX_MX91,
    IMX_DMA1_REQ_LPUART1_RX_MX91,
    IMX_DMA1_REQ_LPUART2_TX_MX91,
    IMX_DMA1_REQ_LPUART2_RX_MX91,
    IMX_DMA1_REQ_EDGELOCK_MX91,
    IMX_DMA1_REQ_SAI1_TX_MX91,
    IMX_DMA1_REQ_SAI1_RX_MX91,
    IMX_DMA1_REQ_TPM1_CH0_CH2_MX91,
    IMX_DMA1_REQ_TPM1_CH1_CH3_MX91,
    IMX_DMA1_REQ_TPM1_OVERFLOW_MX91,
    IMX_DMA1_REQ_TPM2_CH0_CH2_MX91,
    IMX_DMA1_REQ_TPM2_CH1_CH3_MX91,
    IMX_DMA1_REQ_TPM2_OVERFLOW_MX91,
    IMX_DMA1_REQ_PDM_MX91,
    IMX_DMA1_REQ_ADC1_MX91,
};

static const unsigned imx91_edma2_requests[] = {
    IMX_DMA2_REQ_RESERVED0_MX91,
    IMX_DMA2_REQ_CAN2_MX91,
    IMX_DMA2_REQ_GPIO2_CH0_MX91,
    IMX_DMA2_REQ_GPIO2_CH1_MX91,
    IMX_DMA2_REQ_GPIO3_CH0_MX91,
    IMX_DMA2_REQ_GPIO3_CH1_MX91,
    IMX_DMA2_REQ_I3C2_TX_MX91,
    IMX_DMA2_REQ_I3C2_RX_MX91,
    IMX_DMA2_REQ_LPI2C3_TX_MX91,
    IMX_DMA2_REQ_LPI2C3_RX_MX91,
    IMX_DMA2_REQ_LPI2C4_TX_MX91,
    IMX_DMA2_REQ_LPI2C4_RX_MX91,
    IMX_DMA2_REQ_LPSPI3_TX_MX91,
    IMX_DMA2_REQ_LPSPI3_RX_MX91,
    IMX_DMA2_REQ_LPSPI4_TX_MX91,
    IMX_DMA2_REQ_LPSPI4_RX_MX91,
    IMX_DMA2_REQ_LPTMR2_MX91,
    IMX_DMA2_REQ_LPUART3_TX_MX91,
    IMX_DMA2_REQ_LPUART3_RX_MX91,
    IMX_DMA2_REQ_LPUART4_TX_MX91,
    IMX_DMA2_REQ_LPUART4_RX_MX91,
    IMX_DMA2_REQ_LPUART5_TX_MX91,
    IMX_DMA2_REQ_LPUART5_RX_MX91,
    IMX_DMA2_REQ_LPUART6_TX_MX91,
    IMX_DMA2_REQ_LPUART6_RX_MX91,
    IMX_DMA2_REQ_LPTPM3_CH0_CH2_MX91,
    IMX_DMA2_REQ_LPTPM3_CH1_CH3_MX91,
    IMX_DMA2_REQ_LPTPM3_OVERFLOW_MX91,
    IMX_DMA2_REQ_LPTPM4_CH0_CH2_MX91,
    IMX_DMA2_REQ_LPTPM4_CH1_CH3_MX91,
    IMX_DMA2_REQ_LPTPM4_OVERFLOW_MX91,
    IMX_DMA2_REQ_LPTPM5_CH0_CH2_MX91,
    IMX_DMA2_REQ_LPTPM5_CH1_CH3_MX91,
    IMX_DMA2_REQ_LPTPM5_OVERFLOW_MX91,
    IMX_DMA2_REQ_LPTPM6_CH0_CH2_MX91,
    IMX_DMA2_REQ_LPTPM6_CH1_CH3_MX91,
    IMX_DMA2_REQ_LPTPM6_OVERFLOW_MX91,
    IMX_DMA2_REQ_RESERVED37_MX91,
    IMX_DMA2_REQ_RESERVED38_MX91,
    IMX_DMA2_REQ_RESERVED39_MX91,
    IMX_DMA2_REQ_RESERVED40_MX91,
    IMX_DMA2_REQ_RESERVED41_MX91,
    IMX_DMA2_REQ_RESERVED42_MX91,
    IMX_DMA2_REQ_RESERVED43_MX91,
    IMX_DMA2_REQ_RESERVED44_MX91,
    IMX_DMA2_REQ_RESERVED45_MX91,
    IMX_DMA2_REQ_RESERVED46_MX91,
    IMX_DMA2_REQ_RESERVED47_MX91,
    IMX_DMA2_REQ_RESERVED48_MX91,
    IMX_DMA2_REQ_RESERVED49_MX91,
    IMX_DMA2_REQ_RESERVED50_MX91,
    IMX_DMA2_REQ_RESERVED51_MX91,
    IMX_DMA2_REQ_RESERVED52_MX91,
    IMX_DMA2_REQ_FLEXSPI1_TX_MX91,
    IMX_DMA2_REQ_FLEXSPI1_RX_MX91,
    IMX_DMA2_REQ_RESERVED55_MX91,
    IMX_DMA2_REQ_RESERVED56_MX91,
    IMX_DMA2_REQ_RESERVED57_MX91,
    IMX_DMA2_REQ_SAI2_TX_MX91,
    IMX_DMA2_REQ_SAI2_RX_MX91,
    IMX_DMA2_REQ_SAI3_TX_MX91,
    IMX_DMA2_REQ_SAI3_RX_MX91,
    IMX_DMA2_REQ_GPIO4_CH0_MX91,
    IMX_DMA2_REQ_GPIO4_CH1_MX91,
    IMX_DMA2_REQ_RESERVED64_MX91,
    IMX_DMA2_REQ_SPDIF_REQ0_MX91,
    IMX_DMA2_REQ_SPDIF_REQ1_MX91,
    IMX_DMA2_REQ_ENET1_REQ0_MX91,
    IMX_DMA2_REQ_ENET1_REQ1_MX91,
    IMX_DMA2_REQ_ENET1_REQ2_MX91,
    IMX_DMA2_REQ_ENET1_REQ3_MX91,
    IMX_DMA2_REQ_LPI2C5_TX_MX91,
    IMX_DMA2_REQ_LPI2C5_RX_MX91,
    IMX_DMA2_REQ_LPI2C6_TX_MX91,
    IMX_DMA2_REQ_LPI2C6_RX_MX91,
    IMX_DMA2_REQ_LPI2C7_TX_MX91,
    IMX_DMA2_REQ_LPI2C7_RX_MX91,
    IMX_DMA2_REQ_LPI2C8_TX_MX91,
    IMX_DMA2_REQ_LPI2C8_RX_MX91,
    IMX_DMA2_REQ_LPSPI5_TX_MX91,
    IMX_DMA2_REQ_LPSPI5_RX_MX91,
    IMX_DMA2_REQ_LPSPI6_TX_MX91,
    IMX_DMA2_REQ_LPSPI6_RX_MX91,
    IMX_DMA2_REQ_LPSPI7_TX_MX91,
    IMX_DMA2_REQ_LPSPI7_RX_MX91,
    IMX_DMA2_REQ_LPSPI8_TX_MX91,
    IMX_DMA2_REQ_LPSPI8_RX_MX91,
    IMX_DMA2_REQ_LPUART7_TX_MX91,
    IMX_DMA2_REQ_LPUART7_RX_MX91,
    IMX_DMA2_REQ_LPUART8_TX_MX91,
    IMX_DMA2_REQ_LPUART8_RX_MX91,
    IMX_DMA2_REQ_ENET_QOS_MX91,
    IMX_DMA2_REQ_RESERVED92_MX91,
    IMX_DMA2_REQ_RESERVED93_MX91,
    IMX_DMA2_REQ_RESERVED94_MX91,
};

/* i.MX93 Specific */
/* IMX eDMA1 (v3) */
#define IMX_DMA1_REQ_RESERVED0_MX93             (imx_edma_define_request(0, 0, (95 + 0 + 32)))
#define IMX_DMA1_REQ_CAN1_MX93                  (imx_edma_define_request(0, 1, (95 + 1 + 32)))
#define IMX_DMA1_REQ_RESERVED2_MX93             (imx_edma_define_request(0, 2, (95 + 2 + 32)))
#define IMX_DMA1_REQ_GPIO1_CH0_MX93             (imx_edma_define_request(0, 3, (95 + 3 + 32)))
#define IMX_DMA1_REQ_GPIO1_CH1_MX93             (imx_edma_define_request(0, 4, (95 + 4 + 32)))
#define IMX_DMA1_REQ_I3C1_TO_MX93               (imx_edma_define_request(0, 5, (95 + 5 + 32)))
#define IMX_DMA1_REQ_I3C1_FROM_MX93             (imx_edma_define_request(0, 6, (95 + 6 + 32)))
#define IMX_DMA1_REQ_LPI2C1_TX_MX93             (imx_edma_define_request(0, 7, (95 + 7 + 32)))
#define IMX_DMA1_REQ_LPI2C1_RX_MX93             (imx_edma_define_request(0, 8, (95 + 8 + 32)))
#define IMX_DMA1_REQ_LPI2C2_TX_MX93             (imx_edma_define_request(0, 9, (95 + 9 + 32)))
#define IMX_DMA1_REQ_LPI2C2_RX_MX93             (imx_edma_define_request(0, 10, (95 + 10 + 32)))
#define IMX_DMA1_REQ_LPSPI1_TX_MX93             (imx_edma_define_request(0, 11, (95 + 11 + 32)))
#define IMX_DMA1_REQ_LPSPI1_RX_MX93             (imx_edma_define_request(0, 12, (95 + 12 + 32)))
#define IMX_DMA1_REQ_LPSPI2_TX_MX93             (imx_edma_define_request(0, 13, (95 + 13 + 32)))
#define IMX_DMA1_REQ_LPSPI2_RX_MX93             (imx_edma_define_request(0, 14, (95 + 14 + 32)))
#define IMX_DMA1_REQ_LPTMR1_MX93                (imx_edma_define_request(0, 15, (95 + 15 + 32)))
#define IMX_DMA1_REQ_LPUART1_TX_MX93            (imx_edma_define_request(0, 16, (95 + 16 + 32)))
#define IMX_DMA1_REQ_LPUART1_RX_MX93            (imx_edma_define_request(0, 17, (95 + 17 + 32)))
#define IMX_DMA1_REQ_LPUART2_TX_MX93            (imx_edma_define_request(0, 18, (95 + 18 + 32)))
#define IMX_DMA1_REQ_LPUART2_RX_MX93            (imx_edma_define_request(0, 19, (95 + 19 + 32)))
#define IMX_DMA1_REQ_S400_MX93                  (imx_edma_define_request(0, 20, (95 + 20 + 32)))
#define IMX_DMA1_REQ_SAI1_TX_MX93               (imx_edma_define_request(0, 21, (95 + 21 + 32)))
#define IMX_DMA1_REQ_SAI1_RX_MX93               (imx_edma_define_request(0, 22, (95 + 22 + 32)))
#define IMX_DMA1_REQ_TPM1_CH0_CH2_MX93          (imx_edma_define_request(0, 23, (95 + 23 + 32)))
#define IMX_DMA1_REQ_TPM1_CH1_CH3_MX93          (imx_edma_define_request(0, 24, (95 + 24 + 32)))
#define IMX_DMA1_REQ_TPM1_OVERFLOW_MX93         (imx_edma_define_request(0, 25, (95 + 25 + 32)))
#define IMX_DMA1_REQ_TPM2_CH0_CH2_MX93          (imx_edma_define_request(0, 26, (95 + 26 + 32)))
#define IMX_DMA1_REQ_TPM2_CH1_CH3_MX93          (imx_edma_define_request(0, 27, (95 + 27 + 32)))
#define IMX_DMA1_REQ_TPM2_OVERFLOW_MX93         (imx_edma_define_request(0, 28, (95 + 28 + 32)))
#define IMX_DMA1_REQ_PDM_MX93                   (imx_edma_define_request(0, 29, (95 + 29 + 32)))
#define IMX_DMA1_REQ_ADC1_MX93                  (imx_edma_define_request(0, 30, (95 + 30 + 32)))

/* IMX eDMA2 (v4) */
#define IMX_DMA2_REQ_RESERVED0_MX93             (imx_edma_define_request(1, 0, (128 + 0 + 32)))
#define IMX_DMA2_REQ_CAN2_MX93                  (imx_edma_define_request(1, 1, (128 + 1 + 32)))
#define IMX_DMA2_REQ_GPIO2_CH0_MX93             (imx_edma_define_request(1, 2, (128 + 2 + 32)))
#define IMX_DMA2_REQ_GPIO2_CH1_MX93             (imx_edma_define_request(1, 3, (128 + 3 + 32)))
#define IMX_DMA2_REQ_GPIO3_CH0_MX93             (imx_edma_define_request(1, 4, (128 + 4 + 32)))
#define IMX_DMA2_REQ_GPIO3_CH1_MX93             (imx_edma_define_request(1, 5, (128 + 5 + 32)))
#define IMX_DMA2_REQ_I3C2_TX_MX93               (imx_edma_define_request(1, 6, (128 + 6 + 32)))
#define IMX_DMA2_REQ_I3C2_RX_MX93               (imx_edma_define_request(1, 7, (128 + 7 + 32)))
#define IMX_DMA2_REQ_LPI2C3_TX_MX93             (imx_edma_define_request(1, 8, (128 + 8 + 32)))
#define IMX_DMA2_REQ_LPI2C3_RX_MX93             (imx_edma_define_request(1, 9, (128 + 9 + 32)))
#define IMX_DMA2_REQ_LPI2C4_TX_MX93             (imx_edma_define_request(1, 10, (128 + 10 + 32)))
#define IMX_DMA2_REQ_LPI2C4_RX_MX93             (imx_edma_define_request(1, 11, (128 + 11 + 32)))
#define IMX_DMA2_REQ_LPSPI3_TX_MX93             (imx_edma_define_request(1, 12, (128 + 12 + 32)))
#define IMX_DMA2_REQ_LPSPI3_RX_MX93             (imx_edma_define_request(1, 13, (128 + 13 + 32)))
#define IMX_DMA2_REQ_LPSPI4_TX_MX93             (imx_edma_define_request(1, 14, (128 + 14 + 32)))
#define IMX_DMA2_REQ_LPSPI4_RX_MX93             (imx_edma_define_request(1, 15, (128 + 15 + 32)))
#define IMX_DMA2_REQ_LPTMR2_MX93                (imx_edma_define_request(1, 16, (128 + 16 + 32)))
#define IMX_DMA2_REQ_LPUART3_TX_MX93            (imx_edma_define_request(1, 17, (128 + 17 + 32)))
#define IMX_DMA2_REQ_LPUART3_RX_MX93            (imx_edma_define_request(1, 18, (128 + 18 + 32)))
#define IMX_DMA2_REQ_LPUART4_TX_MX93            (imx_edma_define_request(1, 19, (128 + 19 + 32)))
#define IMX_DMA2_REQ_LPUART4_RX_MX93            (imx_edma_define_request(1, 20, (128 + 20 + 32)))
#define IMX_DMA2_REQ_LPUART5_TX_MX93            (imx_edma_define_request(1, 21, (128 + 21 + 32)))
#define IMX_DMA2_REQ_LPUART5_RX_MX93            (imx_edma_define_request(1, 22, (128 + 22 + 32)))
#define IMX_DMA2_REQ_LPUART6_TX_MX93            (imx_edma_define_request(1, 23, (128 + 23 + 32)))
#define IMX_DMA2_REQ_LPUART6_RX_MX93            (imx_edma_define_request(1, 24, (128 + 24 + 32)))
#define IMX_DMA2_REQ_LPTPM3_CH0_CH2_MX93        (imx_edma_define_request(1, 25, (128 + 25 + 32)))
#define IMX_DMA2_REQ_LPTPM3_CH1_CH3_MX93        (imx_edma_define_request(1, 26, (128 + 26 + 32)))
#define IMX_DMA2_REQ_LPTPM3_OVERFLOW_MX93       (imx_edma_define_request(1, 27, (128 + 27 + 32)))
#define IMX_DMA2_REQ_LPTPM4_CH0_CH2_MX93        (imx_edma_define_request(1, 28, (128 + 28 + 32)))
#define IMX_DMA2_REQ_LPTPM4_CH1_CH3_MX93        (imx_edma_define_request(1, 29, (128 + 29 + 32)))
#define IMX_DMA2_REQ_LPTPM4_OVERFLOW_MX93       (imx_edma_define_request(1, 30, (128 + 30 + 32)))
#define IMX_DMA2_REQ_LPTPM5_CH0_CH2_MX93        (imx_edma_define_request(1, 31, (128 + 31 + 32)))
#define IMX_DMA2_REQ_LPTPM5_CH1_CH3_MX93        (imx_edma_define_request(1, 32, (128 + 32 + 32)))
#define IMX_DMA2_REQ_LPTPM5_OVERFLOW_MX93       (imx_edma_define_request(1, 33, (128 + 33 + 32)))
#define IMX_DMA2_REQ_LPTPM6_CH0_CH2_MX93        (imx_edma_define_request(1, 34, (128 + 34 + 32)))
#define IMX_DMA2_REQ_LPTPM6_CH1_CH3_MX93        (imx_edma_define_request(1, 35, (128 + 35 + 32)))
#define IMX_DMA2_REQ_LPTPM6_OVERFLOW_MX93       (imx_edma_define_request(1, 36, (128 + 36 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH0_MX93           (imx_edma_define_request(1, 37, (128 + 37 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH1_MX93           (imx_edma_define_request(1, 38, (128 + 38 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH2_MX93           (imx_edma_define_request(1, 39, (128 + 39 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH3_MX93           (imx_edma_define_request(1, 40, (128 + 40 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH4_MX93           (imx_edma_define_request(1, 41, (128 + 41 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH5_MX93           (imx_edma_define_request(1, 42, (128 + 42 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH6_MX93           (imx_edma_define_request(1, 43, (128 + 43 + 32)))
#define IMX_DMA2_REQ_FLEXIO1_CH7_MX93           (imx_edma_define_request(1, 44, (128 + 44 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH0_MX93           (imx_edma_define_request(1, 45, (128 + 45 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH1_MX93           (imx_edma_define_request(1, 46, (128 + 46 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH2_MX93           (imx_edma_define_request(1, 47, (128 + 47 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH3_MX93           (imx_edma_define_request(1, 48, (128 + 48 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH4_MX93           (imx_edma_define_request(1, 49, (128 + 49 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH5_MX93           (imx_edma_define_request(1, 50, (128 + 50 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH6_MX93           (imx_edma_define_request(1, 51, (128 + 51 + 32)))
#define IMX_DMA2_REQ_FLEXIO2_CH7_MX93           (imx_edma_define_request(1, 52, (128 + 52 + 32)))
#define IMX_DMA2_REQ_FLEXSPI1_TX_MX93           (imx_edma_define_request(1, 53, (128 + 53 + 32)))
#define IMX_DMA2_REQ_FLEXSPI1_RX_MX93           (imx_edma_define_request(1, 54, (128 + 54 + 32)))
#define IMX_DMA2_REQ_RESERVED55_MX93            (imx_edma_define_request(1, 55, (128 + 55 + 32)))
#define IMX_DMA2_REQ_RESERVED56_MX93            (imx_edma_define_request(1, 56, (128 + 56 + 32)))
#define IMX_DMA2_REQ_RESERVED57_MX93            (imx_edma_define_request(1, 57, (128 + 57 + 32)))
#define IMX_DMA2_REQ_SAI2_TX_MX93               (imx_edma_define_request(1, 58, (128 + 58 + 32)))
#define IMX_DMA2_REQ_SAI2_RX_MX93               (imx_edma_define_request(1, 59, (128 + 59 + 32)))
#define IMX_DMA2_REQ_SAI3_TX_MX93               (imx_edma_define_request(1, 60, (128 + 60 + 32)))
#define IMX_DMA2_REQ_SAI3_RX_MX93               (imx_edma_define_request(1, 61, (128 + 61 + 32)))
#define IMX_DMA2_REQ_GPIO4_CH0_MX93             (imx_edma_define_request(1, 62, (128 + 62 + 32)))
#define IMX_DMA2_REQ_GPIO4_CH1_MX93             (imx_edma_define_request(1, 63, (128 + 63 + 32)))
#define IMX_DMA2_REQ_RESERVED64_MX93            (imx_edma_define_request(1, 64, (128 + 64 + 32)))
#define IMX_DMA2_REQ_SPDIF_REQ0_MX93            (imx_edma_define_request(1, 65, (128 + 65 + 32)))
#define IMX_DMA2_REQ_SPDIF_REQ1_MX93            (imx_edma_define_request(1, 66, (128 + 66 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ0_MX93            (imx_edma_define_request(1, 67, (128 + 67 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ1_MX93            (imx_edma_define_request(1, 68, (128 + 68 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ2_MX93            (imx_edma_define_request(1, 69, (128 + 69 + 32)))
#define IMX_DMA2_REQ_ENET1_REQ3_MX93            (imx_edma_define_request(1, 70, (128 + 70 + 32)))
#define IMX_DMA2_REQ_LPI2C5_TX_MX93             (imx_edma_define_request(1, 71, (128 + 71 + 32)))
#define IMX_DMA2_REQ_LPI2C5_RX_MX93             (imx_edma_define_request(1, 72, (128 + 72 + 32)))
#define IMX_DMA2_REQ_LPI2C6_TX_MX93             (imx_edma_define_request(1, 73, (128 + 73 + 32)))
#define IMX_DMA2_REQ_LPI2C6_RX_MX93             (imx_edma_define_request(1, 74, (128 + 74 + 32)))
#define IMX_DMA2_REQ_LPI2C7_TX_MX93             (imx_edma_define_request(1, 75, (128 + 75 + 32)))
#define IMX_DMA2_REQ_LPI2C7_RX_MX93             (imx_edma_define_request(1, 76, (128 + 76 + 32)))
#define IMX_DMA2_REQ_LPI2C8_TX_MX93             (imx_edma_define_request(1, 77, (128 + 77 + 32)))
#define IMX_DMA2_REQ_LPI2C8_RX_MX93             (imx_edma_define_request(1, 78, (128 + 78 + 32)))
#define IMX_DMA2_REQ_LPSPI5_TX_MX93             (imx_edma_define_request(1, 79, (128 + 79 + 32)))
#define IMX_DMA2_REQ_LPSPI5_RX_MX93             (imx_edma_define_request(1, 80, (128 + 80 + 32)))
#define IMX_DMA2_REQ_LPSPI6_TX_MX93             (imx_edma_define_request(1, 81, (128 + 81 + 32)))
#define IMX_DMA2_REQ_LPSPI6_RX_MX93             (imx_edma_define_request(1, 82, (128 + 82 + 32)))
#define IMX_DMA2_REQ_LPSPI7_TX_MX93             (imx_edma_define_request(1, 83, (128 + 83 + 32)))
#define IMX_DMA2_REQ_LPSPI7_RX_MX93             (imx_edma_define_request(1, 84, (128 + 84 + 32)))
#define IMX_DMA2_REQ_LPSPI8_TX_MX93             (imx_edma_define_request(1, 85, (128 + 85 + 32)))
#define IMX_DMA2_REQ_LPSPI8_RX_MX93             (imx_edma_define_request(1, 86, (128 + 86 + 32)))
#define IMX_DMA2_REQ_LPUART7_TX_MX93            (imx_edma_define_request(1, 87, (128 + 87 + 32)))
#define IMX_DMA2_REQ_LPUART7_RX_MX93            (imx_edma_define_request(1, 88, (128 + 88 + 32)))
#define IMX_DMA2_REQ_LPUART8_TX_MX93            (imx_edma_define_request(1, 89, (128 + 89 + 32)))
#define IMX_DMA2_REQ_LPUART8_RX_MX93            (imx_edma_define_request(1, 90, (128 + 90 + 32)))
#define IMX_DMA2_REQ_ENET_QOS_MX93              (imx_edma_define_request(1, 91, (128 + 91 + 32)))
#define IMX_DMA2_REQ_RESERVED92_MX93            (imx_edma_define_request(1, 92, (128 + 92 + 32)))
#define IMX_DMA2_REQ_RESERVED93_MX93            (imx_edma_define_request(1, 93, (128 + 93 + 32)))
#define IMX_DMA2_REQ_RESERVED94_MX93            (imx_edma_define_request(1, 94, (128 + 94 + 32)))

static const unsigned imx93_edma1_requests[IMX93_DMA1_CH_NUM] = {
    IMX_DMA1_REQ_RESERVED0_MX93,
    IMX_DMA1_REQ_CAN1_MX93,
    IMX_DMA1_REQ_RESERVED2_MX93,
    IMX_DMA1_REQ_GPIO1_CH0_MX93,
    IMX_DMA1_REQ_GPIO1_CH1_MX93,
    IMX_DMA1_REQ_I3C1_TO_MX93,
    IMX_DMA1_REQ_I3C1_FROM_MX93,
    IMX_DMA1_REQ_LPI2C1_TX_MX93,
    IMX_DMA1_REQ_LPI2C1_RX_MX93,
    IMX_DMA1_REQ_LPI2C2_TX_MX93,
    IMX_DMA1_REQ_LPI2C2_RX_MX93,
    IMX_DMA1_REQ_LPSPI1_TX_MX93,
    IMX_DMA1_REQ_LPSPI1_RX_MX93,
    IMX_DMA1_REQ_LPSPI2_TX_MX93,
    IMX_DMA1_REQ_LPSPI2_RX_MX93,
    IMX_DMA1_REQ_LPTMR1_MX93,
    IMX_DMA1_REQ_LPUART1_TX_MX93,
    IMX_DMA1_REQ_LPUART1_RX_MX93,
    IMX_DMA1_REQ_LPUART2_TX_MX93,
    IMX_DMA1_REQ_LPUART2_RX_MX93,
    IMX_DMA1_REQ_S400_MX93,
    IMX_DMA1_REQ_SAI1_TX_MX93,
    IMX_DMA1_REQ_SAI1_RX_MX93,
    IMX_DMA1_REQ_TPM1_CH0_CH2_MX93,
    IMX_DMA1_REQ_TPM1_CH1_CH3_MX93,
    IMX_DMA1_REQ_TPM1_OVERFLOW_MX93,
    IMX_DMA1_REQ_TPM2_CH0_CH2_MX93,
    IMX_DMA1_REQ_TPM2_CH1_CH3_MX93,
    IMX_DMA1_REQ_TPM2_OVERFLOW_MX93,
    IMX_DMA1_REQ_PDM_MX93,
    IMX_DMA1_REQ_ADC1_MX93,
};

static const unsigned imx93_edma2_requests[] = {
    IMX_DMA2_REQ_RESERVED0_MX93,
    IMX_DMA2_REQ_CAN2_MX93,
    IMX_DMA2_REQ_GPIO2_CH0_MX93,
    IMX_DMA2_REQ_GPIO2_CH1_MX93,
    IMX_DMA2_REQ_GPIO3_CH0_MX93,
    IMX_DMA2_REQ_GPIO3_CH1_MX93,
    IMX_DMA2_REQ_I3C2_TX_MX93,
    IMX_DMA2_REQ_I3C2_RX_MX93,
    IMX_DMA2_REQ_LPI2C3_TX_MX93,
    IMX_DMA2_REQ_LPI2C3_RX_MX93,
    IMX_DMA2_REQ_LPI2C4_TX_MX93,
    IMX_DMA2_REQ_LPI2C4_RX_MX93,
    IMX_DMA2_REQ_LPSPI3_TX_MX93,
    IMX_DMA2_REQ_LPSPI3_RX_MX93,
    IMX_DMA2_REQ_LPSPI4_TX_MX93,
    IMX_DMA2_REQ_LPSPI4_RX_MX93,
    IMX_DMA2_REQ_LPTMR2_MX93,
    IMX_DMA2_REQ_LPUART3_TX_MX93,
    IMX_DMA2_REQ_LPUART3_RX_MX93,
    IMX_DMA2_REQ_LPUART4_TX_MX93,
    IMX_DMA2_REQ_LPUART4_RX_MX93,
    IMX_DMA2_REQ_LPUART5_TX_MX93,
    IMX_DMA2_REQ_LPUART5_RX_MX93,
    IMX_DMA2_REQ_LPUART6_TX_MX93,
    IMX_DMA2_REQ_LPUART6_RX_MX93,
    IMX_DMA2_REQ_LPTPM3_CH0_CH2_MX93,
    IMX_DMA2_REQ_LPTPM3_CH1_CH3_MX93,
    IMX_DMA2_REQ_LPTPM3_OVERFLOW_MX93,
    IMX_DMA2_REQ_LPTPM4_CH0_CH2_MX93,
    IMX_DMA2_REQ_LPTPM4_CH1_CH3_MX93,
    IMX_DMA2_REQ_LPTPM4_OVERFLOW_MX93,
    IMX_DMA2_REQ_LPTPM5_CH0_CH2_MX93,
    IMX_DMA2_REQ_LPTPM5_CH1_CH3_MX93,
    IMX_DMA2_REQ_LPTPM5_OVERFLOW_MX93,
    IMX_DMA2_REQ_LPTPM6_CH0_CH2_MX93,
    IMX_DMA2_REQ_LPTPM6_CH1_CH3_MX93,
    IMX_DMA2_REQ_LPTPM6_OVERFLOW_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH0_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH1_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH2_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH3_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH4_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH5_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH6_MX93,
    IMX_DMA2_REQ_FLEXIO1_CH7_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH0_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH1_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH2_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH3_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH4_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH5_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH6_MX93,
    IMX_DMA2_REQ_FLEXIO2_CH7_MX93,
    IMX_DMA2_REQ_FLEXSPI1_TX_MX93,
    IMX_DMA2_REQ_FLEXSPI1_RX_MX93,
    IMX_DMA2_REQ_RESERVED55_MX93,
    IMX_DMA2_REQ_RESERVED56_MX93,
    IMX_DMA2_REQ_RESERVED57_MX93,
    IMX_DMA2_REQ_SAI2_TX_MX93,
    IMX_DMA2_REQ_SAI2_RX_MX93,
    IMX_DMA2_REQ_SAI3_TX_MX93,
    IMX_DMA2_REQ_SAI3_RX_MX93,
    IMX_DMA2_REQ_GPIO4_CH0_MX93,
    IMX_DMA2_REQ_GPIO4_CH1_MX93,
    IMX_DMA2_REQ_RESERVED64_MX93,
    IMX_DMA2_REQ_SPDIF_REQ0_MX93,
    IMX_DMA2_REQ_SPDIF_REQ1_MX93,
    IMX_DMA2_REQ_ENET1_REQ0_MX93,
    IMX_DMA2_REQ_ENET1_REQ1_MX93,
    IMX_DMA2_REQ_ENET1_REQ2_MX93,
    IMX_DMA2_REQ_ENET1_REQ3_MX93,
    IMX_DMA2_REQ_LPI2C5_TX_MX93,
    IMX_DMA2_REQ_LPI2C5_RX_MX93,
    IMX_DMA2_REQ_LPI2C6_TX_MX93,
    IMX_DMA2_REQ_LPI2C6_RX_MX93,
    IMX_DMA2_REQ_LPI2C7_TX_MX93,
    IMX_DMA2_REQ_LPI2C7_RX_MX93,
    IMX_DMA2_REQ_LPI2C8_TX_MX93,
    IMX_DMA2_REQ_LPI2C8_RX_MX93,
    IMX_DMA2_REQ_LPSPI5_TX_MX93,
    IMX_DMA2_REQ_LPSPI5_RX_MX93,
    IMX_DMA2_REQ_LPSPI6_TX_MX93,
    IMX_DMA2_REQ_LPSPI6_RX_MX93,
    IMX_DMA2_REQ_LPSPI7_TX_MX93,
    IMX_DMA2_REQ_LPSPI7_RX_MX93,
    IMX_DMA2_REQ_LPSPI8_TX_MX93,
    IMX_DMA2_REQ_LPSPI8_RX_MX93,
    IMX_DMA2_REQ_LPUART7_TX_MX93,
    IMX_DMA2_REQ_LPUART7_RX_MX93,
    IMX_DMA2_REQ_LPUART8_TX_MX93,
    IMX_DMA2_REQ_LPUART8_RX_MX93,
    IMX_DMA2_REQ_ENET_QOS_MX93,
    IMX_DMA2_REQ_RESERVED92_MX93,
    IMX_DMA2_REQ_RESERVED93_MX93,
    IMX_DMA2_REQ_RESERVED94_MX93,
};

/* i.MX95 Specific */
/* IMX eDMA1 (v3) */
#define IMX_DMA1_REQ_RESERVED0_MX95             (imx_edma_define_request(0, 0, (96 + 0 + 32)))
#define IMX_DMA1_REQ_CAN1_MX95                  (imx_edma_define_request(0, 1, (96 + 1 + 32)))
#define IMX_DMA1_REQ_LPTMR1_MX95                (imx_edma_define_request(0, 2, (96 + 2 + 32)))
#define IMX_DMA1_REQ_ELE_MX95                   (imx_edma_define_request(0, 3, (96 + 3 + 32)))
#define IMX_DMA1_REQ_TPM1_MX95                  (imx_edma_define_request(0, 4, (96 + 4 + 32)))
#define IMX_DMA1_REQ_TPM2_MX95                  (imx_edma_define_request(0, 5, (96 + 5 + 32)))
#define IMX_DMA1_REQ_PDM_MX95                   (imx_edma_define_request(0, 6, (96 + 6 + 32)))
#define IMX_DMA1_REQ_ADC1_MX95                  (imx_edma_define_request(0, 7, (96 + 7 + 32)))
#define IMX_DMA1_REQ_GPIO1_CH0_MX95             (imx_edma_define_request(0, 8, (96 + 8 + 32)))
#define IMX_DMA1_REQ_GPIO1_CH1_MX95             (imx_edma_define_request(0, 9, (96 + 9 + 32)))
#define IMX_DMA1_REQ_I3C1_TX_MX95               (imx_edma_define_request(0, 10, (96 + 10 + 32)))
#define IMX_DMA1_REQ_I3C1_RX_MX95               (imx_edma_define_request(0, 11, (96 + 11 + 32)))
#define IMX_DMA1_REQ_LPI2C1_TX_MX95             (imx_edma_define_request(0, 12, (96 + 12 + 32)))
#define IMX_DMA1_REQ_LPI2C1_RX_MX95             (imx_edma_define_request(0, 13, (96 + 13 + 32)))
#define IMX_DMA1_REQ_LPI2C2_TX_MX95             (imx_edma_define_request(0, 14, (96 + 14 + 32)))
#define IMX_DMA1_REQ_LPI2C2_RX_MX95             (imx_edma_define_request(0, 15, (96 + 15 + 32)))
#define IMX_DMA1_REQ_LPSPI1_TX_MX95             (imx_edma_define_request(0, 16, (96 + 16 + 32)))
#define IMX_DMA1_REQ_LPSPI1_RX_MX95             (imx_edma_define_request(0, 17, (96 + 17 + 32)))
#define IMX_DMA1_REQ_LPSPI2_TX_MX95             (imx_edma_define_request(0, 18, (96 + 18 + 32)))
#define IMX_DMA1_REQ_LPSPI2_RX_MX95             (imx_edma_define_request(0, 19, (96 + 19 + 32)))
#define IMX_DMA1_REQ_LPUART1_TX_MX95            (imx_edma_define_request(0, 20, (96 + 20 + 32)))
#define IMX_DMA1_REQ_LPUART1_RX_MX95            (imx_edma_define_request(0, 21, (96 + 21 + 32)))
#define IMX_DMA1_REQ_LPUART2_TX_MX95            (imx_edma_define_request(0, 22, (96 + 22 + 32)))
#define IMX_DMA1_REQ_LPUART2_RX_MX95            (imx_edma_define_request(0, 23, (96 + 23 + 32)))
#define IMX_DMA1_REQ_SAI1_TX_MX95               (imx_edma_define_request(0, 24, (96 + 24 + 32)))
#define IMX_DMA1_REQ_SAI1_RX_MX95               (imx_edma_define_request(0, 25, (96 + 25 + 32)))
#define IMX_DMA1_REQ_TPM1_CH0_CH2_MX95          (imx_edma_define_request(0, 26, (96 + 26 + 32)))
#define IMX_DMA1_REQ_TPM1_CH1_CH3_MX95          (imx_edma_define_request(0, 27, (96 + 27 + 32)))
#define IMX_DMA1_REQ_TPM2_CH0_CH2_MX95          (imx_edma_define_request(0, 28, (96 + 28 + 32)))
#define IMX_DMA1_REQ_TPM2_CH1_CH3_MX95          (imx_edma_define_request(0, 29, (96 + 29 + 32)))
#define IMX_DMA1_REQ_RESERVED30_MX95            (imx_edma_define_request(0, 30, (96 + 30 + 32)))

static const unsigned imx95_edma1_requests[IMX95_DMA1_CH_NUM] = {
    IMX_DMA1_REQ_RESERVED0_MX95,
    IMX_DMA1_REQ_CAN1_MX95,
    IMX_DMA1_REQ_LPTMR1_MX95,
    IMX_DMA1_REQ_ELE_MX95,
    IMX_DMA1_REQ_TPM1_MX95,
    IMX_DMA1_REQ_TPM2_MX95,
    IMX_DMA1_REQ_PDM_MX95,
    IMX_DMA1_REQ_ADC1_MX95,
    IMX_DMA1_REQ_GPIO1_CH0_MX95,
    IMX_DMA1_REQ_GPIO1_CH1_MX95,
    IMX_DMA1_REQ_I3C1_TX_MX95,
    IMX_DMA1_REQ_I3C1_RX_MX95,
    IMX_DMA1_REQ_LPI2C1_TX_MX95,
    IMX_DMA1_REQ_LPI2C1_RX_MX95,
    IMX_DMA1_REQ_LPI2C2_TX_MX95,
    IMX_DMA1_REQ_LPI2C2_RX_MX95,
    IMX_DMA1_REQ_LPSPI1_TX_MX95,
    IMX_DMA1_REQ_LPSPI1_RX_MX95,
    IMX_DMA1_REQ_LPSPI2_TX_MX95,
    IMX_DMA1_REQ_LPSPI2_RX_MX95,
    IMX_DMA1_REQ_LPUART1_TX_MX95,
    IMX_DMA1_REQ_LPUART1_RX_MX95,
    IMX_DMA1_REQ_LPUART2_TX_MX95,
    IMX_DMA1_REQ_LPUART2_RX_MX95,
    IMX_DMA1_REQ_SAI1_TX_MX95,
    IMX_DMA1_REQ_SAI1_RX_MX95,
    IMX_DMA1_REQ_TPM1_CH0_CH2_MX95,
    IMX_DMA1_REQ_TPM1_CH1_CH3_MX95,
    IMX_DMA1_REQ_TPM2_CH0_CH2_MX95,
    IMX_DMA1_REQ_TPM2_CH1_CH3_MX95,
    IMX_DMA1_REQ_RESERVED30_MX95,
};

/** @} */ /* End of edma */

#endif /* IMX_EDMA_REQUESTS_H_ */
