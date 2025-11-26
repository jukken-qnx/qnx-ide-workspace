/*
 * Copyright (c) 2024-2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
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
#include <startup.h>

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
    imx_usleep(1000);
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
    /* Wait for 5000 us */
    int timeout = 5000;
    /* Check bus and master busy flags */
    while (((in32(base + IMX_LPI2C_MSR) & (IMX_LPI2C_MSR_BBF_MASK | IMX_LPI2C_MSR_MBF_MASK)) != 0) && (timeout != 0)) {
        imx_usleep(1);
        timeout--;
    }

    if (timeout <= 0) {
        if (debug_flag != 0) {
            kprintf("%s error 1\n", __func__);
        }
        imx_lpi2c_reset(base);
        return -1;
    }

    /* Wait for 1 ms */
    timeout = 1000;
    /* Check TX FIFO */
    while ((((in32(base + IMX_LPI2C_MFSR) & IMX_LPI2C_MFSR_TXCOUNT_MASK) != 0x00) != 0) && (timeout != 0)) {
        imx_usleep(1);
        timeout--;
    }

    if (timeout <= 0) {
        if (debug_flag != 0) {
            kprintf("%s error 2\n", __func__);
        }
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
    int timeout = 1000;
    while (((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_TDF_MASK) == 0) && (timeout != 0)) {
        imx_usleep(1);
        timeout--;
    }
    if (timeout <= 0) {
        if (debug_flag != 0) {
            kprintf("%s error\n", __func__);
        }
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
    if (imx_lpi2c_wait_tx_fifo(base)) {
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
static int imx_lpi2c_send_addr(const imx_base_t base, const unsigned addr, const imx_lpi2c_addr_fmt_t fmt,  const int read)
{
    int status;

    out32(base + IMX_LPI2C_MCFGR1, in32(base + IMX_LPI2C_MCFGR1) & (~IMX_LPI2C_MCFGR1_AUTOSTOP_MASK));

    if (fmt == IMX_LPI2C_ADDR_7BIT) {
        status = imx_lpi2c_send_byte(base, (uint8_t)((addr << 1) | read), IMX_I2C_START);
    } else {
        status = imx_lpi2c_send_byte(base,  (uint8_t)IMX_LPI2C_XADDR1(addr), IMX_I2C_START);
        status |= imx_lpi2c_send_byte(base, (uint8_t)IMX_LPI2C_XADDR2(addr), IMX_I2C_TX_DATA);
        if (read != 0) {
            status |= imx_lpi2c_send_byte(base, (uint8_t)(IMX_LPI2C_XADDR1(addr) | read), IMX_I2C_START);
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
    int timeout = 100; // 100 ms
    const int status = imx_lpi2c_send_byte(base, 0, IMX_I2C_STOP);

    if (status) {
        if (debug_flag != 0) {
            kprintf("%s sendbyte error\n", __func__);
        }
        return status;
    }

    while (((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_SDF_MASK) == 0) && (timeout != 0)) {
        imx_usleep(1000);
        timeout--;
    }
    if (timeout == 0) {
        kprintf("STOP not detected\n");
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
    if (speed > 400000) {
        return -1;
    }

    uint8_t prescaler = 8;
    uint8_t clk;
    uint32_t real_rate = 0;
    const uint8_t filtscl = 0;
    uint32_t err;
    uint32_t best_err = speed;
    uint32_t best_prescaler = 0;
    uint8_t best_clk = 0;
    uint8_t timeout = 0;
    uint8_t master_en = 0;
    uint32_t reg_val = 0;
    int status;
    uint8_t presc_val, clklo, sethold, datavd, busidle;

    status = imx_lpi2c_wait_busy(base);

    if (status != 0) {
        kprintf("%s wait busy error\n", __func__);
        return status;
    }

    /* Disable master if enabled */
    if ((in32(base + IMX_LPI2C_MCR) & IMX_LPI2C_MCR_MEN_MASK) != 0) {
        while (((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_MBF_MASK) != 0) && (timeout < 100)) {
            imx_usleep(1000);
            timeout++;
        }
        out32(base + IMX_LPI2C_MCR, in32(base + IMX_LPI2C_MCR) & ~(IMX_LPI2C_MCR_MEN_MASK));
        master_en = 1;
    }

    while (prescaler > 0) {
        presc_val = 1 << (--prescaler);
        clk = 32;
        while (clk > 1) {
            /* clklo to clkhi ratio is 2:1 for high speed modes. We use it also for standard modes */
            real_rate = input_clk / ((3u * (clk--) + 2u) * presc_val + (2u + filtscl) / presc_val);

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
    clklo = 2 * best_clk;
    /* clklo minimum value is 0x3 */
    if (clklo < 3) {
        clklo = 3;
    }
    /* sethold minimum value is 0x2 */
    sethold = (best_clk < 2) ? (uint8_t)2 : best_clk;
    datavd = best_clk / 2;
    if (datavd < 1) {
        datavd = 1;
    }
    out32(base + IMX_LPI2C_MCCR0, (uint32_t)(((datavd) << IMX_LPI2C_MCCR0_DATAVD_SHIFT) |
                                               ((sethold) << IMX_LPI2C_MCCR0_SETHOLD_SHIFT) |
                                               ((best_clk) << IMX_LPI2C_MCCR0_CLKHI_SHIFT) |
                                               ((clklo) << IMX_LPI2C_MCCR0_CLKLO_SHIFT)));

    busidle = (clklo + sethold + 2) * 2;

    reg_val = in32(base + IMX_LPI2C_MCFGR1);
    reg_val &= ~(IMX_LPI2C_MCFGR1_PRESCALE_MASK);
    out32(base + IMX_LPI2C_MCFGR1, reg_val | (best_prescaler << IMX_LPI2C_MCFGR1_PRESCALE_SHIFT));

    reg_val = in32(base + IMX_LPI2C_MCFGR2);
    reg_val &= ~(IMX_LPI2C_MCFGR2_BUSIDLE_MASK) | ~(IMX_LPI2C_MCFGR2_FILTSDA_MASK) | ~(IMX_LPI2C_MCFGR2_FILTSCL_MASK);
    out32(base + IMX_LPI2C_MCFGR2, reg_val | (busidle << IMX_LPI2C_MCFGR2_BUSIDLE_SHIFT) |
            (filtscl << IMX_LPI2C_MCFGR2_FILTSDA_SHIFT)
            | (filtscl << IMX_LPI2C_MCFGR2_FILTSCL_SHIFT));

    if (master_en != 0) {
        out32(base + IMX_LPI2C_MCR, in32(base + IMX_LPI2C_MCR) | IMX_LPI2C_MCR_MEN_MASK);
    }

    if (ospeed != 0) {
        presc_val = (uint8_t)(1 << ((in32(base + IMX_LPI2C_MCFGR1) & IMX_LPI2C_MCFGR1_PRESCALE_MASK) >>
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
    if (status != 0) {
        return status;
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
    unsigned timeout;
    int status;
    uint16_t rd;
    unsigned int i;

    if (len <= 0) {
        return 0;
    }

    if (len > 256) {
        return -1;
    }

    status = imx_lpi2c_send_addr(base, slave_addr, slave_addr_fmt, 1);

    if (status != 0) {
        return status;
    }

    imx_lpi2c_clear_flags(base);
    status = imx_lpi2c_send_byte(base, (uint8_t)(len - 1), IMX_I2C_RX_DATA);

    for (i = 0; i < len;) {

        if ((in32(base + IMX_LPI2C_MSR) & 0x3C00) != 0) {
            return -1;
        }

        while (((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_RDF_MASK) != 0) && (i < len)) {
            rd = (uint16_t) (in32(base + IMX_LPI2C_MRDR) & 0xffff);
            if ((rd & IMX_LPI2C_MRDR_RXEMPTY_MASK) == 0) {
                *(buf + i++) = (uint8_t)(rd & 0xff);
            }
        }

        if (i < len) {
            timeout = 100; // 100 ms
            while (((in32(base + IMX_LPI2C_MSR) & IMX_LPI2C_MSR_RDF_MASK) == 0) && (timeout != 0)) {
                imx_usleep(1000);
                timeout--;
            }
            if (timeout == 0) {
                kprintf("imx_lpi2c_recv: Failed to receive data. Received %u bytes.\n", i);
                i = len;
                status = -1;
            }
        }
    }

    if (stop != 0) {
        status |= imx_lpi2c_stop(base);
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

    if (len <= 0) {
        return 0;
    }

    /* Send master blocking data to slave */
    status = imx_lpi2c_send_addr(base, slave_addr, slave_addr_fmt, 0);

    if (status != 0) {
        if (debug_flag != 0) {
            kprintf("%s sendaddr 0x%x error 1\n", __func__, slave_addr);
        }
        return status;
    }

    while (len > 0) {
        status = imx_lpi2c_send_byte(base, *buf, IMX_I2C_TX_DATA);
        if (status != 0) {
            if (debug_flag != 0) {
                kprintf("%s sendaddr 0x%x error 2\n", __func__, slave_addr);
            }
            return status;
        }
        if ((in32(base + IMX_LPI2C_MSR) & 0x3C00) != 0) {
            if (debug_flag != 0) {
                kprintf("imx_lpi2c_send msr error %u\n", in32(base + IMX_LPI2C_MSR));
            }
        }
        ++buf;
        --len;
    }

    if (stop != 0) {
        status = imx_lpi2c_stop(base);
    }

    return status;
}

