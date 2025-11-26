#
# Copyright (c) 2025, BlackBerry Limited. All rights reserved.
#
# BlackBerry Limited and its licensors retain all intellectual property and
# proprietary rights in and to this software and related documentation. Any
# use, reproduction, disclosure or distribution of this software and related
# documentation without an express license agreement from BlackBerry Limited
# is strictly prohibited.
#

DEBUG = -g
CC = qcc
LD = qcc

#TARGET = -Vgcc_ntox86_64
TARGET = -Vgcc_ntoaarch64le

LIBS = -lsmmu -lsecpol

CFLAGS += $(DEBUG) $(TARGET) -Wc,-Wall
LDFLAGS+= $(DEBUG) $(TARGET) -lio-char $(LIBS)

BINS = devc-demo
OBJS = main.o

all:	$(BINS)

clean:
	rm -f *.o $(BINS)

devc-demo: $(OBJS)
	$(LD) $(OBJS) $(LDFLAGS) -o $@
