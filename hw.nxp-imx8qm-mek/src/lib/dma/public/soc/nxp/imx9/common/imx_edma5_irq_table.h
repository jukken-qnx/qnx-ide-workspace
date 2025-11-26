/*
 * Copyright (c) 2024, BlackBerry Limited.
 * Copyright 2023-2024 NXP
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

#ifndef _IMX_EDMA5_IRQ_TABLE_H_
#define _IMX_EDMA5_IRQ_TABLE_H_

/**
 * @file        src/lib/dma/public/soc/nxp/imx9/common/imx_edma5_irq_table.h
 * @addtogroup  edma5
 * @{
 */

#include <stdint.h>

#define IMX_DMA2_IRQ_MAP_CH_00_MX95     (imx_edma5_define_channel(0, 0, (128 + 32 + 0)))
#define IMX_DMA2_IRQ_MAP_CH_02_MX95     (imx_edma5_define_channel(0, 2, (128 + 32 + 1)))
#define IMX_DMA2_IRQ_MAP_CH_04_MX95     (imx_edma5_define_channel(0, 4, (128 + 32 + 2)))
#define IMX_DMA2_IRQ_MAP_CH_06_MX95     (imx_edma5_define_channel(0, 6, (128 + 32 + 3)))
#define IMX_DMA2_IRQ_MAP_CH_08_MX95     (imx_edma5_define_channel(0, 8, (128 + 32 + 4)))
#define IMX_DMA2_IRQ_MAP_CH_10_MX95     (imx_edma5_define_channel(0, 10, (128 + 32 + 5)))
#define IMX_DMA2_IRQ_MAP_CH_12_MX95     (imx_edma5_define_channel(0, 12, (128 + 32 + 6)))
#define IMX_DMA2_IRQ_MAP_CH_14_MX95     (imx_edma5_define_channel(0, 14, (128 + 32 + 7)))
#define IMX_DMA2_IRQ_MAP_CH_16_MX95     (imx_edma5_define_channel(0, 16, (128 + 32 + 8)))
#define IMX_DMA2_IRQ_MAP_CH_18_MX95     (imx_edma5_define_channel(0, 18, (128 + 32 + 9)))
#define IMX_DMA2_IRQ_MAP_CH_20_MX95     (imx_edma5_define_channel(0, 20, (128 + 32 + 10)))
#define IMX_DMA2_IRQ_MAP_CH_22_MX95     (imx_edma5_define_channel(0, 22, (128 + 32 + 11)))
#define IMX_DMA2_IRQ_MAP_CH_24_MX95     (imx_edma5_define_channel(0, 24, (128 + 32 + 12)))
#define IMX_DMA2_IRQ_MAP_CH_26_MX95     (imx_edma5_define_channel(0, 26, (128 + 32 + 13)))
#define IMX_DMA2_IRQ_MAP_CH_28_MX95     (imx_edma5_define_channel(0, 28, (128 + 32 + 14)))
#define IMX_DMA2_IRQ_MAP_CH_30_MX95     (imx_edma5_define_channel(0, 30, (128 + 32 + 15)))
#define IMX_DMA2_IRQ_MAP_CH_32_MX95     (imx_edma5_define_channel(0, 32, (128 + 32 + 16)))
#define IMX_DMA2_IRQ_MAP_CH_34_MX95     (imx_edma5_define_channel(0, 34, (128 + 32 + 17)))
#define IMX_DMA2_IRQ_MAP_CH_36_MX95     (imx_edma5_define_channel(0, 36, (128 + 32 + 18)))
#define IMX_DMA2_IRQ_MAP_CH_38_MX95     (imx_edma5_define_channel(0, 38, (128 + 32 + 19)))
#define IMX_DMA2_IRQ_MAP_CH_40_MX95     (imx_edma5_define_channel(0, 40, (128 + 32 + 20)))
#define IMX_DMA2_IRQ_MAP_CH_42_MX95     (imx_edma5_define_channel(0, 42, (128 + 32 + 21)))
#define IMX_DMA2_IRQ_MAP_CH_44_MX95     (imx_edma5_define_channel(0, 44, (128 + 32 + 22)))
#define IMX_DMA2_IRQ_MAP_CH_46_MX95     (imx_edma5_define_channel(0, 46, (128 + 32 + 23)))
#define IMX_DMA2_IRQ_MAP_CH_48_MX95     (imx_edma5_define_channel(0, 48, (128 + 32 + 24)))
#define IMX_DMA2_IRQ_MAP_CH_50_MX95     (imx_edma5_define_channel(0, 50, (128 + 32 + 25)))
#define IMX_DMA2_IRQ_MAP_CH_52_MX95     (imx_edma5_define_channel(0, 52, (128 + 32 + 26)))
#define IMX_DMA2_IRQ_MAP_CH_54_MX95     (imx_edma5_define_channel(0, 54, (128 + 32 + 27)))
#define IMX_DMA2_IRQ_MAP_CH_56_MX95     (imx_edma5_define_channel(0, 56, (128 + 32 + 28)))
#define IMX_DMA2_IRQ_MAP_CH_58_MX95     (imx_edma5_define_channel(0, 58, (128 + 32 + 29)))
#define IMX_DMA2_IRQ_MAP_CH_60_MX95     (imx_edma5_define_channel(0, 60, (128 + 32 + 30)))
#define IMX_DMA2_IRQ_MAP_CH_62_MX95     (imx_edma5_define_channel(0, 62, (128 + 32 + 31)))
#define IMX_DMA2_IRQ_MAP_CH_01_MX95     (imx_edma5_define_channel(0, 1, (128 + 32 + 0)))
#define IMX_DMA2_IRQ_MAP_CH_03_MX95     (imx_edma5_define_channel(0, 3, (128 + 32 + 1)))
#define IMX_DMA2_IRQ_MAP_CH_05_MX95     (imx_edma5_define_channel(0, 5, (128 + 32 + 2)))
#define IMX_DMA2_IRQ_MAP_CH_07_MX95     (imx_edma5_define_channel(0, 7, (128 + 32 + 3)))
#define IMX_DMA2_IRQ_MAP_CH_09_MX95     (imx_edma5_define_channel(0, 9, (128 + 32 + 4)))
#define IMX_DMA2_IRQ_MAP_CH_11_MX95     (imx_edma5_define_channel(0, 11, (128 + 32 + 5)))
#define IMX_DMA2_IRQ_MAP_CH_13_MX95     (imx_edma5_define_channel(0, 13, (128 + 32 + 6)))
#define IMX_DMA2_IRQ_MAP_CH_15_MX95     (imx_edma5_define_channel(0, 15, (128 + 32 + 7)))
#define IMX_DMA2_IRQ_MAP_CH_17_MX95     (imx_edma5_define_channel(0, 17, (128 + 32 + 8)))
#define IMX_DMA2_IRQ_MAP_CH_19_MX95     (imx_edma5_define_channel(0, 19, (128 + 32 + 9)))
#define IMX_DMA2_IRQ_MAP_CH_21_MX95     (imx_edma5_define_channel(0, 21, (128 + 32 + 10)))
#define IMX_DMA2_IRQ_MAP_CH_23_MX95     (imx_edma5_define_channel(0, 23, (128 + 32 + 11)))
#define IMX_DMA2_IRQ_MAP_CH_25_MX95     (imx_edma5_define_channel(0, 25, (128 + 32 + 12)))
#define IMX_DMA2_IRQ_MAP_CH_27_MX95     (imx_edma5_define_channel(0, 27, (128 + 32 + 13)))
#define IMX_DMA2_IRQ_MAP_CH_29_MX95     (imx_edma5_define_channel(0, 29, (128 + 32 + 14)))
#define IMX_DMA2_IRQ_MAP_CH_31_MX95     (imx_edma5_define_channel(0, 31, (128 + 32 + 15)))
#define IMX_DMA2_IRQ_MAP_CH_33_MX95     (imx_edma5_define_channel(0, 33, (128 + 32 + 16)))
#define IMX_DMA2_IRQ_MAP_CH_35_MX95     (imx_edma5_define_channel(0, 35, (128 + 32 + 17)))
#define IMX_DMA2_IRQ_MAP_CH_37_MX95     (imx_edma5_define_channel(0, 37, (128 + 32 + 18)))
#define IMX_DMA2_IRQ_MAP_CH_39_MX95     (imx_edma5_define_channel(0, 39, (128 + 32 + 19)))
#define IMX_DMA2_IRQ_MAP_CH_41_MX95     (imx_edma5_define_channel(0, 41, (128 + 32 + 20)))
#define IMX_DMA2_IRQ_MAP_CH_43_MX95     (imx_edma5_define_channel(0, 43, (128 + 32 + 21)))
#define IMX_DMA2_IRQ_MAP_CH_45_MX95     (imx_edma5_define_channel(0, 45, (128 + 32 + 22)))
#define IMX_DMA2_IRQ_MAP_CH_47_MX95     (imx_edma5_define_channel(0, 47, (128 + 32 + 23)))
#define IMX_DMA2_IRQ_MAP_CH_49_MX95     (imx_edma5_define_channel(0, 49, (128 + 32 + 24)))
#define IMX_DMA2_IRQ_MAP_CH_51_MX95     (imx_edma5_define_channel(0, 51, (128 + 32 + 25)))
#define IMX_DMA2_IRQ_MAP_CH_53_MX95     (imx_edma5_define_channel(0, 53, (128 + 32 + 26)))
#define IMX_DMA2_IRQ_MAP_CH_55_MX95     (imx_edma5_define_channel(0, 55, (128 + 32 + 27)))
#define IMX_DMA2_IRQ_MAP_CH_57_MX95     (imx_edma5_define_channel(0, 57, (128 + 32 + 28)))
#define IMX_DMA2_IRQ_MAP_CH_59_MX95     (imx_edma5_define_channel(0, 59, (128 + 32 + 29)))
#define IMX_DMA2_IRQ_MAP_CH_61_MX95     (imx_edma5_define_channel(0, 61, (128 + 32 + 30)))
#define IMX_DMA2_IRQ_MAP_CH_63_MX95     (imx_edma5_define_channel(0, 63, (128 + 32 + 31)))

static const unsigned imx95_edma2_v5_irq_table[IMX95_DMA2_CH_NUM] = {
    IMX_DMA2_IRQ_MAP_CH_00_MX95,
    IMX_DMA2_IRQ_MAP_CH_02_MX95,
    IMX_DMA2_IRQ_MAP_CH_04_MX95,
    IMX_DMA2_IRQ_MAP_CH_06_MX95,
    IMX_DMA2_IRQ_MAP_CH_08_MX95,
    IMX_DMA2_IRQ_MAP_CH_10_MX95,
    IMX_DMA2_IRQ_MAP_CH_12_MX95,
    IMX_DMA2_IRQ_MAP_CH_14_MX95,
    IMX_DMA2_IRQ_MAP_CH_16_MX95,
    IMX_DMA2_IRQ_MAP_CH_18_MX95,
    IMX_DMA2_IRQ_MAP_CH_20_MX95,
    IMX_DMA2_IRQ_MAP_CH_22_MX95,
    IMX_DMA2_IRQ_MAP_CH_24_MX95,
    IMX_DMA2_IRQ_MAP_CH_26_MX95,
    IMX_DMA2_IRQ_MAP_CH_28_MX95,
    IMX_DMA2_IRQ_MAP_CH_30_MX95,
    IMX_DMA2_IRQ_MAP_CH_32_MX95,
    IMX_DMA2_IRQ_MAP_CH_34_MX95,
    IMX_DMA2_IRQ_MAP_CH_36_MX95,
    IMX_DMA2_IRQ_MAP_CH_38_MX95,
    IMX_DMA2_IRQ_MAP_CH_40_MX95,
    IMX_DMA2_IRQ_MAP_CH_42_MX95,
    IMX_DMA2_IRQ_MAP_CH_44_MX95,
    IMX_DMA2_IRQ_MAP_CH_46_MX95,
    IMX_DMA2_IRQ_MAP_CH_48_MX95,
    IMX_DMA2_IRQ_MAP_CH_50_MX95,
    IMX_DMA2_IRQ_MAP_CH_52_MX95,
    IMX_DMA2_IRQ_MAP_CH_54_MX95,
    IMX_DMA2_IRQ_MAP_CH_56_MX95,
    IMX_DMA2_IRQ_MAP_CH_58_MX95,
    IMX_DMA2_IRQ_MAP_CH_60_MX95,
    IMX_DMA2_IRQ_MAP_CH_62_MX95,
    IMX_DMA2_IRQ_MAP_CH_01_MX95,
    IMX_DMA2_IRQ_MAP_CH_03_MX95,
    IMX_DMA2_IRQ_MAP_CH_05_MX95,
    IMX_DMA2_IRQ_MAP_CH_07_MX95,
    IMX_DMA2_IRQ_MAP_CH_09_MX95,
    IMX_DMA2_IRQ_MAP_CH_11_MX95,
    IMX_DMA2_IRQ_MAP_CH_13_MX95,
    IMX_DMA2_IRQ_MAP_CH_15_MX95,
    IMX_DMA2_IRQ_MAP_CH_17_MX95,
    IMX_DMA2_IRQ_MAP_CH_19_MX95,
    IMX_DMA2_IRQ_MAP_CH_21_MX95,
    IMX_DMA2_IRQ_MAP_CH_23_MX95,
    IMX_DMA2_IRQ_MAP_CH_25_MX95,
    IMX_DMA2_IRQ_MAP_CH_27_MX95,
    IMX_DMA2_IRQ_MAP_CH_29_MX95,
    IMX_DMA2_IRQ_MAP_CH_31_MX95,
    IMX_DMA2_IRQ_MAP_CH_33_MX95,
    IMX_DMA2_IRQ_MAP_CH_35_MX95,
    IMX_DMA2_IRQ_MAP_CH_37_MX95,
    IMX_DMA2_IRQ_MAP_CH_39_MX95,
    IMX_DMA2_IRQ_MAP_CH_41_MX95,
    IMX_DMA2_IRQ_MAP_CH_43_MX95,
    IMX_DMA2_IRQ_MAP_CH_45_MX95,
    IMX_DMA2_IRQ_MAP_CH_47_MX95,
    IMX_DMA2_IRQ_MAP_CH_49_MX95,
    IMX_DMA2_IRQ_MAP_CH_51_MX95,
    IMX_DMA2_IRQ_MAP_CH_53_MX95,
    IMX_DMA2_IRQ_MAP_CH_55_MX95,
    IMX_DMA2_IRQ_MAP_CH_57_MX95,
    IMX_DMA2_IRQ_MAP_CH_59_MX95,
    IMX_DMA2_IRQ_MAP_CH_61_MX95,
    IMX_DMA2_IRQ_MAP_CH_63_MX95,
};

/** @} */ /* End of edma5_irq_table */

#endif /* _IMX_EDMA5_IRQ_TABLE_H_ */
