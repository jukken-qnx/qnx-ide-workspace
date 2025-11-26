COV_NAME := dvfsmgr

COV_DEPS := \
            hardware/support/imx8 \
            hardware/support/rockchip \
            lib/hw_vendor/nxp/imx8 \

COV_SUPPORTED_ARCHES:=  aarch64

COV_ROOT = $(realpath $(CURDIR)/../..)
