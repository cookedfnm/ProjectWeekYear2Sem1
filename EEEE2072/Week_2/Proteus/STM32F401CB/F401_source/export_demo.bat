@echo off
rem ==================================================================
rem  EXPORT DEMO: .c  ->  .o  ->  .elf  ->  .hex   (STM32F401, Proteus)
rem  Double-click. Press a key at each stage while you explain it.
rem ==================================================================
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "BIN="
for /d %%D in ("C:\ST\STM32CubeIDE*") do (
  for /f "delims=" %%G in ('dir /s /b "%%D\STM32CubeIDE\plugins\arm-none-eabi-gcc.exe" 2^>nul') do (
    if not defined BIN set "BIN=%%~dpG"
  )
)
if not defined BIN ( echo Could not find arm-none-eabi-gcc under C:\ST\STM32CubeIDE* & pause & exit /b 1 )
set "PATH=!BIN!;!PATH!"
set "MCU=-mcpu=cortex-m4 -mthumb -mfloat-abi=soft"
set "DEFS=-DUSE_HAL_DRIVER -DSTM32F401xC -DPROTEUS_F401"
set "INC=-ICore/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc -IDrivers/CMSIS/Device/ST/STM32F4xx/Include -IDrivers/CMSIS/Include -IDrivers/CMSIS/DSP/Include -IDrivers/CMSIS/DSP/PrivateInclude"
set "CFLAGS=-O0 -g -Wall -ffunction-sections -fdata-sections -std=gnu11"
set "NAME=F401_Tasks_2457_group"
cls
echo ==================================================================
echo   EXPORT: C source code  to  a .hex file Proteus can load
echo   Compiler: arm-none-eabi-gcc (comes with STM32CubeIDE)
echo   Target:   STM32F401, ARM Cortex-M4
echo ==================================================================
echo.
echo  STEP 1  COMPILE   each .c file  -^>  one .o object file (machine code)
echo  STEP 2  LINK      all .o files + linker script  -^>  one .elf program
echo  STEP 3  CONVERT   .elf  -^>  Intel .hex  (just bytes + addresses)
echo.
pause
if exist build rmdir /s /q build
mkdir build
set "OBJS="
set /a N=0
echo.
echo ---------------- STEP 1: COMPILE ----------------
echo Our files:
for %%F in (Core\Src\*.c) do echo    %%F
echo.
for %%F in (Core\Src\*.c Core\Src\FFT\*.c Drivers\STM32F4xx_HAL_Driver\Src\*.c) do (
  arm-none-eabi-gcc -c !MCU! !DEFS! !INC! !CFLAGS! "%%F" -o "build\%%~nF.o"
  if errorlevel 1 goto fail
  set "OBJS=!OBJS! build\%%~nF.o"
  set /a N+=1
  echo   compiled %%~nxF  -^>  build\%%~nF.o
)
arm-none-eabi-gcc -c !MCU! -x assembler-with-cpp Core\Startup\startup_stm32f401xc.s -o build\startup_stm32f401xc.o
if errorlevel 1 goto fail
set "OBJS=!OBJS! build\startup_stm32f401xc.o"
echo   assembled startup_stm32f401xc.s  (vector table + reset handler)
echo.
echo  !N! C files compiled, each on its own.
pause
echo.
echo ---------------- STEP 2: LINK ----------------
echo  Joining all .o files. STM32F401CBUX_FLASH.ld says where flash and RAM are.
arm-none-eabi-gcc !OBJS! !MCU! -TSTM32F401CBUX_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -Wl,-Map=build\!NAME!.map -lm -o build\!NAME!.elf
if errorlevel 1 goto fail
echo.
echo  Size  (text = code in flash, data = initial values, bss = RAM variables):
arm-none-eabi-size build\!NAME!.elf
echo.
pause
echo.
echo ---------------- STEP 3: CONVERT ----------------
arm-none-eabi-objcopy -O ihex build\!NAME!.elf build\!NAME!.hex
if errorlevel 1 goto fail
echo  build\!NAME!.hex created. First lines:
echo.
set /a L=0
for /f "usebackq delims=" %%L in ("build\!NAME!.hex") do (
  if !L! lss 4 echo    %%L
  set /a L+=1
)
echo    ... (!L! lines)
echo.
echo  Each line: byte count, address, record type, data, checksum.
echo  The first data line is the vector table: stack pointer, then reset address.
echo.
echo ==================================================================
echo  DONE.  In Proteus: double-click U1 -^> Program File -^>
echo         %~dp0build\!NAME!.hex  -^> OK -^> Play
echo ==================================================================
pause
exit /b 0
:fail
echo.
echo BUILD FAILED - see the message above.
pause
exit /b 1
