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

#define MC9S08DZ60_REAL_TIME_DATA		2

#define MC9S08DZ60_SEC			    	0    /* 00-59 */
#define MC9S08DZ60_MIN			    	1    /* 00-59 */
#define MC9S08DZ60_HOUR		            2    /* 00-23 */
#define MC9S08DZ60_DAY		            3    /* 01-07 */
#define MC9S08DZ60_DATE				    4    /* 00-30 */
#define MC9S08DZ60_MONTH				5    /* 00-11 */
#define MC9S08DZ60_YEAR			        6    /* 00-99 */

#define MC9S08DZ60_CLK_SRC		(1u << 7)
#define MC9S08DZ60_RTC_RUN		(1u << 7)

#define MC9S08DZ60_I2C_ADDRESS		0x69
#define MC9S08DZ60_I2C_DEVNAME		"/dev/i2c0"

static int fd = -1;

static int
mc9s08dz60_i2c_read(uint8_t reg, uint8_t *val, unsigned int num)
{
    iov_t           siov[2], riov[2];
    i2c_sendrecv_t  hdr;

    hdr.slave.addr = MC9S08DZ60_I2C_ADDRESS;
    hdr.slave.fmt = I2C_ADDRFMT_7BIT;
    hdr.send_len = 1;
    hdr.recv_len = num;
    hdr.stop = 1;

    SETIOV(&siov[0], &hdr, sizeof(hdr));
    SETIOV(&siov[1], &reg, 1);

    SETIOV(&riov[0], &hdr, sizeof(hdr));
    SETIOV(&riov[1], val, num);

    return devctlv(fd, DCMD_I2C_SENDRECV, 2, 2, siov, riov, NULL);
}

static int
mc9s08dz60_i2c_write(uint8_t reg, uint8_t *val, unsigned int num)
{
    iov_t           siov[3];
    i2c_send_t      hdr;

    hdr.slave.addr = MC9S08DZ60_I2C_ADDRESS;
    hdr.slave.fmt = I2C_ADDRFMT_7BIT;
    hdr.len = num + 1;
    hdr.stop = 1;

    SETIOV(&siov[0], &hdr, sizeof(hdr));
    SETIOV(&siov[1], &reg, 1);
    SETIOV(&siov[2], val, num);

    return devctlv(fd, DCMD_I2C_SEND, 3, 0, siov, NULL, NULL);
}

int
RTCFUNC(init,mc9s08dz60)(struct chip_loc *chip, char *argv[])
{
    uint8_t     ctrl = 0;

    fd = open(((argv != NULL) && (argv[0] != NULL) && (argv[0][0] != 0)) ?
            argv[0] : MC9S08DZ60_I2C_DEVNAME, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "Unable to open I2C device\n");
        return -1;
    }

    if (mc9s08dz60_i2c_read(MC9S08DZ60_REAL_TIME_DATA, &ctrl, 1) != EOK) {
        fprintf(stderr, "Unable to read data from I2C device\n");
        close(fd);
        return -1;
    }

    /* start the RTC if not already started */
    ctrl |= MC9S08DZ60_RTC_RUN;

    if (mc9s08dz60_i2c_write(MC9S08DZ60_REAL_TIME_DATA, &ctrl, 1) != EOK) {
        fprintf(stderr, "Unable to write data to I2C device\n");
        close(fd);
        return -1;
    }

    return 0;
}

int
RTCFUNC(get,mc9s08dz60)(struct tm *date, int cent_reg)
{
    uint8_t		date_time[7] = {0, 0, 0, 0, 0, 0, 0};

    if (mc9s08dz60_i2c_read(MC9S08DZ60_REAL_TIME_DATA, date_time, 7) != EOK) {
        fprintf(stderr, "Unable to read data from I2C device\n");
        return -1;
    }

    date->tm_sec  = (int)BCD2BIN(date_time[MC9S08DZ60_SEC]   & 0x7fu);
    date->tm_min  = (int)BCD2BIN(date_time[MC9S08DZ60_MIN]   & 0x7fu);
    date->tm_hour = (int)BCD2BIN(date_time[MC9S08DZ60_HOUR]  & 0x3fu);
    date->tm_mday = (int)BCD2BIN(date_time[MC9S08DZ60_DATE]  & 0x3fu) + 1;
    date->tm_mon  = (int)BCD2BIN(date_time[MC9S08DZ60_MONTH] & 0x1fu);
    date->tm_year = (int)BCD2BIN(date_time[MC9S08DZ60_YEAR]);
    date->tm_wday = (int)BCD2BIN(date_time[MC9S08DZ60_DAY]   & 0x7u) - 1;

    /* no century bit in RTC, so this will have to do for now */
    if (date->tm_year < 70) {
        date->tm_year += 100;
    }

    return(0);
}

int
RTCFUNC(set,mc9s08dz60)(struct tm *date, int cent_reg)
{
    uint8_t		date_time[7];

    date_time[MC9S08DZ60_SEC]   = (uint8_t)(BIN2BCD((unsigned int)date->tm_sec) | MC9S08DZ60_RTC_RUN);
    date_time[MC9S08DZ60_MIN]   = (uint8_t)BIN2BCD((unsigned int)date->tm_min);
    date_time[MC9S08DZ60_HOUR]  = (uint8_t)BIN2BCD((unsigned int)date->tm_hour);
    date_time[MC9S08DZ60_DAY]   = (uint8_t)BIN2BCD((unsigned int)date->tm_wday + 1u);
    date_time[MC9S08DZ60_DATE]  = (uint8_t)BIN2BCD((unsigned int)date->tm_mday - 1u);
    date_time[MC9S08DZ60_MONTH] = (uint8_t)BIN2BCD((unsigned int)date->tm_mon);
    date_time[MC9S08DZ60_YEAR]  = (uint8_t)BIN2BCD((unsigned int)date->tm_year % 100u);

    if (mc9s08dz60_i2c_write(MC9S08DZ60_REAL_TIME_DATA, date_time, 7) != EOK) {
        fprintf(stderr, "Unable to write data to I2C device\n");
        return -1;
    }

    return(0);
}
