/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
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

#include "imx_acm_drv.h"
#include <startup.h>

/**
 * Helper function. Reports wrong index.
 *
 * @param func String containing function name.
 */
static void imx_acm_wrong_index(const char *const func)
{
    crash("%s :Wrong index", func);
}

/**
 * Sets Audio MUX.
 *
 * @param index Audio MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_aud_mux(const unsigned index, const imx_acm_aud_clk_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_AUD_CLK0_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_AUD_CLK1_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Sets MCLK MUX.
 *
 * @param index MCLK MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_mclk_mux(const unsigned index, const imx_acm_mclk_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_MCLKOUT0_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_MCLKOUT1_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Sets ESAI MUX.
 *
 * @param index ESAI MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_esai_mux(const unsigned index, const imx_acm_esai_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_ESAI0_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
#ifdef VARIANT_qm
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_ESAI1_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
#endif /* VARIANT_qm */
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Sets GPT MUX.
 *
 * @param index GPT MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_gpt_mux(const unsigned index, const imx_acm_gpt_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_GPT0_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_GPT1_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 2:
            out32(IMX_ACM_BASE + IMX_ACM_GPT2_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 3:
            out32(IMX_ACM_BASE + IMX_ACM_GPT3_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 4:
            out32(IMX_ACM_BASE + IMX_ACM_GPT4_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 5:
            out32(IMX_ACM_BASE + IMX_ACM_GPT5_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Sets SAI MUX.
 *
 * @param index SAI MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_sai_mux(const unsigned index, const imx_acm_sai_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_SAI0_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_SAI1_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 2:
            out32(IMX_ACM_BASE + IMX_ACM_SAI2_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 3:
            out32(IMX_ACM_BASE + IMX_ACM_SAI3_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
#ifdef VARIANT_qm
        case 4:
            out32(IMX_ACM_BASE + IMX_ACM_HDMI_RX_SAI0_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 5:
            out32(IMX_ACM_BASE + IMX_ACM_HDMI_TX_SAI0_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 6:
            out32(IMX_ACM_BASE + IMX_ACM_SAI6_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 7:
            out32(IMX_ACM_BASE + IMX_ACM_SAI7_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
#else
        case 4:
            out32(IMX_ACM_BASE + IMX_ACM_SAI4_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        case 5:
            out32(IMX_ACM_BASE + IMX_ACM_SAI5_MCLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
#endif /* VARIANT_qm */
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Sets SPDIF MUX.
 *
 * @param index SPDIF MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_spdif_mux(const unsigned index, const imx_acm_spdif_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_SPDIF0_TX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
#ifdef VARIANT_qm
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_SPDIF1_TX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
#endif /* VARIANT_qm */
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Sets MQS MUX.
 *
 * @param index MQS MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_mqs_mux(const unsigned index, const imx_acm_mqs_mux_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_MQS_TX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Gets Aud MUX.
 *
 * @param index Aud MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_aud_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_AUD_CLK0_CTL);
            break;
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_AUD_CLK1_CTL);
            break;
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

/**
 * Gets MCLK MUX.
 *
 * @param index MCLK MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_mclk_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_MCLKOUT0_CTL);
            break;
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_MCLKOUT1_CTL);
            break;
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

/**
 * Gets ESAI MUX.
 *
 * @param index ESAI MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_esai_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_ESAI0_MCLK_CTL);
            break;
#ifdef VARIANT_qm
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_ESAI1_MCLK_CTL);
            break;
#endif /* VARIANT_qm */
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

/**
 * Gets GPT MUX.
 *
 * @param index GPT MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_gpt_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT0_MUX_CLK_CTL);
            break;
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT1_MUX_CLK_CTL);
            break;
        case 2:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT2_MUX_CLK_CTL);
            break;
        case 3:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT3_MUX_CLK_CTL);
            break;
        case 4:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT4_MUX_CLK_CTL);
            break;
        case 5:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT5_MUX_CLK_CTL);
            break;
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

/**
 * Gets SAI MUX.
 *
 * @param index SAI MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_sai_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI0_MCLK_CTL);
            break;
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI1_MCLK_CTL);
            break;
        case 2:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI2_MCLK_CTL);
            break;
        case 3:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI3_MCLK_CTL);
            break;
#ifdef VARIANT_qm
        case 4:
            return in32(IMX_ACM_BASE + IMX_ACM_HDMI_RX_SAI0_MCLK_CTL);
            break;
        case 5:
            return in32(IMX_ACM_BASE + IMX_ACM_HDMI_TX_SAI0_MCLK_CTL);
            break;
        case 6:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI6_MCLK_CTL);
            break;
        case 7:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI7_MCLK_CTL);
            break;
#else
        case 4:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI4_MCLK_CTL);
            break;
        case 5:
            return in32(IMX_ACM_BASE + IMX_ACM_SAI5_MCLK_CTL);
            break;
#endif /* VARIANT_qm */
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

/**
 * Gets SPDIF MUX.
 *
 * @param index SPDIF MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_spdif_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_SPDIF0_TX_CLK_CTL);
            break;
#ifdef VARIANT_qm
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_SPDIF1_TX_CLK_CTL);
            break;
#endif /* VARIANT_qm */
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

/**
 * Gets MQS MUX.
 *
 * @param index MQS MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_mqs_mux(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_MQS_TX_CLK_CTL);
            break;
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

#ifdef VARIANT_qm
/**
 * Sets ASRC presel. MUX.
 *
 * @param index ASRC MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_asrc_presel(const unsigned index, const imx_acm_asrc0_presel_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_ASRC0_MUX_CLK_CTL, (uint32_t)IMX_ACM_MUX_REG_VAL(val));
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

/**
 * Gets ASRC presel. MUX.
 *
 * @param index ASRC MUX register index.
 *
 * @return Register value.
 */
uint32_t imx_acm_get_asrc0_presel(const unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_ASRC0_MUX_CLK_CTL);
            break;
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}

#else

/**
 * Sets GPT MUX.
 *
 * @param index GPT MUX register index.
 * @param val   Register value.
 */
void imx_acm_set_gpt_event(unsigned index, uint32_t val)
{
    switch (index) {
        case 0:
            out32(IMX_ACM_BASE + IMX_ACM_GPT0_MUX_CLK_CTL + 0x4, val);
            break;
        case 1:
            out32(IMX_ACM_BASE + IMX_ACM_GPT1_MUX_CLK_CTL + 0x4, val);
            break;
        case 2:
            out32(IMX_ACM_BASE + IMX_ACM_GPT2_MUX_CLK_CTL + 0x4, val);
            break;
        case 3:
            out32(IMX_ACM_BASE + IMX_ACM_GPT3_MUX_CLK_CTL + 0x4, val);
            break;
        case 4:
            out32(IMX_ACM_BASE + IMX_ACM_GPT4_MUX_CLK_CTL + 0x4, val);
            break;
        case 5:
            out32(IMX_ACM_BASE + IMX_ACM_GPT5_MUX_CLK_CTL + 0x4, val);
            break;
        default:
            imx_acm_wrong_index(__func__);
            break;
    }
}

uint32_t imx_acm_get_gpt_event(unsigned index)
{
    switch (index) {
        case 0:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT0_MUX_CLK_CTL + 0x4);
            break;
        case 1:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT1_MUX_CLK_CTL + 0x4);
            break;
        case 2:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT2_MUX_CLK_CTL + 0x4);
            break;
        case 3:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT3_MUX_CLK_CTL + 0x4);
            break;
        case 4:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT4_MUX_CLK_CTL + 0x4);
            break;
        case 5:
            return in32(IMX_ACM_BASE + IMX_ACM_GPT5_MUX_CLK_CTL + 0x4);
            break;
        default:
            imx_acm_wrong_index(__func__);
            return 0;
            break;
    }
}
#endif /* VARIANT_qm */

