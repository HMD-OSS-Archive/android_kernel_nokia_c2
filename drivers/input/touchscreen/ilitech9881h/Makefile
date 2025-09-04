# include header files for MTK



BUILD_INFAE := spi
BUILD_PLATFORM := qcom
BUILD_MODULE := n

ccflags-y += -Wall

platform=ilitek_plat_qcom

ifeq ($(BUILD_INFAE),spi)
interface=ilitek_spi
fwupdate=ilitek_hostdl
endif

obj-y += ilitek_main.o \
	$(interface).o \
	$(platform).o \
	ilitek_ic.o \
	ilitek_touch.o \
	ilitek_mp.o \
	$(fwupdate).o \
	ilitek_node.o

