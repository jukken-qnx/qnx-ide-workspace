COV_NAME := flash_boards

COV_DEPS :=                     \
    src/hardware/flash/mtd-snor \
    src/hardware/flash/mtd-flash

COV_ROOT = $(realpath $(CURDIR)/../../../..)
