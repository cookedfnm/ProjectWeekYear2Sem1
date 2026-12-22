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
 * HARDWARE SETTINGS (configured in main.c, MX_COMP1_Init / MX_DAC1_Init / MX_TIM7_Init)
 * ====================================================================
 *   COMP1   : Input Plus  = PC5   (the radar circuit output goes here)
 *             Input Minus = DAC1 channel 1 (the threshold voltage)
 *             Trigger     = external interrupt, RISING edge
 *             Hysteresis  = Low (helps ignore tiny noise wiggles)
 *             COMP interrupt enabled
 *   DAC1    : OUT1 connected to on-chip peripherals only (no pin used)
 *   TIM7    : Prescaler = 7999, Period = COMPARATOR_WINDOW_MS*10 - 1
 *             (80 MHz / 8000 = 10,000 ticks per second, so 1000 ticks=100 ms)
 *             TIM7 interrupt enabled
 */
#include "comparator.h"

/* When testing on a normal PC, define COMPARATOR_HOST_TEST so the board-only
 * parts are skipped. On the real board this is NOT defined. */
#ifndef COMPARATOR_HOST_TEST
#include "main.h"                  /* gives us the board's HAL functions   */
#ifndef PROTEUS_F401
extern COMP_HandleTypeDef hcomp1;  /* the comparator (made by CubeMX)      */
#endif
extern TIM_HandleTypeDef  htim7;   /* the window timer (made by CubeMX)    */
#if COMPARATOR_USE_DAC && !defined(PROTEUS_F401)
extern DAC_HandleTypeDef  hdac1;   /* the threshold voltage source (CubeMX) */
#endif
#endif

/* F401 (Proteus) only: the F401 has no COMP/DAC and Proteus does not model the
 * DWT cycle counter. The LM393 on the schematic gives the square wave on PB4
 * (EXTI4) and TIM2 at 1 MHz gives the time stamps (main.c, Port_Now).
 * On the Nucleo (PROTEUS_F401 not defined) nothing here changes.            */
#ifdef PROTEUS_F401
#define COMP_NOW()      Port_Now()
#define COMP_CLOCK_HZ   1000000u
#else
#define COMP_NOW()      DWT->CYCCNT
#define COMP_CLOCK_HZ   SystemCoreClock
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
#ifdef PROTEUS_F401
    /* F401 (Proteus): edges on PB4 (EXTI4), window timer htim7 = TIM4 at 10 kHz */
    new_result = 0;
    __HAL_TIM_SET_AUTORELOAD(&htim7, COMPARATOR_WINDOW_MS * 10u - 1u);
    __HAL_TIM_SET_COUNTER(&htim7, 0);
    __HAL_TIM_CLEAR_FLAG(&htim7, TIM_FLAG_UPDATE);
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_4);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    if (HAL_TIM_Base_Start_IT(&htim7) != HAL_OK) {
        Error_Handler();
    }
#else
    /* switch on the CPU cycle counter - used as a stopwatch for the noise filter and
     * for the precise frequency measurement */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    /* Do not reset the cycle counter: it is shared with LCD delays. */
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;

#if COMPARATOR_LED_ENABLED
    BSP_LED_Init(LED_GREEN);                      /* onboard green LED (pin PA5) */
    BSP_LED_Off(LED_GREEN);
#endif
    new_result = 0;

#if COMPARATOR_USE_DAC
    /* Load the threshold before enabling the comparator. */
    if (HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R,
                        Comparator_ThresholdToDacCode(COMPARATOR_THRESHOLD_V,
                                                      COMPARATOR_DAC_VREF_V)) != HAL_OK ||
        HAL_DAC_Start(&hdac1, DAC_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
#endif

    /* Reapply the header's settings even after CubeMX regenerates main.c. */
    hcomp1.Init.Hysteresis = COMPARATOR_HYSTERESIS;
    hcomp1.Init.TriggerMode = COMP_TRIGGERMODE_IT_RISING;
    if (HAL_COMP_Init(&hcomp1) != HAL_OK) {
        Error_Handler();
    }
    __HAL_TIM_SET_AUTORELOAD(&htim7, COMPARATOR_WINDOW_MS * 10u - 1u);
    /* Rising edges alone are needed for frequency measurement. */
    __HAL_TIM_SET_COUNTER(&htim7, 0);
    __HAL_TIM_CLEAR_FLAG(&htim7, TIM_FLAG_UPDATE);
    __HAL_COMP_COMP1_EXTI_CLEAR_FLAG();
    if (HAL_COMP_Start(&hcomp1) != HAL_OK ||
        HAL_TIM_Base_Start_IT(&htim7) != HAL_OK) {
        Error_Handler();
    }
#endif /* PROTEUS_F401 */
}
#endif


/* =====================================================================
 *  READING RESULTS  (called by the main program / other tasks)
 * ===================================================================== */

/* Returns 1 once per finished window, then goes back to 0 until the next. */
uint8_t Comparator_NewResult(void)
{
#ifndef COMPARATOR_HOST_TEST
    uint32_t saved_primask = __get_PRIMASK();
    __disable_irq();
#endif
    uint8_t ready = new_result;
    new_result = 0;
#ifndef COMPARATOR_HOST_TEST
    __set_PRIMASK(saved_primask);
#endif
    return ready;
}

uint8_t Comparator_ReadResult(float *frequency_hz, float *speed_mps)
{
#ifndef COMPARATOR_HOST_TEST
    uint32_t saved_primask = __get_PRIMASK();
    __disable_irq();
#endif
    uint8_t ready = new_result;
    if (ready) {
        if (frequency_hz != 0) *frequency_hz = last_freq_hz;
        if (speed_mps != 0) *speed_mps = last_speed;
        new_result = 0;
    }
#ifndef COMPARATOR_HOST_TEST
    __set_PRIMASK(saved_primask);
#endif
    return ready;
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
    uint32_t now = COMP_NOW();               /* stopwatch reading right now */
#if COMPARATOR_MIN_EDGE_GAP_US
    /* Noise filter: ignore a switch that comes too soon after the last real one */
    if (edge_count > 0 &&
        (uint32_t)(now - last_edge_cycles) < (COMPARATOR_MIN_EDGE_GAP_US * (COMP_CLOCK_HZ / 1000000u))) {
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
    /* Snapshot the complete window before another edge can update it. */
#ifndef COMPARATOR_HOST_TEST
    uint32_t saved_primask = __get_PRIMASK();
    __disable_irq();
#endif
    uint32_t count = edge_count;
#if COMPARATOR_USE_EDGE_TIMING && !defined(COMPARATOR_HOST_TEST)
    uint32_t first = first_edge_cycles;
    uint32_t last = last_edge_cycles;
#endif
    edge_count = 0;
#ifndef COMPARATOR_HOST_TEST
    __set_PRIMASK(saved_primask);
#endif

    last_freq_hz = Comparator_CountToFrequencyHz(count, COMPARATOR_WINDOW_MS);   /* simple count method */
#if COMPARATOR_USE_EDGE_TIMING && !defined(COMPARATOR_HOST_TEST)
    if (count >= 2) {
        /* precise method: time between first and last switch */
        last_freq_hz = Comparator_EdgeTimingToFrequencyHz(count, first,
                                                          last, COMP_CLOCK_HZ);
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
#if !defined(COMPARATOR_HOST_TEST) && !defined(PROTEUS_F401)   /* F401: these are in main.c */

/* COMP1 is configured for rising edges only: count the latched event even
 * if the pin has already fallen by the time this interrupt is serviced. */
void HAL_COMP_TriggerCallback(COMP_HandleTypeDef *hcomp)
{
    if (hcomp->Instance == COMP1) {
        Comparator_OnEdge();
    }
}

/* Called by the chip when ANY timer finishes a period.
 * We only care about TIM7, so check which timer it was. */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM7) {
        Comparator_OnWindowElapsed();
    }
}
#endif
