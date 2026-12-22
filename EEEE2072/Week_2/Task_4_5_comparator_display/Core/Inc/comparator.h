/**
 * comparator.h  -  Task 4: measure speed using the comparator
 *
 * WHAT THIS DOES (in plain English)
 * ---------------------------------
 * The radar signal wobbles up and down. The comparator turns that wobble into
 * a clean on/off square wave. We count how many times it switches ON during
 * a short time window (e.g. 100 ms). More switches = faster object.
 *
 *     count in window  ->  frequency (Hz)  ->  speed (m/s)
 *
 * HOW OTHER PEOPLE USE THIS (the only 4 functions they need)
 * ----------------------------------------------------------
 *     Comparator_Init();            // call once at start-up
 *     Comparator_NewResult();       // 1 = a fresh measurement is ready
 *     Comparator_GetFrequencyHz();  // the wobble rate we measured
 *     Comparator_GetSpeed_mps();    // the speed, in metres per second
 */
#ifndef COMPARATOR_H
#define COMPARATOR_H

#include <stdint.h>

/* =====================================================================
 *   THINGS YOU MAY NEED TO CHANGE  (everything adjustable is in this box)
 * =====================================================================
 *
 * 1) SUPPLY VOLTAGE
 *    The voltage your op-amp circuit and the board run on.
 *    Measure it with a multimeter. Nothing connected to the board may ever
 *    go above 3.3 V.
 */
#ifndef COMPARATOR_SUPPLY_V
#define COMPARATOR_SUPPLY_V     3.3f      /* volts */
#endif

/* 2) THRESHOLD VOLTAGE  (the "line" the signal has to cross)
 *    The comparator says HIGH when your signal is above this voltage and LOW
 *    when it is below. It should sit in the MIDDLE of your signal's wobble.
 *    Default = half the supply (1.65 V on 3.3 V).
 *    To measure it: scope on DC coupling, look at where the wobble is centred,
 *    then type that number here, e.g.  #define COMPARATOR_THRESHOLD_V 1.8f
 *    Must be between 0 V and 3.3 V.
 */
#ifndef COMPARATOR_THRESHOLD_V
#define COMPARATOR_THRESHOLD_V  1.60f   /* volts - set to the middle of the wave seen on the scope (was SUPPLY/2 = 1.65) */
#endif

/* HYSTERESIS: how far the signal must move back before the comparator will switch again.
 * Bigger = ignores small wiggles/noise (fewer false counts), but needs a bigger signal.
 * Options: COMP_HYSTERESIS_NONE, _LOW, _MEDIUM, _HIGH  (HIGH is about 30 mV). */
/* MINIMUM TIME BETWEEN COUNTED EDGES (microseconds): any switch that happens sooner than this
 * after the last counted one is treated as noise and ignored. 1500 us = 1.5 ms allows signals up to
 * about 650 Hz. Set 0 to turn this filter off. */
#ifndef COMPARATOR_MIN_EDGE_GAP_US
#define COMPARATOR_MIN_EDGE_GAP_US  1500u
#endif

/* ONBOARD LED: 1 = the green LED (LD2) follows the comparator output (ON while the signal
 * is above the threshold, OFF while below). Handy for seeing it work without a PC.
 * At a few Hz you see it blink; at hundreds of Hz it just looks half-bright. 0 = off. */
#ifndef COMPARATOR_LED_ENABLED
#define COMPARATOR_LED_ENABLED  1
#endif

/* PRECISE FREQUENCY: 1 = measure the time between the first and last switch in each window
 * (accurate to well under 1 %). 0 = just count switches (can only step in 10 Hz jumps). */
#ifndef COMPARATOR_USE_EDGE_TIMING
#define COMPARATOR_USE_EDGE_TIMING  1
#endif

#ifndef COMPARATOR_HYSTERESIS
#define COMPARATOR_HYSTERESIS   COMP_HYSTERESIS_HIGH
#endif

/* 3) WHERE THE THRESHOLD COMES FROM
 *    1 = from the board's built-in DAC (a small adjustable voltage source).
 *        Use this when the threshold is set by the number above.
 *    0 = from something external (e.g. two resistors, or a pin).
 *        Then the number above is ignored and you set it in hardware.
 */
#ifndef COMPARATOR_USE_DAC
#define COMPARATOR_USE_DAC      1
#endif

/* 4) COUNTING WINDOW  (how long we count switches for, in milliseconds)
 *    Longer = more precise reading, but updates less often.
 *    IMPORTANT: if you change this, TIM6 in CubeMX must change too:
 *        TIM6 Period = (COMPARATOR_WINDOW_MS * 10) - 1
 *        (100 ms -> 999,  200 ms -> 1999,  50 ms -> 499)
 *    Precision (smallest step) = 1000 / window_ms  Hz.  100 ms -> 10 Hz steps.
 */
#ifndef COMPARATOR_WINDOW_MS
#define COMPARATOR_WINDOW_MS    100u      /* milliseconds */
#endif

/* 5) RADAR FREQUENCY  (the frequency the radar module transmits)
 *    HB100 module = 10.525 GHz normally. CHECK YOUR MODULE'S DATASHEET.
 *    (24 GHz module would be 24.125e9f.)
 */
#ifndef COMPARATOR_TX_FREQ_HZ
#define COMPARATOR_TX_FREQ_HZ   10.525e9f /* hertz */
#endif

/* 6) WHICH PIN?   (set in CubeMX, NOT in this code)
 *    Currently chosen (temporary, change freely):
 *        Radar circuit output  ->  PC5  =  COMP1 "plus" input
 *        Threshold             ->  DAC1 channel 1 (inside the chip, no pin)
 *    To use a different pin later:
 *        a) Open comparator.ioc in CubeMX
 *        b) Analog -> COMP1 -> change "Input Plus" to another pin
 *           (COMP1 can use PC5 or PB2)
 *        c) Click GENERATE CODE. No changes to this file are needed.
 *    On the Nucleo board PC5 is on the ST morpho header (CN10).
 *    Update the lines above so the team knows what the current pin is.
 *
 * ===================================================================== */


/* ---------------------------------------------------------------------
 * Fixed numbers (you should not need to change these)
 * --------------------------------------------------------------------- */
#define SPEED_OF_LIGHT_MPS      299792458.0f
#define COMPARATOR_DAC_VREF_V   3.3f      /* the DAC's top voltage on this board */
#define COMPARATOR_DAC_MAX      4095u     /* the DAC is 12-bit: values 0..4095   */


/* ---------------------------------------------------------------------
 * Maths helpers  (no hardware involved, so they can be tested on a PC)
 * --------------------------------------------------------------------- */

/** Edges counted in one window -> frequency in Hz.
 *  Example: 32 edges in 100 ms -> 320 Hz. */
float Comparator_CountToFrequencyHz(uint32_t edge_count, uint32_t window_ms);

/* Precise frequency from edge timestamps (in CPU clock cycles):
 *   (edges-1) periods happened between the first and last edge.
 * Returns 0 if there are fewer than 2 edges or no time passed. */
float Comparator_EdgeTimingToFrequencyHz(uint32_t edges, uint32_t first_cycles,
                                         uint32_t last_cycles, uint32_t clock_hz);

/** Doppler frequency (Hz) -> speed (m/s), using  v = fd * c / (2 * ft). */
float Comparator_FreqToSpeed_mps(float freq_hz, float tx_freq_hz);

/** Threshold voltage -> DAC number from 0 to 4095 (0 V = 0, 3.3 V = 4095).
 *  Out-of-range inputs are clamped, so it can never be invalid. */
uint32_t Comparator_ThresholdToDacCode(float threshold_v, float vref_v);


/* ---------------------------------------------------------------------
 * The functions other tasks will call
 * --------------------------------------------------------------------- */

/** Start the DAC (threshold), the comparator and the window timer.
 *  Call once, after the CubeMX peripheral setup in main(). */
void Comparator_Init(void);

/** Returns 1 when a new measurement has finished, then resets to 0.
 *  Use it in your main loop:  if (Comparator_NewResult()) { ... } */
uint8_t Comparator_NewResult(void);

/** Frequency from the most recent finished window, in Hz. */
float Comparator_GetFrequencyHz(void);

/** Speed from the most recent finished window, in metres per second. */
float Comparator_GetSpeed_mps(void);


/* ---------------------------------------------------------------------
 * Called automatically by the chip's interrupts (see comparator.c).
 * You do not call these yourself.
 * --------------------------------------------------------------------- */
void Comparator_OnEdge(void);           /* signal just switched ON          */
void Comparator_OnWindowElapsed(void);  /* the counting window just ended   */

#endif /* COMPARATOR_H */
