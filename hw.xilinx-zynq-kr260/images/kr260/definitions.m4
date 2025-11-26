## Boot parameters
define(`__LD_QNX__',            `ldqnx-64.so.2')
define(`__BOOT_ADDR__',         `0x100000')
define(`__ARCH__',              `aarch64le')
define(`__TYPE__',              `raw')
define(`__COMPRESS_ATTR__',     `+compress')
define(`__PROCNTO_MODULES__',   `')
define(`__STARTUP__',           `startup-xzynq-kr260')
define(`__STARTUP_OPTS__',      `-v -u bootm')
define(`__PROCNTO__',           `procnto-smp-instr')
define(`__PROCNTO_OPTS__',      `-v')

## Console
define(`__CONSOLE__',           `/dev/ser1')

## Clock manager
define(`__BOARD_EARLY_START__', `
    ############################################################################################
    ## Clock manager
    ############################################################################################
    display_msg Starting clock manager...
    clock-xzynq -v
')

## Serial driver
define(`__DEVC_DRVR__', `devc-serxzynq')
define(`__DEVC_OPTS__', `-e -F -S 0xFF010000,54')
define(`__DEVC_DEV__', `/dev/ser1')

define(`__DEVC_START__', `
    #######################################################################
    ## Console SERIAL driver
    #######################################################################
    display_msg "Starting serial driver (__DEVC_DEV__)"
    sh -c "__DEVC_DRVR__ __DEVC_OPTS__"
    reopen __CONSOLE__
')

## Block driver
define(`__BLOCK_DRVR__', `devb-ram')

define(`__DEVB_RAM_DRVR__', `devb-ram')
define(`__DEVB_RAM_OPTS__', `ram capacity=512,address=0xfffc0000 disk name=ocm')


define(`__DEVB_DRVR_START__', `__DEVB_RAM_COMMON_START__')

## I2C driver
define(`__I2C_DRVR__', `i2c-xzynq')
define(`__I2C_OPTS__', `-p0xFF030000 -i50 --u1')
define(`__I2C_DEV__', `/dev/i2c1')

## SPI driver
define(`__IO_SPI_DRVR__', `spi-xzynq-ultrascale')
define(`__IO_SPI_START__',`
    ############################################################################################
    ## SPI driver
    ############################################################################################
    # Since SPI is not wired to any connector on the KR260 board, SPI has been disabled by default.
    # To enable it, use SPI-enabled custom PL image and uncomment driver commands.
    #
    # display_msg "Starting SPI master driver ..."
    `#' __IO_SPI_DRVR__
    # waitfor /dev/io-spi
')

## NOR Flash Driver
define(`__NOR_DRVR__', `devf-xzynq-qspi')
define(`__NOR_DRVR_OPTS__', `-s verbose=2,numcs=1,soc=input_clk=80000000:bus_speed=40000000:irq=47:base_addr=0xFF0F0100:delay_addr=0xFF180390:rst_addr=0xFF5E0238:clk_id=21')
define(`__NOR_START__',`
    ############################################################################################
    ## NOR Flash Driver
    ############################################################################################
    display_msg "Starting QSPI NOR flash driver..."
     __NOR_DRVR__  __NOR_DRVR_OPTS__
')

## Network driver
define(`__NET_DRVR__', `devs-cgem.so')
define(`__NET_OPTS__', `-m fdt -d cgem')
define(`__NET_DEV__', `cgem0, cgem1')

define(`__IO_SPI_CFG_CONTENTS__', `
[globals]
verbose=7

[bus]
busno=0
name=spi0
base=0xFF040000
irq=51
input_clock=300000000
bs=rst_paddr=0xFF5E0238,rst_mask=0x8

[dev]
parent_busno=0
devno=0
name=dev0
clock_rate=5000000
word_width=8

[bus]
busno=1
name=spi1
base=0xFF050000
irq=52
input_clock=300000000
bs=rst_paddr=0xFF5E0238,rst_mask=0x10

[dev]
parent_busno=1
devno=0
name=dev0
clock_rate=5000000
word_width=8
')

## USB driver
define(`__USB_HOST_DRVR__', `devu-hcd-xzynq-xhci.so')
define(`__USB_HOST_OPTS__', `-d hcd-xzynq-xhci ioport=0xFE200000,irq=97,ioport=0xFE300000,irq=102')

## RTC
define(`__RTC_DRVR__', `rtc')
define(`__RTC_OPTS__', `hw')
define(`__RTC_START__', `
    ############################################################################################
    ## RTC utility
    ############################################################################################
    display_msg "Setting OS clock from RTC ..."
    __RTC_DRVR__ __RTC_OPTS__
')

## Board specific files
define(`__BOARD_FILES__', `
############################################################################
### uncomment for board clock manager
############################################################################
/sbin/clock-xzynq=clock-xzynq
## Needed for reflash script
/usr/bin/awk=awk
###########################################################################
## GPIO
###########################################################################
/lib/libgpio-xzynq.so=libgpio-xzynq.so
')
