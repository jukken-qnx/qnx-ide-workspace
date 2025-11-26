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
#	Makefile for interrupt project
#

DEBUG = -g
CC = qcc
LD = qcc

#TARGET = -Vgcc_ntox86_64
TARGET = -Vgcc_ntoaarch64le



CFLAGS += $(DEBUG) $(TARGET) -Wall
LDFLAGS+= $(DEBUG) $(TARGET)

BINS = intsimple

all:	$(BINS)

clean:
	rm -f *.o $(BINS)
	cd solutions && make clean

