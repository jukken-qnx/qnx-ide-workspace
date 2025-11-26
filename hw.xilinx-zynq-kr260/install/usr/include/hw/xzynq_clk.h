/*
 * Copyright (c) 2017, 2023-2024 BlackBerry Limited. All Rights Reserved.
 *
 * You must obtain a written license from and pay applicable license fees to QNX
 * Software Systems before you may reproduce, modify or distribute this software,
 * or any work that includes all or part of this software.   Free development
 * licenses are available for evaluation and non-commercial purposes.  For more
 * information visit http://licensing.qnx.com or email licensing@qnx.com.
 *
 * This file may contain contributions from others.  Please review this entire
 * file for other proprietary rights or license notices, as well as the QNX
 * Development Suite License Guide at http://licensing.qnx.com/license-guide/
 * for other information.
 */

#ifndef _CLK_LIB_H_INCLUDED
#define _CLK_LIB_H_INCLUDED

#include <stdint.h>

typedef enum {
    IOPLL_T = 1,
    RPLL_T,
    APLL_T,
    DPLL_T,
    VPLL_T,
    IOPLL_TO_FPD_T,
    RPLL_TO_FPD_T,
    PSS_REF_CLK_T
} pll_id_t;

typedef enum ctrl_id {
    XZYNQ_CPU_CTRL = 0,
    XZYNQ_DBG_TRACE_CTRL,
    XZYNQ_DBG_FPD_CTRL,
    XZYNQ_DP_VIDEO_CTRL,
    XZYNQ_DP_AUDIO_CTRL,
    XZYNQ_DP_STC_CTRL,
    XZYNQ_DDR_CTRL,
    XZYNQ_GPU_CTRL,
    XZYNQ_SATA_CTRL,
    XZYNQ_PCIE_CTRL,
    XZYNQ_FPD_DMA_CTRL,
    XZYNQ_DPDMA_CTRL,
    XZYNQ_TOPSW_LSBUS_CTRL,
    XZYNQ_TOPSW_TSTMP_CTRL,
    XZYNQ_USB3_DUAL_CTRL,
    XZYNQ_GEM0_CTRL,
    XZYNQ_GEM1_CTRL,
    XZYNQ_GEM2_CTRL,
    XZYNQ_GEM3_CTRL,
    XZYNQ_USB0_CTRL,
    XZYNQ_USB1_CTRL,
    XZYNQ_QSPI_CTRL,
    XZYNQ_SDIO_CTRL,
    XZYNQ_UART0_CTRL,
    XZYNQ_UART1_CTRL,
    XZYNQ_SPI0_CTRL,
    XZYNQ_SPI1_CTRL,
    XZYNQ_CAN0_CTRL,
    XZYNQ_CAN1_CTRL,
    XZYNQ_CPU_R5_CTRL,
    XZYNQ_IOU_SWITCH_CTRL,
    XZYNQ_CSU_PLL_CTRL,
    XZYNQ_PCAP_CTRL,
    XZYNQ_LPD_SWITCH_CTRL,
    XZYNQ_LPD_SBUS_CTRL,
    XZYNQ_DBG_LPD_CTRL,
    XZYNQ_NAND_CTRL,
    XZYNQ_LPD_DMA_CTRL,
    XZYNQ_PL0_CTRL,
    XZYNQ_PL1_CTRL,
    XZYNQ_PL2_CTRL,
    XZYNQ_PL3_CTRL,
    XZYNQ_GEM_TSU_CTRL,
    XZYNQ_AMS_CTRL,
    XZYNQ_I2C0_CTRL,
    XZYNQ_I2C1_CTRL,
    XZYNQ_TIMESTAMP_CTRL
} ctrl_id_t;

typedef struct _clk_freq {
    ctrl_id_t id;
    uint32_t freq;
} clk_freq_t;

typedef struct _pll_freq {
    pll_id_t id;
    uint32_t freq;
} pll_freq_t;

typedef struct _clk_info {
    ctrl_id_t id;
    pll_id_t src_id;
    uint32_t freq;
    unsigned long base_freq;
    int enabled;
    int div0;
    int div1;
} clk_info_t;

typedef struct _clk_enable_disable {
    ctrl_id_t id;
} clk_enable_disable_t;

/*
 * The following devctls are used by a client application
 * to control the Clock interface.
 */
#include <devctl.h>

#define _DCMD_CLOCK   (_DCMD_MISC)

#define DCMD_CLOCK_SET_FREQ               (__DIOT(_DCMD_CLOCK, 0, clk_freq_t))
#define DCMD_CLOCK_GET_FREQ               (__DIOTF(_DCMD_CLOCK, 1, clk_freq_t))
#define DCMD_CLOCK_ENABLE                 (__DIOT(_DCMD_CLOCK, 2, ctrl_id_t))
#define DCMD_CLOCK_DISABLE                (__DIOT(_DCMD_CLOCK, 3, ctrl_id_t))
#define DCMD_CLOCK_INFO                   (__DIOTF(_DCMD_CLOCK, 4, clk_info_t))
#define DCMD_CLOCK_GET_PLL_FREQ           (__DIOTF(_DCMD_CLOCK, 5, pll_freq_t))

#endif
