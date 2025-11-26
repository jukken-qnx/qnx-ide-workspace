ifndef QCONFIG
QCONFIG=qconfig.mk
endif

# Uncomment for add CM4 firmware to the IPL bootable image.
#CM4_FIRMWARE := ../tools/imx-mkimage/cm4_0_demo_tcm.bin
# CM4 core start configuration
ifdef CM4_FIRMWARE
    CM4_0_PARAMETER = -m4 $(CM4_FIRMWARE) 0 0x34FE0000
else
    CM4_0_PARAMETER =
endif

# When using Arm Trusted Firmware please comment the line below (SCFW going to move all resources to secure partition)
#SCFW_FLAGS = -flags 0x00010000

# DCD for A0 silicon version
DCD_CFG = -dcd ../tools/imx-mkimage/imx8qm_dcd_1600MHz.cfg

# IPL bootable image is created under Linux OS only.
# For other OS IPL binary is created only and mingw utility is needed for creating imx bootable image
# (see UserGuide documantation).
IPL_IMAGE :=
ifeq ($(OS),Windows_NT)
	MKIMAGE_TOOL := mkimage_imx8.exe
else
	MKIMAGE_TOOL := mkimage_imx8
	ifeq ($(shell uname -s),Linux)
		IPL_IMAGE := ipl-imx
	endif
endif

include $(QCONFIG)

BUILD_TEMPLATE=../../../Templates_build_sdp800
INSTALL=../../install
BOARD=imx8qm-cpu-mek
HOST_MKIFS := mkifs
IPL_START_ADDR := 0x80000000
IFS_LOAD_ADDR := 0x88000000

.PHONY: all clean ipl-bin $(IPL_IMAGE)

# Note that the hypervisor boot image variant, qnx-ifs-cpu-mek-hyp, does not build by default.
# Once you have QNX Hypervisor installed, you can build it by running 'make qnx-ifs-cpu-mek-hyp'.
all: qnx-ifs-cpu-mek qnx-ifs-cpu-mek-graphics qnx-ifs-cpu-mek-smmu $(BOARD)-hypervisor.build ipl-imx8qm-cpu-mek_b0.imx ipl-imx8qm-cpu-mek_flash_b0.imx

clean:
	$(RM_HOST) qnx-ifs* *.bin *.imx
	$(RM_HOST) *.sym

qnx-ifs-cpu-mek: $(BOARD).build
	$(HOST_MKIFS) -r $(INSTALL) $(MKIFSFLAGS) $^ $@

qnx-ifs-cpu-mek-graphics:  $(BOARD)-graphics.build
	$(HOST_MKIFS) -r $(INSTALL) $(MKIFSFLAGS) $^ $@

qnx-ifs-cpu-mek-smmu:  $(BOARD)-smmu.build
	$(HOST_MKIFS) -r $(INSTALL) $(MKIFSFLAGS) $^ $@

#Make a common target alias to make it easier for build automation to make this target
hyp: qnx-ifs-cpu-mek-hyp
qnx-ifs-cpu-mek-hyp:  $(BOARD)-hypervisor.build
	$(HOST_MKIFS) -r $(INSTALL) $(MKIFSFLAGS) $^ $@

# If the hypervisor boot image variant (qnx-ifs-cpu-mek-hyp) exists, it will be included in the
# disk image below.
disk_image: qnx-ifs-cpu-mek qnx-ifs-cpu-mek-smmu ipl-imx8qm-cpu-mek_b0.imx
	$(SHELL) ../mkdiskimage

ipl-imx8qm-cpu-mek.bin:
	${QNX_HOST}/usr/bin/ntoaarch64-objcopy --input-target=elf64-littleaarch64 --output-target=binary  $(INSTALL)/aarch64le/boot/sys/ipl-imx8qm-cpu-mek  ./ipl-imx8qm-cpu-mek.bin

ipl-imx8qm-cpu-mek_b0.imx: ipl-imx8qm-cpu-mek.bin
	# B0 silicon version of MEK board, IPL boot from SD or MMC
	../tools/imx-mkimage/$(MKIMAGE_TOOL) -soc QM -rev B0 -append ../tools/imx-mkimage/mx8qmb0-ahab-container.img -c $(SCFW_FLAGS) -scfw ../tools/imx-mkimage/cpu_mek_scfw_tcm_b0.bin $(CM4_0_PARAMETER) -ap ipl-imx8qm-cpu-mek.bin a53 $(IPL_START_ADDR) -out ipl-imx8qm-cpu-mek_b0.imx

ipl-imx8qm-cpu-mek_flash_b0.imx: ipl-imx8qm-cpu-mek.bin
	# B0 silicon version of MEK board, IPL boot from NOR
	../tools/imx-mkimage/$(MKIMAGE_TOOL) -soc QM -rev B0 -append ../tools/imx-mkimage/mx8qmb0-ahab-container.img -dev flexspi -c $(SCFW_FLAGS) -scfw ../tools/imx-mkimage/cpu_mek_scfw_tcm_b0.bin $(CM4_0_PARAMETER) -ap ipl-imx8qm-cpu-mek.bin a53 $(IPL_START_ADDR) -out ipl-imx8qm-cpu-mek_flash_b0.imx

## Add "containter" to QNX-IFS image (used for AHAB authentication)
qnx-ifs-cpu-mek.imx: qnx-ifs-cpu-mek
	../tools/imx-mkimage/$(MKIMAGE_TOOL) -soc QM -rev B0 -c -ap qnx-ifs-cpu-mek  a53 $(IFS_LOAD_ADDR) -out qnx-ifs-cpu-mek.imx

-include $(BUILD_TEMPLATE)/template.mk

