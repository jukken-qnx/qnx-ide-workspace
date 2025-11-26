/*
 * Copyright 2018, 2023, BlackBerry Limited.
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
 */

#include "externs.h"

/* open() ... */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <hw/xzynq_clk.h>

unsigned
options(int argc, char *argv[])
{
    int            opt;
    int            numports = 0;
    unsigned       fdel;
    int            real_clk_opt = 1;
    unsigned       rx_fifo = 32;    // default
    unsigned       tx_fifo = 32;    // default
    TTYINIT_XZYNQ  devinit = {
        {
            .port = 0,
            .port_shift = 0,
            .intr = 0,
            .baud = 115200,
            .isize = 2048,
            .osize = 2048,
            .csize = 256,
            .c_cflag = 0,
            .c_iflag = 0,
            .c_lflag = 0,
            .c_oflag = 0,
            .fifo = 0,
            .clk = 100000000,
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
        .flow_delay = 0,
    };
    clk_freq_t clk_freq;
    int fd, err;

    /*
     * Initialize the devinit to raw mode
     */
    ttc(TTC_INIT_RAW, &devinit, 0);

    while (optind < argc) {
        /*
         * Process dash options.
         */
        while ((opt = getopt(argc, argv, IO_CHAR_SERIAL_OPTIONS "t:T:r:l:")) != -1) {
            switch (ttc(TTC_SET_OPTION, &devinit, opt)) {
                case 't':
                    rx_fifo = (unsigned)strtoul(optarg, NULL, 0);
                    if (rx_fifo > FIFO_SIZE) {
                        DEVC_SLOG_WARNING("RX FIFO trigger level must be < %d. Using default RX FIFO trigger level of 32", FIFO_SIZE);
                        rx_fifo = 32;
                    }
                    break;

                case 'T':
                    tx_fifo = (unsigned)strtoul(optarg, NULL, 0);
                    if (tx_fifo > FIFO_SIZE) {
                        DEVC_SLOG_WARNING("TX FIFO trigger level must be < %d. Using default TX FIFO trigger level of 32", FIFO_SIZE);
                        tx_fifo = 32;
                    }
                    break;

                case 'r':
                    real_clk_opt = (int)strtoul(optarg, NULL, 0);
                    break;

                case 'l':
                    fdel = (unsigned)strtoul(optarg, NULL, 0);
                    /* Although the TRM lists the valid range of FDEL as 4 to 65535,
                     * we need to the limit the max value to the max fifo size for this
                     * controller.
                     * */
                    if ((fdel < 4) || (fdel > FIFO_SIZE)) {
                        DEVC_SLOG_WARNING("Invalid flow_delay parameter (%d)\n", fdel);
                    } else {
                        devinit.flow_delay = fdel;
                    }
                    break;
                default:
                    break;
            }
        }

        devinit.tty.fifo = (int)(rx_fifo | (tx_fifo << 10));

        /*
         * Process ports and interrupts.
         */
        while ((optind < argc) && (*argv[optind] != '-')) {
            optarg = argv[optind];
            devinit.tty.port = strtoul(optarg, &optarg, 16);
            if (*optarg == ',') {
                devinit.tty.intr = (unsigned)strtoul(optarg + 1, &optarg, 0);
            }

            if ((devinit.tty.port != 0) && ((int)devinit.tty.intr != -1)) {
                create_device(&devinit);
                devinit.tty.unit++;
                ++numports;
            }
            ++optind;
        }
    }

    /*
     * Set the real clock of UART
     */
    if (real_clk_opt) {
        fd = open("/dev/clock", O_RDWR);
        if (fd == -1) {
            DEVC_SLOG_WARNING("Can't attach to /dev/clock manager. Using default clocks");
        } else {
            clk_freq.freq = (unsigned)devinit.tty.clk;
            clk_freq.id = XZYNQ_UART0_CTRL;

            /* Set UART0 control clock */
            err = devctl(fd, DCMD_CLOCK_SET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
            if (err) {
               DEVC_SLOG_ERROR("UART0 SET devctl failed: %s", strerror(errno));
            }

            /* Get UART0 control clock */
            err = devctl(fd, DCMD_CLOCK_GET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
            if (err) {
                DEVC_SLOG_ERROR("UART GET devctl failed: %s", strerror(errno));
            }

            if (clk_freq.freq == (unsigned long)-1) {
                DEVC_SLOG_ERROR("/dev/clock: Invalid frequency (-1)");
            } else {
                /* Set real frequency */
                DEVC_SLOG_INFO("/dev/clock: Frequency returned from /dev/clock: %d Hz", clk_freq.freq);
                devinit.tty.clk = (int)clk_freq.freq;
            }

            /* Set UART1 control clock */
            clk_freq.freq = (unsigned)devinit.tty.clk;
            clk_freq.id = XZYNQ_UART1_CTRL;
            err = devctl(fd, DCMD_CLOCK_SET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);

            if (err) {
                DEVC_SLOG_ERROR("UART1 SET devctl failed: %s", strerror(errno));
            }

            /* Get UART1 control clock */
            err = devctl(fd, DCMD_CLOCK_GET_FREQ, &clk_freq, sizeof(clk_freq_t), NULL);
            if (err) {
                DEVC_SLOG_ERROR("UART GET devctl failed: %s", strerror(errno));
            }

            if (clk_freq.freq == (unsigned long)-1) {
                DEVC_SLOG_ERROR("/dev/clock: Invalid frequency (-1)");
            } else {
                /* Set real frequency */
                DEVC_SLOG_INFO("/dev/clock: Frequency returned from /dev/clock: %d Hz", clk_freq.freq);
                devinit.tty.clk = (int)clk_freq.freq;
            }

            close(fd);
        }
    }

    return numports;
}
