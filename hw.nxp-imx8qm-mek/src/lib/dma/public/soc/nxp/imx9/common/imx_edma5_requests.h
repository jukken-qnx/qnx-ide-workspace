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

#ifndef IMX_EDMA5_REQUESTS_H_
#define IMX_EDMA5_REQUESTS_H_

/**
 * @file        src/lib/dma/public/soc/nxp/imx9/common/imx_edma5_requests.h
 * @addtogroup  edma5
 * @{
 */

#include <soc/nxp/imx9/common/imx_edma5.h>

/** eDMA2 (v5) channel count on i.MX95. */
#define IMX95_DMA2_CH_NUM                        64
/** eDMA3 (v5) channel count on i.MX95. */
#define IMX95_DMA3_CH_NUM                        64

/* i.MX95 Specific */
/* IMX eDMA2 (v5) */
#define IMX_DMA2_REQ_RESERVED0_MX95             (imx_edma5_define_mux_request(0, 0))
#define IMX_DMA2_REQ_CAN2_MX95                  (imx_edma5_define_mux_request(0, 1))
#define IMX_DMA2_REQ_GPIO2_CH0_MX95             (imx_edma5_define_mux_request(0, 2))
#define IMX_DMA2_REQ_GPIO2_CH1_MX95             (imx_edma5_define_mux_request(0, 3))
#define IMX_DMA2_REQ_GPIO3_CH0_MX95             (imx_edma5_define_mux_request(0, 4))
#define IMX_DMA2_REQ_GPIO3_CH1_MX95             (imx_edma5_define_mux_request(0, 5))
#define IMX_DMA2_REQ_I3C2_TX_MX95               (imx_edma5_define_mux_request(0, 6))
#define IMX_DMA2_REQ_I3C2_RX_MX95               (imx_edma5_define_mux_request(0, 7))
#define IMX_DMA2_REQ_LPI2C3_TX_MX95             (imx_edma5_define_mux_request(0, 8))
#define IMX_DMA2_REQ_LPI2C3_RX_MX95             (imx_edma5_define_mux_request(0, 9))
#define IMX_DMA2_REQ_LPI2C4_TX_MX95             (imx_edma5_define_mux_request(0, 10))
#define IMX_DMA2_REQ_LPI2C4_RX_MX95             (imx_edma5_define_mux_request(0, 11))
#define IMX_DMA2_REQ_LPSPI3_TX_MX95             (imx_edma5_define_mux_request(0, 12))
#define IMX_DMA2_REQ_LPSPI3_RX_MX95             (imx_edma5_define_mux_request(0, 13))
#define IMX_DMA2_REQ_LPSPI4_TX_MX95             (imx_edma5_define_mux_request(0, 14))
#define IMX_DMA2_REQ_LPSPI4_RX_MX95             (imx_edma5_define_mux_request(0, 15))
#define IMX_DMA2_REQ_LPTMR2_MX95                (imx_edma5_define_mux_request(0, 16))
#define IMX_DMA2_REQ_LPUART3_TX_MX95            (imx_edma5_define_mux_request(0, 17))
#define IMX_DMA2_REQ_LPUART3_RX_MX95            (imx_edma5_define_mux_request(0, 18))
#define IMX_DMA2_REQ_LPUART4_TX_MX95            (imx_edma5_define_mux_request(0, 19))
#define IMX_DMA2_REQ_LPUART4_RX_MX95            (imx_edma5_define_mux_request(0, 20))
#define IMX_DMA2_REQ_LPUART5_TX_MX95            (imx_edma5_define_mux_request(0, 21))
#define IMX_DMA2_REQ_LPUART5_RX_MX95            (imx_edma5_define_mux_request(0, 22))
#define IMX_DMA2_REQ_LPUART6_TX_MX95            (imx_edma5_define_mux_request(0, 23))
#define IMX_DMA2_REQ_LPUART6_RX_MX95            (imx_edma5_define_mux_request(0, 24))
#define IMX_DMA2_REQ_TPM3_CH0_CH2_MX95          (imx_edma5_define_mux_request(0, 25))
#define IMX_DMA2_REQ_TPM3_CH1_CH3_MX95          (imx_edma5_define_mux_request(0, 26))
#define IMX_DMA2_REQ_TPM3_OVERFLOW_MX95         (imx_edma5_define_mux_request(0, 27))
#define IMX_DMA2_REQ_TPM4_CH0_CH2_MX95          (imx_edma5_define_mux_request(0, 28))
#define IMX_DMA2_REQ_TPM4_CH1_CH3_MX95          (imx_edma5_define_mux_request(0, 29))
#define IMX_DMA2_REQ_TPM4_OVERFLOW_MX95         (imx_edma5_define_mux_request(0, 30))
#define IMX_DMA2_REQ_TPM5_CH0_CH2_MX95          (imx_edma5_define_mux_request(0, 31))
#define IMX_DMA2_REQ_TPM5_CH1_CH3_MX95          (imx_edma5_define_mux_request(0, 32))
#define IMX_DMA2_REQ_TPM5_OVERFLOW_MX95         (imx_edma5_define_mux_request(0, 33))
#define IMX_DMA2_REQ_TPM6_CH0_CH2_MX95          (imx_edma5_define_mux_request(0, 34))
#define IMX_DMA2_REQ_TPM6_CH1_CH3_MX95          (imx_edma5_define_mux_request(0, 35))
#define IMX_DMA2_REQ_TPM6_OVERFLOW_MX95         (imx_edma5_define_mux_request(0, 36))
#define IMX_DMA2_REQ_FLEXIO1_CH0_MX95           (imx_edma5_define_mux_request(0, 37))
#define IMX_DMA2_REQ_FLEXIO1_CH1_MX95           (imx_edma5_define_mux_request(0, 38))
#define IMX_DMA2_REQ_FLEXIO1_CH2_MX95           (imx_edma5_define_mux_request(0, 39))
#define IMX_DMA2_REQ_FLEXIO1_CH3_MX95           (imx_edma5_define_mux_request(0, 40))
#define IMX_DMA2_REQ_FLEXIO1_CH4_MX95           (imx_edma5_define_mux_request(0, 41))
#define IMX_DMA2_REQ_FLEXIO1_CH5_MX95           (imx_edma5_define_mux_request(0, 42))
#define IMX_DMA2_REQ_FLEXIO1_CH6_MX95           (imx_edma5_define_mux_request(0, 43))
#define IMX_DMA2_REQ_FLEXIO1_CH7_MX95           (imx_edma5_define_mux_request(0, 44))
#define IMX_DMA2_REQ_FLEXIO2_CH0_MX95           (imx_edma5_define_mux_request(0, 45))
#define IMX_DMA2_REQ_FLEXIO2_CH1_MX95           (imx_edma5_define_mux_request(0, 46))
#define IMX_DMA2_REQ_FLEXIO2_CH2_MX95           (imx_edma5_define_mux_request(0, 47))
#define IMX_DMA2_REQ_FLEXIO2_CH3_MX95           (imx_edma5_define_mux_request(0, 48))
#define IMX_DMA2_REQ_FLEXIO2_CH4_MX95           (imx_edma5_define_mux_request(0, 49))
#define IMX_DMA2_REQ_FLEXIO2_CH5_MX95           (imx_edma5_define_mux_request(0, 50))
#define IMX_DMA2_REQ_FLEXIO2_CH6_MX95           (imx_edma5_define_mux_request(0, 51))
#define IMX_DMA2_REQ_FLEXIO2_CH7_MX95           (imx_edma5_define_mux_request(0, 52))
#define IMX_DMA2_REQ_FLEXSPI1_TX_MX95           (imx_edma5_define_mux_request(0, 53))
#define IMX_DMA2_REQ_FLEXSPI1_RX_MX95           (imx_edma5_define_mux_request(0, 54))
#define IMX_DMA2_REQ_GPIO5_CH0_MX95             (imx_edma5_define_mux_request(0, 55))
#define IMX_DMA2_REQ_GPIO5_CH1_MX95             (imx_edma5_define_mux_request(0, 56))
#define IMX_DMA2_REQ_CAN3_MX95                  (imx_edma5_define_mux_request(0, 57))
#define IMX_DMA2_REQ_SAI2_TX_MX95               (imx_edma5_define_mux_request(0, 58))
#define IMX_DMA2_REQ_SAI2_RX_MX95               (imx_edma5_define_mux_request(0, 59))
#define IMX_DMA2_REQ_SAI3_TX_MX95               (imx_edma5_define_mux_request(0, 60))
#define IMX_DMA2_REQ_SAI3_RX_MX95               (imx_edma5_define_mux_request(0, 61))
#define IMX_DMA2_REQ_GPIO4_CH0_MX95             (imx_edma5_define_mux_request(0, 62))
#define IMX_DMA2_REQ_GPIO4_CH1_MX95             (imx_edma5_define_mux_request(0, 63))
#define IMX_DMA2_REQ_RESERVED64_MX95            (imx_edma5_define_mux_request(0, 64))
#define IMX_DMA2_REQ_EARC_1_MX95                (imx_edma5_define_mux_request(0, 65))
#define IMX_DMA2_REQ_EARC_2_MX95                (imx_edma5_define_mux_request(0, 66))
#define IMX_DMA2_REQ_SAI4_TX_MX95               (imx_edma5_define_mux_request(0, 67))
#define IMX_DMA2_REQ_SAI4_RX_MX95               (imx_edma5_define_mux_request(0, 68))
#define IMX_DMA2_REQ_SAI5_TX_MX95               (imx_edma5_define_mux_request(0, 69))
#define IMX_DMA2_REQ_SAI5_RX_MX95               (imx_edma5_define_mux_request(0, 70))
#define IMX_DMA2_REQ_LPI2C5_TX_MX95             (imx_edma5_define_mux_request(0, 71))
#define IMX_DMA2_REQ_LPI2C5_RX_MX95             (imx_edma5_define_mux_request(0, 72))
#define IMX_DMA2_REQ_LPI2C6_TX_MX95             (imx_edma5_define_mux_request(0, 73))
#define IMX_DMA2_REQ_LPI2C6_RX_MX95             (imx_edma5_define_mux_request(0, 74))
#define IMX_DMA2_REQ_LPI2C7_TX_MX95             (imx_edma5_define_mux_request(0, 75))
#define IMX_DMA2_REQ_LPI2C7_RX_MX95             (imx_edma5_define_mux_request(0, 76))
#define IMX_DMA2_REQ_LPI2C8_TX_MX95             (imx_edma5_define_mux_request(0, 77))
#define IMX_DMA2_REQ_LPI2C8_RX_MX95             (imx_edma5_define_mux_request(0, 78))
#define IMX_DMA2_REQ_LPSPI5_TX_MX95             (imx_edma5_define_mux_request(0, 79))
#define IMX_DMA2_REQ_LPSPI5_RX_MX95             (imx_edma5_define_mux_request(0, 80))
#define IMX_DMA2_REQ_LPSPI6_TX_MX95             (imx_edma5_define_mux_request(0, 81))
#define IMX_DMA2_REQ_LPSPI6_RX_MX95             (imx_edma5_define_mux_request(0, 82))
#define IMX_DMA2_REQ_LPSPI7_TX_MX95             (imx_edma5_define_mux_request(0, 83))
#define IMX_DMA2_REQ_LPSPI7_RX_MX95             (imx_edma5_define_mux_request(0, 84))
#define IMX_DMA2_REQ_LPSPI8_TX_MX95             (imx_edma5_define_mux_request(0, 85))
#define IMX_DMA2_REQ_LPSPI8_RX_MX95             (imx_edma5_define_mux_request(0, 86))
#define IMX_DMA2_REQ_LPUART7_TX_MX95            (imx_edma5_define_mux_request(0, 87))
#define IMX_DMA2_REQ_LPUART7_RX_MX95            (imx_edma5_define_mux_request(0, 88))
#define IMX_DMA2_REQ_LPUART8_TX_MX95            (imx_edma5_define_mux_request(0, 89))
#define IMX_DMA2_REQ_LPUART8_RX_MX95            (imx_edma5_define_mux_request(0, 90))
#define IMX_DMA2_REQ_CAN4_MX95                  (imx_edma5_define_mux_request(0, 91))
#define IMX_DMA2_REQ_CAN5_MX95                  (imx_edma5_define_mux_request(0, 92))
#define IMX_DMA2_REQ_RESERVED93_MX95            (imx_edma5_define_mux_request(0, 93))
#define IMX_DMA2_REQ_RESERVED94_MX95            (imx_edma5_define_mux_request(0, 94))

/** @} */ /* End of edma5 */

#endif /* IMX_EDMA5_REQUESTS_H_ */
