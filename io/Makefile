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
#	Makefile for io project
#

DEBUG = -g
CC = qcc
LD = qcc

#TARGET = -Vgcc_ntox86_64
TARGET = -Vgcc_ntoaarch64le

CFLAGS += $(DEBUG) $(TARGET) -Wall
LDFLAGS+= $(DEBUG) $(TARGET)

BINS = show_pci typed_memory share_phys_mem_client share_phys_mem_server

all:	$(BINS)

show_pci: show_pci.o
	$(LD) $(LDFLAGS) $^ -lpci -o $@

clean:
	rm -f *.o $(BINS)

