# ProjectWeekYear2Sem1

This repository includes files used for Group 19 EEEE2072/EEEE2073.

EEEE2072 is a Doppler radar speed sensor on a Nucleo-L476RG board. It measures speed in two ways, with an ADC and FFT path and with a comparator edge-timing path, and shows the result on an LCD.

## Folders

| Folder | Contents |
| --- | --- |
| `EEEE2072/Week_1/LTspice` | Filter, ADC amplifier and comparator circuits |
| `EEEE2072/Week_2/Task_3_6_adc_fft` | Tasks 3 and 6: ADC acquisition and FFT (23 Nov 2026) |
| `EEEE2072/Week_2/Task_4_comparator` | Task 4: comparator project v3 (23 Nov 2026) |
| `EEEE2072/Week_2/Task_4_5_comparator_display` | Tasks 4 and 5: comparator with LCD and menu (23 Nov 2026) |
| `EEEE2072/Week_2/Final_week_2_3` | **Final firmware**, Tasks 3 to 8, for the Nucleo-L476RG (14 Dec 2026) |
| `EEEE2072/Week_2/Proteus` | Proteus projects, F401 firmware port and HEX file |
| `EEEE2072/Week_3/Task_9a_Simulink` | Task 9a: MATLAB scripts, results and figures |

## How to run

**Final firmware.** In STM32CubeIDE, choose File, Open Projects from File System, and select `EEEE2072/Week_2/Final_week_2_3`. Build it and run it on the board.

The `Core` source in this project matches https://github.com/eazen32-glitch/EEE2072_semester1 (commit 66d6fc5, 22 Dec 2026).

**Proteus simulation.** Open `F401_Tasks_2457.pdsprj` and set the U1 program file to `F401_Tasks_2457_group.hex`. To rebuild the HEX file, run `export_demo.sh` (Linux) or `build_hex.bat` (Windows) in `F401_source`. The Nucleo project is a wiring model only, because Proteus has no STM32L476 processor model.

**Simulink model.** In MATLAB, run `build_task9a_model.m` to create the model, then `run_task9a.m`. It needs the Phased Array System, DSP System and Signal Processing Toolboxes.

The earlier task projects leave out the `Drivers` folder. Open the `.ioc` file in STM32CubeMX and generate code to restore it.

`Drivers` holds STMicroelectronics and Arm library code under its own licences.
