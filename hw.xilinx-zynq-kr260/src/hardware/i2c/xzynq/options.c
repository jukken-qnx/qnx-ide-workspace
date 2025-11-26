/*
 * Copyright 2018, 2023 BlackBerry Limited.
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

#include "proto.h"

int xzynq_options(xzynq_dev_t *dev, int argc, char *argv[]) {
    int c;
    int prev_optind;
    int done = 0;

    /* defaults */
#ifdef VARIANT_versal
    dev->intr = VERSAL_PS_LPD_I2C0_IRQ;
    dev->physbase = VERSAL_PS_LPD_I2C0_BASE_ADDR;
    dev->reglen = VERSAL_PS_LPD_I2C_REG_SIZE;
#else
    dev->intr = MPSOC_IRQ_I2C2;
    dev->physbase = MPSOC_XIICPS2_BASE_ADDR;
    dev->reglen = MPSOC_XIICPS_REG_SIZE;
#endif
    dev->iid = -1;
    dev->verbose = _SLOG_ERROR;
    dev->ref_clk = 0;
    dev->ignore_clock_driver = 0;

    while (!done) {
        prev_optind = optind;
        c = getopt(argc, argv, "i:p:vc:C:");
        switch (c) {
        case 'i':
            dev->intr = (int)strtol(optarg, &optarg, 0);
            break;

        case 'p':
            dev->physbase = (unsigned int)strtoul(optarg, &optarg, 0);
            break;

        case 'v':
            dev->verbose++;
            break;

        case 'c':
            if (dev->ignore_clock_driver) {
                i2c_slogf(dev->verbose, _SLOG_ERROR,
                    "%s: The '-c' option cannot be used alongside '-C'.",
                    __FUNCTION__);
                return -1;
            }
            dev->ref_clk = (unsigned int)strtoul(optarg, &optarg, 0);
            break;

        case 'C':
            if ((dev->ref_clk) && (dev->ignore_clock_driver == 0)) {
                i2c_slogf(dev->verbose, _SLOG_ERROR,
                    "%s: The '-C' option cannot be used alongside '-c'.",
                    __FUNCTION__);
                return -1;
            }
            dev->ignore_clock_driver = 1;
            dev->ref_clk = (unsigned int)strtoul(optarg, &optarg, 0);
            break;

        case '?':
            if (optopt == '-') {
                ++optind;
                break;
            }
            return -1;

        case -1:
            if (prev_optind < optind) {
                return -1;
            }

            if (argv[optind] == NULL) {
                done = 1;
                break;
            }
            if (*argv[optind] != '-') {
                ++optind;
                break;
            }
            return -1;

        case ':':
        default:
            return -1;
        }
    }

    return 0;
}
