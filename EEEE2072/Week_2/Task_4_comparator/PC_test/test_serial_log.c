/* Host-side test of the serial text formatting. Build:
 *   gcc -DSERIAL_LOG_HOST_TEST -I. test_serial_log.c serial_log.c -o ts && ./ts */
#include <stdio.h>
#include <string.h>
#include "serial_log.h"

static int fails = 0;
static void check_fmt(float v, const char *expect)
{
    char b[32];
    Serial_FormatFixed2(b, sizeof(b), v);
    if (strcmp(b, expect) != 0) { printf("FAIL: %f -> '%s' (want '%s')\n", v, b, expect); fails++; }
}

int main(void)
{
    check_fmt(0.0f, "0.00");
    check_fmt(4.5617f, "4.56");
    check_fmt(320.0f, "320.00");
    check_fmt(0.999f, "1.00");
    check_fmt(9.995f, "10.00");   /* rounding carries into the whole part */
    check_fmt(-2.5f, "-2.50");
    check_fmt(1234.5f, "1234.50");

    char line[96];
    int n = Serial_BuildLine(line, sizeof(line), 320.0f, 4.56f);
    printf("line: %s", line);
    if ((int)strlen(line) != n) { printf("FAIL: length\n"); fails++; }
#if SERIAL_LOG_PLOTTER_STYLE
    if (strcmp(line, "Freq_Hz:320.00,Speed_mps:4.56\r\n") != 0) { printf("FAIL: plotter line\n"); fails++; }
#endif
    /* tiny buffer must not overflow */
    char small[8];
    Serial_BuildLine(small, sizeof(small), 320.0f, 4.56f);
    if (strlen(small) > 7) { printf("FAIL: overflow\n"); fails++; }

    printf(fails ? "%d FAILED\n" : "ALL PASSED\n", fails);
    return fails != 0;
}
