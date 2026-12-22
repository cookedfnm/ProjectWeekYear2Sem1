# Makefile - group week_2_3 code for the STM32F401CB in Proteus (Tasks 2, 4, 5, 7).
# Same steps as build_hex.bat:  .c -> .o -> .elf -> .hex
#   make  -> build/2457-F401.hex   (load into U1 in Proteus)
# PROTEUS_F401 switches the few L476-only hardware lines (see main.h).
# Soft float: the Proteus F401 model gets some single-precision FPU
# instructions wrong, so the maths is done in software here (the real Nucleo
# build uses the FPU as normal).
TARGET ?= F401_Tasks_2457_group
BUILD   = build
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size
C_SRC   = $(wildcard Core/Src/*.c) $(wildcard Core/Src/FFT/*.c) $(wildcard Drivers/STM32F4xx_HAL_Driver/Src/*.c)
ASM_SRC = Core/Startup/startup_stm32f401xc.s
MCU     = -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
DEFS    = -DUSE_HAL_DRIVER -DSTM32F401xC -DPROTEUS_F401
INC     = -ICore/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc -IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
          -IDrivers/CMSIS/Include -IDrivers/CMSIS/DSP/Include -IDrivers/CMSIS/DSP/PrivateInclude
CFLAGS  = $(MCU) $(DEFS) $(INC) -O0 -g -Wall -ffunction-sections -fdata-sections -std=gnu11
LDFLAGS = $(MCU) -TSTM32F401CBUX_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -lm
OBJ = $(addprefix $(BUILD)/,$(notdir $(C_SRC:.c=.o))) $(addprefix $(BUILD)/,$(notdir $(ASM_SRC:.s=.o)))
vpath %.c $(sort $(dir $(C_SRC)))
vpath %.s $(sort $(dir $(ASM_SRC)))
all: $(BUILD)/$(TARGET).hex
$(BUILD):
	mkdir -p $@
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) -c $(CFLAGS) $< -o $@
$(BUILD)/%.o: %.s | $(BUILD)
	$(CC) -c $(MCU) -x assembler-with-cpp $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) -o $@
	$(SIZE) $@
$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@
clean:
	rm -rf $(BUILD)
.PHONY: all clean
