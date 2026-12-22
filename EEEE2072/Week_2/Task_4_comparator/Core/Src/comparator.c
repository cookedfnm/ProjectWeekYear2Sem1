/**
 * comparator.c  -  Task 4: measure speed using the comparator
 *
 * All the settings you might want to change are at the top of comparator.h.
 *
 * HOW IT WORKS  (read this first)
 * ===============================
 * There are two "alarm bells" (interrupts). The chip stops what it is doing
 * and runs a tiny piece of code whenever one rings:
 *
 *   BELL 1 - rings every time the comparator output switches ON.
 *            It just adds 1 to a tally:  edge_count++
 *
 *   BELL 2 - rings every COMPARATOR_WINDOW_MS (default 100 ms) from a timer.
 *            It reads the tally, turns it into a frequency and a speed,
 *            saves the answer, sets a "new result ready" flag, and resets
 *            the tally to 0 to start the next window.
 *
 * The main program never has to wait. It just checks the flag now and then:
 *     if (Comparator_NewResult()) { speed = Comparator_GetSpeed_mps(); }
 *
 * CUBEMX SETTINGS THIS CODE EXPECTS  (already done in comparator.ioc)
 * ====================================================================
 *   COMP1   : Input Plus  = PC5   (the radar circuit output goes here)
 *             Input Minus = DAC1 channel 1 (the threshold voltage)
 *             Trigger     = external interrupt, RISING edge
 *             Hysteresis  = Low (helps ignore tiny noise wiggles)
 *             COMP interrupt enabled
 *   DAC1    : OUT1 connected to on-chip peripherals only (no pin used)
 *   TIM6    : Prescaler = 7999, Period = COMPARATOR_WINDOW_MS*10 - 1
 *             (80 MHz / 8000 = 10,000 ticks per second, so 1000 ticks=100 ms)
 *             TIM6 interrupt enabled
 */
#include "comparator.h"

/* When testing on a normal PC, define COMPARATOR_HOST_TEST so the board-only
 * parts are skipped. On the real board this is NOT defined. */
#ifndef COMPARATOR_HOST_TEST
#include "main.h"                  /* gives us the board's HAL functions   */
extern COMP_HandleTypeDef hcomp1;  /* the comparator (made by CubeMX)      */
extern TIM_HandleTypeDef  htim6;   /* the window timer (made by CubeMX)    */
#if COMPARATOR_USE_DAC
extern DAC_HandleTypeDef  hdac1;   /* the threshold voltage source (CubeMX) */
#endif
#endif

/* ---------------------------------------------------------------------
 * Shared memory between the "bells" and the main program.
 * 'volatile' = "this can change at any moment behind your back", so the
 * compiler must always re-read it instead of assuming it is unchanged.
 * --------------------------------------------------------------------- */
static volatile uint32_t edge_count   = 0;     /* switches counted so far in this window */
static volatile uint32_t first_edge_cycles = 0;    /* cycle-counter time of the first counted edge in this window */
static volatile uint32_t last_edge_cycles  = 0;    /* cycle-counter time of the last counted edge */
static volatile uint8_t  new_result   = 0;     /* 1 = a finished measurement is waiting  */
static volatile float    last_freq_hz = 0.0f;  /* frequency of the last finished window  */
static volatile float    last_speed   = 0.0f;  /* speed of the last finished window      */


/* =====================================================================
 *  MATHS  (no hardware - these are what the PC test file checks)
 * ===================================================================== */

/* Count in a window -> frequency.
 * Example: 32 switches in 100 ms. In 1000 ms that would be 320, so 320 Hz. */
float Comparator_CountToFrequencyHz(uint32_t edge_count_in, uint32_t window_ms)
{
    if (window_ms == 0u) {
        return 0.0f;                         /* avoid dividing by zero */
    }
    return ((float)edge_count_in * 1000.0f) / (float)window_ms;
}

/* Frequency -> speed, using the Doppler formula:  v = fd * c / (2 * ft)
 *   fd = frequency we measured, ft = frequency the radar transmits,
 *   c  = speed of light. The "2" is there because the signal goes out
 *   AND bounces back. */
float Comparator_FreqToSpeed_mps(float freq_hz, float tx_freq_hz)
{
    if (tx_freq_hz <= 0.0f) {
        return 0.0f;                         /* avoid dividing by zero */
    }
    return (freq_hz * SPEED_OF_LIGHT_MPS) / (2.0f * tx_freq_hz);
}

/* Voltage -> the number the DAC understands (0..4095).
 * 0 V -> 0, 3.3 V -> 4095, so 1.65 V -> about 2048. */
/* Frequency from timestamps: N edges means N-1 full periods between the first and last edge. */
float Comparator_EdgeTimingToFrequencyHz(uint32_t edges, uint32_t first_cycles,
                                         uint32_t last_cycles, uint32_t clock_hz)
{
    uint32_t elapsed = last_cycles - first_cycles;     /* wraps safely (unsigned maths) */
    if (edges < 2 || elapsed == 0) {
        return 0.0f;
    }
    return ((float)(edges - 1) * (float)clock_hz) / (float)elapsed;
}

uint32_t Comparator_ThresholdToDacCode(float threshold_v, float vref_v)
{
    if (vref_v <= 0.0f || threshold_v <= 0.0f) {
        return 0u;                           /* at or below 0 V */
    }
    if (threshold_v >= vref_v) {
        return COMPARATOR_DAC_MAX;           /* at or above top voltage */
    }
    return (uint32_t)((threshold_v / vref_v) * (float)COMPARATOR_DAC_MAX + 0.5f);
}


/* =====================================================================
 *  START-UP
 * ===================================================================== */
#ifndef COMPARATOR_HOST_TEST
void Comparator_Init(void)
{
    edge_count = 0;                          /* start with a clean tally */
    /* switch on the CPU cycle counter - used as a stopwatch for the noise filter and
     * for the precise frequency measurement */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;

#if COMPARATOR_LED_ENABLED
    BSP_LED_Init(LED2);                      /* onboard green LED (pin PA5) */
    BSP_LED_Off(LED2);
#endif
    new_result = 0;

#if COMPARATOR_USE_DAC
    /* Step 1: make the threshold voltage (COMPARATOR_THRESHOLD_V) */
    HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
    HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R,
                     Comparator_ThresholdToDacCode(COMPARATOR_THRESHOLD_V,
                                                   COMPARATOR_DAC_VREF_V));
#endif

    /* Step 2: apply the HYSTERESIS setting from comparator.h, then turn the comparator on
     *         (BELL 1 can now ring) */
    hcomp1.Init.Hysteresis = COMPARATOR_HYSTERESIS;
    /* interrupt on BOTH edges: rising = count it + LED on, falling = LED off */
    hcomp1.Init.TriggerMode = COMP_TRIGGERMODE_IT_RISING_FALLING;
    HAL_COMP_Init(&hcomp1);
    HAL_COMP_Start(&hcomp1);

    /* Step 3: start the window timer (BELL 2 will ring every window) */
    HAL_TIM_Base_Start_IT(&htim6);
}
#endif


/* =====================================================================
 *  READING RESULTS  (called by the main program / other tasks)
 * ===================================================================== */

/* Returns 1 once per finished window, then goes back to 0 until the next. */
uint8_t Comparator_NewResult(void)
{
    if (new_result) {
        new_result = 0;                      /* we've told them, so clear it */
        return 1;
    }
    return 0;
}

float Comparator_GetFrequencyHz(void) { return last_freq_hz; }
float Comparator_GetSpeed_mps(void)   { return last_speed; }


/* =====================================================================
 *  THE TWO BELLS
 * ===================================================================== */

/* BELL 1: the signal just switched ON. Keep this tiny - it can ring
 * hundreds of times per second. */
void Comparator_OnEdge(void)
{
#ifndef COMPARATOR_HOST_TEST
    uint32_t now = DWT->CYCCNT;              /* stopwatch reading right now */
#if COMPARATOR_MIN_EDGE_GAP_US
    /* Noise filter: ignore a switch that comes too soon after the last real one */
    if (edge_count > 0 &&
        (uint32_t)(now - last_edge_cycles) < (COMPARATOR_MIN_EDGE_GAP_US * (SystemCoreClock / 1000000u))) {
        return;
    }
#endif
    if (edge_count == 0) {
        first_edge_cycles = now;             /* remember when this window's first edge happened */
    }
    last_edge_cycles = now;
#endif
    edge_count++;
}

/* BELL 2: the counting window just ended. */
void Comparator_OnWindowElapsed(void)
{
    uint32_t count = edge_count;             /* read the tally...           */
    edge_count = 0;                          /* ...and restart it at 0      */

    last_freq_hz = Comparator_CountToFrequencyHz(count, COMPARATOR_WINDOW_MS);   /* simple count method */
#if COMPARATOR_USE_EDGE_TIMING && !defined(COMPARATOR_HOST_TEST)
    if (count >= 2) {
        /* precise method: time between first and last switch */
        last_freq_hz = Comparator_EdgeTimingToFrequencyHz(count, first_edge_cycles,
                                                          last_edge_cycles, SystemCoreClock);
    }
#endif
    last_speed   = Comparator_FreqToSpeed_mps(last_freq_hz, COMPARATOR_TX_FREQ_HZ);
    new_result   = 1;                        /* tell the main program */
}


/* =====================================================================
 *  CONNECTING THE BELLS TO THE CHIP
 *  The chip's HAL library calls these two functions by name when the
 *  hardware events happen. We just pass the event on to our functions.
 * ===================================================================== */
#ifndef COMPARATOR_HOST_TEST

/* Called by the chip when the comparator output switches (either direction) */
void HAL_COMP_TriggerCallback(COMP_HandleTypeDef *hcomp)
{
    if (hcomp->Instance == hcomp1.Instance) {
        if (HAL_COMP_GetOutputLevel(&hcomp1) == COMP_OUTPUT_LEVEL_HIGH) {
#if COMPARATOR_LED_ENABLED
            HAL_GPIO_WritePin(LED2_GPIO_PORT, LED2_PIN, GPIO_PIN_SET);     /* LED on  */
#endif
            Comparator_OnEdge();             /* rising edge: count it */
        } else {
#if COMPARATOR_LED_ENABLED
            HAL_GPIO_WritePin(LED2_GPIO_PORT, LED2_PIN, GPIO_PIN_RESET);   /* LED off */
#endif
        }
    }
}

/* Called by the chip when ANY timer finishes a period.
 * We only care about TIM6, so check which timer it was. */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        Comparator_OnWindowElapsed();
    }
}
#endif
