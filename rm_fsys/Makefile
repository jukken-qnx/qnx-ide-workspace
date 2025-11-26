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
#	Makefile for Neutrino Tar filesystem
#

CC = qcc
LD = qcc

DEBUG = -g

TARGET = -Vgcc_ntox86_64
#TARGET = -Vgcc_ntoarmv7le
#TARGET = -Vgcc_ntoaarch64le

CFLAGS += $(DEBUG) $(TARGET) -Wall
LDFLAGS+= $(DEBUG) $(TARGET)


TFS_OBJS = main.o parse_tar.o iofuncs.o

BINS = tfs

all:	$(BINS)

clean:
	rm -f *.o $(BINS)
	cd solutions && make clean_soln

tfs:  $(TFS_OBJS)
	$(LD) $(LDFLAGS) $(TFS_OBJS) -o tfs

$(TFS_OBJS): tfs.h
