/**
 * serial_log.h  -  send Task 4 results to the computer over USB
 *
 * WHAT THIS DOES (in plain English)
 * ---------------------------------
 * The Nucleo's USB cable also acts as a serial (COM) port. This file sends a
 * line of text through it every time a new measurement is ready, so you can
 * watch the numbers in the Arduino IDE Serial Monitor or draw them live in
 * the Serial Plotter.
 *
 * HOW TO VIEW IT (Arduino IDE 2.x)
 *   1. Plug in the Nucleo.  Tools -> Port -> pick the "STLink Virtual COM Port".
 *      (You do not need to pick a board or upload anything.)
 *   2. Open the Serial Monitor (or Tools -> Serial Plotter).
 *   3. Set the baud rate to 115200 (bottom right).
 *
 * USAGE (already added to main.c):
 *      Serial_LogResult(freq_hz, speed_mps);
 */
#ifndef SERIAL_LOG_H
#define SERIAL_LOG_H

/* =====================================================================
 *   THINGS YOU MAY NEED TO CHANGE
 * =====================================================================
 * 1) OUTPUT STYLE
 *    1 = PLOTTER style:  Freq_Hz:320.00,Speed_mps:4.56
 *        (the Serial Plotter draws each name as its own line on a graph;
 *         the Serial Monitor shows the same text)
 *    0 = READABLE style: Frequency = 320.00 Hz, Speed = 4.56 m/s
 *        (easier to read in the Serial Monitor, but the Plotter can't graph it)
 */
#ifndef SERIAL_LOG_PLOTTER_STYLE
#define SERIAL_LOG_PLOTTER_STYLE   1
#endif

/* 2) TURN OUTPUT ON/OFF.  1 = send, 0 = send nothing. */
#ifndef SERIAL_LOG_ENABLED
#define SERIAL_LOG_ENABLED         1
#endif

/* 3) BAUD RATE is set in CubeMX (USART2) = 115200. If you change it there,
 *    change it in the Arduino Serial Monitor too. It is not set in this file.
 * ===================================================================== */


/** Turn a number into text with 2 decimal places, e.g. 4.5617 -> "4.56".
 *  Returns the text length. buf must hold at least 16 characters.
 *  (Done by hand because the default STM32 setup can't print floats.) */
int Serial_FormatFixed2(char *buf, int buf_size, float value);

/** Build one output line (including the newline) into buf.
 *  Returns the number of characters. Used by Serial_LogResult. */
int Serial_BuildLine(char *buf, int buf_size, float freq_hz, float speed_mps);

/** Send one result line over the USB serial port. */
void Serial_LogResult(float freq_hz, float speed_mps);

#endif /* SERIAL_LOG_H */
