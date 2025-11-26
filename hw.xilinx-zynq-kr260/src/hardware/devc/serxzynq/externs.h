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

#ifndef EXTERNS_H_
#define EXTERNS_H_

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <malloc.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <termios.h>
#include <devctl.h>
#include <sys/dcmd_chr.h>
#include <sys/iomsg.h>
#include <atomic.h>
#include <hw/inout.h>
#include <sys/io-char.h>
#include <sys/hwinfo.h>
#include <drvr/hwinfo.h>
#include <pthread.h>
#include <sys/rsrcdbmgr.h>
#include <sys/dispatch.h>
#include <sys/slog.h>
#include <sys/slogcodes.h>

#include <soc/xilinx/xzynq.h>

#ifdef DEFN
    #define EXT
#else
    #define EXT extern
#endif

#define FIFO_SIZE   64

typedef struct dev_xzynq {
    TTYDEV          tty;
    unsigned        intr;
    int             iid;
    unsigned        clk;
    unsigned        div;
    unsigned        fifo;
    uintptr_t       base;
    unsigned        cr;
    unsigned        mr;
    unsigned        brgr;
    unsigned        flow_delay;
} DEV_XZYNQ;

EXT DEV_XZYNQ *devptr;

typedef struct ttyinit_xzynq {
    TTYINIT     tty;
    unsigned    flow_delay;
} TTYINIT_XZYNQ;

EXT TTYCTRL     ttyctrl;

#include "proto.h"

#endif /* EXTERNS_H_ */
