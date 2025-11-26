/*
 * Copyright (c) 2016, 2023, BlackBerry Limited.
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
 * $
 */

#include <startup.h>
#include "imx_startup.h"
#include <soc/nxp/imx8/common/sci/sci.h>
#include "board.h"
#include "imx_acm_drv.h"
#include <assert.h>

/* Structure encapsulating peripheral initialization */
typedef struct {
    uint32_t           clk;    /* Requested clock */
    sc_rsrc_t          per;    /* Peripheral index */
    sc_pm_power_mode_t pwr;    /* Power mode */
} imx_peripheral_t;

void imx_init_console(imx_startup_data_t * startup_data, struct debug_device * debug_devices);

/**
 * Print error information about unsuccessful power up.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param resource  Resource number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_power_up_fail(const char *const func_name, const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s: %s power up failed. SC status: %s\n", func_name, sc_rsrc2str(resource), sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful clock setup.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param resource  Resource number to print.
 * @param freq      Frequency in Hz to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_set_clock_fail(const char *const func_name, const sc_rsrc_t resource, const uint32_t freq, const sc_err_t sc_status)
{
    kprintf("%s: %s set clock root to %u Hz failed. SC status: %s\n", func_name, sc_rsrc2str(resource), freq,
            sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful read of clock.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param resource  Resource number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_get_clock_fail(const char *const func_name, const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s: %s get clock root frequency failed. SC status: %s\n", func_name, sc_rsrc2str(resource),
            sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful clock enable.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param resource  Resource number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_clock_enable_fail(const char *const func_name, const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s: %s enable of clock root failed. SC status: %s\n", func_name, sc_rsrc2str(resource),
            sc_status2str(sc_status));
}

/**
 * Print error information about unsuccessful clock disable.
 *
 * @param func_name Pointer to a string containing name of function to print.
 * @param resource  Resource number to print.
 * @param sc_status SC status information to print.
 */
static void imx_print_clock_disable_fail(const char *const func_name, const sc_rsrc_t resource, const sc_err_t sc_status)
{
    kprintf("%s: %s disable of clock root failed. SC status: %s\n", func_name, sc_rsrc2str(resource),
            sc_status2str(sc_status));
}

/**
 * Configures peripheral clock settings.
 *
 * @param ipc       IPC handle.
 * @param resource  Resource (peripheral or bus master) to be configured.
 * @param clk       Clock to be configured.
 * @param rate      Optional parameter. When not NULL, sc_pm_set_clock_rate() is called.
 * @param func_name Function name. For debug information.
 *
 * @return          Execution status.
 */
static sc_err_t imx_init_periph_clock(const sc_ipc_t ipc, const sc_rsrc_t resource, const sc_pm_clk_t clk, sc_pm_clock_rate_t *const rate,
                               const char *const func_name)
{
    sc_err_t sc_status = SC_ERR_NONE;
    sc_pm_clock_rate_t val;

    do {
        /* Power up */
        sc_status = sc_pm_set_resource_power_mode(ipc, resource, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(func_name, resource, sc_status);
            break;
        }
        if (rate != NULL) {
            sc_status = sc_pm_clock_enable(ipc, resource, clk, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(func_name, resource, sc_status);
                break;
            }
            /* Set clock */
            sc_status = sc_pm_set_clock_rate(ipc, resource, clk, rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(func_name, resource, *rate, sc_status);
                break;
            }
        }
        sc_status = sc_pm_clock_enable(ipc, resource, clk, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(func_name, resource, sc_status);
            break;
        }
        if (debug_flag > 1) {
            sc_status = sc_pm_get_clock_rate(ipc, resource, clk, &val);
            /* For unavailable clocks return SC_ERR_NONE */
            if (sc_status == SC_ERR_UNAVAILABLE) {
                sc_status = SC_ERR_NONE;
                break;
            }
            if (sc_status != SC_ERR_NONE) {
                imx_print_get_clock_fail(func_name, resource, sc_status);
                break;
            }
            kprintf("%s: %s clock rate get %u Hz\n", func_name, sc_rsrc2str(resource), val);
        }
    } while (0);
    return sc_status;
}

/**
 * Code performed if SCI error occurs
 *
 * @param ipc IPC handle.
 */
static void imx_sci_error_occurred(const sc_ipc_t ipc)
{
    sc_err_t sc_status;
    /* Reset board */
    do {
        sc_status = sc_pm_reset(ipc, SC_PM_RESET_TYPE_BOARD);
    } while (sc_status != SC_ERR_NONE);
    kprintf("%s: sci error occurred. Failed to reset board\n", __func__);
}

/**
 * Initialize console UART clock and startup console/QNX debug driver structure.
 *
 * @param startup_data  Pointer to the startup data.
 * @param debug_devices Pointer to debug console structure.
 */
void imx_init_console(imx_startup_data_t *const startup_data, struct debug_device *const debug_devices)
{
    sc_pm_clock_rate_t rate;
    sc_err_t sc_status;
    /* Power up LPUART0 */
    sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_UART_0, SC_PM_PW_MODE_ON);
    if (sc_status != SC_ERR_NONE) {
        imx_sci_error_occurred(startup_data->ipc);
    }
    /* Disable LPUART0 peripheral clock */
    sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_0, SC_PM_CLK_PER, false, false);
    if (sc_status != SC_ERR_NONE) {
        imx_sci_error_occurred(startup_data->ipc);
    }
    /* Set LPUART0 clock root to 80 MHz */
    rate = 80000000;
    sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_UART_0, SC_PM_CLK_PER, &rate);
    if (sc_status != SC_ERR_NONE) {
        imx_sci_error_occurred(startup_data->ipc);
    }
    startup_data->imx_uart_clock[0] = rate;
    /* Enable LPUART0 peripheral clock  */
    sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_0, SC_PM_CLK_PER, true, false);
    if (sc_status != SC_ERR_NONE) {
        imx_sci_error_occurred(startup_data->ipc);
    }
    /* Set debug_devices->defaults variable in "0x5A060000^0.115200.80000000.16" format */
    ksprintf((char *)debug_devices->defaults[0], "0x%x^0.%d.%d.16", IMX_LPUART0_BASE, 115200U, rate);
}

/**
 * Initialize USB clocks.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_usb_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;

    do {
        /* *********************************  USB_OTG1 ***************************** */
        /* Power up USB_OTG1 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_USB_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_USB_0, sc_status);
            break;
        }
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_USB_0_PHY, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_USB_0_PHY, sc_status);
            break;
        }
        /* *********************************  USB3_OTG2 ***************************** */
        /* Power up USB_OTG2 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_USB_2, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_USB_2, sc_status);
            break;
        }
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_USB_2_PHY, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_USB_2_PHY, sc_status);
            break;
        }
        /* Enable USB_OTG2 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_USB_2, SC_PM_CLK_MISC, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_USB_2, sc_status);
            break;
        }
        /* Enable USB_OTG2 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_USB_2, SC_PM_CLK_MST_BUS , true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_USB_2, sc_status);
            break;
        }
        /* Enable USB_OTG2 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_USB_2, SC_PM_CLK_PER , true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_USB_2, sc_status);
            break;
        }
        return 0;
    } while (0);
    return -1;
}

/**
 * Initialize ENET clock.
 *
 * @param startup_data  Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_enet_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    sc_pm_clock_rate_t rate;
    sc_rsrc_t instance[2] = {SC_R_ENET_0, SC_R_ENET_1};
    int index;

    do {
        for (index = 0; index < sizeof(instance) / sizeof(instance[0]); index++) {
            /* Power up ENET */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, instance[index], SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, instance[index], sc_status);
            }

            /* Disable ENET clock roots */
            sc_status = sc_pm_clock_enable(startup_data->ipc, instance[index], SC_PM_CLK_MISC0, false, false);   /* 0 */
            sc_status |= sc_pm_clock_enable(startup_data->ipc, instance[index], SC_PM_CLK_PER, false, false);    /* 2 */
            sc_status |= sc_pm_clock_enable(startup_data->ipc, instance[index], SC_PM_CLK_BYPASS, false, false); /* 4 */

            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, instance[index], sc_status);
                break;
            }

            /* Set ENET clock root to 250 MHz */
            rate = 250000000U;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, instance[index], SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, instance[index], rate, sc_status);
                break;
            }

            /* Set 25M Time clock root to 25 MHz */
            rate = 25000000U;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, instance[index], SC_PM_CLK_BYPASS, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, instance[index], rate, sc_status);
                break;
            }
            /* Set clock divider to reach 125MHz clock. 250MHz / 2 = 125MHz */
            sc_status = sc_misc_set_control(startup_data->ipc,instance[index], SC_C_CLKDIV, 1U);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, instance[index], rate, sc_status);
                break;
            }

            /* Enable ENET clock root */
            sc_status = sc_pm_clock_enable(startup_data->ipc, instance[index], SC_PM_CLK_MISC0, true, true);
            sc_status |= sc_pm_clock_enable(startup_data->ipc, instance[index], SC_PM_CLK_PER, true, true);
            sc_status |= sc_pm_clock_enable(startup_data->ipc, instance[index], SC_PM_CLK_BYPASS, true, true);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, instance[index], sc_status);
                break;
            }
        }
        return 0;
    } while (0);
    return -1;
}

/**
 * Initialize GPIO clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_gpio_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    sc_rsrc_t index;

    for (index = SC_R_GPIO_0; index <= SC_R_GPIO_7; index++) {
        /* Power up all GPIO[0-7] devices */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, index, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, index, sc_status);
            return -1;
        }
    }
    return 0;
}

/**
 * Initialize GPT clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_gpt_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    sc_pm_clock_rate_t rate;

    do {
        /* Power up GPT1 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_GPT_1, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_GPT_1, sc_status);
            break;
        }
        /* Set GPT1 clock root */
        rate = 24000000U;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_GPT_1, SC_PM_CLK_PER, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_GPT_1, rate, sc_status);
            break;
        }
        /* Enable GPT1 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_GPT_1, SC_PM_CLK_PER, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_GPT_1, sc_status);
            break;
        }
        return 0;
    } while (0);
    return -1;
}

/**
 * Initialize I2C clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_i2c_clock(imx_startup_data_t * startup_data)
{
    uint32_t i;
    sc_err_t sc_status;
    typedef struct {
        sc_rsrc_t rsrc;
        uint8_t  index;
    } imx_i2c_clk_t;
    imx_i2c_clk_t clks[] = {
        {.rsrc = SC_R_I2C_0,        .index = 0},
        {.rsrc = SC_R_I2C_1,        .index = 1},
        {.rsrc = SC_R_I2C_2,        .index = 2},
        {.rsrc = SC_R_I2C_3,        .index = 3},
        {.rsrc = SC_R_I2C_4,        .index = 4},
        {.rsrc = SC_R_LVDS_0_I2C_0, .index = 5},
        {.rsrc = SC_R_LVDS_0_I2C_0, .index = 6},
        {.rsrc = SC_R_LVDS_1_I2C_0, .index = 7},
        {.rsrc = SC_R_LVDS_1_I2C_0, .index = 8},
        {.rsrc = SC_R_CSI_0_I2C_0,  .index = 9},
        {.rsrc = SC_R_CSI_1_I2C_0,  .index = 10},
        {.rsrc = SC_R_MIPI_0_I2C_0, .index = 11},
        {.rsrc = SC_R_MIPI_0_I2C_1, .index = 12},
        {.rsrc = SC_R_MIPI_1_I2C_0, .index = 13},
        {.rsrc = SC_R_MIPI_1_I2C_1, .index = 14},
        {.rsrc = SC_R_M4_0_I2C,     .index = 15},
        {.rsrc = SC_R_M4_1_I2C,     .index = 16}
    };

    /* Currently just enable I2C clocks with default clock frequency */
    for (i = 0; i < (sizeof(clks) / sizeof(imx_i2c_clk_t)); i++) {
        if ((clks[i].rsrc == SC_R_M4_0_I2C) && (startup_data->m40_i2c_en == SC_FALSE)) {
            continue;
        }
        if ((clks[i].rsrc == SC_R_M4_1_I2C) && (startup_data->m41_i2c_en == SC_FALSE)) {
            continue;
        }
        if (imx_init_periph_clock(startup_data->ipc, clks[i].rsrc, SC_PM_CLK_PER, NULL, __func__) != SC_ERR_NONE) {
            return -1;
        }
        /* Save clock source frequency for HWI table */
        if ((sizeof(startup_data->imx_i2c_clock)/sizeof(uint32_t)) == i) {
            /* Array out of bounds */
            kprintf("%s array out of bounds\n", __func__);
            return -1;
        }
        sc_status = sc_pm_get_clock_rate(startup_data->ipc, clks[i].rsrc, SC_PM_CLK_PER, &startup_data->imx_i2c_clock[clks[i].index]);
        if (sc_status != SC_ERR_NONE) {
            imx_print_get_clock_fail(__func__, clks[i].rsrc, sc_status);
            return -1;
        }
    }
    return 0;
}

/**
 * Initialize LPSPI clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_lpspi_clock(imx_startup_data_t * startup_data)
{
    sc_rsrc_t i;
    sc_pm_clock_rate_t rate;

    /* Power up lpspi0 - 3 */
    for (i = SC_R_SPI_0; i <= SC_R_SPI_3 ; i++) {
        rate = 160000000U;
        if (startup_data->chip_rev == IMX_CHIP_REV_A) {
            /* 120 MHz is used only for revA since revB has different PLL value of clock source. */
            rate = 120000000U;
        }
        if (imx_init_periph_clock(startup_data->ipc, i, SC_PM_CLK_PER, &rate, __func__) != SC_ERR_NONE) {
            return -1;
        }
        startup_data->imx_spi_clk[i - SC_R_SPI_0] = rate;
    }
    return 0;
}

/**
 * Initialize FLEXSPI clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_flexspi_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    sc_pm_clock_rate_t rate;
    do {
        if (startup_data->flexspi0_en == SC_TRUE) {
            /* Power up FlexSPI0 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_FSPI_0, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_FSPI_0, sc_status);
                break;
            }
            /* Set FlexSPI0 clock root to 166 MHz */
            rate = 166000000U;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_FSPI_0, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, SC_R_FSPI_0, rate, sc_status);
                break;
            }
            /* Enable FlexSPI0 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_FSPI_0, SC_PM_CLK_PER, true, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, SC_R_FSPI_0, sc_status);
                break;
            }
        }
        return 0;
    } while (0);
    return -1;
}

#if defined (IMX_USDHC_INIT_ENABLED) && (IMX_USDHC_INIT_ENABLED == 1)
/**
 * Initialize USDHC clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_usdhc_clock(imx_startup_data_t * startup_data)
{
    sc_err_t            sc_status;
    sc_pm_clock_rate_t  rate;
    uint32_t            index;
    imx_peripheral_t periphs[] = {
        {.per = SC_R_SDHC_0, .clk = 400000000, .pwr = SC_PM_PW_MODE_ON},   /* EMMC on CPU board */
        {.per = SC_R_SDHC_1, .clk = 200000000, .pwr = SC_PM_PW_MODE_ON},   /* SD on CPU board */
        {.per = SC_R_SDHC_2, .clk = 200000000, .pwr = SC_PM_PW_MODE_ON},   /* SD on base board  */
    };

    /* Enable power for USDHC2 on baseboard. This functionality
     * is mapped into SC_R_BOARD_R3 SCFW resource. */
    sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_BOARD_R3, SC_PM_PW_MODE_ON);
    if (sc_status != SC_ERR_NONE) {
        imx_print_power_up_fail(__func__, SC_R_BOARD_R3, sc_status);
        return -1;
    }

    /* Power up usdhc0 - 2 */
    for (index = 0; index < (sizeof(periphs) / sizeof(imx_peripheral_t)); index++) {
        /* Power up uSDHCx */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, periphs[index].per, periphs[index].pwr);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, periphs[index].per, sc_status);
            return -1;
        }
        if (periphs[index].pwr == SC_PM_PW_MODE_ON) {
            /* Disable uSDHCx peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, periphs[index].per, SC_PM_CLK_PER, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, periphs[index].per, sc_status);
                return -1;
            }
            if (startup_data->chip_rev == IMX_CHIP_REV_A) {
                /*
                 * IMX8QM USDHC_CLK_ROOT default source from DPLL, but this DPLL
                 * is not stable, will cause usdhc data transfer crc error.
                 * Let USDHC_CLK_ROOT source from AVPLL. Due to
                 * AVPLL is fixed to 1000MHz, so here config USDHC1_CLK_ROOT to 333MHz,
                 * USDHC2_CLK_ROOT to 200MHz, make eMMC HS400/HS400ES work at 166MHz, and SD
                 * SDR104 work at 200MHz. Not needed for B.0.
                 */
                sc_status = sc_pm_set_clock_parent(startup_data->ipc, periphs[index].per, SC_PM_CLK_PER, SC_PM_PARENT_PLL1);
                if (sc_status != SC_ERR_NONE) {
                    imx_print_set_clock_fail(__func__, periphs[index].per, SC_PM_PARENT_PLL1, sc_status);
                    return -1;
                }
            }
            /* Set uSDHCx clock root */
            rate = periphs[index].clk;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, periphs[index].per, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, periphs[index].per, rate, sc_status);
                return -1;
            }
            /* uSDHCx peripheral clock */
            startup_data->imx_usdhc_clk[index] = rate;
            /* Enable uSDHCx peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, periphs[index].per, SC_PM_CLK_PER, true, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, periphs[index].per, sc_status);
                return -1;
            }
        }
    }
    return 0;
}
#endif

#if defined (IMX_SATA_INIT_ENABLED) && (IMX_SATA_INIT_ENABLED == 1)
/**
 * Initialize SATA clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_sata_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    do {
        /* Power up SATA */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_SATA_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_SATA_0, sc_status);
            break;
        }
        return 0;
    } while (0);
    return -1;
}
#endif

#if IMX_CAAM_INIT_ENABLED
/**
 * Initialize CAAM clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
// Remove or move - doublecheck with author
static int32_t imx_init_caam_clock(imx_startup_data_t * startup_data)
{
    sc_err_t sc_status;
    do {
        /* Power up CAAM_JR2 */
        if (startup_data->caam_jr2_en == SC_TRUE) {
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAAM_JR2, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAAM_JR2, sc_status);
                break;
            }
            /* Power up CAAM_JR2_OUT */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAAM_JR2_OUT, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAAM_JR2_OUT, sc_status);
                break;
            }
        }
        if (startup_data->caam_jr3_en == SC_TRUE) {
            /* Power up CAAM_JR3 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAAM_JR3, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAAM_JR3, sc_status);
                break;
            }
            /* Power up CAAM_JR3_OUT */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAAM_JR3_OUT, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAAM_JR3_OUT, sc_status);
                break;
            }
        }
        return 0;
    } while (0);
    return -1;
}

/**
 * Initialize SECO MUs clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_seco_mu_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    do {
        if (startup_data->seco_mu2_en == SC_TRUE) {
            /* Power up SECO_MU_2 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_SECO_MU_2, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_SECO_MU_2, sc_status);
                break;
            }
        }
        if (startup_data->seco_mu3_en == SC_TRUE) {
            /* Power up SECO_MU_3 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_SECO_MU_3, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_SECO_MU_3, sc_status);
                break;
            }
        }
        if (startup_data->seco_mu4_en == SC_TRUE) {
            /* Power up SECO_MU_4 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_SECO_MU_4, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_SECO_MU_4, sc_status);
                break;
            }
        }
        return 0;
    } while (0);
    return -1;
}
#endif
/**
 * Power down HDMI.
 *
 * @param ipc SCFW file descriptor.
 *
 * @return Execution status.
 */
static inline int32_t imx_power_down_hdmi(sc_ipc_t ipc)
{
    sc_err_t sc_status;
    sc_pm_power_mode_t mode;

    sc_status = sc_pm_get_resource_power_mode(ipc, SC_R_HDMI, &mode);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): SC_R_HDMI get power mode failed. SC status: %s\n",
            __func__, sc_status2str(sc_status));
        return -1;
    }

    if (mode == SC_PM_PW_MODE_ON) {
        sc_status |= sc_pm_set_resource_power_mode(ipc, SC_R_HDMI_PLL_0, SC_PM_PW_MODE_OFF);
        sc_status |= sc_pm_set_resource_power_mode(ipc, SC_R_HDMI_PLL_1, SC_PM_PW_MODE_OFF);
        sc_status |= sc_pm_set_resource_power_mode(ipc, SC_R_HDMI_I2C_0, SC_PM_PW_MODE_OFF);
        sc_status |= sc_pm_set_resource_power_mode(ipc, SC_R_HDMI_I2S, SC_PM_PW_MODE_OFF);
        sc_status |= sc_pm_set_resource_power_mode(ipc, SC_R_HDMI, SC_PM_PW_MODE_OFF);
    }

    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): SC_R_HDMI power down failed. SC status: %s\n",
            __func__, sc_status2str(sc_status));
        return -1;
    }

    return 0;
}

/**
 * Power down LVDS.
 *
 * @param ipc SCFW file descriptor.
 * @param lvds_res LVDS resource id.
 *
 * @return Execution status.
 */
static inline int32_t imx_power_down_lvds(sc_ipc_t ipc, sc_rsrc_t lvds_res)
{
    sc_err_t sc_status;
    sc_pm_power_mode_t mode;

    assert (lvds_res == SC_R_LVDS_0 || lvds_res == SC_R_LVDS_1);

    sc_status = sc_pm_get_resource_power_mode(ipc, lvds_res, &mode);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): %s get power mode failed. SC status: %s\n",
            __func__, sc_rsrc2str(lvds_res), sc_status2str(sc_status));
        return -1;
    }

    if (mode == SC_PM_PW_MODE_ON) {
        sc_status = sc_pm_set_resource_power_mode(ipc, lvds_res, SC_PM_PW_MODE_OFF);
    }

    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): %s power down failed. SC status: %s\n",
            __func__, sc_rsrc2str(lvds_res), sc_status2str(sc_status));
        return -1;
    }

    return 0;
}

/**
 * Power down MIPI.
 *
 * @param ipc SCFW file descriptor.
 * @param lvds_res MIPI resource id.
 *
 * @return Execution status.
 */
static inline int32_t imx_power_down_mipi(sc_ipc_t ipc, sc_rsrc_t mipi_res)
{
    sc_err_t sc_status;
    sc_pm_power_mode_t mode;

    assert (mipi_res == SC_R_MIPI_0 || mipi_res == SC_R_MIPI_1);

    sc_status = sc_pm_get_resource_power_mode(ipc, mipi_res, &mode);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): %s get power mode failed. SC status: %s\n",
            __func__, sc_rsrc2str(mipi_res), sc_status2str(sc_status));
        return -1;
    }

    if (mode == SC_PM_PW_MODE_ON) {
        sc_status |= sc_pm_set_resource_power_mode(ipc, mipi_res, SC_PM_PW_MODE_OFF);
    }

    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): %s power down failed. SC status: %s\n",
            __func__, sc_rsrc2str(mipi_res), sc_status2str(sc_status));
        return -1;
    }

    return 0;
}

/**
 * Power down DPU.
 *
 * @param ipc SCFW file descriptor.
 * @param dpu_res DPU resource id.
 *
 * @return Execution status.
 */
static inline int32_t imx_power_down_dpu(sc_ipc_t ipc, sc_rsrc_t dpu_res)
{
    sc_err_t sc_status;
    sc_pm_power_mode_t mode;
    sc_rsrc_t pll0, pll1;

    assert (dpu_res == SC_R_DC_0 || dpu_res == SC_R_DC_1);

    if (dpu_res == SC_R_DC_0) {
        pll0 = SC_R_DC_0_PLL_0;
        pll1 = SC_R_DC_0_PLL_1;
    } else {
        pll0 = SC_R_DC_1_PLL_0;
        pll1 = SC_R_DC_1_PLL_1;
    }

    sc_status = sc_pm_get_resource_power_mode(ipc, dpu_res, &mode);
    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): %s get power mode failed. SC status: %s\n",
            __func__, sc_rsrc2str(dpu_res), sc_status2str(sc_status));
        return -1;
    }

    if (mode == SC_PM_PW_MODE_ON) {
        sc_status |= sc_pm_set_resource_power_mode(ipc, pll0, SC_PM_PW_MODE_OFF);
        sc_status |= sc_pm_set_resource_power_mode(ipc, pll1, SC_PM_PW_MODE_OFF);
        sc_status |= sc_pm_set_resource_power_mode(ipc, dpu_res, SC_PM_PW_MODE_OFF);
    }

    if (sc_status != SC_ERR_NONE) {
        kprintf("%s(): %s power down failed. SC status: %s\n",
            __func__, sc_rsrc2str(dpu_res), sc_status2str(sc_status));
        return -1;
    }

    return 0;
}

/**
 * Power down DC.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_power_down_dc(imx_startup_data_t * startup_data)
{
    int32_t ret = 0;
    assert (startup_data);

    ret |= imx_power_down_hdmi(startup_data->ipc);
    ret |= imx_power_down_lvds(startup_data->ipc, SC_R_LVDS_0);
    ret |= imx_power_down_lvds(startup_data->ipc, SC_R_LVDS_1);
    ret |= imx_power_down_mipi(startup_data->ipc, SC_R_MIPI_0);
    ret |= imx_power_down_mipi(startup_data->ipc, SC_R_MIPI_1);
    ret |= imx_power_down_dpu(startup_data->ipc, SC_R_DC_0);
    ret |= imx_power_down_dpu(startup_data->ipc, SC_R_DC_1);

    return ret;
}

/**
 * Initialize DC clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return    Execution status.
 */
static int32_t imx_init_dc_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;

    do {
        /* Power up display controllers, so the I2C belonging to the DCs can be configured */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_DC_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_DC_0, sc_status);
            break;
        }
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_DC_1, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_DC_1, sc_status);
            break;
        }
        /* Power up LVDS, so the I2C belonging to the LVDS can be configured */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_LVDS_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_LVDS_0, sc_status);
            break;
        }
        /* Power up LVDS, so the I2C belonging to the LVDS can be configured */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_LVDS_1, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_LVDS_1, sc_status);
            break;
        }
        /* Power up MIPI, so the I2C belonging to the MIPI can be configured */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_MIPI_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_MIPI_0, sc_status);
            break;
        }
        /* Power up MIPI, so the I2C belonging to the MIPI can be configured */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_MIPI_1, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_MIPI_1, sc_status);
            break;
        }

        return 0;
    } while (0);
    return -1;
}

#if defined (IMX_AUDIO_INIT_ENABLED) && (IMX_AUDIO_INIT_ENABLED == 1)
/**
 * Initialize Audio clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_audio_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    uint32_t i;
    sc_pm_clock_rate_t rate;
    /* Power on all peripherals so ACM registers will be accessible
     * by acm-imx driver. Otherwise bus error may occur.
     */
    sc_rsrc_t pm_en[] = {
                            SC_R_MCLK_OUT_0,
                            SC_R_MCLK_OUT_1,
                            SC_R_AUDIO_CLK_0,
                            SC_R_AUDIO_CLK_1,
                            SC_R_SAI_0,
                            SC_R_SAI_1,
                            SC_R_SAI_2,
                            SC_R_SAI_3,
                            SC_R_SAI_4,
                            SC_R_SAI_5,
                            SC_R_SAI_6,
                            SC_R_SAI_7,
                            SC_R_ESAI_0,
                            SC_R_ESAI_1,
                            SC_R_ASRC_0,
                            SC_R_ASRC_1,
                            SC_R_GPT_5,
                            SC_R_GPT_6,
                            SC_R_GPT_7,
                            SC_R_GPT_8,
                            SC_R_GPT_9,
                            SC_R_GPT_10,
                            SC_R_SPDIF_0,
                            SC_R_SPDIF_1,
                            SC_R_MQS_0
                        };
    do {
        /* Power up Audio PLL0 and configure for sample rates 48, 96, 192 kHz */
        rate =  786432000U;
        if (imx_init_periph_clock(startup_data->ipc, SC_R_AUDIO_PLL_0, SC_PM_CLK_PLL, &rate, __func__) != SC_ERR_NONE) {
            break;
        }
        /* Configure AUD_PLL_DIV_CLK0 to 24.576 MHz */
        rate =  24576000U;
        if (imx_init_periph_clock(startup_data->ipc, SC_R_AUDIO_PLL_0, SC_PM_CLK_MISC0, &rate, __func__) != SC_ERR_NONE) {
            break;
        }
        /* Configure AUD_PLL_DIV_CLK2 to 24.576 MHz, this clock is mainly used for MCLK Out pins */
        rate =  24576000U;
        if (imx_init_periph_clock(startup_data->ipc, SC_R_AUDIO_PLL_0, SC_PM_CLK_MISC1, &rate, __func__) != SC_ERR_NONE) {
            break;
        }
        /* Power up Audio PLL1 and configure for sample rates 44.1, 88.2, 176.4 kHz */
        rate =  812851200U;
        if (imx_init_periph_clock(startup_data->ipc, SC_R_AUDIO_PLL_1, SC_PM_CLK_PLL, &rate, __func__) != SC_ERR_NONE) {
            break;
        }
        /* Configure AUD_PLL_DIV_CLK1 to 22.5792 MHz */
        rate = 22579200U;
        if (imx_init_periph_clock(startup_data->ipc, SC_R_AUDIO_PLL_1, SC_PM_CLK_MISC0, &rate, __func__) != SC_ERR_NONE) {
            break;
        }
        /* Configure AUD_PLL_DIV_CLK3 to 22.5792 MHz, this clock is mainly used for MCLK Out pins */
        rate = 22579200U;
        if (imx_init_periph_clock(startup_data->ipc, SC_R_AUDIO_PLL_1, SC_PM_CLK_MISC1, &rate, __func__) != SC_ERR_NONE) {
            break;
        }

        for (i = 0; i < (sizeof(pm_en) / sizeof(sc_rsrc_t)); i++) {
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, pm_en[i], SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, pm_en[i], sc_status);
                return -1;
            }
        }
        /* Configures AUD_MUX0  */
        imx_acm_set_aud_mux(0, aud_mux_aud_pll_div_clk2);
        imx_acm_set_aud_mux(1, aud_mux_aud_pll_div_clk2);
        /* Configures SAI to AUD_PLL_DIV_CLK0 */
        imx_acm_set_sai_mux(0, sai_mux_aud_pll_div_clk0);
        imx_acm_set_sai_mux(1, sai_mux_aud_pll_div_clk0);
        imx_acm_set_sai_mux(2, sai_mux_aud_pll_div_clk0);
        imx_acm_set_sai_mux(3, sai_mux_aud_pll_div_clk0);

        return 0;
    } while (0);
    return -1;
}
#endif

#if defined (IMX_FLEXCAN_INIT_ENABLED) && (IMX_FLEXCAN_INIT_ENABLED == 1)
/**
 * Initialize FlexCAN clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_flexcan_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t           sc_status;
    sc_pm_clock_rate_t rate;

    do {
        if (startup_data->flexcan0_en == SC_TRUE) {
            /* ********************************* FLEXCAN0 ********************************* */
            /* Power up FLEXCAN0 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAN_0, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAN_0, sc_status);
                break;
            }
            /* Disable FLEXCAN0 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CAN_0, SC_PM_CLK_PER, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, SC_R_CAN_0, sc_status);
                break;
            }
            /* Set FLEXCAN0 clock root to 80 MHz */
            rate = 80000000U;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CAN_0, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, SC_R_CAN_0, rate, sc_status);
                break;
            }
            /* Enable FLEXCAN0 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CAN_0, SC_PM_CLK_PER, true, true);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, SC_R_CAN_0, sc_status);
                break;
            }
        }
        if (startup_data->flexcan1_en == SC_TRUE) {
            /* ********************************* FLEXCAN1 ********************************* */
            /* Power up FLEXCAN1 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAN_1, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAN_1, sc_status);
                break;
            }
            /* Disable FLEXCAN1 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CAN_1, SC_PM_CLK_PER, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, SC_R_CAN_1, sc_status);
                break;
            }
            /* Set FLEXCAN1 clock root to 80 MHz */
            rate = 80000000U;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CAN_1, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, SC_R_CAN_1, rate, sc_status);
                break;
            }
            /* Enable FLEXCAN1 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CAN_1, SC_PM_CLK_PER, true, true);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, SC_R_CAN_1, sc_status);
                break;
            }
        }
        if (startup_data->flexcan2_en == SC_TRUE) {
            /* ********************************* FLEXCAN2 ********************************* */
            /* Power up FLEXCAN2 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CAN_2, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_CAN_2, sc_status);
                break;
            }
            /* Disable FLEXCAN2 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CAN_2, SC_PM_CLK_PER, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, SC_R_CAN_2, sc_status);
                break;
            }
            /* Set FLEXCAN2 clock root to 80 MHz */
            rate = 80000000U;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CAN_2, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, SC_R_CAN_2, rate, sc_status);
                break;
            }
            /* Enable FLEXCAN2 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CAN_2, SC_PM_CLK_PER, true, true);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, SC_R_CAN_2, sc_status);
                break;
            }
        }
        return 0;
    } while (0);
    return -1;
}
#endif

/**
 * Initialize LPUART clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_lpuart_clock(imx_startup_data_t * startup_data)
{
    sc_err_t           sc_status;
    sc_pm_clock_rate_t rate;

    do {
        /* LPUART0 initialized in imx_init_console() function */
#if 0
        /* ********************************* LPUART0 ********************************* */
        /* Power up LPUART0 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_UART_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_UART_0, sc_status);
        }
        /* Disable LPUART0 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_0, SC_PM_CLK_PER, false, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_disable_fail(__func__, SC_R_UART_0, sc_status);
        }
        /* Set LPUART0 clock root to 80 MHz */
        rate = 80000000;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_UART_0, SC_PM_CLK_PER, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_UART_0, rate, sc_status);
        }
        /* Enable LPUART0 peripheral clock  */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_0, SC_PM_CLK_PER, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_UART_0, sc_status);
        }
        /* LPUART0 peripheral clocks for HWI table */
        startup_data->imx_uart_clock[0] = rate;
#endif
        /* ********************************* LPUART1 ********************************* */
        /* Power up LPUART1 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_UART_1, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_UART_1, sc_status);
        }
        /* Disable LPUART1 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_1, SC_PM_CLK_PER, false, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_disable_fail(__func__, SC_R_UART_1, sc_status);
        }
        /* Set LPUART1 clock root to 80 MHz */
        rate = 80000000;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_UART_1, SC_PM_CLK_PER, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_UART_1, rate, sc_status);
        }
        /* Enable LPUART1 peripheral clock  */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_1, SC_PM_CLK_PER, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_UART_1, sc_status);
        }
        /* LPUART1 peripheral clocks for HWI table */
        startup_data->imx_uart_clock[1] = rate;
        /* UART2 is not owned by Cortex-A partition */
        if (startup_data->uart2_en == SC_TRUE) {
            /* ********************************* LPUART2 ********************************* */
            /* Power up LPUART2 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_UART_2, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_UART_2, sc_status);
            }
            /* Disable LPUART2 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_2, SC_PM_CLK_PER, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, SC_R_UART_2, sc_status);
            }
            /* Set LPUART2 clock root to 80 MHz */
            rate = 80000000;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_UART_2, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, SC_R_UART_2, rate, sc_status);
            }
            /* Enable LPUART2 peripheral clock  */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_2, SC_PM_CLK_PER, true, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, SC_R_UART_2, sc_status);
            }
            /* LPUART2 peripheral clocks for HWI table */
            startup_data->imx_uart_clock[2] = rate;
        }
        /* UART3 pins are not owned by Cortex-A partition */
#if 0
        /* ********************************* LPUART3 ********************************* */
        /* Power up LPUART3 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_UART_3, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_UART_3, sc_status);
        }
        /* Disable LPUART3 peripheral clock */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_3, SC_PM_CLK_PER, false, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_disable_fail(__func__, SC_R_UART_3, sc_status);
        }
        /* Set LPUART3 clock root to 80 MHz */
        rate = 80000000;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_UART_3, SC_PM_CLK_PER, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_UART_3, rate, sc_status);
        }
        /* Enable LPUART3 peripheral clock  */
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_3, SC_PM_CLK_PER, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_UART_3, sc_status);
        }
        /* LPUART3 peripheral clocks for HWI table */
        startup_data->imx_uart_clock[3] = rate;
#endif
        if (startup_data->uart4_en == SC_TRUE) {
            /* ********************************* LPUART4 ********************************* */
            /* Power up LPUART4 */
            sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_UART_4, SC_PM_PW_MODE_ON);
            if (sc_status != SC_ERR_NONE) {
                imx_print_power_up_fail(__func__, SC_R_UART_4, sc_status);
            }
            /* Disable LPUART4 peripheral clock */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_4, SC_PM_CLK_PER, false, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_disable_fail(__func__, SC_R_UART_4, sc_status);
            }
            /* Set LPUART4 clock root to 80 MHz */
            rate = 80000000;
            sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_UART_4, SC_PM_CLK_PER, &rate);
            if (sc_status != SC_ERR_NONE) {
                imx_print_set_clock_fail(__func__, SC_R_UART_4, rate, sc_status);
            }
            /* Enable LPUART4 peripheral clock  */
            sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_UART_4, SC_PM_CLK_PER, true, false);
            if (sc_status != SC_ERR_NONE) {
                imx_print_clock_enable_fail(__func__, SC_R_UART_4, sc_status);
            }
            /* LPUART4 peripheral clocks for HWI table */
            startup_data->imx_uart_clock[4] = rate;
        }
        return 0;
    } while (0);
    return -1;
}

#if defined (IMX_PCIE_INIT_ENABLED) && (IMX_PCIE_INIT_ENABLED == 1)
/**
 * Initialize PCI express clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_pcie_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;

    do {
        /* ********************************* PCIe A ********************************* */
        /* Power up PCIe (HSIO) SERDES 0 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_SERDES_0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_SERDES_0, sc_status);
            break;
        }
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_PCIE_A, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_PCIE_A, sc_status);
            break;
        }
        /* ********************************* PCIe B ********************************* */
        /* Power up PCIe (HSIO) SERDES 1 */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_SERDES_1, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_SERDES_1, sc_status);
            break;
        }
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_PCIE_B, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_PCIE_B, sc_status);
            break;
        }
        /* Power up PCIe (HSIO) GPIO */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_HSIO_GPIO, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_HSIO_GPIO, sc_status);
            break;
        }
        return 0;
    } while (0);
    return -1;
}
#endif

/**
 * Initialize GPU clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_gpu_clock(imx_startup_data_t *const startup_data)
{
    sc_err_t sc_status;
    sc_pm_clock_rate_t rate;

    do {
        /* ***************************** GPU0 and GPU1 ****************************** */
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_GPU_0_PID0, sc_status);
            break;
        }
        rate = (startup_data->imx8qp_type) ? 625000000U : 800000000U;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_CLK_PER, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_GPU_0_PID0, rate, sc_status);
            break;
        }

        rate = (startup_data->imx8qp_type) ? 625000000U : 1000000000U;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_CLK_MISC, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_GPU_0_PID0, rate, sc_status);
            break;
        }

        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_CLK_MISC, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_GPU_0_PID0, sc_status);
            break;
        }
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_GPU_0_PID0, SC_PM_CLK_PER, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_GPU_0_PID0, sc_status);
            break;
        }

#ifndef GPU_SINGLE_MODE
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, SC_R_GPU_1_PID0, sc_status);
            break;
        }

        rate = (startup_data->imx8qp_type) ? 625000000U : 800000000U;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_CLK_PER, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_GPU_1_PID0, rate, sc_status);
            break;
        }

        rate = (startup_data->imx8qp_type) ? 625000000U : 1000000000U;
        sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_CLK_MISC, &rate);
        if (sc_status != SC_ERR_NONE) {
            imx_print_set_clock_fail(__func__, SC_R_GPU_1_PID0, rate, sc_status);
            break;
        }

        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_CLK_MISC, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_GPU_1_PID0, sc_status);
            break;
        }
        sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_GPU_1_PID0, SC_PM_CLK_PER, true, false);
        if (sc_status != SC_ERR_NONE) {
            imx_print_clock_enable_fail(__func__, SC_R_GPU_1_PID0, sc_status);
            break;
        }
#endif

#ifdef GPU_SINGLE_MODE
        sc_status = sc_misc_set_control(startup_data->ipc, SC_R_GPU_0_PID0, SC_C_ID, 0);
        if (sc_status != SC_ERR_NONE) {
            kprintf("ERROR: GPU0: Failed to set GPU ID! sc_status = %d\n", sc_status);
            break;
        }
        sc_status = sc_misc_set_control(startup_data->ipc, SC_R_GPU_0_PID0, SC_C_SINGLE_MODE, 1);
        if (sc_status != SC_ERR_NONE) {
            kprintf("ERROR: GPU0: Failed to switch GPU to single mode! sc_status = %d\n", sc_status);
            break;
        }
#else
        sc_status = sc_misc_set_control(startup_data->ipc, SC_R_GPU_0_PID0, SC_C_ID, 0);
        if (sc_status != SC_ERR_NONE) {
            kprintf("ERROR: GPU0: Failed to set GPU ID! sc_status = %d\n", sc_status);
            break;
        }

        sc_status = sc_misc_set_control(startup_data->ipc, SC_R_GPU_1_PID0, SC_C_ID, 1);
        if (sc_status != SC_ERR_NONE) {
            kprintf("ERROR: GPU1: Failed to set GPU ID! sc_status = %d\n", sc_status);
            break;
        }

        sc_status = sc_misc_set_control(startup_data->ipc, SC_R_GPU_0_PID0, SC_C_SINGLE_MODE, 0);
        if (sc_status != SC_ERR_NONE) {
            kprintf("ERROR: GPU0: Failed to switch GPU to dual mode! sc_status = %d\n", sc_status);
            break;
        }

        sc_status = sc_misc_set_control(startup_data->ipc, SC_R_GPU_1_PID0, SC_C_SINGLE_MODE, 0);
        if (sc_status != SC_ERR_NONE) {
            kprintf("ERROR: GPU1: Failed to switch GPU to dual mode! sc_status = %d\n", sc_status);
            break;
        }
#endif
        return 0;
    } while (0);
    return -1;
}

#if defined (IMX_ISI_CSI_INIT_ENABLED) && (IMX_ISI_CSI_INIT_ENABLED == 1)
/**
 * Initialize ISI and MIPI-CSI2 clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_isi_csi_clock(imx_startup_data_t *const  startup_data)
{
    sc_err_t sc_status;
    sc_pm_clock_rate_t rate;
    sc_rsrc_t i;

    /* **************************** ISI Channels 0-7 ***************************** */
    for (i = SC_R_ISI_CH0; i <= SC_R_ISI_CH7; i++) {
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, i, SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, i, sc_status);
            return -1;
        }
    }
    /* ******************************** CSI2RX ********************************* */
    sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CSI_0, SC_PM_PW_MODE_ON);
    if (sc_status != SC_ERR_NONE) {
        imx_print_power_up_fail(__func__, SC_R_CSI_0, sc_status);
        return -1;
    }
    sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, SC_R_CSI_1, SC_PM_PW_MODE_ON);
    if (sc_status != SC_ERR_NONE) {
        imx_print_power_up_fail(__func__, SC_R_CSI_1, sc_status);
        return -1;
    }
    /* Set clock */
    rate = 360000000U;
    sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CSI_0, SC_PM_CLK_PER, &rate);
    if (sc_status != SC_ERR_NONE) {
        imx_print_set_clock_fail(__func__, SC_R_CSI_0, rate, sc_status);
        return -1;
    }
    /* Set clock */
    rate = 72000000U;
    sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CSI_0, SC_PM_CLK_MISC, &rate);
    if (sc_status != SC_ERR_NONE) {
        imx_print_set_clock_fail(__func__, SC_R_CSI_0, rate, sc_status);
        return -1;
    }
    /* Set clock */
    rate = 360000000U;
    sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CSI_1, SC_PM_CLK_PER, &rate);
    if (sc_status != SC_ERR_NONE) {
        imx_print_set_clock_fail(__func__, SC_R_CSI_1, rate, sc_status);
        return -1;
    }
    /* Set clock */
    rate = 72000000U;
    sc_status = sc_pm_set_clock_rate(startup_data->ipc, SC_R_CSI_1, SC_PM_CLK_MISC, &rate);
    if (sc_status != SC_ERR_NONE) {
        imx_print_set_clock_fail(__func__, SC_R_CSI_1, rate, sc_status);
        return -1;
    }
    sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CSI_0, SC_PM_CLK_PER, true, false);
    if (sc_status != SC_ERR_NONE) {
        imx_print_clock_enable_fail(__func__, SC_R_CSI_0, sc_status);
        return -1;
    }
    sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CSI_0, SC_PM_CLK_MISC, true, false);
    if (sc_status != SC_ERR_NONE) {
        imx_print_clock_enable_fail(__func__, SC_R_CSI_0, sc_status);
        return -1;
    }
    sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CSI_1, SC_PM_CLK_PER, true, false);
    if (sc_status != SC_ERR_NONE) {
        imx_print_clock_enable_fail(__func__, SC_R_CSI_1, sc_status);
        return -1;
    }
    sc_status = sc_pm_clock_enable(startup_data->ipc, SC_R_CSI_1, SC_PM_CLK_MISC, true, false);
    if (sc_status != SC_ERR_NONE) {
        imx_print_clock_enable_fail(__func__, SC_R_CSI_1, sc_status);
        return -1;
    }

    /* Set RXCDRP(LP-RX threshold voltage ) and RXLPRP(LP-CD threshold voltage) values for both CSI instances */
    sc_status = sc_misc_set_control(startup_data->ipc, SC_R_CSI_0, SC_C_CALIB1 , 2);
    if (sc_status != SC_ERR_NONE) {
        kprintf("ERROR: SC_R_CSI_0: Cannot set RXCDRP! sc_status = %d\n", sc_status);
        return -1;
    }
    sc_status = sc_misc_set_control(startup_data->ipc, SC_R_CSI_0, SC_C_CALIB2 , 2);
    if (sc_status != SC_ERR_NONE) {
        kprintf("ERROR: SC_R_CSI_0: Cannot set RXLPRP! sc_status = %d\n", sc_status);
        return -1;
    }
    sc_status = sc_misc_set_control(startup_data->ipc, SC_R_CSI_1, SC_C_CALIB1 , 2);
    if (sc_status != SC_ERR_NONE) {
        kprintf("ERROR: SC_R_CSI_1: Cannot set RXCDRP! sc_status = %d\n", sc_status);
        return -1;
    }
    sc_status = sc_misc_set_control(startup_data->ipc, SC_R_CSI_1, SC_C_CALIB2 , 2);
    if (sc_status != SC_ERR_NONE) {
        kprintf("ERROR: SC_R_CSI_1: Cannot set RXLPRP! sc_status = %d\n", sc_status);
        return -1;
    }

    /* Reset PHY */
    sc_status = sc_misc_set_control(startup_data->ipc, SC_R_CSI_0, SC_C_MIPI_RESET, 1);
    if (sc_status != SC_ERR_NONE) {
        kprintf("ERROR: SC_R_CSI_0: Cannot reset PHY! sc_status = %d\n", sc_status);
        return -1;
    }
    sc_status = sc_misc_set_control(startup_data->ipc, SC_R_CSI_1, SC_C_MIPI_RESET, 1);
    if (sc_status != SC_ERR_NONE) {
        kprintf("ERROR: SC_R_CSI_1: Cannot reset PHY! sc_status = %d\n", sc_status);
        return -1;
    }
    return 0;
}
#endif

/**
 * Power up DMA channels.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
static int32_t imx_init_dma_clock(imx_startup_data_t *const startup_data)
{
    uint32_t  i;
    sc_err_t  sc_status;
    sc_rsrc_t pm_en[] = {
                         SC_R_DMA_0_CH0  ,
                         SC_R_DMA_0_CH1  ,
                         SC_R_DMA_0_CH2  ,
                         SC_R_DMA_0_CH3  ,
                         SC_R_DMA_0_CH4  ,
                         SC_R_DMA_0_CH5  ,
                         SC_R_DMA_0_CH6  ,
                         SC_R_DMA_0_CH7  ,
                         SC_R_DMA_0_CH8  ,
                         SC_R_DMA_0_CH9  ,
                         SC_R_DMA_0_CH10 ,
                         SC_R_DMA_0_CH11 ,
                         SC_R_DMA_0_CH12 ,
                         SC_R_DMA_0_CH13 ,
                         SC_R_DMA_0_CH14 ,
                         SC_R_DMA_0_CH15 ,
                         SC_R_DMA_0_CH16 ,
                         SC_R_DMA_0_CH17 ,
                         SC_R_DMA_0_CH18 ,
                         SC_R_DMA_0_CH19 ,
                         SC_R_DMA_0_CH20 ,
                         SC_R_DMA_0_CH21 ,
                         SC_R_DMA_0_CH22 ,
                         SC_R_DMA_0_CH23 ,
                         SC_R_DMA_0_CH24 ,
                         SC_R_DMA_0_CH25 ,
                         SC_R_DMA_0_CH26 ,
                         SC_R_DMA_0_CH27 ,
                         SC_R_DMA_0_CH28 ,
                         SC_R_DMA_0_CH29 ,
                         SC_R_DMA_0_CH30 ,
                         SC_R_DMA_0_CH31 ,
                         SC_R_DMA_1_CH0  ,
                         SC_R_DMA_1_CH1  ,
                         SC_R_DMA_1_CH2  ,
                         SC_R_DMA_1_CH3  ,
                         SC_R_DMA_1_CH4  ,
                         SC_R_DMA_1_CH5  ,
                         SC_R_DMA_1_CH6  ,
                         SC_R_DMA_1_CH7  ,
                         SC_R_DMA_1_CH8  ,
                         SC_R_DMA_1_CH9  ,
                         SC_R_DMA_1_CH10 ,
                         SC_R_DMA_1_CH11 ,
                         SC_R_DMA_1_CH12 ,
                         SC_R_DMA_1_CH13 ,
                         SC_R_DMA_1_CH14 ,
                         SC_R_DMA_1_CH15 ,
                         SC_R_DMA_1_CH16 ,
                         SC_R_DMA_1_CH17 ,
                         SC_R_DMA_1_CH18 ,
                         SC_R_DMA_1_CH19 ,
                         SC_R_DMA_1_CH20 ,
                         SC_R_DMA_1_CH21 ,
                         SC_R_DMA_1_CH22 ,
                         SC_R_DMA_1_CH23 ,
                         SC_R_DMA_1_CH24 ,
                         SC_R_DMA_1_CH25 ,
                         SC_R_DMA_1_CH26 ,
                         SC_R_DMA_1_CH27 ,
                         SC_R_DMA_1_CH28 ,
                         SC_R_DMA_1_CH29 ,
                         SC_R_DMA_1_CH30 ,
                         SC_R_DMA_1_CH31 ,
                         SC_R_DMA_2_CH0  ,
                         SC_R_DMA_2_CH1  ,
                         SC_R_DMA_2_CH2  ,
                         SC_R_DMA_2_CH3  ,
                         SC_R_DMA_2_CH4  ,
                         SC_R_DMA_2_CH5  ,
                         SC_R_DMA_2_CH6  ,
                         SC_R_DMA_2_CH7  ,
                         SC_R_DMA_2_CH8  ,
                         SC_R_DMA_2_CH9  ,
                         SC_R_DMA_2_CH10 ,
                         SC_R_DMA_2_CH11 ,
                         SC_R_DMA_2_CH12 ,
                         SC_R_DMA_2_CH13 ,
                         SC_R_DMA_2_CH14 ,
                         SC_R_DMA_2_CH15 ,
                         SC_R_DMA_2_CH16 ,
                         SC_R_DMA_2_CH17 ,
                         SC_R_DMA_2_CH18 ,
                         SC_R_DMA_2_CH19 ,
                         SC_R_DMA_2_CH20 ,
                         SC_R_DMA_2_CH21 ,
                         SC_R_DMA_2_CH22 ,
                         SC_R_DMA_2_CH23 ,
                         SC_R_DMA_2_CH24 ,
                         SC_R_DMA_2_CH25 ,
                         SC_R_DMA_2_CH26 ,
                         SC_R_DMA_2_CH27 ,
                         SC_R_DMA_2_CH28 ,
                         SC_R_DMA_2_CH29 ,
                         SC_R_DMA_2_CH30 ,
                         SC_R_DMA_2_CH31 ,
                         SC_R_DMA_3_CH0  ,
                         SC_R_DMA_3_CH1  ,
                         SC_R_DMA_3_CH2  ,
                         SC_R_DMA_3_CH3  ,
                         SC_R_DMA_3_CH4  ,
                         SC_R_DMA_3_CH5  ,
                         SC_R_DMA_3_CH6  ,
                         SC_R_DMA_3_CH7  ,
                         SC_R_DMA_3_CH8  ,
                         SC_R_DMA_3_CH9  ,
                         SC_R_DMA_3_CH10 ,
                         SC_R_DMA_3_CH11 ,
                         SC_R_DMA_3_CH12 ,
                         SC_R_DMA_3_CH13 ,
                         SC_R_DMA_3_CH14 ,
                         SC_R_DMA_3_CH15 ,
                         SC_R_DMA_3_CH16 ,
                         SC_R_DMA_3_CH17 ,
                         SC_R_DMA_3_CH18 ,
                         SC_R_DMA_3_CH19 ,
                         SC_R_DMA_3_CH20 ,
                         SC_R_DMA_3_CH21 ,
                         SC_R_DMA_3_CH22 ,
                         SC_R_DMA_3_CH23 ,
                         SC_R_DMA_3_CH24 ,
                         SC_R_DMA_3_CH25 ,
                         SC_R_DMA_3_CH26 ,
                         SC_R_DMA_3_CH27 ,
                         SC_R_DMA_3_CH28 ,
                         SC_R_DMA_3_CH29 ,
                         SC_R_DMA_3_CH30 ,
                         SC_R_DMA_3_CH31 };

    for (i = 0; i < (sizeof(pm_en) / sizeof(sc_rsrc_t)); i++) {
        sc_status = sc_pm_set_resource_power_mode(startup_data->ipc, pm_en[i], SC_PM_PW_MODE_ON);
        if (sc_status != SC_ERR_NONE) {
            imx_print_power_up_fail(__func__, pm_en[i], sc_status);
            return -1;
        }
    }
    return 0;
}

#if defined (IMX_NAND_INIT_ENABLED) && (IMX_NAND_INIT_ENABLED == 1)
extern bool nand_enable;

/**
 * Initialize gpmi nand clock.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
int imx_init_nand_clock(imx_startup_data_t * startup_data)
{
    sc_pm_clock_rate_t rate;

    /* Set NAND BCH clock root to 100 MHz */
    rate = 100000000;
    if (imx_init_periph_clock(startup_data->ipc, SC_R_NAND, SC_PM_CLK_PER, &rate, __func__) != SC_ERR_NONE) {
        kprintf("%s: Failed to set BCH clock root\n", __func__);
        return -1;
    }

    /* Set NAND GPMI clock root to 100 MHz */
    rate = 100000000;
    if (imx_init_periph_clock(startup_data->ipc, SC_R_NAND, SC_PM_CLK_MST_BUS, &rate, __func__) != SC_ERR_NONE) {
        kprintf("%s: Failed to set GPMI clock root\n", __func__);
        return -1;
    }

    out32(IMX_CONNECTIVITY_LPCG_NAND_BASE, 0x22222222);

    return 0;
}
#endif

/**
 * Initialize peripheral clocks.
 *
 * @param startup_data Pointer to the startup data.
 *
 * @return Execution status.
 */
int imx_init_clocks(imx_startup_data_t *const startup_data)
{
    do {
#if defined (IMX_DMA_INIT_ENABLED) && (IMX_DMA_INIT_ENABLED == 1)
        if (imx_init_dma_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_GPIO_INIT_ENABLED) && (IMX_GPIO_INIT_ENABLED == 1)
        if (imx_init_gpio_clock(startup_data) != 0) {
            break;
        }
#endif
        if (imx_init_gpt_clock(startup_data) != 0) {
            break;
        }
#if defined (IMX_ENET_INIT_ENABLED) && (IMX_ENET_INIT_ENABLED == 1)
        if (imx_init_enet_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_LPUART_INIT_ENABLED) && (IMX_LPUART_INIT_ENABLED == 1)
        if (imx_init_lpuart_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_DC_INIT_ENABLED) && (IMX_DC_INIT_ENABLED == 1)
        /* The DC and MIPI-DSI clocks needs to be enabled so the i2c devices owned be the DC and MIPI-DSI
         * can be setup. */

        /* Disable DC clocks in case they have been left running
         * by the bootloader so that the display driver
         * may init correctly (JIRA #2250) */
        if (imx_power_down_dc(startup_data) != 0) {
            break;
        }
        if (imx_init_dc_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_ISI_CSI_INIT_ENABLED) && (IMX_ISI_CSI_INIT_ENABLED == 1)
        /* The ISI and MIPI-CSI clocks needs to be enabled so the i2c devices owned be the CSI2
         * can be setup. */
        if (imx_init_isi_csi_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_I2C_INIT_ENABLED) && (IMX_I2C_INIT_ENABLED == 1)
        if (imx_init_i2c_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_LPSPI_INIT_ENABLED) && (IMX_LPSPI_INIT_ENABLED == 1)
        if (imx_init_lpspi_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_FLEXSPI_INIT_ENABLED) && (IMX_FLEXSPI_INIT_ENABLED == 1)
        if (imx_init_flexspi_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_USDHC_INIT_ENABLED) && (IMX_USDHC_INIT_ENABLED == 1)
        if (imx_init_usdhc_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_USB_INIT_ENABLED) && (IMX_USB_INIT_ENABLED == 1)
        if (imx_init_usb_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_AUDIO_INIT_ENABLED) && (IMX_AUDIO_INIT_ENABLED == 1)
        if (imx_init_audio_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_FLEXCAN_INIT_ENABLED) & (IMX_FLEXCAN_INIT_ENABLED == 1)
        if (imx_init_flexcan_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_PCIE_INIT_ENABLED) && (IMX_PCIE_INIT_ENABLED == 1)
        if (imx_init_pcie_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_GPU_INIT_ENABLED) && (IMX_GPU_INIT_ENABLED == 1)
        if (imx_init_gpu_clock(startup_data) != 0) {
            break;
        }
#endif
#if defined (IMX_SATA_INIT_ENABLED) && (IMX_SATA_INIT_ENABLED == 1)
        if (imx_init_sata_clock(startup_data) != 0) {
            break;
        }
#endif
#if IMX_CAAM_INIT_ENABLED
        if (imx_init_caam_clock(startup_data) != 0) {
            break;
        }
#endif
#if IMX_NAND_INIT_ENABLED
        if (nand_enable) {
            if (imx_init_nand_clock(startup_data) != 0) {
                break;
            }
        }
#endif
#if defined (IMX_SECO_MU_INIT_ENABLED) && (IMX_SECO_MU_INIT_ENABLED == 1)
        if (imx_init_seco_mu_clock(startup_data) != 0) {
            break;
        }
#endif
        return 0;
    } while (0);
    return -1;
}

