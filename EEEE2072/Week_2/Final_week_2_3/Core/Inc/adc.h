#ifndef PROJECT_ADC_H
#define PROJECT_ADC_H

#include <stdint.h>

#define ADC_N 1024 //set number of sample
#define ADC_FS 5000 //set sampling frequency

extern uint16_t adc_buffer[ADC_N]; //an array called adc_buffer exists; unsigned 16-bit integer, capable of holding values from 0 to 65,535
extern volatile uint8_t adc_ready; //used for flag later on (1 or 0) tells the compiler that the value can change outside the normal flow of the code that reads it, so the compiler must read its current value when requested.

//Function Declaration
void ADC_Init(void); //calibrate the ADC before sampling starts
void ADC_StartSampling(void);
void ADC_SendData(void);

#endif
