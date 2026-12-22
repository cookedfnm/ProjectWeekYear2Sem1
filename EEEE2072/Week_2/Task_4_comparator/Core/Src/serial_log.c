/**
 * serial_log.c  -  send Task 4 results to the computer over USB
 *
 * Settings are at the top of serial_log.h.
 * Needs USART2 enabled in CubeMX (Asynchronous, 115200 baud) - already done.
 */
#include "serial_log.h"
#include <stddef.h>

#ifndef SERIAL_LOG_HOST_TEST
#include "main.h"
extern UART_HandleTypeDef huart2;   /* the USB serial port (made by CubeMX) */
#endif

/* ---------------------------------------------------------------------
 * Small helper: copy text into buf, return the new write position.
 * Stops safely if the buffer is full.
 * --------------------------------------------------------------------- */
static int put_text(char *buf, int buf_size, int pos, const char *text)
{
    while (*text != '\0' && pos < buf_size - 1) {
        buf[pos++] = *text++;
    }
    buf[pos] = '\0';
    return pos;
}

/* Number -> text with 2 decimals.  Example: 4.5617 -> "4.56"
 * Method: multiply by 100, round, then split into "whole" and "hundredths". */
int Serial_FormatFixed2(char *buf, int buf_size, float value)
{
    if (buf_size < 16) {
        if (buf_size > 0) buf[0] = '\0';
        return 0;
    }

    int pos = 0;
    if (value < 0.0f) {                       /* handle a minus sign */
        buf[pos++] = '-';
        value = -value;
    }

    /* Keep the number in a safe range so the maths below can't overflow */
    if (value > 1000000.0f) value = 1000000.0f;

    unsigned long hundredths = (unsigned long)(value * 100.0f + 0.5f);
    unsigned long whole      = hundredths / 100u;
    unsigned long frac       = hundredths % 100u;

    /* write the whole part (digits come out backwards, so reverse them) */
    char digits[12];
    int n = 0;
    if (whole == 0u) {
        digits[n++] = '0';
    }
    while (whole > 0u && n < 11) {
        digits[n++] = (char)('0' + (whole % 10u));
        whole /= 10u;
    }
    while (n > 0) {
        buf[pos++] = digits[--n];
    }

    buf[pos++] = '.';
    buf[pos++] = (char)('0' + (frac / 10u));
    buf[pos++] = (char)('0' + (frac % 10u));
    buf[pos]   = '\0';
    return pos;
}

/* Build the full line we will send. */
int Serial_BuildLine(char *buf, int buf_size, float freq_hz, float speed_mps)
{
    char num[16];
    int pos = 0;
    buf[0] = '\0';

#if SERIAL_LOG_PLOTTER_STYLE
    /* Freq_Hz:320.00,Speed_mps:4.56 */
    pos = put_text(buf, buf_size, pos, "Freq_Hz:");
    Serial_FormatFixed2(num, sizeof(num), freq_hz);
    pos = put_text(buf, buf_size, pos, num);
    pos = put_text(buf, buf_size, pos, ",Speed_mps:");
    Serial_FormatFixed2(num, sizeof(num), speed_mps);
    pos = put_text(buf, buf_size, pos, num);
#else
    /* Frequency = 320.00 Hz, Speed = 4.56 m/s */
    pos = put_text(buf, buf_size, pos, "Frequency = ");
    Serial_FormatFixed2(num, sizeof(num), freq_hz);
    pos = put_text(buf, buf_size, pos, num);
    pos = put_text(buf, buf_size, pos, " Hz, Speed = ");
    Serial_FormatFixed2(num, sizeof(num), speed_mps);
    pos = put_text(buf, buf_size, pos, num);
    pos = put_text(buf, buf_size, pos, " m/s");
#endif
    pos = put_text(buf, buf_size, pos, "\r\n");   /* end of line */
    return pos;
}

#ifndef SERIAL_LOG_HOST_TEST
/* Send one line over the USB serial port. */
void Serial_LogResult(float freq_hz, float speed_mps)
{
#if SERIAL_LOG_ENABLED
    char line[96];
    int len = Serial_BuildLine(line, (int)sizeof(line), freq_hz, speed_mps);
    /* blocking send, gives up after 50 ms so it can never freeze the program */
    HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)len, 50);
#else
    (void)freq_hz;
    (void)speed_mps;
#endif
}
#endif
