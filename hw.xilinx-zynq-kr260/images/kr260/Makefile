ROOT_DIR := $(notdir $(CURDIR))
ifndef QCONFIG
QCONFIG=qconfig.mk
endif
include $(QCONFIG)

HOST_MKIFS := mkifs
HOST_MKI := mki
# We need to use a full path to avoid getting the QNX mkimage tool.
HOST_UBOOT_MKIMAGE := /usr/bin/mkimage

# NOTE: This value must match the '[image=<start_addr>]' value in the build file.
IMAGE_BASE_ADDR := 0x100000

SUFFIXES := .build .ifs .ui

PROCESSOR = aarch64
BUILD_TEMPLATE = $(CURDIR)/../../../Templates_build_sdp800
BOARD=kr260
INSTALL=../../install

.PHONY: all clean

all:  ifs-$(BOARD).ui QNX-IFS

ifs-$(BOARD).ui: $(BOARD).build
	$(HOST_MKIFS) -vvv -r $(INSTALL) $(MKIFSFLAGS) $^ ifs-$(BOARD).raw
	$(HOST_MKI) -a $(IMAGE_BASE_ADDR) -A arm64 ifs-$(BOARD).raw $@
	$(RM_HOST) ifs-$(BOARD).raw

QNX-IFS: ifs-$(BOARD).ui
	$(CP_HOST) $^ $@

boot.scr: boot.sh
	$(HOST_UBOOT_MKIMAGE) -A arm64 -T script -d $^ $@

clean:
	$(RM_HOST) ifs-$(BOARD).ui
	$(RM_HOST) QNX-IFS

-include $(BUILD_TEMPLATE)/template.mk
