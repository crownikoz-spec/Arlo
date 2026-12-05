
ifeq ($(strip $(DEVKITARM)),)
$(error DEVKITARM is not set)
endif

include $(DEVKITARM)/ds_rules

TARGET := arlo_monsters_ds
BUILD := build
SOURCES := .
INCLUDES :=

ARCH := -march=armv5te -mtune=arm946e-s -mthumb-interwork
CFLAGS := $(ARCH) -g -Wall -O2 -ffunction-sections -fdata-sections
CFLAGS += $(INCLUDES) -DARM9
LDFLAGS := $(ARCH) -specs=ds_arm9.specs -Wl,--gc-sections
LIBS := -lnds9

.PHONY: all clean
all: $(TARGET).nds
