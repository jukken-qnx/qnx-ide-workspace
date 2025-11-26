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

#ifndef __PROTO_H_INCLUDED
#define __PROTO_H_INCLUDED

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/resmgr.h>
#include <sys/neutrino.h>
#include <hw/inout.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/slog.h>
#include <sys/slogcodes.h>
#include <errno.h>
#include <soc/xilinx/xzynq.h>
#include <sys/procmgr.h>
#include <drvr/hwinfo.h>
#include <string.h>
#include <hw/xzynq_clk.h>


#define MAX_GEMS                                 4

#define XZYNQ_CRL_APB_OFFSET                     0xFF5E0000
#define XZYNQ_CRL_APB_SIZE                       0x300
#define XZYNQ_CRF_APB_OFFSET                     0xFD1A0000
#define XZYNQ_CRF_APB_SIZE                       0x120

#define XZYNQ_SRCSEL_IOPLL                       0
#define XZYNQ_SRCSEL_APLL                        1
#define XZYNQ_SRCSEL_RPLL                        2
#define XZYNQ_SRCSEL_DPLL                        3
#define XZYNQ_SRCSEL_VPLL                        4

#define XZYNQ_IOPLL_BASE                         0x20
#define XZYNQ_RPLL_BASE                          0x30
#define XZYNQ_IOPLL_TO_FPD_BASE                  0x44
#define XZYNQ_RPLL_TO_FPD_BASE                   0x48

#define XZYNQ_APLL_BASE                          0x20
#define XZYNQ_DPLL_BASE                          0x2C
#define XZYNQ_VPLL_BASE                          0x38

#define XZYNQ_CRL_PLL_STATUS_OFFSET              0x40
  #define XZYNQ_CRL_PLL_STATUS_RPLL_STABLE       (1 << 4)
  #define XZYNQ_CRL_PLL_STATUS_IOPLL_STABLE      (1 << 3)
  #define XZYNQ_CRL_PLL_STATUS_RPLL_LOCK         (1 << 1)
  #define XZYNQ_CRL_PLL_STATUS_IOPLL_LOCK        (1 << 0)
#define XZYNQ_CRF_PLL_STATUS_OFFSET              0x44
  #define XZYNQ_CRF_PLL_STATUS_VPLL_STABLE       (1 << 5)
  #define XZYNQ_CRF_PLL_STATUS_DPLL_STABLE       (1 << 4)
  #define XZYNQ_CRF_PLL_STATUS_APLL_STABLE       (1 << 3)
  #define XZYNQ_CRF_PLL_STATUS_VPLL_LOCK         (1 << 2)
  #define XZYNQ_CRF_PLL_STATUS_DPLL_LOCK         (1 << 1)
  #define XZYNQ_CRF_PLL_STATUS_APLL_LOCK         (1 << 0)

#define XZYNQ_PLL_CTRL_OFFSET                    0
  #define XZYNQ_PLL_CTRL_GET_POST_SRC(v)         (((v) >> 24) & 0x7)
  #define XZYNQ_PLL_CTRL_SET_POST_SRC(v)         (((v) & 0x7) << 24)
    /* PLL SRC is set to PSS_REF_CLK if bit[2] is cleared. */
    #define XZYNQ_PLL_SRC_PSS_CHECK(v)           (((v) & (1 << 2)) == 0)
    #define XZYNQ_PLL_SRC_VIDEO                  4
    #define XZYNQ_PLL_SRC_PSS_ALT_REF            5
    #define XZYNQ_PLL_SRC_AUX_REF                6
    #define XZYNQ_PLL_SRC_GT_CRX_REF             7
  #define XZYNQ_PLL_CTRL_GET_PRE_SRC(v)          (((v) >> 20) & 0x7)
  #define XZYNQ_PLL_CTRL_SET_PRE_SRC(v)          (((v) & 0x7) << 20)
  #define XZYNQ_PLL_CTRL_DIV2_FLAG               (1 << 16)
  #define XZYNQ_PLL_CTRL_GET_DIV2_FLAG(v)        (((v) >> 16) & 1)
  #define XZYNQ_PLL_CTRL_GET_FBDIV(v)            (((v) >> 8) & 0x7F)
  #define XZYNQ_PLL_CTRL_SET_FBDIV(v)            (((v) & 0x7F) << 8)
  #define XZYNQ_PLL_CTRL_FBDIV_MASK              (0x7F << 8)
  #define XZYNQ_PLL_CTRL_FBDIV_MAX               63
  #define XZYNQ_PLL_CTRL_BYPASS_FLAG             (1 << 3)
  #define XZYNQ_PLL_CTRL_RESET_FLAG              1
#define XZYNQ_PLL_CFG_OFFSET                     4
  #define XZYNQ_PLL_CFG_GET_LOCK_DLY(v)          (((v) >> 25) & 0x7F)
  #define XZYNQ_PLL_CFG_SET_LOCK_DLY(v)          (((v)  & 0x7F) << 25)
  #define XZYNQ_PLL_CFG_GET_LOCK_CNT(v)          (((v) >> 13) & 0x3FF)
  #define XZYNQ_PLL_CFG_SET_LOCK_CNT(v)          (((v)  & 0x3FF) << 13)
  #define XZYNQ_PLL_CFG_GET_CP(v)                (((v) >> 5) & 0xF)
  #define XZYNQ_PLL_CFG_SET_CP(v)                (((v)  & 0xF) << 5)
  #define XZYNQ_PLL_CFG_GET_RES(v)               ((v) & 0xF)
  #define XZYNQ_PLL_CFG_SET_RES(v)               ((v) & 0xF)
#define XZYNQ_PLL_FRAC_CFG_OFFSET                8
  #define XZYNQ_PLL_FRAC_CFG_GET_DATA(v)         ((v) & 0xFFFF)
  #define XZYNQ_PLL_FRAC_CFG_SET_DATA(v)         ((v) & 0xFFFF)

/* Use max(, 1) so that a DIVISORx value of 0 gets treated as a 1. */
#define XZYNQ_PLL_TO_PD_CTRL_GET_DIV0(v)         (max((((v) >> 8) & 0x3F), 1))

#define CRL_APB_USB3_DUAL_REF                    0x4C
#define CRL_APB_GEM_REF(n)                       (((n) << 2) + 0x50)
#define CRL_APB_USB_REF(n)                       (((n) << 2) + 0x60)
#define CRL_APB_QSPI_REF                         0x68
#define CRL_APB_SDIO_REF(n)                      (((n) << 2) + 0x6C)
#define CRL_APB_UART_REF(n)                      (((n) << 2) + 0x74)
#define CRL_APB_SPI_REF(n)                       (((n) << 2) + 0x7C)
#define CRL_APB_CAN_REF(n)                       (((n) << 2) + 0x84)
#define CRL_APB_CAN_REF(n)                       (((n) << 2) + 0x84)
#define CRL_APB_CPU_R5_REF                       (0x90)
#define CRL_APB_IOU_SWITCH_REF                   (0x9C)
#define CRL_APB_CSU_PLL_REF                      (0xA0)
#define CRL_APB_PCAP_REF                         (0xA4)
#define CRL_APB_LPD_SWITCH_REF                   (0xA8)
#define CRL_APB_LPD_LSBUS_REF                    (0xAC)
#define CRL_APB_DBG_LPD_REF                      (0xB0)
#define CRL_APB_NAND_REF                         (0xB4)
#define CRL_APB_LPD_DMA_REF                      (0xB8)
#define CRL_APB_PL_REF(n)                        (((n) << 2) + 0xC0)
#define CRL_APB_GEM_TSU_REF                      (0x100)
#define CRL_APB_AMS_REF                          (0x108)
#define CRL_APB_I2C0_REF                         (0x120)
#define CRL_APB_I2C1_REF                         (0x124)
#define CRL_APB_TIMESTAMP_REF                    (0x128)
  #define CRL_APB_CLKACT_FLAG                    (1 << 24)
  #define CRL_APB_USB_CLKACT_FLAG                (1 << 25)
  #define CRL_APB_GET_CLKACT_FLAG(v)             (((v) >> 24) & 1)
  /*
   * Use max(, 1) so that a DIVISORx value of 0 gets treated as a 1.
   *
   * This behaviour seems to be undocumented by Xilinx but I have verified on a
   * zcu102 board that divisor values of 0 produce the same output clock as
   * divisor values of 1.
   */
  #define CRL_APB_GET_DIVISOR1(v)                (max((((v) >> 16) & 0x3F), 1))
  #define CRL_APB_SET_DIVISOR1(v)                (((v) & 0x3F) << 16)
  #define CRL_APB_DIVISOR1_MASK                  (0x3F << 16)
  #define CRL_APB_DIVISOR1_MAX                   63
  #define CRL_APB_GET_DIVISOR0(v)                (max((((v) >> 8) & 0x3F), 1))
  #define CRL_APB_SET_DIVISOR0(v)                (((v) & 0x3F) << 8)
  #define CRL_APB_DIVISOR0_MASK                  (0x3F << 8)
  #define CRL_APB_DIVISOR0_MAX                   63
  #define CRL_APB_GET_SRCSEL(v)                  ((v) & 0x7)
  #define CRL_APB_SET_SRCSEL(v)                  ((v) & 0x7)
  #define CRL_APB_SRC_SEL_IOPLL                  0
  #define CRL_APB_SRC_SEL_RPLL                   2
  #define CRL_APB_SRC_SEL_DPLL                   3

#define CRF_ACPU_REF                             0x60
#define CRF_DBG_TRACE_REF                        0x64
#define CRF_DBG_FPD_REF                          0x68
#define CRF_DP_VIDEO_REF                         0x70
#define CRF_DP_AUDIO_REF                         0x74
#define CRF_DP_STC_REF                           0x7C
#define CRF_DDR_REF                              0x80
#define CRF_GPU_REF                              0x84
#define CRF_SATA_REF                             0xA0
#define CRF_PCIE_REF                             0xA0
#define CRF_FPD_DMA_REF                          0xB8
#define CRF_DPDMA_REF                            0xBC
#define CRF_TOPSW_MAIN_REF                       0xC0
#define CRF_TOPSW_LSBUS_REF                      0xC4
#define CRF_TOPSW_TSTMP_REF                      0xF8
#define TIMESTAMP_PSS_REF_SRCSEL                 0x4

#define CLK_DISABLE 0
#define CLK_ENABLE  1

typedef struct {
    int fbdiv;
    int cp;
    int res;
    int lfhf;
    int lock_dly;
    int lock_cnt;
} pll_helper_data_rec_t;
int get_pll_helper_data(int fbdiv, pll_helper_data_rec_t* helper_data);

typedef struct  {
    uintptr_t crf_base;
    uintptr_t crl_base;
} clk_dev_t;

extern const int clock_db_size;

int clk_io_devctl(resmgr_context_t *ctp, io_devctl_t *msg, RESMGR_OCB_T *ocb);
int clk_dev_init(clk_dev_t* cinfo);
int clk_dev_dinit(clk_dev_t* cinfo);
int clk_dev_set_rate(clk_dev_t* cinfo, unsigned int rate);
int clk_dev_set_freq(clk_dev_t* cinfo, uint64_t freq);
uint64_t clk_dev_get_pll_freq(clk_dev_t* cinfo, pll_id_t srcsel);
uintptr_t clk_dev_id2offset(clk_dev_t* cinfo, ctrl_id_t id);
int xzynq_clk_control(clk_dev_t* clk_dev, ctrl_id_t id, int action);
int xzynq_clk_set_freq(clk_dev_t* clk_dev, ctrl_id_t id, unsigned long freq);
unsigned long xzynq_clk_get_freq(clk_dev_t* clk_dev, ctrl_id_t id);
int xzynq_get_info(clk_dev_t* clk_dev, ctrl_id_t id, clk_info_t* info);
const char* pll_id_to_str(pll_id_t id);

#define slogerr(...)  (slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, __VA_ARGS__))
#define sloginfo(...) (slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, __VA_ARGS__))
#define FULL_POWER_DOMAIN  0
#define LOW_POWER_DOMAIN   1

typedef struct {
    ctrl_id_t id;
    uintptr_t offset;
    int domain;
    pll_id_t src_sel[3];
    int div_count;
}  ctrl_db_t;

ctrl_db_t* get_clock_descriptor(ctrl_id_t id);

int get_pll_src(ctrl_db_t* clk, uint8_t src_sel_value, pll_id_t* pll_id);
#endif
