#
# Copyright (c) 2025, BlackBerry Limited. All rights reserved.
#
# BlackBerry Limited and its licensors retain all intellectual property and
# proprietary rights in and to this software and related documentation. Any
# use, reproduction, disclosure or distribution of this software and related
# documentation without an express license agreement from BlackBerry Limited
# is strictly prohibited.
#

#
#       Makefile for further resource managers project
#

DEBUG = -g
CC = qcc
LD = qcc

#TARGET = -Vgcc_ntox86_64
TARGET = -Vgcc_ntoaarch64le

CFLAGS += $(DEBUG) $(TARGET) -Wall
LDFLAGS+= $(DEBUG) $(TARGET) -lsecpol


BINS =  pulse_rcv pulse_snd ionotify ionotify_client_pulse \
		ionotify_client_poll thread_pool get_pulse intwait \
		time2 timectrl io_msg io_msg_client ionotify_client_close \
		thread_pool_unblock

all:    $(BINS)

clean:
	rm -f *.o $(BINS)
	cd solutions && make clean_soln
	

time2.o: time2.c timedctl.h

timectrl.o: timectrl.c timedctl.h

pulse_rcv.o: pulse_rcv.c pulse.h

pulse_snd.o: pulse_snd.c pulse.h

ionotify.o: ionotify.c ionotify.h

ionotify_client_select.o: ionotify_client_select.c ionotify.h

ionotify_client_pulse.o: ionotify_client_pulse.c ionotify.h

ionotify_client_close.o: ionotify_client_close.c ionotify.h
