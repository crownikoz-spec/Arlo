TARGET  := arlo_monsters_ds
SOURCES := .
ARCH    := -march=armv5te -mtune=arm946e-s -mthumb-interwork
CFLAGS  := $(ARCH) -g -Wall -O2 -ffunction-sections -fdata-sections -DARM9
LDFLAGS := $(ARCH) -specs=ds_arm9.specs -Wl,--gc-sections
LIBS    := -lnds9

.PHONY: all clean
all: $(TARGET).nds

$(TARGET).elf: main.c
	arm-none-eabi-gcc $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LIBS)

$(TARGET).nds: $(TARGET).elf
	ndstool -c $@ -9 $(TARGET).elf

clean:
	rm -f $(TARGET).elf $(TARGET).nds
