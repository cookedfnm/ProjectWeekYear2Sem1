@echo off
rem ======================================================================
rem  F401_Tasks_2457_group : group week_2_3 code, Tasks 2, 4, 5 and 7
rem  Group week_2_3 code built for the STM32F401CB in Proteus:
rem      .c / .s source  ->  .o object files  ->  .elf  ->  .hex
rem  with arm-none-eabi-gcc, the compiler that comes with STM32CubeIDE.
rem  Double-click this file. Result: build\F401_Tasks_2457_group.hex
rem  In Proteus: double-click U1, Program File = that .hex, press Play.
rem ======================================================================
setlocal enabledelayedexpansion
cd /d "%~dp0"

set "BIN="
for /d %%D in ("C:\ST\STM32CubeIDE*") do (
    for /f "delims=" %%G in ('dir /s /b "%%D\STM32CubeIDE\plugins\arm-none-eabi-gcc.exe" 2^>nul') do (
        if not defined BIN set "BIN=%%~dpG"
    )
)
if not defined BIN (
    echo Could not find arm-none-eabi-gcc.exe under C:\ST\STM32CubeIDE*
    pause
    exit /b 1
)
set "PATH=!BIN!;!PATH!"
echo Compiler: !BIN!arm-none-eabi-gcc.exe
arm-none-eabi-gcc --version | findstr /b "arm-none-eabi-gcc"
echo.

rem soft float: the Proteus F401 model gets some FPU instructions wrong
set "MCU=-mcpu=cortex-m4 -mthumb -mfloat-abi=soft"
rem PROTEUS_F401 swaps the few L476-only hardware lines (see Core\Inc\main.h)
set "DEFS=-DUSE_HAL_DRIVER -DSTM32F401xC -DPROTEUS_F401"
set "INC=-ICore/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc -IDrivers/CMSIS/Device/ST/STM32F4xx/Include -IDrivers/CMSIS/Include -IDrivers/CMSIS/DSP/Include -IDrivers/CMSIS/DSP/PrivateInclude"
set "CFLAGS=-O0 -g -Wall -ffunction-sections -fdata-sections -std=gnu11"

if exist build rmdir /s /q build
mkdir build
set "OBJS="

echo [1/3] Compile: each .c file becomes a .o object file
for %%F in (Core\Src\*.c Core\Src\FFT\*.c Drivers\STM32F4xx_HAL_Driver\Src\*.c) do (
    echo       %%F
    arm-none-eabi-gcc -c !MCU! !DEFS! !INC! !CFLAGS! "%%F" -o "build\%%~nF.o"
    if errorlevel 1 goto fail
    set "OBJS=!OBJS! build\%%~nF.o"
)
echo       Core\Startup\startup_stm32f401xc.s
arm-none-eabi-gcc -c !MCU! -x assembler-with-cpp Core\Startup\startup_stm32f401xc.s -o build\startup_stm32f401xc.o
if errorlevel 1 goto fail
set "OBJS=!OBJS! build\startup_stm32f401xc.o"

echo.
echo [2/3] Link: all .o files + linker script STM32F401CBUX_FLASH.ld -^> build\F401_Tasks_2457_group.elf
arm-none-eabi-gcc !OBJS! !MCU! -TSTM32F401CBUX_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -Wl,-Map=build\F401_Tasks_2457_group.map -lm -o build\F401_Tasks_2457_group.elf
if errorlevel 1 goto fail
arm-none-eabi-size build\F401_Tasks_2457_group.elf

echo.
echo [3/3] Convert: objcopy turns the .elf into Intel HEX -^> build\F401_Tasks_2457_group.hex
arm-none-eabi-objcopy -O ihex build\F401_Tasks_2457_group.elf build\F401_Tasks_2457_group.hex
if errorlevel 1 goto fail

echo.
echo Done: %~dp0build\F401_Tasks_2457_group.hex
pause
exit /b 0

:fail
echo.
echo BUILD FAILED - see the message above.
pause
exit /b 1
