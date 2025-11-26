/*
 * Copyright 2016, 2022-2025, BlackBerry Limited.
 * Copyright 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2021, 2023-2025 NXP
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

#ifndef _EDMA_IRQ_H_INCLUDED
#define _EDMA_IRQ_H_INCLUDED

#include <stdint.h>
#include <pthread.h>

#define MSG_LEN 100
#define DMA_EDMA_DEFAULT_TPRIO  21

typedef enum {
    DMA_CHN_START,
    DMA_CHN_STOP
} edma_channel_event_t;

typedef int32_t (*irq_handler)(void *const handle, const struct sigevent *const event);
typedef int32_t (*error_handler)(void *const handle, struct sigevent *const event, const int32_t err);

typedef struct {
    int32_t                    tprio;           /**< Dma IRQ thread priority */
    uint64_t                   timeout;         /**< Transfer timeout in ms (User optional)*/
    uint32_t                   chn_irq;         /**< Channel IRQ number */
    uint32_t                   chn_number;      /**< Channel number. For debug purpose only. */
    const struct sigevent      *event;          /**< Channel event structure pointer provided to irq and error callbacks */
    irq_handler                 irq_cb;         /**< Pointer to IRQ handler to call when DMA done */
    error_handler               error_cb;       /**< Pointer to IRQ error handler to call when error occurs */
    void                       *cb_handle;      /**< Handle provided to irq and error callbacks */
} edma_irq_config_t;

int32_t error_irq_handler(void *const handle, struct sigevent *const event, const int32_t err);
int32_t channel_irq_handler(void *const handle, const struct sigevent *const event);
void dmairq_fini(void **irq_ptr);
int32_t dmairq_init(void **irq_ptr, const edma_irq_config_t *const config);
int32_t dmairq_unblock(void *const irq_ptr, edma_channel_event_t event);
char* print_strerror(int32_t errnum, char *msg_buff, size_t buflen);

#endif /* _EDMA_IRQ_H_INCLUDED */
