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
#	Makefile for rm_writing project
#


DEBUG = -g
CC = qcc
LD = qcc

#TARGET = -Vgcc_ntox86_64
#TARGET = -Vgcc_ntoarmv7le
TARGET = -Vgcc_ntoaarch64le


CFLAGS += $(DEBUG) $(TARGET) -Wall
LDFLAGS+= $(DEBUG) $(TARGET) -lsecpol

BINS = example time nonblock unblock nb_client unblock_close_client unblock_close_server readone 

#BINS += unblock

all:	$(BINS)

clean:
	rm -f *.o $(BINS) *.tmp
	cd solutions; make clean_solutions

nb_client.o: nb_client.c nb.h

nonblock.o: nonblock.c nb.h

unblock.o: unblock.c nb.h

unblock_close_client.o: unblock_close_client.c nb.h

unblock_close_server.o: unblock_close_server.c nb.h