SOCFAMILY=imx8x
SOCNAME=qm
IMX_ARM_TRUSTED_FW=1
define PINFO
PINFO DESCRIPTION=i.MX8QM IPL
endef
LDF_ += -static
LDF_qcc += -static
LIBS += nxp_imx8_sci
ASFLAGS += -DIMX_ASM_MACROS_EN -DIMX_IPL_WITH_IVT -D__ASM__ -DIMX_ARM_TRUSTED_FW=$(IMX_ARM_TRUSTED_FW)
CCFLAGS += -DIMX_FDT_LOAD_ADDR=0x81000000
CCFLAGS += -DIMX_FDT_FILE_NAME=\"IMX-DTB\"
CCFLAGS += -DIMX_IPL_WITH_IVT -DIMX_ARM_TRUSTED_FW=$(IMX_ARM_TRUSTED_FW)

#
# Setting IMX_ARM_TRUSTED_FW to 1 enables ARM Trusted Firmware feature
# and need to use $(SECTION)/$(SECTION)-atf.lnk file for linking
#
ifeq ($(IMX_ARM_TRUSTED_FW), 1)
    LDF_ := $(filter-out -T$(PROJECT_ROOT)/$(SECTION)/$(SECTION)-atf.lnk,$(LDF_))
    LDF_qcc := $(filter-out -M -nostartup -Wl,-T$(PROJECT_ROOT)/$(SECTION)/$(SECTION)-atf.lnk,$(LDF_qcc))
    LDF_ = -nostartfiles -T$(PROJECT_ROOT)/$(SECTION)/$(SOCFAMILY)/$(SOCNAME)/$(SOCFAMILY)-atf.lnk -static
    LDF_qcc = -M -nostartup -Wl,-T$(PROJECT_ROOT)/$(SECTION)/$(SOCFAMILY)/$(SOCNAME)/$(SOCFAMILY)-atf.lnk -static
else
    LDF_ := $(filter-out -T$(PROJECT_ROOT)/$(SECTION)/$(SECTION).lnk,$(LDF_))
    LDF_qcc := $(filter-out -M -nostartup -Wl,-T$(PROJECT_ROOT)/$(SECTION)/$(SECTION).lnk,$(LDF_qcc))
    LDF_ = -nostartfiles -T$(PROJECT_ROOT)/$(SECTION)/$(SOCFAMILY)/$(SOCNAME)/$(SOCFAMILY).lnk -static
    LDF_qcc = -M -nostartup -Wl,-T$(PROJECT_ROOT)/$(SECTION)/$(SOCFAMILY)/$(SOCNAME)/$(SOCFAMILY).lnk -static

endif
