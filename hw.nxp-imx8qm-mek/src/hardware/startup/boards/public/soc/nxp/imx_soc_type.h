/*
 * Copyright (c) 2024-2025, BlackBerry Limited.
 * Copyright 2023, 2025 NXP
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

#ifndef IMX_SOC_TYPE_H_
#define IMX_SOC_TYPE_H_

/* i.mx chip revision list */
#define IMX_CHIP_REV_A              0x00U
#define IMX_CHIP_REV_B              0x01U
#define IMX_CHIP_REV_C              0x02U

/* i.mx chip types list */
#define IMX_IMX8QM_MCU_TYPE         0x01U
#define IMX_IMX8QXP_MCU_TYPE        0x02U
#define IMX_IMX8DXP_MCU_TYPE        0x03U
#define IMX_IMX8DXL_MCU_TYPE        0x0EU

#define IMX_IMX8MM_MCU_TYPE         0x80U
#define IMX_IMX8MML_MCU_TYPE        0x81U
#define IMX_IMX8MMD_MCU_TYPE        0x82U
#define IMX_IMX8MMDL_MCU_TYPE       0x83U
#define IMX_IMX8MMS_MCU_TYPE        0x84U
#define IMX_IMX8MMSL_MCU_TYPE       0x85U
#define IMX_IMX8MQ_MCU_TYPE         0x90U
#define IMX_IMX8MQL_MCU_TYPE        0x91U
#define IMX_IMX8MD_MCU_TYPE         0x92U
#define IMX_IMX8MP_MCU_TYPE         0xA0U
#define IMX_IMX8MP6_MCU_TYPE        0xA1U
#define IMX_IMX8MPL_MCU_TYPE        0xA2U
#define IMX_IMX8MPD_MCU_TYPE        0xA3U
#define IMX_IMX8MPUL_MCU_TYPE       0xA4U
#define IMX_IMX8MN_MCU_TYPE         0xB0U
#define IMX_IMX8MNL_MCU_TYPE        0xB1U
#define IMX_IMX8MND_MCU_TYPE        0xB2U
#define IMX_IMX8MNDL_MCU_TYPE       0xB3U
#define IMX_IMX8MNS_MCU_TYPE        0xB4U
#define IMX_IMX8MNSL_MCU_TYPE       0xB5U
#define IMX_IMX93_MCU_TYPE          0xC0U
#define IMX_IMX9351_MCU_TYPE        0xC1U
#define IMX_IMX9332_MCU_TYPE        0xC2U
#define IMX_IMX9331_MCU_TYPE        0xC3U
#define IMX_IMX9322_MCU_TYPE        0xC4U
#define IMX_IMX9321_MCU_TYPE        0xC5U
#define IMX_IMX9312_MCU_TYPE        0xC6U
#define IMX_IMX9311_MCU_TYPE        0xC7U
#define IMX_IMX9302_MCU_TYPE        0xC8U
#define IMX_IMX9301_MCU_TYPE        0xC9U
#define IMX_IMX95_MCU_TYPE          0xD0U
#define IMX_IMX91_MCU_TYPE          0xE0U
#define IMX_IMX9111_MCU_TYPE        0xE1U
#define IMX_IMX9101_MCU_TYPE        0xE2U
#define IMX_IMX943_MCU_TYPE         0xF0U

#define IMX_MCU_TYPE_MASK           0xF0U
#define IMX_MCU_VARIANT_MASK        0x0FU
#endif
