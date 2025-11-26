/*
 * $QNXLicenseC:
 * Copyright 2007, 2008, 2024, BlackBerry Limited.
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
 * $
 */
#include "rtc.h"
#include <time.h>
#include <fcntl.h>
#include <hw/i2c.h>

/*
 * STM M41T00 Serial Access Timekeeper
 */
#define M41T00_SEC          0   /* 00-59 */
#define M41T00_MIN          1   /* 00-59 */
#define M41T00_HOUR         2   /* 0-1/00-23 */
#define M41T00_DAY          3   /* 01-07 */
#define M41T00_DATE         4   /* 01-31 */
#define M41T00_MONTH        5   /* 01-12 */
#define M41T00_YEAR         6   /* 00-99 */
#define M41T00_CTRL         7

#define M41T00_SEC_ST       0x80U    /* oscillator Stop bit */
#define M41T00_HOUR_CEB     0x80U    /* Century Enable bit */
#define M41T00_HOUR_CB      0x40U    /* Century bit */

#define M41T00_I2C_ADDRESS  (0xD0 >> 1)
#define M41T00_I2C_DEVNAME  "/dev/i2c0"

/*
 * Century bit convention:
 * 0 = 2000
 * 1 = 1900 OR 2100
 *  if (year < 70)
 *      2100
 *  else
 *      1900
 */

static int fd = -1;

static int
m41t00_i2c_read(unsigned char reg, unsigned char val[], unsigned char num)
{
    iov_t           siov[2], riov[2];
    i2c_sendrecv_t  hdr;

    hdr.slave.addr = M41T00_I2C_ADDRESS;
    hdr.slave.fmt = I2C_ADDRFMT_7BIT;
    hdr.send_len = 1;
    hdr.recv_len = num;
    hdr.stop = 1;

    SETIOV(&siov[0], &hdr, sizeof(hdr));
    SETIOV(&siov[1], &reg, sizeof(reg));

    SETIOV(&riov[0], &hdr, sizeof(hdr));
    SETIOV(&riov[1], val, num);

    return devctlv(fd, DCMD_I2C_SENDRECV, 2, 2, siov, riov, NULL);
}

static int
m41t00_i2c_write(unsigned char reg, unsigned char val[], unsigned char num)
{
    iov_t           siov[3];
    i2c_send_t      hdr;

    hdr.slave.addr = M41T00_I2C_ADDRESS;
    hdr.slave.fmt = I2C_ADDRFMT_7BIT;
    hdr.len = num + 1u;
    hdr.stop = 1;

    SETIOV(&siov[0], &hdr, sizeof(hdr));
    SETIOV(&siov[1], &reg, sizeof(reg));
    SETIOV(&siov[2], val, num);

    return devctlv(fd, DCMD_I2C_SEND, 3, 0, siov, NULL, NULL);
}

int
RTCFUNC(init,m41t00)(struct chip_loc *chip, char *argv[])
{
    fd = open((argv && argv[0] && argv[0][0])?
            argv[0]: M41T00_I2C_DEVNAME, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "Unable to open I2C device\n");
        return -1;
    }
    return 0;
}

int
RTCFUNC(get,m41t00)(struct tm *date, int cent_reg)
{
    unsigned char   date_time[7] = {0, 0, 0, 0, 0, 0, 0};
    unsigned char   century;

    m41t00_i2c_read(M41T00_SEC, date_time, 7);

    date->tm_sec  = (int)BCD2BIN(date_time[M41T00_SEC] & ~M41T00_SEC_ST);
    date->tm_min  = (int)BCD2BIN(date_time[M41T00_MIN]);
    date->tm_hour = (int)BCD2BIN(date_time[M41T00_HOUR] &
                          ~(M41T00_HOUR_CEB|M41T00_HOUR_CB));
    date->tm_mday = (int)BCD2BIN(date_time[M41T00_DATE]);
    date->tm_mon  = (int)BCD2BIN(date_time[M41T00_MONTH]) - 1;
    date->tm_year = (int)BCD2BIN(date_time[M41T00_YEAR]);
    date->tm_wday = (int)BCD2BIN(date_time[M41T00_DAY]) - 1;

    if ((date_time[M41T00_HOUR] & M41T00_HOUR_CEB) != 0) {
        century = (unsigned char)(date_time[M41T00_HOUR] & M41T00_HOUR_CB);
        if (century != 0) {
            if (date->tm_year < 70) {
                date->tm_year += 200;
            }
        } else {
            date->tm_year += 100;
        }
    } else {
        if(date->tm_year < 70) {
            date->tm_year += 100;
        }
    }
    return(0);
}

int
RTCFUNC(set,m41t00)(struct tm *date, int cent_reg)
{
    unsigned char   date_time[7];
    char   century;

    date_time[M41T00_SEC]   = (unsigned char)BIN2BCD((unsigned int)date->tm_sec); /* implicitly clears stop bit */
    date_time[M41T00_MIN]   = (unsigned char)BIN2BCD((unsigned int)date->tm_min);
    date_time[M41T00_HOUR]  = (unsigned char)(BIN2BCD((unsigned int)date->tm_hour) | M41T00_HOUR_CEB);
    date_time[M41T00_DAY]   = (unsigned char)BIN2BCD((unsigned int)date->tm_wday + 1u);
    date_time[M41T00_DATE]  = (unsigned char)BIN2BCD((unsigned int)date->tm_mday);
    date_time[M41T00_MONTH] = (unsigned char)BIN2BCD((unsigned int)date->tm_mon + 1u);
    date_time[M41T00_YEAR]  = (unsigned char)BIN2BCD((unsigned int)date->tm_year % 100u);

    century = (char)(date->tm_year / 100 - 1);
    if (century != 0) {
        date_time[M41T00_HOUR] |= M41T00_HOUR_CB;
    }

    m41t00_i2c_write(M41T00_SEC, date_time, 7);

    return(0);
}
