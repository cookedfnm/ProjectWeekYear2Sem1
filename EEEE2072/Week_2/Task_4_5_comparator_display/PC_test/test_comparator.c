/* Host-side test of the comparator logic. Build:
 *   gcc -DCOMPARATOR_HOST_TEST -I. test_comparator.c comparator.c -o t && ./t */
#include <stdio.h>
#include <math.h>
#include "comparator.h"

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } } while (0)

int main(void)
{
    /* 100 ms window, 32 edges -> 320 Hz (tuning fork) */
    CHECK(fabsf(Comparator_CountToFrequencyHz(32, 100) - 320.0f) < 1e-3f, "320 Hz");
    /* 1 s window, 256 edges -> 256 Hz */
    CHECK(fabsf(Comparator_CountToFrequencyHz(256, 1000) - 256.0f) < 1e-3f, "256 Hz");
    CHECK(Comparator_CountToFrequencyHz(5, 0) == 0.0f, "zero window safe");

    /* 10.525 GHz: ~70.2 Hz per m/s, so 702.1 Hz = 10 m/s */
    float v = Comparator_FreqToSpeed_mps(702.1f, 10.525e9f);
    printf("702.1 Hz @10.525GHz -> %.3f m/s\n", v);
    CHECK(fabsf(v - 10.0f) < 0.05f, "10 m/s");

    /* simulate a window through the ISR path: 50 edges in 100 ms = 500 Hz */
    for (int i = 0; i < 50; i++) Comparator_OnEdge();
    Comparator_OnWindowElapsed();
    CHECK(Comparator_NewResult() == 1, "result flag set");
    CHECK(Comparator_NewResult() == 0, "flag cleared on read");
    CHECK(fabsf(Comparator_GetFrequencyHz() - 500.0f) < 1e-3f, "ISR path freq");
    printf("500 Hz -> %.3f m/s\n", Comparator_GetSpeed_mps());

    /* threshold -> DAC code: half of 3.3 V = about 2048; clamps at the ends */
    CHECK(Comparator_ThresholdToDacCode(1.65f, 3.3f) == 2048u, "half-scale DAC code");
    CHECK(Comparator_ThresholdToDacCode(0.0f, 3.3f) == 0u, "DAC code 0");
    CHECK(Comparator_ThresholdToDacCode(5.0f, 3.3f) == 4095u, "DAC code clamps high");
    CHECK(Comparator_ThresholdToDacCode(-1.0f, 3.3f) == 0u, "DAC code clamps low");
    printf("default threshold %.2f V -> DAC code %u\n", COMPARATOR_THRESHOLD_V,
           (unsigned)Comparator_ThresholdToDacCode(COMPARATOR_THRESHOLD_V, COMPARATOR_DAC_VREF_V));


    /* ---- precise frequency from edge timestamps (80 MHz clock) ---- */
    {
        /* 320 Hz -> an edge every 250000 cycles; 32 edges in the window */
        float f = Comparator_EdgeTimingToFrequencyHz(32, 1000u, 1000u + 31u*250000u, 80000000u);
        printf("edge timing 320 Hz (32 edges) -> %.3f Hz\n", f);
        if (f < 319.99f || f > 320.01f) { printf("FAIL\n"); return 1; }
        /* 513 Hz: period 155945 cycles, 52 edges */
        f = Comparator_EdgeTimingToFrequencyHz(52, 0u, 51u*155945u, 80000000u);
        printf("edge timing 513 Hz (52 edges) -> %.3f Hz\n", f);
        if (f < 512.9f || f > 513.1f) { printf("FAIL\n"); return 1; }
        /* counter wrap-around must still work */
        f = Comparator_EdgeTimingToFrequencyHz(5, 0xFFFFF000u, 0xFFFFF000u + 4u*250000u, 80000000u);
        if (f < 319.99f || f > 320.01f) { printf("FAIL wrap\n"); return 1; }
        /* fewer than 2 edges -> 0 */
        if (Comparator_EdgeTimingToFrequencyHz(1, 0u, 0u, 80000000u) != 0.0f) { printf("FAIL <2\n"); return 1; }
    }

    printf(fails ?"%d FAILED\n" : "ALL PASSED\n", fails);
    return fails != 0;
}
