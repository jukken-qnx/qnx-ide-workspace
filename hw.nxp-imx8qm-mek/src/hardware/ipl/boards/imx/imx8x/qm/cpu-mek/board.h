/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2019, 2025 NXP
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

#ifndef BOARD_H_
#define BOARD_H_

/**
 * i.MX startup source file.
 *
 * @file       imx8x/qm/mek/board.h
 * @addtogroup ipl
 * @{
 */

/**
 * @name IPL console UART configuration.
 */

/** UART console base address */

#define IMX_CONSOLE_UART_BASE           (IMX_LPUART0_BASE)

/** UART console baud rate */
#define IMX_CONSOLE_UART_BAUD_RATE      115200U

/** 8MHz from CPclk */
#define IMX_COUNTER_FREQUENCY           8000000

/**
 * QNX-IFS image position in NOR flash memory.
 */
#define IMX_FLASH_IMAGE_ADDR            0x100000  /* IFS image is started at 1MB boundary */

/**
 * DTB image position in NOR flash memory.
 */
#define IMX_FLASH_FDT_ADDR            (IMX_FLASH_IMAGE_ADDR + 0x1D00000) /* DTB image is started at 30MB boundary */

/**
 * Load QNX image from:
 *   0  - Boot source defined by key from debug console.
 *  'D' - serial download, using the 'sendnto' utility.
 *  'M' - SDMMC download, IFS filename MUST be 'QNX-IFS'.
 *  'E' - eMMC download, IFS filename MUST be 'QNX-IFS'.
 *  'F' - NOR flash download, IFS filename be at 0x100000 offset.
 */
#define IMX_QNX_IMAGE_LOAD_FROM         0
#define IMX_QNX_IMAGE_SCAN_SIZE         0x1000

/**
 * Setting IMX_QSPI_BOOT to 1 enables QNX-IFS image download
 * from NOR flash memory.
 */
#define IMX_QSPI_BOOT                   1

/**
 * SD/eMMC setting.
*/
/* Initialize the sdmmc interface and card, 198MHz clk */
#define  IMX_DEFAULT_SD_CLK_RATE        198000000
/* USDHC1 for SD card */
#define  IMX_DEFAULT_SD_BASE            (IMX_USDHC1_BASE)
/* Initialize the eMMC interface and card, 400MHz clk */
#define  IMX_DEFAULT_EMMC_CLK_RATE      400000000
/* USDHC0 for eMMC chip */
#define  IMX_DEFAULT_EMMC_BASE          (IMX_USDHC0_BASE)
/* EMMC driver strength */
#define IMX_DEFAULT_EMMC_DRV_TYPE       (DRV_TYPE_B)
/**
 * Enables USDHC fuse word configuration in boot menu:
 * Press 'Y' for USDHC fuse word read operation.
 * Press 'X' for USDHC fuse word write operation.
 */
#define IMX_USDHC_FUSE_CONFIG              0
/**
 * USDHC fuse row index.
 */
#define IMX_USDHC_FUSE_ROW_INDEX           19
/**
 * MMC Bus Width: 8-bit DDR
 * Boot Speed: High
 * Fast Boot Acknowledge: Enabled
 * Fast Boot: Enabled
 */
#define IMX_USDHC_FUSE_VALUE               0x27

/*######################################################################################################*/
/* NOTE: Please follow the steps below to enable ARM Trusted Firmware                                   */
/*######################################################################################################*/
/*  In IPL:                                                                                             */
/*  1. In file src/hardware/ipl/boards/imx/imx8x/qm/cpu-mek/aarch64/le/extra.mk,                        */
/*     set IMX_ARM_TRUSTED_FW to 1.                                                                     */
/*------------------------------------------------------------------------------------------------------*/
/*  In Startup:                                                                                         */
/*  1. In file src/hardware/startup/boards/imx/imx8x/qm/cpu-mek/board.h,                                */
/*     Set IMX_ARM_TRUSTED_FIRMWARE_ENABLED to 1.                                                       */
/*------------------------------------------------------------------------------------------------------*/
/*  In images/Makefile file:                                                                            */
/*  1. In file images/imx8qm-cpu-mek/Makefile,                                                          */
/*     please comment line with the 'SCFW_FLAGS' variable                                               */
/*     (SCFW going to move all resources to secure partition).                                          */
/*######################################################################################################*/

/**
 * Setting IMX_ARM_TRUSTED_FW to 1 enables ARM Trusted Firmware feature.
 * Enabling/disabling ATF is moved to extra.mk file for each variants
 * With ATF enabled, please comment out line with the 'SCFW_FLAGS' variable in images/Makefile file
 */

#if (IMX_ARM_TRUSTED_FW == 1)
    #define IMX_ATF_LENGTH              0x020000
    #define IMX_ARM_TRUSTED_FW_BINARY   "bl31.bin"
#else
    #define IMX_ATF_LENGTH              0x000000
#endif

/** Message Unit used for SCFW IPC calls */
#if (IMX_ARM_TRUSTED_FW == 1)
    #define IMX_SCU_IPC_MU              (IMX_MU1_BASE)
#else
    #define IMX_SCU_IPC_MU              (IMX_MU0_BASE)
#endif

/**
 * @name AHAB configuration.
 */

/**
 * Setting IMX_HAB_AUTHENTICATE_CONFIG to 1
 * enables QNX-IFS image HAB authenticate process.
 */
#define IMX_HAB_AUTHENTICATE_CONFIG     0

/** HAB function offset */
#define IMX_HAB_RVT_BASE                0x80000880

/**
 * Enable HAB fuses configuration in boot menu:
 * Press 'R' for HAB fuse word read operation.
 * Press 'W' for HAB fuse word write operation.
 */
#define IMX_HAB_FUSE_CONFIG             0

/**
 * Predefined AHAB fuse values (example fuse values)
 * format: {fuse_row_index, fuse_value}
 */
#define IMX_AHAB_FUSE_VALUES    {722, 0x8ED0A37D}, \
                                {723, 0x084E7DB7}, \
                                {724, 0x2B529253}, \
                                {725, 0x872C3D4B}, \
                                {726, 0xA7E3409E}, \
                                {727, 0x6164F88B}, \
                                {728, 0xF279B732}, \
                                {729, 0x978A7B68}, \
                                {730, 0xBC56312A}, \
                                {731, 0x31CB64A6}, \
                                {732, 0xA35B7653}, \
                                {733, 0x79964BDB}, \
                                {734, 0xD3C4291B}, \
                                {735, 0x0E01A8A5}, \
                                {736, 0xA743CB0B}, \
                                {737, 0xC364E7A7}

/** SECO life cycle value: SCU FW Closed
 *      SECO_LIFECYCLE_DEFAULT      = (1U << 0)    Default fab mode (early_fuses_pgrm not blown)
 *      SECO_LIFECYCLE_FAB          = (1U << 1)    Fab mode
 *      SECO_LIFECYCLE_NO_SECRETS   = (1U << 2)    No secrets
 *      SECO_LIFECYCLE_SECRETS      = (1U << 3)    With Secrets
 *      SECO_LIFECYCLE_SC_FW_CLSD   = (1U << 4)    SCU FW Closed
 *      SECO_LIFECYCLE_SECO_FW_CLSD = (1U << 5)    SECO FW Closed
 *      SECO_LIFECYCLE_CLOSED       = (1U << 6)    Closed
 *      SECO_LIFECYCLE_CLOSED_FW    = (1U << 7)    Closed with FW
 *      SECO_LIFECYCLE_PART_RTN     = (1U << 8)    Partial field return
 *      SECO_LIFECYCLE_RTN          = (1U << 9)    Field return
 *      SECO_LIFECYCLE_NO_RTN       = (1U << 10)   No Return
 */
#define IMX_SECOLIFE_CYCLE              (1U << 4)

/** FUSE row index of OEM Security Configuration */
#define IMX_FUSE_OEM_SECURITY_WORD      0x05
/** FUSE mask of OEM Security Configuration */
#define IMX_FUSE_OEM_SECURITY_EN_MASK   0x40
/** Enable OTP fuse write fix */
#define IMX_OTP_FUSE_WRITE_SKIP_CHECK 1

/**
 * Setting IMX_CACHE_EN to 1 enables I/D caches feature
 * (improve QNX-IFS scan or authentication time).
 */
#define IMX_CACHE_EN                    1

/** IPL memory base address */
#define IMX_IPL_MEM_BASE            0x80000000

/** IPL stack size */
#define IMX_IPL_STACK_SIZE              0x5000

/** SDRAM base address (used for MMU configuration) */
#define IMX_SDRAM_BASE                  0x80000000
/** SDRAM size (used for MMU configuration) */
#define IMX_SDRAM_SIZE                  (2048 * 1024 * 1024)

/**
 *  The address into which you load the IFS image MUST NOT
 *  overlap the area it will be run from.  The image will
 *  be placed into the correct location by 'image_setup'.
 *
 *  The image is configured to be uncompressed to, and
 *  run from, 0x80800000.  The compressed image is loaded
 *  higher up, and we must leave a big enough gap so they
 *  do not overlap when being decompressed.
 *  Loading the image to 0x88000000 leaves a 120MB gap.
 */
#define IMX_QNX_LOAD_ADDR           0x88000000

#endif


