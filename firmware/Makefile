# SEL protection board firmware - build with arm-none-eabi-gcc, flash with st-flash (ST-LINK on the SWD header)
TARGET  = sel
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

MCU     = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CFLAGS  = $(MCU) -std=c11 -Os -g3 -Wall -Wextra -ffunction-sections -fdata-sections \
          -DSTM32L431xx -Iinclude -Ithird_party/cmsis
LDFLAGS = $(MCU) -Tstm32l431cc.ld -Wl,--gc-sections -Wl,-Map=build/$(TARGET).map \
          --specs=nano.specs -lm

SRC = src/main.c src/bsp.c src/syscalls.c src/startup_stm32l431.c
OBJ = $(patsubst %.c,build/%.o,$(SRC))

all: build/$(TARGET).elf build/$(TARGET).bin
build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
build/$(TARGET).elf: $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) -o $@
	$(SIZE) $@
build/$(TARGET).bin: build/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
flash: build/$(TARGET).bin
	st-flash --reset write $< 0x08000000
clean:
	rm -rf build
.PHONY: all flash clean
