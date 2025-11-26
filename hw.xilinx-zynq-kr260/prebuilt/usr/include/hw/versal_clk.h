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

#include <devctl.h>
#include <stdint.h>

typedef enum ctrl_id {
    /* CRP reference clocks */
    VERSAL_CFU_REF_CTRL = 0,
    VERSAL_NPI_REF_CTRL,
    VERSAL_QSPI_REF_CTRL,
    VERSAL_OSPI_REF_CTRL,
    VERSAL_SDIO0_REF_CTRL,
    VERSAL_SDIO1_REF_CTRL,      // 5
    VERSAL_PMC_LSBUS_REF_CTRL,
    VERSAL_PMC_I2C_REF_CTRL,
    VERSAL_HSM0_REF_CTRL,
    VERSAL_HSM1_REF_CTRL,
    VERSAL_SD_DLL_REF_CTRL,     // 10
    VERSAL_PMC_PL0_REF_CTRL,
    VERSAL_PMC_PL1_REF_CTRL,
    VERSAL_PMC_PL2_REF_CTRL,
    VERSAL_PMC_PL3_REF_CTRL,

    /* CRL reference clocks */
    VERSAL_LPD_TOP_SWITCH_CTRL, // 15
    VERSAL_LPD_LSBUS_CTRL,
    VERSAL_CPU_R5_CTRL,
    VERSAL_IOU_SWITCH_CTRL,
    VERSAL_GEM0_REF_CTRL,
    VERSAL_GEM1_REF_CTRL,       // 20
    VERSAL_GEM_TSU_REF_CTRL,
    VERSAL_USB0_BUS_REF_CTRL,
    VERSAL_UART0_REF_CTRL,
    VERSAL_UART1_REF_CTRL,
    VERSAL_SPI0_REF_CTRL,       // 25
    VERSAL_SPI1_REF_CTRL,
    VERSAL_CAN0_REF_CTRL,
    VERSAL_CAN1_REF_CTRL,
    VERSAL_LPD_I2C0_REF_CTRL,
    VERSAL_LPD_I2C1_REF_CTRL,   // 30
    VERSAL_DBG_LPD_CTRL,
    VERSAL_TIMESTAMP_REF_CTRL,
    VERSAL_PSM_REF_CTRL,
    VERSAL_DBG_TSTMP_CTRL,
    VERSAL_CPM_TOPSW_REF_CTRL,  // 35

    /* CRF reference clocks */
    VERSAL_FPD_TOP_SWITCH_CTRL,
    VERSAL_FPD_LSBUS_CTRL,
    VERSAL_ACPU_CTRL,
    VERSAL_DBG_TRACE_CTRL,
    VERSAL_DBG_FPD_CTRL,        // 40
} ctrl_id_t;

typedef struct _clk_freq {
    ctrl_id_t id;
    uint32_t freq;
} clk_freq_t;

typedef enum _clk_active {
    VERSAL_CLK_ENABLED = 0,
    VERSAL_CLK_DISABLED
} clk_active_t;

typedef struct _clk_status {
    ctrl_id_t id;
    clk_active_t active;
} clk_status_t;

typedef struct _clk_enable_disable {
    ctrl_id_t id;
} clk_enable_disable_t;

/*
 * The following devctls are used by a client application
 * to control the Clock interface.
 */
#define _DCMD_CLOCK   (_DCMD_MISC)

#define DCMD_CLOCK_SET_FREQ               (__DIOT(_DCMD_CLOCK, 0, clk_freq_t))
#define DCMD_CLOCK_GET_FREQ               (__DIOTF(_DCMD_CLOCK, 1, clk_freq_t))
#define DCMD_CLOCK_ENABLE                 (__DIOT(_DCMD_CLOCK, 2, clk_enable_disable_t))
#define DCMD_CLOCK_DISABLE                (__DIOT(_DCMD_CLOCK, 3, clk_enable_disable_t))
#define DCMD_CLOCK_GET_STATUS             (__DIOTF(_DCMD_CLOCK, 4, clk_status_t))

#endif
