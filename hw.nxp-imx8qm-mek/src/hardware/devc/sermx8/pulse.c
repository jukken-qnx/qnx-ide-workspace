/*
 * Copyright (c) 2016, BlackBerry Limited.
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

#include "proto.h"

/**
 * @file       src/hardware/devc/sermx8/pulse.c
 * @addtogroup devc
 * @{
 */

#define PULSE_CODE_INTERRUPT        1

struct my_pulse_struct {
    pthread_t tid;
    volatile int rtn;
    int chid;
    int coid;
    struct   sigevent *event;
    void (*handler)(DEV_UART * dev, struct sigevent * event);
    DEV_UART *dev;
};

/**
 * Pulse thread for a pulse message receive.
 *
 * @param args Pointer to the pulse structure.
 *
 */
static void * my_pulse_thread(void *const args)
{
    const int priority = 51;
    struct my_pulse_struct *mps = args;
    struct _pulse pulse;

    mps->chid = ChannelCreate(_NTO_CHF_PRIVATE);
    if (mps->chid == -1) {
        fprintf(stderr, "%s: ChannelCreate error %d(%s) \n",
                                    __func__, errno, strerror(errno));
        return NULL;
    }

    mps->coid = ConnectAttach(0, 0, mps->chid, _NTO_SIDE_CHANNEL, 0);
    if (mps->coid == -1) {
        fprintf(stderr, "%s: ConnectAttach error error %d(%s) \n",
                                    __func__, errno, strerror(errno));
        goto fail0;
    }

    SIGEV_PULSE_INIT(mps->event, mps->coid, priority, PULSE_CODE_INTERRUPT, 0);
    mps->rtn = 1;                      /* we're ok signal parent thread */

    for (;;) {
        if (MsgReceivePulse(mps->chid, &pulse, sizeof(pulse), NULL) != -1) {
            mps->handler(mps->dev, mps->event);
        } else {
            /* chid got corrupted, or intentional by ChannelDestroy call from my_detach_pulse */
            if (errno == ESRCH) {
                mps->rtn = -1;
                return NULL;
            }
            fprintf(stderr, "chid(%d) msgReceivePulse() error %s\n",
                                                mps->chid, strerror(errno));
            break;
        }
    }

    ConnectDetach(mps->coid);
    mps->coid = -1;

fail0:
    ChannelDestroy(mps->chid);
    mps->chid = -1;

    if (mps->rtn == 1) {
        exit(EXIT_FAILURE);
    }

    mps->rtn = -1;
    return NULL;
}

/**
 * Attach a new pulse handler.
 *
 * @param pulse      Handler to the pulse structure.
 * @param event      Pointer to the event structure.
 * @param handler    Pointer to the handler to be attached.
 * @param dev        Serial device context structure.
 *
 * @return 0 on success and -1 on error.
 */
int my_attach_pulse(void **pulse, struct sigevent *const event,
                    void (*handler)(DEV_UART *dev, struct sigevent * event), DEV_UART *const dev)
{
    struct             my_pulse_struct *mps;
    int                policy, err;
    pthread_attr_t     attr;
    struct sched_param param;

    mps = calloc(1, sizeof(struct my_pulse_struct));
    if (mps == NULL) {
        return (-1);
    }

    mps->event = event;
    mps->handler = handler;
    mps->dev = dev;

    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_getschedparam(pthread_self(), &policy, &param);
    param.sched_priority = sched_get_priority_max(SCHED_RR);
    pthread_attr_setschedparam(&attr, &param);
    pthread_attr_setschedpolicy(&attr, SCHED_RR);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    err = pthread_create(&mps->tid, &attr, my_pulse_thread, mps);
    pthread_attr_destroy(&attr);
    if (err != EOK) {
        fprintf(stderr, "%s: Failed to call pthread_create (%s)\n",
                                                __func__, strerror(err));
        return (-1);
    }

    /* wait for the intr thread to fail or succeed */
    while (mps->rtn == 0) {
        delay(1);
    }
    if (mps->rtn == -1) {
        free(mps);
        return (-1);
    }

    *pulse = mps;
    return (0);
}

/**
 * Detach a pulse handler.
 *
 * @param pulse Handler to the pulse structure.
 *
 * @return Always return 0.
 */
int my_detach_pulse(void *const*const pulse)
{
    struct my_pulse_struct *const mps = *pulse;

    if (mps->coid != -1) {
        ConnectDetach(mps->coid);
    }
    if (mps->chid != -1) {
        ChannelDestroy(mps->chid);
    }

    while (mps->rtn != -1) {
        delay(1);
    }

    free(mps);
    return (0);
}

/** @} */ /* end of devc */
