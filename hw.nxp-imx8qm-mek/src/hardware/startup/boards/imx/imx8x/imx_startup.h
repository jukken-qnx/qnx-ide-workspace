/*
 * Copyright (c) 2016, 2023, 2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2020, 2025 NXP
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
 */

#ifndef IMX_STARTUP_H_
#define IMX_STARTUP_H_

#include "board.h"
#include <startup.h>
#include <soc/nxp/imx8/common/sci/sci.h>
#include <soc/nxp/imx_soc_type.h>

typedef uint64_t   imx_base_t;

#define ONE_MHZ                 1000000U
#define ONE_KHZ                 1000U

/* Round last digit during division */
#define SAFE_DIVIDE(A,B)         (((A) + ((B) - 1U)) / (B))

enum imx_chip_type_list {
    IMX_CHIP_TYPE_QUAD_MAX = IMX_IMX8QM_MCU_TYPE,
    IMX_CHIP_TYPE_QUAD_X_PLUS = IMX_IMX8QXP_MCU_TYPE,
    IMX_CHIP_TYPE_DUAL_X_PLUS = IMX_IMX8DXP_MCU_TYPE,
    IMX_CHIP_TYPE_DUAL_X_LITE = IMX_IMX8DXL_MCU_TYPE,
};

/* USB processor type specific features */
#define IMX_CHIP_USB3_LIMIT_TO_USB2 (1 << 0)
#define IMX_CHIP_USB3_AVAILABLE     (1 << 1)
#define IMX_CHIP_USB2_AVAILABLE     (1 << 2)

/* DC processor type specific features */
#define IMX_CHIP_DC0_PORT0_AVAIL    (1 << 0)
#define IMX_CHIP_DC0_PORT1_AVAIL    (1 << 1)

/* Masks of ENET's speed limitations in OTP fuses */
#define IMX_ENET0_10_100_MBIT_SPEED_LIMIT   0x02
#define IMX_ENET1_10_100_MBIT_SPEED_LIMIT   0x04
#define IMX_ENET_SPEED_LIMIT_MASK           (IMX_ENET0_10_100_MBIT_SPEED_LIMIT | IMX_ENET1_10_100_MBIT_SPEED_LIMIT)

typedef struct {
    sc_ipc_t    ipc;                                /* IPC handle */
    uint32_t    chip_rev;                           /* Processor revision */
    uint32_t    chip_type;                          /* Processor type */
    uint32_t    imx_spi_clk[IMX_LPSPI_COUNT];       /* Array of SPI clocks used in HWI */
    uint32_t    imx_i2c_clock[IMX_LPI2C_COUNT];     /* Array of I2C clocks used in HWI */
    uint32_t    imx_uart_clock[IMX_LPUART_COUNT];   /* Array of LPUART clocks used in HWI */
    uint32_t    imx_usdhc_clk[IMX_USDHC_COUNT];     /* Array of USDHC clocks used in HWI */
#ifdef VARIANT_qm
        bool        imx8qp_type;                        /* TRUE if imx8qp MCU type detected */
        bool        sata_phy_enable;
#else
        bool        imx8dual_type;                      /* TRUE if imx8 dual MCU type detected */
        uint32_t    usb_features;                       /* USB processor type specific features */
        uint32_t    enet_features;                      /* ENET processor type specific features */
        uint32_t    dc_features;                        /* DC processor type specific features */
#endif
    sc_bool_t       m40_intmux_en;
    #ifdef VARIANT_qm
    sc_bool_t       m41_intmux_en;
    sc_bool_t       uart2_en;
    sc_bool_t       uart4_en;
    #endif
#if IMX_I2C_INIT_ENABLED
    sc_bool_t       m40_i2c_en;
    #ifdef VARIANT_qxp
    sc_bool_t       i2c1_en;
    #endif
    #ifdef VARIANT_qm
    sc_bool_t       m41_i2c_en;
    #endif
#endif
#if IMX_FLEXCAN_INIT_ENABLED
    sc_bool_t       flexcan0_en;
    sc_bool_t       flexcan1_en;
    sc_bool_t       flexcan2_en;
#endif
#if IMX_FLEXSPI_INIT_ENABLED
    sc_bool_t       flexspi0_en;
#endif
#if IMX_CAAM_INIT_ENABLED
    sc_bool_t       caam_jr2_en;
    sc_bool_t       caam_jr3_en;
#endif
#if IMX_SECO_MU_INIT_ENABLED
    sc_bool_t       seco_mu2_en;
    sc_bool_t       seco_mu3_en;
    sc_bool_t       seco_mu4_en;
#endif
} imx_startup_data_t;

#ifndef TRUE
    #define TRUE 1
#endif
#ifndef FALSE
    #define FALSE 0
#endif

/* Startup command line arguments */
#define IMX_WDOG_ENABLE            (1 << 0)
#define IMX_CAN1_ENABLE            (1 << 1)
#define IMX_AUDIO_CAPTURE_ENABLE   (1 << 2)
#define IMX_SDMA_ENABLE            (1 << 3)

/* Startup global data */
extern imx_startup_data_t imx8_startup_data;
extern uintptr_t secondary_start;
extern long secondary_cpu;

/* Callout prototype */
extern struct callout_rtn reboot_sci_imx;
extern struct callout_rtn interrupt_id_imx_msi;
extern struct callout_rtn interrupt_eoi_imx_msi;
extern struct callout_rtn interrupt_mask_imx_msi;
extern struct callout_rtn interrupt_unmask_imx_msi;

extern struct callout_rtn interrupt_id_imx_gpio;
extern struct callout_rtn interrupt_eoi_imx_gpio;
extern struct callout_rtn interrupt_mask_imx_gpio;
extern struct callout_rtn interrupt_unmask_imx_gpio;

extern struct callout_rtn interrupt_id_imx_irqsteer;
extern struct callout_rtn interrupt_eoi_imx_irqsteer;
extern struct callout_rtn interrupt_mask_imx_irqsteer;
extern struct callout_rtn interrupt_unmask_imx_irqsteer;

extern struct callout_rtn interrupt_id_imx_intmux;
extern struct callout_rtn interrupt_eoi_imx_intmux;
extern struct callout_rtn interrupt_mask_imx_intmux;
extern struct callout_rtn interrupt_unmask_imx_intmux;

extern struct callout_rtn imx_lpuart_display_char;
extern struct callout_rtn imx_lpuart_poll_key;
extern struct callout_rtn imx_lpuart_break_detect;

void imx_init_hwinfo(const imx_startup_data_t *const startup_data);
void imx_init_console(imx_startup_data_t * startup_data, struct debug_device * debug_devices);
void imx_init_lpuart(unsigned channel, const char *init, const char *defaults);
void imx_lpuart_put_char(int32_t data);

uint32_t imx_get_cpu_clk(sc_ipc_t ipc, sc_rsrc_t resource);
void imx_timer_init(void);
uint32_t imx_get_timer_val(void);
uint32_t imx_get_timer_delta(uint32_t t_first, uint32_t t_second);
void imx_timer_print_delta(uint32_t t_first, uint32_t t_second);
void imx_usleep(uint32_t sleep_duration);
//void imx_init_raminfo(const uint64_t mem_layout[][3], const size_t layout_size);
void imx_board_mmu_enable(unsigned base, unsigned size);
void imx_init_raminfo(const imx_startup_data_t *const startup_data, const uint64_t mem_layout[][3], const size_t layout_size);
int32_t imx_init_clocks(imx_startup_data_t *const  startup_data);
int32_t imx_init_pads(imx_startup_data_t * startup_data);
void imx_dump_clocks(imx_startup_data_t * startup_data);
void imx_dump_board_specific_clocks(imx_startup_data_t *const startup_data);
void imx_init_usdhc_clk(void);
void imx_wdg_enable(sc_ipc_t ipc);
void imx_init_usb_otg1(void);
void imx_init_usb3_otg2(void);
void imx_init_usb_host1(void);
void imx_usb2_otg1_host_init(void);
void imx_usb3_otg2_host_init(void);
void imx_phyx1_phyx2_reset(void);
int32_t imx_init_sata_phy(void);
int32_t imx_init_job_rings(imx_startup_data_t *startup_data);
void imx_init_intrinfo(imx_startup_data_t *startup_data);

uint32_t imx_set_gpio_output(uint32_t base, uint32_t pin, uint32_t level);
uint32_t imx_set_gpio_input(uint32_t base, uint32_t pin);
uint32_t imx_reset_gpio_pin(uint32_t base, uint32_t pin,  uint32_t level);
uint32_t imx_reset_gpio_pin_fin(uint32_t dur);
uint32_t imx_get_gpio_value(uint32_t base, uint32_t pin, uint32_t *gpio_val);
uint32_t imx_gpio_set_irq_mode(uint32_t base, uint32_t pin, uint32_t irq_mode);
uint32_t imx_get_chip_rev(sc_ipc_t ipc);
uint32_t imx_get_chip_type(sc_ipc_t ipc);
void print_chip_info(sc_ipc_t ipc);
bool imx_is_compat(imx_startup_data_t *const startup_data);
int32_t imx_init_nand_clock(imx_startup_data_t * startup_data);
void imx_init_enet_mac_addr(const sc_ipc_t ipc);

int32_t imx_init_enet1_pads(imx_startup_data_t * startup_data);

#endif /* IMX_STARTUP_H_ */

