/*
 * $QNXLicenseC:
 * Copyright 2017, 2020, 2024, BlackBerry Limited.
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
#include <soc/nxp/imx8/common/imx8_sci_mgr.h>
#include <soc/nxp/imx8/common/imx_smc_call.h>
#include <drvr/hwinfo.h>                /* For hwi support routines in libdrvr */
#include <time.h>

/*
 * Clock setup for i.MX8 platform that use system controller.
 */
#define MX8_SC_DEVNAME		"/dev/sc"
#define MX8_MAX_NAME_LENGTH	128

static char	sc_name[MX8_MAX_NAME_LENGTH];
static bool	smc_call_en = false;

int
RTCFUNC(init,mx8sc)(struct chip_loc *chip, char *argv[]) {
	char		*optstr, *freeptr, *c, *value;
	unsigned	hwi_off;
	unsigned	tag_idx;
	unsigned	unit;
	hwi_tag		*tag;
	int			opt;

	static char *rtc_hwi_opts[] = {
		"smc_call",       /* RTC SMC call support */
		NULL
	};

	if (argv && argv[0] && argv[0][0]) {
		strlcpy(sc_name, argv[0], MX8_MAX_NAME_LENGTH);
	}
	else {
		strlcpy(sc_name, MX8_SC_DEVNAME, MX8_MAX_NAME_LENGTH);
	}

	/* Getting the SMC call status from the Hwinfo Section if available */
	unit = 0;
	while((hwi_off = hwi_find_device("smc_call", unit)) != HWI_NULL_OFF) {
		tag_idx = 0; //We don't need the device name in this case
		tag = hwi_tag_find(hwi_off, HWI_TAG_NAME_optstr, &tag_idx);
		if(tag != NULL) {
			optstr = strdup(__hwi_find_string(tag->optstr.string));
			freeptr = optstr;
			while ((optstr != NULL) && (*optstr != '\0')) {
				c = optstr;
				opt = getsubopt(&optstr, rtc_hwi_opts, &value);
				if (opt == -1) {
					fprintf(stderr, "%s - unknown option: %s\n", __FUNCTION__, c);
					continue;
				}

				switch (opt) {
					case 0: /* smc_call */
						if (strcmp(value, "yes") == 0) {
							smc_call_en = true;
						}
						break;
					default:
						break;
					continue;
				}
			}
			free(freeptr);
		}
		unit++;
	}

	return (0);
}

int
RTCFUNC(get,mx8sc)(struct tm *date, int cent_reg) {
	int							sci_fd;
	int							cnt;
	int							ret;
	imx_dcmd_sc_timer_time_t	rtc;

	/* Open SC driver */
	sci_fd = open(sc_name, O_RDWR);
	if (sci_fd < 0) {
		perror("RTC: Failed to open SC device @ /dev/sc");
		return (0);
	}

	/* get the RTC */
	cnt = 0;
	do {
		ret = devctl(sci_fd, IMX_DCMD_SC_TIMER_GET_RTC_TIME, &rtc, sizeof(rtc), NULL);
		cnt++;
	} while ((ret == EAGAIN) && (cnt <= 10) && (delay(10) == 0));

	if (cnt >= 10) {
		perror("RTC: Failed to get RTC time");
	}

	/* Close SC driver */
	close(sci_fd);

	date->tm_sec  = (int)rtc.sec;
	date->tm_min  = (int)rtc.min;
	date->tm_hour = (int)rtc.hour;
	date->tm_mday = (int)rtc.day;
	date->tm_mon  = rtc.mon - 1;
	date->tm_year = rtc.year - 1900;

	return(0);
}

int
RTCFUNC(set,mx8sc)(struct tm *date, int cent_reg) {
	int							sci_fd;
	int							cnt;
	int							ret;
	imx_dcmd_sc_timer_time_t	rtc;

	rtc.sec  = (uint8_t)date->tm_sec;
	rtc.min  = (uint8_t)date->tm_min;
	rtc.hour = (uint8_t)date->tm_hour;
	rtc.day  = (uint8_t)date->tm_mday;
	rtc.mon  = (uint8_t)(date->tm_mon + 1);
	rtc.year = (uint16_t)(date->tm_year + 1900);

	if(smc_call_en) {
		uint64_t			year_mon, day_hour, min_sec;
		imx_smc_status_t	smc_status;
		year_mon =  ((rtc.year << IMX_FSL_SIP_SRTC_YEAR_SHIFT) & IMX_FSL_SIP_SRTC_YEAR_MASK) |
					((rtc.mon  << IMX_FSL_SIP_SRTC_MON_SHIFT)  & IMX_FSL_SIP_SRTC_MON_MASK);
		day_hour =  (uint64_t)(((rtc.day  << IMX_FSL_SIP_SRTC_DAY_SHIFT)  & IMX_FSL_SIP_SRTC_DAY_MASK)  |
					((rtc.hour << IMX_FSL_SIP_SRTC_HOUR_SHIFT) & IMX_FSL_SIP_SRTC_HOUR_MASK));
		min_sec  =  (uint64_t)(((rtc.min  << IMX_FSL_SIP_SRTC_MIN_SHIFT)  & IMX_FSL_SIP_SRTC_MIN_MASK)  |
					((rtc.sec  << IMX_FSL_SIP_SRTC_SEC_SHIFT)  & IMX_FSL_SIP_SRTC_SEC_MASK));

		/* get proper I/O privledges for smc call */
		if (ThreadCtl(_NTO_TCTL_IO_PRIV, NULL) == -1) {
			perror("Can not obtain I/O privledges");
			return (0);
		}

		/* set RTC time by smc call */
		smc_status = imx_sec_firmware_psci(IMX_FSL_SIP_SRTC, IMX_FSL_SIP_SRTC_SET_TIME, year_mon, day_hour, min_sec);
		if (smc_status != IMX_PSCI_SUCCESS) {
			perror("RTC: Failed to set RTC time");
			return (0);
		}
	}
	else {
		/* Open SC driver */
		sci_fd = open(sc_name, O_RDWR);
		if (sci_fd < 0) {
			perror("RTC: Failed to open SC device @ /dev/sc");
			return (0);
		}

		/* set the RTC */
		cnt = 0;
		do {
			ret = devctl(sci_fd, IMX_DCMD_SC_TIMER_SET_RTC_TIME, &rtc, sizeof(rtc), NULL);
			cnt++;
		} while ((ret == EAGAIN) && (cnt <= 10) && (delay(10) == 0));

		if (cnt >= 10) {
			perror("RTC: Failed to set RTC time");
		}

		/* Close SC driver */
		close(sci_fd);
	}

	return (0);
}

#ifdef RTCALARM
int
RTCFUNC(set_alarm,mx8sc)(const char* alarm_time_str)
{
	uint32_t		alarm_time = 0;
	int				sci_fd;
	int				cnt;
	int				ret;
	imx_dcmd_sc_timer_time_t	rtc;
	struct tm		        date = {0};
	time_t				time_secs;

	alarm_time = (uint32_t)strtoul (alarm_time_str, NULL, 0);

	/* Open SC driver */
	sci_fd = open(sc_name, O_RDWR);
	if (sci_fd < 0) {
		perror("RTC: Failed to open SC device @ /dev/sc");
		return (0);
	}

	/* get the RTC */
	cnt = 0;
	do {
		ret = devctl(sci_fd, IMX_DCMD_SC_TIMER_GET_RTC_TIME, &rtc, sizeof(rtc), NULL);
		cnt++;
	} while ((ret == EAGAIN) && (cnt <= 10) && (delay(10) == 0));

	if (cnt >= 10) {
		perror("RTC: Failed to get RTC time");
		close(sci_fd);
		return (0);
	}

#ifdef CLK_MX8_DEBUG
	printf("rtc before alarm: time is %04d/%02d/%02d %02d:%02d:%02d\n",
			rtc.year,rtc.mon,rtc.day,rtc.hour,rtc.min,rtc.sec);
#endif //def CLK_MX8_DEBUG

	date.tm_sec  = (int)rtc.sec;
	date.tm_min  = (int)rtc.min;
	date.tm_hour = (int)rtc.hour;
	date.tm_mday = (int)rtc.day;
	date.tm_mon  = rtc.mon - 1;
	date.tm_year = rtc.year - 1900;

	time_secs = mktime(&date);				/* Convert time struct to time in seconds. */
	time_secs += (time_t)alarm_time;			/* Add requested seconds. */

	(void) gmtime_r(&time_secs, &date);	/* Convert back to RTC time. */
	rtc.sec  = (uint8_t)date.tm_sec;
	rtc.min  = (uint8_t)date.tm_min;
	rtc.hour = (uint8_t)date.tm_hour;
	rtc.day  = (uint8_t)date.tm_mday;
	rtc.mon  = (uint8_t)(date.tm_mon + 1);
	rtc.year = (uint16_t)(date.tm_year + 1900);

#ifdef CLK_MX8_DEBUG
	printf("rtc set alarm: time is %04d/%02d/%02d %02d:%02d:%02d\n",
			rtc.year,rtc.mon,rtc.day,rtc.hour,rtc.min,rtc.sec);
#endif //def CLK_MX8_DEBUG

	/* Set the RTC alarm time. */
	cnt = 0;
	do {
		ret = devctl(sci_fd, IMX_DCMD_SC_TIMER_SET_RTC_ALARM, &rtc, sizeof(rtc), NULL);
		cnt++;
	} while ((ret == EAGAIN) && (cnt <= 10) && (delay(10) == 0));

	if (cnt >= 10) {
		perror("RTC: Failed to set RTC alarm");
	}

	/* Close SC driver */
	close(sci_fd);

	return (0);
}

int
RTCFUNC(enable_alarm,mx8sc)(const char* alarm_enable_str)
{
    int                     cmd = 0;
	int			sci_fd;
	int			cnt;
	int			ret;
	imx_dcmd_sc_irq_en_t	irq_enable;

	// Setup RTC alarm as wakeup source
	irq_enable.resource = (int)SC_R_MU_1A;
	irq_enable.group    = SC_IRQ_GROUP_RTC;
	irq_enable.mask     = SC_IRQ_RTC;

    /* String format is "<enable>". */
    cmd = strtoul(alarm_enable_str, NULL, 0) ? 1 : 0;
#ifdef VERBOSE_SUPPORTED
    if (verbose) {
        fprintf(stderr, "rtc: %s rtc alarm\n", (cmd)?"enabling":"disabling");
    }
#endif

    if (1 == cmd) {
        irq_enable.enable = true;
    } else {
        irq_enable.enable = false;
    }

	/* Open SC driver */
	sci_fd = open(sc_name, O_RDWR);
	if (sci_fd < 0) {
		perror("RTC: Failed to open SC device @ /dev/sc");
		return (0);
	}

	cnt = 0;
	do {
		ret = devctl(sci_fd, IMX_DCMD_SC_IRQ_ENABLE, &irq_enable, sizeof(irq_enable), NULL);
		cnt++;
	} while ((ret == EAGAIN) && (cnt <= 10) && (delay(10) == 0));

	if (cnt >= 10) {
		perror("RTC: Failed to enable RTC alarm");
	}

	/* Close SC driver */
	close(sci_fd);

	return (0);
}
#endif //def RTCALARM
