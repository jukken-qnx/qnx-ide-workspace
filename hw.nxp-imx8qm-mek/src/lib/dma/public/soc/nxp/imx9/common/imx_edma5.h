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

#ifndef _IMX_EDMA5_H_
#define _IMX_EDMA5_H_

/**
 * @file        src/lib/dma/public/soc/nxp/imx9/common/imx9_common/edma5.h
 * @addtogroup  edma5
 * @{
 */

#include <stdint.h>

#define IMX_EDMA5_MP_SIZE           0x10000
#define IMX_EDMA5_TCD_SIZE          0x08000

/** DMA channel IRQ and source MUX definitions.
* bits: 31..31 - 1 = SW request, 0 = peripheral request
*       30  28 - request version
*       20..11 - eDMA channel irq number or source MUX number
*        9..7  - eDMA controller index
*        6..0  - request channel (or source ID) number
*/
#define IMX_DMA_CHANNEL_VERSION_MASK                0x70000000U
#define IMX_DMA_CHANNEL_VERSION_SHIFT               28U
#define IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_MASK     0x001FF800U  //or source MUX number
#define IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_SHIFT    11U
#define IMX_DMA_CHANNEL_DMA_NUMBER_MASK             0x00000380U
#define IMX_DMA_CHANNEL_DMA_NUMBER_SHIFT            7U
#define IMX_DMA_CHANNEL_CHANNEL_NUMBER_MASK         0x0000003FU
#define IMX_DMA_CHANNEL_CHANNEL_NUMBER_SHIFT        0

#define IMX_DMA_REQUEST_VERSION_5                   (2U)       //support for 64-channel eDMA v5 with more than 90 MUX-ed sources
#define IMX_DMA5_VERSION                            (IMX_DMA_REQUEST_VERSION_5)
#define IMX_DMA5_REQ_SW                             (0x80000000 | (IMX_DMA5_VERSION << IMX_DMA_CHANNEL_VERSION_SHIFT))

#define imx_edma5_define_channel(_edma_num_,_channel_num_,_irq_num_) ( \
        (((_irq_num_)     << IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_SHIFT)  & ((uint32_t)IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_MASK)) | \
        (((_edma_num_)    << IMX_DMA_CHANNEL_DMA_NUMBER_SHIFT)          & ((uint32_t)IMX_DMA_CHANNEL_DMA_NUMBER_MASK)) | \
        (((_channel_num_) << IMX_DMA_CHANNEL_CHANNEL_NUMBER_SHIFT)      & IMX_DMA_CHANNEL_CHANNEL_NUMBER_MASK) | \
        ((IMX_DMA5_VERSION << IMX_DMA_CHANNEL_VERSION_SHIFT) & IMX_DMA_CHANNEL_VERSION_MASK) \
)
#define imx_edma5_define_mux_request(_edma_num_,_mux_num_) ( \
        (((_mux_num_)     << IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_SHIFT)  & ((uint32_t)IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_MASK)) | \
        (((_edma_num_)    << IMX_DMA_CHANNEL_DMA_NUMBER_SHIFT)          & ((uint32_t)IMX_DMA_CHANNEL_DMA_NUMBER_MASK)) | \
        ((IMX_DMA5_VERSION << IMX_DMA_CHANNEL_VERSION_SHIFT) & IMX_DMA_CHANNEL_VERSION_MASK) \
)
#define imx_edma5_channel_get_irq_number(_channel_)         (uint32_t)((((_channel_) & IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_MASK) >> IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_SHIFT))
#define imx_edma5_channel_get_dma_number(_channel_)         (uint32_t)((((_channel_) & IMX_DMA_CHANNEL_DMA_NUMBER_MASK) >> IMX_DMA_CHANNEL_DMA_NUMBER_SHIFT))
#define imx_edma5_channel_get_channel_number(_channel_)     (uint32_t)((((_channel_) & IMX_DMA_CHANNEL_CHANNEL_NUMBER_MASK) >> IMX_DMA_CHANNEL_CHANNEL_NUMBER_SHIFT))
#define imx_edma5_channel_get_version(_channel_)            (uint32_t)((((_channel_) & IMX_DMA_CHANNEL_VERSION_MASK) >> IMX_DMA_CHANNEL_VERSION_SHIFT))

#define imx_edma5_channel_get_mux_number(_channel_)         (uint32_t)((((_channel_) & IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_MASK) >> IMX_DMA_CHANNEL_CHANNEL_IRQ_NUMBER_SHIFT))

/* Helper macros defining number of bits */
#define IMX_DMA_NBITS_8                8
#define IMX_DMA_NBITS_16               16
#define IMX_DMA_NBITS_24               24
#define IMX_DMA_NBITS_32               32
#define IMX_DMA_NBITS_64               64
#define IMX_DMA_NBITS_128              128
#define IMX_DMA_NBITS_256              256
#define IMX_DMA_NBITS_512              512

/** @} */ /* End of edma5 */

#endif /* _IMX_EDMA5_H_ */
