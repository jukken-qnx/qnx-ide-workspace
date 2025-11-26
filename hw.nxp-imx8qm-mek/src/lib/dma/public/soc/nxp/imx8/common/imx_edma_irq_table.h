/*
 * Copyright 2023-2024, BlackBerry Limited.
 * Copyright 2023 NXP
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
#ifndef _IMX_EDMA_IRQ_TABLE_H_
#define _IMX_EDMA_IRQ_TABLE_H_

/**
 * @file        src/lib/dma/public/aarch64/imx8_common/imx_edma_irq_table.h
 * @addtogroup  edma
 * @{
 */

#include <stdint.h>

#define IRQ_TBL_COLUMNS     2
#define IRQ_TBL_CHN_INDEX   0
#define IRQ_TBL_IRQ_INDEX   1

static const unsigned imx93_edma_v4_irq_table[][IRQ_TBL_COLUMNS] = {
        //channel, IRQ
        { 0, (128 + 32 + 0)},
        { 2, (128 + 32 + 1)},
        { 4, (128 + 32 + 2)},
        { 6, (128 + 32 + 3)},
        { 8, (128 + 32 + 4)},
        {10, (128 + 32 + 5)},
        {12, (128 + 32 + 6)},
        {14, (128 + 32 + 7)},
        {16, (128 + 32 + 8)},
        {18, (128 + 32 + 9)},
        {20, (128 + 32 + 10)},
        {22, (128 + 32 + 11)},
        {24, (128 + 32 + 12)},
        {26, (128 + 32 + 13)},
        {28, (128 + 32 + 14)},
        {30, (128 + 32 + 15)},
        {32, (128 + 32 + 16)},
        {34, (128 + 32 + 17)},
        {36, (128 + 32 + 18)},
        {38, (128 + 32 + 19)},
        {40, (128 + 32 + 20)},
        {42, (128 + 32 + 21)},
        {44, (128 + 32 + 22)},
        {46, (128 + 32 + 23)},
        {48, (128 + 32 + 24)},
        {50, (128 + 32 + 25)},
        {52, (128 + 32 + 26)},
        {54, (128 + 32 + 27)},
        {56, (128 + 32 + 28)},
        {58, (128 + 32 + 29)},
        {60, (128 + 32 + 30)},
        {62, (128 + 32 + 31)},
        { 1, (128 + 32 + 0)},
        { 3, (128 + 32 + 1)},
        { 5, (128 + 32 + 2)},
        { 7, (128 + 32 + 3)},
        { 9, (128 + 32 + 4)},
        {11, (128 + 32 + 5)},
        {13, (128 + 32 + 6)},
        {15, (128 + 32 + 7)},
        {17, (128 + 32 + 8)},
        {19, (128 + 32 + 9)},
        {21, (128 + 32 + 10)},
        {23, (128 + 32 + 11)},
        {25, (128 + 32 + 12)},
        {27, (128 + 32 + 13)},
        {29, (128 + 32 + 14)},
        {31, (128 + 32 + 15)},
        {33, (128 + 32 + 16)},
        {35, (128 + 32 + 17)},
        {37, (128 + 32 + 18)},
        {39, (128 + 32 + 19)},
        {41, (128 + 32 + 20)},
        {43, (128 + 32 + 21)},
        {45, (128 + 32 + 22)},
        {47, (128 + 32 + 23)},
        {49, (128 + 32 + 24)},
        {51, (128 + 32 + 25)},
        {53, (128 + 32 + 26)},
        {55, (128 + 32 + 27)},
        {57, (128 + 32 + 28)},
        {59, (128 + 32 + 29)},
        {61, (128 + 32 + 30)},
        {63, (128 + 32 + 31)},
};



/** @} */ /* End of edma_irq_table */

#endif /* _IMX_EDMA_IRQ_TABLE_H_ */
