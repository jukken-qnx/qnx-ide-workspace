/*
 * Copyright (c) 2016, 2024-2025, BlackBerry Limited.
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
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 * $
 */

#include "proto.h"

/**
 * @file       src/hardware/devc/sermx8/tto.c
 * @addtogroup devc
 * @{
 */

/*
 * Disable DMA after 40 consecutive DMA TX transfer timeouts.
 * 40 * 50ms delay = 2000ms.
 */

#define MAX_TIMEOUT (40)

/**
 * This function takes data from io-char's output buffer and gives it to the hardware.
 * It also deals with stty commands, by calling ser_stty(), and provides line control and line status information.
 *
 * @param dev Pointer to the driver's TTYDEV structure.
 * @param action One of:
 *   TTO_STTY - An stty command was received. It's called by io-char when the stty command is performed on the device. This action calls ser_stty(); the argument is ignored.
 *   TTO_CTRL - set the characteristics of the port i.e. control RS-232 modem lines.
 *       arg _SERCTL_BRK_CHG - called by io-char when the application requests a break such as tcsendbreak() be sent
 *       arg _SERCTL_DTR_CHG - changes the DTR line
 *       arg _SERCTL_RTS_CHG - changes the RTS line; io-char calls this to assert hardware flow control when the input buffer is filling up (based on the high-water level)
 *   TTO_LINESTATUS - a request for line status. Returns the status of the Modem Status and Modem Control registers when the user performs a devctl() with DCMD_CHR_LINESTATUS; the argument is ignored.
 *   TTO_DATA - used if tto() is called directly from the interrupt handler to transmit data or when io-char's write handler calls down to initiate a transfer.
 *   TTO_EVENT - used to call into the tto() at thread time to transmit data. The interrupt handler can return this event rather than calling tto() directly.
 * @param arg A data value which has different meanings for different actions. It's used to pass flags that modify the action.
 *
 * @return Execution status
 */
int tto(TTYDEV *dev, const int action, const int arg)
{
    TTYBUF           *const bup = &dev->obuf;
    DEV_UART         *dev_mx8 = (DEV_UART *)dev;
    const uintptr_t  base = dev_mx8->base;
    unsigned char    ch;
    unsigned         cr1;
    static uint32_t  byte_cnt = 0;
    dma_transfer_t   tinfo;
    dma_addr_t       src_dma_addr, dst_dma_addr;
    uint32_t         stat_reg;

    switch (action) {
        case TTO_STTY:
            ser_stty(dev_mx8);
            return 0;

        case TTO_CTRL:
            if (arg & _SERCTL_BRK_CHG) {
                cr1 = in32(base + IMX_LPUART_CTRL);

                if (arg &_SERCTL_BRK) {
                    cr1 |= IMX_LPUART_CTRL_SBK_MASK;
                } else {
                    cr1 &= ~IMX_LPUART_CTRL_SBK_MASK;
                }

                out32(base + IMX_LPUART_CTRL, cr1);
            }

            /*
             * RTS Control
             */
            if (arg & _SERCTL_RTS_CHG) {
                if (!dev_mx8->usedma) {
                    /*
                     * Enable/disable RX interrupts to assert/clear input HW flow control
                     */
                    if (arg & _SERCTL_RTS) {
                        out32(base + IMX_LPUART_CTRL, in32(base + IMX_LPUART_CTRL) | (IMX_LPUART_CTRL_RIE_MASK));
                    }
                    else {
                        out32(base + IMX_LPUART_CTRL, in32(base + IMX_LPUART_CTRL) & ~(IMX_LPUART_CTRL_RIE_MASK));
                    }
                } else {
                    /* DMA mode */
                    if (arg & _SERCTL_RTS) {
                        /* io-char buffer has more space. Resume receive. */
                        atomic_clr(&dev_mx8->tty.flags, IHW_PAGED);

                        /* Read status register */
                        stat_reg = in32(base + IMX_LPUART_STAT);
                        if ((stat_reg & DEVC_LPUART_ERROR_MASK) != 0 ) {
                            /* DMA error or LPUART error detected */
                            atomic_set(&dev_mx8->tty.flags, OBAND_DATA);
                            /* Check LPUART errors */
                            if ((stat_reg & IMX_LPUART_STAT_FE_MASK) && (stat_reg & IMX_LPUART_STAT_RDRF_MASK)) {
                                /* Break detected */
                                dev_mx8->rx_dma.key |= TTI_BREAK;
                                slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Break detected", __FUNCTION__);
                            }
                            if (stat_reg & IMX_LPUART_STAT_FE_MASK) {
                                /* Framing error detected */
                                dev_mx8->rx_dma.key |= TTI_FRAME;
                                slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Framing error detected", __FUNCTION__);
                            }
                            if (stat_reg & IMX_LPUART_STAT_PF_MASK) {
                                /* Parity error detected */
                                dev_mx8->rx_dma.key |= TTI_PARITY;
                                slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Parity error detected", __FUNCTION__);
                            }
                            if (stat_reg & IMX_LPUART_STAT_OR_MASK) {
                                /* Overrun error detected */
                                dev_mx8->rx_dma.key |= TTI_OVERRUN;
                                /* If RX overrun has been detected even if RTS/CTS is enabled, it means that RTS line was ignored by transmitting device. In this case LPUART Rx FIFO will be flushed. */
                                out32(base + IMX_LPUART_FIFO, in32(base + IMX_LPUART_FIFO) | IMX_LPUART_FIFO_RXFLUSH_MASK); /* Flush Rx FIFO */
                                slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Overrun error detected", __FUNCTION__);
                            }
                            /* Clear error status masks in the status register */
                            out32(base + IMX_LPUART_STAT, (stat_reg | DEVC_LPUART_ERROR_MASK));
                        }

                        if (dev_mx8->rx_dma.buffer0) {
                            dev_mx8->rx_dma.status |= tti2(&dev_mx8->tty, dev_mx8->rx_dma.buf, dev_mx8->rx_dma.bytes_read, (uint16_t)dev_mx8->rx_dma.key);
                            /* Prepare RX DMA info structure using RX DMA buffer 1 */
                            lpuart_prep_rx_dma_transfer(dev_mx8, &tinfo, &src_dma_addr, &dst_dma_addr, dev_mx8->rx_dma.phys_addr + (off64_t)dev_mx8->rx_dma.xfer_size + 1);
                            dev_mx8->rx_dma.buffer0 ^= 1;
                            /* Set up DMA RX transfer */
                            dev_mx8->edmafuncs->setup_xfer(dev_mx8->rx_dma.dma_chn, &tinfo);
                            /* Start DMA RX transfer using RX DMA buffer 1 */
                            dev_mx8->edmafuncs->xfer_start(dev_mx8->rx_dma.dma_chn);
                        } else {
                            dev_mx8->rx_dma.status |= tti2(&dev_mx8->tty, dev_mx8->rx_dma.buf + dev_mx8->rx_dma.xfer_size + 1, dev_mx8->rx_dma.bytes_read, (uint16_t)dev_mx8->rx_dma.key);
                            /* Prepare RX DMA info structure using RX DMA buffer 0 */
                            lpuart_prep_rx_dma_transfer(dev_mx8, &tinfo, &src_dma_addr, &dst_dma_addr, dev_mx8->rx_dma.phys_addr);

                            dev_mx8->rx_dma.buffer0 ^= 1;
                            /* Set up DMA RX transfer */
                            dev_mx8->edmafuncs->setup_xfer(dev_mx8->rx_dma.dma_chn, &tinfo);
                            /* Start DMA RX transfer using RX DMA buffer 0 */
                            dev_mx8->edmafuncs->xfer_start(dev_mx8->rx_dma.dma_chn);
                        }

                        if (dev_mx8->rx_dma.status) {
                            iochar_send_event (&dev_mx8->tty);
                        }
                    }
                    /* else if ibuf is almost full do nothing since RX DMA handler will not
                     * trigger a new transfer if there is no room in the ibuf.
                     */
                }
            }
            return 0;

        case TTO_LINESTATUS:
              return (in32(base + IMX_LPUART_STAT) & 0xFFFF);

        case TTO_DATA:
        case TTO_EVENT:
            break;

        default:
            return 0;
    }

    if (dev_mx8->usedma) {
        pthread_mutex_lock(&dev_mx8->mutex);
        if (dev_mx8->tx_xfer_active) {
            /* TX DMA transfer is active so wait for the transfer to complete before starting a new transfer */
            pthread_mutex_unlock(&dev_mx8->mutex);
            return 0;
        } else {
            while((bup->cnt > 0) && (byte_cnt < dev_mx8->tx_dma.xfer_size)) {
                if ((dev_mx8->tty.flags & (OHW_PAGED | OSW_PAGED)) && !(dev_mx8->tty.xflags & OSW_PAGED_OVERRIDE)) {
                    break;
                }

                if ((dev_mx8->tty.c_oflag & OPOST) || (dev_mx8->tty.xflags & OSW_PAGED_OVERRIDE)) {
                    /*
                     * Get the next character to print from the output buffer
                     */
                    dev_lock(&dev_mx8->tty);
                    ch = tto_getchar(&dev_mx8->tty);
                    dev_unlock(&dev_mx8->tty);
                    dev_mx8->tx_dma.buf[byte_cnt++] = ch;

                    /*
                     * Clear the OSW_PAGED_OVERRIDE flag as we only want
                     * one character to be transmitted in this case.
                     */
                    if (dev_mx8->tty.xflags & OSW_PAGED_OVERRIDE) {
                        atomic_clr (&dev_mx8->tty.xflags, OSW_PAGED_OVERRIDE);
                    }

                } else {
                    int buf_n, first_pass;
                    dev_lock(&dev_mx8->tty);
                    buf_n = min((int)bup->cnt, (int)(dev_mx8->tx_dma.xfer_size - byte_cnt));

                    first_pass = &bup->buff[bup->size] - bup->tail;
                    if (buf_n <= first_pass) {
                        memcpy(dev_mx8->tx_dma.buf + byte_cnt, bup->tail, (size_t)buf_n);
                        bup->tail += buf_n;
                        if (bup->tail == &bup->buff[bup->size]) {
                            bup->tail = bup->buff;
                        }
                    } else {
                        memcpy(dev_mx8->tx_dma.buf + byte_cnt, bup->tail, (size_t)first_pass);
                        memcpy(dev_mx8->tx_dma.buf + byte_cnt + first_pass, bup->buff, (size_t )(buf_n - first_pass));
                        bup->tail = bup->buff + (buf_n - first_pass);
                    }
                    bup->cnt -= (uint32_t)buf_n;
                    byte_cnt += (uint32_t)buf_n;
                    dev_unlock (&dev_mx8->tty);
                }
            }
            dev_lock(&dev_mx8->tty);
            if (byte_cnt && !(dev_mx8->tty.flags & (OHW_PAGED | OSW_PAGED))) {
                /* Prepare TX DMA info structure */
                lpuart_prep_tx_dma_transfer(dev_mx8, &tinfo, &src_dma_addr, &dst_dma_addr, byte_cnt);
                dev_mx8->tx_xfer_active = TRUE;
                byte_cnt = 0;
                dev_unlock(&dev_mx8->tty);

                /* Set up DMA TX transfer */
                dev_mx8->edmafuncs->setup_xfer(dev_mx8->tx_dma.dma_chn, &tinfo);

                /* Start DMA TX transfer */
                dev_mx8->edmafuncs->xfer_start(dev_mx8->tx_dma.dma_chn);
            } else {
                dev_unlock(&dev_mx8->tty);
            }
        }
        pthread_mutex_unlock(&dev_mx8->mutex);
    } else {
        /* non-DMA */
        while ((bup->cnt > 0) && ((in32(base + IMX_LPUART_STAT) & IMX_LPUART_STAT_TDRE_MASK) != 0)) {
            unsigned int error;
            /*
             * If the OSW_PAGED_OVERRIDE flag is set then allow
             * transmit of character even if output is suspended via
             * the OSW_PAGED flag. This flag implies that the next
             * character in the obuf is a software flow control
             * character (STOP/START).
             * Note: tx_inject sets it up so that the control
             *       character is at the start (tail) of the buffer.
             */
            if ((dev_mx8->tty.flags & (OHW_PAGED|OSW_PAGED)) && !(dev_mx8->tty.xflags & OSW_PAGED_OVERRIDE)) {
                break;
            }

            /*
             * Get the next character to print from the output buffer
             */
            dev_lock(&dev_mx8->tty);
            ch = tto_getchar(&dev_mx8->tty);
            dev_unlock(&dev_mx8->tty);

            dev_mx8->tty.un.s.tx_tmr = iochar_tick_cnt(150, &error);   /* Timeout 150ms */
            if (error > TICKSIZE_ERR_TOLERANCE) {
                slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: %s TX timer deviation = %u ms",
                                            __func__, dev_mx8->tty.name, error);
            }
            out32(base + IMX_LPUART_DATA, (uint32_t)ch);

            /* Clear the OSW_PAGED_OVERRIDE flag as we only want
             * one character to be transmitted in this case.
             */
            if (dev_mx8->tty.xflags & OSW_PAGED_OVERRIDE) {
                atomic_clr(&dev_mx8->tty.xflags, OSW_PAGED_OVERRIDE);
                break;
            }
        }
        if (!(dev_mx8->tty.flags & (OHW_PAGED|OSW_PAGED)) && (bup->cnt)) {
            cr1 = in32(base + IMX_LPUART_CTRL);
            out32(base + IMX_LPUART_CTRL, cr1 | IMX_LPUART_CTRL_TIE_MASK);
        }
    }

    return (tto_checkclients(&dev_mx8->tty));
}

/*FUNCTION**********************************************************************
 *
 * Function Name : LPUART_HAL_SetBaudRate
 * Description   : Configures the LPUART baud rate.
 * In some LPUART instances the user must disable the transmitter/receiver
 * before calling this function.
 * Generally, this may be applied to all LPUARTs to ensure safe operation.
 *
 *END**************************************************************************/
/**
 * Calculates the baudrate and initializes BAU rate register according to the desired baudrate.
 *
 * @param dev             Pointer to a device structure.
 * @param src_clk_In_hz LPUART input clock source in HZ.
 * @param desired_baudrate Desired baud rate.
 */
static void lpuart_setbaudrate(DEV_UART *const dev, const uint32_t src_clk_In_hz, const uint32_t desired_baudrate)
{
    const uintptr_t base = dev->base;
    uint16_t sbr, sbr_temp, i;
    uint32_t osr, temp_diff, calculated_baud, baud_diff;
    uint32_t baud_reg;

    /* This lpuart instantiation uses a slightly different baud rate calculation
     * The idea is to use the best OSR (over-sampling rate) possible
     * Note, osr is typically hard-set to 16 in other lpuart instantiations
     * First calculate the baud rate using the minimum OSR possible (4) */
    osr = 4;
    sbr = (uint16_t)(src_clk_In_hz / (desired_baudrate * osr));
    calculated_baud = (src_clk_In_hz / (osr * sbr));

    if (calculated_baud > desired_baudrate) {
        baud_diff = calculated_baud - desired_baudrate;
    } else {
        baud_diff = desired_baudrate - calculated_baud;
    }

    /* Loop to find the best osr value possible, one that generates minimum baud_diff
     * iterate through the rest of the supported values of osr */
    for (i = 5; i <= 32; i++) {
        /* Calculate the temporary sbr value   */
        sbr_temp = (uint16_t)(src_clk_In_hz / (desired_baudrate * i));
        /* Calculate the baud rate based on the temporary osr and sbr values */
        calculated_baud = (src_clk_In_hz / (uint32_t)(i * sbr_temp));

        if (calculated_baud > desired_baudrate) {
            temp_diff = calculated_baud - desired_baudrate;
        } else {
            temp_diff = desired_baudrate - calculated_baud;
        }

        if (temp_diff <= baud_diff) {
            baud_diff = temp_diff;
            osr = i;        /* Update and store the best osr value calculated */
            sbr = sbr_temp;  /* Update store the best sbr value calculated */
        }
    }

    /* Check to see if actual baud rate is within 3% of desired baud rate
     * based on the best calculate osr value */
    if (baud_diff < ((desired_baudrate / 100) * 3)) {
        /* Acceptable baud rate, check if osr is between 4x and 7x oversampling.
         * If so, then "BOTHEDGE" sampling must be turned on */
        baud_reg = in32(base + IMX_LPUART_BAUD);
        if ((osr > 3) && (osr < 8)) {
            baud_reg |= IMX_LPUART_BAUD_BOTHEDGE_MASK;
        }

        /* Program the osr value (bit value is one less than actual value) to the temporary baud_reg variable */
        baud_reg &= ~IMX_LPUART_BAUD_OSR_MASK;
        baud_reg |= ((osr - 1) << IMX_LPUART_BAUD_OSR_SHIFT);

        /* Write the sbr value to the temporary baud_reg variable */
        baud_reg &= ~IMX_LPUART_BAUD_SBR_MASK;
        baud_reg |= ((sbr) << IMX_LPUART_BAUD_SBR_SHIFT);

        /* Write the baud_reg variable into the IMX_LPUART_BAUD register */
        out32(dev->base + IMX_LPUART_BAUD, baud_reg);
    } else {
        /* Unacceptable baud rate difference of more than 3% */
        if (dev->tty.verbose >= 5) {
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "serial: Unacceptable baud rate difference of more than 3%% for device %s", dev->tty.name);
        }
    }
}


/**
 * Configures registers that can be changed dynamically at runtime (baud, parity, stop bits, etc.).
 *
 * @param dev Pointer to a device structure.
 */
void ser_stty(DEV_UART *dev)
{
    const uintptr_t base = dev->base;
    uint32_t  ctrl_reg, baud_reg, stat_reg;
    uint32_t  timeout;

    if (dev->usedma) {
        /* Wait for DMA transmission complete flag */
        timeout = 100000;
        while (dev->tx_xfer_active && timeout) {
            timeout--;
        }
    }

    /* Wait for LPUART to finish transmission and reception */
    timeout = 100000;
    while (!(in32(dev->base + IMX_LPUART_FIFO) & IMX_LPUART_FIFO_TXEMPT_MASK) &&
           !(in32(dev->base + IMX_LPUART_FIFO) & IMX_LPUART_FIFO_RXEMPT_MASK) &&
           !(in32(dev->base + IMX_LPUART_STAT) & IMX_LPUART_STAT_TC_MASK) &&
           !(in32(dev->base + IMX_LPUART_STAT) & IMX_LPUART_STAT_TDRE_MASK) && timeout) {
        timeout--;
    }

    /* Disable LPUART receiver & transmitter */
     ctrl_reg = in32(dev->base + IMX_LPUART_CTRL) & (~(IMX_LPUART_CTRL_RE_MASK | IMX_LPUART_CTRL_TE_MASK));
     out32(dev->base + IMX_LPUART_CTRL, ctrl_reg);

    /* Clear status flags */
    stat_reg = in32(dev->base + IMX_LPUART_STAT) |
             (IMX_LPUART_STAT_LBKDIF_MASK |
              IMX_LPUART_STAT_RXEDGIF_MASK |
              IMX_LPUART_STAT_IDLE_MASK |
              IMX_LPUART_STAT_OR_MASK |
              IMX_LPUART_STAT_NF_MASK |
              IMX_LPUART_STAT_FE_MASK |
              IMX_LPUART_STAT_PF_MASK |
              IMX_LPUART_STAT_MA1F_MASK |
              IMX_LPUART_STAT_MA2F_MASK);
    out32(dev->base + IMX_LPUART_STAT, stat_reg);

     /*
     * Check hardware flow control setting
     * NOTE: On this hardware CTS is the output and RTS is the input.
     * Therefore the CTS output is responsible for input flow control, and the
     * RTS input is responsible for output flow control.
     */
    dev->modir = in32(base + IMX_LPUART_MODIR);
    /* Check if we need to enable or disable CTS */
    if ((dev->tty.c_cflag & IHFLOW) && !(dev->modir & IMX_LPUART_MODIR_TXCTSE_MASK)) {
        /*
         * If input flow control is enabled CTS (i.e. the UART
         * toggles the CTS output based on the RX/input buffer level)
         */
        dev->modir |= IMX_LPUART_MODIR_TXCTSE_MASK;
        out32(base + IMX_LPUART_MODIR, dev->modir);
    } else if (!(dev->tty.c_cflag & IHFLOW) && (dev->modir & IMX_LPUART_MODIR_TXCTSE_MASK)) {
        /* If input flow control is disabled then disable CTS */
        dev->modir &= ~(IMX_LPUART_MODIR_TXCTSE_MASK);
        out32(base + IMX_LPUART_MODIR, dev->modir);
    } else {
        ; /* No action */
    }

    /* Check if the transmitter should transmit based or the RTS input, or ignore the RTS input */
    if ((dev->tty.c_cflag & OHFLOW) && !(dev->modir & IMX_LPUART_MODIR_RXRTSE_MASK)) {
        /* If output flow control is enable dthen disable RTS */
        dev->modir |= IMX_LPUART_MODIR_RXRTSE_MASK;     /* Enable RTS */
        out32(base + IMX_LPUART_MODIR, dev->modir);
    } else if (!(dev->tty.c_cflag & OHFLOW) && (dev->modir & IMX_LPUART_MODIR_RXRTSE_MASK)) {
        dev->modir &= ~(IMX_LPUART_MODIR_RXRTSE_MASK);  /* Disable RTS */
        out32(base + IMX_LPUART_MODIR, dev->modir);
    } else {
        ; /* No action */
    }

    /* Calculate and set the baudrate */
    lpuart_setbaudrate(dev, dev->clk, (uint32_t)dev->tty.baud);

    ctrl_reg = in32(base + IMX_LPUART_CTRL);
    dev->ctrl = ctrl_reg;
    /* Set 8-bits LPUART mode */
    ctrl_reg &= ~IMX_LPUART_CTRL_M_MASK;
    switch (dev->tty.c_cflag & CSIZE) {
        case CS8:
            /* Set 8-bits data width */
            ctrl_reg &= ~IMX_LPUART_CTRL_M7_MASK;
            break;
        case CS7:
            /* Set 7-bits data width */
            ctrl_reg |= IMX_LPUART_CTRL_M7_MASK;
            break;
        default:
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: error unsupported csize(%d)",
                            __func__, dev->tty.c_cflag & CSIZE);
            break;
    }

    /* Stop bits */
    baud_reg = in32(base + IMX_LPUART_BAUD) & ~IMX_LPUART_BAUD_M10_MASK;
    if (dev->tty.c_cflag & CSTOPB) {
        /* 2 stop bits */
        baud_reg |= IMX_LPUART_BAUD_SBNS_MASK;
    } else {
        /* 1 stop bit */
        baud_reg &= ~IMX_LPUART_BAUD_SBNS_MASK;
    }
    out32(base + IMX_LPUART_BAUD, baud_reg);

    /* Parity */
    ctrl_reg &= ~(IMX_LPUART_CTRL_PE_MASK | IMX_LPUART_CTRL_PT_MASK);
    if (dev->tty.c_cflag & PARENB) {
        /* Enable parity */
        ctrl_reg |= IMX_LPUART_CTRL_PE_MASK;
        if (dev->tty.c_cflag & PARODD) {
            /* Set odd parity */
            ctrl_reg |= IMX_LPUART_CTRL_PT_MASK;
        }
        /* Set number of data bits */
        switch (dev->tty.c_cflag & CSIZE) {
            case CS8:
                /* Set 8-bits data width + parity bit (9-bits in total)*/
                ctrl_reg &= ~IMX_LPUART_CTRL_M7_MASK;
                ctrl_reg |= IMX_LPUART_CTRL_M_MASK;
                break;
            case CS7:
                /* Set 7-bits data width + parity bit (8-bits in total)*/
                ctrl_reg &= ~IMX_LPUART_CTRL_M7_MASK;
                ctrl_reg &= ~IMX_LPUART_CTRL_M_MASK;
                break;
            default:
                slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: error unsupported csize(%d)",
                            __func__, dev->tty.c_cflag & CSIZE);
                break;

        }
    }

    /* Set LPUART control register */
    out32(base + IMX_LPUART_CTRL, ctrl_reg);

    if (dev->usedma) {
        /* Enable RX DMA and TX DMA */
        baud_reg = in32(dev->base + IMX_LPUART_BAUD);
        baud_reg |= (IMX_LPUART_BAUD_RDMAE_MASK | IMX_LPUART_BAUD_TDMAE_MASK | IMX_LPUART_BAUD_RIDMAE_MASK);
        out32(dev->base + IMX_LPUART_BAUD, baud_reg);
    } else {
        /* Enable Receiver Ready Interrupt */
        ctrl_reg = in32(base + IMX_LPUART_CTRL);
        out32(base + IMX_LPUART_CTRL, (ctrl_reg | IMX_LPUART_CTRL_RIE_MASK));
    }

    /* Enable Transmitter and Receiver */
    ctrl_reg = in32(base + IMX_LPUART_CTRL);
    dev->ctrl = ctrl_reg;
    out32(base + IMX_LPUART_CTRL, ctrl_reg | (IMX_LPUART_CTRL_RE_MASK | IMX_LPUART_CTRL_TE_MASK));
}


/**
 * Check whether a device has drained.
 *
 * @param dev Pointer to a tty device structure.
 * @param count
 *
 * @return Execution status
 * @retval 1 Device has drained.
 * @retval 0 Device has not drained.
 */
int drain_check (TTYDEV *const dev, uintptr_t * count)
{
    const TTYBUF *const bup = &dev->obuf;
    DEV_UART *const dev_mx8 = (DEV_UART *) dev;
    int drain_size = 0;

    if (dev_mx8->usedma) {
        /* if the device has DRAINED, return 1 */
        if ((bup->cnt == 0) &&
            !dev_mx8->tx_xfer_active &&
            (in32(dev_mx8->base + IMX_LPUART_STAT) & IMX_LPUART_STAT_TC_MASK) &&
            (in32(dev_mx8->base + IMX_LPUART_FIFO) & IMX_LPUART_FIFO_TXEMPT_MASK)) {
            return 1;
        }
        /* Set drain_size */
        drain_size = DMA_XFER_SIZE + FIFO_SIZE;
    } else {
        /* If the device has DRAINED, return 1 */
        if ((bup->cnt == 0) &&
            (in32(dev_mx8->base + IMX_LPUART_STAT) & IMX_LPUART_STAT_TC_MASK) &&
            (in32(dev_mx8->base + IMX_LPUART_FIFO) & IMX_LPUART_FIFO_TXEMPT_MASK)) {
            return 1;
        }
        /* Set drain_size */
        drain_size = FIFO_SIZE;
    }


    /* If the device has not DRAINED, set a timer based on 50ms counts
     * wait for the time it takes for one character to be transmitted
     * out the shift register.  We do this dynamically since the
     * baud rate can change.
     */
    if (count != NULL) {
        *count = (uintptr_t)((dev->baud == 0) ? 0 : ((IO_CHAR_DEFAULT_BITSIZE * drain_size) / dev->baud + 1));
    }
    return 0;
}


/** @} */ /* end of devc */
