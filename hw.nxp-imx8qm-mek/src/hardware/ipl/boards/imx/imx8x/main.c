/*
 * Copyright (c) 2016, 2021-2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2019 NXP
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

#include "ipl.h"
#include "board.h"
#include "imx_ipl.h"
#include <hw/inout.h>
#include "fat-fs.h"
#include <sdmmc/sdmmc.h>
#include <aarch64/imx8_sdhc.h>
#include <sys/srcversion.h>
#include <libfdt.h>
#include <fdt.h>
#include <soc/nxp/imx8/common/sci/sci.h>
#include <soc/nxp/imx8/common/imx_smc_call.h>
#include <soc/nxp/imx8/common/imx_flexspi.h>

static int fdt_loaded = 1;

/**
 * i.MX IPL source file.
 *
 * @file       ipl/boards/imx8x/main.c
 * @addtogroup ipl
 * @{
 */

#if (IMX_QSPI_BOOT == 1)

static int fdt_image_scan(const void *const fdt)
{
    if (fdt_magic(fdt) == FDT_MAGIC) {
        /* Complete tree */
        if (fdt_version(fdt) < FDT_FIRST_SUPPORTED_VERSION) {
            return -FDT_ERR_BADVERSION;
        }
        if (fdt_last_comp_version(fdt) > FDT_LAST_SUPPORTED_VERSION) {
            return -FDT_ERR_BADVERSION;
        }
    } else if (fdt_magic(fdt) == (~FDT_MAGIC)) {
        /* Unfinished sequential-write blob */
        if (fdt_size_dt_struct(fdt) == 0) {
            return -FDT_ERR_BADSTATE;
        }
    } else {
        return -FDT_ERR_BADMAGIC;
    }

    return 0;
}

/**
 * Load QNX image file from flash memory to DDR memory.
 *
 * @param dest_addr     QNX image DDR memory address.
 * @param source_addr   QNX image flash memory address.
 *
 * @return              Execution status.
 */
static int flexspi_load_file(const unsigned long dest_addr, const unsigned source_addr)
{
    int          status;
    unsigned long       startup_hdr_addr;
#if (IMX_HAB_AUTHENTICATE_CONFIG == 1)
    imx_flash_header_t  flash_header;
#endif
    unsigned int        image_size = 0;

    imx_init_variant_flexspi();

#if (IMX_HAB_AUTHENTICATE_CONFIG == 1)
    status = imx_flexspi_read(IMX_FLEXSPI0_BASE, 0, source_addr, (unsigned long)&flash_header, sizeof(imx_flash_header_t));
    if (status == 0) {
        if (image_scan(dest_addr, dest_addr + IMX_QNX_IMAGE_SCAN_SIZE, 0) != -1) {
            if (flash_header.tag == IMX_IVT_HEADER_TAG) {
                image_size = flash_header.img_array[0].offset;
            } else {
                kprintf("IVT header check failed!\n");
                return (-1);
            }
        } else {
            kprintf("No QNX image detected.\n");
            return (-1);
        }
    }
#endif

    status = imx_flexspi_read(IMX_FLEXSPI0_BASE, NULL, (source_addr + image_size),
                             dest_addr, sizeof(startup_hdr) + IMX_QNX_IMAGE_SCAN_SIZE);

    if (status == 0) {
        /* Check loaded image in DDR RAM memory */
        startup_hdr_addr = image_scan(dest_addr, dest_addr + IMX_QNX_IMAGE_SCAN_SIZE, 0);
        if (startup_hdr_addr != (unsigned long)-1) {
            image_size += ((struct startup_header *)(startup_hdr_addr))->stored_size;
#if (IMX_HAB_AUTHENTICATE_CONFIG == 1)
            /* Align QNX-IFS image size to 1024. */
            image_size = IMX_ALIGN(image_size, 1024);
#endif
            kprintf("QNX image detected, size:%d bytes\n", image_size);
            status = imx_flexspi_read(IMX_FLEXSPI0_BASE, NULL, source_addr, dest_addr, image_size);

            /* load DTB to memory */
            if (status == 0) {
                status = imx_flexspi_read(IMX_FLEXSPI0_BASE, NULL, IMX_FLASH_FDT_ADDR,
                                        IMX_FDT_LOAD_ADDR, sizeof(struct fdt_header));
                if (status == 0) {
                    const void *const header = (void *) IMX_FDT_LOAD_ADDR;
                    if (fdt_image_scan(header) == 0) {
                        const unsigned fdt_size = fdt_totalsize(header);
                        kprintf("FDT image detected size:%d bytes\n", fdt_size);
                        status = imx_flexspi_read(IMX_FLEXSPI0_BASE, NULL, IMX_FLASH_FDT_ADDR,
                                                IMX_FDT_LOAD_ADDR, fdt_size);
                    } else {
                        kprintf("FDT image format is wrong\n");
                        fdt_loaded = 0;
                    }
                }
            }
        } else {
            kprintf("QNX-IFS image format is wrong!\n");
            status = -1;
        }
    }

    return (status);
}
#endif

/**
 *  Load QNX image file from SD, eMMC memory to DDR memory.
 *
 * @param card_type Memory device type (eSDC, eMMC).
 * @param address   QNX image load address.
 * @param file_name Image file name (e.g. QNX-IFS).
 *
 * @return          QNX image file load status: 0 -- success; -1 -- error
 */
static int usdhc_load_file(const card_type_t card_type, const long address, const char *const file_name)
{
    sdmmc_t sdmmc = {0};
    int status;

    status = imx_init_variant_sdmmc(&sdmmc, card_type);
    if (status == -1) return (-1);

    status = fat_copy_named_file((blkdev_t *)&sdmmc,
                                 (unsigned char *)address, (char *)file_name);
    if (status != SDMMC_OK) {
        kprintf("Failed to load image from FAT file system\n");
        return (-1);
    }

    status = fat_copy_named_file((blkdev_t *)&sdmmc,
                                 (unsigned char *)IMX_FDT_LOAD_ADDR, (char *)IMX_FDT_FILE_NAME);
    if (status != SDMMC_OK) {
        kprintf("Failed to load fdt, please ensure dtb file is renamed to IMX-DTB\n");
	fdt_loaded = 0;
    }

    return 0;
}

/**
 * Initial Program Loader main function. Initializes board (AIPS, clocks, pin routing, console,...),
 * loads QNX image to DDR RAM and start it.
 *
 * @return  Always 0 (never reach, jump to startup code).
 */
int main(void)
{
    paddr_t image;
    char boot_key = IMX_QNX_IMAGE_LOAD_FROM;
    sc_err_t sc_status;
    sc_ipc_t ipc;
    uint32_t scfw_build, scfw_commit;
    uint32_t seco_version, seco_commit;
#if (IMX_HAB_FUSE_CONFIG == 1)
    uint32_t idx, val;
    uint32_t ahab_oem_srk_hash[][2] = {IMX_AHAB_FUSE_VALUES};
    uint32_t oem_srk_fuse_count;
#endif
#if (IMX_ARM_TRUSTED_FW == 1)
    uint64_t atf_commit = 0;
#endif
#if (IMX_HAB_AUTHENTICATE_CONFIG == 1)
    unsigned long authenticate_image_status;
#endif
#if (IMX_USDHC_FUSE_CONFIG == 1)
    uint32_t emmc_fuse_word = 0;
#endif

    /* Open IPC channel */
    do {
        sc_status = sc_ipc_open(&ipc, IMX_SCU_IPC_MU);
    } while (sc_status != SC_ERR_NONE);

    const imx8_chip_info_t *const imx_chip_info = imx_get_chip_info();

    /* Initialize IPL serial console */
    imx_init_console(ipc);
    /* Initialize chip specific information */
    imx_init_chip_info(ipc);

#if (IMX_ARM_TRUSTED_FW == 1)
    kprintf("ARM trusted firmware is enabled\n");
#endif

    imx_print_board_mesage();
    /* Get SCFW build info */
    sc_misc_build_info(ipc, &scfw_build, &scfw_commit);
    kprintf("SCFW build version: %d, SCFW commit: %x\n", scfw_build, scfw_commit);
    /* Get SECO FW information (for B0 silicon only) */
    if (imx_chip_info->rev != IMX8_CHIP_REV_A) {
        sc_seco_build_info(ipc, &seco_version, &seco_commit);
        kprintf("SECO version: %d.%d.%d, commit: %x\n",
                    (seco_version >> 16) & 0x3FU,
                    (seco_version >>  4) & 0x0FFFU,
                    (seco_version >>  0) & 0x0FU,
                    scfw_commit);
    }
    /* Initialize the system clocks */
    imx_init_clocks(ipc);
    /* Initialize PINs routing needed for IPL */
    imx_init_pinmux(ipc);
#if (IMX_ARM_TRUSTED_FW == 0)
    /* Start all cores + initialize CCI */
    imx_init_cores(ipc);
#endif

    /* Close IPC channel */
    sc_ipc_close(ipc);

#if (IMX_ARM_TRUSTED_FW == 1)
    atf_commit = imx_sec_firmware_psci(IMX_FSL_SIP_BUILDINFO, IMX_FSL_SIP_BUILDINFO_GET_COMMITHASH, 0x00, 0x00, 0x00);
    if (atf_commit != (uint64_t)IMX_PSCI_NOT_SUPPORTED) {
        if (atf_commit != 0U) {
            kprintf("ATF commit: %s\n", (char *)&atf_commit);
        } else {
            kprintf("ATF commit: Information is not available\n");
        }
    }
    else {
        kprintf("Failed to get ARM commit\n");
    }
#endif

    while (1) {
        image = IMX_QNX_LOAD_ADDR;
        if (boot_key == 0) {
            kprintf("Command:\n");
            kprintf("Press 'D' for serial download, using the 'sendnto' utility\n");
            kprintf("Press 'M' for eSDC download, IFS filename MUST be 'QNX-IFS'\n");
            kprintf("Press 'E' for eMMC download, IFS filename MUST be 'QNX-IFS'\n");
#if (IMX_QSPI_BOOT == 1)
            kprintf("Press 'F' for NOR flash download, IFS MUST be at 0x100000 offset\n");
#endif
#if (IMX_HAB_FUSE_CONFIG == 1)
            kprintf("Press 'R' for HAB fuse word read operation.\n");
            kprintf("Press 'W' for HAB fuse word write operation.\n");
#endif
#if (IMX_USDHC_FUSE_CONFIG == 1)
            kprintf("Press 'Y' for USDHC fuse word read operation.\n");
            kprintf("Press 'X' for USDHC fuse word write operation.\n");
#endif
            boot_key = ser_getchar();
        }
        switch (boot_key) {
            case 'D':
            case 'd':
                kprintf("send image now...\n");
                if (image_download_ser(image)) {
                    kprintf("download failed...\n");
                    boot_key = 0;
                } else {
                    kprintf("download OK...\n");
                }
                break;
            case 'M':
            case 'm':
                kprintf("eSDC download...\n");
                if (usdhc_load_file(eSDC, (long)image, "QNX-IFS") == 0) {
                    kprintf("load image done.\n");
                    /* Proceed to image scan */
                } else {
                    kprintf("Load image failed.\n");
                    boot_key = 0;
                }
                break;
            case 'e':
            case 'E':
                kprintf("eMMC download...\n");
                if (usdhc_load_file(eMMC, (long)image, "QNX-IFS") == 0) {
                    kprintf("load image done.\n");
                    /* Proceed to image scan */
                } else {
                    kprintf("Load image failed.\n");
                    boot_key = 0;
                }
                break;
#if (IMX_QSPI_BOOT == 1)
            case 'F':
            case 'f':
                kprintf("NOR flash download...\n");
                if (flexspi_load_file(image, IMX_FLASH_IMAGE_ADDR) == 0) {
                    kprintf("Load image done.\n");
                    /* Proceed to image scan */
                } else {
                    kprintf("Load image failed.\n");
                    boot_key = 0;
                }
                break;
#endif
#if (IMX_HAB_FUSE_CONFIG == 1)
            case 'R':
            case 'r':
                kprintf("\nHAB fuse word values: \n");
                sc_status = sc_ipc_open(&ipc, IMX_SCU_IPC_MU);
                if (sc_status == SC_ERR_NONE) {
                    oem_srk_fuse_count = (sizeof(ahab_oem_srk_hash) / sizeof(ahab_oem_srk_hash[0]));
                    for (idx = 0; idx <  oem_srk_fuse_count; idx++) {
                        sc_status = sc_misc_otp_fuse_read(ipc, ahab_oem_srk_hash[idx][0], &val);
                        if (sc_status != SC_ERR_NONE) {
                            kprintf("Read fuse word operation failed!\n");
                            break;
                        } else {
                            kprintf("    Fuse[%u]: 0x%x\n", ahab_oem_srk_hash[idx][0], val);
			}
                    }
                    kprintf("\n\n");
                    sc_ipc_close(ipc);
                } else {
                    kprintf("Open SC failed!\n");
                }
                boot_key = 0;
                break;
            case 'W':
            case 'w':
                kprintf("\nAre you sure to write predefined HAB fuse word values? \n");
                oem_srk_fuse_count = (sizeof(ahab_oem_srk_hash) / sizeof(ahab_oem_srk_hash[0]));
                for (idx = 0; idx < oem_srk_fuse_count; idx++) {
                    kprintf("    Fuse[%u]: 0x%x\n", ahab_oem_srk_hash[idx][0],
                                                    ahab_oem_srk_hash[idx][1]);
                }
                kprintf("\nConfirm write operation 'y'es/'n'o/'s'kip): ");
                boot_key = ser_getchar();
                kprintf("%c\n", boot_key);
                if ((boot_key == 'y') || (boot_key == 's')) {
                    sc_status = sc_ipc_open(&ipc, IMX_SCU_IPC_MU);
                    if (sc_status == SC_ERR_NONE) {
                        if (boot_key == 'y') {
                            for (idx = 0; idx < oem_srk_fuse_count; idx++) {
                                sc_status = sc_misc_otp_fuse_write(ipc, ahab_oem_srk_hash[idx][0], ahab_oem_srk_hash[idx][1]);
#if (IMX_OTP_FUSE_WRITE_SKIP_CHECK == 1)
#else
                                if (sc_status != SC_ERR_NONE) {
                                    kprintf("Write fuse word 0x%x operation failed!\n",
                                            ahab_oem_srk_hash[idx][0]);
                                    break;
                                }
#endif
                            }
                            if (sc_status == SC_ERR_NONE) {
                                kprintf("Write fuse word operation complete.\n");
                            } else {
                                boot_key = 0;
                                break;
                            }
                        }    
                        kprintf("Configure SECO lifecycle to '%d' value?", IMX_SECOLIFE_CYCLE);
                        kprintf("Confirm write operation ('y'/'n'): ");
                        boot_key = ser_getchar();
                        kprintf("%c\n", boot_key);
                        if (boot_key == 'y') {
                            sc_status = sc_seco_forward_lifecycle(ipc, IMX_SECOLIFE_CYCLE);
                            if (sc_status == SC_ERR_NONE) {
                                kprintf("seco_forward_lifecycle operation complete.\n");
                            } else {
                                kprintf("seco_forward_lifecycle operation failed!\n");
                            }
                        } else if (boot_key == 'n') {
                            kprintf("Write operation was canceled.\n");
                        } else {
                            kprintf("Unknown command.\n");
                        }
                    } else {
                        kprintf("Open SC failed!\n");
                    }
                } else if (boot_key == 'n') {
                    kprintf("Write operation was canceled.\n");
                } else {
                    kprintf("Unknown command.\n");
                }
                kprintf("\n");
                boot_key = 0;
                break;
#endif
#if (IMX_USDHC_FUSE_CONFIG == 1)
            case 'Y':
            case 'y':
                kprintf("\nRead USDHC fuse values\n");
                sc_status = sc_ipc_open(&ipc, IMX_SCU_IPC_MU);
                if (sc_status == SC_ERR_NONE) {
                    emmc_fuse_word = 0;
                    sc_status = sc_misc_otp_fuse_read(ipc, IMX_USDHC_FUSE_ROW_INDEX, &emmc_fuse_word);
                    if (sc_status != SC_ERR_NONE) {
                        kprintf("USDHC read fuse fail!\n");
                        sc_ipc_close(ipc);
                        break;
                    }
                    kprintf("Fuse value: 0x%x\n", emmc_fuse_word);
                    sc_ipc_close(ipc);
                } else {
                    kprintf("Open SC failed!\n");
                }
                boot_key = 0;
                break;
            case 'X':
            case 'x':
                kprintf("\nWrite USDHC fuse values\n");
                sc_status = sc_ipc_open(&ipc, IMX_SCU_IPC_MU);
                if (sc_status == SC_ERR_NONE) {
                    sc_status = sc_misc_otp_fuse_write(ipc, IMX_USDHC_FUSE_ROW_INDEX, IMX_USDHC_FUSE_VALUE);
                    if (sc_status != SC_ERR_NONE) {
                        kprintf("USDHC write fuse fail!\n");
                        sc_ipc_close(ipc);
                        break;
                    }
                    kprintf("USDHC write fuse OK.\n");
                    sc_ipc_close(ipc);
                } else {
                    kprintf("Open SC failed!\n");
                }
                boot_key = 0;
                break;
#endif
            default:
                kprintf("Unknown command.\n");
                boot_key = 0;
                break;
        }
        if (boot_key == 0) {
            continue;
        }
#if (IMX_CACHE_EN == 1)
        /* Enable DCache and MMU */
        imx_enable_mmu();
#endif
#if (IMX_HAB_AUTHENTICATE_CONFIG == 1)
        kprintf("Authenticate QNX-IFS image...\n");
        authenticate_image_status = imx_ahab_authenticate_image(image);
        if (authenticate_image_status != 0) {
#if (IMX_CACHE_EN == 1)
            /* Disable DCache and MMU */
            imx_disable_mmu();
#endif
            kprintf("Authenticate of QNX-IFS image failed!\n");
            continue;
        }
        kprintf("QNX-IFS image authenticated.\n");
#else
        /* Scan loaded image in DDR RAM memory */
        image = image_scan(image, image + IMX_QNX_IMAGE_SCAN_SIZE, 1);
#endif
#if (IMX_CACHE_EN == 1)
        /* Disable DCache and MMU */
        imx_disable_mmu();
#endif
        if (image != 0xFFFFFFFF) {
            kprintf("Found image               @ 0x%x\n", image);
            image_setup(image);

	    if (fdt_loaded == 1) {
                kprintf("Loading FDT               @ 0x%x\n", IMX_FDT_LOAD_ADDR);
	    }

            kprintf("Jumping to startup        @ 0x%x\n\n", startup_hdr.startup_vaddr);
#if (IMX_ARM_TRUSTED_FW == 0)
            /* Wake secondary cores, jump to startup code */
            wake_secondary_core((paddr_t)startup_hdr.startup_vaddr);
#endif
            image_start_with_fdt(image, IMX_FDT_LOAD_ADDR);

            /* Never reach here */
            return 0;
        }
        kprintf("Image_scan failed...\n");
    }
    return 0;
}

/** @} */ /* End of ipl */

