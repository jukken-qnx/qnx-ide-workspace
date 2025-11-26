/*
 * Copyright 2018, 2023, 2024 BlackBerry Limited.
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
 */

#include <proto.h>

/* Database with information about reference clock registers. */
static ctrl_db_t clock_db[] = {
    { .id = XZYNQ_CPU_CTRL,         .offset = CRF_ACPU_REF,           .domain = FULL_POWER_DOMAIN,  .src_sel[0] = APLL_T,         .src_sel[1] = IOPLL_TO_FPD_T, .src_sel[2] = DPLL_T,       .div_count = 1 },
    { .id = XZYNQ_DBG_TRACE_CTRL,   .offset = CRF_DBG_TRACE_REF,      .domain = FULL_POWER_DOMAIN,  .src_sel[0] = IOPLL_TO_FPD_T, .src_sel[1] = DPLL_T,         .src_sel[2] = APLL_T,        .div_count = 1 },
    { .id = XZYNQ_DBG_FPD_CTRL,     .offset = CRF_DBG_FPD_REF,        .domain = FULL_POWER_DOMAIN,  .src_sel[0] = IOPLL_TO_FPD_T, .src_sel[1] = DPLL_T,         .src_sel[2] = APLL_T,        .div_count = 1 },
    { .id = XZYNQ_DP_VIDEO_CTRL,    .offset = CRF_DP_VIDEO_REF,       .domain = FULL_POWER_DOMAIN,  .src_sel[0] = VPLL_T,         .src_sel[1] = DPLL_T,         .src_sel[2] = RPLL_TO_FPD_T, .div_count = 2 },
    { .id = XZYNQ_DP_AUDIO_CTRL,    .offset = CRF_DP_AUDIO_REF,       .domain = FULL_POWER_DOMAIN,  .src_sel[0] = VPLL_T,         .src_sel[1] = DPLL_T,         .src_sel[2] = RPLL_TO_FPD_T, .div_count = 2 },
    { .id = XZYNQ_DP_STC_CTRL,      .offset = CRF_DP_STC_REF,         .domain = FULL_POWER_DOMAIN,  .src_sel[0] = VPLL_T,         .src_sel[1] = DPLL_T,         .src_sel[2] = RPLL_TO_FPD_T, .div_count = 2 },
    { .id = XZYNQ_DDR_CTRL,         .offset = CRF_DDR_REF,            .domain = FULL_POWER_DOMAIN,  .src_sel[0] = DPLL_T,         .src_sel[1] = VPLL_T,                                      .div_count = 1 },
    { .id = XZYNQ_GPU_CTRL,         .offset = CRF_GPU_REF,            .domain = FULL_POWER_DOMAIN,  .src_sel[0] = IOPLL_TO_FPD_T, .src_sel[1] = VPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_SATA_CTRL,        .offset = CRF_SATA_REF,           .domain = FULL_POWER_DOMAIN,  .src_sel[0] = IOPLL_TO_FPD_T, .src_sel[1] = APLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_PCIE_CTRL,        .offset = CRF_PCIE_REF,           .domain = FULL_POWER_DOMAIN,  .src_sel[0] = IOPLL_TO_FPD_T, .src_sel[1] = RPLL_TO_FPD_T,  .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_FPD_DMA_CTRL,     .offset = CRF_FPD_DMA_REF,        .domain = FULL_POWER_DOMAIN,  .src_sel[0] = APLL_T,         .src_sel[1] = VPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_DPDMA_CTRL,       .offset = CRF_DPDMA_REF,          .domain = FULL_POWER_DOMAIN,  .src_sel[0] = APLL_T,         .src_sel[1] = VPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_TOPSW_LSBUS_CTRL, .offset = CRF_TOPSW_LSBUS_REF,    .domain = FULL_POWER_DOMAIN,  .src_sel[0] = APLL_T,         .src_sel[1] = IOPLL_TO_FPD_T, .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_TOPSW_TSTMP_CTRL, .offset = CRF_TOPSW_TSTMP_REF,    .domain = FULL_POWER_DOMAIN,  .src_sel[0] = IOPLL_TO_FPD_T, .src_sel[1] = DPLL_T,         .src_sel[2] = APLL_T,        .div_count = 1 },
    { .id = XZYNQ_USB3_DUAL_CTRL,   .offset = CRL_APB_USB3_DUAL_REF,  .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_GEM0_CTRL,        .offset = CRL_APB_GEM_REF(0),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_GEM1_CTRL,        .offset = CRL_APB_GEM_REF(1),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_GEM2_CTRL,        .offset = CRL_APB_GEM_REF(2),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_GEM3_CTRL,        .offset = CRL_APB_GEM_REF(3),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_USB0_CTRL,        .offset = CRL_APB_USB_REF(0),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_USB1_CTRL,        .offset = CRL_APB_USB_REF(1),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_QSPI_CTRL,        .offset = CRL_APB_QSPI_REF,       .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_SDIO_CTRL,        .offset = CRL_APB_SDIO_REF(0),    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = VPLL_T,        .div_count = 2 },
    { .id = XZYNQ_UART0_CTRL,       .offset = CRL_APB_UART_REF(0),    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_UART1_CTRL,       .offset = CRL_APB_UART_REF(1),    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_SPI0_CTRL,        .offset = CRL_APB_SPI_REF(0),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_SPI1_CTRL,        .offset = CRL_APB_SPI_REF(1),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_CAN0_CTRL,        .offset = CRL_APB_CAN_REF(0),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_CAN1_CTRL,        .offset = CRL_APB_CAN_REF(1),     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_CPU_R5_CTRL,      .offset = CRL_APB_CPU_R5_REF,     .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_IOU_SWITCH_CTRL,  .offset = CRL_APB_IOU_SWITCH_REF, .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_CSU_PLL_CTRL,     .offset = CRL_APB_CSU_PLL_REF,    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_PCAP_CTRL,        .offset = CRL_APB_PCAP_REF,       .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_LPD_SWITCH_CTRL,  .offset = CRL_APB_LPD_SWITCH_REF, .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_LPD_SBUS_CTRL,    .offset = CRL_APB_LPD_LSBUS_REF,  .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_DBG_LPD_CTRL,     .offset = CRL_APB_DBG_LPD_REF,    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_NAND_CTRL,        .offset = CRL_APB_NAND_REF,       .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_LPD_DMA_CTRL,     .offset = CRL_APB_LPD_DMA_REF,    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 1 },
    { .id = XZYNQ_PL0_CTRL,         .offset = CRL_APB_PL_REF(0),      .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_PL1_CTRL,         .offset = CRL_APB_PL_REF(1),      .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_PL2_CTRL,         .offset = CRL_APB_PL_REF(2),      .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_PL3_CTRL,         .offset = CRL_APB_PL_REF(3),      .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_GEM_TSU_CTRL,     .offset = CRL_APB_GEM_TSU_REF,    .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_AMS_CTRL,         .offset = CRL_APB_AMS_REF,        .domain = LOW_POWER_DOMAIN,   .src_sel[0] = RPLL_T ,        .src_sel[1] = IOPLL_T ,       .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_I2C0_CTRL,        .offset = CRL_APB_I2C0_REF,       .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_I2C1_CTRL,        .offset = CRL_APB_I2C1_REF,       .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 2 },
    { .id = XZYNQ_TIMESTAMP_CTRL,   .offset = CRL_APB_TIMESTAMP_REF,  .domain = LOW_POWER_DOMAIN,   .src_sel[0] = IOPLL_T,        .src_sel[1] = RPLL_T,         .src_sel[2] = DPLL_T,        .div_count = 1 },
};
const int clock_db_size = (int)(sizeof(clock_db)/sizeof(ctrl_db_t));

const char* pll_id_to_str(pll_id_t id)
{
    switch (id)
    {
        case IOPLL_T:
            return "IOPLL";
        case RPLL_T:
            return "RPLL";
        case APLL_T:
            return "APLL";
        case DPLL_T:
            return "DPLL";
        case VPLL_T:
            return "VPLL";
        case IOPLL_TO_FPD_T:
            return "IOPLL_TO_FPD";
        case RPLL_TO_FPD_T:
            return "RPLL_TO_FPD";
        default:
            return "unknown";
    }
}

static uint32_t get_pss_ref_clk_freq(void)
{
    unsigned hwi_off;
    hwi_tag* tag_inputclk;
    uint32_t clk_freq = 0;

    hwi_off = hwi_find_device(XZYNQ_HWI_PSS_REF_CLK, 0);
    if (hwi_off != HWI_NULL_OFF)
    {
        tag_inputclk = hwi_tag_find(hwi_off, HWI_TAG_NAME_inputclk, NULL);
        if (tag_inputclk != NULL)
        {
            clk_freq = tag_inputclk->inputclk.clk;
        }
    }

    if (clk_freq == 0)
    {
        slogerr("%s(): pss_ref_clk not found in the syspage", __FUNCTION__);
    }

    return clk_freq;
}

static int calc_divisors(uint64_t base_clock, uint64_t target_clock, uint32_t *div0, uint32_t *div1)
{
    uint32_t i;
    uint32_t target_div = (uint32_t)(base_clock / target_clock) + (uint32_t)((base_clock % target_clock) ? 1 : 0);

    for (i = 1; i <= target_div; i++)
    {
        if ((target_div % i) == 0)
        {
            *div0 = target_div / i;
            *div1 = i;
            if ((*div0 <= CRL_APB_DIVISOR0_MAX) &&
                (*div1 <= CRL_APB_DIVISOR1_MAX))
            {
                return 0;
            }
        }
    }

    return -1;
}

int clk_dev_init(clk_dev_t* cinfo)
{
    cinfo->crl_base = (uintptr_t)mmap_device_memory( NULL, XZYNQ_CRL_APB_SIZE,
                                            PROT_READ | PROT_WRITE | PROT_NOCACHE, 0,
                                            XZYNQ_CRL_APB_OFFSET);

    if (cinfo->crl_base == (uintptr_t)MAP_FAILED)
    {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s(): cannot access to low power clock region",
                    __FUNCTION__);
        return -1;
    }

    cinfo->crf_base = (uintptr_t)mmap_device_memory( NULL, XZYNQ_CRF_APB_SIZE,
                                            PROT_READ | PROT_WRITE | PROT_NOCACHE, 0,
                                            XZYNQ_CRF_APB_OFFSET);

    if (cinfo->crf_base == (uintptr_t)MAP_FAILED)
    {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s(): cannot access to full power clock region",
                    __FUNCTION__);
        return -1;
    }
    return 0;
}

uint64_t clk_dev_get_pll_freq(clk_dev_t* cinfo, pll_id_t srcsel)
{
    uintptr_t pll_base = 0;
    uintptr_t pll_to_pd_base = 0;
    uint32_t pll_ctrl_reg = 0;
    uint32_t pll_to_pd_ctrl_reg = 0;
    uint8_t pll_to_pd_divider = 0;
    uint64_t clk;

    switch (srcsel)
    {
        case IOPLL_T:
            pll_base = cinfo->crl_base + XZYNQ_IOPLL_BASE;
            break;
        case RPLL_T:
            pll_base = cinfo->crl_base + XZYNQ_RPLL_BASE;
            break;
        case APLL_T:
            pll_base = cinfo->crf_base + XZYNQ_APLL_BASE;
            break;
        case DPLL_T:
            pll_base = cinfo->crf_base + XZYNQ_DPLL_BASE;
            break;
        case VPLL_T:
            pll_base = cinfo->crf_base + XZYNQ_VPLL_BASE;
            break;
        case IOPLL_TO_FPD_T:
            pll_to_pd_base = cinfo->crl_base + XZYNQ_IOPLL_TO_FPD_BASE;
            pll_base = cinfo->crl_base + XZYNQ_IOPLL_BASE;
            break;
        case RPLL_TO_FPD_T:
            pll_to_pd_base = cinfo->crl_base + XZYNQ_RPLL_TO_FPD_BASE;
            pll_base = cinfo->crl_base + XZYNQ_RPLL_BASE;
            break;
        case PSS_REF_CLK_T:
            return get_pss_ref_clk_freq();
        default:
            slogerr("%s(): unknown type of source clock",
                    __FUNCTION__);
            return 0;
    }

    if (pll_to_pd_base)
    {
        pll_to_pd_ctrl_reg = in32(pll_to_pd_base);
        pll_to_pd_divider = (uint8_t)XZYNQ_PLL_TO_PD_CTRL_GET_DIV0(pll_to_pd_ctrl_reg);
    }

    pll_ctrl_reg = in32(pll_base + XZYNQ_PLL_CTRL_OFFSET);

    /* Check if bypass is enabled. */
    if ((pll_ctrl_reg & XZYNQ_PLL_CTRL_BYPASS_FLAG) == XZYNQ_PLL_CTRL_BYPASS_FLAG)
    {
        /* If bypass is enabled, the source clock is selected using POST_SRC. */
        if (XZYNQ_PLL_SRC_PSS_CHECK(XZYNQ_PLL_CTRL_GET_POST_SRC(pll_ctrl_reg)))
        {
            clk = get_pss_ref_clk_freq();
            if (pll_to_pd_divider)
            {
                return clk / pll_to_pd_divider;
            }
            else
            {
                return clk;
            }
        }
        else
        {
            /* We currently only support PSS_REF_CLK. */
            slogerr("%s() : unsupported post source value for PLL %s (%d)",
                __FUNCTION__, pll_id_to_str(srcsel),
                XZYNQ_PLL_CTRL_GET_POST_SRC(pll_ctrl_reg));
            return 0;
        }
    }
    else
    {
        /* If bypass is disabled, the source clock is selected using PRE_SRC. */
        if (XZYNQ_PLL_SRC_PSS_CHECK(XZYNQ_PLL_CTRL_GET_PRE_SRC(pll_ctrl_reg)))
        {
            clk = get_pss_ref_clk_freq() * (XZYNQ_PLL_CTRL_GET_FBDIV(pll_ctrl_reg) >> XZYNQ_PLL_CTRL_GET_DIV2_FLAG(pll_ctrl_reg));
            if (pll_to_pd_divider)
            {
                return clk / pll_to_pd_divider;
            }
            else
            {
                return clk;
            }
        }
        else
        {
            /* We currently only support PSS_REF_CLK. */
            slogerr("%s() : unsupported pre source value for PLL %s (%d)",
                __FUNCTION__, pll_id_to_str(srcsel),
                XZYNQ_PLL_CTRL_GET_PRE_SRC(pll_ctrl_reg));
            return 0;
        }
    }
}

int clk_dev_dinit(clk_dev_t* cinfo)
{
    if ((munmap_device_memory((void*)cinfo->crf_base, XZYNQ_CRF_APB_SIZE) < 0) ||
        (munmap_device_memory((void*)cinfo->crl_base, XZYNQ_CRL_APB_SIZE) < 0))
    {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s(): cannot free memory",
                    __FUNCTION__);
        return -1;
    }
    return 0;
}

ctrl_db_t* get_clock_descriptor(ctrl_id_t id)
{
    int i = id;
    int i_start = i;
    if (i >= clock_db_size)
    {
        slogerr("%s() : bad clock id(%d. But max is %d)",__FUNCTION__,  i, clock_db_size-1);
        return NULL;
    }
    do
    {
        if (clock_db[i].id == id)
        {
            return &clock_db[i];
        }

        i++;

        if (i >= clock_db_size)
        {
            i = 0;
        }

    } while (i != i_start);

    return NULL;
}

int xzynq_clk_control(clk_dev_t* clk_dev, ctrl_id_t id, int action)
{
    uint32_t ctrl_reg_value = 0;
    uintptr_t ctrl_reg_ptr = 0;
    ctrl_db_t* clk = get_clock_descriptor(id);
    if (clk == NULL)
    {
        slogerr("%s() : Unknown clock requested (%d)", __FUNCTION__, id);
        return -1;
    }
    ctrl_reg_ptr = ((clk->domain == FULL_POWER_DOMAIN) ? clk_dev->crf_base : clk_dev->crl_base);
    ctrl_reg_ptr += clk->offset;
    ctrl_reg_value = in32(ctrl_reg_ptr);


    /* Enable disable flag is bit 24, except USB and gem registers. */
    if ((id >= XZYNQ_USB3_DUAL_CTRL) && (id <= XZYNQ_USB1_CTRL))
    {
        if (action == CLK_ENABLE)
        {
            ctrl_reg_value |= CRL_APB_USB_CLKACT_FLAG;
        }
        else
        {
            ctrl_reg_value &= ~CRL_APB_USB_CLKACT_FLAG;
        }
    }
    else
    {
        if (action == CLK_ENABLE)
        {
            ctrl_reg_value |= CRL_APB_CLKACT_FLAG;
        }
        else
        {
            ctrl_reg_value &= ~CRL_APB_CLKACT_FLAG;
        }
    }

    out32(ctrl_reg_ptr , ctrl_reg_value);

    return 0;
}

int xzynq_clk_set_freq(clk_dev_t* clk_dev, ctrl_id_t id, unsigned long freq)
{
    uint32_t ctrl_reg_value = 0;
    uintptr_t ctrl_reg_ptr = 0;
    ctrl_db_t* clk = get_clock_descriptor(id);
    pll_id_t pll_src;
    unsigned long base_clock = 0;
    uint32_t div0 = 0, div1 = 0;
    int err;

    if (clk == NULL)
    {
        slogerr("%s() : Unknown clock requested (%d)", __FUNCTION__, id);
        return -1;
    }
    ctrl_reg_ptr = ((clk->domain == FULL_POWER_DOMAIN) ? clk_dev->crf_base : clk_dev->crl_base);
    ctrl_reg_ptr += clk->offset;
    ctrl_reg_value = in32(ctrl_reg_ptr);

    err = get_pll_src(clk, (uint8_t)CRL_APB_GET_SRCSEL(ctrl_reg_value), &(pll_src));
    if (err != 0)
    {
        slogerr("%s() : cannot detect source PLL", __FUNCTION__);
        return -1;
    }

    base_clock = clk_dev_get_pll_freq(clk_dev, pll_src);
    if (base_clock == 0)
    {
        slogerr("%s() : cannot read source clock frequency for PLL %s",
            __FUNCTION__, pll_id_to_str(pll_src));
        return -1;
    }

    if (clk->div_count == 1)
    {
        div0 = (uint32_t)(base_clock / freq);
        ctrl_reg_value &= ~CRL_APB_DIVISOR0_MASK;
        ctrl_reg_value |= CRL_APB_SET_DIVISOR0(div0);
    }
    else
    {
        if (calc_divisors(base_clock, freq, &div0, &div1) != 0)
        {
            slogerr("%s() : cannot calculate divisors for frequency %lu(base freq. %lu)", __FUNCTION__, freq, base_clock);
            return -1;
        }
        ctrl_reg_value &= ~(CRL_APB_DIVISOR0_MASK | CRL_APB_DIVISOR1_MASK);
        ctrl_reg_value |= CRL_APB_SET_DIVISOR0(div0) | CRL_APB_SET_DIVISOR1(div1);
    }

    out32(ctrl_reg_ptr, ctrl_reg_value);
    return 0;
}


unsigned long xzynq_clk_get_freq(clk_dev_t* clk_dev, ctrl_id_t id)
{
    uint32_t ctrl_reg_value = 0;
    uintptr_t ctrl_reg_ptr = 0;
    ctrl_db_t* clk = get_clock_descriptor(id);
    pll_id_t pll_src;
    unsigned long base_clock = 0;
    int err;

    if (clk == NULL)
    {
        slogerr("%s() : Unknown clock requested (%d)", __FUNCTION__, id);
        return 0;
    }
    ctrl_reg_ptr = ((clk->domain == FULL_POWER_DOMAIN) ? clk_dev->crf_base : clk_dev->crl_base);
    ctrl_reg_ptr += clk->offset;
    ctrl_reg_value = in32(ctrl_reg_ptr);

    err = get_pll_src(clk, (uint8_t)CRL_APB_GET_SRCSEL(ctrl_reg_value), &(pll_src));
    if (err != 0)
    {
        slogerr("%s() : cannot detect source PLL", __FUNCTION__);
        return 0;
    }

    base_clock = clk_dev_get_pll_freq(clk_dev, pll_src);
    if (base_clock == 0)
    {
        slogerr("%s() : cannot read source clock for PLL %s", __FUNCTION__,
            pll_id_to_str(pll_src));
        return 0;
    }

    /* Full power domain devices use only one divisor. Except following:
     *     XZYNQ_DP_STC_CTRL, XZYNQ_DP_AUDIO_CTRL, XZYNQ_DP_VIDEO_CTRL */
    if (clk->div_count == 1)
    {
        return base_clock / CRL_APB_GET_DIVISOR0(ctrl_reg_value);
    }
    else
    {
        return base_clock / (CRL_APB_GET_DIVISOR0(ctrl_reg_value) * CRL_APB_GET_DIVISOR1(ctrl_reg_value));
    }
}

int get_pll_src(ctrl_db_t* clk, uint8_t src_sel_value, pll_id_t* pll_id)
{
    if (src_sel_value > 7)
    {
        slogerr("%s() : illegal src_sel value %d", __FUNCTION__, src_sel_value);
        return -1;
    }

    if ((clk->id == XZYNQ_TIMESTAMP_CTRL) && (src_sel_value & TIMESTAMP_PSS_REF_SRCSEL))
    {
        *pll_id = PSS_REF_CLK_T;
        return 0;
    }

    src_sel_value &= 3;

    /* Except for DDR clocks */
    if (clk->id == XZYNQ_DDR_CTRL)
    {
        if (src_sel_value > 1)
        {
            slogerr("%s() : illegal src_sel value %d", __FUNCTION__, src_sel_value);
            return -1;
        }
        *pll_id = clk->src_sel[src_sel_value];
        return 0;
    }
    switch (src_sel_value)
    {
        case 0:
            *pll_id = clk->src_sel[0];
            break;
        case 2:
            *pll_id = clk->src_sel[1];
            break;
        case 3:
            *pll_id = clk->src_sel[2];
            break;
        default:
            slogerr("%s() : illegal src_sel value %d", __FUNCTION__, src_sel_value);
            return -1;
    }
    return 0;
}

int xzynq_get_info(clk_dev_t* clk_dev, ctrl_id_t id, clk_info_t* info)
{
    uint32_t ctrl_reg_value = 0;
    uintptr_t ctrl_reg_ptr = 0;
    ctrl_db_t* clk_desc = get_clock_descriptor(id);
    int err;

    if (clk_desc == NULL)
    {
        slogerr("%s() : unknown clock id(%d)", __FUNCTION__, id);
        return -1;
    }

    ctrl_reg_ptr = ((clk_desc->domain == FULL_POWER_DOMAIN) ? clk_dev->crf_base : clk_dev->crl_base);
    ctrl_reg_ptr += clk_desc->offset;
    ctrl_reg_value = in32(ctrl_reg_ptr);

    err = get_pll_src(clk_desc, (uint8_t)CRL_APB_GET_SRCSEL(ctrl_reg_value), &(info->src_id));
    if (err != 0)
    {
        slogerr("%s() : cannot detect source PLL", __FUNCTION__);
        return -1;
    }

    info->base_freq = clk_dev_get_pll_freq(clk_dev, info->src_id);
    if (info->base_freq == 0)
    {
        slogerr("%s() : cannot read frequency for PLL %s", __FUNCTION__,
            pll_id_to_str(info->src_id));
        return -1;
    }

    info->freq = (uint32_t)xzynq_clk_get_freq(clk_dev, id);
    if (info->freq == 0)
    {
        slogerr("%s() : cannot read frequency for clock id %d", __FUNCTION__, id);
        return -1;
    }

    info->div0 = (int)CRL_APB_GET_DIVISOR0(ctrl_reg_value);
    info->div1 = (int)CRL_APB_GET_DIVISOR1(ctrl_reg_value);

    if ((id >= XZYNQ_USB3_DUAL_CTRL) && (id <= XZYNQ_USB1_CTRL))
    {
        info->enabled = (((CRL_APB_USB_CLKACT_FLAG << 1) & ctrl_reg_value)?1:0);
    }
    else
    {
        info->enabled = ((CRL_APB_CLKACT_FLAG & ctrl_reg_value)?1:0);
    }

    return 0;
}
