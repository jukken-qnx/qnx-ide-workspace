## Boot parameters
define(`__LD_QNX__',            `ldqnx-64.so.2')
define(`__BOOT_ADDR__',         `0x82300000')
define(`__ARCH__',              `aarch64le')
define(`__TYPE__',              `binary')
define(`__COMPRESS_ATTR__',     `+compress')
define(`__PROCNTO_MODULES__',   `')
define(`__STARTUP__',           `startup-imx8x-qm-cpu-mek')
define(`__STARTUP_OPTS__',      `-s -u reg -W')
define(`__PROCNTO__',           `procnto-smp-instr')
define(`__PROCNTO_OPTS__',      `-mr')

## Console
define(`__CONSOLE__',           `/dev/ser1')

## ENV profile, use to overwrite the common /etc/profile
#define(`__ENV_PROFILE_FILE__',  `etc/imx8_profile')
#define(`__PROFILE_CFG__',       `/__ENV_PROFILE_FILE__ = {
#export HOME=/
#export SYSNAME=nto
#export TERM=qansi
#export PATH=/proc/boot:/sbin:/bin:/usr/bin:/usr/sbin:/usr/libexec
#export LD_LIBRARY_PATH=/proc/boot:/lib:/usr/lib:/lib/dll:/lib/dll/pci
#}')

## System Memory Management Unit (smmu)
ifdef(`__SMMU__', `
define(`__SMMU_DRVR__',          `smmu-armsmmu.so,smmu-cfg-imx8.so')
define(`__SMMU_CFG_FILE_NAME__', `imx8.smmu')
define(`__SMMU_CFG_FILE_PATH__', `__INSTALL_DIR__/etc${PFS}${QNX_TARGET}/etc')
define(`__SMMU_USB_HOST_OPTS__', `-s smmu=on')
')

## Audio driver

## Block driver
define(`__BLOCK_DRVR__', `devb-ram, devb-ahci-mx8x, devb-sdmmc-mx8x')

define(`__DEVB_AHCI_DRVR__', `devb-ahci-mx8x')
#define(`__DEVB_AHCI_OPTS__', `')
#define(`__DEVB_AHCI_DEV__',  `')

define(`__DEVB_AHCI_START__', `
    ############################################################################################
    ## SATA driver
    ## -s option must be enabled in startup option when SATA AHCI driver is used.
    ############################################################################################
    #display_msg Starting SATA driver /dev/hd0 ...
    ifdef(`__SMMU__', `#devb-ahci-mx8x cam cache,bounce,smmu=on', `#devb-ahci-mx8x cam cache') blk ra=64k:2048k,memory="sysram&below4G:sysram",maxio=256,cache=8m ahci ioport=0x5F020000,irq=120,verbose=1
    #waitfor /dev/hd0
')

#define(`__DEVB_NVME_DRVR__', `')
#define(`__DEVB_NVME_OPTS__', `')
#define(`__DEVB_NVME_DEV__', `')

define(`__DEVB_RAM_DRVR__', `devb-ram')
#define(`__DEVB_RAM_OPTS__', `')
#define(`__DEVB_RAM_DEV__', `')

define(`__DEVB_SDMMC_DRVR__', `devb-sdmmc-mx8x')
#define(`__DEVB_RAM_OPTS__', `')
#define(`__DEVB_RAM_DEV__', `')

define(`__DEVB_SDMMC_START__', `
    ############################################################################################
    ## SD memory card / eMMC driver
    ############################################################################################
    ## eMMC uses SD0 controller
    display_msg Starting eMMC driver /dev/emmc0 ...
    devb-sdmmc-mx8x cam ifdef(`__SMMU__', `cache,bounce,smmu=on', `cache') blk ra=64k:2048k,memory="sysram&below4G:sysram",maxio=256,cache=4m disk name=emmc sdio idx=0,emmc,bw=8,verbose=1
    waitfor /dev/emmc0

    ## SD card on CPU board
    display_msg Starting SD memory card driver /dev/sd0 ...
    devb-sdmmc-mx8x cam ifdef(`__SMMU__', `pnp,cache,bounce,smmu=on', `pnp,cache') blk ra=64k:2048k,memory="sysram&below4G:sysram",maxio=256,cache=4m disk name=sd sdio idx=1,bs=vdd1_8:cd=0x5D0D0000^22^726,verbose=1
    waitfor /dev/sd0
')

define(`__DEVB_DRVR_START__', `
__DEVB_SDMMC_START__
__DEVB_AHCI_START__
')

## Network driver
define(`__NET_DRVR__', `devs-ffec.so')
define(`__NET_OPTS__', `-m fdt -m phy_fdt -d ffec')
define(`__NET_DEV__', `ffec0')
ifdef(`__SMMU__', `
define(`__NET_CONF_FILE_NAME__', `io-sock.conf')
define(`__NET_CONF_FILE_CONTENT__', `qnx.smmu="1"')
')

## The io-sock use dhcpcd utility by default, uncomment the line below to use dhclient utility
#define(`__NET_DHCLIENT_SUPPORT__', `')

## USB host driver
define(`__USB_HOST_DRVR__', `devu-hcd-ehci-mx28.so, devu-hcd-imx8-xhci.so')
define(`__LOCAL_EHCI_OPTS__', `-d hcd-ehci-mx28 ioport=0x5B0D0100,irq=299,no_stream,phy=0x5B100000')
define(`__LOCAL_XHCI_OPTS__', `-d hcd-imx8-xhci ioport=0x5b130000,irq=303')
define(`__USB_HOST_OPTS__', `ifdef(`__SMMU_USB_HOST_OPTS__', `__SMMU_USB_HOST_OPTS__') __LOCAL_EHCI_OPTS__ __LOCAL_XHCI_OPTS__')
define(`__USB_HOST_DEV__', `/dev/usb/io-usb-otg, /dev/usb/devu-hcd-ehci-mx28.so, /dev/usb/devu-hcd-imx8-xhci.so')

define(`__USB_START__', `
    #######################################################################
    ## TCPM: Type-C Port Manager
    ## Note: tcpm should be up and running before USB stack.
    #######################################################################
    display_msg Starting USB Type-C Port Manager...
    tcpm-imx8qm &

    ############################################################################################
    ## USB2.0 OTG1 & USB3.0 OTG2
    ############################################################################################
    display_msg "Starting OTG1 & OTG2 controller in the host mode ..."
    io-usb-otg __USB_HOST_OPTS__
foreach(`_x', `    waitfor _x', __USB_HOST_DEV__)

    display_msg "Launching devb-umass ..."
    devb-umass cam pnp dos exe=all disk name=umass
')

## USB device driver
define(`__USB_DEVICE_DRVR__', `devu-dcd-usbumass-mx8-ci.so, devu-dcd-usbser-mx8-ci.so')

## Persistent storge
define(`__PERSISTENT_STORAGE_DEVICE__', `/dev/sd0t179')
#define(`__PERSISTENT_STORAGE_MOUNT_POINT__', `')
#define(`__PERSISTENT_STORAGE_MOUNT_OPTS__', `')
#define(`__PERSISTENT_STORAGE_START__', `')
#define(`__PERSISTENT_STORAGE_FILES__', `')

## Serial driver
define(`__DEVC_DRVR__', `devc-sermx8')
#define(`__DEVC_OPTS__', `')
#define(`__DEVC_DEV__', `')

define(`__DEVC_START__', `
    ############################################################################################
    ## Serial driver
    ##
    ## Note: use -d option to enable DMA mode, default is non-DMA mode
    ############################################################################################
    ## LPUART0 - QNX Console: connected to the USB DEBUG port
    display_msg "Starting serial driver ..."
    ifdef(`__SMMU__', `devc-sermx8 -d -o smmu=on', `devc-sermx8') -e -F -S -u1 -c80000000 0x5A060000,377
    waitfor /dev/ser1

    ## LPUART1 - Uncomment following three lines to initialize LPUART1
    ifdef(`__SMMU__', `#devc-sermx8 -d -o smmu=on', `#devc-sermx8') -F -S -u2 -c80000000 0x5A070000,378
    #waitfor /dev/ser2

    ## LPUART2 - Uncomment following three lines to initialize LPUART2
    ifdef(`__SMMU__', `#devc-sermx8 -d -o smmu=on', `#devc-sermx8') -F -S -u3 -c80000000 0x5A080000,379
    #waitfor /dev/ser3
')

## CAN driver
define(`__CAN_DRVR__', `devcan-flexcan')

define(`__CAN_START__', `
    #######################################################################
    ## FlexCAN0 peripheral used; Bitrate = 250k
    #######################################################################
    display_msg Starting CAN driver (/dev/can0/*)...
    devcan-flexcan -h -b250K can0

    #######################################################################
    ## FlexCAN1 peripheral used; Bitrate = 250k
    #######################################################################
    # Uncomment next two lines to initialize FlexCAN 1 peripheral.
    #display_msg Starting CAN driver (/dev/can1/*)...
    #devcan-flexcan -h -b250K can1

    #######################################################################
    ## FlexCAN2 peripheral used; Bitrate = 250k
    #######################################################################
    # Uncomment next two lines to initialize FlexCAN 2 peripheral.
    #display_msg Starting CAN driver (/dev/can2/*)...
    #devcan-flexcan -h -b250K can2
')

## I2C driver
define(`__I2C_DRVR__', `i2c-lpi2c')
define(`__I2C_OPTS__', `-v -I0 --u 0, -v -I1 --u 1, -v -I4 --u 4, -v -t500 -I6 --u 6, -v -t500 -I8 --u 8, -v -I9 --u 9, -v -I10 --u 10, -v -I11 --u 11, -v -I13 --u 13, -v -I16 --u 16')
define(`__I2C_DEV__', `/dev/i2c0, /dev/i2c1, /dev/i2c4, /dev/i2c6, /dev/i2c8, /dev/i2c9, /dev/i2c10, /dev/i2c11, /dev/i2c13, /dev/i2c16')

## NOR flash driver
define(`__NOR_DRVR__', `devf-nxp-fspi')

define(`__NOR_START__', `
    ############################################################################################
    ## Flash driver
    ############################################################################################
    display_msg "Starting flash driver ..."
    devf-nxp-fspi
    waitfor /dev/fs0
')

## graphics support
#ifdef(`__GRAPHICS__', `
define(`__GRAPHICS_LIB_PATH__', `/usr/lib/graphics/iMX8QM')
define(`__GRAPHICS_SCREEN_OPT__', `-c /usr/lib/graphics/iMX8QM/graphics.conf')

define(`__GRAPHICS_START__', `
    ############################################################################################
    ## Start the screen graphics
    ############################################################################################
    display_msg "Starting Screen Graphics..."
    screen -c /usr/lib/graphics/iMX8QM/graphics.conf
    waitfor /dev/screen
')
define(`__GRAPHICS_BOARD_SPECIFIC_FILES__', `
################################################################################################
## Screen Board Support i.MX8
################################################################################################
/usr/lib/libcapture-board-imx8x-nxp.so=libcapture-board-imx8x-nxp.so
/usr/lib/libcapture-soc-imx8x.so=libcapture-soc-imx8x.so

/usr/lib/graphics/iMX8QM/graphics.conf=graphics/iMX8QM/graphics.conf

/usr/lib/graphics/iMX8QM/libCLC.so=graphics/iMX8QM/libCLC.so
/usr/lib/graphics/iMX8QM/libEGL_viv.so=graphics/iMX8QM/libEGL_viv.so
/usr/lib/graphics/iMX8QM/libg2d.so=graphics/iMX8QM/libg2d.so
/usr/lib/graphics/iMX8QM/libGalcore.so=graphics/iMX8QM/libGalcore.so
/usr/lib/graphics/iMX8QM/libGAL.so=graphics/iMX8QM/libGAL.so
/usr/lib/graphics/iMX8QM/libGLESv2_viv.so=graphics/iMX8QM/libGLESv2_viv.so
/usr/lib/graphics/iMX8QM/libGLSLC.so=graphics/iMX8QM/libGLSLC.so
/usr/lib/graphics/iMX8QM/libOpenCL.so=graphics/iMX8QM/libOpenCL.so
/usr/lib/graphics/iMX8QM/libOpenVG_viv.so=graphics/iMX8QM/libOpenVG_viv.so
/usr/lib/graphics/iMX8QM/libVSC.so=graphics/iMX8QM/libVSC.so
/usr/lib/graphics/iMX8QM/libwfdcfg-imx8qm-hdmi-it6263.so=graphics/iMX8QM/libwfdcfg-imx8qm-hdmi-it6263.so
/usr/lib/graphics/iMX8QM/libwfdcfg-imx8qm-mek-it6263-adv7535.so=graphics/iMX8QM/libwfdcfg-imx8qm-mek-it6263-adv7535.so
/usr/lib/graphics/iMX8QM/libWFDimx8dpu.so=graphics/iMX8QM/libWFDimx8dpu.so
/usr/lib/graphics/iMX8QM/screen-nxp-g2d.so=graphics/iMX8QM/screen-nxp-g2d.so

#/usr/lib/graphics/iMX8QM-debug/libCLC.so=graphics/iMX8QM-debug/libCLC.so
#/usr/lib/graphics/iMX8QM-debug/libEGL_viv.so=graphics/iMX8QM-debug/libEGL_viv.so
#/usr/lib/graphics/iMX8QM-debug/libg2d.so=graphics/iMX8QM-debug/libg2d.so
#/usr/lib/graphics/iMX8QM-debug/libGalcore.so=graphics/iMX8QM-debug/libGalcore.so
#/usr/lib/graphics/iMX8QM-debug/libGAL.so=graphics/iMX8QM-debug/libGAL.so
#/usr/lib/graphics/iMX8QM-debug/libGLESv2_viv.so=graphics/iMX8QM-debug/libGLESv2_viv.so
#/usr/lib/graphics/iMX8QM-debug/libGLSLC.so=graphics/iMX8QM-debug/libGLSLC.so
#/usr/lib/graphics/iMX8QM-debug/libOpenCL.so=graphics/iMX8QM-debug/libOpenCL.so
#/usr/lib/graphics/iMX8QM-debug/libOpenVG_viv.so=graphics/iMX8QM-debug/libOpenVG_viv.so
#/usr/lib/graphics/iMX8QM-debug/libVSC.so=graphics/iMX8QM-debug/libVSC.so
#/usr/lib/graphics/iMX8QM-debug/libwfdcfg-imx8qm-hdmi-it6263.so=graphics/iMX8QM-debug/libwfdcfg-imx8qm-hdmi-it6263.so
#/usr/lib/graphics/iMX8QM-debug/libwfdcfg-imx8qm-mek-it6263-adv7535so=graphics/iMX8QM/libwfdcfg-imx8qm-mek-it6263-adv7535.so
#/usr/lib/graphics/iMX8QM-debug/libWFDimx8dpu.so=graphics/iMX8QM-debug/libWFDimx8dpu.so
#/usr/lib/graphics/iMX8QM-debug/screen-nxp-g2d.so=graphics/iMX8QM-debug/screen-nxp-g2d.so

/lib/dll/screen-vivante.so=screen-vivante.so

')
## PCI driver
define(`__PCI_HW_DRVR__', `pci_hw-nxp-imx8-cpu.so')
define(`__PCI_HW_MODULE__', `pci_hw-nxp-imx8-cpu.so')
define(`__PCI_BUS_SCAN_LIMIT__', `10')
#define(`__PCI_MODULE_BLACKLIST__', `')
define(`__PCI_HW_CONFIG_FILE__', `/etc/system/config/pci/pci_hw-imx8-cpu.conf')
define(`__PCI_HW_CFG__',`
[uid=0 gid=0 perms=0444] __PCI_HW_CONFIG_FILE__ = {
######################################  S E C T I O N  #########################################
##
[NXP_IMX8]
##
## imx PCIe HW module configuration
## ----------------------------------------------------------------------------------------------
##

## Specify PCIe lanes number per PCIe controller (<PCIeA>:<PCIeB>),
## value 0 disables PCIe controller (applicable for PCIeB controller only)
## Possible lane configuration:
##   2:1 - PCIeA dual lanes, PCIeB single lane.
##   2:0 - PCIeA dual lanes, one single lane SATA.
##   1:1 - PCIeA and PCIeB single lane, one single lane SATA.
##   1:0 - PCIeA single lane, one single lane SATA.
##   0:1 - PCIeB single lane, one single lane SATA.
NUMBER_LANES=1:1

## Enable/disable PCIe 100MHz reference clock generation from MCU (available values: yes or no)
INTERNAL_REF_CLOCK=no

## EP link status check period, fix of RC BARs registers which are reset during EP power cycle.
## (value in ms, 0 = disable EP link status check, default value is 200).
#LINK_STATUS_CHECK_PERIOD=200

## PCIe max. generation speed a colon (:) separated per PCIe controller (PCIeA:PCIeB:...).
#MAX_GEN_SPEED=3:3

## PCIe PERST PAD configuration.
##   Expected format: PCI_PERST_PAD_CONFIGURATION = A,B,C:D,E,F etc.
##     where:
##       A = PCI0 GPIO base address in HEX,
##       B = PCI0 PAD index (0..31),
##       C = PCI0 active_level (0, 1)
##       :
##       D = PCI1 GPIO base address in HEX,
##       E = PCI1 PAD index (0..31),
##       F = PCI1 active_level (0, 1)
#PERST_PAD_CONFIGURATION=0x5F170000,5,0:0x5F170000,3,0

## PCIe PERST active time in milisecond a colon (:) separated per PCIe controller. Default value is 200 ms.
## Expected format:  <PCIe0 PERST_active_time_in_ms>:<PCIe1 PERST_active_time_in_ms>:... e.g. 200:200:...
#PERST_PAD_ACTIVE_TIME=200:200
}')

define(`__PCI_OPTS__', `-c')
define(`__PCI_START__', `
    ############################################################################################
    ## Note:
    ##    iMX8 PCIe HW module driver works with under 4G memory limitation.
    ##    To use PCI server, please comment out the line of
    ##    "#define IMX_SDRAM1_SIZE 4096" in the startup header file
    ##    $BSP_ROOT/src/hardware/startup/boards/imx8x/qm-cpu-card/board.h
    ############################################################################################
    ## Uncomment for legacy INTx interrupt support only
    #PCI_MODULE_BLACKLIST=/lib/dll/pci/pci_cap-0x11.so:/lib/dll/pci/pci_cap-0x05.so

    __PCI_COMMON_START__
')

## SPI driver
define(`__IO_SPI_DRVR__', `spi-imx8lpspi')
define(`__IO_SPI_CFG_CONTENTS__', `
[globals]
verbose=5

[bus]
busno=2
name=spi2
base=0x5A020000
irq=250
input_clock=160000000
ifdef(`__SMMU__', `bs=dma,dbt=1,sckpcs=1,pcssck=1,smmu=on', `bs=dbt=1,sckpcs=1,pcssck=1
#bs=dma,dbt=1,sckpcs=1,pcssck=1
')

[dev]
parent_busno=2
devno=0
name=dev0
clock_rate=10000000
cpha=1
cpol=0
bit_order=msb
word_width=32
')

## Random
#define(`__RANDOM_DRVR__', `')
#define(`__RANDOM_DRVR_OPTS__', `')

## DMA
define(`__DMA_DRVR__', `libdma-edma.so')

## RTC
define(`__RTC_DRVR__', `rtc-imx8x')
define(`__RTC_OPTS__', `hw')

define(`__RTC_START__', `
    ############################################################################################
    ## RTC utility
    ## RTC mx8sc use the sc-imx8 system controller device /dev/sc
    ############################################################################################
    display_msg "Starting RTC ..."
    __RTC_DRVR__ __RTC_OPTS__
')

## WDT kick
define(`__WDT_DRVR__', `wdtkick-sc-imx8')
define(`__WDT_OPTS__', `-t 5000')

define(`__WDT_START__', `
    ############################################################################################
    ## WatchDog utility
    ## If startup is given -W parameter then the wdtkick utility MUST be uncommented below
    ############################################################################################
    display_msg "Starting wdtkick ..."
    __WDT_DRVR__ __WDT_OPTS__
')

## Customize script
define(`__CUSTOMIZE_SCRIPT_NAME__', `/scripts/board_startup.sh')
#define(`__CUSTOMIZE_SCRIPT_START__', `')
#define(`__CUSTOMIZE_SCRIPT_FILES__', `')

## Board specific files
define(`__BOARD_EARLY_START__', `
    ############################################################################################
    ## Start iMX8 system control resource manager
    ############################################################################################
    display_msg "Starting SC resource manager ..."
    sc-imx8 &
    waitfor /dev/sc
')

define(`__BOARD_LATE_START__', `
    ############################################################################################
    ## Uncomment for DVFS support
    ## Use dvfs_client to adjust minimum level of performance if necessary, refer to dvfs docs
    ############################################################################################
    #display_msg "Starting DVFS resource manager ..."
    #dvfsmgr-imx8x -c /etc/dvfs/config/imx8/dvfs_imx8qm.conf -o /etc/dvfs/config/imx8/dvfs_pwrtbl_imx8qm.conf -v

    ############################################################################################
    ## USB3.0 OTG2 as USB host and USB2.0 OTG1 as USB device
    ## Note: Please comment out USB host driver that start both OTG1 and OTG2 as USB host.
    ############################################################################################
    #display_msg "Starting OTG2 controller in the host mode ..."
    ifdef(`__SMMU__', `#io-usb-otg -s smmu=on', `#io-usb-otg') -d hcd-imx8-xhci ioport=0x5b130000,irq=303
    #waitfor /dev/usb/io-usb-otg
    #waitfor /dev/usb/devu-hcd-imx8-xhci.so

    #display_msg "Starting USB Type-C Port Manager ..."
    #tcpm-imx8qm &

    #display_msg "Launching devb-umass for /dev/usb/* ..."
    #devb-umass cam pnp dos exe=all disk name=umass

    ##### Example of Mass Storage device #####
    ## Step 1 - Create a 128M ram disk
    #display_msg "Starting RAM disk driver ..."
    ifdef(`__SMMU__', `#devb-ram cam smmu=on', `#devb-ram') ram capacity=262144 disk name=ramdisk blk cache=512k
    #waitfor /dev/ramdisk0
    #fdisk /dev/ramdisk0 add -t 12
    #mount -e /dev/ramdisk0
    #waitfor /dev/ramdisk0t12
    #mkdosfs /dev/ramdisk0t12
    #mount -t dos /dev/ramdisk0t12 /ramdisk

    ## Step 2 - Start device stack
    #display_msg "Starting USB OTG1 controller in the device mode - USB stick example ..."
    ifdef(`__SMMU__', `#io-usb-otg -s smmu=on', `#io-usb-otg') -d dcd-usbumass-mx8-ci ioport=0x5B0D0000,irq=299 -n /dev/otg/io-usb-otg
    #waitfor /dev/otg/io-usb-otg
    #waitfor /dev/otg/devu-dcd-usbumass-mx8-ci.so

    ## Step 3 - Start Mass Storage function driver and enable USB soft connect
    #devu-umass_client-block -l lun=0,fname=/dev/ramdisk0t12 -s /dev/otg/io-usb-otg
    #ulink_ctrl -l 1 -s /dev/otg/io-usb-otg

    ##### Example of CDC-ACM device #####
    ## Step 1 - Start USB device stack
    #display_msg "Starting USB OTG1 controller in the device mode - USB to serial converter ..."
    ifdef(`__SMMU__', `#io-usb-otg -s smmu=on', `#io-usb-otg') -d dcd-usbser-mx8-ci ioport=0x5B0D0000,irq=299 -n /dev/otg/io-usb-otg
    #waitfor /dev/otg/io-usb-otg
    #waitfor /dev/otg/devu-dcd-usbser-mx8-ci.so

    ## Step 2 - Start USB CDC-ACM function driver and enable USB soft connect
    #devc-serusb_dcd -e -v -F -s -d iface_list=0,unit=1,path=/dev/otg/io-usb-otg
    #waitfor /dev/serusb1
    #ulink_ctrl -l 1 -s /dev/otg/io-usb-otg
')

define(`__BOARD_FILES__', `
################################################################################################
## Messaging unit library
################################################################################################
/lib/libmu-mx8.so=libmu-mx8.so

################################################################################################
## System control driver
################################################################################################
/sbin/sc-imx8=sc-imx8

/usr/lib/libnxp_imx8_sci.so=libnxp_imx8_sci.so

################################################################################################
## DVFS driver and support
################################################################################################
/bin/dvfsmgr-imx8x=dvfsmgr-imx8x
/bin/dvfs_client=dvfs_client

/etc/dvfs/config/imx8/dvfs_imx8qm.conf=../../install/etc/dvfs/config/imx8/dvfs_imx8qm.conf
/etc/dvfs/config/imx8/dvfs_pwrtbl_imx8qm.conf=../../install/etc/dvfs/config/imx8/dvfs_pwrtbl_imx8qm.conf

################################################################################################
## USB Type-C Port Manager
################################################################################################
/sbin/tcpm-imx8qm=tcpm-imx8qm

################################################################################################
## END OF BUILD SCRIPT
################################################################################################

################################################################################################
##
## INTERRUPT MAP
##
################################################################################################
##
## vector: 0 - 31
## device: PPI/SGI Interrupts
##
################################################################################################
## ARM General Interrupt Controller
## vector 32 - 543
## device: same IRQs as defined in IMX8QMRM reference manual
##
################################################################################################
## GPIO 0 interrupts
## vector 544 - 575
## device: GPIO0[0 - 31]
##
################################################################################################
## GPIO 1 interrupts
## vector 576 - 607
## device: GPIO1[0 - 31]
##
################################################################################################
## GPIO 2 interrupts
## vector 608 - 639
## device: GPIO2[0 - 31]
##
################################################################################################
## GPIO 3 interrupts
## vector 640 - 671
## device: GPIO3[0 - 31]
##
################################################################################################
## GPIO 4 interrupts
## vector 672 - 703
## device: GPIO4[0 - 31]
##
################################################################################################
## GPIO 5 interrupts
## vector 704 - 735
## device: GPIO5[0 - 31]
##
################################################################################################
## GPIO 6 interrupts
## vector 736 - 767
## device: GPIO6[0 - 31]
##
################################################################################################
## GPIO 7 interrupts
## vector 768 - 799
## device: GPIO7[0 - 31]
##
################################################################################################
## DC0 LVDS steer interrupts
## vector 800 - 831
## device: DC0 LVDS devices
##
## vector 808
## device: DC0_LVDS_I2C0
## vector 809
## device: DC0_LVDS_I2C1
##
################################################################################################
## DC1 LVDS steer interrupts
## vector 832 - 863
## device: DC1 LVDS devices
##
## vector 840
## device: DC1_LVDS_I2C0
## vector 841
## device: DC1_LVDS_I2C1
##
################################################################################################
## DC0 MIPI steer interrupts
## vector 864 - 895
## device: DC0 MIPI devices
##
## vector 872
## device: DC0 MIPI_I2C0
## vector 873
## device: DC0 MIPI_I2C1
##
################################################################################################
## DC1 MIPI steer interrupts
## vector 896 - 927
## device: DC1 MIPI devices
##
## vector 904
## device: DC1 MIPI_I2C0
## vector 905
## device: DC1 MIPI_I2C1
##
################################################################################################
## MIPI CSI0 steer interrupts
## vector 928 - 959
## device: MIPI CSI0 devices
##
## vector 936
## device: MIPI_CSI0_I2C0
##
################################################################################################
## MIPI CSI1 steer interrupts
## vector 960 - 991
## device: MIPI CSI1 devices
##
## vector 968
## device: MIPI_CSI1_I2C0
##
################################################################################################
## HDMI RX steer interrupts
## vector 992 - 1023
## device: HDMI RX devices
##
## vector 1000
## device: HDMI_RX_I2C0
##
################################################################################################
## HDMI TX steer interrupts
## vector 1024 - 1055
## device: HDMI TX devices
##
## vector 1032
## device: HDMI_TX_I2C0
##
################################################################################################
## CM4_0 INTMUX channel 0 interrupts
## vector 1056 - 1087
## device: CM4_0 INTMUX channel 0 devices
##
## vector 1065
## device: M40_I2C0
##
################################################################################################
## CM4_0 INTMUX channel 1 interrupts
## vector 1088 - 1119
## device: CM4_0 INTMUX channel 1 devices
##
################################################################################################
## CM4_0 INTMUX channel 2 interrupts
## vector 1120 - 1151
## device: CM4_0 INTMUX channel 2 devices
##
################################################################################################
## CM4_0 INTMUX channel 3 interrupts
## vector 1152 - 1183
## device: CM4_0 INTMUX channel 3 devices
##
################################################################################################
## CM4_0 INTMUX channel 4 interrupts
## vector 1184 - 1215
## device: CM4_0 INTMUX channel 4 devices
##
################################################################################################
## CM4_0 INTMUX channel 5 interrupts
## vector 1216 - 1247
## device: CM4_0 INTMUX channel 5 devices
##
################################################################################################
## CM4_0 INTMUX channel 6 interrupts
## vector 1248 - 1279
## device: CM4_0 INTMUX channel 6 devices
##
################################################################################################
## CM4_0 INTMUX channel 7 interrupts
## vector 1280 - 1311
## device: CM4_0 INTMUX channel 7 devices
##
################################################################################################
## CM4_1 INTMUX channel 0 interrupts
## vector 1312 - 1343
## device: CM4_1 INTMUX channel 0 devices
##
## vector 1321
## device: M40_I2C0
##
################################################################################################
## CM4_1 INTMUX channel 1 interrupts
## vector 1344 - 1375
## device: CM4_1 INTMUX channel 1 devices
##
################################################################################################
## CM4_1 INTMUX channel 2 interrupts
## vector 1376 - 1407
## device: CM4_1 INTMUX channel 2 devices
##
################################################################################################
## CM4_1 INTMUX channel 3 interrupts
## vector 1408 - 1439
## device: CM4_1 INTMUX channel 3 devices
##
################################################################################################
## CM4_1 INTMUX channel 4 interrupts
## vector 1440 - 1471
## device: CM4_1 INTMUX channel 4 devices
##
################################################################################################
## CM4_1 INTMUX channel 5 interrupts
## vector 1472 - 1503
## device: CM4_1 INTMUX channel 5 devices
##
################################################################################################
## CM4_1 INTMUX channel 6 interrupts
## vector 1504 - 1535
## device: CM4_1 INTMUX channel 6 devices
##
################################################################################################
## CM4_1 INTMUX channel 7 interrupts
## vector 1536 - 1567
## device: CM4_1 INTMUX channel 7 devices
##
################################################################################################
##
## vector 1568 - 4095
## device: reserved
##
################################################################################################
## PCIeA MSI interrupts
## vector 4096 - 4351
## device: PCIeA MSI[0 - 255]
##
################################################################################################
## PCIeB MSI interrupts
## vector 4352 - 4607
## device: PCIeB MSI[0 - 255]
##
################################################################################################
')

