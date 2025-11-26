/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2019, 2024-2025 NXP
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

/*
 * NXP i.MX8QM CPU Board with Cortex-A53/72 cores
 */

#include <stdbool.h>
#include <time.h>
#include <soc/nxp/imx8/common/sci/sci.h>
#include <startup.h>
#include "board.h"
#include "imx_lpi2c_drv.h"
#include "imx_startup.h"
#include <soc/nxp/imx8/common/imx_gpio.h>

/* Global startup data */
imx_startup_data_t imx8_startup_data;

/**
 *  Initialization of the CAN IO expander on the baseboard.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return    Always 0.
 */
static int32_t imx_init_pca6416(const imx_startup_data_t *const startup_data)
{
    uint8_t data[3];

    /* Initialize I2C channel associated with CAN IO expander */
    if (imx_lpi2c_init(IMX_M41_I2C0_BASE, startup_data->imx_i2c_clock[1], 100000U, NULL) != 0) {
       kprintf("%s line %d imx_lpi2c_init failed\n", __func__, __LINE__);
       return -1;
    }

    /*********************************** CAN IO EXPANDER ***************************************/
    /*
     * If a bit in this register is set (written with logic 1), the corresponding port pin’s
     * polarity is inverted. If a bit in this register is cleared (written with logic 0), the
     * corresponding port pin’s original polarity is retained.
     */
    data[0] = EXP_POLARITY_INVERSION_PORT_0_REGISTER;
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 1, 0) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }
    data[1] = 0xFF;
    data[2] = 0xFF;
    if (imx_lpi2c_recv(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, &data[1], 2, 1) != 0) {
       kprintf("%s line %d imx_lpi2c_recv failed\n", __func__, __LINE__);
       return -1;
    }
    /* Not inverted polarity set for the following pins (0 value written to the corresponding bit) */
    data[1] &= ~(BB_CAN_EXP_CAN01_STB_B     |
                 BB_CAN_EXP_CAN2_STB_B      |
                 BB_CAN_EXP_CAN01_EN        |
                 BB_CAN_EXP_CAN2_EN         |
                 BB_CAN_EXP_CAN0_WAKE_3V3_B |
                 BB_CAN_EXP_CAN1_WAKE_3V3_B |
                 BB_CAN_EXP_CAN2_WAKE_3V3_B
                );
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 3, 1) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }
    /*
     * If a bit in this register is set, the corresponding port pin is enabled as an input with high-impedance output driver.
     * If a bit in this register is cleared, the corresponding port pin is enabled as an output.
     */
    data[0] = EXP_CONFIGURATION_PORT_0_REGISTER;
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 1, 0) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }
    data[1] = 0xFF;
    data[2] = 0xFF;
    if (imx_lpi2c_recv(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, &data[1], 2, 1) != 0) {
       kprintf("%s line %d imx_lpi2c_recv failed\n", __func__, __LINE__);
       return -1;
    }
    /* Output direction set for the following pins (0 value written to the corresponding bit) */
    data[1] &= ~(BB_CAN_EXP_CAN01_STB_B     |
                 BB_CAN_EXP_CAN2_STB_B      |
                 BB_CAN_EXP_CAN01_EN        |
                 BB_CAN_EXP_CAN2_EN         |
                 BB_CAN_EXP_CAN0_WAKE_3V3_B |
                 BB_CAN_EXP_CAN1_WAKE_3V3_B |
                 BB_CAN_EXP_CAN2_WAKE_3V3_B
                );
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 3, 1) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }
    /*
     * This register reflects the outgoing logic levels of the pins defined as outputs by the
     * Configuration register.
     */
    data[0] = EXP_OUTPUT_PORT_0_REGISTER;
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 1, 0) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }
    data[1] = 0xFF;
    data[2] = 0xFF;
    if (imx_lpi2c_recv(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, &data[1], 2, 1) != 0) {
       kprintf("%s line %d imx_lpi2c_recv failed\n", __func__, __LINE__);
       return -1;
    }

    /* CAN012_STB_B and CAN012l_EN signals to low level - disable CAN transceivers */
    data[1] &= ~(BB_CAN_EXP_CAN01_STB_B    |
                 BB_CAN_EXP_CAN2_STB_B     |
                 BB_CAN_EXP_CAN01_EN       |
                 BB_CAN_EXP_CAN2_EN
                );
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 3, 1) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }
    /* CAN012_STB_B and CAN012_EN signals set to high level - enable CAN transceivers */
    data[1] |= (BB_CAN_EXP_CAN01_STB_B     |
                BB_CAN_EXP_CAN2_STB_B      |
                BB_CAN_EXP_CAN01_EN        |
                BB_CAN_EXP_CAN2_EN         |
                BB_CAN_EXP_CAN0_WAKE_3V3_B |
                BB_CAN_EXP_CAN1_WAKE_3V3_B |
                BB_CAN_EXP_CAN2_WAKE_3V3_B
                );
    if (imx_lpi2c_send(IMX_M41_I2C0_BASE, EXP_CAN_ADDR, IMX_LPI2C_ADDR_7BIT, data, 3, 1) != 0) {
        kprintf("%s line %d imx_lpi2c_send failed\n", __func__, __LINE__);
        return -1;
    }

    return 0;
}

/**
 *  Startup program executing out of RAM.
 *
 * 1. It gathers information about the system and places it in a structure
 *    called the system page. The kernel references this structure to
 *    determine everything it needs to know about the system. This structure
 *    is also available to user programs (read only if protection is on)
 *    via _syspage->.
 *
 * 2. It (optionally) turns on the MMU and starts the next program
 *    in the image file system.
 *
 * @param argc Count of the arguments supplied to the startup.
 * @param argv Array of pointers to the strings which are those arguments.
 * @param envv Environment variable.
 *
 * @return      Always 0.
 */
int main(const int argc, char **const argv, const char **const envv)
{
    /* Memory layout table
        * Warning: two SYSRAM regions must not be neighbors if
        * Start addr and End addr are not specified.
        * Last region must have end of ram specified ever.
        */

    /* QM */
    const uint64_t qm_mem_layout[][3] =
    {
        /*  { Start addr, End addr  , populate } */
        { IMX_SDRAM0_BASE, 0x800FFFFFU, 0},  /* IPL_BASE */
    #if defined (IMX_VPU_INIT_ENABLED) && (IMX_VPU_INIT_ENABLED == 1)
        { 0x80100000U,      0x820FFFFFU, 0},  /* DECODER_BOOT */
        { 0x82100000U,      0x822FFFFFU, 0},  /* ENCODER_BOOT */
        { 0x00000000U,      0x00000000U, 1},  /* SYSRAM */
        { 0x8D000000U,      0x8D1FFFFFU, 0},  /* DECODER_RPC */
        { 0x8D200000U,      0x8D3FFFFFU, 0},  /* ENCODER_RPC */
        { 0x8D400000U,      0x8DBFFFFFU, 0},  /* ENCODER_RSRVD */
        { 0x8DC00000U,      0x8DFFFFFFU, 0},  /* FILLING */
    #endif /* IMX_VPU_INIT_ENABLED */
    #if defined (IMX_DSP_INIT_ENABLED) && (IMX_DSP_INIT_ENABLED == 1)
        { 0x00000000U,      0x00000000U, 1},  /* SYSRAM */
        { 0x8E000000U,      0x9000FFFFU, 0},  /* DSP */
    #endif /* IMX_DSP_INIT_ENABLED */
        { 0x00000000U,      IMX_SDRAM0_BASE + IMX_SDRAM0_SIZE - 1U, 1}  /* SYSRAM */
    };
    static const struct callout_slot callouts[] = {
        {
            .offset  = offsetof(struct callout_entry, reboot),
            .callout = &reboot_sci_imx
        },
    };
    /* The USB-Serial is on UART_1 */
    static struct debug_device debug_devices[] = {
        {
            .name     = "mx1",
            .defaults = {[0] = "0x5A060000^0.115200.80000000.16",
                        [1] = NULL
                        },
            .init     = imx_init_lpuart,
            .put      = imx_lpuart_put_char,
            .callouts = { [0] = &imx_lpuart_display_char,
                        [1] = &imx_lpuart_poll_key,
                        [2] = &imx_lpuart_break_detect,
                        }
        },
    };
    int32_t opt, options = 0;
    sc_err_t sc_status;
    uint32_t val;

#if defined(IMX_CNTV_CLOCK_FREQ)
    timer_freq = IMX_CNTV_CLOCK_FREQ;
#endif

    /* Initialize global startup structure */
    memset(&imx8_startup_data, 0, sizeof(imx8_startup_data));

    /* Open IPC channel */
    sc_status = sc_ipc_open(&imx8_startup_data.ipc, IMX_SCU_IPC_MU);
    if (sc_status != SC_ERR_NONE) {
        crash("Cannot open IPC channel. Returned error %s", sc_status2str(sc_status));
    }

    /* Initialize startup serial console */
    imx_init_console(&imx8_startup_data, debug_devices);
    /* Initialize debugging output */
    select_debug(debug_devices, sizeof(debug_devices));

    add_callout_array(callouts, sizeof(callouts));

    /* Get i.MX8 variant */
    if (sc_misc_otp_fuse_read(imx8_startup_data.ipc, 0x06, &val) == SC_ERR_NONE) {
        imx8_startup_data.imx8qp_type = ((val & 0x20) != 0) ? (bool)TRUE : (bool)FALSE;
    }

    /* Get chip revision */
    imx8_startup_data.chip_rev = imx_get_chip_rev(imx8_startup_data.ipc);
    /* Get chip type */
    imx8_startup_data.chip_type = imx_get_chip_type(imx8_startup_data.ipc);
    /* Halt startup if chip type is unsupported */
    if (!imx_is_compat(&imx8_startup_data)) {
        return -1;
    }

    /* U-boot with M4 demo may own some peripherals. */
    /* Check INTMUX owner */
    imx8_startup_data.m40_intmux_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_M4_0_INTMUX);
    imx8_startup_data.m41_intmux_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_M4_1_INTMUX);
    /* Check UART2/4 owner */
    imx8_startup_data.uart2_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_UART_2);
    imx8_startup_data.uart4_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_UART_4);
#if IMX_I2C_INIT_ENABLED
    /* Check I2C owner */
    imx8_startup_data.m40_i2c_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_M4_0_I2C);
    imx8_startup_data.m41_i2c_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_M4_1_I2C);
#endif
#if IMX_FLEXCAN_INIT_ENABLED
    /* Check FLEXCAN0/1/2 owner */
    imx8_startup_data.flexcan0_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_CAN_0);
    imx8_startup_data.flexcan1_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_CAN_1);
    imx8_startup_data.flexcan2_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_CAN_2);
#endif
#if IMX_FLEXSPI_INIT_ENABLED
    /* Check FLEXSPI0 owner */
    imx8_startup_data.flexspi0_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_FSPI_0);
#endif
#if IMX_CAAM_INIT_ENABLED
    /* Check CAAM owner */
    imx8_startup_data.caam_jr2_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_CAAM_JR2);
    imx8_startup_data.caam_jr3_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_CAAM_JR3);
#endif
#if IMX_SECO_MU_INIT_ENABLED
    /* Seco owner */
    imx8_startup_data.seco_mu2_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_SECO_MU_2);
    imx8_startup_data.seco_mu3_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_SECO_MU_3);
    imx8_startup_data.seco_mu4_en = sc_rm_is_resource_owned(imx8_startup_data.ipc, SC_R_SECO_MU_4);
#endif

    /* Common options that should be avoided are:
       "AD:F:f:I:i:K:M:N:o:P:R:S:Tvr:j:Z" */
    while ((opt = getopt(argc, argv, COMMON_OPTIONS_STRING "Ws")) != -1) {
        switch (opt) {
            case 'W':
                options |= IMX_WDOG_ENABLE;
                break;
#if !defined(AARCH64_CPU_FLAG_IMX8QM_TLB_ERRATA)
            /* If MMU fix is not available, QNX uses 4x Cortex-A53 cores only
             * Applicable only if Board Rev <= 2.0(B0) */
            case 'P':
                if ((imx8_startup_data.chip_rev == IMX_CHIP_REV_A) || (imx8_startup_data.chip_rev == IMX_CHIP_REV_B)) {
                    max_cpus = strtoul(optarg, &optarg, 10);
                    if (max_cpus > 4) {
                        max_cpus = 4;
                    }
                } else {
                    handle_common_option(opt);
                }
                break;
#endif
            case 's':
                imx8_startup_data.sata_phy_enable = (bool)TRUE;
                break;
            default:
                handle_common_option(opt);
                break;
        }
    }

#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
	kprintf("ARM trusted firmware is enabled\n");
#endif

    /* Enable WDT */
    if (options & IMX_WDOG_ENABLE) {
        imx_wdg_enable(imx8_startup_data.ipc);
    }

    /* Collect information on all free RAM in the system */
    imx_init_raminfo(&imx8_startup_data, qm_mem_layout, sizeof(qm_mem_layout));

    /* If cpu_freq is not set by user, it will be set by function aarch64_cpuspeed */

    /* Remove RAM used by modules in the image */
    alloc_ram(shdr->ram_paddr, shdr->ram_size, 1);

    /* Enable Hypervisor if requested (and possible) */
#if (_NTO_VERSION >= 800)
    hypervisor_init(0);
#endif

    /* Initialize SMP */
    kprintf("board_smp_num_cpu: %u cores\n", board_smp_num_cpu());
    init_smp();

    /* Initialize MMU and caches */
    if (shdr->flags1 & STARTUP_HDR_FLAGS1_VIRTUAL) {
        init_mmu();
        imx_board_mmu_enable(IMX_SDRAM0_BASE, IMX_SDRAM0_SIZE);
        board_alignment_check_disable();
    }

    /* Enable INTMUX before we do imx_init_intrinfo() */
    if (imx8_startup_data.m40_intmux_en == SC_TRUE) {
        /* Enable INTMUX peripheral to MUX IRQs from M4 subsystem to GIC */
        if (sc_pm_set_resource_power_mode(imx8_startup_data.ipc, SC_R_M4_0_INTMUX, SC_PM_PW_MODE_ON) != SC_ERR_NONE) {
            sc_ipc_close(imx8_startup_data.ipc);
            crash("Power-up of SC_R_M4_0_INTMUX failed.");
        }
    }
    if (imx8_startup_data.m41_intmux_en == SC_TRUE) {
        /* Enable INTMUX peripheral to MUX IRQs from M4 subsystem to GIC */
        if (sc_pm_set_resource_power_mode(imx8_startup_data.ipc, SC_R_M4_1_INTMUX, SC_PM_PW_MODE_ON) != SC_ERR_NONE) {
            sc_ipc_close(imx8_startup_data.ipc);
            crash("Power-up of SC_R_M4_1_INTMUX failed.");
        }
    }

    /* Initialize the Interrupts related Information */
    imx_init_intrinfo(&imx8_startup_data);

    /* Power up base board */
    if (sc_pm_set_resource_power_mode(imx8_startup_data.ipc, SC_R_BOARD_R1, SC_PM_PW_MODE_ON) != 0) {
        sc_ipc_close(imx8_startup_data.ipc);
        crash("Initialization of SC_R_BOARD_R1 failed.");
    }

    /* Initialize peripheral power and clock */
    if (imx_init_clocks(&imx8_startup_data) != 0) {
        sc_ipc_close(imx8_startup_data.ipc);
        crash("Initialization of peripheral clocks failed.");
    }

    /* Initialize the timer related information */
    init_qtime();
    imx_timer_init();

    /* Initialize cache controller */
    init_cacheattr();

    /* Initialize the CPU related information */
    init_cpuinfo();

    /* Initialize the Hwinfo section of the Syspage */
    imx_init_hwinfo(&imx8_startup_data);

    add_typed_string(_CS_MACHINE, "NXP i.MX8QM CPU Board");

    /* Initialize peripheral pads */
    if (imx_init_pads(&imx8_startup_data) != 0) {
        sc_ipc_close(imx8_startup_data.ipc);
        crash("Initialization of peripheral pads failed.");
    }

    #if defined (IMX_SATA_INIT_ENABLED) && (IMX_SATA_INIT_ENABLED == 1)
    if (imx8_startup_data.sata_phy_enable) {
        /* Reset PHYX1 PHYX2 */
        imx_phyx1_phyx2_reset();
        /* Initialize SATA PHY */
        imx_init_sata_phy();
    }
#endif

#if defined (IMX_PCA6416_INIT_ENABLED) && (IMX_PCA6416_INIT_ENABLED == 1)
#if defined (IMX_I2C_INIT_ENABLED) && (IMX_I2C_INIT_ENABLED == 1)
    if (imx8_startup_data.m41_i2c_en == SC_TRUE) {
        imx_init_pca6416(&imx8_startup_data);
    }
#endif /* defined (IMX_I2C_INIT_ENABLED) && (IMX_I2C_INIT_ENABLED = 1) */
#endif

#if defined (IMX_USB_INIT_ENABLED) && (IMX_USB_INIT_ENABLED == 1)
    /* Init USB OTG1 */
    imx_usb2_otg1_host_init();
    /* Init USB3 HOST */
    imx_usb3_otg2_host_init();
#endif

#if defined (IMX_ENET_GET_MAC_ENABLED) && (IMX_ENET_GET_MAC_ENABLED == 1)
    /* ENET MAC address initialization */
    imx_init_enet_mac_addr(imx8_startup_data.ipc);
#endif

    /* Report peripheral clock frequencies */
    imx_dump_clocks(&imx8_startup_data);

    /*
     * Load bootstrap executables in the image file system and Initialize
     * various syspage pointers. This must be the _last_ initialization done
     * before transferring control to the next program.
     */
    init_system_private();

    /* Close IPC channel */
    sc_ipc_close(imx8_startup_data.ipc);

    /* Disable the cache and MMU */
    board_mmu_disable();

    /*
     * This is handy for debugging a new version of the startup program.
     * Commenting this line out will save a great deal of code.
     */
    print_syspage();

    return 0;
}

