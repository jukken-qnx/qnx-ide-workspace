/*
 * Copyright (c) 2016, 2023-2025, BlackBerry Limited.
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
 * @file       src/hardware/devc/sermx8/options.c
 * @addtogroup devc
 * @{
 */

#define MSG_LEN 100

/**
 * Specify parameters for default devices from hwi_info tags. dev_base arguments is used
 * to search a device in hwi info table.
 *
 * @param dip      Pointer to a tty device structure.
 * @param dev_base Base address of an LPUART device.
 *
 * @return Execution status.
 */
static int query_hwi_dev_by_base_address(TTYINIT_UART *dip, const unsigned dev_base)
{
    const int hwi_dev_num = hwi_find_num_units("uart");
    unsigned  hwi_off;
    int       idx;

    for (idx = 0; idx < hwi_dev_num; idx++) {
        hwi_off = hwi_find_device("uart", (unsigned)idx);
        if (hwi_off != HWI_NULL_OFF) {
            const hwi_tag *const tag_location = hwi_tag_find(hwi_off, HWI_TAG_NAME_location, NULL);
            if ((tag_location != NULL) && (tag_location->location.base == dev_base)) {
                /* Found a device with a base address specified by the argument dev_base.
                 * Update device info structure by values from hwi table - update if not already set.
                 */
                /* Peripheral input clock - update if not already set */
                const hwi_tag *const tag_inputclk = hwi_tag_find(hwi_off, HWI_TAG_NAME_inputclk, NULL);
                if ((tag_inputclk != NULL) && (dip->tty.clk == 0)) {
                    dip->tty.clk = tag_inputclk->inputclk.clk;
                }
                /* Peripheral base address - update if not already set */
                if (dip->tty.port == 0) {
                    dip->tty.port = tag_location->location.base;
                }
                /* IRQ vector number - update if not already set */
                const hwi_tag *const tag_irq = hwi_tag_find(hwi_off, HWI_TAG_NAME_irq, NULL);
                if ((tag_irq != NULL) && (dip->tty.intr == (unsigned)-1)) {
                    dip->tty.intr = tag_irq->irq.vector;
                }

                if (dip->usedma) {
                    /* RX DMA channel code - update if not already set*/
                    unsigned  tag_idx = 0;
                    const hwi_tag *tag_dma = hwi_tag_find(hwi_off, HWI_TAG_NAME_dma, &tag_idx);
                    if ((tag_dma != NULL) && (dip->rx_dma_evt == -1)) {
                        dip->rx_dma_evt = (int)tag_dma->dma.chnl;
                    } else {
                        (void)fprintf(stderr, "Unable to find RX DMA channel, continuing in non-DMA mode.\n");
                        dip->usedma = 0;
                    }
                    /* Get TX DMA channel code from hwi table. Update a device structure only if it has not been not set yet. */
                    tag_dma = hwi_tag_find(hwi_off, HWI_TAG_NAME_dma, &tag_idx);
                    if ((tag_dma != NULL) && (dip->tx_dma_evt == -1)) {
                        dip->tx_dma_evt = (int)tag_dma->dma.chnl;
                    } else {
                        (void)fprintf(stderr, "Unable to find TX DMA channel, continuing in non-DMA mode.\n");
                        dip->usedma = 0;
                    }
                }
                return 1;
            }
        }
    }

    /* No device found with a base address specified by the argument dev_base found. */
    return 0;
}


/**
 * Parse input options and set device parameters.
 *
 * @param argc The count of total command line arguments passed to executable on execution.
 * @param argv The array of character string of each command line argument passed to executable on execution.
 * *
 * @return Number of ports.
 */
unsigned ser_options(const int argc, char *argv[], uint8_t *const smmu_ports_created)
{
    int         opt;
    int         numports = 0;
    int32_t     ret;
    unsigned    rx_fifo_wm = RX_FIFO_WM_DEF;
    unsigned    tx_fifo_wm = TX_FIFO_WM_DEF;

    static TTYINIT_UART devinit = {
        .tty = {
                .port = 0,
                .port_shift = 0,
                .intr = (unsigned)-1,
                .baud = 115200,
                .isize = 2048,
                .osize = 2048,
                .csize = 256,
                .c_cflag = 0,
                .c_iflag = 0,
                .c_lflag = 0,
                .c_oflag = 0,
                .fifo = 0,
                .clk = 0,
                .div = 16,
                .name = "/dev/ser",
                .reserved1 = NULL,
                .reserved2 = 0,
                .verbose = 0,
                .highwater = 0,
                .logging_path = "",
                .lflags = 0,
                .unit = 1
        },
        .usedma = 0,
        .rx_dma_evt = -1,
        .tx_dma_evt = -1,
        .rx_idle_cnt = 2, // rx_idle_cnt = 4 characters
        .usesmmu = 0,
        .dl_path = "libdma-edma.so"
    };

    /*
     * Initialize the devinit to raw mode
     */
    ttc(TTC_INIT_RAW, &devinit, 0);

    while (optind < argc) {
        /*
         * Process dash options.
         * Options already used by io-char (do not use these!): b,c,e,E,f,F,s,S,C,I,O,o,u,v
         */
        while ((opt = getopt(argc, argv, IO_CHAR_SERIAL_OPTIONS "t:T:d:l:")) != -1) {
            switch (ttc(TTC_SET_OPTION, &devinit, opt)) {
                case 't':
                    rx_fifo_wm = (unsigned)strtoul(optarg, NULL, 0);
                    if ((rx_fifo_wm >= MAX_FIFO_SIZE) || (rx_fifo_wm == 0)) {
                        fprintf(stderr, "Rx FIFO Watermark must be less than MAX FIFO size %d and greater than 0.\n", MAX_FIFO_SIZE);
                        fprintf(stderr, "Using Rx FIFO size of %d\n", RX_FIFO_WM_DEF);
                        rx_fifo_wm = RX_FIFO_WM_DEF;
                    }
                    break;

                case 'T':
                    tx_fifo_wm = (unsigned)strtoul(optarg, NULL, 0);
                    if (tx_fifo_wm >= MAX_FIFO_SIZE) {
                        fprintf(stderr, "Tx FIFO Watermark must be less than MAX FIFO size %d.\n", MAX_FIFO_SIZE);
                        fprintf(stderr, "Using Tx FIFO size of %d\n", TX_FIFO_WM_DEF);
                        tx_fifo_wm = TX_FIFO_WM_DEF;
                    }
                    break;

                case 'd':
                    devinit.usedma = 1;
                    if ((optarg != NULL) && (*optarg == ',')) {
                        char lib_name[MAX_DL_BUF_SIZE - 10U];
                        strlcpy(lib_name, optarg + 1, (MAX_DL_BUF_SIZE - 10U));
                        ret = snprintf(devinit.dl_path, MAX_DL_BUF_SIZE, "libdma-%s.so", lib_name);
                        if (ret < 0) {
                            char msg_buff[MSG_LEN];
                            int32_t error_num;
                            error_num = strerror_r(errno, msg_buff, MSG_LEN);
                            if (error_num == 0) {
                                fprintf(stderr, "Failed to generate lib name(%s)\n", msg_buff);
                            } else {
                                fprintf(stderr, "Failed to generate lib name(%d)\n", error_num);
                            }
                        }
                    }
                    break;

                case 'l':
                    const unsigned rx_idle_chars = (unsigned)strtoul(optarg, NULL, 0);
                    if ((rx_idle_chars == 0) || (rx_idle_chars > 128)) {
                        fprintf(stderr, "Idle characters is out of range(%d) - default to (%d)\n", rx_idle_chars, devinit.rx_idle_cnt);
                    } else if(__builtin_popcount(rx_idle_chars) == 1) { /*Make sure it is a power of 2 */
                        devinit.rx_idle_cnt =__builtin_ctz(rx_idle_chars);
                    } else {
                        fprintf(stderr, "Unsupported number of idle characters (%d) - default to (%d)\n", rx_idle_chars, devinit.rx_idle_cnt);
                    }
                    break;

                default:
                    break;

            }
        }

        devinit.tty.fifo = (rx_fifo_wm << RX_FIFO_SHIFT) | (tx_fifo_wm << TX_FIFO_SHIFT);

        /*
         * Process ports and interrupts.
         */
        while ((optind < argc) && (*argv[optind] != '-')) {
            optarg = argv[optind];
            devinit.tty.port = strtoul(optarg, &optarg, 16);
            if (*optarg == ',') {
                devinit.tty.intr = (unsigned)strtoul(optarg + 1, &optarg, 0);
            }

            if ((devinit.tty.port != 0) && (devinit.tty.intr != (unsigned)-1)) {
                if (devinit.usedma) {
                    /* Set/clear the SMMU flag */
                    if (ttyctrl.flags & USE_SMMU) {
                        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "%s: SMMU ON", __FUNCTION__);
                        devinit.usesmmu = 1;
                    } else {
                        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "%s: SMMU OFF", __FUNCTION__);
                        devinit.usesmmu = 0;
                    }
                } else {
                    if (ttyctrl.flags & USE_SMMU) {
                        ttyctrl.flags &= ~USE_SMMU;
                        devinit.usesmmu = 0;
                        fprintf(stderr, "SMMU is not supported in non-DMA mode, continuing in non-SMMU mode.\n");
                    }
                }

                /* Get information from hwi table and update the device init structure */
                query_hwi_dev_by_base_address(&devinit, (unsigned)devinit.tty.port);
                /* Create device */
                create_device(&devinit, smmu_ports_created);
                devinit.tty.unit++;
                ++numports;
            }
            ++optind;
        }
    }

    return numports;
}


/** @} */ /* end of devc */
