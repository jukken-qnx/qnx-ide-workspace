/*
 * Copyright (c) 2016, 2025, BlackBerry Limited.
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

#include <startup.h>
#include <hw/hwinfo_private.h>
#include <drvr/hwinfo.h>                /* For hwi support routines in libdrvr */
#include "board.h"
#include "imx_startup.h"
#include <soc/nxp/imx8/common/hwinfo_imx8x.h>
#include <soc/nxp/imx8/common/imx_edma_requests.h>
#include <soc/nxp/imx8/common/imx_flexcan.h>

/* Instead of hwibus_add_can() function use the following function to avoid empty tag creation
 * that happens inside hwibus_add_can(), as facing difficulty to fill up that empty tag
 */
static unsigned imx_hwibus_add_can(unsigned parent_hwi_off, hwiattr_can_t *attr);

/**
 * Add bus device to the hwinfo table.
 *
 * @param dev     Device name in lowercase to substitute ##dev## eg. i2c
 * @param DEV     Device name in uppercase to substitute ##DEV## eg. I2C
 * @param base    Hardware base address
 * @param size    Size of device address space
 * @param irq     Interrupt vector number
 * @param clock   Clock frequency in Hz
 * @param divider Clock divider
 */
#define IMX_HWI_ADD_BUS(dev, DEV, base, size, irq, clock, divider)       {\
                                            unsigned hwi_off;\
                                            hwiattr_##dev##_t attr = HWIATTR_##DEV##_T_INITIALIZER;\
                                            struct hwi_inputclk clksrc = {.prefix = {0, 0}, .clk = (clock), .div = (divider)};\
                                            HWIATTR_##DEV##_SET_NUM_CLK(&attr, 1);\
                                            HWIATTR_##DEV##_SET_NUM_IRQ(&attr, ((irq) != 0) ? 1 : 0);\
                                            HWIATTR_##DEV##_SET_LOCATION(&attr, (base), (size), 0, (uint16_t)hwi_find_as((base), 1));\
                                            hwi_off = hwibus_add_##dev(hwi_bus_internal, &attr);\
                                            ASSERT(hwi_off != HWI_NULL_OFF);\
                                            if (irq != 0) {\
                                                hwitag_set_avail_ivec(hwi_off, 0, (irq));\
                                            }\
                                            hwitag_set_inputclk(hwi_off, 0, &clksrc);\
                                        }

/**
 * Add common device to the hwinfo table.
 *
 * @param device_name Name of a device used for find the device in hwinfo table
 * @param base        Hardware base address
 * @param size        Size of device address space
 * @param irq         Pointer to a variable or array with interrupt vector numbers
 * @param irq_count   Number of interrupt vectors in array
 * @param dma         Pointer to a variable or array with DMA requests
 * @param dma_count   Number of DMA requests in array
 *
 * @return            Always returns 0. Reserved for future use.
 */
static int imx_add_common_device(const char *const device_name, const paddr_t base, const uint32_t size, const uint32_t *const irq, const uint32_t irq_count,
                          const imx_edma_request_source_t *const dma, const uint32_t dma_count, const uint32_t *const errata, const uint32_t errata_count)
{
    unsigned hwi_off;
    const unsigned hwi_bus_internal = 0;
    unsigned i;
    hwiattr_common_t attr = HWIATTR_COMMON_INITIALIZER;
    HWIATTR_SET_NUM_IRQ(&attr, irq_count);
    HWIATTR_SET_NUM_DMA(&attr, dma_count);
    HWIATTR_SET_NUM_ERRATA(&attr, errata_count);
    HWIATTR_SET_LOCATION(&attr, base, size, 0, (uint16_t)hwi_find_as(base, 1));
    /* Create a device with device_name */
    hwi_off = hwidev_add(device_name, 0, hwi_bus_internal);
    ASSERT(hwi_off != HWI_NULL_OFF);
    /* Assign attribute structure */
    hwitag_add_common(hwi_off, &attr);
    /* Assign IRQ numbers */
    for (i = 0; i < irq_count; i++) {
        if (hwitag_set_ivec(hwi_off, i, irq[i]) == 0) {
            crash("%s hwitag_set_ivec failed for IRQ index %u\n", device_name, i);
        }
    }
    /* Assign DMA requests */
    for (i = 0; i < dma_count; i++) {
        if (hwitag_set_dma(hwi_off, i, dma[i]) == 0) {
            crash("%s hwitag_set_dma failed for DMA index %u\n", device_name, i);
        }
    }
    /* Assign ERRATA */
    for (i = 0; i < errata_count; i++) {
        if (hwitag_set_errata(hwi_off, i, errata[i]) == 0) {
            crash("%s hwitag_set_errata failed for index %u\n", device_name, i);
        }
    }
    return 0;
}

/**
 * Add imx8 devices information (e.g.: base address, interrupt vector,...)
 * to the hardware info section of the syspage.
 *
 * @param startup_data Pointer to the startup data.
 */
void imx_init_hwinfo(const imx_startup_data_t *const startup_data)
{
    const unsigned hwi_bus_internal = 0;

    /* Add  LPUART0 */
    {
        unsigned hwi_off;
        hwiattr_uart_t attr = HWIATTR_UART_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_uart_clock[0],
                                      .div = 1};
        HWIATTR_UART_SET_NUM_IRQ(&attr, 1);
        HWIATTR_UART_SET_NUM_CLK(&attr, 1);
        HWIATTR_UART_SET_NUM_DMA(&attr, 2);
        /* Create LPUART0 */
        HWIATTR_UART_SET_LOCATION(&attr, IMX_LPUART0_BASE, IMX_LPUART_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPUART0_BASE, 1));
        hwi_off = hwidev_add_uart(IMX_HWI_UART, &attr, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPUART0_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwitag_set_dma(hwi_off, 0, IMX_DMA_REQ_LPUART0_RX_MX8M);
        hwitag_set_dma(hwi_off, 1, IMX_DMA_REQ_LPUART0_TX_MX8M);
    }
    /* Add  LPUART1 */
    {
        unsigned hwi_off;
        hwiattr_uart_t attr = HWIATTR_UART_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_uart_clock[1],
                                      .div = 1};
        HWIATTR_UART_SET_NUM_IRQ(&attr, 1);
        HWIATTR_UART_SET_NUM_CLK(&attr, 1);
        HWIATTR_UART_SET_NUM_DMA(&attr, 2);
        /* Create LPUART1 */
        HWIATTR_UART_SET_LOCATION(&attr, IMX_LPUART1_BASE, IMX_LPUART_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPUART1_BASE, 1));
        hwi_off = hwidev_add_uart(IMX_HWI_UART, &attr, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPUART1_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwitag_set_dma(hwi_off, 0, IMX_DMA_REQ_LPUART1_RX_MX8M);
        hwitag_set_dma(hwi_off, 1, IMX_DMA_REQ_LPUART1_TX_MX8M);
    }
    /* Add  LPUART2 */
    {
        unsigned hwi_off;
        hwiattr_uart_t attr = HWIATTR_UART_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_uart_clock[2],
                                      .div = 1};
        HWIATTR_UART_SET_NUM_IRQ(&attr, 1);
        HWIATTR_UART_SET_NUM_CLK(&attr, 1);
        HWIATTR_UART_SET_NUM_DMA(&attr, 2);
        /* Create LPUART2 */
        HWIATTR_UART_SET_LOCATION(&attr, IMX_LPUART2_BASE, IMX_LPUART_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPUART2_BASE, 1));
        hwi_off = hwidev_add_uart(IMX_HWI_UART, &attr, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPUART2_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwitag_set_dma(hwi_off, 0, IMX_DMA_REQ_LPUART2_RX_MX8M);
        hwitag_set_dma(hwi_off, 1, IMX_DMA_REQ_LPUART2_TX_MX8M);
    }
    /* Add  LPUART3 */
    {
        unsigned hwi_off;
        hwiattr_uart_t attr = HWIATTR_UART_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_uart_clock[3],
                                      .div = 1};
        HWIATTR_UART_SET_NUM_IRQ(&attr, 1);
        HWIATTR_UART_SET_NUM_CLK(&attr, 1);
        HWIATTR_UART_SET_NUM_DMA(&attr, 2);
        /* Create LPUART3 */
        HWIATTR_UART_SET_LOCATION(&attr, IMX_LPUART3_BASE, IMX_LPUART_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPUART3_BASE, 1));
        hwi_off = hwidev_add_uart(IMX_HWI_UART, &attr, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPUART3_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwitag_set_dma(hwi_off, 0, IMX_DMA_REQ_LPUART3_RX_MX8M);
        hwitag_set_dma(hwi_off, 1, IMX_DMA_REQ_LPUART3_TX_MX8M);
    }
    /* Add  LPUART4 */
    {
        unsigned hwi_off;
        hwiattr_uart_t attr = HWIATTR_UART_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_uart_clock[4],
                                      .div = 1};
        HWIATTR_UART_SET_NUM_IRQ(&attr, 1);
        HWIATTR_UART_SET_NUM_CLK(&attr, 1);
        HWIATTR_UART_SET_NUM_DMA(&attr, 2);
        /* Create LPUART4 */
        HWIATTR_UART_SET_LOCATION(&attr, IMX_LPUART4_BASE, IMX_LPUART_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPUART4_BASE, 1));
        hwi_off = hwidev_add_uart(IMX_HWI_UART, &attr, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPUART4_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwitag_set_dma(hwi_off, 0, IMX_DMA_REQ_LPUART4_RX_MX8M);
        hwitag_set_dma(hwi_off, 1, IMX_DMA_REQ_LPUART4_TX_MX8M);
    }

    /* Add  LPSPI0 */
    {
        unsigned hwi_off;
        hwiattr_spi_t attr = HWIATTR_SPI_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_spi_clk[0],
                                      .div = 1};
        HWIATTR_SPI_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SPI_SET_NUM_CLK(&attr, 1);
        /* Create SPI0 */
        HWIATTR_SPI_SET_LOCATION(&attr, IMX_LPSPI0_BASE, IMX_LPSPI_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPSPI0_BASE, 1));
        hwi_off = hwibus_add_spi(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPSPI0_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);

        hwi_add_synonym(hwi_off, "spi0");
    }
    /* Add  LPSPI1 */
    {
        unsigned hwi_off;
        hwiattr_spi_t attr = HWIATTR_SPI_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_spi_clk[1],
                                      .div = 1};
        HWIATTR_SPI_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SPI_SET_NUM_CLK(&attr, 1);
        /* Create SPI1 */
        HWIATTR_SPI_SET_LOCATION(&attr, IMX_LPSPI1_BASE, IMX_LPSPI_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPSPI1_BASE, 1));
        hwi_off = hwibus_add_spi(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPSPI1_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwi_add_synonym(hwi_off, "spi1");
    }
    /* Add  LPSPI2 */
    {
        unsigned hwi_off;
        hwiattr_spi_t attr = HWIATTR_SPI_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_spi_clk[2],
                                      .div = 1};
        HWIATTR_SPI_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SPI_SET_NUM_CLK(&attr, 1);
        /* Create SPI2 */
        HWIATTR_SPI_SET_LOCATION(&attr, IMX_LPSPI2_BASE, IMX_LPSPI_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPSPI2_BASE, 1));
        hwi_off = hwibus_add_spi(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPSPI2_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwi_add_synonym(hwi_off, "spi2");
    }
    /* Add  LPSPI3 */
    {
        unsigned hwi_off;
        hwiattr_spi_t attr = HWIATTR_SPI_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_spi_clk[3],
                                      .div = 1};
        HWIATTR_SPI_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SPI_SET_NUM_CLK(&attr, 1);
        /* Create SPI3 */
        HWIATTR_SPI_SET_LOCATION(&attr, IMX_LPSPI3_BASE, IMX_LPSPI_SIZE, 0, (uint16_t)hwi_find_as(IMX_LPSPI3_BASE, 1));
        hwi_off = hwibus_add_spi(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_LPSPI3_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwi_add_synonym(hwi_off, "spi3");
    }

#if defined (IMX_ENET_INIT_ENABLED) && (IMX_ENET_INIT_ENABLED == 1)
    /* Add FEC (ENET0 & ENET1 peripherals) */
    {
#define HWITAG_ON_BOARD_PHY_ADDR 0x000f0000

        unsigned hwi_off;
        hwiattr_enet_t attr = HWIATTR_ENET_T_INITIALIZER;
        HWIATTR_ENET_SET_NUM_IRQ(&attr, 1);

        /* Create fec0 */
        HWIATTR_ENET_SET_LOCATION(&attr, IMX_ENET0_BASE, IMX_ENET0_MEM_SIZE, 0, (uint16_t)hwi_find_as(IMX_ENET0_BASE, 1));
        hwi_off = hwidev_add_enet(IMX_HWI_LEGACY_FEC, &attr, hwi_bus_internal);
        ASSERT(hwi_find_unit(hwi_off) == 0);
        hwitag_set_avail_ivec(hwi_off, 0, IMX_ENET0_IRQ); /* Add ENET0 irq number */
        hwitag_add_nicphyaddr(hwi_off, (HWITAG_ON_BOARD_PHY_ADDR | 0));
        {
            hwi_tag *tag_gpt, *tag_gpt_irq;
            unsigned hwi_off_gpt;

            hwi_off_gpt = hwidev_add("fec0_gpt", 0, hwi_bus_internal);
            ASSERT(hwi_off_gpt != HWI_NULL_OFF);
            if (hwi_off_gpt != HWI_NULL_OFF) {
                tag_gpt = hwi_alloc_tag(HWI_TAG_INFO(location));
                tag_gpt->location.base = IMX_GPT1_BASE;
                tag_gpt->location.len = IMX_GPT_SIZE;
                tag_gpt->location.regshift = 0;
                tag_gpt->location.addrspace = (uint16_t)hwi_find_as(IMX_GPT1_BASE, 1);
                tag_gpt_irq = hwi_alloc_tag(HWI_TAG_INFO(irq));
                tag_gpt_irq->irq.vector = IMX_GPT1_IRQ;
            }
        }

        /* Create fec1 */
        HWIATTR_ENET_SET_LOCATION(&attr, IMX_ENET1_BASE, IMX_ENET1_MEM_SIZE, 0, (uint16_t)hwi_find_as(IMX_ENET1_BASE, 1));
        hwi_off = hwidev_add_enet(IMX_HWI_LEGACY_FEC, &attr, hwi_bus_internal);
        ASSERT(hwi_find_unit(hwi_off) == 1);
        hwitag_set_avail_ivec(hwi_off, 0, IMX_ENET1_IRQ); /* Add ENET1 irq number */
        hwitag_add_location(hwi_off, IMX_ENET0_BASE, IMX_ENET0_MEM_SIZE, 0, 0); /* Add memory address of MDC/MDIO registers associated with the second PHY */
        hwitag_add_nicphyaddr(hwi_off, 1);
        {
            hwi_tag *tag_gpt, *tag_gpt_irq;
            unsigned hwi_off_gpt;

            hwi_off_gpt = hwidev_add("fec0_gpt", 0, hwi_bus_internal);
            ASSERT(hwi_off_gpt != HWI_NULL_OFF);
            if (hwi_off_gpt != HWI_NULL_OFF) {
                tag_gpt = hwi_alloc_tag(HWI_TAG_INFO(location));
                tag_gpt->location.base = IMX_GPT2_BASE;
                tag_gpt->location.len = IMX_GPT_SIZE;
                tag_gpt->location.regshift = 0;
                tag_gpt->location.addrspace = (uint16_t)hwi_find_as(IMX_GPT2_BASE, 1);
                tag_gpt_irq = hwi_alloc_tag(HWI_TAG_INFO(irq));
                tag_gpt_irq->irq.vector = IMX_GPT2_IRQ;
            }
        }
    }
#endif

#if defined (IMX_I2C_INIT_ENABLED) && (IMX_I2C_INIT_ENABLED == 1)
    /* Add  LPI2C */
    {
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_LSIO_I2C0_BASE,      IMX_LPI2C_SIZE, IMX_LSIO_I2C0_IRQ,      startup_data->imx_i2c_clock[0],  1); /* I2C0  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_LSIO_I2C1_BASE,      IMX_LPI2C_SIZE, IMX_LSIO_I2C1_IRQ,      startup_data->imx_i2c_clock[1],  1); /* I2C1  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_LSIO_I2C2_BASE,      IMX_LPI2C_SIZE, IMX_LSIO_I2C2_IRQ,      startup_data->imx_i2c_clock[2],  1); /* I2C2  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_LSIO_I2C3_BASE,      IMX_LPI2C_SIZE, IMX_LSIO_I2C3_IRQ,      startup_data->imx_i2c_clock[3],  1); /* I2C3  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_LSIO_I2C4_BASE,      IMX_LPI2C_SIZE, IMX_LSIO_I2C4_IRQ,      startup_data->imx_i2c_clock[4],  1); /* I2C4  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC0_LVDS_I2C0_BASE,  IMX_LPI2C_SIZE, IMX_DC0_LVDS_I2C0_IRQ,  startup_data->imx_i2c_clock[5],  1); /* I2C5  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC0_LVDS_I2C1_BASE,  IMX_LPI2C_SIZE, IMX_DC0_LVDS_I2C1_IRQ,  startup_data->imx_i2c_clock[6],  1); /* I2C6  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC1_LVDS_I2C0_BASE,  IMX_LPI2C_SIZE, IMX_DC1_LVDS_I2C0_IRQ,  startup_data->imx_i2c_clock[7],  1); /* I2C7  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC1_LVDS_I2C1_BASE,  IMX_LPI2C_SIZE, IMX_DC1_LVDS_I2C1_IRQ,  startup_data->imx_i2c_clock[8],  1); /* I2C8  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_MIPI_CSI0_I2C0_BASE, IMX_LPI2C_SIZE, IMX_MIPI_CSI0_I2C0_IRQ, startup_data->imx_i2c_clock[9],  1); /* I2C9  */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_MIPI_CSI1_I2C0_BASE, IMX_LPI2C_SIZE, IMX_MIPI_CSI1_I2C0_IRQ, startup_data->imx_i2c_clock[10], 1); /* I2C10 */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC0_MIPI_I2C0_BASE,  IMX_LPI2C_SIZE, IMX_DC0_MIPI_I2C0_IRQ,  startup_data->imx_i2c_clock[11], 1); /* I2C11 */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC0_MIPI_I2C1_BASE,  IMX_LPI2C_SIZE, IMX_DC0_MIPI_I2C1_IRQ,  startup_data->imx_i2c_clock[12], 1); /* I2C12 */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC1_MIPI_I2C0_BASE,  IMX_LPI2C_SIZE, IMX_DC1_MIPI_I2C0_IRQ,  startup_data->imx_i2c_clock[13], 1); /* I2C13 */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_DC1_MIPI_I2C1_BASE,  IMX_LPI2C_SIZE, IMX_DC1_MIPI_I2C1_IRQ,  startup_data->imx_i2c_clock[14], 1); /* I2C14 */
        if (startup_data->m40_i2c_en == SC_TRUE) {
            unsigned irq = IMX_M40_I2C0_IRQ;
            /* Disable IRQ in case we cannot use INTMUX */
            if (startup_data->m40_intmux_en != SC_TRUE) {
                irq = 0;
            }
            IMX_HWI_ADD_BUS(i2c, I2C, IMX_M40_I2C0_BASE,       IMX_LPI2C_SIZE, irq,       startup_data->imx_i2c_clock[15], 1); /* I2C15 */
        }
        if (startup_data->m41_i2c_en == SC_TRUE) {
            unsigned irq = IMX_M41_I2C0_IRQ;
            /* Disable IRQ in case we cannot use INTMUX */
            if (startup_data->m41_intmux_en != SC_TRUE) {
                irq = 0;
            }
            IMX_HWI_ADD_BUS(i2c, I2C, IMX_M41_I2C0_BASE,       IMX_LPI2C_SIZE, irq,       startup_data->imx_i2c_clock[16], 1); /* I2C16 */
        }
        /* Temporary remove HDMI I2C because HDMI subsystem is not initialized in the current BSP */
#if 0
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_HDMI_RX_I2C0_BASE,   IMX_LPI2C_SIZE, IMX_HDMI_RX_I2C0_IRQ,   startup_data->imx_i2c_clock[17], 1); /* I2C17 */
        IMX_HWI_ADD_BUS(i2c, I2C, IMX_HDMI_TX_I2C0_BASE,   IMX_LPI2C_SIZE, IMX_HDMI_TX_I2C0_IRQ,   startup_data->imx_i2c_clock[18], 1); /* I2C18 */
#endif
    }
#endif

#if defined (IMX_AUDIO_INIT_ENABLED) && (IMX_AUDIO_INIT_ENABLED == 1)
    /* Add ASRC0 */
    {
        const uint32_t irq = IMX_ASRC0_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_ASRC0_PAIR_A_INPUT,
                                            IMX_DMA_REQ_ASRC0_PAIR_A_OUTPUT,
                                            IMX_DMA_REQ_ASRC0_PAIR_B_INPUT,
                                            IMX_DMA_REQ_ASRC0_PAIR_B_OUTPUT,
                                            IMX_DMA_REQ_ASRC0_PAIR_C_INPUT,
                                            IMX_DMA_REQ_ASRC0_PAIR_C_OUTPUT,
                                          };
        imx_add_common_device(IMX_HWI_ASRC, IMX_ASRC0_BASE, IMX_ASRC_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add ASRC1 */
    {
        const uint32_t irq = IMX_ASRC1_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_ASRC1_PAIR_A_INPUT,
                                            IMX_DMA_REQ_ASRC1_PAIR_A_OUTPUT,
                                            IMX_DMA_REQ_ASRC1_PAIR_B_INPUT,
                                            IMX_DMA_REQ_ASRC1_PAIR_B_OUTPUT,
                                            IMX_DMA_REQ_ASRC1_PAIR_C_INPUT,
                                            IMX_DMA_REQ_ASRC1_PAIR_C_OUTPUT,
                                          };
        imx_add_common_device(IMX_HWI_ASRC, IMX_ASRC1_BASE, IMX_ASRC_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI0 */
    {
        const uint32_t irq = IMX_SAI0_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_SAI0_RX,
                                            IMX_DMA_REQ_SAI0_TX,
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI0_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI1 */
    {
        const uint32_t irq = IMX_SAI1_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_SAI1_RX,
                                            IMX_DMA_REQ_SAI1_TX,
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI1_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI2 */
    {
        const uint32_t irq = IMX_SAI2_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_SAI2_RX,
                                            IMX_DMA_REQ_NONE
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI2_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI3 */
    {
        const uint32_t irq = IMX_SAI3_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_SAI3_RX,
                                            IMX_DMA_REQ_NONE
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI3_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI4 */
    {
        const uint32_t irq = IMX_SAI4_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_HDMI_RX_SAI0_RX_MX8M,
                                            IMX_DMA_REQ_NONE
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI4_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI5 */
    {
        const uint32_t irq = IMX_SAI5_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_NONE,
                                            IMX_DMA_REQ_HDMI_TX_SAI0_TX_MX8M
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI5_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI6 */
    {
        const uint32_t irq = IMX_SAI6_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_SAI6_RX_MX8M,
                                            IMX_DMA_REQ_SAI6_TX_MX8M
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI6_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add SAI7 */
    {
        const uint32_t irq = IMX_SAI7_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_NONE,
                                            IMX_DMA_REQ_SAI7_TX_MX8M
                                          };
        imx_add_common_device(IMX_HWI_SAI, IMX_SAI7_BASE, IMX_SAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add ESAI0 */
    {
        const uint32_t irq = IMX_ESAI0_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_ESAI0_RX,
                                            IMX_DMA_REQ_ESAI0_TX
                                          };
        imx_add_common_device(IMX_HWI_ESAI, IMX_ESAI0_BASE, IMX_ESAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
    /* Add ESAI1 */
    {
        const uint32_t irq = IMX_ESAI1_IRQ;
        imx_edma_request_source_t dma[] = { IMX_DMA_REQ_ESAI1_RX_MX8M,
                                            IMX_DMA_REQ_ESAI1_TX_MX8M
                                          };
        imx_add_common_device(IMX_HWI_ESAI, IMX_ESAI1_BASE, IMX_ESAI_SIZE, &irq, 1, dma,
                              sizeof(dma) / sizeof(imx_edma_request_source_t), NULL, 0);
    }
#endif

    /* Add the WATCHDOG device */
    {
        unsigned hwi_off;
        hwiattr_timer_t attr = HWIATTR_TIMER_T_INITIALIZER;
#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
        const char *const optstr = "smc_call=yes";
#else
        const char *const optstr = NULL;
#endif
        HWIATTR_TIMER_SET_NUM_CLK(&attr, 1);
        HWIATTR_SET_OPTSTR(&attr.common, optstr);
        hwi_off = hwidev_add_timer(IMX_HWI_WDOG, &attr, HWI_NULL_OFF );
        ASSERT(hwi_off != HWI_NULL_OFF);
    }

#if defined (IMX_FLEXCAN_INIT_ENABLED) && (IMX_FLEXCAN_INIT_ENABLED == 1)
    /* Add CAN devices */
    {
        unsigned hwi_off;
        hwiattr_can_t attr = HWIATTR_CAN_T_INITIALIZER;
        HWIATTR_CAN_SET_NUM_IRQ(&attr, 1);
        HWIATTR_CAN_SET_NUM_MEMADDR(&attr, 1);
        if (startup_data->flexcan0_en == SC_TRUE) {
            /* create CAN0 */
            HWIATTR_CAN_SET_LOCATION(&attr, IMX_FLEXCAN0_REG_BASE, IMX_FLEXCAN_REG_SIZE, 0, (uint16_t)hwi_find_as(IMX_FLEXCAN0_REG_BASE, 1));
            hwi_off = imx_hwibus_add_can(hwi_bus_internal, &attr);
            hwitag_add_location(hwi_off, IMX_FLEXCAN0_MEM_BASE, IMX_FLEXCAN_MEM_SIZE, 0, 0);
            ASSERT(hwi_find_unit(hwi_off) == 0);
            hwitag_set_ivec(hwi_off, 0, IMX_FLEXCAN0_IRQ);
        }
        if (startup_data->flexcan1_en == SC_TRUE) {
            /* create CAN1 */
            HWIATTR_CAN_SET_LOCATION(&attr, IMX_FLEXCAN1_REG_BASE, IMX_FLEXCAN_REG_SIZE, 0, (uint16_t)hwi_find_as(IMX_FLEXCAN1_REG_BASE, 1));
            hwi_off = imx_hwibus_add_can(hwi_bus_internal, &attr);
            hwitag_add_location(hwi_off, IMX_FLEXCAN1_MEM_BASE, IMX_FLEXCAN_MEM_SIZE, 0, 0);
            ASSERT(hwi_find_unit(hwi_off) == 1);
            hwitag_set_ivec(hwi_off, 0, IMX_FLEXCAN1_IRQ);
        }
        if (startup_data->flexcan2_en == SC_TRUE) {
            /* create CAN2 */
            HWIATTR_CAN_SET_LOCATION(&attr, IMX_FLEXCAN2_REG_BASE, IMX_FLEXCAN_REG_SIZE, 0, (uint16_t)hwi_find_as(IMX_FLEXCAN2_REG_BASE, 1));
            hwi_off = imx_hwibus_add_can(hwi_bus_internal, &attr);
            hwitag_add_location(hwi_off, IMX_FLEXCAN2_MEM_BASE, IMX_FLEXCAN_MEM_SIZE, 0, 0);
            ASSERT(hwi_find_unit(hwi_off) == 2);
            hwitag_set_ivec(hwi_off, 0, IMX_FLEXCAN2_IRQ);
        }
    }
#endif

#if defined (IMX_USDHC_INIT_ENABLED) && (IMX_USDHC_INIT_ENABLED == 1)
    /* Add  USDHC0 */
    {
        unsigned hwi_off;
        hwiattr_sdio_t attr = HWIATTR_SDIO_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_usdhc_clk[0],
                                      .div = 1};
        HWIATTR_SDIO_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SDIO_SET_NUM_CLK(&attr, 1);
        HWIATTR_SDIO_SET_DLL(&attr, "imx");
        /* Create USDHC0 */
        HWIATTR_SDIO_SET_LOCATION(&attr, IMX_USDHC0_BASE, IMX_USDHC_SIZE, 0, (uint16_t)hwi_find_as(IMX_USDHC0_BASE, 1));
        hwi_off = hwibus_add_sdio(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_USDHC0_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwi_add_synonym(hwi_off, "usdhc0");
    }
    /* Add  USDHC1 */
    {
        unsigned hwi_off;
        hwiattr_sdio_t attr = HWIATTR_SDIO_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_usdhc_clk[1],
                                      .div = 1};
        HWIATTR_SDIO_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SDIO_SET_NUM_CLK(&attr, 1);
        HWIATTR_SDIO_SET_DLL(&attr, "imx");
        /* Create USDHC1 */
        HWIATTR_SDIO_SET_LOCATION(&attr, IMX_USDHC1_BASE, IMX_USDHC_SIZE, 0, (uint16_t)hwi_find_as(IMX_USDHC1_BASE, 1));
        hwi_off = hwibus_add_sdio(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_USDHC1_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwi_add_synonym(hwi_off, "usdhc1");
    }
    /* Add  USDHC2 */
    {
        unsigned hwi_off;
        hwiattr_sdio_t attr = HWIATTR_SDIO_T_INITIALIZER;
        struct hwi_inputclk clksrc = {.prefix = {.size = 0, .name = 0},
                                      .clk = startup_data->imx_usdhc_clk[2],
                                      .div = 1};
        HWIATTR_SDIO_SET_NUM_IRQ(&attr, 1);
        HWIATTR_SDIO_SET_NUM_CLK(&attr, 1);
        HWIATTR_SDIO_SET_DLL(&attr, "imx");
        /* Create USDHC2 */
        HWIATTR_SDIO_SET_LOCATION(&attr, IMX_USDHC2_BASE, IMX_USDHC_SIZE, 0, (uint16_t)hwi_find_as(IMX_USDHC2_BASE, 1));
        hwi_off = hwibus_add_sdio(hwi_bus_internal, &attr);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_set_ivec(hwi_off, 0, IMX_USDHC2_IRQ);
        hwitag_set_inputclk(hwi_off, 0, &clksrc);
        hwi_add_synonym(hwi_off, "usdhc2");
    }
#endif

    /* Add information for SC driver */
    {
        unsigned hwi_off;
        hwiattr_common_t attr = HWIATTR_COMMON_INITIALIZER;
#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
        const paddr_t sc_mu_base = IMX_MU1_BASE;
        const uint32_t sc_mu_vector = IMX_MU1_IRQ;
        const char *const optstr = "smc_call=yes";
#else
        const paddr_t sc_mu_base = IMX_MU0_BASE;
        const uint32_t sc_mu_vector = IMX_MU0_IRQ;
        const char *const optstr = "smc_call=no";
#endif
        HWIATTR_SET_NUM_IRQ(&attr, 1);
        /* Create SC */
        HWIATTR_SET_LOCATION(&attr, sc_mu_base, IMX_MU_SIZE, 0, (uint16_t)hwi_find_as(sc_mu_base, 1));
        hwi_off = hwidev_add("sc", hwi_devclass_NONE, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_add_common(hwi_off, &attr);
        hwitag_add_optstr(hwi_off, optstr);
        hwitag_set_ivec(hwi_off, 0, sc_mu_vector);
    }

#if defined (IMX_DMA_INIT_ENABLED) && (IMX_DMA_INIT_ENABLED == 1)
    {
        /* Add eDMA periphs */
        {
            const uint32_t errata =  IMX_DMA0_ERRATA;
            uint32_t irq[] = { IMX_DMA0_IRQ,
                               IMX_DMA0_ERROR_IRQ,
                             };
            imx_add_common_device(IMX_HWI_DMA, IMX_DMA0_BASE, IMX_DMA_DEVICE_SIZE, irq, 2, (imx_edma_request_source_t *)imx8m_edma0_requests,
                    IMX_DMA0_CH_NUM, &errata, 1);
        }
        {
            const uint32_t errata =  IMX_DMA1_ERRATA;
            uint32_t irq[] = { IMX_DMA1_IRQ,
                               IMX_DMA1_ERROR_IRQ,
                             };
            imx_add_common_device(IMX_HWI_DMA, IMX_DMA1_BASE, IMX_DMA_DEVICE_SIZE, irq, 2, (imx_edma_request_source_t *)imx8m_edma1_requests,
                    IMX_DMA1_CH_NUM, &errata, 1);
        }
        {
            uint32_t errata =  IMX_DMA2_ERRATA;
            const uint32_t irq[] = { IMX_DMA2_IRQ,
                               IMX_DMA2_ERROR_IRQ,
                             };
            /* i.MX8QM A0 has swapped RD and WR attributes for eDMA in Audio subsystem but B0 and later is ok */
            if ((startup_data->chip_type == IMX_CHIP_TYPE_QUAD_MAX) && (startup_data->chip_rev == IMX_CHIP_REV_A)) {
                errata |= IMX_EDMA_ERRATA_SBR_ATTR_SWAP;
            }
            imx_add_common_device(IMX_HWI_DMA, IMX_DMA2_BASE, IMX_DMA_DEVICE_SIZE, irq, 2, (imx_edma_request_source_t *)imx8m_edma2_requests,
                    IMX_DMA2_CH_NUM, &errata, 1);
        }
        {
            uint32_t errata =  IMX_DMA3_ERRATA;
            const uint32_t irq[] = {
                               [0] = IMX_DMA3_IRQ,
                               [1] = IMX_DMA3_ERROR_IRQ,
                             };
            /* i.MX8QM A0 has swapped RD and WR attributes for eDMA in Audio subsystem but B0 and later is ok */
            if ((startup_data->chip_type == IMX_CHIP_TYPE_QUAD_MAX) && (startup_data->chip_rev == IMX_CHIP_REV_A)) {
                errata |= IMX_EDMA_ERRATA_SBR_ATTR_SWAP;
            }
            imx_add_common_device(IMX_HWI_DMA, IMX_DMA3_BASE, IMX_DMA_DEVICE_SIZE, irq, 2, (imx_edma_request_source_t *)imx8m_edma3_requests,
                    IMX_DMA3_CH_NUM, &errata, 1);
        }
    }
#endif
#if IMX_CAAM_INIT_ENABLED
    /* Add information for CAAM driver */
    if (startup_data->caam_jr2_en == SC_TRUE) {
        unsigned hwi_off;
        hwiattr_common_t attr = HWIATTR_COMMON_INITIALIZER;

        HWIATTR_SET_NUM_IRQ(&attr, 1);
        /* Create CAAM */
        HWIATTR_SET_LOCATION(&attr, IMX_CAAM_BASE, IMX_CAAM_SIZE, 2, hwi_find_as(IMX_CAAM_BASE, 1));
        hwi_off = hwidev_add("caam", hwi_devclass_NONE, hwi_bus_internal);
        ASSERT(hwi_off != HWI_NULL_OFF);
        hwitag_add_common(hwi_off, &attr);
        hwitag_set_ivec(hwi_off, 0, IMX_CAAM_JR2_DONE_IRQ);
    }
#endif
    /* Add imx8 board and type and silicon version */
    {
        hwi_tag *tag;
        unsigned off;
        unsigned hwi_off;

        hwi_off = hwidev_add("board", 0, 0);
        ASSERT(hwi_off != HWI_NULL_OFF);
        if (hwi_off != HWI_NULL_OFF) {
            off = add_string(IMX_BOARD_INFO);
            tag = hwi_alloc_tag(HWI_TAG_INFO(hwversion));
            tag->hwversion.hclass = (uint8_t)(startup_data->chip_type); /* hclass = imx chip type */
            tag->hwversion.version = (uint8_t)(startup_data->chip_rev); /* version = imx chip version */
            tag->hwversion.name = (uint16_t)off;
        }
    }

    /* Add RTC devices */
    {
        hwi_add_rtc("mx8sc", 0, 0, 0, 1, -1);
    }

    /* Add ATF status */
    {
        const unsigned hwi_off = hwidev_add("smc_call", 0, HWI_NULL_OFF);
        ASSERT(hwi_off != HWI_NULL_OFF);

#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
        const char *optstr = "smc_call=yes";
#else
        const char *const optstr = "smc_call=no";
#endif
        hwitag_add_optstr (hwi_off, optstr);
    }
    
}

static unsigned imx_hwibus_add_can(const unsigned parent_hwi_off, hwiattr_can_t *attr)
{
    const unsigned hwi_off = hwibus_add(HWI_ITEM_BUS_CAN, parent_hwi_off);
    if ((hwi_off != HWI_NULL_OFF) && (attr != NULL))
    {
        unsigned i;
        hwitag_add_common(hwi_off, &attr->common);
        for (i = 0; i < attr->num_clks; i++) {
            hwitag_add_inputclk(hwi_off, 0, 1);
        }
    }
    return hwi_off;
}
