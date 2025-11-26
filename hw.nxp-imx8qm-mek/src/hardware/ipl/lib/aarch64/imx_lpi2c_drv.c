/*
 * Copyright (c) 2016, 2023, 2025, BlackBerry Limited.
 * Copyright 2016, Freescale Semiconductor, Inc.
 * Copyright 2023 NXP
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
 */

#include "imx_lpi2c_drv.h"
#include "ipl.h"
#include <hw/inout.h>
#include <string.h>

/**
 * i.MX IPL source file.
 *
 * @file       lib/aarch64/imx_lpi2c_drv.c
 * @addtogroup ipl
 * @{
 */

/**
 * Private function. Clears I2C status flags.
 *
 * @param base LPI2C base address.
 */
static void imx_lpi2c_clear_flags(const imx_base_t base)
{
    uint32_t msr = in32(base + IMX_LPI2C_MSR);

    msr |= (IMX_LPI2C_MSR_DMF_MASK | IMX_LPI2C_MSR_PLTF_MASK | IMX_LPI2C_MSR_FEF_MASK | IMX_LPI2C_MSR_ALF_MASK |
            IMX_LPI2C_MSR_NDF_MASK | IMX_LPI2C_MSR_SDF_MASK | IMX_LPI2C_MSR_EPF_MASK);

    out32(base + IMX_LPI2C_MSR, msr);
}
/**
 * Private function. Resets I2C peripheral.
 *
 * @param base LPI2C base address.
 */
static void imx_lpi2c_reset(const imx_base_t base)
{
    out32(base + IMX_LPI2C_MSR, IMX_LPI2C_MCR_RST_MASK | IMX_LPI2C_MCR_RRF_MASK | IMX_LPI2C_MCR_RTF_MASK);
    udelay(1000);
    out32(base + IMX_LPI2C_MSR, 0);
}

/**
 * Private function. Waits while I2C line is busy.
 *
 * @param base LPI2C base address.
 *
 * @return Execution status.
 */
static int imx_lpi2c_wait_busy(const imx_base_t base)
{
    int timeout;

    /* Check bus and master busy flags */
    /* Wait for 5000 us */
    for (timeout = 5000; (timeout != 0); --timeout) {
        if ((in32(base + IMX_LPI2C_MSR) & (IMX_LPI2C_MSR_BBF_MASK | IMX_LPI2C_MSR_MBF_MASK)) != 0U) {
            udelay(1);
        } else {
            break;
        }
    }

    if (timeout <= 0) {
#if defined(LPI2C_DEBUG)
            kprintf("imx_lpi2c_wait_busy: error 1\n");
#endif
        imx_lpi2c_reset(base);
        return -1;
    }

    /* Wait for 1 ms */
    /* Check TX FIFO */
    for (timeout = 1000; timeout != 0; --timeout) {
        if((in32(base + IMX_LPI2C_MFSR) & IMX_LPI2C_MFSR_TXCOUNT_MASK) != 0x00U) {
            udelay(1);
        } else {
            break;
        }
    }

    if (timeout <= 0) {
#if defined(LPI2C_DEBUG)
            kprintf("imx_lpi2c_wait_busy: error 2\n");
#endif
        imx_lpi2c_reset(base);
        return -1;
    }
    return (0);
}

/**
 * Private function. Waits while I2C TX FIFO is full.
 *
 * @param base LPI2C base address.
 *
 * @return Execution status.
 */
static inline int imx_lpi2c_wait_tx_fifo(const imx_base_t base)
{
    int timeout;
    for (timeout = 1000; (timeout != 0); --timeout) {
        if ((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_TDF_MASK) == 0) {
            udelay(1);
        } else {
            break;
        }
    }
    if (timeout <= 0) {
#if defined(LPI2C_DEBUG)
            kprintf("imx_lpi2c_wait_tx_fifo error\n");
#endif
        imx_lpi2c_reset(base);
        return -1;
    }
    return 0;
}

/**
 * Private function. Sends one byte on I2C bus.
 *
 * @param base LPI2C base address.
 * @param data Byte to send.
 * @param cmd I2C command type.
 *
 * @return Execution status.
 */
static int imx_lpi2c_send_byte(const imx_base_t base, const uint8_t data, const imx_i2c_cmd_t cmd)
{
    if (imx_lpi2c_wait_tx_fifo(base) != 0) {
        return -1;
    }

    imx_lpi2c_clear_flags(base);

    out32(base + IMX_LPI2C_MTDR, (uint32_t)(cmd | data));

    return 0;
}

/**
 * Private function. Sends slave address on I2C bus.
 *
 * @param base LPI2C base address.
 * @param addr Slave device address.
 * @param fmt  Slave device address format.
 * @param read Determines read (IMX_LPI2C_ADDR_RD) or write (IMX_LPI2C_ADDR_WR) on I2C bus.
 *
 * @return Execution status.
 */
static int imx_lpi2c_send_addr(const imx_base_t base, const unsigned addr, const imx_lpi2c_addr_fmt_t fmt, const int read)
{
    int status;

    out32(base + IMX_LPI2C_MCFGR1, in32(base + IMX_LPI2C_MCFGR1) & (~IMX_LPI2C_MCFGR1_AUTOSTOP_MASK));

    if (fmt == IMX_LPI2C_ADDR_7BIT) {
        status = imx_lpi2c_send_byte(base, (uint8_t)((addr << 1) | (unsigned)read), IMX_I2C_START);
    } else {
        status = imx_lpi2c_send_byte(base,  (uint8_t)IMX_LPI2C_XADDR1(addr), IMX_I2C_START);
        status |= imx_lpi2c_send_byte(base, (uint8_t)IMX_LPI2C_XADDR2(addr), IMX_I2C_TX_DATA);
        if (read != 0) {
            status |= imx_lpi2c_send_byte(base, (uint8_t)(IMX_LPI2C_XADDR1(addr) | (unsigned)read), IMX_I2C_START);
        }
    }

    return status;
}

/**
 * Private function. Generate I2C stop condition on I2C bus.
 *
 * @param base LPI2C base address.
 *
 * @return Execution status.
 */
static int imx_lpi2c_stop(const imx_base_t base)
{
    const int status = imx_lpi2c_send_byte(base, 0, IMX_I2C_STOP);

    if (status != 0) {
#if defined(LPI2C_DEBUG)
        kprintf("imx_lpi2c_stop sendbyte error\n");
#endif
        return status;
    }

    while ((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_SDF_MASK) == 0U)
    {
    }

    imx_lpi2c_clear_flags(base);

    return status;
}

/**
 * Sets i2c bus speed.
 * @param base LPI2C base address.
 * @param input_clk Source clock frequency in Hz.
 * @param speed  Required speed.
 * @param ospeed Pointer to variable where real calculated speed is returned.
 *
 * @return  Execution status.
 * @retval -1 Fail.
 * @retval 0  Success.
 */
int imx_lpi2c_set_bus_speed(const imx_base_t base, const unsigned int input_clk, const unsigned int speed, unsigned int *ospeed)
{
    if (speed > 400000U) {
        return -1;
    }

    uint32_t real_rate = 0;
    uint32_t err;
    uint32_t best_err = speed;
    uint32_t best_prescaler = 0;
    uint32_t best_clk = 0;
    uint32_t reg_val = 0;
    int      status;
    uint8_t  prescaler = 8;
    uint8_t  clk;
    const uint8_t filtscl = 0;
    uint8_t  timeout;
    uint8_t  master_en = 0;
    uint8_t  presc_val, clklo, sethold, datavd, busidle;

    status = imx_lpi2c_wait_busy(base);

    if (status != 0) {
        kprintf("imx_lpi2c_set_bus_speed: wait busy error\n");
        return status;
    }

    /* Disable master if enabled */
    if ((in32(base + IMX_LPI2C_MCR) & IMX_LPI2C_MCR_MEN_MASK) != 0U) {
        for (timeout = 0; timeout < 100U; timeout++) {
            if ((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_MBF_MASK) != 0U) {
                udelay(1000);
            } else {
                break;
            }
        }
        out32(base + IMX_LPI2C_MCR, in32(base + IMX_LPI2C_MCR) & ~(IMX_LPI2C_MCR_MEN_MASK));
        master_en = 1;
    }

    while (prescaler > 0U) {
        presc_val = 1u << (--prescaler);
        clk = 32;
        while (clk > 1U) {
            /* clklo to clkhi ratio is 2:1 for high speed modes. We use it also for standard modes */
            real_rate = input_clk / ((3U * (clk--) + 2U) * presc_val + (2U + filtscl) / presc_val);

            err = (real_rate > speed) ? (real_rate - speed) : (speed - real_rate);

            if ((err < best_err) && (real_rate <= speed)) {
                best_prescaler = prescaler;
                best_clk = clk;
                best_err = err;
                if (err <= IMX_I2C_SCL_MAX_ERR) {
                    break;
                }
            }
        }
    }

    /* clklo to clkhi ratio is 2:1 */
    clklo = (uint8_t)(2U * best_clk);
    /* clklo minimum value is 0x3 */
    if (clklo < 3U) {
        clklo = 3U;
    }
    /* sethold minimum value is 0x2 */
    sethold = (uint8_t)((best_clk < 2U) ? 2U : best_clk);
    datavd = (uint8_t)(best_clk / 2U);
    if (datavd < 1U) {
        datavd = 1;
    }
    out32(base + IMX_LPI2C_MCCR0, (((uint32_t)datavd) << IMX_LPI2C_MCCR0_DATAVD_SHIFT) | ((sethold) <<
                                                                                  IMX_LPI2C_MCCR0_SETHOLD_SHIFT)
            | ((best_clk) << IMX_LPI2C_MCCR0_CLKHI_SHIFT) | ((clklo) << IMX_LPI2C_MCCR0_CLKLO_SHIFT));

    busidle = (clklo + sethold + 2U) * 2U;

    reg_val = in32(base + IMX_LPI2C_MCFGR1);
    reg_val &= ~(IMX_LPI2C_MCFGR1_PRESCALE_MASK);
    out32(base + IMX_LPI2C_MCFGR1, reg_val | (best_prescaler << IMX_LPI2C_MCFGR1_PRESCALE_SHIFT));

    reg_val = in32(base + IMX_LPI2C_MCFGR2);
    reg_val &= ~(IMX_LPI2C_MCFGR2_BUSIDLE_MASK) | ~(IMX_LPI2C_MCFGR2_FILTSDA_MASK) | ~(IMX_LPI2C_MCFGR2_FILTSCL_MASK);
    out32(base + IMX_LPI2C_MCFGR2, reg_val | (busidle << IMX_LPI2C_MCFGR2_BUSIDLE_SHIFT) |
            (filtscl << IMX_LPI2C_MCFGR2_FILTSDA_SHIFT)
            | (filtscl << IMX_LPI2C_MCFGR2_FILTSCL_SHIFT));

    if (master_en != 0U) {
        out32(base + IMX_LPI2C_MCR, in32(base + IMX_LPI2C_MCR) | IMX_LPI2C_MCR_MEN_MASK);
    }

    if (ospeed != NULL) {
        presc_val = (uint8_t)(1U << ((in32(base + IMX_LPI2C_MCFGR1) & IMX_LPI2C_MCFGR1_PRESCALE_MASK) >>
                          IMX_LPI2C_MCFGR1_PRESCALE_SHIFT));

        clk = (uint8_t)(((in32(base + IMX_LPI2C_MCCR0) & IMX_LPI2C_MCCR0_CLKLO_MASK) >> IMX_LPI2C_MCCR0_CLKLO_SHIFT)
              + ((in32(base + IMX_LPI2C_MCCR0) & IMX_LPI2C_MCCR0_CLKHI_MASK) >> IMX_LPI2C_MCCR0_CLKHI_SHIFT));

        real_rate = input_clk / ((clk + 2U) * presc_val + (2U + ((in32(base + IMX_LPI2C_MCFGR2)
                                                                & IMX_LPI2C_MCFGR2_FILTSCL_MASK) >> IMX_LPI2C_MCFGR2_FILTSCL_SHIFT)) / presc_val);

        *ospeed = real_rate;
    }

    return 0;
}

/**
 * Initializes I2C driver.
 *
 * @param base LPI2C base address.
 * @param source_clock  Source clock frequency in Hz.
 * @param speed I2C bus speed in Hz.
 * @param real_speed Returns calculated I2C bus speed in Hz.
 *
 * @return Execution status.
 */
int imx_lpi2c_init(const imx_base_t base, const uint32_t source_clock, const uint32_t speed, uint32_t *const real_speed)
{
    int status;

    imx_lpi2c_reset(base);

    out32(base + IMX_LPI2C_MCFGR0, 0);
    out32(base + IMX_LPI2C_MCFGR1, IMX_LPI2C_MCFGR1_PINCFG(0));
    out32(base + IMX_LPI2C_MCFGR2, 0);
    out32(base + IMX_LPI2C_MCFGR3, 0);

    /* Disable all interrupts */
    out32(base + IMX_LPI2C_MIER, 0);

    status = imx_lpi2c_set_bus_speed(base, source_clock, speed, real_speed);

    if (status != 0)
    {
        kprintf("imx_lpi2c_init: imx_lpi2c_set_bus_speed error 1\n");
    }

    /* Enable I2C master mode */
    out32(base + IMX_LPI2C_MCR, in32(base + IMX_LPI2C_MCR) | IMX_LPI2C_MCR_MEN_MASK | IMX_LPI2C_MCR_DBGEN_MASK);

    return 0;
}

/**
 * Receives data from I2C bus.
 *
 * @param base LPI2C base address.
 * @param slave_addr Slave address.
 * @param slave_addr_fmt Slave address format, 7 or 10 bit.
 * @param buf  Pointer to data buffer.
 * @param len  Data buffer length.
 * @param stop Determines if STOP condition is sent.
 *
 * @return Execution status.
 */
int imx_lpi2c_recv(const imx_base_t base, const uint16_t slave_addr, const imx_lpi2c_addr_fmt_t slave_addr_fmt, uint8_t *buf,
                   const unsigned int len, const unsigned int stop)
{
    int status;
    uint32_t rd;
    uint8_t i;

    if (len <= 0U) {
        return 0;
    }

    if (len > 256U) {
        return -1;
    }

    status = imx_lpi2c_send_addr(base, slave_addr, slave_addr_fmt, 1);

    if (status != 0) {
        return status;
    }

    imx_lpi2c_clear_flags(base);
    status = imx_lpi2c_send_byte(base, (uint8_t)(len - 1U), IMX_I2C_RX_DATA);

    for (i = 0; i < len;) {

        if ((in32(base + IMX_LPI2C_MSR) & 0x3C00U) != 0) {
            return -1;
        }

        while (((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_RDF_MASK) != 0) && (i < len)) {
            rd = in32(base + IMX_LPI2C_MRDR);
            if ((rd & IMX_LPI2C_MRDR_RXEMPTY_MASK) == 0U) {
                *(buf + i++) = (uint8_t)rd;
            }
        }

        if (i < len) {
            while ((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_RDF_MASK) == 0)
            {
            }
        }
    }

    if (stop != 0U) {
        status = imx_lpi2c_stop(base);
    }

    return status;
}

/**
 * Sends data over I2C bus.
 *
 * @param base LPI2C base address.
 * @param slave_addr Slave address.
 * @param slave_addr_fmt Slave address format, 7 or 10 bit.
 * @param buf  Pointer to data buffer.
 * @param len  Data buffer length in bytes.
 * @param stop Determines whether STOP condition is sent after data transfer.
 *
 * @return Execution status.
 */
int imx_lpi2c_send(const imx_base_t base, const uint16_t slave_addr, const imx_lpi2c_addr_fmt_t slave_addr_fmt, const uint8_t *buf,
                   unsigned int len, const unsigned int stop)
{
    int status;

    if (len <= 0U) {
        return 0;
    }

    /* Send master blocking data to slave */
    status = imx_lpi2c_send_addr(base, slave_addr, slave_addr_fmt, 0);

    if (status != 0) {
#if defined(LPI2C_DEBUG)
            kprintf("imx_lpi2c_send: sendaddr error 1\n");
#endif
        return status;
    }

    while (len > 0U) {
        status = imx_lpi2c_send_byte(base, *(const uint8_t *) buf, IMX_I2C_TX_DATA);
        if (status != 0) {
#if defined(LPI2C_DEBUG)
                kprintf("imx_lpi2c_send: sendaddr error 2\n");
#endif
            return status;
        }
        if ((in32(base + IMX_LPI2C_MSR) & 0x3C00U) != 0U) {
#if defined(LPI2C_DEBUG)
                kprintf("imx_lpi2c_send: imx_lpi2c_send msr error\n");
#endif
        }
        ++buf;
        --len;
    }

    if (stop != 0U) {
        status = imx_lpi2c_stop(base);
    }

    return status;
}

/** @} */ /* End of ipl */

