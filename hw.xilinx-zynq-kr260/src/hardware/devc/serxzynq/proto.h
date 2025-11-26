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

#ifndef PROTO_H_
#define PROTO_H_

#define SER_STTY 0
#define SER_INIT 1


#define DEVC_SLOG(severity, fmt, ...)    (slogf(_SLOGC_CHAR_SER, (severity), (fmt), ##__VA_ARGS__))

#define DEVC_SLOG_ERROR(fmt, ...)        (DEVC_SLOG(_SLOG_ERROR, (fmt), ##__VA_ARGS__))
#define DEVC_SLOG_WARNING(fmt, ...)      (DEVC_SLOG(_SLOG_WARNING, (fmt), ##__VA_ARGS__))
#define DEVC_SLOG_INFO(fmt, ...)         (DEVC_SLOG(_SLOG_INFO, (fmt), ##__VA_ARGS__))
#define DEVC_SLOG_DEBUG(fmt, ...)        (DEVC_SLOG(_SLOG_DEBUG1, (fmt), ##__VA_ARGS__))


void        create_device(TTYINIT_XZYNQ *dip);
void        ser_stty(DEV_XZYNQ *dev, int init);
void        ser_ctrl(DEV_XZYNQ *dev, unsigned flags);
void        ser_attach_intr(DEV_XZYNQ *dev);
unsigned    options(int argc, char *argv[]);

#endif /* PROTO_H_ */
