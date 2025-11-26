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
#include "edma-irq.h"
#include <stdio.h>
#include <stdbool.h>
#include <sys/neutrino.h>
#include <string.h>
#include <stdlib.h>

#define DMA_CHN_EVENT       (_PULSE_CODE_MINAVAIL)
#define DMA_CHN_START_EVENT (_PULSE_CODE_MAXAVAIL - 2)
#define DMA_CHN_STOP_EVENT  (_PULSE_CODE_MAXAVAIL - 1)
#define DMA_SHUTDOWN_EVENT  (_PULSE_CODE_MAXAVAIL)

#define DMA_THREAD_INIT     1
#define DMA_THREAD_ERROR    2
#define DMA_THREAD_RUNNING  3



typedef struct {
    pthread_mutex_t            lock;            /**< Mutex for condvar lock. */
    pthread_cond_t             cond_var;        /**< Conditional variable */
    struct sigevent            event;           /**< Channel event structure pointer */
    uint32_t                   chn_number;      /**< Channel number */
    uint32_t                   chn_irq;         /**< Channel IRQ number */
    int32_t                    chn_int_id;      /**< Value returned by InterruptAttach() method */
    volatile int32_t           tstate;          /**< Dma IRQ thread state */
    int32_t                    tprio;           /**< Dma IRQ thread priority */
    pthread_t                  tid;             /**< Dma IRQ thread id */
    uint64_t                   timeout;         /**< Transfer timeout in ms (User optional)*/
    irq_handler                irq_cb;          /**< Pointer to IRQ callback to call when DMA done */
    error_handler              error_cb;        /**< Pointer to IRQ error callback to call when error occurs */
    void                      *cb_handle;       /**< Handle provided to irq and error callbacks */
    int32_t                    chid;            /**< Connection channel id */
    int32_t                    coid;            /**< Dma IRQ thread coid */
} edma_irq_info_t;

char* print_strerror(int32_t errnum, char *msg_buff, size_t buflen)
{
    int32_t error_num;

    if(msg_buff != NULL)
    {
        error_num = strerror_r(errnum, msg_buff, buflen);
        if (error_num != 0) {
            (void)snprintf(msg_buff, buflen, "strerror_r() failed: invalid error code, %d\n", error_num);
        }
    }
    return msg_buff;
}

/**
 * eDMA interrupt request handler.
 *
 * @param arg channel descriptor pointer.
 *
 * @return NULL when fails.
 */
static void *dma_irq_thread(void *const arg)
{
    edma_irq_info_t *irq_info_ptr = arg;
    char thread_name[_NTO_THREAD_NAME_MAX];
    int32_t sts;
    int32_t status = EOK;
    int32_t lock_status = EOK;
    int32_t unlock_status = EOK;
    bool started = false;
    short pulse_code;
    static short incr = 0;
    char msg_buff[MSG_LEN];
    struct sigevent dmaevent;
    struct _pulse pulse = {.code = _PULSE_CODE_MAXAVAIL};

    /* Make unique pulse_code per IRQ thread */
    pulse_code = DMA_CHN_EVENT + incr++;
    if (pulse_code >= DMA_CHN_START_EVENT) {
        pulse_code = DMA_CHN_EVENT;
        incr = 1;
    }
    irq_info_ptr->chid = ChannelCreate(_NTO_CHF_PRIVATE);
    if (irq_info_ptr->chid == -1) {
        status = errno;
        (void)fprintf(stderr, "%s: ChannelCreate error %d(%s)\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
        goto fail0;
    }

    irq_info_ptr->coid = ConnectAttach(0, 0, irq_info_ptr->chid, _NTO_SIDE_CHANNEL, 0);
    if (irq_info_ptr->coid == -1) {
        status = errno;
        (void)fprintf(stderr, "%s: ConnectAttach error %d(%s)\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
        (void)ChannelDestroy(irq_info_ptr->chid);
        goto fail1;
    }
    SIGEV_PULSE_INIT(&dmaevent, irq_info_ptr->coid, (short)irq_info_ptr->tprio, pulse_code, NULL);

    snprintf(thread_name, sizeof(thread_name), "IMX DMA IRQ thread %u", irq_info_ptr->chn_irq);
    pthread_setname_np(0, thread_name);

    irq_info_ptr->chn_int_id = InterruptAttachEvent((int32_t)irq_info_ptr->chn_irq,  &dmaevent, 0);
    if (irq_info_ptr->chn_int_id == -1) {
        status = errno;
        (void)fprintf(stderr, "%s: channel IRQ %d InterruptAttachThread error %d(%s)\n",
                __func__, irq_info_ptr->chn_irq, errno, print_strerror(errno, msg_buff, MSG_LEN));
        goto fail2;
    }

    lock_status = pthread_mutex_lock(&irq_info_ptr->lock);
    if (lock_status != EOK) {
        (void)fprintf(stderr, "%s: Mutex lock failed with status %d\n", __func__, lock_status);
        errno = lock_status;
        goto fail2;
    }
    irq_info_ptr->tstate = DMA_THREAD_RUNNING;
    status = pthread_cond_signal(&irq_info_ptr->cond_var);
    if (status != EOK) {
        (void)fprintf(stderr, "%s: pthread_cond_signal error %d(%s)\n",
                __func__, status, print_strerror(status, msg_buff, MSG_LEN));
    }
    unlock_status = pthread_mutex_unlock(&irq_info_ptr->lock);
    if (unlock_status != EOK) {
        (void)fprintf(stderr, "%s: Mutex unlock failed with status %d\n", __func__, unlock_status);
        errno = unlock_status;
        goto fail2;
    }

    for (;;) {
        /* Setup timeout in case of started DMA transaction. Otherwise wait for Start pulse. */
        if (started) {
            errno = EOK;
            status = TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, NULL, &irq_info_ptr->timeout, NULL);
            if (status == -1) {
                (void)fprintf(stderr, "%s: TimerTimeout chnl %u unexpected status %d\n", __func__, irq_info_ptr->chn_number, errno);
            }
        }
        status = MsgReceivePulse(irq_info_ptr->chid, &pulse, sizeof(pulse), NULL);
        if (status == -1) {
            status = errno;
            if (status == ETIMEDOUT) {
                /* Notify on error only when xfer is running */
                if (started) {
                    errno = EOK;
                    if ((irq_info_ptr->error_cb(irq_info_ptr->cb_handle, &irq_info_ptr->event, 0) != 0) || (errno != EOK)) {
                        /* Error flag set, client notified with error */
                        if (errno != EOK) {
                            (void)fprintf(stderr, "%s: irq_info_ptr->error_cb unexpected error(%d): %s\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
                        }
                        (void)fprintf(stderr, "%s: InterruptWait timedout due to DMA chnl %u\n", __func__, irq_info_ptr->chn_number);
                    }
                }
                /* Continue to InterruptWait() again */
                continue;
            } else if ((status == EFAULT) || (status == EINTR) || (status == ESRCH)) {
                errno = EOK;
                if ((irq_info_ptr->error_cb(irq_info_ptr->cb_handle, &irq_info_ptr->event, 1) != 0) || (errno != EOK)) {
                    /* Error flag set, client notified with error */
                    if (errno != EOK) {
                        (void)fprintf(stderr, "%s: irq_info_ptr->error_cb unexpected error(%d): %s\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
                    }
                    (void)fprintf(stderr, "%s: InterruptWait returned DMA chnl %u error: %s\n", __func__, irq_info_ptr->chn_number,
                            strerror(status));
                }
                break;
            } else {
                (void)fprintf(stderr, "%s: InterruptWait chnl %u status %i\n", __func__, irq_info_ptr->chn_number, status);
                continue;
            }
        }
        if (pulse.code == pulse_code) {
            /* Analyze and notify without check of started flag is intended. */
            struct sigevent *event = &irq_info_ptr->event;
            /* Check errors and send event if any error detected */
            errno = EOK;
            status = irq_info_ptr->error_cb(irq_info_ptr->cb_handle, event, 0);
            if ((errno != EOK) || (status != 0)) {
                /* Errors detected and event sent. Do not send another event by irq_info_ptr->irq_cb(). */
                event = NULL;
            }
            /*Don't check retval. We can get -1 in case of eDMAv4 MX93 - two channels sharing one IRQ or 0 in case of dedicated IRQ */
            errno = EOK;
            (void)irq_info_ptr->irq_cb(irq_info_ptr->cb_handle, event);
            if (errno != EOK) {
                (void)fprintf(stderr, "%s: irq_info_ptr->irq_cb unexpected error(%d): %s\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
            }
            /* We should unmask to not mask other thread(s) in case of shared IRQ */
            InterruptUnmask((int32_t)irq_info_ptr->chn_irq, irq_info_ptr->chn_int_id);
            continue;
        } else if (pulse.code == DMA_CHN_START_EVENT) {
            /* Lets restart MsgReceivePulse to wait with a refreshed timeout */
            started = true;
            continue;
        } else if (pulse.code == DMA_CHN_STOP_EVENT) {
            started = false;
            continue;
        } else if (pulse.code == DMA_SHUTDOWN_EVENT) {
            irq_info_ptr->tstate = 0;
            break;
        } else {
            (void)fprintf(stderr, "%s: MsgReceivePulse chnl %u unexpected pulse code %d\n", __func__, irq_info_ptr->chn_number,
                    pulse.code);
            if (errno != EOK) {
                (void)fprintf(stderr, "%s: channel_irq_handler unexpected error(%d): %s\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
            }
            continue;
        }
    }
    /* Clear INT in case of INT set, but do not send event */
    errno = EOK;
    (void)irq_info_ptr->irq_cb(irq_info_ptr->cb_handle, NULL);
    if (errno != EOK) {
        (void)fprintf(stderr, "%s: irq_info_ptr->irq_cb unexpected error(%d): %s\n", __func__, errno, print_strerror(errno, msg_buff, MSG_LEN));
    }
    status = InterruptDetach(irq_info_ptr->chn_int_id);
    if (status == -1) {
        (void)fprintf(stderr, "%s: InterruptDetach chnl %u unexpected status %d\n", __func__, irq_info_ptr->chn_number, errno);
    } else {
        irq_info_ptr->chn_int_id = -1;
    }
fail2:
    status = ConnectDetach(irq_info_ptr->coid);
    if (status == -1) {
        (void)fprintf(stderr, "%s: ConnectDetach chnl %u unexpected status %d\n", __func__, irq_info_ptr->chn_number, errno);
    }
fail1:
    status = ChannelDestroy(irq_info_ptr->chid);
    if (status == -1) {
        (void)fprintf(stderr, "%s: ChannelDestroy chnl %u unexpected status %d\n", __func__, irq_info_ptr->chn_number, errno);
    }
fail0:
    if ((lock_status != EOK) || (unlock_status != EOK)) {
        (void)fprintf(stderr, "%s: Mutex (un)lock failed with status %u\n", __func__, errno);
        exit(EXIT_FAILURE);
    }
    if (irq_info_ptr->tstate == DMA_THREAD_INIT) {
        /* Init error, signal parent thread */
        lock_status = pthread_mutex_lock(&irq_info_ptr->lock);
        if (lock_status != EOK) {
            (void)fprintf(stderr, "%s: Mutex lock failed with status %d\n", __func__, lock_status);
            errno = lock_status;
            exit(EXIT_FAILURE);
        }
        irq_info_ptr->tstate = DMA_THREAD_ERROR;
        sts = pthread_cond_signal(&irq_info_ptr->cond_var);
        if (sts != EOK) {
            (void)fprintf(stderr, "%s: pthread_cond_signal error %d(%s)\n",
                    __func__, sts, print_strerror(sts, msg_buff, MSG_LEN));
        }
        unlock_status = pthread_mutex_unlock(&irq_info_ptr->lock);
        if (unlock_status != EOK) {
            (void)fprintf(stderr, "%s: Mutex unlock failed with status %d\n", __func__, unlock_status);
            errno = unlock_status;
            exit(EXIT_FAILURE);
        }
    } else if (irq_info_ptr->tstate == DMA_THREAD_RUNNING) {
        /* fatal error, exit */
        errno = status;
        exit(EXIT_FAILURE);
    } else {
        ; /*termination */
    }
    return NULL;
}

/**
 * dma irq init
 *
 * @param irq_info_ptr channel descriptor pointer
 *
 * @return 0 on success or -1 when fails.
 */
int32_t dmairq_init(void **irq_ptr, const edma_irq_config_t *const config)
{
    int32_t status;
    edma_irq_info_t *irq_info_ptr;
    struct sched_param  param = {0};
    pthread_attr_t      pattr = {0}; /* pthread attr for DMA irq thread */
    int32_t             ret = EOK;
    char                msg_buff[MSG_LEN];

    if (*irq_ptr != NULL) {
        errno = EINVAL;
        return (-1);
    }

    irq_info_ptr = (edma_irq_info_t *)calloc(sizeof(*irq_info_ptr), 1);
    if (irq_info_ptr == NULL) {
        errno = ENOMEM;
        return (-1);
    }
    *irq_ptr = irq_info_ptr;

    if ((config->event != NULL) && (SIGEV_GET_TYPE(config->event) != SIGEV_NONE)) {
        irq_info_ptr->event  = *config->event;
    } else {
        SIGEV_NONE_INIT(&irq_info_ptr->event);
    }

    irq_info_ptr->timeout = config->timeout;
    irq_info_ptr->chn_number = config->chn_number;
    irq_info_ptr->chn_irq = config->chn_irq;
    irq_info_ptr->tprio = config->tprio;
    irq_info_ptr->cb_handle = config->cb_handle;
    irq_info_ptr->irq_cb = config->irq_cb;
    irq_info_ptr->error_cb = config->error_cb;

    pthread_attr_init(&pattr);
    pthread_attr_setschedpolicy(&pattr, SCHED_RR);
    irq_info_ptr->tprio = config->tprio;
    param.sched_priority = irq_info_ptr->tprio;
    pthread_attr_setschedparam(&pattr, &param);
    pthread_attr_setinheritsched(&pattr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setdetachstate(&pattr, PTHREAD_CREATE_JOINABLE);

    irq_info_ptr->tstate = DMA_THREAD_INIT;

    status = pthread_mutex_init(&irq_info_ptr->lock, NULL);
    if (status != EOK) {
        status = errno;
        (void)fprintf(stderr, "%s: pthread_mutex_init failed with status %d\n", __func__, status);
        return (-1);
    }
    status = pthread_cond_init(&irq_info_ptr->cond_var, NULL);
    if (status != EOK) {
        status = errno;
        (void)fprintf(stderr, "%s: pthread_cond_init failed with status %d\n", __func__, status);
        return (-1);
    }

    ret = pthread_create(&irq_info_ptr->tid, &pattr, dma_irq_thread, irq_info_ptr);
    pthread_attr_destroy(&pattr);
    if (ret != EOK) {
        (void)fprintf(stderr, "%s: pthread_create failed (%s)\n",
                __func__, print_strerror(ret, msg_buff, MSG_LEN));
        errno = ret;
        return (-1);
    }

    if (pthread_mutex_lock(&irq_info_ptr->lock) == EOK) {
        while (irq_info_ptr->tstate == DMA_THREAD_INIT) {
            ret = pthread_cond_wait(&irq_info_ptr->cond_var, &irq_info_ptr->lock);
            if (ret != EOK) {
                (void)fprintf(stderr, "%s: pthread_cond_wait failed (%s)\n",
                        __func__, print_strerror(ret, msg_buff, MSG_LEN));
            }
        }
        const int32_t unlock_status = pthread_mutex_unlock(&irq_info_ptr->lock);
        if (unlock_status != EOK) {
            (void)fprintf(stderr, "%s: Mutex unlock failed with status %d\n", __func__, unlock_status);
            errno = unlock_status;
            return -1;
        }
    }

    if (irq_info_ptr->tstate != DMA_THREAD_RUNNING) {
        errno = EIO;
        return (-1);
    }

    return 0;
}

/**
 * dma irq de-init
 *
 * @param irq_info_ptr channel descriptor pointer
 *
 */
void dmairq_fini(void **irq_ptr)
{
    int32_t status;
    char    msg_buff[MSG_LEN];
    if (*irq_ptr != NULL) {
        edma_irq_info_t *irq_info_ptr = *irq_ptr;
        if (irq_info_ptr->tid != -1) {
            /* signal DMA thread to terminate */
            status = MsgSendPulse(irq_info_ptr->coid, -1, DMA_SHUTDOWN_EVENT, 0);
            if (status == -1) {
                (void)fprintf(stderr, "%s: MsgSendPulse failed with status %s\n", __func__, print_strerror(errno, msg_buff, MSG_LEN));
            } else {
                pthread_join(irq_info_ptr->tid, NULL);
                irq_info_ptr->coid = -1;
                irq_info_ptr->tstate = 0;
                irq_info_ptr->tid = -1;
            }
        }
        status = pthread_mutex_destroy(&irq_info_ptr->lock);
        if (status != 0) {
            (void)fprintf(stderr, "%s: Mutex destroy failed with status %d\n", __func__, status);
        }
        status = pthread_cond_destroy(&irq_info_ptr->cond_var);
        if (status != 0) {
            (void)fprintf(stderr, "%s: Condvar destroy failed with status %d\n", __func__, status);
        }
        free(irq_info_ptr);
        *irq_ptr = NULL;
    }
}

/**
 * Unblocks IRQ thread to start or stop waiting to IRQ.
 */
int32_t dmairq_unblock(void *const irq_ptr, edma_channel_event_t event)
{
    int32_t status;
    edma_irq_info_t *irq_info_ptr = irq_ptr;
    int32_t pulse_code;
    switch (event) {
        case DMA_CHN_START:
            pulse_code = DMA_CHN_START_EVENT;
            break;
        default:
            pulse_code = DMA_CHN_STOP_EVENT;
            break;
    }
    status = MsgSendPulse(irq_info_ptr->coid, -1, pulse_code, 0);
    return status;
}
