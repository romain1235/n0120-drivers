## Minimal Makefile for STM32H725 (uses arm-none-eabi toolchain)

PROJECT := stm32h725
BUILD_DIR := build
SRCS_CPP := src/main.cpp drivers/led.cpp drivers/keyboard.cpp drivers/display.cpp
SRCS_C := src/startup.c
LD_SCRIPT := Linker/stm32h725.ld
INCLUDES := -I. -Iinc -Idrivers

TOOLCHAIN ?= arm-none-eabi-
CC := $(TOOLCHAIN)gcc
CXX := $(TOOLCHAIN)g++
OBJCOPY := $(TOOLCHAIN)objcopy
SIZE := $(TOOLCHAIN)size

CFLAGS := -std=gnu11 -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16 -O2 -g \
          -fdata-sections -ffunction-sections -fno-builtin -Wall -Wextra

CXXFLAGS := -std=gnu++17 -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16 -O2 -g \
            -fdata-sections -ffunction-sections -fno-builtin \
            -fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables \
            -Wall -Wextra

LDFLAGS := -T$(LD_SCRIPT) -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map

OBJS := $(BUILD_DIR)/main.o $(BUILD_DIR)/led.o $(BUILD_DIR)/keyboard.o $(BUILD_DIR)/display.o $(BUILD_DIR)/startup.o

.PHONY: all clean flash

all: $(BUILD_DIR) $(BUILD_DIR)/$(PROJECT).bin

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/main.o: src/main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/led.o: drivers/led.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/keyboard.o: drivers/keyboard.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/display.o: drivers/display.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/startup.o: src/startup.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/$(PROJECT).elf: $(OBJS)
	$(CXX) $(CXXFLAGS) -nostdlib $^ $(LDFLAGS) -lgcc -o $@

$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O binary $< $@
	$(SIZE) $<

clean:
	rm -rf $(BUILD_DIR)

OPENOCD := openocd
OPENOCD_FLAGS := -f interface/cmsis-dap.cfg \
                 -c "transport select swd" \
                 -c "adapter speed 1800" \
                 -f target/stm32h7x.cfg

flash: $(BUILD_DIR)/$(PROJECT).bin
	$(OPENOCD) $(OPENOCD_FLAGS) \
	  -c "init" \
	  -c "reset halt" \
	  -c "flash write_image erase $< 0x08000000" \
	  -c "verify_image $< 0x08000000" \
	  -c "reset run" \
	  -c "shutdown"