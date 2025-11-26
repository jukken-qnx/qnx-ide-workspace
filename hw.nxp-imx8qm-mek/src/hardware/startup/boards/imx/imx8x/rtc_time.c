/*
 * Copyright 2024 BlackBerry Limited.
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


#include "startup.h"
#include "board.h"
#include "imx_startup.h"


/*
 * Get the current time from the RTC chip.
 */
unsigned long
rtc_time(void)
{
    struct tm   rtc_tm;
    sc_err_t    sc_status;
    uint16_t    year;
    uint8_t     mon;
    uint8_t     day;
    uint8_t     hour;
    uint8_t     min;
    uint8_t     sec;

    sc_status = sc_timer_get_rtc_time(imx8_startup_data.ipc, &year, &mon, &day, &hour, &min, &sec);
    if (sc_status != SC_ERR_NONE) {
        kprintf("Cannot get the RTC time. Returned error %s\n", sc_status2str(sc_status));
        return 0;
    }

    rtc_tm.tm_sec  = (int) sec;
    rtc_tm.tm_min  = (int) min;
    rtc_tm.tm_hour = (int) hour;
    rtc_tm.tm_mday = (int) day;
    rtc_tm.tm_mon  = (int) mon - 1;
    rtc_tm.tm_year = (int) year - 1900;

    return(calc_time_t(&rtc_tm));
}

