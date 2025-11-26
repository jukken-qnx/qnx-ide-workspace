/*
 * Copyright (c) 2016, 2021, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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
 *
 */

#ifndef IMX_IPL_H_
#define IMX_IPL_H_

#include "imx_soc.h"
#include "board.h"

#ifndef __ASM__
#include <soc/nxp/imx8/common/sci/sci.h>
#endif

/**
 * i.MX IPL source file.
 *
 * @file       ipl/boards/imx8x/imx_ipl.h
 * @addtogroup ipl
 * @{
 */

#define IMX_LE_2_BE_32(l)         \
    ((((l) & 0x000000FF) << 24) | \
     (((l) & 0x0000FF00) << 8)  | \
     (((l) & 0x00FF0000) >> 8)  | \
     (((l) & 0xFF000000) >> 24))

#define IMX_ALIGN(val, align_size) (((val) + ((align_size) - 1)) & ~((align_size) - 1))

#if defined(IMX_ASM_MACROS_EN)
/* Branch code according the exception level */
.macro  branch_el_mode, reg, label4el3, label4el2, label4el1
    mrs     \reg, CurrentEL
    cmp     \reg, 0x0C
    b.eq    \label4el3
    cmp     \reg, 0x08
    b.eq    \label4el2
    cmp     \reg, 0x04
    b.eq    \label4el1
.endm
#endif

#ifndef TRUE
    #define TRUE 1
#endif
#ifndef FALSE
    #define FALSE 0
#endif

#ifndef __ASM__

#ifndef NUM_ELTS
#define NUM_ELTS(__ary) ((unsigned)(sizeof(__ary)/sizeof(*(__ary))))
#endif

/* Definition of PADS alternate functions */
#define IMX_PAD_ALT_0   0   /* PAD alternate function 0 */
#define IMX_PAD_ALT_1   1   /* PAD alternate function 1 */
#define IMX_PAD_ALT_2   2   /* PAD alternate function 2 */
#define IMX_PAD_ALT_3   3   /* PAD alternate function 3 */

/* Structure encapsulating pin and mux configuration */
typedef struct imx_pad {
    sc_pad_t             pad;     /* PAD name */
    uint8_t              mux;     /* PAD mux (pad alternate function) */
    sc_pad_config_t      config;  /* PAD config */
    sc_pad_28fdsoi_dse_t dse;     /* PAD drive strength */
    sc_pad_28fdsoi_ps_t  ps;      /* PAD pull select */
} imx_pad_t;

typedef struct imx_clk {
    sc_rsrc_t            rsrc;       /* rerouce/bus name */
    sc_pm_clk_t          clk;       /* clk to affect */
    sc_pm_clock_rate_t   rate;      /* target clock rate */
    sc_bool_t            enable;    /* enable */
    sc_bool_t            autog;     /* HW auto clock gating */
} imx_clk_t;

/* Structure encapsulating board specific configuration */
typedef struct {
    imx_clk_t   *clks;
    imx_pad_t   *pads;
} imx_board_config_t;

#define CHIP_STRING_SIZE 30

/* i.MX8 chip revision list */
typedef enum imx8_chip_rev {
    IMX8_CHIP_REV_A = 0x00,
    IMX8_CHIP_REV_B = 0x01,
    IMX8_CHIP_REV_C = 0x02,
} imx8_chip_rev_t;

/* i.MX8 chip type list */
typedef enum imx8_chip {
    IMX8_CHIP_TYPE_QM  = 0x01, /* QUAD MAX */
    IMX8_CHIP_TYPE_QXP = 0x02, /* QUAD X PLUS */
    IMX8_CHIP_TYPE_DXP = 0x03, /* DUAL X PLUS */
    IMX8_CHIP_TYPE_DXL = 0x0E, /* DUAL X LITE */
} imx8_chip_t;

typedef enum imx8_chip_variant {
    IMX8_CHIP_VARIANT_NONE,
    IMX8_CHIP_VARIANT_QP,
    IMX8_CHIP_VARIANT_DUAL,
} imx8_chip_variant_t;

typedef struct imx8_chip_info {
    imx8_chip_t         type;
    imx8_chip_rev_t     rev;
    imx8_chip_variant_t variant;
} imx8_chip_info_t;

#if (IMX_CACHE_EN == 1)
extern void imx_enable_mmu(void);
extern void imx_disable_mmu(void);
#endif /* IMX_CACHE_EN */

void imx_init_console(const sc_ipc_t ipc);
void imx_init_clocks(const sc_ipc_t ipc);
void imx_init_pinmux(const sc_ipc_t ipc);
void imx_init_variant_clocks(const sc_ipc_t ipc);
void imx_init_variant_pinmux(const sc_ipc_t ipc);
int imx_init_variant_sdmmc(void *const sdmmc_ptr, const uint32_t card_type);
void imx_print_board_mesage(void);
int imx_init_chip_info(const sc_ipc_t ipc);
const imx8_chip_info_t *const imx_get_chip_info(void);
void imx_get_chip_info_str(char *const chip_type_str, char *const chip_rev_str, char *const cpu_type_str);
const imx_board_config_t *const imx_get_board_config(uint32_t *const num_devs);
void config_pinmux(const sc_ipc_t ipc, const imx_pad_t *const pads);
void config_clock(const sc_ipc_t ipc, const imx_clk_t *const clk);

#if (IMX_QSPI_BOOT == 1)
    void imx_init_variant_flexspi(void);
#endif

#if (IMX_ARM_TRUSTED_FW == 0)
    void imx_init_cores(const sc_ipc_t ipc);
    void wake_secondary_core(paddr_t addr);
#endif
#if (IMX_HAB_AUTHENTICATE_CONFIG == 1)
    unsigned long imx_hab_authenticate_image(paddr_t start);
    int imx_ahab_authenticate_image(paddr_t start);
#endif
#endif

#define IMX_IVT_HEADER_TAG      0x87
#define IMX_HASH_MAX_LEN        64
#define IMX_IV_MAX_LEN          32
#define IMX_MAX_IMG_NUM         6

#if !defined(IMX_ASM_MACROS_EN)
typedef struct {
    uint32_t    offset;
    uint32_t    size;
    uint64_t    load_addr;
    uint64_t    entry;
    uint32_t    flags;
    uint32_t    meta_data;
    uint8_t     hash[IMX_HASH_MAX_LEN];
    uint8_t     iv[IMX_IV_MAX_LEN];
} __attribute__((packed)) imx_image_array_t;

typedef struct {
    uint8_t     version;
    uint16_t    length;
    uint8_t     tag;
    uint32_t    flags;
    uint16_t    sw_version;
    uint8_t     fuse_version;
    uint8_t     num_images;
    uint16_t    signature_block_offset;
    uint16_t    reserved;
    imx_image_array_t img_array[IMX_MAX_IMG_NUM];
} __attribute__((packed)) imx_flash_header_t;

#endif

/** @} */ /* End of ipl */

#endif /* IMX_IPL_H_ */

