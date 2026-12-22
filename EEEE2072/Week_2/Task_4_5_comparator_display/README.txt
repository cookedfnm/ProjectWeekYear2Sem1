TASK 4 + TASK 5 - COMPARATOR SPEED MEASUREMENT + LCD DISPLAY  (EEEE2072)   [23 Nov 2026]
=========================================================================

WHAT IT DOES
  The radar signal goes into the comparator on pin PC5 (turns the wobble into
  on/off). We count the ON switches in a 100 ms window -> frequency -> speed (m/s).
  Every 100 ms the result is also sent to the PC over the USB cable.
  The onboard green LED (LD2) follows the comparator output (on = signal above
  the threshold, off = below). Frequency is measured precisely by timing the
  switches with the CPU cycle counter (first to last switch in the window).

TASK 5 - LCD DISPLAY AND MENU (display.c / display.h)
  Plug the LCD Keypad Shield onto the Nucleo. The speed shows on the LCD:
      v=4.58 m/s          <- speed in the chosen unit
      f=321.7Hz m/s       <- measured frequency (or "No target" if nothing moves)
  BUTTONS ON THE SHIELD
      RIGHT = select / open the menu        LEFT = back (main screen: reset peak)
      UP / DOWN = previous / next item or value (main screen: change unit)
      (SELECT button is not used: at 3.3 V it can't be told apart from "no button")
  MENU:  Units (m/s, km/h, mph) | Peak hold | Limit alarm (Off,10,15,20,25 km/h)
         | Smoothing (average of last 4 readings) | Exit menu
  If the screen is blank, turn the blue contrast dial on the shield.
  If a button does the wrong thing: in the Serial Monitor send  k  and hold the
  button - it prints the raw number; adjust DISPLAY_KEY_LIMIT_... in display.h.
  Serial Monitor keys (115200): w/s = up/down, e = select, q = back, u = unit,
      m = menu, v = verbose log lines, k = raw keypad numbers.
  The buttons are read with ADC2 on PA0 (so ADC1 is left free for the ADC task).
  Pins used by the shield: PA9 RS, PC7 E, PB5/PB4/PB10/PA8 data, PB6 backlight, PA0 buttons.

  FUNCTIONS FOR THE OTHER TASKS (all in display.c / display.h)
      Display_Init();                             once at start-up (already in main.c)
      Display_Poll();                             every main-loop pass (buttons)
      Display_ShowSpeed(speed_mps, freq_hz);      speed in m/s IN; shown in chosen unit
      Display_ShowDebug("text 1", "text 2");      show debug text for 2 s (16 chars/line)
      Display_ConvertSpeed(speed_mps, unit);      m/s -> m/s, km/h or mph
  Test with a fixed speed: set DISPLAY_TEST_FIXED_SPEED_MPS in display.h (> 0).
  PC test of the menu logic: PC_test/display_test/ (gcc -Istub test_display.c test_wrap.c pc_shim.c)
  NOTE: Task 5 was rebuilt from a teammate's simulation hex file (menu items/messages);
  it is a re-implementation for the real board, not the original source.

HOW TO OPEN IT (STM32CubeIDE)
  1. File -> Open Projects from File System...
  2. Click "Directory", choose this "comparator" folder, Finish.
  3. Press Ctrl+B to build. It should say 0 errors, 0 warnings.
  4. Plug in the Nucleo, press Run (green play) to put it on the board.
  (To change hardware settings, open comparator.ioc in CubeMX, then
   GENERATE CODE. NOTE: check main.c afterwards - see "main.c" below.)

SEE THE RESULTS ON A PC
  Open a serial monitor (Arduino IDE Serial Monitor, PuTTY, ...) on the
  "STLink Virtual COM Port" (COM number is in Device Manager), 115200 baud.
  It prints a line every 100 ms:   Freq_Hz:320.00,Speed_mps:4.56
  (Arduino Serial Plotter draws this as two live graphs.)

FILES TO LOOK AT
  Core/Inc/comparator.h   <- ALL adjustable settings are in the box at the top
  Core/Src/comparator.c   <- the measuring code, with plain-English comments
  Core/Inc/serial_log.h / Core/Src/serial_log.c  <- sends the result to the PC
  Core/Inc/display.h / Core/Src/display.c  <- Task 5: LCD, buttons, menu (settings at top of display.h)
  Core/Src/main.c         <- only small additions (look for "comparator" /
                             "serial_log" / "display" / g_freq_hz). CubeMX can wipe edits
                             outside the USER CODE blocks, so re-check after
                             every GENERATE CODE.
  PC_test/                <- tests that run on a normal PC (not part of the board build)

FUNCTIONS FOR THE OTHER TASKS
  Comparator_Init();            call once at start-up (already in main.c)
  Comparator_NewResult();       returns 1 when a fresh measurement is ready
  Comparator_GetFrequencyHz();  measured frequency (Hz)
  Comparator_GetSpeed_mps();    speed in METRES PER SECOND
  -> Speed is always in m/s. Task 5 (display) converts to mph / km/h.
  main.c also keeps the latest values in g_freq_hz, g_speed_mps, g_result_count.

CURRENT SETTINGS  (change in comparator.h)
  Supply voltage       3.3 V   (ASSUMED - measure it!)
  Threshold voltage    1.60 V  (set to the MIDDLE of the signal seen on the scope)
  Hysteresis           HIGH    (~30 mV; ignores small wiggles)
  Onboard LED          ON      (COMPARATOR_LED_ENABLED; 0 = off)
  Precise frequency    ON      (COMPARATOR_USE_EDGE_TIMING; 0 = plain edge count,
                               which only moves in 10 Hz steps)
  Min gap between edges 1500 us (edges closer than this are treated as noise;
                               fine for signals up to ~650 Hz; 0 = off)
  Counting window      100 ms  (if changed, change TIM6 Period in CubeMX:
                               Period = window_ms * 10 - 1)
  Radar frequency      10.525 GHz (HB100 - check datasheet)

PIN (temporary choice - can be changed in CubeMX)
  Radar circuit output -> PC5  (COMP1 plus input) = morpho header CN10 pin 6
  Ground               -> GND next to AVDD on the Arduino header
  Threshold            -> DAC1 channel 1 (internal, no pin)

TEST RESULTS SO FAR (signal generator straight into PC5)
  322 Hz in  -> 321.6-321.7 Hz read, very steady (precise method).
  513 Hz in  -> 510-520 Hz with the old edge-count method.
  (The old count method read 10-25 % high at 160/320 Hz; the precise timing
   method fixed that at 322 Hz.)
  Still to do: re-test 160 Hz and 513 Hz and a 2-5 Hz square wave (LED blink)
  with the precise method; real radar circuit + tuning forks; any noise
  filtering needed on the real signal.

SAFETY
  Nothing connected to the board may go above 3.3 V. Check with the scope first.
  Do not use the generator's TTL (5 V) output.
