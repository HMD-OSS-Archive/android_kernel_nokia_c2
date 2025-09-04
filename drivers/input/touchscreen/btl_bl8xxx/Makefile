
# obj-$(CONFIG_TOUCHSCREEN_BETTERLIFE)	+= betterlife_ts.o
obj-$(CONFIG_TOUCHSCREEN_BTL_K210)	+= betterlife_ts.o
PROJECT_NAME := $(strip $(subst ro.project =,,$(shell cat $(PWD)/build.ini |grep ^ro.project)))
ifeq ($(strip $(PROJECT_NAME)),)
  $(warning --PROJECT_NAME -is null--please--do--lunch--$(TARGET_PRODUCT)-$(TARGET_BUILD_VARIANT)---)
endif
NEW_MAKE_FILE := $(PWD)/vendor/tinno/$(TARGET_PRODUCT)/$(PROJECT_NAME)/cust_config/Makefile
ifneq ($(wildcard $(NEW_MAKE_FILE)),)
  include $(NEW_MAKE_FILE)
endif

ccflags-$(CONFIG_NO_ALSPS_TP_PS)	+= -DCONFIG_NO_ALSPS_TP_PS

PROJECT := $(subst full_,,$(TARGET_PRODUCT))
PROJECT := $(subst _dryonly,,$(TARGET_PRODUCT))
$(warning   -----------------------PROJECT_NAME:  $(PROJECT)-----------------------------)
ccflags-y += -I$(srctree)/drivers/input/touchscreen/btl_bl8xxx/$(PROJECT)/
ccflags-y += -I$(srctree)/drivers/input/touchscreen/btl_bl8xxx/$(PROJECT)/include/firmware/

#obj-y	+= betterlife_ts.o

betterlife_ts-y		+=bl_ts.o
betterlife_ts-y		+=bl_chip.o


