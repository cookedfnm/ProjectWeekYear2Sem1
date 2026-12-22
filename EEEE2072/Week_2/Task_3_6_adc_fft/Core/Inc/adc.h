#ifndef PROJECT_ADC_H
#define PROJECT_ADC_H

#include <stdint.h>

#define ADC_N 1024
#define ADC_FS 5000

extern uint16_t adc_buffer[ADC_N];
extern volatile uint8_t adc_ready;

void ADC_Init(void);
void ADC_StartSampling(void);
void ADC_SendData(void);

#endif
