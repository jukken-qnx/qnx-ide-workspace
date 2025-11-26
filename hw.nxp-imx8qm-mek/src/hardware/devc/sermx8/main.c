/*
 * Copyright (c) 2016, 2025, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017 NXP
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

/**
 * @file       src/hardware/devc/sermx8/main.c
 * @addtogroup devc
 * @{
 */

#include <secpol/ids.h>
#include <sys/procmgr.h>
#include "proto.h"
#include "smmu.h"

static uint8_t smmu_port_count = 0;

/* Called from io-char's cleanup thread */
int dev_cleanup(TTYDEV * const dev)
{
    DEV_UART *const dev_mx8 = (DEV_UART *)dev;

    slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_ERROR, "%s: Cleaning up device %s", __FUNCTION__, dev->name);

    if (dev_mx8->usedma) {
        dev_mx8->edmafuncs->xfer_abort(dev_mx8->rx_dma.dma_chn);
        dev_mx8->edmafuncs->xfer_abort(dev_mx8->tx_dma.dma_chn);
        dev_mx8->edmafuncs->free_buffer(dev_mx8->rx_dma.dma_chn, &dev_mx8->rx_dma.dma_addr);
        dev_mx8->edmafuncs->free_buffer(dev_mx8->tx_dma.dma_chn, &dev_mx8->tx_dma.dma_addr);
        dev_mx8->edmafuncs->channel_release(dev_mx8->rx_dma.dma_chn);
        dev_mx8->edmafuncs->channel_release(dev_mx8->tx_dma.dma_chn);
        dev_mx8->edmafuncs->fini();
        my_detach_pulse(&dev_mx8->rx_dma.pulse);
        my_detach_pulse(&dev_mx8->tx_dma.pulse);
        if (dev_mx8->usesmmu) {
            smmu_port_count--;
            smmu_obj_destroy(dev_mx8->smmu_obj);
            if ( smmu_port_count == 0 ) {
                smmu_fini();
            }
        }
    } else {
        if (dev_mx8->intr != -1) {
            ser_detach_intr(dev_mx8);
        }
    }

    return EOK;
}

int
main(const int argc, char *argv[])
{
    ttyctrl.max_devs = 6;
    ttyctrl.flags |= CREATE_CLEANUP_THREAD;
    ttc(TTC_INIT_PROC, &ttyctrl, 24);

    if (ser_options(argc, argv, &smmu_port_count) == 0) {
        fprintf(stderr, "%s: No serial ports found\n", argv[0]);
        exit(0);
    }

    ttc(TTC_INIT_START, &ttyctrl, 0);

    return 0;
}


/** @} */ /* end of devc */
