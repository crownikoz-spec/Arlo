# ARLO MONSTERS DS - devkitARM / libnds
TARGET  := arlo_monsters_ds
BUILD   := build
SOURCES := src
INCLUDES :=

ARCH    := -march=armv5te -mtune=arm946e-s -mthumb-interwork
CFLAGS  := $(ARCH) -g -Wall -O2 -ffunction-sections -fdata-sections
CFLAGS  += $(INCLUDES) -DARM9
LDFLAGS := $(ARCH) -specs=ds_arm9.specs -g $(INCLUDES) -Wl,--gc-sections
LIBS    := -lnds9

.PHONY: all clean
all: $(TARGET).nds

$(TARGET).elf: $(wildcard $(SOURCES)/*.c)
	arm-none-eabi-gcc $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LIBS)

$(TARGET).nds: $(TARGET).elf
	ndstool -c $@ -9 $(TARGET).elf

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).nds
