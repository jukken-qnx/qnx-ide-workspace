define PINFO
PINFO DESCRIPTION=AHCI SATA disk driver
endef
ifneq ($(wildcard $(PWD)/$(NAME).use),)
USEFILE=$(PWD)/$(NAME).use
endif
