#!/bin/bash
# EXPORT DEMO (Linux): .c -> .o -> .elf -> .hex   (needs: sudo apt install gcc-arm-none-eabi)
cd "$(dirname "$0")"; set -e
MCU="-mcpu=cortex-m4 -mthumb -mfloat-abi=soft"
DEFS="-DUSE_HAL_DRIVER -DSTM32F401xC -DPROTEUS_F401"
INC="-ICore/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc -IDrivers/CMSIS/Device/ST/STM32F4xx/Include -IDrivers/CMSIS/Include -IDrivers/CMSIS/DSP/Include -IDrivers/CMSIS/DSP/PrivateInclude"
CFLAGS="-O0 -g -Wall -ffunction-sections -fdata-sections -std=gnu11"
NAME=F401_Tasks_2457_group
p(){ read -rp "  [press Enter] " _; }
echo "STEP 1 COMPILE  .c -> .o | STEP 2 LINK  .o + .ld -> .elf | STEP 3 CONVERT  .elf -> .hex"; p
rm -rf build; mkdir build; OBJS=""
echo "---- STEP 1: COMPILE ----"
for f in Core/Src/*.c Core/Src/FFT/*.c Drivers/STM32F4xx_HAL_Driver/Src/*.c; do
  b=$(basename "$f" .c); arm-none-eabi-gcc -c $MCU $DEFS $INC $CFLAGS "$f" -o build/$b.o; OBJS="$OBJS build/$b.o"
  echo "  compiled $(basename $f) -> build/$b.o"; done
arm-none-eabi-gcc -c $MCU -x assembler-with-cpp Core/Startup/startup_stm32f401xc.s -o build/startup.o; OBJS="$OBJS build/startup.o"
echo "  assembled startup_stm32f401xc.s"; p
echo "---- STEP 2: LINK (STM32F401CBUX_FLASH.ld) ----"
arm-none-eabi-gcc $OBJS $MCU -TSTM32F401CBUX_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -lm -o build/$NAME.elf
arm-none-eabi-size build/$NAME.elf; p
echo "---- STEP 3: CONVERT ----"
arm-none-eabi-objcopy -O ihex build/$NAME.elf build/$NAME.hex
head -4 build/$NAME.hex; echo "  ... ($(wc -l < build/$NAME.hex) lines)"
echo "DONE: build/$NAME.hex  -> copy to Proteus, U1 Program File, Play"
