/* Comparator settings: radar signal on PC5, threshold from internal DAC1 CH1.
 * TIM7 is reserved for the comparator; TIM6 remains the ADC sampling timer. */
#ifndef PROJECT_COMPARATOR_H
#define PROJECT_COMPARATOR_H
#include <stdint.h>

#define COMPARATOR_WINDOW_MS          100u
#define COMPARATOR_TX_FREQ_HZ         10.525e9f
#define SPEED_OF_LIGHT_MPS            299792458.0f
#define COMPARATOR_USE_DAC            1
#define COMPARATOR_THRESHOLD_V        1.65f /* Default: adjust to the signal's DC bias. */
#define COMPARATOR_DAC_VREF_V         3.3f
#define COMPARATOR_DAC_MAX            4095u
#define COMPARATOR_HYSTERESIS         COMP_HYSTERESIS_LOW
#define COMPARATOR_MIN_EDGE_GAP_US    0u /* Set > 0 only after measuring expected maximum frequency. */
#define COMPARATOR_USE_EDGE_TIMING    1
#define COMPARATOR_LED_ENABLED        0 /* PA5 remains owned by the main program. */

#if COMPARATOR_WINDOW_MS < 1 || COMPARATOR_WINDOW_MS > 6553
#error "TIM7 window must be between 1 and 6553 ms"
#endif

void Comparator_Init(void);
uint8_t Comparator_NewResult(void);
uint8_t Comparator_ReadResult(float *frequency_hz, float *speed_mps);
float Comparator_GetFrequencyHz(void);
float Comparator_GetSpeed_mps(void);
void Comparator_OnEdge(void);
void Comparator_OnWindowElapsed(void);
float Comparator_CountToFrequencyHz(uint32_t count, uint32_t window_ms);
float Comparator_FreqToSpeed_mps(float frequency_hz, float tx_frequency_hz);
float Comparator_EdgeTimingToFrequencyHz(uint32_t edges, uint32_t first_cycles,
                                        uint32_t last_cycles, uint32_t clock_hz);
uint32_t Comparator_ThresholdToDacCode(float threshold_v, float vref_v);
#endif
