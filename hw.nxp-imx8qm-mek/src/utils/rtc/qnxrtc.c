/*
 * $QNXLicenseC:
 * Copyright 2019, 2021-2025 BlackBerry Limited.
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

#ifdef VERBOSE_SUPPORTED
#define VERBOSE_OPTIONS "v"
#else
#define VERBOSE_OPTIONS
#endif

#ifdef SLOWADJUST
#define SLOWADJUST_OPTIONS "r:S:"
#else
#define SLOWADJUST_OPTIONS
#endif

#ifdef RTCALARM
#define RTCALARM_OPTIONS "a:A:"
#else
#define RTCALARM_OPTIONS
#endif

#ifdef SLOWADJUST
static long		rate = 100;
static long		maxsec = 60;
#endif
#ifdef VERBOSE_SUPPORTED
int		verbose=0;
#endif
static struct chip_loc	rtc_chip;
static union {
	int			fd;
	volatile uint8_t	*p;
	uintptr_t	port;
}   chip_base;

#ifdef RTCALARM
#define ALARM_STR_LEN 64
static char	alarm_time_string[ALARM_STR_LEN] = {0};
static char	alarm_enable_string[ALARM_STR_LEN] = {0};
static char	enable_alarm = 0;
static char	set_alarm = 0;
#endif

unsigned
chip_read(unsigned off, unsigned size) {
	unsigned	disp = (off << rtc_chip.reg_shift);
	unsigned	val = 0;

	switch (rtc_chip.access_type) {
	case RESMGR:
		off |= rtc_chip.dev_read_addr << 16;
		switch(size) {
		case 8:
			pread(chip_base.fd, &val, 1, (off_t)off);
			break;
		case 16:
			pread(chip_base.fd, &val, 2, (off_t)off);
			break;
		case 32:
			pread(chip_base.fd, &val, 4, (off_t)off);
			break;
		default:
			break;
		}
		break;
	case IOMAPPED:
		switch(size) {
		case 8:
			val = in8(chip_base.port + disp);
			break;
		case 16:
			val = in16(chip_base.port + disp);
			break;
		case 32:
			val = in32(chip_base.port + disp);
			break;
		default:
			break;
		}
		break;
	case MEMMAPPED:
	default:
		switch(size) {
		case 8:
			val = chip_base.p[disp];
			break;
		case 16:
			val = *(volatile uint16_t *)&chip_base.p[disp];
			break;
		case 32:
			val = *(volatile uint32_t *)&chip_base.p[disp];
			break;
		default:
			break;
		}
		break;
	}
	return(val);
}

void
chip_write(unsigned off, unsigned val, unsigned size) {
	unsigned	disp = (off << rtc_chip.reg_shift);

	switch (rtc_chip.access_type) {
	case RESMGR:
		off |= rtc_chip.dev_write_addr << 16;
		switch(size) {
		case 8:
			pwrite(chip_base.fd, &val, 1, (off_t)off);
			break;
		case 16:
			pwrite(chip_base.fd, &val, 2, (off_t)off);
			break;
		case 32:
			pwrite(chip_base.fd, &val, 4, (off_t)off);
			break;
		default:
			break;
		}
		break;
	case IOMAPPED:
		switch(size) {
		case 8:
			out8(chip_base.port + disp, (uint8_t)val);
			break;
		case 16:
			out16(chip_base.port + disp, (uint16_t)val);
			break;
		case 32:
			out32(chip_base.port + disp, val);
			break;
		default:
			break;
		}
		break;
	case MEMMAPPED:
	default:
		switch(size) {
		case 8:
			chip_base.p[disp] = (uint8_t)val;
			break;
		case 16:
			*(volatile uint16_t *)&chip_base.p[disp] = (uint16_t)val;
			break;
		case 32:
			*(volatile uint32_t *)&chip_base.p[disp] = val;
			break;
		default:
			break;
		}
		break;
	}
}

static struct rtc_desc clocks[] ={
	{ .name = "hw",			.init = NULL, .get = NULL, .set = NULL },
	{ .name = "at",			.init = init_mc146818, .get = get_mc146818, .set = set_mc146818 },
	{ .name = "ps/2",		.init = init_mc146818, .get = get_mc146818, .set = set_mc146818 },
	{ .name = "mc146818",	.init = init_mc146818, .get = get_mc146818, .set = set_mc146818 },
	{ .name = "ds1386",		.init = init_ds1386, .get = get_ds1386, .set = set_ds1386 },
	{ .name = "ds15x1",		.init = init_ds15x1, .get = get_ds15x1, .set = set_ds15x1 },
	{ .name = "ds1743",		.init = init_ds1743, .get = get_ds1743, .set = set_ds1743 },
	{ .name = "ds3232",		.init = init_ds3232, .get = get_ds3232, .set = set_ds3232},
	{ .name = "isl1208",	.init = init_isl1208, .get = get_isl1208, .set = set_isl1208 },
	{ .name = "rtc72423",	.init = init_rtc72423, .get = get_rtc72423, .set = set_rtc72423 },
	{ .name = "m48t37",		.init = init_m48t37, .get = get_m48t37, .set = set_m48t37 },
	{ .name = "m48t5x",		.init = init_m48t5x, .get = get_m48t5x, .set = set_m48t5x },
	{ .name = "m41t00",		.init = init_m41t00, .get = get_m41t00, .set = set_m41t00 },
	{ .name = "m41t6x",		.init = init_m41t6x, .get = get_m41t6x, .set = set_m41t6x },
	{ .name = "s35390",		.init = init_s35390, .get = get_s35390, .set = set_s35390 },
	{ .name = "mc9s08dz60",	.init = init_mc9s08dz60, .get = get_mc9s08dz60, .set = set_mc9s08dz60 },
	{ .name = "max8925",	.init = init_max8925, .get = get_max8925, .set = set_max8925 },
	{ .name = "pcf2127at",	.init = init_pcf2127at, .get = get_pcf2127at, .set = set_pcf2127at},
	{ .name = "rx6110",		.init = init_rx6110, .get = get_rx6110, .set = set_rx6110},
	{ .name = "tps65910",	.init = init_tps65910, .get = get_tps65910, .set = set_tps65910 },
#if (defined __aarch64__)
	{ .name = "primecell",	.init = init_primecell, .get = get_primecell, .set = set_primecell },
	{ .name = "pmqcom",		.init = init_pmqcom, .get = get_pmqcom, .set = set_pmqcom },
	{ .name = "mt2712",		.init = init_mt2712, .get = get_mt2712, .set = set_mt2712 },
	{ .name = "mcp7941x",	.init = init_mcp7941x, .get = get_mcp7941x, .set = set_mcp7941x },
	{ .name = "mx8msrtc",	.init = init_mx8msrtc, .get = get_mx8msrtc, .set = set_mx8msrtc},
#if (defined VARIANT_mt8678)
	{ .name = "mt8678",	    .init = init_mt8678, .get = get_mt8678, .set = set_mt8678},
#endif
#if (defined VARIANT_imx8x)
	{ .name = "mx8sc",		.init = init_mx8sc, .get = get_mx8sc, .set = set_mx8sc },
#endif
#if (defined VARIANT_imx9)
	{ .name = "mx93bbnsm",	.init = init_mx93bbnsm, .get = get_mx93bbnsm, .set = set_mx93bbnsm},
#endif
#if (defined VARIANT_imx95)
	{ .name = "mx95bbnsm",	.init = init_mx95bbnsm, .get = get_mx95bbnsm, .set = set_mx95bbnsm},
#endif
	{ .name = "xzynq",		.init = init_xzynq, .get = get_xzynq, .set = set_xzynq },
#endif
	{.name = NULL,			.init = NULL, .get = NULL, .set = NULL }
};

#ifdef RTCALARM
static struct rtc_alarm_desc rtc_alarm[] ={
	{ .name = "ds3232", .set_alarm = set_alarm_ds3232, .enable_alarm = enable_alarm_ds3232},
#if (defined __aarch64__)
	{ .name = "pmqcom", .set_alarm = set_alarm_pmqcom, .enable_alarm = enable_alarm_pmqcom },
#endif
#if (defined VARIANT_imx8x)
	{ .name = "mx8sc",	.set_alarm = set_alarm_mx8sc, .enable_alarm = enable_alarm_mx8sc },
#endif
	{ .name = NULL, .set_alarm = NULL, .enable_alarm = NULL }
};
#endif

static void
rtc_list(void) {
	int		i;

	for(i = 0; clocks[i].name != NULL; ++i) {
		fprintf(stderr, "%s%s", (i==0)? "" : "|", clocks[i].name);
	}
}

int
main(int argc, char *argv[]) {
	int			clk,setflag=0, local=0;
	struct tm	*p,local_time;
	int			opt, error=0;
	time_t		timevar;
	int			size;
	char		*given_name;
#ifdef RTCALARM
	int			alarm_idx = 0;
	size_t		src_len;
#endif

	rtc_chip.phys = NIL_PADDR;
	rtc_chip.resmgr_path[0] = '\0';
	rtc_chip.access_type = NONE;
	rtc_chip.century_reg = UNSET;
	rtc_chip.optstr = NULL;
	while ((opt=getopt(argc,argv,"b:ls" SLOWADJUST_OPTIONS RTCALARM_OPTIONS VERBOSE_OPTIONS))!=-1) {
		switch(opt) {
			case 'b':
				rtc_chip.phys = strtoull(optarg, &optarg, 16);
				if(*optarg == ',') {
					rtc_chip.reg_shift = (unsigned)strtoul(optarg+1, &optarg, 16);
				}
				if(*optarg == ',') {
					rtc_chip.access_type = (int)strtol(optarg+1, &optarg, 0);
				}
				if(*optarg == ',') {
					rtc_chip.century_reg = (int)strtol(optarg+1, &optarg, 0);
				}
				break;
			case 'l':
				local++;
				break;
#ifdef SLOWADJUST
			case 'r': rate = strtol(optarg, NULL, 0);	break;
			case 'S': maxsec = strtol(optarg, NULL, 0); break;
#endif
			case 's':
				setflag++;
				break;
#ifdef RTCALARM
			case 'a':
				src_len = strlcpy(alarm_enable_string, optarg, sizeof(alarm_enable_string));
				if (src_len >= sizeof(alarm_enable_string)) {
					fprintf(stderr,"rtc: The <alarm_enable> option to '-a' is too long (max length %u)\n", ALARM_STR_LEN);
					error++;
				} else {
					enable_alarm = 1;
				}
				break;

			case 'A':
				src_len = strlcpy(alarm_time_string, optarg, sizeof(alarm_time_string));
				if (src_len >= sizeof(alarm_time_string)) {
					fprintf(stderr,"rtc: The <alarm_time> option to '-A' is too long (max length %u)\n", ALARM_STR_LEN);
					error++;
				} else {
					set_alarm = 1;
				}
				break;
#endif
#ifdef VERBOSE_SUPPORTED
			case 'v': verbose++; break;
#endif
			default:
				error++;
				break;
		}
	}

	if((argc-optind)>2) {
		error++;
		fprintf(stderr,"rtc: Too many command line operands.\n");
	} else {
		if ((argc-optind)<1) {
			error++;
			fprintf(stderr,"rtc: Must specify a clock type (");
			rtc_list();
			fprintf(stderr, ").\n");
		}
	}

#ifdef __QNXNTO__
	if(ThreadCtl(_NTO_TCTL_IO,NULL) == -1) {
		perror("Can not obtain I/O privledges");
		++error;
	}
#endif

	if(error != 0) {
		exit(EXIT_FAILURE);
	}

	clk = 0;
	given_name = argv[optind];
	for( ;; ) {
		if(clocks[clk].name == NULL) {
			switch(load_external_clock(given_name, &clocks[clk])) {
			case 0:
				fprintf(stderr, "rtc: %s - Unknown clock type. Must be ", given_name);
				rtc_list();
				fprintf(stderr, ".\n");
				exit(EXIT_FAILURE);
				break;

			case -1:	/* already reported problem */
				exit(EXIT_FAILURE);
				break;
			default:
				break;
			}
			break;
		}
		if(strcmp(clocks[clk].name, given_name) == 0) {
			if(clocks[clk].init != NULL) break;
			/*
				Specified 'hw' for the name. Figure out what hardware
				is on the system.
			*/
			given_name = query_clock_hw(&rtc_chip);
			if(given_name == NULL) {
				exit(EXIT_FAILURE);
			}
			clk = -1; /* run the list again */
		}
		++clk;
	}

#ifdef RTCALARM
	if (set_alarm || enable_alarm) {
		alarm_idx = 0;
		for( ;; ) {
			if (rtc_alarm[alarm_idx].name == NULL) {
				fprintf(stderr, "rtc: setting/enabling alarm is not supported for this clock type.\n");
				set_alarm = 0;
				enable_alarm = 0;
				exit(EXIT_FAILURE);
			}
			if(strcmp(rtc_alarm[alarm_idx].name, given_name) == 0) {
				if (((rtc_alarm[alarm_idx].set_alarm != NULL) || !set_alarm) &&
					((rtc_alarm[alarm_idx].enable_alarm != NULL) || !enable_alarm)) break;

			}
			++alarm_idx;
		}
	}
#endif

	/* Command line options overwrites optstr from syspage */
	if((argv[optind+1] != NULL) && (argv[optind+1][0] != 0)) {
		size = clocks[clk].init(&rtc_chip, &argv[optind+1]);
	} else {
		size = clocks[clk].init(&rtc_chip, &rtc_chip.optstr);
	}

	if(rtc_chip.optstr) {
		free(rtc_chip.optstr);
	}

	if(size < 0) {
		exit(EXIT_FAILURE);
	}
	if(size > 0) {
		switch (rtc_chip.access_type) {
		case RESMGR:
			chip_base.fd = open(rtc_chip.resmgr_path, O_RDWR);
			if(chip_base.fd == -1) {
				perror("Can not obtain access to RTC chip");
				exit(EXIT_FAILURE);
			}
			break;
		case IOMAPPED:
			chip_base.port = mmap_device_io((size_t)(size << rtc_chip.reg_shift), rtc_chip.phys);
			if(chip_base.port == (uintptr_t)MAP_FAILED) {
				perror("Can not obtain access to RTC chip");
				exit(EXIT_FAILURE);
			}
			break;
		case MEMMAPPED:
		default:
			chip_base.p = mmap_device_memory(NULL, (size_t)(size << rtc_chip.reg_shift), PROT_READ|PROT_WRITE|PROT_NOCACHE, 0, rtc_chip.phys);
			if(chip_base.p == MAP_FAILED) {
				perror("Can not obtain access to RTC chip");
				exit(EXIT_FAILURE);
			}
			break;
		}
	}

#ifdef RTCALARM
	if (set_alarm) {
		if (rtc_alarm[alarm_idx].set_alarm(alarm_time_string) != EOK) {
			exit(EXIT_FAILURE);
		}
	}

	if (enable_alarm) {
		if (rtc_alarm[alarm_idx].enable_alarm(alarm_enable_string) != EOK) {
			exit(EXIT_FAILURE);
		}
	}

	if (set_alarm || enable_alarm) {
		/* Don't handle other options if rtc alarm has been set/enabled. */
		exit(EXIT_SUCCESS);
	}
#endif

/*
 *	If -s option is true, read & decompose the QNX System Date.
 */
	if (setflag) {
		time(&timevar);		/* Get UTC	time.				*/
		/*
			printf("time = %ld\n",timevar);
		*/
		if (local) {
			p = localtime(&timevar);	/* Break-down into localtime.	*/
		} else {
			p = gmtime(&timevar);		/* Break-down into UTC time.	*/
		}

		if (p == NULL) {
			printf("rtc set: Failed to get time\n");
			exit(EXIT_FAILURE);
		}
		#ifdef VERBOSE_SUPPORTED
		if (verbose) {
			printf("rtc set: current OS time is %d/%d/%d %d:%d:%d %s\n",
							p->tm_year+1900,p->tm_mon+1,p->tm_mday,p->tm_hour,p->tm_min,p->tm_sec,
							local?"(Local)":"(UTC)");
		}
		#endif
		if(clocks[clk].set(p, rtc_chip.century_reg) < 0) {
			exit(EXIT_FAILURE);
		}
	} else {
		p = &local_time;
		memset(p, 0, sizeof(*p));
		p->tm_isdst = -1;
		if(clocks[clk].get(p, rtc_chip.century_reg) < 0) {
			exit(EXIT_FAILURE);
		}
		#ifdef VERBOSE_SUPPORTED
		if (verbose) {
			printf("rtc get: current RTC time is %d/%d/%d %d:%d:%d %s\n",
							p->tm_year+1900,p->tm_mon+1,p->tm_mday,p->tm_hour,p->tm_min,p->tm_sec,
							local?"(Local)":"(UTC)");
		}
		#endif

		/* If local time, don't use dst as "timezone" subtracted below is always standard time */
		if ( local == 0 ) {
			p->tm_isdst = 0;
		}

		timevar = mktime(p);

		/*
		 *	MKTIME() assumes local time and will
		 *	subtract timezone to obtain UTC
		 */


		#ifdef DIAG
		printf("tm_isdst = %d\n",p->tm_isdst);
		printf("timezone = %ld\n",timezone);
		printf("timevar = mktime(p) = %u\n",timevar);
		#endif

		/*
		 *	If hardware time was already in UTC, then we
		 *	overcompensated and must re-adjust to UTC.
		 */

		if ( local == 0 ) {
			timevar -= timezone;
		}

		/* Set QNX UTC time.	*/
		{
			struct timespec new, cur;
			long sec, usec;
			int rc = -1;
#ifdef SLOWADJUST
#ifndef __QNXNTO__
#ifdef VERBOSE_SUPPORTED
			long int c,d;
#endif
#endif
#endif

			new.tv_nsec = 0;
			new.tv_sec = timevar;

#ifdef SLOWADJUST
#ifndef __QNXNTO__
			getclock(TIMEOFDAY, &cur);

			if((sec = new.tv_sec - cur.tv_sec) >= -maxsec  &&  sec <= maxsec) {
				usec  = new.tv_sec*1000000 + new.tv_nsec/1000;
				usec -= cur.tv_sec*1000000 + cur.tv_nsec/1000;
#ifdef VERBOSE_SUPPORTED
				if (verbose) {
					if (!qnx_adj_time(0,0,&c,&d)) {
						if (d) {
							fprintf(stderr,"Time is currently being adjusted %d ns/tick, %d ticks remaining\n",c,d);
							fprintf(stderr,"Will override.\n");
						}
					}
				}
#endif

				rc = qnx_adj_time(usec, rate, NULL, NULL);

#ifdef VERBOSE_SUPPORTED
				if (verbose)
				do {
					sleep(1);
					if (!qnx_adj_time(0,0,&c,&d)) {
						fprintf(stderr,"%d ns/tick, %d ticks remaining\n",c,d);
					} else break;
				} while (d!=0);
#endif

				}
#else
			/* Neutrino version */

			clock_gettime(CLOCK_REALTIME,&cur);

			/* under nto this is more complicated. You can't just specify
				the total time to be adjusted, rather, you must specify
				an amount per tick and a number of ticks (the product of
				which is the total time). This means that some sort of
				factoring algorithm must be used to produce an nsec
				per-tick amount and a number of ticks which will equal
				the total time required. */

			sec = new.tv_sec - cur.tv_sec;
			if((sec >= -maxsec)  &&  (sec <= maxsec)) {
				struct _clockadjust adj;

#ifdef VERBOSE_SUPPORTED
				if (verbose != 0)
				{
					printf("rtc read: attempting slow adjust (delta = %ld sec.)\n",sec);
				}
#endif
				usec  = new.tv_sec*1000000 + new.tv_nsec/1000;
				usec -= cur.tv_sec*1000000 + cur.tv_nsec/1000;

				/* we want usec*1000 total ns over 'rate' clock ticks */
				adj.tick_nsec_inc=(int)(1000L*(usec/rate)); /* may be up to 'rate' usec of error */

				/*zzx need to check two things: first, that the error time
					is not greater than our allowable threshold, and
					second, that the per tick amount is not greater
					than the amount of time in a tick */

				adj.tick_count = (unsigned int)rate;
#ifdef VERBOSE_SUPPORTED
				if (verbose) {
					printf("rtc read: Adjusting clock %ld000 nsec\n",usec);
					printf("rtc read: (%ld nsec per tick over %ld ticks)\n",(long)adj.tick_nsec_inc,(long)adj.tick_count);
				}
#endif
				rc= ClockAdjust(CLOCK_REALTIME,&adj,NULL);
#ifdef VERBOSE_SUPPORTED
				if (verbose>1) {
					do {
						sleep(1);
						ClockAdjust(CLOCK_REALTIME,NULL,&adj);
						printf("rtc adj: tick_count=%ld\n",(long)adj.tick_count);
					} while (adj.tick_count!=0);
				}
#endif
			}
#endif   /* __QNXNTO__ defined */
#endif   /* SLOWADJUST is supported */

			if(rc == -1) {
#ifdef __QNXNTO__
				if (clock_settime(CLOCK_REALTIME,&new)) {
#else
				if(setclock(TIMEOFDAY, &new)) {
#endif
					perror("Can't set system time");
					exit(EXIT_FAILURE);
				}
			}
		}
	}

	return 0;
}
